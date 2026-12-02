#define _POSIX_C_SOURCE 200809L

#include <assert.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <poll.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/inotify.h>
#include <sys/stat.h>

#include "classifier/classifier.h"
#include "core/context.h"
#include "core/thread_pool.h"
#include "utils/hashmap.h"
#include "watcher/watcher.h"

static AppContext ctx;
static HashEntry entries[64];
static char test_root[128];

static void *watcher_entry(void *root)
{
    int result = start_watcher((const char *)root, &ctx);
    if (result != 0)
        atomic_store(&ctx.watcher_error, errno ? errno : EIO);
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

static void test_dispatch_bounds(void)
{
    const int invalid_counts[] = {-1, 0, MAX_WORKERS + 1};
    for (size_t i = 0; i < sizeof(invalid_counts) / sizeof(invalid_counts[0]); ++i)
    {
        ctx.num_workers = invalid_counts[i];
        errno = 0;
        assert(dispatch(&ctx, "fixture.jpg") == -1);
        assert(errno == EINVAL);
        assert(ctx.num_workers == invalid_counts[i]);
    }
    ctx.num_workers = 1;
    errno = 0;
    assert(dispatch(NULL, "fixture.jpg") == -1 && errno == EINVAL);
    errno = 0;
    assert(dispatch(&ctx, NULL) == -1 && errno == EINVAL);
    errno = 0;
    assert(dispatch(&ctx, "") == -1 && errno == EINVAL);

    for (int workers = 1; workers <= MAX_WORKERS; ++workers)
    {
        ctx.num_workers = workers;
        for (int i = 0; i < 128; ++i)
        {
            char path[64];
            (void)snprintf(path, sizeof(path), "fixture-%d.jpg", i);
            int index = dispatch(&ctx, path);
            assert(index >= 0 && index < workers);
            assert(dispatch(&ctx, path) == index);
        }
    }
    ctx.num_workers = 0;
}

static void expect_bad_record(const char *buffer, size_t length, int error)
{
    errno = 0;
    assert(fc_test_process_watcher_buffer(buffer, length, "/unused", &ctx) == -1);
    assert(errno == error);
    assert(atomic_load(&ctx.metrics.events_enqueued) == 0);
    assert(atomic_load(&ctx.metrics.events_seen) == 0);
}

static void test_event_records(void)
{
    /* Intentionally offset the buffer: parser must copy the header. */
    _Alignas(struct inotify_event) char storage[1 + sizeof(struct inotify_event) + 16] = {0};
    char *record = storage + 1;
    struct inotify_event header = {.wd = 1, .mask = IN_CREATE, .len = 16};
    memcpy(record, &header, sizeof(header));
    expect_bad_record(record, sizeof(header) - 1, EBADMSG);
    expect_bad_record(record, sizeof(header) + 15, EBADMSG);

    char *name = record + sizeof(header);
    memset(name, 'a', 16);
    expect_bad_record(record, sizeof(header) + 16, EBADMSG);
    memset(name, 0, 16);
    expect_bad_record(record, sizeof(header) + 16, EBADMSG);
    memcpy(name, "../outside", sizeof("../outside"));
    expect_bad_record(record, sizeof(header) + 16, EBADMSG);
    memcpy(name, "..", sizeof(".."));
    expect_bad_record(record, sizeof(header) + 16, EBADMSG);

    header.len = 0;
    memcpy(record, &header, sizeof(header));
    expect_bad_record(record, sizeof(header), EBADMSG);
    header.mask = IN_Q_OVERFLOW;
    memcpy(record, &header, sizeof(header));
    expect_bad_record(record, sizeof(header), ENOSPC);
    /* All terminal watch invalidations stop processing before a following
     * actionable record. Exercise each flag and overflow precedence. */
    const uint32_t terminal_masks[] = {IN_IGNORED, IN_DELETE_SELF, IN_MOVE_SELF, IN_UNMOUNT};
    char batch[2 * sizeof(struct inotify_event) + 16] = {0};
    struct inotify_event following = {.wd = 1, .mask = IN_CREATE, .len = 16};
    memcpy(batch + sizeof(header), &following, sizeof(following));
    memcpy(batch + 2 * sizeof(header), "later.txt", sizeof("later.txt"));
    for (size_t i = 0; i < sizeof(terminal_masks) / sizeof(terminal_masks[0]); ++i)
    {
        header.mask = terminal_masks[i];
        memcpy(record, &header, sizeof(header));
        expect_bad_record(record, sizeof(header), ESTALE);
        memcpy(batch, &header, sizeof(header));
        expect_bad_record(batch, sizeof(batch), ESTALE);
        header.mask |= IN_Q_OVERFLOW;
        memcpy(batch, &header, sizeof(header));
        expect_bad_record(batch, sizeof(batch), ENOSPC);
    }
    header.mask = IN_Q_OVERFLOW;
    memcpy(batch, &header, sizeof(header));
    expect_bad_record(batch, sizeof(batch), ENOSPC);
    assert(atomic_load(&ctx.running) == 1);
    assert(atomic_load(&ctx.worker_error) == 0);

    /* A pending stop must prevent decoding and handing off buffered work. */
    header.mask = IN_CREATE;
    header.len = 16;
    memcpy(record, &header, sizeof(header));
    memset(name, 0, 16);
    memcpy(name, "pending.txt", sizeof("pending.txt"));
    atomic_store(&ctx.stop_signal, 1);
    expect_bad_record(record, sizeof(header) + 16, ECANCELED);
    /* Stop takes precedence over a not-yet-decoded record. */
    expect_bad_record(record, sizeof(header) - 1, ECANCELED);
    atomic_store(&ctx.stop_signal, 0);

    header.mask = IN_CREATE | IN_ISDIR;
    header.len = 16;
    memcpy(record, &header, sizeof(header));
    memset(name, 0, 16);
    memcpy(name, "folder", sizeof("folder"));
    assert(fc_test_process_watcher_buffer(record, sizeof(header) + 16,
                                          "/unused", &ctx) == 0);
    assert(atomic_load(&ctx.metrics.events_seen) == 0);
}

/* Real kernel invalidation, not a synthetic parser record. Independent raw
 * watch illustrates that a watch can remain attached to the renamed object. */
static void test_real_root_invalidation(void)
{
    char parent[] = "/tmp/fc-watch-invalidation-XXXXXX";
    assert(mkdtemp(parent) != NULL);
    char root[256], relocated[256], old_file[256], new_file[256];
    int n = snprintf(root, sizeof root, "%s/root", parent);
    assert(n > 0 && (size_t)n < sizeof root);
    n = snprintf(relocated, sizeof relocated, "%s/relocated", parent);
    assert(n > 0 && (size_t)n < sizeof relocated);
    n = snprintf(old_file, sizeof old_file, "%s/original.txt", relocated);
    assert(n > 0 && (size_t)n < sizeof old_file);
    n = snprintf(new_file, sizeof new_file, "%s/replacement.txt", root);
    assert(n > 0 && (size_t)n < sizeof new_file);
    assert(mkdir(root, 0700) == 0);
    int raw = inotify_init1(IN_NONBLOCK | IN_CLOEXEC);
    assert(raw >= 0);
    int wd = inotify_add_watch(raw, root, IN_CREATE | IN_MOVED_TO |
                               IN_DELETE_SELF | IN_MOVE_SELF | IN_UNMOUNT |
                               IN_ONLYDIR | IN_DONT_FOLLOW);
    assert(wd >= 0);

    /* Workers have already joined; no file events should reach production. */
    unsigned long long seen = atomic_load(&ctx.metrics.events_seen);
    unsigned long long queued = atomic_load(&ctx.metrics.events_enqueued);
    unsigned long long moves = atomic_load(&ctx.metrics.dry_run_moves);
    atomic_store(&ctx.watcher_error, 0);
    atomic_store(&ctx.stop_signal, 0);
    atomic_store(&ctx.metrics.watcher_idle_polls, 0);
    atomic_store(&ctx.running, 1);
    pthread_t watcher;
    assert(pthread_create(&watcher, NULL, watcher_entry, root) == 0);
    for (int i = 0; i < 5000 &&
         atomic_load(&ctx.metrics.watcher_idle_polls) == 0 &&
         atomic_load(&ctx.watcher_error) == 0; ++i)
        sleep_milliseconds(1);
    assert(atomic_load(&ctx.watcher_error) == 0);
    assert(atomic_load(&ctx.metrics.watcher_idle_polls) > 0);

    assert(rename(root, relocated) == 0);
    for (int i = 0; i < 5000 && atomic_load(&ctx.watcher_error) == 0; ++i)
        sleep_milliseconds(1);
    assert(atomic_load(&ctx.watcher_error) == ESTALE);
    assert(pthread_join(watcher, NULL) == 0);
    atomic_store(&ctx.running, 0);

    /* Recreate the former name, then generate an event in each object.
     * The app has stopped; the raw watch should see only the old object. */
    assert(mkdir(root, 0700) == 0);
    int fd = open(new_file, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600);
    assert(fd >= 0 && close(fd) == 0);
    fd = open(old_file, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600);
    assert(fd >= 0 && close(fd) == 0);
    struct pollfd ready = {.fd = raw, .events = POLLIN};
    int polled;
    do { polled = poll(&ready, 1, 1000); } while (polled < 0 && errno == EINTR);
    assert(polled == 1 && (ready.revents & POLLIN));
    char buffer[4096];
    size_t records = 0;
    for (;;)
    {
        ssize_t count = read(raw, buffer, sizeof buffer);
        if (count < 0 && errno == EINTR)
            continue;
        if (count < 0 && (errno == EAGAIN || errno == EWOULDBLOCK))
            break;
        assert(count > 0);
        size_t length = (size_t)count, offset = 0;
        while (offset < length)
        {
            struct inotify_event event;
            assert(length - offset >= sizeof event);
            memcpy(&event, buffer + offset, sizeof event);
            assert((size_t)event.len <= length - offset - sizeof event);
            assert(event.wd == wd);
            if (records == 0)
            {
                assert(event.mask == IN_MOVE_SELF && event.len == 0);
            }
            else
            {
                assert(records == 1 && event.mask == IN_CREATE && event.len > 0);
                const char *name = buffer + offset + sizeof event;
                assert(strnlen(name, event.len) < event.len);
                assert(strcmp(name, "original.txt") == 0);
            }
            ++records;
            offset += sizeof event + (size_t)event.len;
        }
    }
    assert(records == 2);
    assert(atomic_load(&ctx.metrics.events_seen) == seen);
    assert(atomic_load(&ctx.metrics.events_enqueued) == queued);
    assert(atomic_load(&ctx.metrics.dry_run_moves) == moves);
    assert(access(old_file, F_OK) == 0 && access(new_file, F_OK) == 0);
    assert(inotify_rm_watch(raw, wd) == 0);
    assert(close(raw) == 0);
    assert(unlink(old_file) == 0 && unlink(new_file) == 0);
    assert(rmdir(relocated) == 0 && rmdir(root) == 0 && rmdir(parent) == 0);
    puts("watcher_real_root_invalidation=PASS; production ESTALE; raw original identity");
}

/* Capture actual kernel records before draining, independently verify their
 * names and masks, then submit the same bytes to the production parser.
 * The real worker runs in dry-run mode; no production watcher read-loop claim. */
enum { BATCH_FILES = 64 };
static void test_real_event_batch(void)
{
    char parent[] = "/tmp/fc-watch-batch-XXXXXX";
    assert(mkdtemp(parent) != NULL);
    char root[256], staging[256], folder[256], names[BATCH_FILES][32];
    char paths[BATCH_FILES][256];
    int n = snprintf(root, sizeof root, "%s/root", parent);
    assert(n > 0 && (size_t)n < sizeof root);
    n = snprintf(staging, sizeof staging, "%s/staging", parent);
    assert(n > 0 && (size_t)n < sizeof staging);
    n = snprintf(folder, sizeof folder, "%s/ignored-directory", root);
    assert(n > 0 && (size_t)n < sizeof folder);
    assert(mkdir(root, 0700) == 0 && mkdir(staging, 0700) == 0);
    int raw = inotify_init1(IN_NONBLOCK | IN_CLOEXEC);
    assert(raw >= 0);
    int wd = inotify_add_watch(raw, root, IN_CREATE | IN_MOVED_TO |
                               IN_DELETE_SELF | IN_MOVE_SELF | IN_UNMOUNT |
                               IN_ONLYDIR | IN_DONT_FOLLOW);
    assert(wd >= 0);

    for (size_t i = 0; i < BATCH_FILES; ++i)
    {
        n = snprintf(names[i], sizeof names[i], "batch-%02zu.txt", i);
        assert(n > 0 && (size_t)n < sizeof names[i]);
        n = snprintf(paths[i], sizeof paths[i], "%s/%s", root, names[i]);
        assert(n > 0 && (size_t)n < sizeof paths[i]);
        char source[256];
        n = snprintf(source, sizeof source, "%s/%s", staging, names[i]);
        assert(n > 0 && (size_t)n < sizeof source);
        int fd = open(i % 2 ? source : paths[i],
                      O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600);
        assert(fd >= 0);
        assert(write(fd, "keep", 4) == 4);
        assert(close(fd) == 0);
        if (i % 2)
            assert(rename(source, paths[i]) == 0);
    }
    assert(mkdir(folder, 0700) == 0);

    unsigned long before_seen = atomic_load(&ctx.metrics.events_seen);
    unsigned long before_queued = atomic_load(&ctx.metrics.events_enqueued);
    unsigned long before_watcher = atomic_load(&ctx.metrics.watcher_events);
    unsigned long before_dry = atomic_load(&ctx.metrics.dry_run_moves);
    unsigned long before_moved = atomic_load(&ctx.metrics.files_moved);
    unsigned long before_failed = atomic_load(&ctx.metrics.move_failures);
    atomic_store(&ctx.running, 1);
    atomic_store(&ctx.stop_signal, 0);
    atomic_store(&ctx.watcher_error, 0);
    assert(atomic_load(&ctx.dry_run) == 1);
    lf_init(&ctx.queues[0]);
    assert(start_workers(&ctx, 1) == 0);

    unsigned char seen[BATCH_FILES] = {0};
    size_t files = 0, directories = 0, reads = 0, max_records = 0;
    char buffer[4096];
    for (;;)
    {
        ssize_t count = read(raw, buffer, sizeof buffer);
        if (count < 0 && errno == EINTR)
            continue;
        if (count < 0 && (errno == EAGAIN || errno == EWOULDBLOCK))
            break;
        assert(count > 0);
        ++reads;
        size_t offset = 0, length = (size_t)count, records = 0;
        while (offset < length)
        {
            struct inotify_event event;
            assert(length - offset >= sizeof event);
            memcpy(&event, buffer + offset, sizeof event);
            assert((size_t)event.len <= length - offset - sizeof event);
            assert(event.wd == wd && event.len > 0);
            const char *name = buffer + offset + sizeof event;
            assert(strnlen(name, event.len) < event.len);
            if (event.mask == (IN_CREATE | IN_ISDIR))
            {
                assert(strcmp(name, "ignored-directory") == 0);
                ++directories;
            }
            else
            {
                size_t i = 0;
                while (i < BATCH_FILES && strcmp(name, names[i]) != 0)
                    ++i;
                assert(i < BATCH_FILES && seen[i] == 0);
                assert(event.mask == (i % 2 ? IN_MOVED_TO : IN_CREATE));
                seen[i] = 1;
                ++files;
            }
            ++records;
            offset += sizeof event + (size_t)event.len;
        }
        if (records > max_records)
            max_records = records;
        assert(fc_test_process_watcher_buffer(buffer, length, root, &ctx) == 0);
    }
    assert(reads > 0 && max_records > 1);
    assert(files == BATCH_FILES && directories == 1);
    for (size_t i = 0; i < BATCH_FILES; ++i)
        assert(seen[i] == 1);
    assert(join_workers(&ctx) == 0);
    assert(atomic_load(&ctx.metrics.events_seen) == before_seen + BATCH_FILES);
    assert(atomic_load(&ctx.metrics.events_enqueued) == before_queued + BATCH_FILES);
    assert(atomic_load(&ctx.metrics.watcher_events) == before_watcher + BATCH_FILES);
    assert(atomic_load(&ctx.metrics.dry_run_moves) == before_dry + BATCH_FILES);
    assert(atomic_load(&ctx.metrics.files_moved) == before_moved);
    assert(atomic_load(&ctx.metrics.move_failures) == before_failed);
    assert(atomic_load(&ctx.watcher_error) == 0 && lf_is_empty(&ctx.queues[0]));
    assert(inotify_rm_watch(raw, wd) == 0 && close(raw) == 0);
    for (size_t i = 0; i < BATCH_FILES; ++i)
    {
        char bytes[5] = {0};
        int fd = open(paths[i], O_RDONLY | O_CLOEXEC);
        assert(fd >= 0 && read(fd, bytes, sizeof bytes) == 4);
        assert(memcmp(bytes, "keep", 4) == 0 && close(fd) == 0);
        assert(unlink(paths[i]) == 0);
    }
    assert(rmdir(folder) == 0 && rmdir(root) == 0);
    assert(rmdir(staging) == 0 && rmdir(parent) == 0);
    printf("watcher_batch_files=%d ignored_dirs=%zu reads=%zu max_records=%zu dry_run=PASS\n",
           BATCH_FILES, directories, reads, max_records);
}

/* Single-process descriptor-count observation, including the observer fd
 * consistently in each sample. Compare only quiescent lifecycle boundaries. */
static size_t watcher_fd_count(void)
{
    DIR *directory = opendir("/proc/self/fd");
    assert(directory != NULL);
    size_t count = 0;
    struct dirent *entry;
    errno = 0;
    while ((entry = readdir(directory)) != NULL)
        if (strcmp(entry->d_name, ".") != 0 && strcmp(entry->d_name, "..") != 0)
            ++count;
    assert(errno == 0);
    assert(closedir(directory) == 0);
    return count;
}

/* No active worker or file event producer; actual watcher poll loop.
 * Alternate cooperative stop and real root deletion, then register again. */
static void test_watcher_lifecycle(void)
{
    char parent[] = "/tmp/fc-watch-lifecycle-XXXXXX";
    assert(mkdtemp(parent) != NULL);
    char root[256];
    int n = snprintf(root, sizeof root, "%s/root", parent);
    assert(n > 0 && (size_t)n < sizeof root);
    size_t baseline = watcher_fd_count();
    unsigned long seen = atomic_load(&ctx.metrics.events_seen);
    unsigned long queued = atomic_load(&ctx.metrics.events_enqueued);
    unsigned long dry = atomic_load(&ctx.metrics.dry_run_moves);
    assert(ctx.num_workers == 0);
    for (int cycle = 0; cycle < 4; ++cycle)
    {
        assert(mkdir(root, 0700) == 0);
        atomic_store(&ctx.running, 1);
        atomic_store(&ctx.stop_signal, 0);
        atomic_store(&ctx.watcher_error, 0);
        atomic_store(&ctx.metrics.watcher_idle_polls, 0);
        pthread_t watcher;
        assert(pthread_create(&watcher, NULL, watcher_entry, root) == 0);
        for (int i = 0; i < 3000 &&
             atomic_load(&ctx.metrics.watcher_idle_polls) == 0 &&
             atomic_load(&ctx.watcher_error) == 0; ++i)
            sleep_milliseconds(1);
        assert(atomic_load(&ctx.watcher_error) == 0);
        assert(atomic_load(&ctx.metrics.watcher_idle_polls) > 0);
        size_t active = watcher_fd_count();
        assert(active == baseline + 1);
        if (cycle % 2 == 0)
            atomic_store(&ctx.stop_signal, 1);
        else
            assert(rmdir(root) == 0);
        assert(pthread_join(watcher, NULL) == 0);
        assert(atomic_load(&ctx.watcher_error) == (cycle % 2 ? ESTALE : 0));
        atomic_store(&ctx.running, 0);
        if (cycle % 2 == 0)
            assert(rmdir(root) == 0);
        size_t after = watcher_fd_count();
        assert(after == baseline);

        /* The former pathname is absent. A failed registration must not
         * leak its newly created inotify descriptor. */
        errno = 0;
        assert(start_watcher(root, &ctx) == -1 && errno == ENOENT);
        assert(watcher_fd_count() == baseline);
        assert(atomic_load(&ctx.metrics.events_seen) == seen);
        assert(atomic_load(&ctx.metrics.events_enqueued) == queued);
        assert(atomic_load(&ctx.metrics.dry_run_moves) == dry);
        printf("watcher_lifecycle cycle=%d mode=%s baseline=%zu active=%zu after=%zu\n",
               cycle + 1, cycle % 2 ? "delete" : "stop", baseline, active, after);
    }
    assert(rmdir(parent) == 0);
}

/* Exercise the actual read helper with a nonblocking disposable pipe.
 * Faults happen before the real read, so exact bytes remain available. */
static void test_bounded_watcher_read(void)
{
    int pipefd[2];
    assert(pipe(pipefd) == 0);
    int flags = fcntl(pipefd[0], F_GETFL);
    assert(flags >= 0 && fcntl(pipefd[0], F_SETFL, flags | O_NONBLOCK) == 0);
    atomic_int stop;
    atomic_init(&stop, 0);
    const char payload[] = "keep";
    char buffer[sizeof(payload)] = {0};
    unsigned int attempts;
    for (unsigned int interrupted = 0; interrupted <= 2; ++interrupted)
    {
        assert(write(pipefd[1], payload, sizeof(payload)) == (ssize_t)sizeof(payload));
        assert(fc_test_watcher_read_retry(pipefd[0], buffer, sizeof(buffer),
                                         &stop, interrupted, 0, &attempts) ==
               (ssize_t)sizeof(payload));
        assert(attempts == interrupted + 1);
        assert(memcmp(buffer, payload, sizeof(buffer)) == 0);
    }

    assert(write(pipefd[1], payload, sizeof(payload)) == (ssize_t)sizeof(payload));
    memset(buffer, 'x', sizeof(buffer));
    const char sentinel[] = {'x', 'x', 'x', 'x', 'x'};
    errno = 0;
    assert(fc_test_watcher_read_retry(pipefd[0], buffer, sizeof(buffer),
                                     &stop, 4, 0, &attempts) == -1);
    assert(errno == EINTR && attempts == 3);
    assert(memcmp(buffer, sentinel, sizeof(buffer)) == 0);

    for (unsigned int cancel_at = 1; cancel_at <= 3; ++cancel_at)
    {
        atomic_store(&stop, 0);
        errno = 0;
        assert(fc_test_watcher_read_retry(pipefd[0], buffer, sizeof(buffer),
                                         &stop, 4, cancel_at, &attempts) == -1);
        assert(errno == ECANCELED && attempts == cancel_at);
        assert(memcmp(buffer, sentinel, sizeof(buffer)) == 0);
    }
    errno = 0;
    assert(fc_test_watcher_read_retry(pipefd[0], buffer, sizeof(buffer),
                                     &stop, 0, 0, &attempts) == -1);
    assert(errno == ECANCELED && attempts == 0);
    assert(memcmp(buffer, sentinel, sizeof(buffer)) == 0);
    atomic_store(&stop, 0);
    assert(fc_test_watcher_read_retry(pipefd[0], buffer, sizeof(buffer),
                                     &stop, 0, 0, &attempts) ==
           (ssize_t)sizeof(payload));
    assert(attempts == 1 && memcmp(buffer, payload, sizeof(buffer)) == 0);
    errno = 0;
    assert(fc_test_watcher_read_retry(pipefd[0], buffer, sizeof(buffer),
                                     &stop, 0, 0, &attempts) == -1);
    assert(errno == EAGAIN && attempts == 1);
    assert(close(pipefd[0]) == 0 && close(pipefd[1]) == 0);
}

typedef struct
{
    const char *root;
    unsigned int interruptions;
    unsigned int cancel_at;
    unsigned int attempts;
    int result;
    int error;
} ReadRetryFixture;

static void *watcher_retry_entry(void *argument)
{
    ReadRetryFixture *fixture = argument;
    fixture->result = fc_test_start_watcher_read_retry(
        fixture->root, &ctx, fixture->interruptions, fixture->cancel_at,
        &fixture->attempts);
    fixture->error = errno;
    return NULL;
}

/* Real inotify registration/poll/cleanup; inject EINTR only at read.
 * Rename the disposable root to produce a terminal record deterministically.
 * The fixture is exclusively owned; thread results are read after join. */
static void test_watcher_read_retry_lifecycle(void)
{
    char parent[] = "/tmp/fc-watch-retry-XXXXXX";
    assert(mkdtemp(parent) != NULL);
    char root[256], relocated[256], original[256], preserved[256];
    int n = snprintf(root, sizeof root, "%s/root", parent);
    assert(n > 0 && (size_t)n < sizeof root);
    n = snprintf(relocated, sizeof relocated, "%s/relocated", parent);
    assert(n > 0 && (size_t)n < sizeof relocated);
    n = snprintf(original, sizeof original, "%s/keep.txt", root);
    assert(n > 0 && (size_t)n < sizeof original);
    n = snprintf(preserved, sizeof preserved, "%s/keep.txt", relocated);
    assert(n > 0 && (size_t)n < sizeof preserved);

    const struct {
        unsigned int interruptions, cancel_at, attempts;
        int result, error;
    } cases[] = {
        {2, 0, 3, -1, ESTALE},
        {4, 0, 3, -1, EINTR},
        {4, 1, 1, 0, 0},
        {4, 2, 2, 0, 0},
        {4, 3, 3, 0, 0},
        {0, 0, 1, -1, ESTALE}
    };
    size_t baseline = watcher_fd_count();
    unsigned long seen = atomic_load(&ctx.metrics.events_seen);
    unsigned long queued = atomic_load(&ctx.metrics.events_enqueued);
    unsigned long dry = atomic_load(&ctx.metrics.dry_run_moves);
    unsigned long moved = atomic_load(&ctx.metrics.files_moved);
    assert(ctx.num_workers == 0);
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i)
    {
        assert(mkdir(root, 0700) == 0);
        int fd = open(original, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600);
        assert(fd >= 0 && write(fd, "keep", 4) == 4 && close(fd) == 0);
        atomic_store(&ctx.running, 1);
        atomic_store(&ctx.stop_signal, 0);
        atomic_store(&ctx.watcher_error, 0);
        atomic_store(&ctx.metrics.watcher_idle_polls, 0);
        ReadRetryFixture fixture = {
            .root = root, .interruptions = cases[i].interruptions,
            .cancel_at = cases[i].cancel_at
        };
        pthread_t watcher;
        assert(pthread_create(&watcher, NULL, watcher_retry_entry, &fixture) == 0);
        for (int wait = 0; wait < 3000 &&
             atomic_load(&ctx.metrics.watcher_idle_polls) == 0 &&
             atomic_load(&ctx.watcher_error) == 0; ++wait)
            sleep_milliseconds(1);
        assert(atomic_load(&ctx.watcher_error) == 0);
        assert(atomic_load(&ctx.metrics.watcher_idle_polls) > 0);
        assert(watcher_fd_count() == baseline + 1);
        assert(rename(root, relocated) == 0);
        assert(pthread_join(watcher, NULL) == 0);
        assert(fixture.result == cases[i].result);
        assert(fixture.attempts == cases[i].attempts);
        assert(atomic_load(&ctx.watcher_error) == cases[i].error);
        if (fixture.result < 0)
            assert(fixture.error == cases[i].error);
        assert(atomic_load(&ctx.stop_signal) == (cases[i].cancel_at != 0));
        atomic_store(&ctx.running, 0);
        assert(watcher_fd_count() == baseline);
        assert(atomic_load(&ctx.metrics.events_seen) == seen);
        assert(atomic_load(&ctx.metrics.events_enqueued) == queued);
        assert(atomic_load(&ctx.metrics.dry_run_moves) == dry);
        assert(atomic_load(&ctx.metrics.files_moved) == moved);
        char bytes[5] = {0};
        fd = open(preserved, O_RDONLY | O_CLOEXEC);
        assert(fd >= 0 && read(fd, bytes, sizeof bytes) == 4);
        assert(memcmp(bytes, "keep", 4) == 0 && close(fd) == 0);
        assert(unlink(preserved) == 0 && rmdir(relocated) == 0);
    }
    assert(rmdir(parent) == 0);
    assert(watcher_fd_count() == baseline);
    puts("watcher_read_retry_lifecycle=PASS; six real registration cycles, synthetic EINTR");
}

