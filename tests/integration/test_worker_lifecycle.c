#define _POSIX_C_SOURCE 200809L

#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdatomic.h>
#include <stdint.h>
#include <unistd.h>
#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <sys/eventfd.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <stdlib.h>

#include "classifier/classifier.h"
#include "core/context.h"
#include "core/thread_pool.h"
#include "utils/hashmap.h"

typedef struct
{
    AppContext *ctx;
    atomic_int started;
    atomic_int finished;
    int result;
    int error_code;
} JoinArgs;

static void *join_workers_entry(void *opaque)
{
    JoinArgs *args = opaque;
    atomic_store(&args->started, 1);
    errno = 0;
    args->result = join_workers(args->ctx);
    args->error_code = errno;
    atomic_store(&args->finished, 1);
    return NULL;
}

static void sleep_milliseconds(long milliseconds)
{
    struct timespec delay = {
        .tv_sec = milliseconds / 1000,
        .tv_nsec = (milliseconds % 1000) * 1000000L,
    };
    while (nanosleep(&delay, &delay) != 0 && errno == EINTR)
        ;
}

/* Use real disposable eventfd, no consumer racing counter reads.
 * Only interruptions are synthetic; actual write/read and saturation are real. */
static void test_bounded_notify_retry(void)
{
    int fd = eventfd(0, EFD_CLOEXEC | EFD_NONBLOCK);
    assert(fd >= 0);
    for (unsigned int interrupted = 0; interrupted <= 4; ++interrupted)
    {
        unsigned int attempts = 99;
        uint64_t counter = 0;
        errno = 0;
        int result = fc_test_worker_notify_retry(fd, interrupted, &attempts);
        if (interrupted < 3)
        {
            assert(result == 0 && attempts == interrupted + 1);
            assert(read(fd, &counter, sizeof(counter)) == (ssize_t)sizeof(counter));
            assert(counter == 1);
        }
        else
        {
            assert(result == -1 && errno == EINTR && attempts == 3);
        }
        errno = 0;
        assert(read(fd, &counter, sizeof(counter)) == -1 && errno == EAGAIN);
    }

    const uint64_t limit = UINT64_MAX - 1;
    assert(write(fd, &limit, sizeof(limit)) == (ssize_t)sizeof(limit));
    unsigned int attempts = 0;
    assert(fc_test_worker_notify_retry(fd, 2, &attempts) == 0 && attempts == 3);
    uint64_t counter = 0;
    assert(read(fd, &counter, sizeof(counter)) == (ssize_t)sizeof(counter));
    assert(counter == limit);
    assert(fc_test_worker_notify_retry(fd, 0, &attempts) == 0 && attempts == 1);
    assert(read(fd, &counter, sizeof(counter)) == (ssize_t)sizeof(counter));
    assert(counter == 1);
    assert(close(fd) == 0);
    errno = 0;
    assert(fc_test_worker_notify_retry(-1, 0, &attempts) == -1);
    assert(errno == EBADF && attempts == 1);
}

/* Exercise the public notifier and join on a real worker held after dequeue.
 * Only write EINTR is injected; the consumer never writes its eventfd. */
static void test_notify_retry_lifecycle(AppContext *ctx)
{
    const unsigned int interruptions[] = {0, 1, 2, 4};
    for (size_t i = 0; i < sizeof(interruptions) / sizeof(interruptions[0]); ++i)
    {
        unsigned int count = interruptions[i];
        unsigned long before = atomic_load(&ctx->metrics.dry_run_moves);
        unsigned long moved = atomic_load(&ctx->metrics.files_moved);
        unsigned long failures = atomic_load(&ctx->metrics.move_failures);
        atomic_store(&ctx->running, 1);
        lf_init(&ctx->queues[0]);
        FileEvent event = {0};
        event.type = FILE_FOUND;
        assert(snprintf(event.path, sizeof(event.path),
                        "/tmp/fc-notify-retry-first") > 0);
        fc_test_pause_worker_before_process();
        assert(lf_enqueue(&ctx->queues[0], &event) == 1);
        assert(start_workers(ctx, 1) == 0);
        assert(fc_test_wait_for_worker_pause(2000) == 0);
        assert(atomic_load(&ctx->active_workers) == 1);
        int fd = ctx->efd[0];
        struct pollfd descriptor = {.fd = fd, .events = POLLIN};
        assert(poll(&descriptor, 1, 0) == 0);
        assert(snprintf(event.path, sizeof(event.path),
                        "/tmp/fc-notify-retry-second") > 0);
        assert(lf_enqueue(&ctx->queues[0], &event) == 1);

        fc_test_arm_worker_notify_interruptions(count);
        errno = 0;
        int result = notify_worker(ctx, 0);
        if (count < 3)
        {
            assert(result == 0);
            assert(fc_test_worker_notify_write_attempts() == count + 1);
            assert(poll(&descriptor, 1, 0) == 1 && descriptor.revents == POLLIN);
        }
        else
        {
            assert(result == -1 && errno == EINTR);
            assert(fc_test_worker_notify_write_attempts() == 3);
            assert(poll(&descriptor, 1, 0) == 0);
        }
        assert(atomic_load(&ctx->running) == 1);
        assert(!lf_is_empty(&ctx->queues[0]));

        /* Even a failed shutdown wake must report the error and still drain,
         * join and release ownership. Never read the consumer's counter. */
        fc_test_arm_worker_notify_interruptions(count);
        fc_test_release_worker();
        errno = 0;
        result = join_workers(ctx);
        if (count < 3)
        {
            assert(result == 0);
            assert(fc_test_worker_notify_write_attempts() == count + 1);
        }
        else
        {
            assert(result == -1 && errno == EINTR);
            assert(fc_test_worker_notify_write_attempts() == 3);
        }
        fc_test_arm_worker_notify_interruptions(0);
        assert(ctx->num_workers == 0 && ctx->efd[0] == -1);
        assert(atomic_load(&ctx->running) == 0);
        assert(atomic_load(&ctx->active_workers) == 0);
        assert(atomic_load(&ctx->worker_error) == 0);
        assert(lf_is_empty(&ctx->queues[0]));
        assert(atomic_load(&ctx->metrics.dry_run_moves) == before + 2);
        assert(atomic_load(&ctx->metrics.files_moved) == moved);
        assert(atomic_load(&ctx->metrics.move_failures) == failures);
        errno = 0;
        assert(fcntl(fd, F_GETFD) == -1 && errno == EBADF);

        atomic_store(&ctx->running, 1);
        assert(start_workers(ctx, 1) == 0);
        assert(join_workers(ctx) == 0);
        assert(ctx->num_workers == 0 && ctx->efd[0] == -1);
        assert(atomic_load(&ctx->metrics.dry_run_moves) == before + 2);
    }
}

/* Real nonblocking eventfd; only EINTR is synthetic. A recheck must
 * leave readiness pending, not lose the counter or report a fatal error. */
