/* Linux test executable only. No real invalid pthread identifier is used. */
#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdatomic.h>
#include <time.h>
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "config/config.h"
#include "core/context.h"

extern AppContext ctx;

int __real_pthread_create(pthread_t *, const pthread_attr_t *,
                          void *(*)(void *), void *);
int __real_pthread_join(pthread_t, void **);
void __real_free_config(Config *);
int __real_lf_enqueue(LFQueue *, const FileEvent *);
ClassifierRouteStatus __real_classify_checked(Classifier *, const char *,
                                               const char **);
int __real_poll(struct pollfd *, nfds_t, int);

static unsigned int create_calls;
static unsigned int join_calls;

static int scenario_is(const char *name)
{
    const char *scenario = getenv("FC_CLI_JOIN_FIXTURE");
    return scenario != NULL && strcmp(scenario, name) == 0;
}

/* Scanner-race scenario only: actual CLI callback, scanner, queue and worker.
 * Inject one malformed map view at the classification boundary; do not
 * mutate the shared configuration map or install a production fault hook. */
static atomic_int scanner_first_classifying;
static atomic_int scanner_boundary_entered;
static atomic_int scanner_consumer_waiting;
static unsigned int scanner_enqueue_calls;
static unsigned int scanner_classify_calls;
static int scanner_worker_fd = -1;

static int scanner_saturation(void)
{
    return scenario_is("scanner-saturated");
}

static int scanner_scenario(void)
{
    return scenario_is("scanner-late") || scanner_saturation();
}

static void fixture_require(int condition, const char *message)
{
    if (!condition)
    {
        fprintf(stderr, "fixture: scanner check failed: %s\n", message);
        _Exit(2);
    }
}

static void wait_scanner_flag(const atomic_int *flag, const char *message)
{
    const struct timespec delay = {.tv_sec = 0, .tv_nsec = 1000000};
    for (int i = 0; i < 3000 && !atomic_load(flag); ++i)
        (void)nanosleep(&delay, NULL);
    fixture_require(atomic_load(flag) != 0, message);
}

int __wrap_lf_enqueue(LFQueue *queue, const FileEvent *event)
{
    if (!scanner_scenario())
        return __real_lf_enqueue(queue, event);
    ++scanner_enqueue_calls;
    fixture_require(atomic_load(&ctx.producer_inflight) == 1,
                    "callback did not register producer");
    if (scanner_saturation())
    {
        fixture_require(scanner_enqueue_calls <= QUEUE_SIZE + 1U,
                        "unexpected saturated enqueue attempt");
        /* Establish one dequeued event before relying on the ring capacity.
         * The first callback already returned and notified the real worker. */
        if (scanner_enqueue_calls == 2U)
            wait_scanner_flag(&scanner_first_classifying, "first event dequeued");
        int result = __real_lf_enqueue(queue, event);
        if (scanner_enqueue_calls <= QUEUE_SIZE)
        {
            fixture_require(result == 1, "actual saturated fixture admission");
            fprintf(stderr, "fixture: scanner admitted: %s\n", event->path);
            return result;
        }
        fixture_require(result == 0 && atomic_load(&ctx.running) == 1,
                        "real full-ring enqueue must fail before cancellation");
        fputs("fixture: scanner full ring observed\n", stderr);
        atomic_store(&scanner_boundary_entered, 1);
        wait_scanner_flag(&scanner_consumer_waiting, "cancelled consumer wait");
        fixture_require(atomic_load(&ctx.running) == 0, "worker cancellation");
        fputs("fixture: scanner full admission abandoned\n", stderr);
        return result;
    }
    fixture_require(scanner_enqueue_calls <= 2U, "unexpected enqueue attempt");
    if (scanner_enqueue_calls == 2U)
    {
        fixture_require(atomic_load(&ctx.running) == 1, "second admission check");
        fputs("fixture: scanner second admission entered\n", stderr);
        atomic_store(&scanner_boundary_entered, 1);
        wait_scanner_flag(&scanner_consumer_waiting, "cancelled consumer wait");
        fixture_require(atomic_load(&ctx.running) == 0, "worker cancellation");
    }
    int result = __real_lf_enqueue(queue, event);
    fixture_require(result == 1, "actual SPSC publication");
    if (scanner_enqueue_calls == 2U)
        fputs("fixture: scanner late event published\n", stderr);
    return result;
}