/* Exclusive fixture setup/verification, only before start or after join. */
static void fill_watcher_fixture_ring(void)
{
    lf_init(&ctx.queues[0]);
    for (int i = 0; i < QUEUE_SIZE - 1; ++i)
    {
        FileEvent event = {.type = FILE_CREATED};
        int n = snprintf(event.path, sizeof(event.path), "fixture-%d", i);
        assert(n > 0 && (size_t)n < sizeof(event.path));
        assert(lf_enqueue(&ctx.queues[0], &event) == 1);
    }
}

static void drain_watcher_fixture_ring(void)
{
    for (int i = 0; i < QUEUE_SIZE - 1; ++i)
    {
        FileEvent event;
        char expected[32];
        assert(snprintf(expected, sizeof(expected), "fixture-%d", i) > 0);
        assert(lf_dequeue(&ctx.queues[0], &event) == 1);
        assert(event.type == FILE_CREATED && strcmp(event.path, expected) == 0);
    }
    assert(lf_is_empty(&ctx.queues[0]));
}

/* Full real SPSC ring, exclusive fixture (no worker or watcher thread).
 * Verify cancellation after interrupted backoff, not wall-clock latency. */
static void test_watcher_backoff_cancellation(void)
{
    const struct {
        unsigned int interruptions;
        int stop_running, prior_error, expected_error;
    } cases[] = {
        {1, 0, 0, ECANCELED},
        {3, 0, 0, ECANCELED},
        {3, 1, 0, ECANCELED},
        {3, 1, EIO, EIO}
    };
    char batch[2 * (sizeof(struct inotify_event) + 16)] = {0};
    const struct inotify_event header = {.wd = 1, .mask = IN_CREATE, .len = 16};
    const size_t record_size = sizeof(header) + 16;
    memcpy(batch, &header, sizeof(header));
    memcpy(batch + sizeof(header), "pending.txt", sizeof("pending.txt"));
    memcpy(batch + record_size, &header, sizeof(header));
    memcpy(batch + record_size + sizeof(header), "later.txt", sizeof("later.txt"));

    assert(ctx.num_workers == 0);
    ctx.num_workers = 1;
    for (size_t k = 0; k < sizeof(cases) / sizeof(cases[0]); ++k)
    {
        fill_watcher_fixture_ring();
        const int head = atomic_load(&ctx.queues[0].head);
        const int tail = atomic_load(&ctx.queues[0].tail);
        const unsigned long seen = atomic_load(&ctx.metrics.events_seen);
        const unsigned long watched = atomic_load(&ctx.metrics.watcher_events);
        const unsigned long queued = atomic_load(&ctx.metrics.events_enqueued);
        const unsigned long waits = atomic_load(&ctx.metrics.queue_backpressure_waits);
        const unsigned long dry = atomic_load(&ctx.metrics.dry_run_moves);
        const unsigned long moved = atomic_load(&ctx.metrics.files_moved);
        atomic_store(&ctx.running, 1);
        atomic_store(&ctx.stop_signal, 0);
        atomic_store(&ctx.watcher_error, cases[k].prior_error);
        unsigned int attempts = 0;
        errno = 0;
        assert(fc_test_watcher_backoff_buffer(batch, sizeof(batch), "/unused",
                                              &ctx, cases[k].interruptions,
                                              cases[k].stop_running, &attempts) == -1);
        assert(errno == cases[k].expected_error);
        assert(attempts == cases[k].interruptions);
        assert(atomic_load(&ctx.running) == !cases[k].stop_running);
        assert(atomic_load(&ctx.stop_signal) == !cases[k].stop_running);
        assert(atomic_load(&ctx.watcher_error) == cases[k].prior_error);
        assert(atomic_load(&ctx.worker_error) == 0);
        assert(atomic_load(&ctx.metrics.events_seen) == seen + 1);
        assert(atomic_load(&ctx.metrics.watcher_events) == watched + 1);
        assert(atomic_load(&ctx.metrics.events_enqueued) == queued);
        assert(atomic_load(&ctx.metrics.queue_backpressure_waits) == waits + attempts);
        assert(atomic_load(&ctx.metrics.dry_run_moves) == dry);
        assert(atomic_load(&ctx.metrics.files_moved) == moved);
        assert(atomic_load(&ctx.queues[0].head) == head);
        assert(atomic_load(&ctx.queues[0].tail) == tail);
        drain_watcher_fixture_ring();
    }
    ctx.num_workers = 0;
    atomic_store(&ctx.running, 0);
    atomic_store(&ctx.stop_signal, 0);
    atomic_store(&ctx.watcher_error, 0);
    puts("watcher_backoff_cancellation=PASS cases=4 full_ring_fifo_preserved");
}

