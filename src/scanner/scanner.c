#define _POSIX_C_SOURCE 200809L

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "scanner/scanner.h"
#include "utils/root_path.h"
#include "utils/checked_size.h"

typedef struct
{
    DIR *directory;
    char *path;
    dev_t device;
    ino_t inode;
} ScanFrame;

static void record_failure(int *status, int *saved_errno)
{
    if (*status == 0)
    {
        *status = -1;
        *saved_errno = errno ? errno : EIO;
    }
}

#ifdef FC_SCANNER_TESTING
/* Single-threaded test hook; absent from production builds. */
static int test_next_stat_error;
static size_t test_alias_ancestor_depth;
static unsigned int test_stat_failures_remaining;
static unsigned int test_stat_attempts;
static atomic_int *test_stat_cancel_signal;
static size_t test_read_failure_depth;
static int test_read_error;
static size_t test_eof_cancel_depth;
static atomic_int *test_eof_cancel_signal;

void fc_test_cancel_scanner_at_eof(size_t depth, atomic_int *signal)
{
    test_eof_cancel_depth = depth;
    test_eof_cancel_signal = signal;
}

void fc_test_fail_scanner_read_at_depth(size_t depth, int error)
{
    test_read_failure_depth = depth;
    test_read_error = error;
}
static int test_opened_stat_error;
static int test_opened_stats_before_failure;
static unsigned int test_opened_stat_failures_remaining;
static unsigned int test_opened_stat_attempts;
static atomic_int *test_opened_stat_cancel_signal;
static unsigned int test_root_stat_failures_remaining;
static unsigned int test_root_stat_attempts;
static int test_root_stat_error;
static unsigned int test_root_open_failures_remaining;
static unsigned int test_root_open_attempts;
static int test_root_open_error;
static atomic_int *test_root_open_cancel_signal;
static atomic_int *test_root_stat_cancel_signal;
static int test_frame_growths_before_failure = -1;
static int test_child_open_error;
static int test_child_opens_before_failure;
static unsigned int test_child_open_attempts;
static unsigned int test_child_open_failures_remaining;
static atomic_int *test_child_open_cancel_signal;
static int test_stream_error;
static int test_streams_before_failure;
static unsigned int test_stream_failures_remaining;
static unsigned int test_stream_attempts;
static atomic_int *test_stream_cancel_signal;

void fc_test_fail_scanner_root_open_times(unsigned int count, int error)
{
    test_root_open_failures_remaining = count;
    test_root_open_error = count != 0 ? error : 0;
    test_root_open_attempts = 0;
    test_root_open_cancel_signal = NULL;
}

void fc_test_cancel_scanner_root_open_after(unsigned int interruptions,
                                            atomic_int *stop_signal)
{
    fc_test_fail_scanner_root_open_times(interruptions, EINTR);
    test_root_open_cancel_signal = interruptions != 0 ? stop_signal : NULL;
}

unsigned int fc_test_scanner_root_open_attempts(void)
{
    return test_root_open_attempts;
}

void fc_test_fail_scanner_stream_times(int successful_streams,
                                       unsigned int count, int error)
{
    test_stream_error = count != 0 ? error : 0;
    test_stream_failures_remaining = count;
    test_streams_before_failure = successful_streams;
    test_stream_attempts = 0;
    test_stream_cancel_signal = NULL;
}

void fc_test_fail_scanner_stream_after(int successful_streams, int error)
{
    fc_test_fail_scanner_stream_times(successful_streams, error != 0 ? 1U : 0U, error);
}

void fc_test_cancel_scanner_stream_after(int successful_streams,
                                          unsigned int interruptions,
                                          atomic_int *stop_signal)
{
    fc_test_fail_scanner_stream_times(successful_streams, interruptions, EINTR);
    test_stream_cancel_signal = interruptions != 0 ? stop_signal : NULL;
}

unsigned int fc_test_scanner_stream_attempts(void)
{
    return test_stream_attempts;
}

