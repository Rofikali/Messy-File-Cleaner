#define _GNU_SOURCE
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <poll.h>
#include <stdint.h>
#include <stdlib.h>
#include <time.h>
#include <stdio.h>
#include <string.h>
#include <sys/inotify.h>
#include <unistd.h>

#include "core/thread_pool.h"
#include "watcher/watcher.h"
#include "utils/root_path.h"

#define EVENT_BUF_LEN (1024U * (sizeof(struct inotify_event) + 16U))
#define WATCH_MASK (IN_CREATE | IN_MOVED_TO | IN_DELETE_SELF | IN_MOVE_SELF | IN_UNMOUNT)

#ifdef FC_WATCHER_TESTING
/* Exclusive synthetic backoff fixture, configured and consumed in one thread. */
static unsigned int test_backoff_interruptions;
static unsigned int test_backoff_attempts;
static int test_backoff_stop_running;
/* Exclusive live fixture; the controller releases before joining. */
static atomic_int test_admission_gate;
static atomic_int test_admission_entered;

void fc_test_pause_watcher_admission(void)
{
    atomic_store(&test_admission_entered, 0);
    atomic_store(&test_admission_gate, 1);
}

void fc_test_pause_watcher_backoff(void)
{
    atomic_store(&test_admission_entered, 0);
    atomic_store(&test_admission_gate, 2);
}

int fc_test_watcher_admission_paused(void)
{
    return atomic_load(&test_admission_entered);
}

void fc_test_release_watcher_admission(void)
{
    atomic_store(&test_admission_gate, 0);
}

static void test_pause_at_admission(int point)
{
    if (atomic_load(&test_admission_gate) == point)
    {
        const struct timespec delay = {.tv_sec = 0, .tv_nsec = 1000000};
        atomic_store(&test_admission_entered, 1);
        while (atomic_load(&test_admission_gate))
            (void)nanosleep(&delay, NULL);
    }
}
#endif

/* Keep the test injection at the sleep-call boundary, not at the
 * queue-backoff control-flow boundary. Production always calls nanosleep. */
static int backoff_sleep(AppContext *ctx, const struct timespec *delay)
{
    (void)ctx;
#ifdef FC_WATCHER_TESTING
    if (test_backoff_interruptions != 0)
    {
        ++test_backoff_attempts;
        if (--test_backoff_interruptions == 0)
        {
            if (test_backoff_stop_running)
                atomic_store(&ctx->running, 0);
            else
                atomic_store(&ctx->stop_signal, 1);
        }
        errno = EINTR;
        return -1;
    }
#endif
    return nanosleep(delay, NULL);
}

static void queue_backoff(AppContext *ctx)
{
    atomic_fetch_add(&ctx->metrics.queue_backpressure_waits, 1);
#ifdef FC_WATCHER_TESTING
    test_pause_at_admission(2);
#endif
    const struct timespec delay = {.tv_sec = 0, .tv_nsec = 1000000};
    /* One sleep attempt per failed enqueue. Even on EINTR, return to the
     * caller to recheck cancellation and queue capacity before sleeping again. */
    (void)backoff_sleep(ctx, &delay);
}

static void enqueue_path(const char *path, AppContext *ctx)
{
    atomic_fetch_add(&ctx->metrics.events_seen, 1);
    atomic_fetch_add(&ctx->metrics.watcher_events, 1);

    FileEvent event = {0};
    size_t path_length = strlen(path);
    if (path_length >= sizeof(event.path))
    {
        atomic_store(&ctx->watcher_error, ENAMETOOLONG);
        atomic_store(&ctx->running, 0);
        return;
    }
    memcpy(event.path, path, path_length + 1);
    event.type = FILE_CREATED;

    int index = dispatch(ctx, path);
    if (index < 0)
    {
        atomic_store(&ctx->watcher_error, EINVAL);
        atomic_store(&ctx->running, 0);
        return;
    }

    /* Daemon watcher is the sole producer; register before reading running. */
    atomic_store(&ctx->producer_inflight, 1);
    int queued = 0;
    while (atomic_load(&ctx->running) && atomic_load(&ctx->stop_signal) == 0)
    {
#ifdef FC_WATCHER_TESTING
        test_pause_at_admission(1);
#endif
        queued = lf_enqueue(&ctx->queues[index], &event);
        if (queued)
            break;
        queue_backoff(ctx);
    }

    if (!queued)
    {
        atomic_store(&ctx->producer_inflight, 0);
        return;
    }

    atomic_fetch_add(&ctx->metrics.events_enqueued, 1);
    if (notify_worker(ctx, index) != 0)
    {
        int saved_errno = errno;
        fprintf(stderr, "Worker notification failed: %s\n", strerror(saved_errno));
        atomic_store(&ctx->worker_error, 1);
        atomic_store(&ctx->running, 0);
    }
    atomic_store(&ctx->producer_inflight, 0);
}