static void test_bounded_wait_retry(void)
{
    int fd = eventfd(0, EFD_CLOEXEC | EFD_NONBLOCK);
    assert(fd >= 0);
    const uint64_t increment = 7;
    for (unsigned int p = 0; p <= 4; ++p)
    {
        for (unsigned int q = 0; q <= 4; ++q)
        {
            assert(write(fd, &increment, sizeof(increment)) ==
                   (ssize_t)sizeof(increment));
            unsigned int poll_attempts = 99, read_attempts = 99;
            int result = fc_test_worker_wait_retry(fd, p, q,
                                &poll_attempts, &read_attempts);
            assert(poll_attempts == (p < 3 ? p + 1 : 3));
            assert(read_attempts == (p >= 3 ? 0 : q < 3 ? q + 1 : 3));
            uint64_t counter = 0;
            if (p >= 3 || q >= 3)
            {
                assert(result == 0);
                assert(read(fd, &counter, sizeof(counter)) ==
                       (ssize_t)sizeof(counter));
                assert(counter == increment);
                /* A fresh pending notification can be consumed normally. */
                assert(write(fd, &increment, sizeof(increment)) ==
                       (ssize_t)sizeof(increment));
                assert(fc_test_worker_wait_retry(fd, 0, 0,
                           &poll_attempts, &read_attempts) == 1);
                assert(poll_attempts == 1 && read_attempts == 1);
            }
            else
                assert(result == 1);
            errno = 0;
            assert(read(fd, &counter, sizeof(counter)) == -1 &&
                   errno == EAGAIN);
        }
    }

    unsigned int poll_attempts = 99, read_attempts = 99;
    assert(fc_test_worker_wait_retry(fd, 0, 0,
                &poll_attempts, &read_attempts) == 0);
    assert(poll_attempts == 1 && read_attempts == 0);
    assert(close(fd) == 0);
    errno = 0;
    assert(fc_test_worker_wait_retry(fd, 0, 0,
                &poll_attempts, &read_attempts) == -1);
    assert(errno == EBADF && poll_attempts == 1 && read_attempts == 0);
}

/* The first wait is paused before any poll, with an empty queue.
 * Queue and notify while paused, then verify the real worker rechecks,
 * processes preview work, remains healthy, and accepts a second event. */
static void test_wait_retry_lifecycle(AppContext *ctx)
{
    const unsigned int cases[][2] = {
        {0, 0}, {1, 2}, {2, 1}, {4, 0}, {0, 4}, {4, 4}
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i)
    {
        unsigned int p = cases[i][0], q = cases[i][1];
        unsigned long before = atomic_load(&ctx->metrics.dry_run_moves);
        unsigned long moved = atomic_load(&ctx->metrics.files_moved);
        unsigned long failures = atomic_load(&ctx->metrics.move_failures);
        atomic_store(&ctx->running, 1);
        atomic_store(&ctx->dry_run, 1);
        lf_init(&ctx->queues[0]);
        fc_test_arm_live_worker_wait(p, q);
        fc_test_pause_worker_before_process();
        assert(start_workers(ctx, 1) == 0);
        assert(fc_test_wait_for_worker_pause(2000) == 0);
        assert(atomic_load(&ctx->active_workers) == 0);
        int fd = ctx->efd[0];
        struct pollfd descriptor = {.fd = fd, .events = POLLIN};
        assert(poll(&descriptor, 1, 0) == 0);

        FileEvent event = {0};
        event.type = FILE_FOUND;
        assert(snprintf(event.path, sizeof(event.path),
                        "/tmp/fc-wait-retry-first") > 0);
        assert(lf_enqueue(&ctx->queues[0], &event) == 1);
        assert(notify_worker(ctx, 0) == 0);
        assert(poll(&descriptor, 1, 0) == 1 && descriptor.revents == POLLIN);
        fc_test_release_worker();

        /* Require live progress before shutdown, not merely join-time drain. */
        for (int attempt = 0; attempt < 2000; ++attempt)
        {
            assert(atomic_load(&ctx->running) == 1);
            assert(atomic_load(&ctx->worker_error) == 0);
            if (atomic_load(&ctx->metrics.dry_run_moves) == before + 1 &&
                atomic_load(&ctx->active_workers) == 0)
                break;
            sleep_milliseconds(1);
        }
        assert(atomic_load(&ctx->metrics.dry_run_moves) == before + 1);
        assert(atomic_load(&ctx->active_workers) == 0);
        assert(atomic_load(&ctx->running) == 1);
        assert(atomic_load(&ctx->worker_error) == 0);
        assert(lf_is_empty(&ctx->queues[0]));

        assert(snprintf(event.path, sizeof(event.path),
                        "/tmp/fc-wait-retry-second") > 0);
        assert(lf_enqueue(&ctx->queues[0], &event) == 1);
        assert(notify_worker(ctx, 0) == 0);
        assert(join_workers(ctx) == 0);
        unsigned int poll_attempts = 99, read_attempts = 99;
        int result = fc_test_finish_live_worker_wait(&poll_attempts, &read_attempts);
        assert(result == (p >= 3 || q >= 3 ? 0 : 1));
        assert(poll_attempts == (p < 3 ? p + 1 : 3));
        assert(read_attempts == (p >= 3 ? 0 : q < 3 ? q + 1 : 3));
        assert(ctx->num_workers == 0 && ctx->efd[0] == -1);
        assert(atomic_load(&ctx->running) == 0);
        assert(atomic_load(&ctx->active_workers) == 0);
        assert(atomic_load(&ctx->worker_error) == 0);
        assert(lf_is_empty(&ctx->queues[0]));
        assert(atomic_load(&ctx->metrics.dry_run_moves) == before + 2);
        assert(atomic_load(&ctx->metrics.files_moved) == moved);
        assert(atomic_load(&ctx->metrics.move_failures) == failures);
        errno = 0;
        assert(fcntl(fd, F_GETFD) == -1 && errno == EBADF);

        atomic_store(&ctx->running, 1);
        assert(start_workers(ctx, 1) == 0);
        assert(join_workers(ctx) == 0);
        assert(ctx->num_workers == 0 && ctx->efd[0] == -1);
        assert(atomic_load(&ctx->worker_error) == 0);
        assert(atomic_load(&ctx->metrics.dry_run_moves) == before + 2);
    }
    puts("worker_wait_live=PASS cases=6 recheck=PASS drain=PASS restart=PASS");
}