void fc_test_fail_scanner_child_open_times(int successful_opens,
                                          unsigned int count, int error)
{
    test_child_open_error = count != 0 ? error : 0;
    test_child_open_failures_remaining = count;
    test_child_opens_before_failure = successful_opens;
    test_child_open_attempts = 0;
    test_child_open_cancel_signal = NULL;
}

void fc_test_fail_scanner_child_open_after(int successful_opens, int error)
{
    fc_test_fail_scanner_child_open_times(successful_opens, error != 0 ? 1U : 0U, error);
}

void fc_test_cancel_scanner_child_open_after(int successful_opens,
                                             unsigned int interruptions,
                                             atomic_int *stop_signal)
{
    fc_test_fail_scanner_child_open_times(successful_opens, interruptions, EINTR);
    test_child_open_cancel_signal = interruptions != 0 ? stop_signal : NULL;
}

unsigned int fc_test_scanner_child_open_attempts(void)
{
    return test_child_open_attempts;
}

void fc_test_fail_scanner_frame_growth_after(int successful_growths)
{
    test_frame_growths_before_failure = successful_growths;
}

void fc_test_fail_scanner_opened_stat_times(int successful_stats,
                                            unsigned int count, int error)
{
    test_opened_stat_cancel_signal = NULL;
    test_opened_stat_error = count != 0 ? error : 0;
    test_opened_stats_before_failure = successful_stats;
    test_opened_stat_failures_remaining = count;
    test_opened_stat_attempts = 0;
}

void fc_test_fail_scanner_opened_stat_after(int successful_stats, int error)
{
    fc_test_fail_scanner_opened_stat_times(successful_stats, 1, error);
}

/* Cancel on the last injected interruption after the requested successful
 * child identity checks. Caller owns the signal until consumed or disarmed. */
void fc_test_cancel_scanner_opened_stat_after(int successful_stats,
                                              unsigned int interruptions,
                                              atomic_int *stop_signal)
{
    fc_test_fail_scanner_opened_stat_times(successful_stats, interruptions, EINTR);
    test_opened_stat_cancel_signal = interruptions != 0 ? stop_signal : NULL;
}

unsigned int fc_test_scanner_opened_stat_attempts(void)
{
    return test_opened_stat_attempts;
}

/* Root fixture is independent of the existing opened-child fixture. */
void fc_test_fail_scanner_root_stat_times(unsigned int count, int error)
{
    test_root_stat_failures_remaining = count;
    test_root_stat_error = count != 0 ? error : 0;
    test_root_stat_attempts = 0;
    test_root_stat_cancel_signal = NULL;
}

void fc_test_cancel_scanner_root_stat_after(unsigned int interruptions,
                                            atomic_int *stop_signal)
{
    fc_test_fail_scanner_root_stat_times(interruptions, EINTR);
    test_root_stat_cancel_signal = interruptions != 0 ? stop_signal : NULL;
}

unsigned int fc_test_scanner_root_stat_attempts(void)
{
    return test_root_stat_attempts;
}

/* Inject the ancestry decision only, after actual child identity validation. */
void fc_test_alias_next_scanner_child_to_ancestor(void)
{
    test_alias_ancestor_depth = 1;
}

void fc_test_alias_scanner_child_to_parent_at_depth(size_t depth)
{
    test_alias_ancestor_depth = depth;
}

void fc_test_fail_next_scanner_stat(int error)
{
    test_stat_cancel_signal = NULL;
    test_next_stat_error = error;
    test_stat_failures_remaining = 1;
    test_stat_attempts = 0;
}

void fc_test_fail_scanner_stat_times(unsigned int count, int error)
{
    test_stat_cancel_signal = NULL;
    test_next_stat_error = error;
    test_stat_failures_remaining = count;
    test_stat_attempts = 0;
}

/* Single-threaded fixture: cancel on the last injected interruption. */
void fc_test_cancel_scanner_stat_after(unsigned int attempts, atomic_int *stop_signal)
{
    fc_test_fail_scanner_stat_times(attempts, EINTR);
    test_stat_cancel_signal = attempts != 0 ? stop_signal : NULL;
}

