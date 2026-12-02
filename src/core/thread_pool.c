#define _GNU_SOURCE
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <poll.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <sys/eventfd.h>
#include <unistd.h>

#include "core/thread_pool.h"
#include "classifier/classifier.h"

static WorkerArgs args_storage[MAX_WORKERS];
static pthread_t threads_storage[MAX_WORKERS];
/* Lifecycle is caller-serialized; producers stop before join. */
static AppContext *pool_owner;
/* Track the actual started count independently of caller metadata. */
static int pool_live_count;
static int join_pending[MAX_WORKERS];
static int join_terminal_error[MAX_WORKERS];

#ifdef FC_TESTING
static int test_eventfd_fail_after = -1;
static int test_pthread_fail_after = -1;
static int test_join_fail_after = -1;
static int test_terminal_join_after = -1;
static unsigned int test_terminal_join_attempts;
static int test_notify_fail_after = -1;
static unsigned int test_notify_interruptions;
static unsigned int test_notify_write_attempts;
/* Wait injection is local to the calling test thread, never shared by workers. */
static _Thread_local unsigned int test_wait_poll_interruptions;
static _Thread_local unsigned int test_wait_read_interruptions;
static _Thread_local unsigned int test_wait_poll_attempts;
static _Thread_local unsigned int test_wait_read_attempts;
/* Exclusive single-worker fixture: configure before start, observe after join. */
static int test_live_wait_enabled;
static unsigned int test_live_wait_poll_interruptions;
static unsigned int test_live_wait_read_interruptions;
static unsigned int test_live_wait_poll_attempts;
static unsigned int test_live_wait_read_attempts;
static int test_live_wait_result;
static pthread_mutex_t test_gate_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t test_gate_cond = PTHREAD_COND_INITIALIZER;
static int test_gate_enabled;
static int test_gate_entered;
static atomic_int test_waiting_for_producer;

int fc_test_worker_waiting_for_producer(void)
{
    return atomic_load(&test_waiting_for_producer);
}

void fc_test_fail_eventfd_after(int successful_calls)
{
    test_eventfd_fail_after = successful_calls;
}

void fc_test_fail_pthread_create_after(int successful_calls)
{
    test_pthread_fail_after = successful_calls;
}

void fc_test_fail_pthread_join_after(int successful_calls)
{
    test_join_fail_after = successful_calls;
}

void fc_test_arm_terminal_join_error(int successful_calls)
{
    test_terminal_join_after = successful_calls;
    test_terminal_join_attempts = 0U;
}

unsigned int fc_test_terminal_join_attempts(void)
{
    return test_terminal_join_attempts;
}

void fc_test_fail_notify_after(int successful_calls)
{
    test_notify_fail_after = successful_calls;
}

void fc_test_pause_worker_before_process(void)
{
    (void)pthread_mutex_lock(&test_gate_mutex);
    test_gate_enabled = 1;
    test_gate_entered = 0;
    (void)pthread_mutex_unlock(&test_gate_mutex);
}

int fc_test_wait_for_worker_pause(int timeout_ms)
{
    struct timespec deadline;
    int wait_error = 0;

    if (timeout_ms < 0 || clock_gettime(CLOCK_REALTIME, &deadline) != 0)
        return -1;

    deadline.tv_sec += timeout_ms / 1000;
    deadline.tv_nsec += (long)(timeout_ms % 1000) * 1000000L;
    if (deadline.tv_nsec >= 1000000000L) {
        deadline.tv_sec++;
        deadline.tv_nsec -= 1000000000L;
    }

    (void)pthread_mutex_lock(&test_gate_mutex);
    while (!test_gate_entered && wait_error == 0)
        wait_error = pthread_cond_timedwait(&test_gate_cond,
                                            &test_gate_mutex, &deadline);
    (void)pthread_mutex_unlock(&test_gate_mutex);

    if (wait_error != 0) {
        errno = wait_error;
        return -1;
    }
    return 0;
}

void fc_test_release_worker(void)
{
    (void)pthread_mutex_lock(&test_gate_mutex);
    test_gate_enabled = 0;
    (void)pthread_cond_broadcast(&test_gate_cond);
    (void)pthread_mutex_unlock(&test_gate_mutex);
}