/* Real inotify and real nanosleep against a deliberately saturated ring.
 * No consumer or worker slot is started: cancellation precedes any enqueue
 * or notification. The main thread touches queue contents only before
 * pthread_create and after pthread_join. No synthetic fault is configured. */
static void test_live_watcher_backpressure_cancellation(void)
{
    char root[] = "/tmp/fc-watch-full-XXXXXX";
    assert(mkdtemp(root) != NULL);
    char path[256];
    int n = snprintf(path, sizeof(path), "%s/pending.txt", root);
    assert(n > 0 && (size_t)n < sizeof(path));
    const size_t baseline = watcher_fd_count();
    assert(ctx.num_workers == 0);
    assert(atomic_load(&ctx.active_workers) == 0);
    ctx.num_workers = 1; /* Stable dispatch route, not an active worker. */
    for (int clear_running = 0; clear_running <= 1; ++clear_running)
    {
        fill_watcher_fixture_ring();
        const int head = atomic_load(&ctx.queues[0].head);
        const int tail = atomic_load(&ctx.queues[0].tail);
        const unsigned long seen = atomic_load(&ctx.metrics.events_seen);
        const unsigned long watched = atomic_load(&ctx.metrics.watcher_events);
        const unsigned long queued = atomic_load(&ctx.metrics.events_enqueued);
        const unsigned long waits = atomic_load(&ctx.metrics.queue_backpressure_waits);
        const unsigned long dry = atomic_load(&ctx.metrics.dry_run_moves);
        const unsigned long moved = atomic_load(&ctx.metrics.files_moved);
        const unsigned long failures = atomic_load(&ctx.metrics.move_failures);
        atomic_store(&ctx.running, 1);
        atomic_store(&ctx.stop_signal, 0);
        atomic_store(&ctx.watcher_error, 0);
        atomic_store(&ctx.metrics.watcher_idle_polls, 0);
        pthread_t watcher;
        assert(pthread_create(&watcher, NULL, watcher_entry, root) == 0);
        for (int wait = 0; wait < 3000 &&
             atomic_load(&ctx.metrics.watcher_idle_polls) == 0 &&
             atomic_load(&ctx.watcher_error) == 0; ++wait)
            sleep_milliseconds(1);
        assert(atomic_load(&ctx.watcher_error) == 0);
        assert(atomic_load(&ctx.metrics.watcher_idle_polls) > 0);
        assert(watcher_fd_count() == baseline + 1);
        int fd = open(path, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600);
        assert(fd >= 0 && write(fd, "keep", 4) == 4 && close(fd) == 0);
        struct stat before, after;
        assert(lstat(path, &before) == 0);
        for (int wait = 0; wait < 3000 &&
             atomic_load(&ctx.metrics.queue_backpressure_waits) == waits &&
             atomic_load(&ctx.watcher_error) == 0; ++wait)
            sleep_milliseconds(1);
        /* Observed failed enqueue, not a fixed delay or a guessed readiness. */
        assert(atomic_load(&ctx.watcher_error) == 0);
        assert(atomic_load(&ctx.metrics.queue_backpressure_waits) > waits);
        assert(atomic_load(&ctx.metrics.events_enqueued) == queued);
        if (clear_running)
            atomic_store(&ctx.running, 0);
        else
            atomic_store(&ctx.stop_signal, 1);
        assert(pthread_join(watcher, NULL) == 0);
        assert(atomic_load(&ctx.watcher_error) == (clear_running ? ECANCELED : 0));
        assert(atomic_load(&ctx.worker_error) == 0);
        assert(atomic_load(&ctx.metrics.events_seen) == seen + 1);
        assert(atomic_load(&ctx.metrics.watcher_events) == watched + 1);
        assert(atomic_load(&ctx.metrics.events_enqueued) == queued);
        assert(atomic_load(&ctx.metrics.dry_run_moves) == dry);
        assert(atomic_load(&ctx.metrics.files_moved) == moved);
        assert(atomic_load(&ctx.metrics.move_failures) == failures);
        assert(atomic_load(&ctx.queues[0].head) == head);
        assert(atomic_load(&ctx.queues[0].tail) == tail);
        assert(watcher_fd_count() == baseline);
        drain_watcher_fixture_ring();
        char bytes[5] = {0};
        fd = open(path, O_RDONLY | O_CLOEXEC);
        assert(fd >= 0 && read(fd, bytes, sizeof(bytes)) == 4);
        assert(memcmp(bytes, "keep", 4) == 0 && close(fd) == 0);
        assert(lstat(path, &after) == 0);
        assert(before.st_dev == after.st_dev && before.st_ino == after.st_ino);
        assert(before.st_mode == after.st_mode && before.st_size == after.st_size);
        assert(unlink(path) == 0);
        atomic_store(&ctx.running, 0);
        atomic_store(&ctx.stop_signal, 0);
        atomic_store(&ctx.watcher_error, 0);
    }
    ctx.num_workers = 0;
    assert(rmdir(root) == 0 && watcher_fd_count() == baseline);
    puts("watcher_live_backpressure_cancellation=PASS cases=2 fifo_and_fixture_preserved");
}