unsigned int fc_test_scanner_stat_attempts(void)
{
    return test_stat_attempts;
}
#endif

static int inspect_entry(int fd, const char *name, struct stat *metadata)
{
#ifdef FC_SCANNER_TESTING
    ++test_stat_attempts;
    if (test_next_stat_error != 0 && test_stat_failures_remaining != 0)
    {
        errno = test_next_stat_error;
        if (--test_stat_failures_remaining == 0)
        {
            test_next_stat_error = 0;
            if (test_stat_cancel_signal)
            {
                atomic_store_explicit(test_stat_cancel_signal, 1, memory_order_relaxed);
                test_stat_cancel_signal = NULL;
            }
        }
        return -1;
    }
#endif
    return fstatat(fd, name, metadata, AT_SYMLINK_NOFOLLOW);
}

/* Retry only interrupted read-only metadata calls, with a fixed budget.
 * Other errors retain the existing traversal policy. */
static int inspect_entry_retry(int fd, const char *name, struct stat *metadata,
                               const atomic_int *stop_signal)
{
    enum { MAX_ATTEMPTS = 3 };
    for (int attempt = 0; attempt < MAX_ATTEMPTS; ++attempt)
    {
        if (stop_signal && atomic_load_explicit(stop_signal, memory_order_relaxed) != 0)
        {
            errno = ECANCELED;
            return -1;
        }
        if (inspect_entry(fd, name, metadata) == 0)
            return 0;
        if (errno != EINTR)
            return -1;
    }
    /* Cancellation during the final interrupted attempt must be observed
     * before reporting exhaustion, just as for opened-directory identity. */
    if (stop_signal && atomic_load_explicit(stop_signal, memory_order_relaxed) != 0)
        errno = ECANCELED;
    return -1; /* Otherwise preserve EINTR; do not retry indefinitely. */
}

static int inspect_opened_directory(int fd, struct stat *metadata, int is_root)
{
#ifdef FC_SCANNER_TESTING
    if (is_root)
    {
        ++test_root_stat_attempts;
        if (test_root_stat_error != 0 && test_root_stat_failures_remaining != 0)
        {
            errno = test_root_stat_error;
            if (--test_root_stat_failures_remaining == 0)
            {
                test_root_stat_error = 0;
                if (test_root_stat_cancel_signal)
                {
                    atomic_store_explicit(test_root_stat_cancel_signal, 1,
                                          memory_order_relaxed);
                    test_root_stat_cancel_signal = NULL;
                }
            }
            return -1;
        }
        return fstat(fd, metadata);
    }
    ++test_opened_stat_attempts;
    if (test_opened_stat_error != 0 && test_opened_stats_before_failure == 0 &&
        test_opened_stat_failures_remaining != 0)
    {
        errno = test_opened_stat_error;
        if (--test_opened_stat_failures_remaining == 0)
        {
            test_opened_stat_error = 0;
            if (test_opened_stat_cancel_signal)
            {
                atomic_store_explicit(test_opened_stat_cancel_signal, 1,
                                      memory_order_relaxed);
                test_opened_stat_cancel_signal = NULL;
            }
        }
        return -1;
    }
#endif
    (void)is_root;
    int result = fstat(fd, metadata);
#ifdef FC_SCANNER_TESTING
    if (result == 0 && test_opened_stat_error != 0 && test_opened_stats_before_failure > 0)
        --test_opened_stats_before_failure;
#endif
    return result;
}

/* Retry root or child identity on the same owned descriptor. Do not
 * reopen a pathname, bypass identity checks or retry other errors.
 * is_root distinguishes only the independent test fault fixtures. */