static void test_worker_gate(void)
{
    (void)pthread_mutex_lock(&test_gate_mutex);
    if (test_gate_enabled) {
        test_gate_entered = 1;
        (void)pthread_cond_broadcast(&test_gate_cond);
        while (test_gate_enabled)
            (void)pthread_cond_wait(&test_gate_cond, &test_gate_mutex);
    }
    (void)pthread_mutex_unlock(&test_gate_mutex);
}
#endif

static int create_worker_eventfd(void)
{
#ifdef FC_TESTING
    if (test_eventfd_fail_after == 0)
    {
        test_eventfd_fail_after = -1;
        errno = EMFILE;
        return -1;
    }
    if (test_eventfd_fail_after > 0)
        test_eventfd_fail_after--;
#endif
    return eventfd(0, EFD_CLOEXEC | EFD_NONBLOCK);
}

static int create_worker_thread(pthread_t *thread, void *(*entry)(void *),
                                void *arg)
{
#ifdef FC_TESTING
    if (test_pthread_fail_after == 0)
    {
        test_pthread_fail_after = -1;
        return EAGAIN;
    }
    if (test_pthread_fail_after > 0)
        test_pthread_fail_after--;
#endif
    return pthread_create(thread, NULL, entry, arg);
}


/* A wakeup is required even during shutdown; do not suppress it based on
 * running/stop flags. Bound interrupted writes on the owned eventfd. */
static int write_worker_notification(int fd)
{
    enum { MAX_ATTEMPTS = 3 };
    const uint64_t increment = 1;
    for (int attempt = 0; attempt < MAX_ATTEMPTS; ++attempt)
    {
        ssize_t written;
#ifdef FC_TESTING
        ++test_notify_write_attempts;
        if (test_notify_interruptions != 0)
        {
            --test_notify_interruptions;
            errno = EINTR;
            written = -1;
        }
        else
#endif
        {
            written = write(fd, &increment, sizeof(increment));
        }
        if (written == (ssize_t)sizeof(increment))
            return 0;
        if (written < 0 && errno == EINTR)
            continue;
        /* A saturated eventfd is already readable; a wakeup is pending. */
        if (written < 0 && errno == EAGAIN)
            return 0;
        if (written >= 0)
            errno = EIO;
        return -1;
    }
    return -1; /* Preserve EINTR after the final interrupted attempt. */
}

#ifdef FC_TESTING
/* Exclusive fixture: the controlling thread is the sole notifier.
 * Configure before notify/join; reset after observing attempts. */
void fc_test_arm_worker_notify_interruptions(unsigned int interruptions)
{
    test_notify_interruptions = interruptions;
    test_notify_write_attempts = 0;
}

unsigned int fc_test_worker_notify_write_attempts(void)
{
    return test_notify_write_attempts;
}

/* Exclusive fixture; no concurrent notify callers during configuration. */
int fc_test_worker_notify_retry(int fd, unsigned int interruptions,
                                unsigned int *attempts)
{
    test_notify_interruptions = interruptions;
    test_notify_write_attempts = 0;
    int result = write_worker_notification(fd);
    int saved_errno = errno;
    *attempts = test_notify_write_attempts;
    test_notify_interruptions = 0;
    errno = saved_errno;
    return result;
}
#endif

int notify_worker(AppContext *ctx, int worker_index)
{
    if (!ctx || ctx != pool_owner ||
        ctx->num_workers < 1 || ctx->num_workers > MAX_WORKERS ||
        ctx->num_workers != pool_live_count ||
        worker_index < 0 || worker_index >= ctx->num_workers ||
        ctx->efd[worker_index] < 0 || join_terminal_error[worker_index])
    {
        errno = EINVAL;
        return -1;
    }

#ifdef FC_TESTING
    if (test_notify_fail_after == 0) {
        test_notify_fail_after = -1;
        errno = EIO;
        return -1;
    }
    if (test_notify_fail_after > 0)
        test_notify_fail_after--;
#endif

    return write_worker_notification(ctx->efd[worker_index]);
}

static int worker_poll_once(struct pollfd *descriptor)
{
#ifdef FC_TESTING
    ++test_wait_poll_attempts;
    if (test_wait_poll_interruptions != 0)
    {
        --test_wait_poll_interruptions;
        errno = EINTR;
        return -1;
    }
#endif
    return poll(descriptor, 1, 250);
}

static ssize_t worker_read_once(int fd, uint64_t *counter)
{
#ifdef FC_TESTING
    ++test_wait_read_attempts;
    if (test_wait_read_interruptions != 0)
    {
        --test_wait_read_interruptions;
        errno = EINTR;
        return -1;
    }
#endif
    return read(fd, counter, sizeof(*counter));
}