/* Compare the actual preview diagnostics, after restoring stderr and
 * joining both threads. Exact order/count detects duplicate or substituted
 * paths even when aggregate preview counters would still match. */
static void expect_watcher_preview_line(FILE *trace, const char *path)
{
    char expected[512], observed[512];
    int n = snprintf(expected, sizeof(expected), "Would move: %s -> Others/\n", path);
    assert(n > 0 && (size_t)n < sizeof(expected));
    if (!fgets(observed, sizeof(observed), trace))
    {
        fprintf(stderr, "Missing watcher preview: %s", expected);
        assert(0);
    }
    if (strcmp(observed, expected) != 0)
    {
        fprintf(stderr, "Watcher preview mismatch: expected %sreceived %s",
                expected, observed);
        assert(0);
    }
}

static void verify_watcher_preview_trace(FILE *trace, char paths[3][256],
                                         unsigned int admitted)
{
    assert(fseek(trace, 0, SEEK_SET) == 0);
    for (int i = 0; i < QUEUE_SIZE - 1; ++i)
    {
        char path[32];
        int n = snprintf(path, sizeof(path), "fixture-%d", i);
        assert(n > 0 && (size_t)n < sizeof(path));
        expect_watcher_preview_line(trace, path);
    }
    for (unsigned int i = 0; i < admitted; ++i)
        expect_watcher_preview_line(trace, paths[i]);
    assert(fgetc(trace) == EOF && !ferror(trace));
}

/* The real worker holds one dequeued fixture at the existing test gate.
 * The watcher fills that freed slot, then encounters a full ring on the
 * second real event. No controller queue access while either thread lives.
 * Exercise both resume and cancel before releasing the consumer. */