static int inspect_opened_directory_retry(int fd, struct stat *metadata,
                                          const atomic_int *stop_signal,
                                          int is_root)
{
    enum { MAX_ATTEMPTS = 3 };
    for (int attempt = 0; attempt < MAX_ATTEMPTS; ++attempt)
    {
        if (stop_signal && atomic_load_explicit(stop_signal, memory_order_relaxed) != 0)
        {
            errno = ECANCELED;
            return -1;
        }
        if (inspect_opened_directory(fd, metadata, is_root) == 0)
            return 0;
        if (errno != EINTR)
            return -1;
    }
    if (stop_signal && atomic_load_explicit(stop_signal, memory_order_relaxed) != 0)
        errno = ECANCELED;
    return -1;
}

/* Independently authored userspace allocation preflight. Compute both
 * products only after proving they fit; failure leaves outputs unchanged. */
static int frame_growth_size(size_t current, size_t *next, size_t *bytes)
{
    size_t candidate = 16U;
    size_t extent;
    if ((current != 0 && !fc_size_mul(current, 2U, &candidate)) ||
        !fc_size_mul(candidate, sizeof(ScanFrame), &extent))
    {
        errno = EOVERFLOW;
        return -1;
    }
    *next = candidate;
    *bytes = extent;
    return 0;
}

#ifdef FC_SCANNER_TESTING
int fc_test_scanner_frame_growth_size(size_t current, size_t *next,
                                      size_t *bytes)
{
    return frame_growth_size(current, next, bytes);
}
#endif

static int push_frame(ScanFrame **frames,
                      size_t *count,
                      size_t *capacity,
                      DIR *directory,
                      char *path,
                      const struct stat *identity)
{
    if (*count == *capacity)
    {
        size_t next_capacity, bytes;
        if (frame_growth_size(*capacity, &next_capacity, &bytes) != 0)
            return -1;

#ifdef FC_SCANNER_TESTING
        if (test_frame_growths_before_failure == 0)
        {
            test_frame_growths_before_failure = -1;
            errno = ENOMEM;
            return -1;
        }
#endif
        ScanFrame *next_frames =
            realloc(*frames, bytes);
        if (!next_frames)
            return -1;

#ifdef FC_SCANNER_TESTING
        if (test_frame_growths_before_failure > 0)
            --test_frame_growths_before_failure;
#endif
        *frames = next_frames;
        *capacity = next_capacity;
    }

    (*frames)[*count].directory = directory;
    (*frames)[*count].path = path;
    (*frames)[*count].device = identity->st_dev;
    (*frames)[*count].inode = identity->st_ino;
    (*count)++;
    return 0;
}

/* Active ancestry only: do not globally deduplicate directory aliases. */
static int repeats_ancestor(const ScanFrame *frames, size_t count,
                            const struct stat *identity)
{
    for (size_t i = 0; i < count; ++i)
    {
        if (frames[i].device == identity->st_dev &&
            frames[i].inode == identity->st_ino)
            return 1;
    }
    return 0;
}

static int is_resource_exhaustion(int error)
{
    return error == EMFILE || error == ENFILE || error == ENOMEM;
}

static int open_root_directory(const char *path)
{
#ifdef FC_SCANNER_TESTING
    ++test_root_open_attempts;
    if (test_root_open_error != 0 && test_root_open_failures_remaining != 0)
    {
        errno = test_root_open_error;
        if (--test_root_open_failures_remaining == 0)
        {
            test_root_open_error = 0;
            if (test_root_open_cancel_signal)
            {
                atomic_store_explicit(test_root_open_cancel_signal, 1, memory_order_relaxed);
                test_root_open_cancel_signal = NULL;
            }
        }
        return -1;
    }
#endif
    return open(path, O_RDONLY | O_DIRECTORY | O_CLOEXEC | O_NOFOLLOW);
}

/* No descriptor exists on failed open; retry only EINTR using the same
 * normalized pathname. This does not pin ancestor path components. */