static void test_join_ownership(AppContext *ctx)
{
    /* Fail each possible join position in a two-worker pool. The injection
     * occurs before the real join, so only this controlled retry is safe. */
    for (int failed = 0; failed < 2; ++failed)
    {
        atomic_store(&ctx->running, 1);
        lf_init(&ctx->queues[0]);
        lf_init(&ctx->queues[1]);
        assert(start_workers(ctx, 2) == 0);
        int retained = ctx->efd[failed];
        int released = ctx->efd[1-failed];
        fc_test_fail_pthread_join_after(failed);
        errno = 0;
        assert(join_workers(ctx) == -1 && errno == EBUSY);
        assert(ctx->num_workers == 2 && ctx->efd[failed] == retained);
        assert(ctx->efd[1-failed] == -1 && fcntl(retained, F_GETFD) >= 0);
        errno = 0;
        assert(fcntl(released, F_GETFD) == -1 && errno == EBADF);
        assert(start_workers(ctx, 1) == -1 && errno == EBUSY);
        /* Occupy the released descriptor to prove retry never closes it. */
        int replacement = eventfd(0, EFD_CLOEXEC | EFD_NONBLOCK);
        assert(replacement >= 0 && replacement != retained);
        if (replacement != released)
        {
            assert(dup2(replacement, released) == released);
            assert(close(replacement) == 0);
        }
        assert(join_workers(ctx) == 0);
        assert(ctx->num_workers == 0 && ctx->efd[failed] == -1);
        assert(fcntl(released, F_GETFD) >= 0);
        assert(close(released) == 0);
        errno = 0;
        assert(fcntl(retained, F_GETFD) == -1 && errno == EBADF);
    }

    /* Partial startup preserves the original creation error while retaining
     * the unconfirmed slot, and a controlled retry releases it. */
    atomic_store(&ctx->running, 1);
    lf_init(&ctx->queues[0]);
    lf_init(&ctx->queues[1]);
    fc_test_fail_pthread_create_after(2);
    fc_test_fail_pthread_join_after(1);
    errno = 0;
    assert(start_workers(ctx, 3) == -1 && errno == EAGAIN);
    assert(ctx->num_workers == 2 && ctx->efd[0] == -1 && ctx->efd[1] >= 0);
    int retained = ctx->efd[1];
    assert(fcntl(retained, F_GETFD) >= 0);
    assert(start_workers(ctx, 1) == -1 && errno == EBUSY);
    assert(join_workers(ctx) == 0);
    assert(ctx->num_workers == 0 && ctx->efd[1] == -1);
    errno = 0;
    assert(fcntl(retained, F_GETFD) == -1 && errno == EBADF);
    atomic_store(&ctx->running, 1);
    assert(start_workers(ctx, 1) == 0);
    assert(join_workers(ctx) == 0);
    puts("worker_join_ownership=PASS shutdown=2 partial_start=1 retry=3");
}

/* Run terminal cases in disposable children: ownership is deliberately
 * unreleasable. No real invalid pthread_t is constructed or retried. */
static void terminal_join_child(AppContext *ctx, int partial_start)
{
    static AppContext other;
    atomic_store(&ctx->running, 1);
    lf_init(&ctx->queues[0]);
    lf_init(&ctx->queues[1]);
    fc_test_arm_terminal_join_error(0);
    if (partial_start)
    {
        fc_test_fail_pthread_create_after(2);
        assert(start_workers(ctx, 3) == -1 && errno == EAGAIN);
    }
    else
    {
        assert(start_workers(ctx, 2) == 0);
        assert(join_workers(ctx) == -1 && errno == EINVAL);
    }

    assert(ctx->num_workers == 2);
    assert(atomic_load(&ctx->running) == 0);
    int retained = ctx->efd[0];
    assert(retained >= 0 && fcntl(retained, F_GETFD) >= 0);
    assert(ctx->efd[1] == -1);
    assert(fc_test_terminal_join_attempts() == 2U);
    assert(notify_worker(ctx, 0) == -1 && errno == EINVAL);
    assert(start_workers(ctx, 1) == -1 && errno == EBUSY);
    assert(start_workers(&other, 1) == -1 && errno == EBUSY);
    assert(join_workers(&other) == -1 && errno == EBUSY);
    for (int i = 0; i < 3; ++i)
    {
        assert(join_workers(ctx) == -1 && errno == EINVAL);
        assert(fc_test_terminal_join_attempts() == 2U);
        assert(ctx->num_workers == 2 && ctx->efd[0] == retained);
        assert(ctx->efd[1] == -1 && fcntl(retained, F_GETFD) >= 0);
    }
    _Exit(0); /* Kernel reclaims this disposable process's resources. */
}

static void test_terminal_join_ownership(AppContext *ctx)
{
    assert(ctx->num_workers == 0);
    for (int partial = 0; partial < 2; ++partial)
    {
        pid_t pid = fork();
        assert(pid >= 0);
        if (pid == 0)
            terminal_join_child(ctx, partial);
        int status = 0;
        pid_t result;
        do { result = waitpid(pid, &status, 0); }
        while (result < 0 && errno == EINTR);
        assert(result == pid && WIFEXITED(status) && WEXITSTATUS(status) == 0);
        assert(ctx->num_workers == 0);
    }
    puts("worker_terminal_join=PASS shutdown=1 partial_start=1 no_retry=6");
}

/* A real worker is held in flight across a synthetic pre-join refusal.
 * The controller is the sole lifecycle caller; the gate is synchronized. */
static void test_active_join_refusal(AppContext *ctx)
{
    atomic_store(&ctx->running, 1);
    lf_init(&ctx->queues[0]);
    unsigned long before = atomic_load(&ctx->metrics.dry_run_moves);
    FileEvent event = {0};
    event.type = FILE_FOUND;
    assert(snprintf(event.path, sizeof(event.path),
                    "/tmp/fc-active-join-refusal") > 0);
    fc_test_pause_worker_before_process();
    assert(lf_enqueue(&ctx->queues[0], &event) == 1);
    assert(start_workers(ctx, 1) == 0);
    assert(fc_test_wait_for_worker_pause(2000) == 0);
    assert(atomic_load(&ctx->active_workers) == 1);
    int fd = ctx->efd[0];

    fc_test_fail_pthread_join_after(0);
    assert(join_workers(ctx) == -1 && errno == EBUSY);
    assert(atomic_load(&ctx->running) == 0);
    assert(atomic_load(&ctx->active_workers) == 1);
    assert(ctx->num_workers == 1 && ctx->efd[0] == fd);
    assert(fcntl(fd, F_GETFD) >= 0);
    assert(start_workers(ctx, 1) == -1 && errno == EBUSY);
    assert(atomic_load(&ctx->metrics.dry_run_moves) == before);

    fc_test_release_worker();
    assert(join_workers(ctx) == 0);
    assert(ctx->num_workers == 0 && ctx->efd[0] == -1);
    assert(atomic_load(&ctx->active_workers) == 0);
    assert(atomic_load(&ctx->metrics.dry_run_moves) == before + 1);
    assert(lf_is_empty(&ctx->queues[0]));
    assert(fcntl(fd, F_GETFD) == -1 && errno == EBADF);
    puts("worker_active_join_refusal=PASS retained_live=1 drain=1 close=1");
}

/* Exercise real worker routing, not a synthetic classifier call.
 * Configure the map only before start and after join; never mutate a
 * borrowed map while a consumer is live. A failed route stops intake but
 * admitted records retain the existing per-event preview drain policy. */