static void test_live_watcher_consumer_recovery(void)
{
    char root[] = "/tmp/fc-watch-recovery-XXXXXX";
    assert(mkdtemp(root) != NULL);
    char paths[3][256];
    const char *names[] = {"first.txt", "pending.txt", "resumed.txt"};
    for (size_t i = 0; i < 3; ++i)
    {
        int n = snprintf(paths[i], sizeof(paths[i]), "%s/%s", root, names[i]);
        assert(n > 0 && (size_t)n < sizeof(paths[i]));
    }
    const size_t initial_fds = watcher_fd_count();
    for (int cancel = 0; cancel <= 1; ++cancel)
    {
        /* Two extra descriptors belong exclusively to the capture fixture.
         * tmpfile is anonymous/unlinked; never write to a user path. */
        FILE *trace = tmpfile();
        assert(trace != NULL);
        int saved_stderr = dup(STDERR_FILENO);
        assert(saved_stderr >= 0);
        assert(fflush(stderr) == 0);
        assert(dup2(fileno(trace), STDERR_FILENO) == STDERR_FILENO);
        const size_t baseline = watcher_fd_count();
        assert(baseline == initial_fds + 2);
        assert(ctx.num_workers == 0);
        assert(atomic_load(&ctx.active_workers) == 0);
        fill_watcher_fixture_ring();
        const unsigned long seen = atomic_load(&ctx.metrics.events_seen);
        const unsigned long watched = atomic_load(&ctx.metrics.watcher_events);
        const unsigned long queued = atomic_load(&ctx.metrics.events_enqueued);
        const unsigned long waits = atomic_load(&ctx.metrics.queue_backpressure_waits);
        const unsigned long dry = atomic_load(&ctx.metrics.dry_run_moves);
        const unsigned long moved = atomic_load(&ctx.metrics.files_moved);
        const unsigned long failures = atomic_load(&ctx.metrics.move_failures);
        atomic_store(&ctx.running, 1);
        atomic_store(&ctx.stop_signal, 0);
        atomic_store(&ctx.watcher_error, 0);
        atomic_store(&ctx.metrics.watcher_idle_polls, 0);
        assert(atomic_load(&ctx.dry_run) == 1);
        fc_test_pause_worker_before_process();
        assert(start_workers(&ctx, 1) == 0);
        assert(fc_test_wait_for_worker_pause(3000) == 0);
        assert(atomic_load(&ctx.active_workers) == 1);
        assert(atomic_load(&ctx.metrics.dry_run_moves) == dry);
        assert(watcher_fd_count() == baseline + 1);

        pthread_t watcher;
        assert(pthread_create(&watcher, NULL, watcher_entry, root) == 0);
        for (int wait = 0; wait < 3000 &&
             atomic_load(&ctx.metrics.watcher_idle_polls) == 0 &&
             atomic_load(&ctx.watcher_error) == 0; ++wait)
            sleep_milliseconds(1);
        assert(atomic_load(&ctx.watcher_error) == 0);
        assert(atomic_load(&ctx.metrics.watcher_idle_polls) > 0);
        assert(watcher_fd_count() == baseline + 2);
        struct stat before[3], after;
        int fd = open(paths[0], O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600);
        assert(fd >= 0 && write(fd, "keep", 4) == 4 && close(fd) == 0);
        assert(lstat(paths[0], &before[0]) == 0);
        for (int wait = 0; wait < 3000 &&
             atomic_load(&ctx.metrics.events_enqueued) == queued &&
             atomic_load(&ctx.watcher_error) == 0; ++wait)
            sleep_milliseconds(1);
        assert(atomic_load(&ctx.metrics.events_enqueued) == queued + 1);
        assert(atomic_load(&ctx.metrics.queue_backpressure_waits) == waits);

        fd = open(paths[1], O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600);
        assert(fd >= 0 && write(fd, "keep", 4) == 4 && close(fd) == 0);
        assert(lstat(paths[1], &before[1]) == 0);
        for (int wait = 0; wait < 3000 &&
             atomic_load(&ctx.metrics.queue_backpressure_waits) == waits &&
             atomic_load(&ctx.watcher_error) == 0; ++wait)
            sleep_milliseconds(1);
        assert(atomic_load(&ctx.metrics.queue_backpressure_waits) > waits);
        assert(atomic_load(&ctx.metrics.events_enqueued) == queued + 1);
        assert(atomic_load(&ctx.metrics.events_seen) == seen + 2);
        assert(atomic_load(&ctx.metrics.dry_run_moves) == dry);
        assert(atomic_load(&ctx.active_workers) == 1);
        assert(atomic_load(&ctx.watcher_error) == 0);
        assert(atomic_load(&ctx.worker_error) == 0);

        if (cancel)
        {
            /* Stop intake first, while the pending record cannot fit. */
            atomic_store(&ctx.stop_signal, 1);
            assert(pthread_join(watcher, NULL) == 0);
            assert(watcher_fd_count() == baseline + 1);
            assert(atomic_load(&ctx.metrics.events_enqueued) == queued + 1);
            fc_test_release_worker();
        }
        else
        {
            fc_test_release_worker();
            const unsigned long target = dry + QUEUE_SIZE + 1UL;
            for (int wait = 0; wait < 5000 &&
                 atomic_load(&ctx.metrics.dry_run_moves) < target &&
                 atomic_load(&ctx.worker_error) == 0 &&
                 atomic_load(&ctx.watcher_error) == 0; ++wait)
                sleep_milliseconds(1);
            assert(atomic_load(&ctx.metrics.dry_run_moves) == target);
            assert(atomic_load(&ctx.metrics.events_enqueued) == queued + 2);
            /* An additional real event proves intake resumes after recovery. */
            fd = open(paths[2], O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600);
            assert(fd >= 0 && write(fd, "keep", 4) == 4 && close(fd) == 0);
            assert(lstat(paths[2], &before[2]) == 0);
            for (int wait = 0; wait < 3000 &&
                 atomic_load(&ctx.metrics.dry_run_moves) < target + 1 &&
                 atomic_load(&ctx.worker_error) == 0 &&
                 atomic_load(&ctx.watcher_error) == 0; ++wait)
                sleep_milliseconds(1);
            assert(atomic_load(&ctx.metrics.dry_run_moves) == target + 1);
            atomic_store(&ctx.stop_signal, 1);
            assert(pthread_join(watcher, NULL) == 0);
            assert(watcher_fd_count() == baseline + 1);
        }

        /* Producers have joined; worker shutdown may now drain and close. */
        int joined = join_workers(&ctx);
        /* Restore the diagnostic stream before reporting trace mismatches. */
        assert(fflush(stderr) == 0);
        assert(dup2(saved_stderr, STDERR_FILENO) == STDERR_FILENO);
        assert(close(saved_stderr) == 0);
        assert(joined == 0);
        const unsigned long admitted = cancel ? 1UL : 3UL;
        const unsigned long observed = cancel ? 2UL : 3UL;
        assert(atomic_load(&ctx.metrics.events_seen) == seen + observed);
        assert(atomic_load(&ctx.metrics.watcher_events) == watched + observed);
        assert(atomic_load(&ctx.metrics.events_enqueued) == queued + admitted);
        assert(atomic_load(&ctx.metrics.dry_run_moves) == dry + QUEUE_SIZE - 1UL + admitted);
        assert(atomic_load(&ctx.metrics.files_moved) == moved);
        assert(atomic_load(&ctx.metrics.move_failures) == failures);
        assert(atomic_load(&ctx.watcher_error) == 0);
        assert(atomic_load(&ctx.worker_error) == 0);
        assert(atomic_load(&ctx.active_workers) == 0);
        assert(ctx.num_workers == 0 && ctx.efd[0] == -1);
        assert(lf_is_empty(&ctx.queues[0]));
        int expected_index = (int)((QUEUE_SIZE - 1UL + admitted) % QUEUE_SIZE);
        assert(atomic_load(&ctx.queues[0].head) == expected_index);
        assert(atomic_load(&ctx.queues[0].tail) == expected_index);
        assert(watcher_fd_count() == baseline - 1);
        verify_watcher_preview_trace(trace, paths, (unsigned int)admitted);
        assert(fclose(trace) == 0);
        assert(watcher_fd_count() == initial_fds);
        for (size_t i = 0; i < (cancel ? 2U : 3U); ++i)
        {
            char bytes[5] = {0};
            fd = open(paths[i], O_RDONLY | O_CLOEXEC);
            assert(fd >= 0 && read(fd, bytes, sizeof(bytes)) == 4);
            assert(memcmp(bytes, "keep", 4) == 0 && close(fd) == 0);
            assert(lstat(paths[i], &after) == 0);
            assert(before[i].st_dev == after.st_dev && before[i].st_ino == after.st_ino);
            assert(before[i].st_mode == after.st_mode && before[i].st_size == after.st_size);
            assert(unlink(paths[i]) == 0);
        }
        atomic_store(&ctx.stop_signal, 0);
    }
    assert(rmdir(root) == 0 && watcher_fd_count() == initial_fds);
    puts("watcher_live_consumer_recovery=PASS resume=1 cancel=1 exact_fifo_counts_and_indices");
}

/* Real inotify producer and real gated worker. Admit all three events
 * before releasing the worker, then observe an idle poll after admission.
 * The controller never clears running in the corrupt-map case. This tests
 * cancellation with no enqueue in flight, not the saturated admission race. */