static int open_root_directory_retry(const char *path, const atomic_int *stop_signal)
{
    enum { MAX_ATTEMPTS = 3 };
    for (int attempt = 0; attempt < MAX_ATTEMPTS; ++attempt)
    {
        if (stop_signal && atomic_load_explicit(stop_signal, memory_order_relaxed) != 0)
        {
            errno = ECANCELED;
            return -1;
        }
        int fd = open_root_directory(path);
        if (fd >= 0 || errno != EINTR)
            return fd;
    }
    if (stop_signal && atomic_load_explicit(stop_signal, memory_order_relaxed) != 0)
        errno = ECANCELED;
    return -1;
}

static int open_child_directory(int parent_fd, const char *name)
{
#ifdef FC_SCANNER_TESTING
    ++test_child_open_attempts;
    if (test_child_open_error != 0 && test_child_opens_before_failure == 0 &&
        test_child_open_failures_remaining != 0)
    {
        errno = test_child_open_error;
        if (--test_child_open_failures_remaining == 0)
        {
            test_child_open_error = 0;
            if (test_child_open_cancel_signal)
            {
                atomic_store_explicit(test_child_open_cancel_signal, 1, memory_order_relaxed);
                test_child_open_cancel_signal = NULL;
            }
        }
        return -1;
    }
#endif
    int fd = openat(parent_fd, name,
                    O_RDONLY | O_DIRECTORY | O_CLOEXEC | O_NOFOLLOW);
#ifdef FC_SCANNER_TESTING
    if (fd >= 0 && test_child_open_error != 0 && test_child_opens_before_failure > 0)
        --test_child_opens_before_failure;
#endif
    return fd;
}

/* Retry only interrupted child acquisition against the same owned parent
 * and name. The subsequent identity check still validates the opened object. */
static int open_child_directory_retry(int parent_fd, const char *name,
                                      const atomic_int *stop_signal)
{
    enum { MAX_ATTEMPTS = 3 };
    for (int attempt = 0; attempt < MAX_ATTEMPTS; ++attempt)
    {
        if (stop_signal && atomic_load_explicit(stop_signal, memory_order_relaxed) != 0)
        {
            errno = ECANCELED;
            return -1;
        }
        int fd = open_child_directory(parent_fd, name);
        if (fd >= 0 || errno != EINTR)
            return fd;
    }
    if (stop_signal && atomic_load_explicit(stop_signal, memory_order_relaxed) != 0)
        errno = ECANCELED;
    return -1;
}

/* On failure the caller still owns the raw descriptor. */
static DIR *acquire_directory_stream(int fd)
{
#ifdef FC_SCANNER_TESTING
    ++test_stream_attempts;
    if (test_stream_error != 0 && test_streams_before_failure == 0 &&
        test_stream_failures_remaining != 0)
    {
        errno = test_stream_error;
        if (--test_stream_failures_remaining == 0)
        {
            test_stream_error = 0;
            if (test_stream_cancel_signal)
            {
                atomic_store_explicit(test_stream_cancel_signal, 1, memory_order_relaxed);
                test_stream_cancel_signal = NULL;
            }
        }
        return NULL;
    }
#endif
    DIR *directory = fdopendir(fd);
#ifdef FC_SCANNER_TESTING
    if (directory && test_stream_error != 0 && test_streams_before_failure > 0)
        --test_streams_before_failure;
#endif
    return directory;
}

/* Failed fdopendir leaves the descriptor caller-owned on GNU libc.
 * Retry only EINTR on that same descriptor. Success transfers ownership;
 * never retry or close the raw descriptor after a successful transfer. */
static DIR *acquire_directory_stream_retry(int fd, const atomic_int *stop_signal)
{
    enum { MAX_ATTEMPTS = 3 };
    for (int attempt = 0; attempt < MAX_ATTEMPTS; ++attempt)
    {
        if (stop_signal && atomic_load_explicit(stop_signal, memory_order_relaxed) != 0)
        {
            errno = ECANCELED;
            return NULL;
        }
        DIR *directory = acquire_directory_stream(fd);
        if (directory || errno != EINTR)
            return directory;
    }
    if (stop_signal && atomic_load_explicit(stop_signal, memory_order_relaxed) != 0)
        errno = ECANCELED;
    return NULL;
}