static void test_worker_checked_routing(AppContext *ctx)
{
    char root[] = "/tmp/fc-worker-routing-XXXXXX";
    assert(mkdtemp(root) != NULL);
    char paths[3][256];
    const char *names[] = {"bad.jpg", "good.txt", "plain"};
    struct stat before[3], after;
    for (size_t i = 0; i < 3; ++i)
    {
        int n = snprintf(paths[i], sizeof(paths[i]), "%s/%s", root, names[i]);
        assert(n > 0 && (size_t)n < sizeof(paths[i]));
        int fd = open(paths[i], O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600);
        assert(fd >= 0 && write(fd, "keep", 4) == 4 && close(fd) == 0);
        assert(lstat(paths[i], &before[i]) == 0);
    }

    Classifier original = ctx->classifier;
    HashEntry entries[8] = {0};
    HashMap map;
    for (int scenario = 0; scenario < 5; ++scenario)
    {
        hashmap_init(&map, entries, 8);
        assert(hashmap_put(&map, ".jpg", "Images/") == 0);
        assert(hashmap_put(&map, ".txt", "Text/") == 0);
        /* Locate the real occupied slot, independent of the hash function. */
        HashEntry *bad = NULL;
        for (size_t i = 0; i < map.capacity; ++i)
            if (entries[i].used == 1 && strcmp(entries[i].key, ".jpg") == 0)
                bad = &entries[i];
        assert(bad != NULL);
        HashMap invalid = map;
        invalid.size = invalid.capacity + 1;
        switch (scenario)
        {
        case 0: memset(bad->value, 'x', sizeof(bad->value)); break;
        case 1: bad->used = 2; break;
        case 2: assert(hashmap_put(&map, ".jpg", "") == 0); break;
        default: break;
        }
        classifier_init(&ctx->classifier, scenario == 3 ? &invalid : &map, "Others/");
        unsigned char snapshot[sizeof(entries)];
        memcpy(snapshot, entries, sizeof(snapshot));
        const unsigned long dry = atomic_load(&ctx->metrics.dry_run_moves);
        const unsigned long failures = atomic_load(&ctx->metrics.move_failures);
        const unsigned long moved = atomic_load(&ctx->metrics.files_moved);
        atomic_store(&ctx->running, 1);
        atomic_store(&ctx->dry_run, 1);
        lf_init(&ctx->queues[0]);
        for (size_t i = 0; i < 3; ++i)
        {
            FileEvent event = {0};
            event.type = FILE_FOUND;
            int n = snprintf(event.path, sizeof(event.path), "%s", paths[i]);
            assert(n > 0 && (size_t)n < sizeof(event.path));
            assert(lf_enqueue(&ctx->queues[0], &event) == 1);
        }
        fc_test_pause_worker_before_process();
        assert(start_workers(ctx, 1) == 0);
        assert(fc_test_wait_for_worker_pause(2000) == 0);
        int worker_fd = ctx->efd[0];
        assert(worker_fd >= 0 && atomic_load(&ctx->running) == 1);
        /* Simulate the sole producer having passed its admission check while
         * the malformed first event is still held by the real worker. */
        if (scenario <= 1)
            atomic_store(&ctx->producer_inflight, 1);
        fc_test_release_worker();
        if (scenario <= 1)
        {
            for (int wait = 0; wait < 3000 &&
                 !fc_test_worker_waiting_for_producer(); ++wait)
                sleep_milliseconds(1);
            assert(fc_test_worker_waiting_for_producer());
            assert(atomic_load(&ctx->running) == 0);
            assert(atomic_load(&ctx->metrics.dry_run_moves) == dry + 2);
            assert(atomic_load(&ctx->metrics.move_failures) == failures + 1);
            assert(atomic_load(&ctx->active_workers) == 0);
            if (scenario == 0)
            {
                FileEvent late = {0};
                late.type = FILE_FOUND;
                int n = snprintf(late.path, sizeof(late.path), "%s", paths[1]);
                assert(n > 0 && (size_t)n < sizeof(late.path));
                assert(lf_enqueue(&ctx->queues[0], &late) == 1);
            }
            /* No notification: poll must drain late work or observe abandonment. */
            atomic_store(&ctx->producer_inflight, 0);
        }
        /* Observe worker error before controller shutdown, not merely the
         * running flag that join_workers itself clears. */
        const unsigned long rejected = scenario == 3 ? 2UL : scenario == 4 ? 0UL : 1UL;
        const unsigned long admitted = scenario == 0 ? 4UL : 3UL;
        for (int wait = 0; wait < 3000; ++wait)
        {
            if (atomic_load(&ctx->metrics.move_failures) == failures + rejected &&
                atomic_load(&ctx->metrics.dry_run_moves) == dry + admitted - rejected &&
                atomic_load(&ctx->active_workers) == 0 &&
                (!rejected || atomic_load(&ctx->running) == 0))
                break;
            sleep_milliseconds(1);
        }
        assert(atomic_load(&ctx->worker_error) == (rejected != 0));
        assert(atomic_load(&ctx->running) == (rejected == 0));
        assert(atomic_load(&ctx->metrics.move_failures) == failures + rejected);
        assert(atomic_load(&ctx->metrics.dry_run_moves) == dry + admitted - rejected);
        errno = 0;
        int joined = join_workers(ctx);
        if (rejected)
            assert(joined == -1 && errno == EIO);
        else
            assert(joined == 0);
        assert(ctx->num_workers == 0 && ctx->efd[0] == -1);
        assert(atomic_load(&ctx->active_workers) == 0);
        assert(lf_is_empty(&ctx->queues[0]));
        assert(atomic_load(&ctx->producer_inflight) == 0);
        assert(atomic_load(&ctx->queues[0].head) == (int)admitted);
        assert(atomic_load(&ctx->queues[0].tail) == (int)admitted);
        assert(atomic_load(&ctx->metrics.files_moved) == moved);
        errno = 0;
        assert(fcntl(worker_fd, F_GETFD) == -1 && errno == EBADF);
        assert(map.size == 2 && memcmp(snapshot, entries, sizeof(snapshot)) == 0);
        for (size_t i = 0; i < 3; ++i)
        {
            char bytes[5] = {0};
            int fd = open(paths[i], O_RDONLY | O_CLOEXEC);
            assert(fd >= 0 && read(fd, bytes, sizeof(bytes)) == 4);
            assert(memcmp(bytes, "keep", 4) == 0 && close(fd) == 0);
            assert(lstat(paths[i], &after) == 0);
            assert(before[i].st_dev == after.st_dev && before[i].st_ino == after.st_ino);
            assert(before[i].st_mode == after.st_mode && before[i].st_size == after.st_size);
        }
    }
    ctx->classifier = original;
    for (size_t i = 0; i < 3; ++i)
        assert(unlink(paths[i]) == 0);
    assert(rmdir(root) == 0);
    puts("worker_checked_routing=PASS corrupt=2 empty=1 invalid_map=1 recovery=1 late_admission=1 abandoned_admission=1");
}