static void test_watcher_worker_route_cancellation(void)
{
    char root[] = "/tmp/fc-watch-route-XXXXXX";
    assert(mkdtemp(root) != NULL);
    char paths[3][256];
    const char *names[] = {"bad.jpg", "good.txt", "plain"};
    for (size_t i = 0; i < 3; ++i)
    {
        int n = snprintf(paths[i], sizeof(paths[i]), "%s/%s", root, names[i]);
        assert(n > 0 && (size_t)n < sizeof(paths[i]));
    }
    Classifier original = ctx.classifier;
    HashEntry map_entries[8] = {0};
    HashMap map;
    const size_t baseline = watcher_fd_count();
    for (int corrupt = 1; corrupt >= 0; --corrupt)
    {
        assert(ctx.num_workers == 0 && atomic_load(&ctx.active_workers) == 0);
        hashmap_init(&map, map_entries, 8);
        assert(hashmap_put(&map, ".jpg", "Images/") == 0);
        assert(hashmap_put(&map, ".txt", "Text/") == 0);
        if (corrupt)
        {
            HashEntry *bad = NULL;
            for (size_t i = 0; i < map.capacity; ++i)
                if (map_entries[i].used == 1 && strcmp(map_entries[i].key, ".jpg") == 0)
                    bad = &map_entries[i];
            assert(bad != NULL);
            memset(bad->value, 'x', sizeof(bad->value));
        }
        classifier_init(&ctx.classifier, &map, "Others/");
        unsigned char snapshot[sizeof(map_entries)];
        memcpy(snapshot, map_entries, sizeof(snapshot));
        const unsigned long seen = atomic_load(&ctx.metrics.events_seen);
        const unsigned long watched = atomic_load(&ctx.metrics.watcher_events);
        const unsigned long queued = atomic_load(&ctx.metrics.events_enqueued);
        const unsigned long waits = atomic_load(&ctx.metrics.queue_backpressure_waits);
        const unsigned long dry = atomic_load(&ctx.metrics.dry_run_moves);
        const unsigned long failures = atomic_load(&ctx.metrics.move_failures);
        const unsigned long moved = atomic_load(&ctx.metrics.files_moved);
        atomic_store(&ctx.running, 1);
        atomic_store(&ctx.stop_signal, 0);
        atomic_store(&ctx.watcher_error, 0);
        atomic_store(&ctx.metrics.watcher_idle_polls, 0);
        assert(atomic_load(&ctx.dry_run) == 1);
        lf_init(&ctx.queues[0]);
        fc_test_pause_worker_before_process();
        assert(start_workers(&ctx, 1) == 0);
        int worker_fd = ctx.efd[0];
        assert(worker_fd >= 0);
        pthread_t watcher;
        assert(pthread_create(&watcher, NULL, watcher_entry, root) == 0);
        for (int wait = 0; wait < 3000 &&
             atomic_load(&ctx.metrics.watcher_idle_polls) == 0 &&
             atomic_load(&ctx.watcher_error) == 0; ++wait)
            sleep_milliseconds(1);
        assert(atomic_load(&ctx.metrics.watcher_idle_polls) > 0);
        assert(atomic_load(&ctx.watcher_error) == 0);
        assert(watcher_fd_count() == baseline + 2);

        struct stat before[3], after;
        for (size_t i = 0; i < 3; ++i)
        {
            int fd = open(paths[i], O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600);
            assert(fd >= 0 && write(fd, "keep", 4) == 4 && close(fd) == 0);
            assert(lstat(paths[i], &before[i]) == 0);
            for (int wait = 0; wait < 3000 &&
                 atomic_load(&ctx.metrics.events_enqueued) < queued + i + 1 &&
                 atomic_load(&ctx.watcher_error) == 0; ++wait)
                sleep_milliseconds(1);
            assert(atomic_load(&ctx.metrics.events_enqueued) == queued + i + 1);
            if (i == 0)
                assert(fc_test_wait_for_worker_pause(3000) == 0);
        }
        /* Idle after the last admitted event establishes notification and
         * buffer processing completion before the worker changes running. */
        const unsigned long idle = atomic_load(&ctx.metrics.watcher_idle_polls);
        for (int wait = 0; wait < 3000 &&
             atomic_load(&ctx.metrics.watcher_idle_polls) == idle &&
             atomic_load(&ctx.watcher_error) == 0; ++wait)
            sleep_milliseconds(1);
        assert(atomic_load(&ctx.metrics.watcher_idle_polls) > idle);
        assert(atomic_load(&ctx.watcher_error) == 0);
        assert(atomic_load(&ctx.active_workers) == 1);
        assert(atomic_load(&ctx.running) == 1 && atomic_load(&ctx.worker_error) == 0);
        assert(atomic_load(&ctx.metrics.dry_run_moves) == dry);
        assert(atomic_load(&ctx.metrics.move_failures) == failures);
        fc_test_release_worker();

        const unsigned long rejected = corrupt ? 1UL : 0UL;
        for (int wait = 0; wait < 5000; ++wait)
        {
            if (atomic_load(&ctx.metrics.dry_run_moves) == dry + 3UL - rejected &&
                atomic_load(&ctx.metrics.move_failures) == failures + rejected &&
                atomic_load(&ctx.active_workers) == 0 &&
                (!corrupt || atomic_load(&ctx.running) == 0))
                break;
            sleep_milliseconds(1);
        }
        assert(atomic_load(&ctx.worker_error) == corrupt);
        assert(atomic_load(&ctx.running) == !corrupt);
        assert(atomic_load(&ctx.metrics.dry_run_moves) == dry + 3UL - rejected);
        assert(atomic_load(&ctx.metrics.move_failures) == failures + rejected);
        if (!corrupt)
            atomic_store(&ctx.stop_signal, 1);
        assert(pthread_join(watcher, NULL) == 0);
        assert(atomic_load(&ctx.stop_signal) == !corrupt);
        assert(atomic_load(&ctx.watcher_error) == 0);
        assert(watcher_fd_count() == baseline + 1);
        errno = 0;
        int joined = join_workers(&ctx);
        if (corrupt)
            assert(joined == -1 && errno == EIO);
        else
            assert(joined == 0);
        assert(ctx.num_workers == 0 && ctx.efd[0] == -1);
        assert(atomic_load(&ctx.active_workers) == 0);
        assert(atomic_load(&ctx.running) == 0);
        assert(lf_is_empty(&ctx.queues[0]));
        assert(atomic_load(&ctx.queues[0].head) == 3);
        assert(atomic_load(&ctx.queues[0].tail) == 3);
        assert(atomic_load(&ctx.metrics.events_seen) == seen + 3);
        assert(atomic_load(&ctx.metrics.watcher_events) == watched + 3);
        assert(atomic_load(&ctx.metrics.events_enqueued) == queued + 3);
        assert(atomic_load(&ctx.metrics.queue_backpressure_waits) == waits);
        assert(atomic_load(&ctx.metrics.files_moved) == moved);
        assert(map.size == 2 && memcmp(snapshot, map_entries, sizeof(snapshot)) == 0);
        errno = 0;
        assert(fcntl(worker_fd, F_GETFD) == -1 && errno == EBADF);
        assert(watcher_fd_count() == baseline);
        for (size_t i = 0; i < 3; ++i)
        {
            char bytes[5] = {0};
            int fd = open(paths[i], O_RDONLY | O_CLOEXEC);
            assert(fd >= 0 && read(fd, bytes, sizeof(bytes)) == 4);
            assert(memcmp(bytes, "keep", 4) == 0 && close(fd) == 0);
            assert(lstat(paths[i], &after) == 0);
            assert(before[i].st_dev == after.st_dev && before[i].st_ino == after.st_ino);
            assert(before[i].st_mode == after.st_mode && before[i].st_size == after.st_size);
            assert(unlink(paths[i]) == 0);
        }
        atomic_store(&ctx.stop_signal, 0);
    }
    ctx.classifier = original;
    assert(rmdir(root) == 0 && watcher_fd_count() == baseline);
    puts("watcher_worker_route_cancellation=PASS corrupt=1 recovery=1 admitted_drain=3");
}

/* Actual watcher publication is paused after its intake check. Two actual
 * workers must observe cancellation and the outstanding producer before
 * release, including the consumer on the other queue. */