int dispatch(AppContext *ctx, const char *path)
{
    if (!ctx || !path || path[0] == '\0' ||
        ctx->num_workers <= 0 || ctx->num_workers > MAX_WORKERS)
    {
        errno = EINVAL;
        return -1;
    }

    unsigned long hash = 5381UL;
    for (const unsigned char *p = (const unsigned char *)path; *p; p++)
        hash = ((hash << 5) + hash) + *p;

    return (int)(hash % (unsigned long)ctx->num_workers);
}

static int process_event_buffer(const char *buffer, size_t length,
                                const char *root, AppContext *ctx)
{
    size_t offset = 0;
    while (offset < length)
    {
        /* Cancellation is cooperative, including between buffered records. */
        if (atomic_load(&ctx->stop_signal) != 0)
        {
            errno = ECANCELED;
            return -1;
        }

        size_t remaining = length - offset;
        if (remaining < sizeof(struct inotify_event))
        {
            errno = EBADMSG;
            return -1;
        }

        struct inotify_event header;
        memcpy(&header, buffer + offset, sizeof(header));
        const char *name = buffer + offset + sizeof(header);
        if ((size_t)header.len > remaining - sizeof(header))
        {
            errno = EBADMSG;
            return -1;
        }

        size_t record_size = sizeof(header) + (size_t)header.len;
        if (header.mask & IN_Q_OVERFLOW)
        {
            /* Events have been lost; do not pretend watch mode is complete. */
            errno = ENOSPC;
            return -1;
        }
        if (header.mask & (IN_IGNORED | IN_DELETE_SELF | IN_MOVE_SELF | IN_UNMOUNT))
        {
            errno = ESTALE;
            return -1;
        }

        if (!(header.mask & IN_ISDIR) &&
            (header.mask & (IN_CREATE | IN_MOVED_TO)))
        {
            size_t name_length = strnlen(name, header.len);
            if (name_length == 0 || name_length == header.len ||
                memchr(name, '/', name_length) != NULL ||
                strcmp(name, ".") == 0 || strcmp(name, "..") == 0)
            {
                errno = EBADMSG;
                return -1;
            }

            if (atomic_load(&ctx->stop_signal) != 0)
            {
                errno = ECANCELED;
                return -1;
            }

            char *full_path = fc_join_path(root, name);
            if (!full_path)
                return -1;

            enqueue_path(full_path, ctx);
            free(full_path);

            if (!atomic_load(&ctx->running) || atomic_load(&ctx->stop_signal) != 0)
            {
                errno = atomic_load(&ctx->watcher_error);
                if (errno == 0)
                    errno = ECANCELED;
                return -1;
            }
        }

        offset += record_size;
    }
    return 0;
}

#ifdef FC_WATCHER_TESTING
int fc_test_process_watcher_buffer(const char *buffer, size_t length,
                                   const char *root, AppContext *ctx)
{
    return process_event_buffer(buffer, length, root, ctx);
}

int fc_test_watcher_backoff_buffer(const char *buffer, size_t length,
                                   const char *root, AppContext *ctx,
                                   unsigned int interruptions,
                                   int stop_running, unsigned int *attempts)
{
    test_backoff_interruptions = interruptions;
    test_backoff_attempts = 0;
    test_backoff_stop_running = stop_running;
    int result = process_event_buffer(buffer, length, root, ctx);
    int saved_errno = errno;
    *attempts = test_backoff_attempts;
    test_backoff_interruptions = 0;
    test_backoff_stop_running = 0;
    errno = saved_errno;
    return result;
}
#endif

#ifdef FC_WATCHER_TESTING
/* Exclusive watcher/read-helper fixture; configure and consume in one thread. */
static unsigned int test_read_interruptions;
static unsigned int test_read_attempts;
static unsigned int test_read_cancel_at;
#endif

/* Bound interrupted reads and check cooperative cancellation before each
 * attempt. Never retry a non-EINTR result, including a positive short read. */
static ssize_t read_events_retry(int fd, void *buffer, size_t length,
                                 atomic_int *stop_signal)
{
    enum { MAX_ATTEMPTS = 3 };
    for (int attempt = 0; attempt < MAX_ATTEMPTS; ++attempt)
    {
        if (atomic_load(stop_signal) != 0)
        {
            errno = ECANCELED;
            return -1;
        }

        ssize_t count;
#ifdef FC_WATCHER_TESTING
        ++test_read_attempts;
        if (test_read_interruptions != 0)
        {
            --test_read_interruptions;
            if (test_read_attempts == test_read_cancel_at)
                atomic_store(stop_signal, 1);
            errno = EINTR;
            count = -1;
        }
        else
#endif
            count = read(fd, buffer, length);

        if (count >= 0 || errno != EINTR)
            return count;
    }
    if (atomic_load(stop_signal) != 0)
        errno = ECANCELED;
    return -1;
}