int main(int argc, char **argv)
{
    const int focused = argc == 2 && strcmp(argv[1], "--join-ownership-only") == 0;
    if (argc != 1 && !focused)
        return EXIT_FAILURE;
    if (!focused)
    {
        test_bounded_wait_retry();
        test_bounded_notify_retry();
    }
    /* AppContext embeds large per-worker queues; keep it out of the small test stack. */
    static AppContext ctx;
    static HashEntry entries[64];
    hashmap_init(&ctx.cfg.ext_map, entries, 64);
    classifier_init(&ctx.classifier, &ctx.cfg.ext_map, "Others/");

    atomic_init(&ctx.running, 1);
    atomic_init(&ctx.active_workers, 0);
    atomic_init(&ctx.scanning_done, 0);
    atomic_init(&ctx.dry_run, 1);
    atomic_init(&ctx.worker_error, 0);
    atomic_init(&ctx.metrics.dry_run_moves, 0);
    atomic_init(&ctx.metrics.files_moved, 0);
    atomic_init(&ctx.metrics.move_failures, 0);

    if (focused)
    {
        test_join_ownership(&ctx);
        test_active_join_refusal(&ctx);
        test_worker_checked_routing(&ctx);
        puts("worker_join_concurrency=PASS");
        return EXIT_SUCCESS;
    }

    /* Invalid metadata must fail before indexing arrays or stopping the pool.
     * No worker or descriptor is live in these negative cases. */
    const int invalid_counts[] = {-1, MAX_WORKERS + 1};
    for (size_t i = 0; i < sizeof(invalid_counts) / sizeof(invalid_counts[0]); ++i)
    {
        ctx.num_workers = invalid_counts[i];
        ctx.efd[0] = -1;
        errno = 0;
        assert(notify_worker(&ctx, MAX_WORKERS) == -1 && errno == EINVAL);
        errno = 0;
        assert(notify_worker(&ctx, 0) == -1 && errno == EINVAL);
        errno = 0;
        assert(join_workers(&ctx) == -1 && errno == EINVAL);
        assert(ctx.num_workers == invalid_counts[i]);
        assert(atomic_load(&ctx.running) == 1);
        assert(ctx.efd[0] == -1);
    }
    ctx.num_workers = 0;
    errno = 0;
    assert(notify_worker(NULL, 0) == -1 && errno == EINVAL);
    errno = 0;
    assert(join_workers(NULL) == -1 && errno == EINVAL);
    errno = 0;
    assert(notify_worker(&ctx, 0) == -1 && errno == EINVAL);
    assert(join_workers(&ctx) == 0);
    assert(atomic_load(&ctx.running) == 0);

    atomic_store(&ctx.running, 1);
    fc_test_fail_eventfd_after(0);
    errno = 0;
    assert(start_workers(&ctx, 2) == -1);
    assert(errno == EMFILE);
    assert(ctx.num_workers == 0);
    for (int i = 0; i < MAX_WORKERS; i++)
        assert(ctx.efd[i] == -1);

    atomic_store(&ctx.running, 1);
    fc_test_fail_pthread_create_after(1);
    errno = 0;
    assert(start_workers(&ctx, 3) == -1);
    assert(errno == EAGAIN);
    assert(ctx.num_workers == 0);
    assert(atomic_load(&ctx.running) == 0);
    for (int i = 0; i < MAX_WORKERS; i++)
        assert(ctx.efd[i] == -1);

    atomic_store(&ctx.running, 1);
    errno = 0;
    assert(start_workers(&ctx, 0) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(start_workers(&ctx, MAX_WORKERS + 1) == -1);
    assert(errno == EINVAL);

    lf_init(&ctx.queues[0]);
    lf_init(&ctx.queues[1]);
    assert(start_workers(&ctx, 2) == 0);
    assert(ctx.num_workers == 2);
    int original_fd = ctx.efd[0];
    static AppContext other;
    atomic_init(&other.running, 1);
    atomic_init(&other.dry_run, 1);
    other.num_workers = 0;
    errno = 0;
    assert(start_workers(&ctx, 1) == -1 && errno == EBUSY);
    errno = 0;
    assert(start_workers(&other, 1) == -1 && errno == EBUSY);
    errno = 0;
    assert(join_workers(&other) == -1 && errno == EBUSY);
    other.num_workers = 1;
    other.efd[0] = original_fd;
    errno = 0;
    assert(notify_worker(&other, 0) == -1 && errno == EINVAL);
    errno = 0;
    assert(join_workers(&other) == -1 && errno == EBUSY);
    other.num_workers = 0;
    other.efd[0] = -1;
    assert(ctx.num_workers == 2 && ctx.efd[0] == original_fd);
    assert(atomic_load(&ctx.running) == 1 && atomic_load(&other.running) == 1);
    errno = 0;
    assert(notify_worker(&ctx, 2) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(notify_worker(&ctx, -1) == -1 && errno == EINVAL);
    errno = 0;
    assert(notify_worker(&ctx, MAX_WORKERS) == -1 && errno == EINVAL);

    /* A plausible but false live count must not permit partial join or
     * notification using inconsistent pool metadata. Workers do not read
     * this count; no producer is active during these serialized calls. */
    int second_fd = ctx.efd[1];
    const int mismatched_counts[] = {1, 3};
    for (size_t i = 0; i < sizeof(mismatched_counts) / sizeof(mismatched_counts[0]); ++i)
    {
        ctx.num_workers = mismatched_counts[i];
        errno = 0;
        assert(notify_worker(&ctx, 0) == -1 && errno == EINVAL);
        errno = 0;
        assert(join_workers(&ctx) == -1 && errno == EBUSY);
        assert(atomic_load(&ctx.running) == 1);
        assert(ctx.num_workers == mismatched_counts[i]);
        assert(ctx.efd[0] == original_fd && ctx.efd[1] == second_fd);
    }
    ctx.num_workers = 2;

    /* Queue many items before notifying: one eventfd wake drains the queue. */
    for (int i = 0; i < 32; i++)
    {
        FileEvent event;
        memset(&event, 0, sizeof(event));
        (void)snprintf(event.path, sizeof(event.path),
                       "/tmp/worker-lifecycle-%d.txt", i);
        event.type = FILE_FOUND;
        assert(lf_enqueue(&ctx.queues[i % 2], &event) == 1);
    }

    assert(notify_worker(&ctx, 0) == 0);
    assert(notify_worker(&ctx, 1) == 0);
    assert(join_workers(&ctx) == 0);
    assert(ctx.num_workers == 0);
    assert(atomic_load(&ctx.worker_error) == 0);
    assert(atomic_load(&ctx.metrics.dry_run_moves) == 32);
    assert(atomic_load(&ctx.active_workers) == 0);

    /* Ownership is released after successful join; a second context can start. */
    atomic_init(&other.active_workers, 0);
    atomic_init(&other.worker_error, 0);
    lf_init(&other.queues[0]);
    assert(start_workers(&other, 1) == 0);
    assert(join_workers(&other) == 0);
    assert(other.num_workers == 0);

    /* Empty workers must wake and join cleanly too. */
    atomic_store(&ctx.running, 1);
    assert(start_workers(&ctx, 1) == 0);
    assert(join_workers(&ctx) == 0);
    assert(atomic_load(&ctx.worker_error) == 0);

    /* A failed eventfd notification must be reported; shutdown must still join. */
    atomic_store(&ctx.running, 1);
    lf_init(&ctx.queues[0]);
    assert(start_workers(&ctx, 1) == 0);
    fc_test_fail_notify_after(0);
    errno = 0;
    assert(notify_worker(&ctx, 0) == -1);
    assert(errno == EIO);
    assert(join_workers(&ctx) == 0);
    assert(ctx.num_workers == 0);
    assert(atomic_load(&ctx.worker_error) == 0);

    /* A notification failure inside join must be returned even though
     * every worker is joined and ownership is released. */
    atomic_store(&ctx.running, 1);
    lf_init(&ctx.queues[0]);
    lf_init(&ctx.queues[1]);
    assert(start_workers(&ctx, 2) == 0);
    fc_test_fail_notify_after(0);
    errno = 0;
    assert(join_workers(&ctx) == -1 && errno == EIO);
    assert(ctx.num_workers == 0);
    assert(ctx.efd[0] == -1 && ctx.efd[1] == -1);
    assert(atomic_load(&ctx.running) == 0);
    assert(atomic_load(&ctx.active_workers) == 0);
    assert(atomic_load(&ctx.worker_error) == 0);
    atomic_store(&ctx.running, 1);
    assert(start_workers(&ctx, 1) == 0);
    assert(join_workers(&ctx) == 0);

    /*
     * Hold a worker after dequeue and active_workers++.
     * Shutdown must wait for in-flight processing rather than return early.
     */
    atomic_store(&ctx.running, 1);
    lf_init(&ctx.queues[0]);
    fc_test_pause_worker_before_process();
    assert(start_workers(&ctx, 1) == 0);

    FileEvent active_event;
    memset(&active_event, 0, sizeof(active_event));
    (void)snprintf(active_event.path, sizeof(active_event.path),
                   "/tmp/worker-active-shutdown.txt");
    active_event.type = FILE_FOUND;
    assert(lf_enqueue(&ctx.queues[0], &active_event) == 1);
    assert(notify_worker(&ctx, 0) == 0);
    assert(fc_test_wait_for_worker_pause(2000) == 0);
    assert(atomic_load(&ctx.active_workers) == 1);

    JoinArgs join_args = {.ctx = &ctx, .result = -2, .error_code = 0};
    atomic_init(&join_args.started, 0);
    atomic_init(&join_args.finished, 0);
    pthread_t shutdown_thread;
    assert(pthread_create(&shutdown_thread, NULL, join_workers_entry,
                          &join_args) == 0);

    for (int i = 0; i < 2000 &&
         (!atomic_load(&join_args.started) || atomic_load(&ctx.running) != 0); i++)
        sleep_milliseconds(1);
    assert(atomic_load(&join_args.started) == 1);
    assert(atomic_load(&ctx.running) == 0);
    sleep_milliseconds(50);
    assert(atomic_load(&join_args.finished) == 0);

    fc_test_release_worker();
    assert(pthread_join(shutdown_thread, NULL) == 0);
    assert(join_args.result == 0);
    assert(join_args.error_code == 0);
    assert(atomic_load(&join_args.finished) == 1);
    assert(atomic_load(&ctx.active_workers) == 0);
    assert(atomic_load(&ctx.metrics.dry_run_moves) == 33);
    assert(ctx.num_workers == 0);

    /* A malformed event must never reach classification, diagnostics or a mover.
       Preload disposable events before starting the consumer, then check drain. */
    atomic_store(&ctx.running, 1);
    lf_init(&ctx.queues[0]);
    FileEvent empty_event = {0};
    FileEvent unterminated_event = {0};
    memset(unterminated_event.path, 'x', sizeof(unterminated_event.path));
    assert(lf_enqueue(&ctx.queues[0], &empty_event) == 1);
    assert(lf_enqueue(&ctx.queues[0], &unterminated_event) == 1);
    assert(lf_enqueue(&ctx.queues[0], &active_event) == 1);
    assert(start_workers(&ctx, 1) == 0);
    errno = 0;
    assert(join_workers(&ctx) == -1 && errno == EIO);
    assert(atomic_load(&ctx.worker_error) == 1);
    assert(atomic_load(&ctx.metrics.move_failures) == 2);
    assert(atomic_load(&ctx.metrics.dry_run_moves) == 34);
    assert(atomic_load(&ctx.active_workers) == 0);
    assert(lf_is_empty(&ctx.queues[0]));

    /* Invalid classification must also fail before dry-run or move handling. */
    const char *invalid_folders[] = {NULL, ""};
    for (size_t i = 0; i < sizeof(invalid_folders) / sizeof(invalid_folders[0]); ++i)
    {
        classifier_init(&ctx.classifier, &ctx.cfg.ext_map, invalid_folders[i]);
        atomic_store(&ctx.running, 1);
        lf_init(&ctx.queues[0]);
        assert(lf_enqueue(&ctx.queues[0], &active_event) == 1);
        assert(start_workers(&ctx, 1) == 0);
        errno = 0;
        assert(join_workers(&ctx) == -1 && errno == EIO);
        assert(atomic_load(&ctx.worker_error) == 1);
        assert(atomic_load(&ctx.metrics.move_failures) == 3 + i);
        assert(atomic_load(&ctx.metrics.dry_run_moves) == 34);
    }
    classifier_init(&ctx.classifier, &ctx.cfg.ext_map, "Others/");

    /* Real eventfd saturation, not an injected errno. Hold the sole
     * consumer at the existing test gate before filling its counter. */
    atomic_store(&ctx.running, 1);
    lf_init(&ctx.queues[0]);
    const uint64_t moves_before = atomic_load(&ctx.metrics.dry_run_moves);
    fc_test_pause_worker_before_process();
    assert(lf_enqueue(&ctx.queues[0], &active_event) == 1);
    assert(start_workers(&ctx, 1) == 0);
    assert(fc_test_wait_for_worker_pause(2000) == 0);
    assert(atomic_load(&ctx.active_workers) == 1);

    const int saturated_fd = ctx.efd[0];
    const uint64_t limit = UINT64_MAX - UINT64_C(1);
    const uint64_t increment = 1;
    assert(write(saturated_fd, &limit, sizeof(limit)) == (ssize_t)sizeof(limit));
    errno = 0;
    assert(write(saturated_fd, &increment, sizeof(increment)) == -1 &&
           errno == EAGAIN);
    struct pollfd saturated = { .fd = saturated_fd, .events = POLLIN };
    assert(poll(&saturated, 1, 0) == 1 && (saturated.revents & POLLIN));
    assert(lf_enqueue(&ctx.queues[0], &active_event) == 1);
    assert(notify_worker(&ctx, 0) == 0);

    /* The counter remains saturated and the queued item remains pending. */
    errno = 0;
    assert(write(saturated_fd, &increment, sizeof(increment)) == -1 &&
           errno == EAGAIN);
    assert(!lf_is_empty(&ctx.queues[0]));
    fc_test_release_worker();

    /* Do not request shutdown until the live worker has processed both
     * items and consumed the saturated counter. Observe readiness only;
     * the test thread must not read or reset the worker's eventfd. */
    int drained_live = 0;
    for (int i = 0; i < 2000; ++i) {
        assert(atomic_load(&ctx.running) == 1);
        assert(atomic_load(&ctx.worker_error) == 0);
        saturated.revents = 0;
        int ready = poll(&saturated, 1, 0);
        assert(ready >= 0);
        assert(!(saturated.revents & (POLLERR | POLLHUP | POLLNVAL)));
        if (ready == 0 &&
            atomic_load(&ctx.metrics.dry_run_moves) == moves_before + 2 &&
            atomic_load(&ctx.active_workers) == 0) {
            drained_live = 1;
            break;
        }
        sleep_milliseconds(1);
    }
    assert(drained_live == 1);
    assert(lf_is_empty(&ctx.queues[0]));

    /* A new ordinary notification must be accepted after saturation clears.
     * This verifies continued processing, not wakeup latency: the worker
     * also has an existing bounded polling timeout. */
    assert(lf_enqueue(&ctx.queues[0], &active_event) == 1);
    assert(notify_worker(&ctx, 0) == 0);
    int recovered_live = 0;
    for (int i = 0; i < 2000; ++i) {
        assert(atomic_load(&ctx.running) == 1);
        assert(atomic_load(&ctx.worker_error) == 0);
        saturated.revents = 0;
        int ready = poll(&saturated, 1, 0);
        assert(ready >= 0);
        assert(!(saturated.revents & (POLLERR | POLLHUP | POLLNVAL)));
        if (ready == 0 &&
            atomic_load(&ctx.metrics.dry_run_moves) == moves_before + 3 &&
            atomic_load(&ctx.active_workers) == 0) {
            recovered_live = 1;
            break;
        }
        sleep_milliseconds(1);
    }
    assert(recovered_live == 1);
    assert(lf_is_empty(&ctx.queues[0]));
    assert(join_workers(&ctx) == 0);
    assert(ctx.num_workers == 0 && ctx.efd[0] == -1);
    assert(atomic_load(&ctx.worker_error) == 0);
    assert(atomic_load(&ctx.active_workers) == 0);
    assert(lf_is_empty(&ctx.queues[0]));
    assert(atomic_load(&ctx.metrics.dry_run_moves) == moves_before + 3);
    puts("eventfd_saturation=PASS notify_coalesced=PASS live_drain=PASS rearm=PASS queue_drained=PASS");

    /* Distinct worker eventfds must retain independent readiness even
     * when one counter is saturated. Both consumers are held at the
     * existing gate after dequeuing their initial dry-run items. */
    atomic_store(&ctx.running, 1);
    lf_init(&ctx.queues[0]);
    lf_init(&ctx.queues[1]);
    const uint64_t isolation_before = atomic_load(&ctx.metrics.dry_run_moves);
    fc_test_pause_worker_before_process();
    assert(lf_enqueue(&ctx.queues[0], &active_event) == 1);
    assert(lf_enqueue(&ctx.queues[1], &active_event) == 1);
    assert(start_workers(&ctx, 2) == 0);
    assert(fc_test_wait_for_worker_pause(2000) == 0);
    for (int i = 0; i < 2000 && atomic_load(&ctx.active_workers) != 2; ++i)
        sleep_milliseconds(1);
    assert(atomic_load(&ctx.active_workers) == 2);
    assert(ctx.efd[0] >= 0 && ctx.efd[1] >= 0 && ctx.efd[0] != ctx.efd[1]);
    struct pollfd independent[2] = {
        { .fd = ctx.efd[0], .events = POLLIN | POLLOUT },
        { .fd = ctx.efd[1], .events = POLLIN | POLLOUT }
    };
    assert(poll(independent, 2, 0) == 2);
    assert(independent[0].revents == POLLOUT);
    assert(independent[1].revents == POLLOUT);
    assert(write(ctx.efd[0], &limit, sizeof(limit)) == (ssize_t)sizeof(limit));
    assert(poll(independent, 2, 0) == 2);
    assert(independent[0].revents == POLLIN);
    assert(independent[1].revents == POLLOUT);
    assert(lf_enqueue(&ctx.queues[0], &active_event) == 1);
    assert(lf_enqueue(&ctx.queues[1], &active_event) == 1);
    assert(notify_worker(&ctx, 0) == 0);
    assert(poll(independent, 2, 0) == 2);
    assert(independent[0].revents == POLLIN);
    assert(independent[1].revents == POLLOUT);
    assert(notify_worker(&ctx, 1) == 0);
    assert(poll(independent, 2, 0) == 2);
    assert(independent[0].revents == POLLIN);
    assert(independent[1].revents == (POLLIN | POLLOUT));
    errno = 0;
    assert(write(ctx.efd[0], &increment, sizeof(increment)) == -1 &&
           errno == EAGAIN);
    fc_test_release_worker();
    int independent_drained = 0;
    independent[0].events = POLLIN;
    independent[1].events = POLLIN;
    for (int i = 0; i < 2000; ++i) {
        assert(atomic_load(&ctx.running) == 1);
        assert(atomic_load(&ctx.worker_error) == 0);
        int ready = poll(independent, 2, 0);
        assert(ready >= 0);
        assert(!(independent[0].revents & (POLLERR | POLLHUP | POLLNVAL)));
        assert(!(independent[1].revents & (POLLERR | POLLHUP | POLLNVAL)));
        if (ready == 0 &&
            atomic_load(&ctx.metrics.dry_run_moves) == isolation_before + 4 &&
            atomic_load(&ctx.active_workers) == 0) {
            independent_drained = 1;
            break;
        }
        sleep_milliseconds(1);
    }
    assert(independent_drained == 1);
    assert(lf_is_empty(&ctx.queues[0]) && lf_is_empty(&ctx.queues[1]));
    assert(join_workers(&ctx) == 0);
    assert(ctx.num_workers == 0 && ctx.efd[0] == -1 && ctx.efd[1] == -1);
    assert(atomic_load(&ctx.worker_error) == 0);
    assert(atomic_load(&ctx.active_workers) == 0);
    assert(atomic_load(&ctx.metrics.dry_run_moves) == isolation_before + 4);
    puts("eventfd_worker_isolation=PASS distinct_readiness=PASS live_drain=PASS");

    /* Combine actual eventfd saturation with the documented SPSC queue
     * capacity. The sole consumer is gated after its first dequeue. */
    atomic_store(&ctx.running, 1);
    lf_init(&ctx.queues[0]);
    const uint64_t full_before = atomic_load(&ctx.metrics.dry_run_moves);
    /* Capture only this phase, with no other pool live. Use private
     * temporary storage, not a pipe that could block the consumer. */
    FILE *trace = tmpfile();
    assert(trace != NULL);
    assert(fflush(stderr) == 0);
    int saved_stderr = dup(STDERR_FILENO);
    assert(saved_stderr >= 0);
    assert(dup2(fileno(trace), STDERR_FILENO) == STDERR_FILENO);
    FileEvent numbered = {0};
    numbered.type = FILE_FOUND;
    assert(snprintf(numbered.path, sizeof(numbered.path),
                    "/tmp/fc-eventfd-identity-%04d", 0) > 0);
    fc_test_pause_worker_before_process();
    assert(lf_enqueue(&ctx.queues[0], &numbered) == 1);
    assert(start_workers(&ctx, 1) == 0);
    assert(fc_test_wait_for_worker_pause(2000) == 0);
    assert(atomic_load(&ctx.active_workers) == 1);
    assert(write(ctx.efd[0], &limit, sizeof(limit)) == (ssize_t)sizeof(limit));
    for (int i = 1; i < QUEUE_SIZE; ++i) {
        assert(snprintf(numbered.path, sizeof(numbered.path),
                        "/tmp/fc-eventfd-identity-%04d", i) > 0);
        assert(lf_enqueue(&ctx.queues[0], &numbered) == 1);
    }
    /* Full queue rejects an additional event without transferring it. */
    assert(snprintf(numbered.path, sizeof(numbered.path),
                    "/tmp/fc-eventfd-rejected") > 0);
    assert(lf_enqueue(&ctx.queues[0], &numbered) == 0);
    assert(notify_worker(&ctx, 0) == 0);
    errno = 0;
    assert(write(ctx.efd[0], &increment, sizeof(increment)) == -1 &&
           errno == EAGAIN);
    struct pollfd full_counter = { .fd = ctx.efd[0], .events = POLLIN };
    assert(poll(&full_counter, 1, 0) == 1 &&
           full_counter.revents == POLLIN);
    fc_test_release_worker();
    int full_drained = 0;
    for (int i = 0; i < 5000; ++i) {
        assert(atomic_load(&ctx.running) == 1);
        assert(atomic_load(&ctx.worker_error) == 0);
        int ready = poll(&full_counter, 1, 0);
        assert(ready >= 0);
        assert(!(full_counter.revents & (POLLERR | POLLHUP | POLLNVAL)));
        if (ready == 0 &&
            atomic_load(&ctx.metrics.dry_run_moves) ==
                full_before + QUEUE_SIZE &&
            atomic_load(&ctx.active_workers) == 0) {
            full_drained = 1;
            break;
        }
        sleep_milliseconds(1);
    }
    assert(full_drained == 1);
    assert(lf_is_empty(&ctx.queues[0]));
    /* The rejected enqueue did not consume capacity or inflate metrics.
     * Verify a fresh enqueue after wrap-around is accepted and drained. */
    assert(snprintf(numbered.path, sizeof(numbered.path),
                    "/tmp/fc-eventfd-identity-%04d", QUEUE_SIZE) > 0);
    assert(lf_enqueue(&ctx.queues[0], &numbered) == 1);
    assert(notify_worker(&ctx, 0) == 0);
    assert(join_workers(&ctx) == 0);
    assert(ctx.num_workers == 0 && ctx.efd[0] == -1);
    assert(atomic_load(&ctx.worker_error) == 0);
    assert(atomic_load(&ctx.active_workers) == 0);
    assert(lf_is_empty(&ctx.queues[0]));
    assert(atomic_load(&ctx.metrics.dry_run_moves) ==
           full_before + QUEUE_SIZE + 1);
    /* Consumer joined: restore stderr before validating exact FIFO trace. */
    assert(fflush(stderr) == 0);
    assert(dup2(saved_stderr, STDERR_FILENO) == STDERR_FILENO);
    assert(close(saved_stderr) == 0);
    assert(fseek(trace, 0, SEEK_SET) == 0);
    char observed[256], expected[256];
    for (int i = 0; i <= QUEUE_SIZE; ++i) {
        int n = snprintf(expected, sizeof(expected),
                         "Would move: /tmp/fc-eventfd-identity-%04d -> Others/\n", i);
        assert(n > 0 && (size_t)n < sizeof(expected));
        assert(fgets(observed, sizeof(observed), trace) != NULL);
        assert(strcmp(observed, expected) == 0);
    }
    assert(fgets(observed, sizeof(observed), trace) == NULL);
    assert(feof(trace) && !ferror(trace));
    assert(fclose(trace) == 0);
    puts("eventfd_full_queue=PASS excess_rejected=PASS live_drain=PASS capacity_recovered=PASS fifo_identity=PASS");

    /* Direct callers cannot start a destructive worker pool. Refusal must
     * happen before allocating descriptors or taking the global pool owner. */
    atomic_store(&ctx.running, 1);
    atomic_store(&ctx.dry_run, 0);
    errno = 0;
    assert(start_workers(&ctx, 1) == -1 && errno == EPERM);
    assert(ctx.num_workers == 0 && ctx.efd[0] == -1);
    assert(atomic_load(&ctx.active_workers) == 0);
    const unsigned long preview_before = atomic_load(&ctx.metrics.dry_run_moves);
    const unsigned long failures_before = atomic_load(&ctx.metrics.move_failures);
    const unsigned long moved_before = atomic_load(&ctx.metrics.files_moved);

    /* Deterministically change the mode after dequeue but before processing.
     * The worker must report failure, not a move or successful preview. */
    atomic_store(&ctx.dry_run, 1);
    lf_init(&ctx.queues[0]);
    FileEvent refused = {0};
    refused.type = FILE_FOUND;
    assert(snprintf(refused.path, sizeof(refused.path),
                    "/tmp/fc-preview-mode-refusal-fixture") > 0);
    fc_test_pause_worker_before_process();
    assert(lf_enqueue(&ctx.queues[0], &refused) == 1);
    assert(start_workers(&ctx, 1) == 0);
    assert(fc_test_wait_for_worker_pause(2000) == 0);
    atomic_store(&ctx.dry_run, 0);
    fc_test_release_worker();
    for (int i = 0; i < 2000 && atomic_load(&ctx.active_workers) != 0; ++i)
        sleep_milliseconds(1);
    /* A worker failure must propagate through join, even after cleanup. */
    errno = 0;
    assert(join_workers(&ctx) == -1 && errno == EIO);
    assert(atomic_load(&ctx.worker_error) == 1);
    assert(atomic_load(&ctx.running) == 0);
    assert(atomic_load(&ctx.metrics.move_failures) == failures_before + 1);
    assert(atomic_load(&ctx.metrics.files_moved) == moved_before);
    assert(atomic_load(&ctx.metrics.dry_run_moves) == preview_before);
    assert(atomic_load(&ctx.active_workers) == 0 && ctx.efd[0] == -1);
    assert(lf_is_empty(&ctx.queues[0]));
    atomic_store(&ctx.dry_run, 1);
    puts("fs01b_worker_refusal=PASS startup=PASS live_mode_change=PASS");

    test_notify_retry_lifecycle(&ctx);
    test_wait_retry_lifecycle(&ctx);
    test_join_ownership(&ctx);
    test_active_join_refusal(&ctx);
    test_terminal_join_ownership(&ctx);
    test_worker_checked_routing(&ctx);
    puts("worker lifecycle tests passed");
    return 0;
}