static void test_watcher_inflight_admission(void)
{
    char root[] = "/tmp/fc-watch-inflight-XXXXXX";
    assert(mkdtemp(root) != NULL);
    char bad_path[256], late_path[256];
    int n = snprintf(bad_path, sizeof(bad_path), "%s/bad.jpg", root);
    assert(n > 0 && (size_t)n < sizeof(bad_path));
    Classifier original = ctx.classifier;
    const size_t baseline = watcher_fd_count();
    for (int other = 0; other <= 1; ++other)
    {
        HashEntry map_entries[8] = {0};
        HashMap map;
        hashmap_init(&map, map_entries, 8);
        assert(hashmap_put(&map, ".jpg", "Images/") == 0);
        assert(hashmap_put(&map, ".txt", "Text/") == 0);
        HashEntry *bad = NULL;
        for (size_t i = 0; i < map.capacity; ++i)
            if (map_entries[i].used == 1 && strcmp(map_entries[i].key, ".jpg") == 0)
                bad = &map_entries[i];
        assert(bad != NULL);
        memset(bad->value, 'x', sizeof(bad->value));
        unsigned char snapshot[sizeof(map_entries)];
        memcpy(snapshot, map_entries, sizeof(snapshot));
        classifier_init(&ctx.classifier, &map, "Others/");
        const unsigned long seen = atomic_load(&ctx.metrics.events_seen);
        const unsigned long watched = atomic_load(&ctx.metrics.watcher_events);
        const unsigned long queued = atomic_load(&ctx.metrics.events_enqueued);
        const unsigned long dry = atomic_load(&ctx.metrics.dry_run_moves);
        const unsigned long failures = atomic_load(&ctx.metrics.move_failures);
        const unsigned long moved = atomic_load(&ctx.metrics.files_moved);
        const unsigned long waits = atomic_load(&ctx.metrics.queue_backpressure_waits);
        atomic_store(&ctx.running, 1);
        atomic_store(&ctx.stop_signal, 0);
        atomic_store(&ctx.watcher_error, 0);
        atomic_store(&ctx.metrics.watcher_idle_polls, 0);
        assert(atomic_load(&ctx.dry_run) == 1);
        lf_init(&ctx.queues[0]);
        lf_init(&ctx.queues[1]);
        fc_test_pause_worker_before_process();
        assert(start_workers(&ctx, 2) == 0);
        const int bad_slot = dispatch(&ctx, bad_path);
        assert(bad_slot >= 0 && bad_slot < 2);
        const int late_slot = bad_slot ^ other;
        int matched = 0;
        for (int i = 0; i < 32; ++i)
        {
            n = snprintf(late_path, sizeof(late_path), "%s/late-%d.txt", root, i);
            assert(n > 0 && (size_t)n < sizeof(late_path));
            if (dispatch(&ctx, late_path) == late_slot)
            {
                matched = 1;
                break;
            }
        }
        assert(matched);
        int fds[2] = {ctx.efd[0], ctx.efd[1]};
        pthread_t watcher;
        assert(pthread_create(&watcher, NULL, watcher_entry, root) == 0);
        for (int wait = 0; wait < 3000 &&
             atomic_load(&ctx.metrics.watcher_idle_polls) == 0; ++wait)
            sleep_milliseconds(1);
        assert(atomic_load(&ctx.metrics.watcher_idle_polls) > 0);
        assert(watcher_fd_count() == baseline + 3);
        const char *paths[2] = {bad_path, late_path};
        struct stat before[2], after;
        int fd = open(bad_path, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600);
        assert(fd >= 0 && write(fd, "keep", 4) == 4 && close(fd) == 0);
        assert(lstat(bad_path, &before[0]) == 0);
        assert(fc_test_wait_for_worker_pause(3000) == 0);
        for (int wait = 0; wait < 3000 &&
             (atomic_load(&ctx.metrics.events_enqueued) != queued + 1 ||
              atomic_load(&ctx.producer_inflight)); ++wait)
            sleep_milliseconds(1);
        assert(atomic_load(&ctx.metrics.events_enqueued) == queued + 1);
        assert(atomic_load(&ctx.producer_inflight) == 0);
        fc_test_pause_watcher_admission();
        fd = open(late_path, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600);
        assert(fd >= 0 && write(fd, "keep", 4) == 4 && close(fd) == 0);
        assert(lstat(late_path, &before[1]) == 0);
        for (int wait = 0; wait < 3000 &&
             !fc_test_watcher_admission_paused(); ++wait)
            sleep_milliseconds(1);
        assert(fc_test_watcher_admission_paused());
        assert(atomic_load(&ctx.producer_inflight) == 1);
        assert(atomic_load(&ctx.running) == 1);
        assert(atomic_load(&ctx.metrics.events_enqueued) == queued + 1);
        fc_test_release_worker();
        for (int wait = 0; wait < 3000 &&
             fc_test_worker_waiting_for_producer() != 3; ++wait)
            sleep_milliseconds(1);
        assert(fc_test_worker_waiting_for_producer() == 3);
        assert(atomic_load(&ctx.running) == 0);
        assert(atomic_load(&ctx.worker_error) == 1);
        assert(atomic_load(&ctx.metrics.move_failures) == failures + 1);
        assert(atomic_load(&ctx.metrics.dry_run_moves) == dry);
        assert(atomic_load(&ctx.active_workers) == 0);
        assert(atomic_load(&ctx.producer_inflight) == 1);
        fc_test_release_watcher_admission();
        assert(pthread_join(watcher, NULL) == 0);
        assert(atomic_load(&ctx.producer_inflight) == 0);
        /* The real watcher detects worker-originated cancellation while
         * processing its current buffer. Without a stop signal, its existing
         * contract returns ECANCELED rather than a clean idle-loop exit. */
        assert(atomic_load(&ctx.watcher_error) == ECANCELED);
        assert(atomic_load(&ctx.stop_signal) == 0);
        assert(watcher_fd_count() == baseline + 2);
        errno = 0;
        assert(join_workers(&ctx) == -1 && errno == EIO);
        assert(ctx.num_workers == 0 && atomic_load(&ctx.active_workers) == 0);
        for (int i = 0; i < 2; ++i)
        {
            int count = (i == bad_slot) + (i == late_slot);
            assert(lf_is_empty(&ctx.queues[i]));
            assert(atomic_load(&ctx.queues[i].head) == count);
            assert(atomic_load(&ctx.queues[i].tail) == count);
            assert(ctx.efd[i] == -1);
            errno = 0;
            assert(fcntl(fds[i], F_GETFD) == -1 && errno == EBADF);
        }
        assert(atomic_load(&ctx.metrics.events_seen) == seen + 2);
        assert(atomic_load(&ctx.metrics.watcher_events) == watched + 2);
        assert(atomic_load(&ctx.metrics.events_enqueued) == queued + 2);
        assert(atomic_load(&ctx.metrics.dry_run_moves) == dry + 1);
        assert(atomic_load(&ctx.metrics.move_failures) == failures + 1);
        assert(atomic_load(&ctx.metrics.files_moved) == moved);
        assert(atomic_load(&ctx.metrics.queue_backpressure_waits) == waits);
        assert(map.size == 2 && memcmp(snapshot, map_entries, sizeof(snapshot)) == 0);
        assert(watcher_fd_count() == baseline);
        for (int i = 0; i < 2; ++i)
        {
            char bytes[5] = {0};
            fd = open(paths[i], O_RDONLY | O_CLOEXEC);
            assert(fd >= 0 && read(fd, bytes, sizeof(bytes)) == 4);
            assert(memcmp(bytes, "keep", 4) == 0 && close(fd) == 0);
            assert(lstat(paths[i], &after) == 0);
            assert(before[i].st_dev == after.st_dev && before[i].st_ino == after.st_ino);
            assert(before[i].st_mode == after.st_mode && before[i].st_size == after.st_size);
            assert(unlink(paths[i]) == 0);
        }
    }
    ctx.classifier = original;
    assert(rmdir(root) == 0 && watcher_fd_count() == baseline);
    puts("watcher_inflight_admission=PASS same_queue=1 other_queue=1 workers=2");
}

/* A genuine full-ring enqueue fails before the test gate holds the watcher.
 * Worker-originated cancellation drains admitted work while the pending
 * event remains registered; releasing backoff must abandon that event. */
static void test_watcher_inflight_abandonment(void)
{
    char root[] = "/tmp/fc-watch-abandon-XXXXXX";
    assert(mkdtemp(root) != NULL);
    char paths[2][256];
    const char *names[] = {"first", "pending"};
    for (int i = 0; i < 2; ++i)
    {
        int n = snprintf(paths[i], sizeof(paths[i]), "%s/%s", root, names[i]);
        assert(n > 0 && (size_t)n < sizeof(paths[i]));
    }
    Classifier original = ctx.classifier;
    HashEntry entries_local[8] = {0};
    HashMap map;
    hashmap_init(&map, entries_local, 8);
    assert(hashmap_put(&map, ".jpg", "Images/") == 0);
    HashEntry *bad = NULL;
    for (size_t i = 0; i < map.capacity; ++i)
        if (entries_local[i].used == 1 && strcmp(entries_local[i].key, ".jpg") == 0)
            bad = &entries_local[i];
    assert(bad != NULL);
    memset(bad->value, 'x', sizeof(bad->value));
    unsigned char snapshot[sizeof(entries_local)];
    memcpy(snapshot, entries_local, sizeof(snapshot));
    classifier_init(&ctx.classifier, &map, "Others/");

    const size_t initial_fds = watcher_fd_count();
    FILE *trace = tmpfile();
    assert(trace != NULL);
    int saved_stderr = dup(STDERR_FILENO);
    assert(saved_stderr >= 0 && fflush(stderr) == 0);
    assert(dup2(fileno(trace), STDERR_FILENO) == STDERR_FILENO);
    const size_t baseline = watcher_fd_count();
    assert(baseline == initial_fds + 2);
    lf_init(&ctx.queues[0]);
    for (int i = 0; i < QUEUE_SIZE - 1; ++i)
    {
        FileEvent event = {.type = FILE_CREATED};
        int n = i == 0 ? snprintf(event.path, sizeof(event.path), "bad.jpg") :
                snprintf(event.path, sizeof(event.path), "fixture-%d", i);
        assert(n > 0 && (size_t)n < sizeof(event.path));
        assert(lf_enqueue(&ctx.queues[0], &event) == 1);
    }
    const unsigned long seen = atomic_load(&ctx.metrics.events_seen);
    const unsigned long watched = atomic_load(&ctx.metrics.watcher_events);
    const unsigned long queued = atomic_load(&ctx.metrics.events_enqueued);
    const unsigned long waits = atomic_load(&ctx.metrics.queue_backpressure_waits);
    const unsigned long dry = atomic_load(&ctx.metrics.dry_run_moves);
    const unsigned long failures = atomic_load(&ctx.metrics.move_failures);
    const unsigned long moved = atomic_load(&ctx.metrics.files_moved);
    atomic_store(&ctx.running, 1);
    atomic_store(&ctx.stop_signal, 0);
    atomic_store(&ctx.watcher_error, 0);
    atomic_store(&ctx.metrics.watcher_idle_polls, 0);
    assert(atomic_load(&ctx.dry_run) == 1);
    fc_test_pause_worker_before_process();
    assert(start_workers(&ctx, 1) == 0);
    assert(fc_test_wait_for_worker_pause(3000) == 0);
    int worker_fd = ctx.efd[0];
    pthread_t watcher;
    assert(pthread_create(&watcher, NULL, watcher_entry, root) == 0);
    for (int wait = 0; wait < 3000 &&
         atomic_load(&ctx.metrics.watcher_idle_polls) == 0; ++wait)
        sleep_milliseconds(1);
    assert(atomic_load(&ctx.metrics.watcher_idle_polls) > 0);
    assert(watcher_fd_count() == baseline + 2);

    struct stat before[2], after;
    int fd = open(paths[0], O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600);
    assert(fd >= 0 && write(fd, "keep", 4) == 4 && close(fd) == 0);
    assert(lstat(paths[0], &before[0]) == 0);
    for (int wait = 0; wait < 3000 &&
         (atomic_load(&ctx.metrics.events_enqueued) != queued + 1 ||
          atomic_load(&ctx.producer_inflight)); ++wait)
        sleep_milliseconds(1);
    assert(atomic_load(&ctx.metrics.events_enqueued) == queued + 1);
    assert(atomic_load(&ctx.producer_inflight) == 0);
    fc_test_pause_watcher_backoff();
    fd = open(paths[1], O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600);
    assert(fd >= 0 && write(fd, "keep", 4) == 4 && close(fd) == 0);
    assert(lstat(paths[1], &before[1]) == 0);
    for (int wait = 0; wait < 3000 &&
         !fc_test_watcher_admission_paused(); ++wait)
        sleep_milliseconds(1);
    assert(fc_test_watcher_admission_paused());
    assert(atomic_load(&ctx.metrics.queue_backpressure_waits) == waits + 1);
    assert(atomic_load(&ctx.metrics.events_enqueued) == queued + 1);
    assert(atomic_load(&ctx.producer_inflight) == 1);
    assert(atomic_load(&ctx.running) == 1);
    assert(atomic_load(&ctx.active_workers) == 1);
    fc_test_release_worker();
    for (int wait = 0; wait < 5000 &&
         !fc_test_worker_waiting_for_producer(); ++wait)
        sleep_milliseconds(1);
    assert(fc_test_worker_waiting_for_producer() == 1);
    assert(atomic_load(&ctx.running) == 0);
    assert(atomic_load(&ctx.worker_error) == 1);
    assert(atomic_load(&ctx.producer_inflight) == 1);
    assert(atomic_load(&ctx.active_workers) == 0);
    assert(atomic_load(&ctx.metrics.dry_run_moves) == dry + QUEUE_SIZE - 1UL);
    assert(atomic_load(&ctx.metrics.move_failures) == failures + 1);
    fc_test_release_watcher_admission();
    assert(pthread_join(watcher, NULL) == 0);
    assert(atomic_load(&ctx.watcher_error) == ECANCELED);
    assert(atomic_load(&ctx.stop_signal) == 0);
    assert(atomic_load(&ctx.producer_inflight) == 0);
    assert(watcher_fd_count() == baseline + 1);
    errno = 0;
    int joined = join_workers(&ctx);
    int join_errno = errno;
    assert(fflush(stderr) == 0);
    assert(dup2(saved_stderr, STDERR_FILENO) == STDERR_FILENO);
    assert(close(saved_stderr) == 0);
    assert(joined == -1 && join_errno == EIO);
    assert(ctx.num_workers == 0 && ctx.efd[0] == -1);
    assert(atomic_load(&ctx.active_workers) == 0);
    assert(lf_is_empty(&ctx.queues[0]));
    assert(atomic_load(&ctx.queues[0].head) == 0);
    assert(atomic_load(&ctx.queues[0].tail) == 0);
    assert(atomic_load(&ctx.metrics.events_seen) == seen + 2);
    assert(atomic_load(&ctx.metrics.watcher_events) == watched + 2);
    assert(atomic_load(&ctx.metrics.events_enqueued) == queued + 1);
    assert(atomic_load(&ctx.metrics.queue_backpressure_waits) == waits + 1);
    assert(atomic_load(&ctx.metrics.dry_run_moves) == dry + QUEUE_SIZE - 1UL);
    assert(atomic_load(&ctx.metrics.move_failures) == failures + 1);
    assert(atomic_load(&ctx.metrics.files_moved) == moved);
    assert(map.size == 1 && memcmp(snapshot, entries_local, sizeof(snapshot)) == 0);
    errno = 0;
    assert(fcntl(worker_fd, F_GETFD) == -1 && errno == EBADF);
    assert(fseek(trace, 0, SEEK_SET) == 0);
    char line[512];
    assert(fgets(line, sizeof(line), trace) != NULL);
    assert(strcmp(line, "Worker rejected invalid event or classification\n") == 0);
    for (int i = 1; i < QUEUE_SIZE - 1; ++i)
    {
        char path[32];
        int n = snprintf(path, sizeof(path), "fixture-%d", i);
        assert(n > 0 && (size_t)n < sizeof(path));
        expect_watcher_preview_line(trace, path);
    }
    expect_watcher_preview_line(trace, paths[0]);
    assert(fgetc(trace) == EOF && !ferror(trace));
    assert(fclose(trace) == 0 && watcher_fd_count() == initial_fds);
    for (int i = 0; i < 2; ++i)
    {
        char bytes[5] = {0};
        fd = open(paths[i], O_RDONLY | O_CLOEXEC);
        assert(fd >= 0 && read(fd, bytes, sizeof(bytes)) == 4);
        assert(memcmp(bytes, "keep", 4) == 0 && close(fd) == 0);
        assert(lstat(paths[i], &after) == 0);
        assert(before[i].st_dev == after.st_dev && before[i].st_ino == after.st_ino);
        assert(before[i].st_mode == after.st_mode && before[i].st_size == after.st_size);
        assert(unlink(paths[i]) == 0);
    }
    ctx.classifier = original;
    assert(rmdir(root) == 0 && watcher_fd_count() == initial_fds);
    puts("watcher_inflight_abandonment=PASS full_ring=1 admitted=1024 rejected=1 previewed=1023 abandoned=1");
}

