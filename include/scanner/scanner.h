#ifndef SCANNER_H
#define SCANNER_H

#include <stdatomic.h>
#include <stddef.h>

/* Return 0 to accept a file, or -1 to stop traversal and propagate errno. */
typedef int (*event_handler_fn)(const char *path);

/* Visits regular files without following entry or final root symlinks.
 * On Linux trailing root separators are removed before opening, except '/'.
 * Ancestor path components are not validated; callback paths use the trimmed root.
 * A repeated device/inode pair in the active directory ancestry aborts with
 * ELOOP (or preserves an earlier failure); this is not global deduplication.
 * Returns 0 on complete success, or -1 on traversal/callback/cancellation.
 * Valid pre-cancelled requests fail with ECANCELED before opening the root.
 * Cancellation is cooperative: checked before root access, during traversal,
 * before callback handoff and on successful directory EOF. It cannot
 * interrupt a running syscall/callback or guarantee a wall-clock deadline.
 * Entry fstatat EINTR is retried at most three total attempts, checking
 * cancellation before each attempt and after final EINTR exhaustion;
 * cancellation observed there returns ECANCELED, otherwise exhausted EINTR
 * remains a scan error.
 * Root and opened-child fstat use the same three-attempt limit on the owned fd,
 * without reopening the path or bypassing identity validation.
 * Root open EINTR is retried at most three total attempts using the same
 * normalized pathname, checking cancellation before each attempt and after
 * final EINTR; ancestor path components are not pinned by this policy.
 * Child openat EINTR is retried at most three total attempts against the
 * same parent descriptor/name, with cancellation checks before each attempt
 * and after final EINTR. Successful acquisition still requires identity validation.
 * On Linux/GNU libc, fdopendir EINTR is retried at most three attempts on
 * the same caller-owned descriptor, with cancellation before each attempt
 * and after final EINTR. Success transfers ownership exactly once.
 * The first traversal/callback/cancellation failure is retained in errno;
 * a later cancellation or callback failure still stops traversal.
 * Path construction or frame growth failure, or directory acquisition or
 * metadata lookup or directory read failure with EMFILE, ENFILE or ENOMEM,
 * aborts discovery
 * and unwinds frames.
 */
int scan_directory(const char *path, event_handler_fn handler,
                   const atomic_int *stop_signal);

#ifdef FC_SCANNER_TESTING
/* Test-only arithmetic preflight: non-NULL output pointers; no allocation. */
int fc_test_scanner_frame_growth_size(size_t current, size_t *next,
                                      size_t *bytes);
/* Single-threaded test only: fail the next directory read at a given frame depth. */
void fc_test_fail_scanner_read_at_depth(size_t depth, int error);
/* Set stop at real successful EOF at this depth; caller owns signal until
 * consumed or disarmed with NULL. Exclusive single-threaded fixture only. */
void fc_test_cancel_scanner_at_eof(size_t depth, atomic_int *signal);
/* Single-threaded test only: fail the next entry metadata lookup. */
void fc_test_fail_next_scanner_stat(int error);
/* Simulate an ancestor alias after successful real child identity validation. */
void fc_test_alias_next_scanner_child_to_ancestor(void);
/* Alias to the active parent at the specified frame depth; zero disarms. */
void fc_test_alias_scanner_child_to_parent_at_depth(size_t depth);
/* Inject a bounded series of entry lookup errors and count attempts. */
void fc_test_fail_scanner_stat_times(unsigned int count, int error);
unsigned int fc_test_scanner_stat_attempts(void);
/* Single-threaded fixture: caller owns signal until consumed or reset. */
void fc_test_cancel_scanner_stat_after(unsigned int attempts, atomic_int *stop_signal);
/* Fail opened-directory fstat before stream ownership, after N successes. */
void fc_test_fail_scanner_opened_stat_after(int successful_stats, int error);
void fc_test_fail_scanner_opened_stat_times(int successful_stats,
                                            unsigned int count, int error);
unsigned int fc_test_scanner_opened_stat_attempts(void);
/* Exclusive fixture: caller owns signal until consumed or reset. */
void fc_test_cancel_scanner_opened_stat_after(int successful_stats,
                                              unsigned int interruptions,
                                              atomic_int *stop_signal);
/* Independent root fstat fixture. Caller owns signal until consumed/reset. */
void fc_test_fail_scanner_root_stat_times(unsigned int count, int error);
void fc_test_cancel_scanner_root_stat_after(unsigned int interruptions,
                                            atomic_int *stop_signal);
unsigned int fc_test_scanner_root_stat_attempts(void);
/* Independent root open fixture; caller owns signal until consumed/reset. */
void fc_test_fail_scanner_root_open_times(unsigned int count, int error);
void fc_test_cancel_scanner_root_open_after(unsigned int interruptions,
                                            atomic_int *stop_signal);
unsigned int fc_test_scanner_root_open_attempts(void);
/* Inject ENOMEM after N successful frame-array growths; -1 disables. */
void fc_test_fail_scanner_frame_growth_after(int successful_growths);
/* Single-threaded child-open fault injection and attempt counter. */
void fc_test_fail_scanner_child_open_after(int successful_opens, int error);
unsigned int fc_test_scanner_child_open_attempts(void);
void fc_test_fail_scanner_child_open_times(int successful_opens,
                                          unsigned int count, int error);
/* Caller owns signal until consumed or reset; exclusive test fixture. */
void fc_test_cancel_scanner_child_open_after(int successful_opens,
                                             unsigned int interruptions,
                                             atomic_int *stop_signal);
/* Inject a directory-stream failure before fdopendir takes ownership. */
void fc_test_fail_scanner_stream_after(int successful_streams, int error);
void fc_test_fail_scanner_stream_times(int successful_streams,
                                       unsigned int count, int error);
/* Caller owns signal until consumed or reset; exclusive test fixture. */
void fc_test_cancel_scanner_stream_after(int successful_streams,
                                          unsigned int interruptions,
                                          atomic_int *stop_signal);
unsigned int fc_test_scanner_stream_attempts(void);
#endif

#endif