/* A retry batch is bounded, not a wall-clock deadline. Exhausted EINTR is
 * a nonfatal recheck: the outer worker loop inspects the queue and running
 * again, and a notification not read remains pending on the eventfd.
 * Never exit a consumer solely because a signal interrupted its wait. */
static int wait_for_work(int event_fd)
{
    enum { MAX_ATTEMPTS = 3 };
    struct pollfd descriptor = {
        .fd = event_fd,
        .events = POLLIN,
        .revents = 0,
    };

    int ready = -1;
    for (int attempt = 0; attempt < MAX_ATTEMPTS; ++attempt)
    {
        descriptor.revents = 0;
        ready = worker_poll_once(&descriptor);
        if (ready >= 0 || errno != EINTR)
            break;
    }
    if (ready < 0)
        return errno == EINTR ? 0 : -1;
    if (ready == 0)
        return 0;
    if (descriptor.revents & (POLLERR | POLLHUP | POLLNVAL))
    {
        errno = EBADF;
        return -1;
    }
    if (!(descriptor.revents & POLLIN))
        return 0;

    uint64_t counter;
    ssize_t count = -1;
    for (int attempt = 0; attempt < MAX_ATTEMPTS; ++attempt)
    {
        count = worker_read_once(event_fd, &counter);
        if (count >= 0 || errno != EINTR)
            break;
    }
    if (count == (ssize_t)sizeof(counter))
        return 1;
    if (count < 0 && (errno == EINTR || errno == EAGAIN))
        return 0;
    if (count >= 0)
        errno = EIO;
    return -1;
}

#ifdef FC_TESTING
/* Configure only with no pool live. The fixture starts exactly one worker. */
void fc_test_arm_live_worker_wait(unsigned int poll_interruptions,
                                  unsigned int read_interruptions)
{
    test_live_wait_poll_interruptions = poll_interruptions;
    test_live_wait_read_interruptions = read_interruptions;
    test_live_wait_poll_attempts = 0;
    test_live_wait_read_attempts = 0;
    test_live_wait_result = -2;
    test_live_wait_enabled = 1;
}

/* Observe and disarm only after joining the sole fixture worker. */
int fc_test_finish_live_worker_wait(unsigned int *poll_attempts,
                                    unsigned int *read_attempts)
{
    *poll_attempts = test_live_wait_poll_attempts;
    *read_attempts = test_live_wait_read_attempts;
    test_live_wait_enabled = 0;
    return test_live_wait_result;
}

/* Non-NULL outputs; fixture runs on its own thread, never owns the fd. */
int fc_test_worker_wait_retry(int fd, unsigned int poll_interruptions,
                              unsigned int read_interruptions,
                              unsigned int *poll_attempts,
                              unsigned int *read_attempts)
{
    test_wait_poll_interruptions = poll_interruptions;
    test_wait_read_interruptions = read_interruptions;
    test_wait_poll_attempts = 0;
    test_wait_read_attempts = 0;
    int result = wait_for_work(fd);
    int saved_errno = errno;
    *poll_attempts = test_wait_poll_attempts;
    *read_attempts = test_wait_read_attempts;
    test_wait_poll_interruptions = 0;
    test_wait_read_interruptions = 0;
    errno = saved_errno;
    return result;
}
#endif

/* Display untrusted path bytes as printable ASCII without changing the path.
 * Escape backslash too, so a literal escape-like filename is distinguishable.
 * Caller holds the stderr stream lock for the complete diagnostic record. */
static void print_path_for_diagnostic(const char *path)
{
    static const char hex[] = "0123456789ABCDEF";
    for (const unsigned char *p = (const unsigned char *)path; *p; ++p)
    {
        if (*p >= 0x20 && *p <= 0x7e && *p != '\\')
            (void)fputc(*p, stderr);
        else
        {
            (void)fputs("\\x", stderr);
            (void)fputc(hex[*p >> 4], stderr);
            (void)fputc(hex[*p & 0x0f], stderr);
        }
    }
}

static void print_worker_diagnostic(const char *label, const char *source,
                                    const char *destination, int failed, int error)
{
    flockfile(stderr);
    (void)fputs(label, stderr);
    print_path_for_diagnostic(source);
    (void)fputs(" -> ", stderr);
    print_path_for_diagnostic(destination);
    if (failed)
        (void)fprintf(stderr, " (errno=%d)", error);
    (void)fputc('\n', stderr);
    funlockfile(stderr);
}