int main(int argc, char **argv)
{
    const int focused = argc == 2 && strcmp(argv[1], "--backpressure-only") == 0;
    if (argc != 1 && !focused)
        return EXIT_FAILURE;
    if (!focused)
    {
        test_bounded_watcher_read();
        test_dispatch_bounds();
    }
    hashmap_init(&ctx.cfg.ext_map, entries, 64);
    classifier_init(&ctx.classifier, &ctx.cfg.ext_map, "Others/");

    atomic_init(&ctx.running, 1);
    atomic_init(&ctx.active_workers, 0);
    atomic_init(&ctx.scanning_done, 0);
    atomic_init(&ctx.worker_error, 0);
    atomic_init(&ctx.watcher_error, 0);
    atomic_init(&ctx.stop_signal, 0);
    atomic_init(&ctx.dry_run, 1);
    atomic_init(&ctx.metrics.dry_run_moves, 0);
    atomic_init(&ctx.metrics.files_moved, 0);
    atomic_init(&ctx.metrics.move_failures, 0);
    atomic_init(&ctx.metrics.events_seen, 0);
    atomic_init(&ctx.metrics.events_enqueued, 0);
    atomic_init(&ctx.metrics.queue_backpressure_waits, 0);
    atomic_init(&ctx.metrics.watcher_events, 0);
    atomic_init(&ctx.metrics.watcher_idle_polls, 0);
    if (focused)
    {
        test_watcher_backoff_cancellation();
        test_live_watcher_backpressure_cancellation();
        test_live_watcher_consumer_recovery();
        test_watcher_worker_route_cancellation();
        test_watcher_inflight_admission();
        test_watcher_inflight_abandonment();
        puts("watcher_backpressure_concurrency=PASS");
        return EXIT_SUCCESS;
    }
    test_event_records();

    (void)snprintf(test_root, sizeof(test_root), "/tmp/fc-watcher-XXXXXX");
    assert(mkdtemp(test_root) != NULL);
    char missing[256];
    (void)snprintf(missing, sizeof(missing), "%s/missing", test_root);
    errno = 0;
    assert(start_watcher(missing, &ctx) == -1);
    assert(errno == ENOENT);

    /* Exercise direct watcher registration without starting worker threads.
     * With running cleared, even an incorrectly accepted watch cannot hang. */
    char regular[256], link[256];
    (void)snprintf(regular, sizeof(regular), "%s/not-directory", test_root);
    (void)snprintf(link, sizeof(link), "%s-link", test_root);
    int regular_fd = open(regular, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600);
    assert(regular_fd >= 0);
    assert(write(regular_fd, "keep", 4) == 4);
    assert(close(regular_fd) == 0);
    assert(symlink(test_root, link) == 0);

    atomic_store(&ctx.running, 0);
    errno = 0;
    assert(start_watcher(regular, &ctx) == -1);
    assert(errno == ENOTDIR);
    errno = 0;
    assert(start_watcher(link, &ctx) == -1);
    assert(errno == ENOTDIR);
    assert(start_watcher(test_root, &ctx) == 0);
    char suffixed_root[256];
    for (int separators = 1; separators <= 3; ++separators)
    {
        int n = snprintf(suffixed_root, sizeof(suffixed_root), "%s%.*s",
                         link, separators, "///");
        assert(n > 0 && (size_t)n < sizeof(suffixed_root));
        errno = 0;
        assert(start_watcher(suffixed_root, &ctx) == -1);
        assert(errno == ENOTDIR || errno == ELOOP);

        n = snprintf(suffixed_root, sizeof(suffixed_root), "%s%.*s",
                     test_root, separators, "///");
        assert(n > 0 && (size_t)n < sizeof(suffixed_root));
        assert(start_watcher(suffixed_root, &ctx) == 0);
    }
    assert(atomic_load(&ctx.metrics.events_seen) == 0);
    assert(atomic_load(&ctx.metrics.events_enqueued) == 0);
    char preserved[4];
    regular_fd = open(regular, O_RDONLY | O_CLOEXEC);
    assert(regular_fd >= 0);
    assert(read(regular_fd, preserved, sizeof(preserved)) == (ssize_t)sizeof(preserved));
    assert(memcmp(preserved, "keep", sizeof(preserved)) == 0);
    assert(close(regular_fd) == 0);
    assert(unlink(link) == 0);
    assert(unlink(regular) == 0);
    atomic_store(&ctx.running, 1);

    lf_init(&ctx.queues[0]);
    assert(start_workers(&ctx, 1) == 0);

    pthread_t watcher;
    assert(pthread_create(&watcher, NULL, watcher_entry, suffixed_root) == 0);
    /* An observed idle timeout proves registration and poll-loop entry.
     * Avoid a fixed startup sleep that can race a slow CI scheduler. */
    for (int i = 0; i < 5000 &&
         atomic_load(&ctx.metrics.watcher_idle_polls) == 0 &&
         atomic_load(&ctx.watcher_error) == 0; ++i)
        sleep_milliseconds(1);
    assert(atomic_load(&ctx.watcher_error) == 0);
    assert(atomic_load(&ctx.metrics.watcher_idle_polls) > 0);
    assert(atomic_load(&ctx.metrics.events_seen) == 0);
    assert(atomic_load(&ctx.metrics.events_enqueued) == 0);

    char file_path[256];
    (void)snprintf(file_path, sizeof(file_path), "%s/new-file.txt", test_root);
    int fd = open(file_path, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600);
    assert(fd >= 0);
    assert(write(fd, "watch test", 10) == 10);
    assert(close(fd) == 0);

    for (int i = 0; i < 2000 &&
         atomic_load(&ctx.metrics.dry_run_moves) == 0; i++)
        sleep_milliseconds(1);

    assert(atomic_load(&ctx.metrics.watcher_events) == 1);
    assert(atomic_load(&ctx.metrics.events_enqueued) == 1);
    assert(atomic_load(&ctx.metrics.dry_run_moves) == 1);
    assert(access(file_path, F_OK) == 0);

    atomic_store(&ctx.running, 0);
    assert(pthread_join(watcher, NULL) == 0);
    assert(atomic_load(&ctx.watcher_error) == 0);
    assert(join_workers(&ctx) == 0);

    assert(unlink(file_path) == 0);
    assert(rmdir(test_root) == 0);

    test_real_root_invalidation();
    test_real_event_batch();
    test_watcher_lifecycle();
    test_watcher_read_retry_lifecycle();
    test_watcher_backoff_cancellation();
    test_live_watcher_backpressure_cancellation();
    test_live_watcher_consumer_recovery();
    test_watcher_worker_route_cancellation();
    test_watcher_inflight_admission();
    test_watcher_inflight_abandonment();

    puts("watcher integration tests passed");
    return 0;
}