#ifdef FC_WATCHER_TESTING
ssize_t fc_test_watcher_read_retry(int fd, void *buffer, size_t length,
                                   atomic_int *stop_signal,
                                   unsigned int interruptions,
                                   unsigned int cancel_at,
                                   unsigned int *attempts)
{
    test_read_interruptions = interruptions;
    test_read_attempts = 0;
    test_read_cancel_at = cancel_at;
    ssize_t result = read_events_retry(fd, buffer, length, stop_signal);
    *attempts = test_read_attempts;
    test_read_interruptions = 0;
    test_read_cancel_at = 0;
    return result;
}

/* Run the real watcher lifecycle with synthetic read failures. The caller
 * must ensure no other watcher/read-helper invocation is active. */
int fc_test_start_watcher_read_retry(const char *path, AppContext *ctx,
                                     unsigned int interruptions,
                                     unsigned int cancel_at,
                                     unsigned int *attempts)
{
    test_read_interruptions = interruptions;
    test_read_attempts = 0;
    test_read_cancel_at = cancel_at;
    int result = start_watcher(path, ctx);
    int saved_errno = errno;
    *attempts = test_read_attempts;
    test_read_interruptions = 0;
    test_read_cancel_at = 0;
    errno = saved_errno;
    return result;
}
#endif

int start_watcher(const char *path, AppContext *ctx)
{
    if (!path || path[0] == '\0' || !ctx)
    {
        errno = EINVAL;
        return -1;
    }

    char *root_path = fc_copy_root_path(path);
    if (!root_path)
        return -1;

    int fd = inotify_init1(IN_NONBLOCK | IN_CLOEXEC);
    if (fd < 0)
    {
        int saved_errno = errno;
        free(root_path);
        errno = saved_errno;
        return -1;
    }

    /* Enforce the final-component directory contract at watch registration. */
    int watch_descriptor = inotify_add_watch(fd, root_path,
                                             WATCH_MASK | IN_ONLYDIR | IN_DONT_FOLLOW);
    if (watch_descriptor < 0)
    {
        int saved_errno = errno;
        close(fd);
        free(root_path);
        errno = saved_errno;
        return -1;
    }

    _Alignas(struct inotify_event) char buffer[EVENT_BUF_LEN];
    int status = 0;
    int saved_errno = 0;

    while (atomic_load(&ctx->running) && atomic_load(&ctx->stop_signal) == 0)
    {
        struct pollfd descriptor = {
            .fd = fd,
            .events = POLLIN,
            .revents = 0,
        };

        int ready = poll(&descriptor, 1, 250);
        if (ready < 0)
        {
            if (errno == EINTR)
                continue;
            status = -1;
            saved_errno = errno;
            break;
        }
        if (ready == 0)
        {
            atomic_fetch_add_explicit(&ctx->metrics.watcher_idle_polls, 1,
                                      memory_order_relaxed);
            continue;
        }
        if (descriptor.revents & (POLLERR | POLLHUP | POLLNVAL))
        {
            status = -1;
            saved_errno = EIO;
            break;
        }
        if (!(descriptor.revents & POLLIN))
            continue;

        ssize_t count = read_events_retry(fd, buffer, sizeof(buffer),
                                          &ctx->stop_signal);
        if (count < 0 && errno == ECANCELED && atomic_load(&ctx->stop_signal) != 0)
            break;

        if (count < 0 && (errno == EAGAIN || errno == EWOULDBLOCK))
            continue;
        if (count <= 0)
        {
            status = -1;
            saved_errno = count == 0 ? EIO : errno;
            break;
        }

        if (process_event_buffer(buffer, (size_t)count, root_path, ctx) != 0)
        {
            if (atomic_load(&ctx->stop_signal) != 0 && errno == ECANCELED)
                break;
            status = -1;
            saved_errno = errno;
            break;
        }
    }

    if (inotify_rm_watch(fd, watch_descriptor) != 0 &&
        errno != EINVAL && status == 0)
    {
        status = -1;
        saved_errno = errno;
    }
    if (close(fd) != 0 && status == 0)
    {
        status = -1;
        saved_errno = errno;
    }

    free(root_path);
    if (status != 0)
    {
        atomic_store(&ctx->watcher_error, saved_errno ? saved_errno : EIO);
        errno = saved_errno ? saved_errno : EIO;
        return -1;
    }
    return 0;
}