int scan_directory(const char *path, event_handler_fn handler,
                   const atomic_int *stop_signal)
{
    if (!path || path[0] == '\0' || !handler)
    {
        errno = EINVAL;
        return -1;
    }

    /* An already-cancelled valid request must not access the filesystem. */
    if (stop_signal && atomic_load_explicit(stop_signal, memory_order_relaxed) != 0)
    {
        errno = ECANCELED;
        return -1;
    }

    char *root_path = fc_copy_root_path(path);
    if (!root_path)
        return -1;

    int root_fd = open_root_directory_retry(root_path, stop_signal);
    if (root_fd < 0)
    {
        int saved_errno = errno;
        free(root_path);
        errno = saved_errno;
        return -1;
    }

    struct stat root_identity;
    if (inspect_opened_directory_retry(root_fd, &root_identity, stop_signal, 1) != 0)
    {
        int saved_errno = errno;
        close(root_fd);
        free(root_path);
        errno = saved_errno;
        return -1;
    }

    DIR *root_directory = acquire_directory_stream_retry(root_fd, stop_signal);
    if (!root_directory)
    {
        int saved_errno = errno;
        close(root_fd);
        free(root_path);
        errno = saved_errno;
        return -1;
    }

    ScanFrame *frames = NULL;
    size_t frame_count = 0;
    size_t frame_capacity = 0;

    if (push_frame(&frames, &frame_count, &frame_capacity,
                   root_directory, root_path, &root_identity) != 0)
    {
        int saved_errno = errno;
        closedir(root_directory);
        free(root_path);
        errno = saved_errno;
        return -1;
    }

    int status = 0;
    int saved_errno = 0;

    while (frame_count > 0)
    {
        if (stop_signal && atomic_load_explicit(stop_signal, memory_order_relaxed) != 0)
        {
            errno = ECANCELED;
            record_failure(&status, &saved_errno);
            break;
        }

        ScanFrame *frame = &frames[frame_count - 1];

        errno = 0;
        struct dirent *entry;
#ifdef FC_SCANNER_TESTING
        if (test_read_error != 0 && frame_count == test_read_failure_depth)
        {
            errno = test_read_error;
            test_read_error = 0;
            entry = NULL;
        }
        else
#endif
        {
            entry = readdir(frame->directory);
        }
        if (!entry)
        {
            int read_errno = errno;
#ifdef FC_SCANNER_TESTING
            if (read_errno == 0 && test_eof_cancel_signal &&
                frame_count == test_eof_cancel_depth)
            {
                atomic_store_explicit(test_eof_cancel_signal, 1, memory_order_relaxed);
                test_eof_cancel_signal = NULL;
            }
#endif
            /* A successful end-of-directory can be the final traversal
             * operation. Observe cancellation before declaring completion. */
            if (read_errno == 0 && stop_signal &&
                atomic_load_explicit(stop_signal, memory_order_relaxed) != 0)
            {
                errno = ECANCELED;
                record_failure(&status, &saved_errno);
                break;
            }
            if (read_errno != 0)
                record_failure(&status, &saved_errno);
            if (is_resource_exhaustion(read_errno))
                break;

            if (closedir(frame->directory) != 0)
                record_failure(&status, &saved_errno);

            free(frame->path);
            frame_count--;
            continue;
        }

        if (strcmp(entry->d_name, ".") == 0 ||
            strcmp(entry->d_name, "..") == 0)
            continue;

        struct stat metadata;
        if (inspect_entry_retry(dirfd(frame->directory), entry->d_name,
                                &metadata, stop_signal) != 0)
        {
            /* A file disappearing during a scan is a normal race. */
            int stat_errno = errno;
            if (stat_errno != ENOENT)
                record_failure(&status, &saved_errno);
            if (is_resource_exhaustion(stat_errno) || stat_errno == ECANCELED)
                break;
            continue;
        }

        /* Process regular files and directories only. */
        if (S_ISLNK(metadata.st_mode) ||
            (!S_ISDIR(metadata.st_mode) && !S_ISREG(metadata.st_mode)))
            continue;

        char *child_path = fc_join_path(frame->path, entry->d_name);
        if (!child_path)
        {
            record_failure(&status, &saved_errno);
            break;
        }

        if (S_ISDIR(metadata.st_mode))
        {
            int child_fd = open_child_directory_retry(dirfd(frame->directory),
                                                      entry->d_name, stop_signal);
            if (child_fd < 0)
            {
                int open_errno = errno;
                free(child_path);

                /* The entry may have disappeared or become a symlink. */
                if (open_errno != ENOENT && open_errno != ELOOP)
                {
                    errno = open_errno;
                    record_failure(&status, &saved_errno);
                    if (is_resource_exhaustion(open_errno) || open_errno == ECANCELED)
                        break;
                }
                continue;
            }

            /* The name may have been replaced between fstatat() and openat().
             * Only descend into the same directory object we inspected.
             * This is not a guarantee that later pathname consumers are safe. */
            struct stat opened_metadata;
            int stat_status = inspect_opened_directory_retry(child_fd, &opened_metadata,
                                                              stop_signal, 0);
            if (stat_status != 0 ||
                !S_ISDIR(opened_metadata.st_mode) ||
                opened_metadata.st_dev != metadata.st_dev ||
                opened_metadata.st_ino != metadata.st_ino)
            {
                int identity_errno = stat_status != 0 ? errno : ESTALE;
                close(child_fd);
                free(child_path);
                errno = identity_errno ? identity_errno : ESTALE;
                record_failure(&status, &saved_errno);
                if (is_resource_exhaustion(identity_errno) || identity_errno == ECANCELED)
                    break;
                continue;
            }

#ifdef FC_SCANNER_TESTING
            if (test_alias_ancestor_depth == frame_count)
            {
                test_alias_ancestor_depth = 0;
                opened_metadata.st_dev = frames[frame_count - 1].device;
                opened_metadata.st_ino = frames[frame_count - 1].inode;
            }
#endif
            /* A mount alias can repeat an active directory identity without
             * being a symlink. Refuse descent, unwind and report incompleteness. */
            if (repeats_ancestor(frames, frame_count, &opened_metadata))
            {
                close(child_fd);
                free(child_path);
                errno = ELOOP;
                record_failure(&status, &saved_errno);
                break;
            }

            DIR *child_directory = acquire_directory_stream_retry(child_fd, stop_signal);
            if (!child_directory)
            {
                int open_errno = errno;
                close(child_fd);
                free(child_path);
                errno = open_errno;
                record_failure(&status, &saved_errno);
                if (is_resource_exhaustion(open_errno) || open_errno == ECANCELED)
                    break;
                continue;
            }

            if (push_frame(&frames, &frame_count, &frame_capacity,
                           child_directory, child_path, &opened_metadata) != 0)
            {
                int push_errno = errno;
                closedir(child_directory);
                free(child_path);
                errno = push_errno;
                record_failure(&status, &saved_errno);
                break;
            }

            continue;
        }

        /* Recheck after discovery, immediately before handing off the path. */
        if (stop_signal && atomic_load_explicit(stop_signal, memory_order_relaxed) != 0)
        {
            free(child_path);
            errno = ECANCELED;
            record_failure(&status, &saved_errno);
            break;
        }

        errno = 0;
        int handler_status = handler(child_path);
        int handler_errno = errno;
        free(child_path);
        if (handler_status != 0)
        {
            errno = handler_errno ? handler_errno : EIO;
            record_failure(&status, &saved_errno);
            break;
        }
    }

    while (frame_count > 0)
    {
        ScanFrame *frame = &frames[frame_count - 1];
        if (closedir(frame->directory) != 0)
            record_failure(&status, &saved_errno);
        free(frame->path);
        frame_count--;
    }

    free(frames);

    if (status != 0)
        errno = saved_errno;

    return status;
}
