#ifndef WATCHER_H
#define WATCHER_H

#include "core/context.h"

/* Returns an index in [0, num_workers), or -1/EINVAL for invalid inputs.
 * The caller keeps num_workers stable and in [1, MAX_WORKERS] during dispatch. */
int dispatch(AppContext *ctx, const char *path);
/* Watches a directory only; trims trailing separators (except the root slash)
 * before no-follow registration. Event paths use the trimmed root.
 * Ancestor symlinks, dot-component aliases and later path replacement are outside this guarantee.
 * Read EINTR retries are bounded to three total attempts, with stop checks
 * before each attempt. Exhaustion without cancellation is a watcher error.
 * A stop signal is checked between buffered records and before path construction;
 * cancellation is cooperative, not a guarantee against an in-flight enqueue. */
int start_watcher(const char *path, AppContext *ctx);

#ifdef FC_WATCHER_TESTING
#include <sys/types.h>
/* Exclusive test helper: synthetic EINTR around actual descriptor reads. */
ssize_t fc_test_watcher_read_retry(int fd, void *buffer, size_t length,
                                   atomic_int *stop_signal,
                                   unsigned int interruptions,
                                   unsigned int cancel_at,
                                   unsigned int *attempts);
/* Exclusive test helper: run real watcher lifecycle with synthetic EINTR. */
int fc_test_start_watcher_read_retry(const char *path, AppContext *ctx,
                                     unsigned int interruptions,
                                     unsigned int cancel_at,
                                     unsigned int *attempts);
/* Test-only entry point; not part of the production ABI. */
int fc_test_process_watcher_buffer(const char *buffer, size_t length,
                                   const char *root, AppContext *ctx);
#endif

#endif