static void reject_worker_event(AppContext *ctx)
{
    fputs("Worker rejected invalid event or classification\n", stderr);
    atomic_fetch_add(&ctx->metrics.move_failures, 1);
    atomic_store(&ctx->worker_error, 1);
    atomic_store(&ctx->running, 0);
}

static void process_event(AppContext *ctx, const FileEvent *event)
{
    /* Preview-only containment also applies to direct worker callers.
     * Refuse before classification; never dispatch a destructive mover. */
    if (!atomic_load(&ctx->dry_run))
    {
        fputs("FS-01B: worker refused non-preview event\n", stderr);
        atomic_fetch_add(&ctx->metrics.move_failures, 1);
        atomic_store(&ctx->worker_error, 1);
        atomic_store(&ctx->running, 0);
        return;
    }

    if (event->path[0] == '\0' ||
        !memchr(event->path, '\0', sizeof(event->path)))
    {
        reject_worker_event(ctx);
        return;
    }

    const char *folder = NULL;
    ClassifierRouteStatus route = classify_checked(&ctx->classifier, event->path, &folder);
    if ((route != CLASSIFIER_ROUTE_FOUND && route != CLASSIFIER_ROUTE_FALLBACK) ||
        !folder || folder[0] == '\0')
    {
        reject_worker_event(ctx);
        return;
    }

    print_worker_diagnostic("Would move: ", event->path, folder, 0, 0);
    atomic_fetch_add(&ctx->metrics.dry_run_moves, 1);
}

static void *worker(void *arg)
{
    WorkerArgs *worker_args = arg;
    AppContext *ctx = worker_args->ctx;
    LFQueue *queue = worker_args->queue;
#ifdef FC_TESTING
    int test_first_wait = test_live_wait_enabled;
#endif

    for (;;)
    {
        FileEvent event;
        int dequeued = lf_dequeue(queue, &event);
        if (!dequeued && !atomic_load(&ctx->running))
        {
            if (!atomic_load(&ctx->producer_inflight))
            {
                /* The initial empty observation can precede a last publication.
                 * After observing cancellation and no registered producer,
                 * acquire the queue again before allowing consumer exit. */
                dequeued = lf_dequeue(queue, &event);
                if (!dequeued)
                    break;
            }
#ifdef FC_TESTING
            else
                atomic_fetch_or(&test_waiting_for_producer,
                                1 << (worker_args - args_storage));
#endif
        }
        if (dequeued)
        {
            atomic_fetch_add(&ctx->active_workers, 1);
#ifdef FC_TESTING
            test_worker_gate();
#endif
            process_event(ctx, &event);
            atomic_fetch_sub(&ctx->active_workers, 1);
            continue;
        }

        /* A cancelled consumer with a producer in flight uses the existing
         * bounded poll interval, including when publication is abandoned. */
        int wait_result;
#ifdef FC_TESTING
        if (test_first_wait)
        {
            /* Caller can enqueue and notify before the first real wait.
             * The existing gate is released before this worker proceeds. */
            test_worker_gate();
            wait_result = fc_test_worker_wait_retry(worker_args->efd,
                                test_live_wait_poll_interruptions,
                                test_live_wait_read_interruptions,
                                &test_live_wait_poll_attempts,
                                &test_live_wait_read_attempts);
            test_live_wait_result = wait_result;
            test_first_wait = 0;
        }
        else
#endif
            wait_result = wait_for_work(worker_args->efd);
        if (wait_result < 0)
        {
            atomic_store(&ctx->worker_error, 1);
            atomic_store(&ctx->running, 0);
            break;
        }
    }

    return NULL;
}

/* Slots retain their original indices until every join is confirmed.
 * A real pthread_join error is terminal for that slot: retrying an unknown
 * pthread_t lifetime is not supported. Test-only pre-call refusal is retryable. */