ClassifierRouteStatus __wrap_classify_checked(Classifier *c, const char *path,
                                               const char **out)
{
    if (!scanner_scenario())
        return __real_classify_checked(c, path, out);
    ++scanner_classify_calls;
    fixture_require(scanner_classify_calls <= (scanner_saturation() ? QUEUE_SIZE : 2U),
                    "unexpected classification");
    if (scanner_classify_calls == 1U)
    {
        scanner_worker_fd = ctx.efd[0];
        atomic_store(&scanner_first_classifying, 1);
        wait_scanner_flag(&scanner_boundary_entered, "scanner admission boundary");
        fixture_require(c != NULL && c->map != NULL, "configuration map");
        Classifier invalid = *c;
        HashMap invalid_map = *c->map;
        invalid_map.size = invalid_map.capacity + 1;
        invalid.map = &invalid_map;
        ClassifierRouteStatus result = __real_classify_checked(&invalid, path, out);
        fixture_require(result == CLASSIFIER_ROUTE_MAP_ERROR && *out == NULL,
                        "malformed map view must fail closed");
        fputs("fixture: scanner route rejected\n", stderr);
        return result;
    }
    return __real_classify_checked(c, path, out);
}

int __wrap_poll(struct pollfd *fds, nfds_t count, int timeout)
{
    if (scanner_scenario() &&
        atomic_load(&ctx.running) == 0 &&
        atomic_load(&ctx.producer_inflight) == 1 &&
        atomic_load(&scanner_boundary_entered) &&
        !atomic_load(&scanner_consumer_waiting))
    {
        fputs("fixture: scanner consumer waiting\n", stderr);
        atomic_store(&scanner_consumer_waiting, 1);
    }
    return __real_poll(fds, count, timeout);
}

int __wrap_pthread_create(pthread_t *thread, const pthread_attr_t *attr,
                          void *(*start)(void *), void *arg)
{
    ++create_calls;
    if (scenario_is("startup") && create_calls == 2U)
    {
        fputs("fixture: create EAGAIN\n", stderr);
        return EAGAIN;
    }
    return __real_pthread_create(thread, attr, start, arg);
}

int __wrap_pthread_join(pthread_t thread, void **result)
{
    ++join_calls;
    if (scenario_is("daemon-worker") && join_calls == 1U)
    {
        /* The real watcher must terminate and join before worker shutdown.
         * SIGTERM is delivered only to this disposable CLI process. */
        if (raise(SIGTERM) != 0)
            _Exit(2);
        int rc = __real_pthread_join(thread, result);
        if (rc != 0)
            _Exit(2);
        fputs("fixture: watcher joined\n", stderr);
        return 0;
    }
    if ((scenario_is("daemon-worker") && join_calls == 2U) ||
        (join_calls == 1U &&
        (scenario_is("startup") || scenario_is("batch") ||
         scenario_is("watcher"))))
    {
        fputs("fixture: join EINVAL\n", stderr);
        return EINVAL;
    }
    return __real_pthread_join(thread, result);
}

void __wrap_free_config(Config *cfg)
{
    if (scanner_scenario())
    {
        const unsigned int admitted = scanner_saturation() ? QUEUE_SIZE : 2U;
        const unsigned int seen = admitted + (scanner_saturation() ? 1U : 0U);
        const int index = (int)(admitted % QUEUE_SIZE);
        fixture_require(scanner_enqueue_calls == seen && scanner_classify_calls == admitted,
                        "exact admissions and classifications");
        fixture_require(ctx.num_workers == 0 && ctx.efd[0] == -1 &&
                        atomic_load(&ctx.active_workers) == 0 &&
                        atomic_load(&ctx.producer_inflight) == 0 &&
                        atomic_load(&ctx.running) == 0 &&
                        atomic_load(&ctx.stop_signal) == 0 &&
                        atomic_load(&ctx.worker_error) == 1, "terminal ownership");
        fixture_require(lf_is_empty(&ctx.queues[0]) &&
                        atomic_load(&ctx.queues[0].head) == index &&
                        atomic_load(&ctx.queues[0].tail) == index, "exact drain");
        fixture_require(atomic_load(&ctx.metrics.events_seen) == seen &&
                        atomic_load(&ctx.metrics.events_enqueued) == admitted &&
                        atomic_load(&ctx.metrics.queue_backpressure_waits) == (scanner_saturation() ? 1UL : 0UL) &&
                        atomic_load(&ctx.metrics.dry_run_moves) == admitted - 1U &&
                        atomic_load(&ctx.metrics.move_failures) == 1 &&
                        atomic_load(&ctx.metrics.files_moved) == 0, "exact metrics");
        errno = 0;
        fixture_require(scanner_worker_fd >= 0 &&
                        fcntl(scanner_worker_fd, F_GETFD) == -1 && errno == EBADF,
                        "closed worker descriptor");
        fputs("fixture: scanner ownership verified\n", stderr);
    }
    fputs("fixture: free_config\n", stderr);
    __real_free_config(cfg);
}
