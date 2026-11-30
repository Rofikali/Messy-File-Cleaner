# Worker lifecycle and queue wakeups

**WORKER-WAIT-EINTR-01 live acceptance candidate (2026-11-30):** [#416](https://github.com/Rofikali/Messy-File-Cleaner/pull/416) merged at `9d835c8d5795b40928a4b187f96690954addcdcb`, exact head `f1331323641a267084ccaff199b35f9209056563`, all 13 required jobs PASS, zero changed paths head-to-merge. [C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46431358258/job/141891691686) worker_lifecycle PASS, 122 registered, 115 passed, 2 skipped, 5 disabled. Separate integrated-main runs not returned by connector. Continue the SAME active objective: add exclusive single-worker test-only fixture configured before start and observed after join; use existing gate before first wait on empty queue, queue and notify while paused, run real worker poll/read with six synthetic interruption combinations, verify exact first-batch result/attempts, live progress and healthy running before shutdown, second preview event, drain, no destructive/error counters, actual fd closure and restart. All fixture state is configured with no pool live, read after join; existing thread-local injection retained. No production behavior change, actual signal-storm, wall-clock deadline, performance, new dependency, source import, spending, release or destructive activation. Manual-only engineering; local full build NOT RUN; candidate CI pending.

**WORKER-WAIT-EINTR-01 (2026-11-30):** [#415](https://github.com/Rofikali/Messy-File-Cleaner/pull/415) merged at `db21536a603c9cad96cfa2b72fd3cb98bfed6dee`, exact head `c5f658141557e612ac0cebb68d95046f8682a378`, all 13 required jobs PASS, zero changed paths head-to-merge. [Ledger/CI tests](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46425148008/job/141870075927) 20 APT retry scenarios and both mirror controls PASS, [Ubuntu image job](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46425147934/job/141870076581) PASS. Close GOV-MANUAL-ENGINEERING-01 scoped DONE; integrated-main not separately verified, actual 503 recurrence not established. Manual-only owner-directed work; no numerical PR ceiling. New objective: wait_for_work previously retried poll/read EINTR indefinitely. Bound each batch to three total syscalls; EINTR exhaustion returns nonfatal 0 so outer loop rechecks queue/running, never abandons a consumer solely on interruption. Unread eventfd counter stays pending; retain fatal errors, timeout and EAGAIN policy, notification writes and shutdown drain. Test-only thread-local injection and actual disposable eventfd, 25 poll/read interruption combinations, exact attempts, counter preservation, fresh recovery, timeout and POLLNVAL. No wall-clock latency bound, no real signal-storm or performance claim; live worker acceptance is next if needed. Existing EVENTFD-SATURATION-EVAL-01 and TIMERFD-DEADLINE-EVAL-01 decisions retained, no automatic reactivation. No source import, dependency, spend, publication or destructive activation. Local full build NOT RUN, candidate CI pending.

## Topology

Each worker owns exactly one SPSC queue and one eventfd. Batch mode has the main scanner as the producer; watch mode has the watcher thread as the producer. A worker is the sole consumer for its queue. Do not add a second producer or consumer without replacing the queue algorithm and its tests.

## Startup contract

- Worker count must be between 1 and MAX_WORKERS.
- Each eventfd is created with CLOEXEC and NONBLOCK.
- Every pthread_create and eventfd creation result is checked.
- If startup fails part-way through, the application stops, wakes and joins every worker already started, closes its eventfds, and returns an error.
- Workers do not allocate a per-thread batch buffer; one allocation failure can no longer silently remove a consumer and deadlock a full queue.

## Work and wakeup contract

- Producers enqueue first, then notify the corresponding worker.
- EINTR is retried. EAGAIN from eventfd write means a wake counter is already pending and is treated as a successful notification.
- Workers drain their queue before waiting again.
- poll() waits for eventfd readiness with a bounded timeout, avoiding an unbounded blocking read if the descriptor becomes invalid.
- A notification or poll/read failure sets worker_error and stops new intake. Unprocessed source files remain on disk.

## Shutdown contract

- The producer must finish before join_workers is called.
- join_workers sets running=false, wakes all workers, lets each worker drain its queue, joins every thread, and closes every eventfd.
- The main batch loop does not busy-spin on active_workers and queue state.
- Shutdown failures and worker failures affect the process exit status.

## Known limitations

- pthread/eventfd failure injection is not yet available; integration tests cover normal multi-queue wakeup, queue draining, empty-worker shutdown, and invalid worker counts.
- The SPSC queue has an effective capacity of QUEUE_SIZE - 1.
- A process crash can still lose in-memory queue entries. The filesystem journal and source-preservation rules are the recovery mechanism; the queue is not durable.
- Watcher error propagation and full inotify overflow/reconciliation handling remain separate work.