static int shutdown_owned_workers(AppContext *ctx)
{
    atomic_store(&ctx->running, 0);
    int saved_errno = 0;
    int remaining = 0;

    for (int i = 0; i < pool_live_count; i++)
    {
        if (join_pending[i] && !join_terminal_error[i] &&
            notify_worker(ctx, i) != 0 && saved_errno == 0)
            saved_errno = errno;
    }

    for (int i = 0; i < pool_live_count; i++)
    {
        if (!join_pending[i])
            continue;

        int join_error = join_terminal_error[i];
        if (join_error == 0)
        {
#ifdef FC_TESTING
            if (test_join_fail_after == 0)
            {
                test_join_fail_after = -1;
                join_error = EBUSY; /* Deliberately do not call pthread_join. */
            }
            else
            {
                if (test_join_fail_after > 0)
                    test_join_fail_after--;
#endif
                /* Model an error returned from the join boundary without
                 * invoking pthread_join on an invalid thread identifier. */
#ifdef FC_TESTING
                ++test_terminal_join_attempts;
                if (test_terminal_join_after == 0)
                {
                    test_terminal_join_after = -1;
                    join_error = EINVAL;
                }
                else
                {
                    if (test_terminal_join_after > 0)
                        test_terminal_join_after--;
#endif
                    join_error = pthread_join(threads_storage[i], NULL);
#ifdef FC_TESTING
                }
#endif
                if (join_error != 0)
                    join_terminal_error[i] = join_error;
#ifdef FC_TESTING
            }
#endif
        }
        if (join_error != 0)
        {
            remaining++;
            if (saved_errno == 0)
                saved_errno = join_error;
            continue;
        }

        join_pending[i] = 0;
        /* On Linux close is not retried, even after an error. */
        if (close(ctx->efd[i]) != 0 && saved_errno == 0)
            saved_errno = errno;
        ctx->efd[i] = -1;
    }

    if (remaining == 0)
    {
        ctx->num_workers = 0;
        pool_live_count = 0;
        pool_owner = NULL;
    }
    if (atomic_load(&ctx->worker_error) != 0 && saved_errno == 0)
        saved_errno = EIO;
    if (saved_errno != 0)
    {
        errno = saved_errno;
        return -1;
    }
    return 0;
}

int start_workers(AppContext *ctx, int num_threads)
{
    if (!ctx || num_threads < 1 || num_threads > MAX_WORKERS)
    {
        errno = EINVAL;
        return -1;
    }

    if (pool_owner != NULL || ctx->num_workers != 0)
    {
        errno = EBUSY;
        return -1;
    }
    if (!atomic_load(&ctx->dry_run))
    {
        errno = EPERM;
        return -1;
    }
    pool_owner = ctx;
    pool_live_count = 0;
    memset(join_pending, 0, sizeof(join_pending));
    memset(join_terminal_error, 0, sizeof(join_terminal_error));
    atomic_store(&ctx->active_workers, 0);
    atomic_store(&ctx->producer_inflight, 0);
#ifdef FC_TESTING
    atomic_store(&test_waiting_for_producer, 0);
#endif
    atomic_store(&ctx->worker_error, 0);
    ctx->num_workers = 0;
    for (int i = 0; i < MAX_WORKERS; i++)
        ctx->efd[i] = -1;

    for (int i = 0; i < num_threads; i++)
    {
        int event_fd = create_worker_eventfd();
        if (event_fd < 0)
        {
            int saved_errno = errno;
            (void)shutdown_owned_workers(ctx);
            errno = saved_errno;
            return -1;
        }

        ctx->efd[i] = event_fd;
        args_storage[i].queue = &ctx->queues[i];
        args_storage[i].ctx = ctx;
        args_storage[i].efd = event_fd;

        int create_error = create_worker_thread(&threads_storage[i],
                                                worker, &args_storage[i]);
        if (create_error != 0)
        {
            close(event_fd);
            ctx->efd[i] = -1;
            (void)shutdown_owned_workers(ctx);
            errno = create_error;
            return -1;
        }

        join_pending[i] = 1;
        ctx->num_workers = i + 1;
        pool_live_count = i + 1;
    }

    return 0;
}

int join_workers(AppContext *ctx)
{
    if (!ctx || ctx->num_workers < 0 || ctx->num_workers > MAX_WORKERS)
    {
        errno = EINVAL;
        return -1;
    }

    if ((pool_owner != NULL && pool_owner != ctx) ||
        (pool_owner == NULL && ctx->num_workers != 0) ||
        (pool_owner == ctx && (ctx->num_workers == 0 ||
                               ctx->num_workers != pool_live_count)))
    {
        errno = EBUSY;
        return -1;
    }

    return shutdown_owned_workers(ctx);
}
