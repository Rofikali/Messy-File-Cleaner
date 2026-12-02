#ifndef THREAD_POOL_H
#define THREAD_POOL_H

#include "core/context.h"
#include "core/lf_queue.h"

typedef struct
{
    LFQueue *queue;
    AppContext *ctx;
    int efd;
} WorkerArgs;

/* Starts all requested workers or attempts to join partially started workers.
 * If startup fails and ctx->num_workers remains nonzero, ownership is retained;
 * keep context and referenced resources alive. See join_workers below.
 * Only one pool may own the process-wide thread storage. Caller initializes
 * ctx->num_workers to zero and ctx->running; duplicate starts fail with EBUSY.
 * Initialize ctx->quiet_preview (zero retains diagnostics) before start;
 * do not change it while any worker may reference the context.
 * Serialize start/join across contexts; stop producers before join.
 * This function never overrides a stop request. Malformed queued path strings
 * or NULL/empty classifications stop intake and set worker_error; existing
 * queued work follows the normal drain contract. The single producer must
 * set producer_inflight before checking running, retain it through publication
 * and notification, and clear it on every exit. Workers recheck the queue
 * after cancellation and producer quiescence. Stop producers before join.
 */
int start_workers(AppContext *ctx, int num_threads);

/* Stops intake, wakes workers, drains queued work, joins threads, and closes fds.
 * Requires an exclusively managed pool and a stable count in [0, MAX_WORKERS].
 * Invalid count fails with EINVAL; a non-owner or inconsistent ownership fails
 * with EBUSY before changing state. An in-range count that differs from the
 * actual started count also fails with EBUSY. Caller retains ownership on rejection.
 * A nonzero count after failure means at least one join was not confirmed;
 * retain context, configuration and descriptors, and refuse restart. The count
 * is the original started slot span, not the number still pending. Real join
 * errors are terminal for the affected slot; no arbitrary pthread_t retry.
 */
int join_workers(AppContext *ctx);

/* Wake the single consumer assigned to a queue after a successful enqueue.
 * Requires the owning live pool with a stable count in [1, MAX_WORKERS]
 * matching the actual started count; inconsistent metadata or a terminal
 * join slot fails with EINVAL. Producers must stop before shutdown.
 * Retry EINTR at most three total writes; exhaustion returns -1/EINTR.
 * Saturated nonblocking eventfd remains a successful pending wakeup.
 */
int notify_worker(AppContext *ctx, int worker_index);

#ifdef FC_TESTING
/* Deterministic fault injection for worker-start cleanup tests only. */
void fc_test_fail_eventfd_after(int successful_calls);
void fc_test_fail_pthread_create_after(int successful_calls);
/* Exclusive serialized fixture: inject EBUSY before the real join, once. */
void fc_test_fail_pthread_join_after(int successful_calls);
/* Disposable child only: simulate a terminal join-boundary EINVAL. */
void fc_test_arm_terminal_join_error(int successful_calls);
unsigned int fc_test_terminal_join_attempts(void);
void fc_test_fail_notify_after(int successful_calls);
/* Exclusive fixture: configuring thread is sole notify/join caller. */
void fc_test_arm_worker_notify_interruptions(unsigned int interruptions);
unsigned int fc_test_worker_notify_write_attempts(void);
/* Exclusive test fixture, non-NULL attempts output; real disposable eventfd. */
int fc_test_worker_notify_retry(int fd, unsigned int interruptions,
                                unsigned int *attempts);
/* Thread-local interruption injection, non-NULL attempt outputs.
 * Returns 1 on consumed notification, 0 on recheck, -1 on fatal error. */
int fc_test_worker_wait_retry(int fd, unsigned int poll_interruptions,
                              unsigned int read_interruptions,
                              unsigned int *poll_attempts,
                              unsigned int *read_attempts);
/* Exclusive one-worker fixture: arm before start with no live pool;
 * use the existing gate at the first wait, then observe after join.
 * Non-NULL outputs; finish disarms the fixture. */
void fc_test_arm_live_worker_wait(unsigned int poll_interruptions,
                                  unsigned int read_interruptions);
int fc_test_finish_live_worker_wait(unsigned int *poll_attempts,
                                    unsigned int *read_attempts);
void fc_test_pause_worker_before_process(void);
int fc_test_wait_for_worker_pause(int timeout_ms);
void fc_test_release_worker(void);
/* Sticky bitmask of cancelled empty consumers observing a registered producer;
 * bit i identifies worker slot i. Reset by start_workers. */
int fc_test_worker_waiting_for_producer(void);
#endif

#endif
