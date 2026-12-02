# File Cleaner System — Low-Level Design (LLD) (Performance + DSA Integrated)

**2026-12-02 — root acquisition acceptance and directory stream retry candidate:** [#461](https://github.com/Rofikali/Messy-File-Cleaner/pull/461) merged at `22c506491b6525d4a84aa33c2d3573ebdec509db`, exact head `16d4ddbf3d3251071f9444a0db849a05e10b6e3f`, 13/13 required PASS, identical merge tree, no review threads; conditional TSan workflows not returned, separate integrated-main evidence unavailable. [C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46891830205/job/143497701732) scanner_security PASS. Accept SCANNER-ROOT-OPEN-EINTR-01 scoped regression. Start SCANNER-STREAM-ACQUIRE-EINTR-01: [GNU libc directory opening contract](https://sourceware.org/glibc/manual/latest/html_node/Opening-a-Directory.html) documents that failure of fdopendir leaves the descriptor usable by the caller. Hypothesis: bounded EINTR retries on the same owned descriptor recover transient interruption without reopening paths or duplicating ownership. Maximum three attempts, cancellation before each and after final EINTR, success transfers exactly once; no retry of closedir, readdir or other errors. Child cancellation aborts; existing first-error and resource-exhaustion policy preserved. Deterministic real root and child fixture tests cover 0/1/2/3 interruptions, cancellation on 1/2/3, eight non-EINTR refusals, exact acquisition/open counts, descriptor restoration, recovery and file preservation. Synthetic pre-transfer faults are not real libc signal-storm evidence. Candidate local full build NOT RUN; CI pending. Readdir position/error contract remains separate; do not infer retry safety. No ABI change, new dependency, source import, spending, scheduler, release or destructive activation; no speed or hard deadline claim. Scoped revert on regression.

**2026-12-02 — child acquisition acceptance and root open retry candidate:** [#460](https://github.com/Rofikali/Messy-File-Cleaner/pull/460) merged at `ed25a764ee7af3b9a4dbc7b21f20d4675c296e3a`, exact head `563319f483ca38ccf2323a871ddf8378e1f0d284`, 13/13 required PASS, identical merge tree, no review threads; conditional TSan workflows not returned, separate integrated-main evidence unavailable. [C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46889462424/job/143489302689) scanner_security PASS. Accept SCANNER-CHILD-OPEN-EINTR-01 scoped regression. Start SCANNER-ROOT-OPEN-EINTR-01: transient root open interruption can abandon a valid scan before descriptor acquisition. Retry only EINTR, at most three attempts using the same normalized pathname and unchanged O_DIRECTORY/O_CLOEXEC/O_NOFOLLOW, cancellation before each attempt and after final EINTR. Successful open retains existing fstat and stream ownership checks. No descriptor exists on failed open; no ancestor pinning or stronger root-path confinement is implied. Independent test-only fixture covers 0/1/2/3 interruptions, cancellation on 1/2/3, pre-cancel zero opens, four non-EINTR failures, real symlink and missing-path rejection following EINTR, exact attempts and identity checks, fd restoration, recovery and file preservation. No actual signal storm, hard deadline, speedup or ABI change. Candidate local full build NOT RUN; exact-head CI pending. No dependency, source import, spending, scheduler, release or destructive activation; scoped revert on regression.

**2026-12-02 — directory EOF acceptance and child acquisition retry candidate:** [#459](https://github.com/Rofikali/Messy-File-Cleaner/pull/459) merged at `3a953d3e1920a4ad12a0ae5187d9d317d52353c6`, exact head `1af6919850d902372c05f1f521ba11916c434f69`, 13/13 required PASS, identical merge tree, no review threads; conditional TSan workflows not returned, separate integrated-main evidence unavailable. [C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46887516024/job/143482468186) scanner_security PASS. Accept SCANNER-EOF-CANCEL-01 scoped regression. Start SCANNER-CHILD-OPEN-EINTR-01: hypothesis transient interruption of child openat should not unnecessarily abandon an otherwise valid subtree. Retry EINTR only, at most three attempts using same owned parent fd/name and unchanged O_DIRECTORY/O_CLOEXEC/O_NOFOLLOW, observe cancellation before each attempt and after final interruption. Successful acquisition still requires original metadata identity validation, no bypass or root-open behavior change. Preserve ENOENT/ELOOP race skip, non-EINTR failure and resource-exhaustion policy, first-error precedence and ownership. Deterministic real child fixture covers 0/1/2/3 interruptions, cancellation on 1/2/3, four non-EINTR cases, exact attempts/identity checks, fd restoration, recovery and file preservation. Test hook absent in production. No actual signal storm, hard deadline, speedup or new ABI claim. Candidate local full build NOT RUN; CI pending. No dependency, source import, spending, scheduler, release or destructive activation; scoped revert on regression.

**2026-12-02 — entry retry acceptance and EOF cancellation candidate:** [#458](https://github.com/Rofikali/Messy-File-Cleaner/pull/458) merged at `bd39f1dcd6c49c245b3ce7659935b306e477c374`, exact head `d0007c9b820b7923f38bb627e9f98934d0d73638`, 13/13 required PASS, identical merge tree, no review threads; conditional TSan workflows not returned, separate integrated-main evidence unavailable. [C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46885292589/job/143474721368) scanner_security PASS. Accept SCANNER-ENTRY-CANCEL-FINAL-EINTR-01 scoped regression. Start SCANNER-EOF-CANCEL-01: a successful readdir EOF on the last frame can otherwise return success without observing stop set during that operation. Check stop on successful EOF before closing/popping the frame, preserve first error, unwind owned frames using existing cleanup; no new syscall, retry or ABI change. Test-only one-shot hook sets stop after real EOF at chosen depth; four cases empty root, populated root, nested EOF, prior EACCES; exact callback counts, fd restoration, inode/mode/size/content preservation and clean recovery. Production remains C and preview-only; no actual signal storm, hard deadline, guaranteed observation after final check or throughput claim. Local full build NOT RUN; candidate CI pending. Large paired benchmark still optional manual evidence. No dependency, source import, spending, scheduler, release or destructive activation. Scoped revert if regression.

**2026-12-02 — scanner test lifetime acceptance and final entry metadata cancellation candidate:** [#457](https://github.com/Rofikali/Messy-File-Cleaner/pull/457) merged at `aba0b1f35a070aba62a225cce9df28630e6411cc`, exact head `a5c140d6c2798eb70edfd3e3fd8610d02ada6ac5`, 13/13 required plus three TSan PASS, identical merge tree, no review threads. [C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46883542544/job/143468606732) zero warning lines; shallow and depth-20 CLOEXEC tests and paired smoke PASS. Accept SCANNER-TEST-PATH-LIFETIME-01 scoped warning correction; no universal warning-free claim, integrated-main workflow evidence unavailable. Start SCANNER-ENTRY-CANCEL-FINAL-EINTR-01: entry fstatat retry checks cancellation before each of three attempts but not after final EINTR; root and opened-directory fstat already check final exhaustion. Reuse that bounded policy: return ECANCELED when stop is observed after third EINTR, otherwise retain EINTR, no extra filesystem attempt or new retry; earlier traversal errors still take precedence. Extend deterministic real scanner fixture from cancellation on attempts 1/2 to 1/2/3, exact attempts, no callbacks, fd restoration, file preservation and recovery; retain uncancelled exhaustion and continuation test. No claim of wall-clock deadline, actual signal storm, ABI or throughput change. Candidate local full build NOT RUN; exact-head CI pending. Large paired measurement remains optional manual owner evidence, no automatic dispatch. No dependency, spending, source import, scheduler, release or destructive activation. Scoped revert if tests regress.

**2026-12-02 — quiet preview acceptance and matched diagnostic measurement candidate:** [#455](https://github.com/Rofikali/Messy-File-Cleaner/pull/455) merged at `c11d47631351d5e2ea48547cca0d113454596ede`, exact head `e506cf4527f7082680eed5ed83df0550dfe21326`, 13/13 required plus worker/watcher TSan PASS, identical merge tree, no review threads; FCJ4 TSan not triggered by this change; separate integrated-main workflows unavailable. [C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46862987911/job/143396868852) cli_terminal_join, generated_tree_preview, cli_benchmark_smoke and report unit PASS. Accept scoped quiet-mode implementation, not a measured speedup. Same Release log reports a separate `-Wdangling-pointer` diagnostic in tests/integration/test_linux_scanner_cloexec.c:201 (`expected_path = file`), a borrowed local address stored globally; review and clear/own callback path state in a separate bounded lifetime fix, no universal warning-free claim. Start LOGGER-PAIRED-MEASUREMENT-01: hypothesis normal/quiet output policy affects CPU and elapsed time. Reuse existing benchmark fixture, report validation, fingerprint and exclusive evidence helpers; one disposable fixture, normal/quiet warmups, alternating AB/BA measured pairs, identical binary/config/worker count and stderr discarded both modes. Retain raw per-child wait4 user/system CPU, peak RSS and monotonic elapsed, calculate paired ratios/deltas and actual paired total CPU (not sums of separate medians); fixture/fingerprint/workspace checks outside timed interval. No route oracle in quiet mode, retain existing verbose tests; no cold-cache or causal syscall breakdown, no performance threshold. 30-file two-pair smoke with synthetic summary oracle, no-clobber and zero-exit false-success refusal; opt-in 100k after capacity review, no automatic large workload/dispatch. Existing Python measurement tools only; production remains C, no new dependency, ABI change, spending, scheduler, release or destructive activation. Candidate local full build NOT RUN; CI pending; large paired result NOT MEASURED. Revert if evidence acceptance or existing tests regress.

**2026-12-02 — benchmark evidence acceptance and quiet preview candidate:** [#454](https://github.com/Rofikali/Messy-File-Cleaner/pull/454) merged at `0afc9104cd2944e6bb005fb5b32c36e31022f96d`, exact head `ae00482dfd01ace1f913289690b85be958551b65`, 13/13 required plus three conditional TSan PASS, identical merge tree, no review threads; separate integrated-main workflows unavailable. [C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46859098617/job/143383312390) cli_benchmark_smoke and cli_benchmark_report_unit PASS. Owner-supplied [Codespaces timing](https://github.com/Rofikali/Messy-File-Cleaner/pull/454#issuecomment-7342481925) and [CPU/RSS evidence](https://github.com/Rofikali/Messy-File-Cleaner/pull/454#issuecomment-7342589181) on exact #454 main portable GCC C17 Release: 100000 files/1000 dirs, 3 measured and 2 warmups per 1/2/4 workers; all 15 verified reports, 900000 measured and 1500000 including warmups. Median elapsed seconds/throughput: 7.181810048/13924.1, 8.225042473/12158.0, 7.843144743/12750.0; median user/system CPU seconds: 3.453318/4.300378, 3.973504/5.117718, 3.828124/4.892679; median peak RSS MiB: 30.4296875, 30.5078125, 30.375. Shared reported binary SHA256 `0207ba9092cf3b18180b6a2b938e4c1a02c56e960d8bdc78188af627e9f954b4`, config `a1a6f7af3e8250231079b68e066d503697c823d97ae0bf8034e9dfb3588c1bfa`. Raw files not independently inspected; n=3, sequential order and distinct fixture/cache effects, no causal attribution or robust tails; no 1M single fixture run. Accept BENCH-PREVIEW-EVIDENCE-01 scoped harness integrity. Start LOGGER-QUIET-PREVIEW-01: hypothesis per-file formatting/stream serialization contributes measurable overhead; explicit `--quiet-preview` requires `--dry-run --once --report-json`, default verbose unchanged. Set context policy before starting threads, immutable until confirmed joins, no new hot-path atomic or logger storage; skip only successful per-file record after checked classification, preserve errors, counts, aggregate schema, refusal, filesystem and lifecycle. No watcher quiet mode, runtime toggles or public ABI claim. Existing benchmark accepts same flag and records policy in metadata. Generated-tree default/quiet counts and preservation for 1/4 workers, invalid modes, real injected classification rejection with late drain and quiet failure diagnostics, both benchmark smoke modes. Candidate CI/local build NOT RUN. Compare matched normal/quiet runs on same binary/config and worker settings, same stderr policy; do not infer logger bottleneck until measured. No automatic expensive dispatch, spend, new dependency, destructive activation, release, scheduler or source import. Revert candidate if default or safety regressions fail.

**2026-12-02 — scoped warning acceptance and verified preview benchmark candidate:** [#453](https://github.com/Rofikali/Messy-File-Cleaner/pull/453) merged at `c2f3f3de54f4cdb6eb40a51703eaa4422f478f7e`, exact head `eacbb01388eb6e35841c35708111c98f62779d1b`, 13/13 required plus three TSan PASS, identical merge tree, no review threads; separate integrated-main workflows unavailable. [C17 Debug](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46857111405/job/143376414234) inspected log contains zero `warning:` lines, all four affected tests PASS; accept six diagnosed warning corrections, not all toolchains warning-free. Start BENCH-PREVIEW-EVIDENCE-01: existing CLI harness supports 1..1000000 files, but zero exit alone could accept incomplete work. Add canonical schema-1 aggregate JSON and completion-marker validation per warmup and sample, exact seen/enqueued/previewed counts, zero failures, bounded 4096-byte stdout read (not an output-write quota), reject missing/duplicate/oversized/false success; retain child wait4 RSS and CPU deltas. Check fixture and input fingerprints after each warmup and measured child, reject extra workspace entries, preflight known free inode count and no-clobber report paths before fixture generation; no capacity guarantee or arbitrary binary containment. Capture aggregate stdout and explicitly describe diagnostic stderr policy; elapsed includes report read/validation, so compare only identical harness revisions and diagnostic settings. Existing Python tooling only; production engine remains C. Test synthetic malformed/zero-work child reports and real CLI 30-file smoke, with disposable evidence output per CTest invocation to avoid stale report collisions. Preserve raw samples, independent exact-route system test, no destructive mode. No new dependencies, workflow dispatch, spending, release or scheduler. Local full build NOT RUN; candidate CI pending; 100k/1M measurements NOT RUN. Roll back candidate if existing measurement integrity or CI regresses.

**2026-12-02 — native logger acceptance and scoped test warning hygiene candidate:** [#452](https://github.com/Rofikali/Messy-File-Cleaner/pull/452) merged at `1e90d44adcd6540fec2ddd0c4d0e1666e3692d1c`, exact head `8fdbb5caa924f918d4346a3c643669ac82ba323b`, 13/13 required plus three TSan PASS, identical merge tree, zero review threads; separate integrated-main workflows unavailable. [Worker TSan](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46855930224/job/143372340378) confirms logger_preview=PASS escaped_bytes=1 concurrent_records=512 errno_preserved=1; [C17 Debug](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46855930074/job/143372340361) logger_preview PASS. Close LOGGER-PREVIEW-CONTRACT-01 scoped acceptance; best-effort blocking diagnostics, no durable audit, signal safety, independent host or measured speed claim. Start TEST-WARNING-HYGIENE-01: the same C17 Debug log and owner Codespaces log exhibit six warning instances across four test/reference sources. Resolve three -Wrestrict diagnostics by copying the known NUL-terminated previous row to separate bounded stack storage before snprintf; preserve independent path oracle and all truncation/return checks. Resolve three -Wshadow diagnostics by descriptive identifiers, no assertion removal. Add target-scoped -Werror=shadow for four targets and GCC-only -Werror=restrict for affected path-arena/scanner targets; no global warning escalation, suppression, workload, production or protection changes. Hypothesis: separate source storage makes restrict disjointness compiler-verifiable, while preserving path bytes and timing boundaries; names change no behavior. Acceptance: all six instances absent in exact-head Debug build, affected tests pass C11/C17/C23 Debug/Release and required/applicable CI; no repository-wide zero-warning claim. Local full build NOT RUN; candidate CI pending. No release, spending, source import, scheduler or destructive activation. Revert scoped candidate if tests or toolchain compatibility regress.

**2026-12-02 — fixture generator acceptance and native diagnostic logger candidate:** [#451](https://github.com/Rofikali/Messy-File-Cleaner/pull/451) merged at `c11624f9f4363e7d59d8047f79ae4dbaf88dc2cb`, exact head `5bdb9715bd648ab63e32afeff7712555c55cb887`, 13/13 required plus worker/watcher/FCJ4 TSan PASS, identical tree, zero review threads; separate integrated-main workflows unavailable. [C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46854448281/job/143367242815) fixture_generator_join_ownership PASS; accept scoped generator join ownership and Python cache exclusion, not arbitrary generator/path safety or independent host. Owner requests logger review. Existing logger.c comment-only, header absent. Start LOGGER-PREVIEW-CONTRACT-01: extract existing worker byte escaping and whole-record stdio locking into explicit C module, caller-owned FILE and borrowed readable NUL strings, fixed preview text, escape controls/non-ASCII/backslash, preserve errno, no module heap/global mutable configuration/persistent files or public ABI. Keep stdout JSON, metrics, failure behavior and preview-only boundary unchanged; best-effort diagnostics may block, not an audit trail or signal-handler safe. Linux-inspired separation of mechanism/policy, own user-space code, not kernel printk or kernel-grade certification. Add exact escaped-byte, 512 concurrent record and /dev/full error tests; explicit source list, additive worker/watcher TSan filters and worker TSan logger test. No weakened checks. Candidate local build NOT RUN; CI pending. Six test/reference warnings and repeated benchmarks remain separate. No release, spending, source import, scheduler or destructive activation. Scoped revert if regressions fail.

**2026-12-02 — classifier scoped acceptance and fixture-generator ownership candidate:** [#450](https://github.com/Rofikali/Messy-File-Cleaner/pull/450) merged at `8047f6bb83036ea06f95cbea45135cccc6dbc67c`, exact tested head `b3c3dc97d25c2d1eaf4b7ad9afb3419a6f7be74a`, all 13 required jobs PASS, identical merge tree, no review threads; separate integrated-main runs not returned. [C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46853015104/job/143362305837) classifier_unit and generated_tree_preview PASS. Owner [Codespaces evidence](https://github.com/Rofikali/Messy-File-Cleaner/pull/450#issuecomment-7341335172) on #449 main `7593a2b2d88fb58439dc825c41ee27bb10d61bcb`: 3003 and 30003 files at 1 and 4 engine workers, four successful runs (66012 previews total), exact routing, two symlinks skipped per fixture, tree/hash preservation, no actual moves or failures. Three generation intervals total 0.891542319 s for 30000 empty files (~33650/s), two generator threads, not engine throughput or comparative benchmark. Close CLASSIFIER-ROUTING-CONTRACT-01 for its scoped routing/borrowed lifetime, cancellation and configuration evidence; no whole-map validation, concurrent reload, compound suffix support, arbitrary-pointer safety, independent host or Windows-native claim. Start FIXTURE-GENERATOR-JOIN-01: hypothesis a failed pthread_join does not establish termination; ordinary cleanup could free worker state/stack atomics or close a referenced directory fd. Standalone generator now sets stop and exits via _Exit(EXIT_FAILURE) without unsafe unwind or retry, retaining partial output; partial startup uses first-error CAS, joins successfully started workers normally. Linux linker fixture injects second-create EAGAIN and first-join EINVAL with live held workers; requires nonzero exit, no success output, no post-failure free/close/retry, preserves sentinel, tests positive control and absence of wrappers in ordinary generator. New CTest target bounded 25 s; no production cleaner change. Owner-requested root `.gitignore` rule `__pycache__/` excludes only generated Python cache directories without deleting them or ignoring source. Existing test/reference warning review remains separate. Local build/test NOT RUN; candidate CI pending. No release, spending, destructive activation, scheduler, CI protection changes or new dependencies. Revert scoped candidate if regression fails.

**CLASSIFIER-ROUTING-CONTRACT-01 — checked protected-path boundary and owner evidence (2026-12-02):** [#449](https://github.com/Rofikali/Messy-File-Cleaner/pull/449) merged at `7593a2b2d88fb58439dc825c41ee27bb10d61bcb`, exact head `fd94050a6865aa3ae249270b44ae8add8fced895`, 13/13 required and three conditional TSan jobs PASS; identical merge tree, zero review threads. [C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46851580463/job/143357391155) generated_tree_preview PASS, classifier_unit and config_destination_security PASS. Separate integrated-main workflows not returned. Owner-supplied Codespaces terminal log tested earlier #448 main `da00232d2c4c28fe42105780e3287e16e02f5025` (Ubuntu 24.04.3, GCC 13.3, Clang 18.1.3 installed, CMake 3.28.3, two vCPU, C17 GCC Release): 3003 files, 4 workers, complete=true, seen/enqueued/previewed=3003, failures=0, moves=0, backpressure=0; elapsed 0.392 s (~7661 previews/s, single run including diagnostics); before/after SHA-256 and tree comparisons passed. C17 Debug `make test JOBS=2`: 118 registered, 112 passed, one reflink skipped, five historical destructive disabled, zero failures, 30.53 s. Six warnings in four test/reference sources (path_arena_benchmark -Wrestrict twice, cpu_opt_reference -Wshadow once, test_queue -Wshadow twice, test_linux_scanner_cloexec -Wrestrict once); separate scoped warning review, no zero-warning claim. New script missing in owner log because checkout predated #449; rerun after fast-forward. No owner verification of #449 script, one/four-worker route oracle, symlink cases, C11/C23 owner tests, native Windows or independent physical host; owner evidence is supplied log, not agent-executed test. Extend existing classifier protected-page tests to exercise checked production routing too: 12 boundary strings plus page-length valid path, exact statuses, pointer identity, input/map unchanged, result valid after unmap. No runtime behavior or CI/protection changes; current candidate CI/local build NOT RUN. Keep active until scoped acceptance evidence; generator join-failure ownership and test warning corrections separate. No new spending, release, source import, scheduler or destructive activation.

**CLASSIFIER-ROUTING-CONTRACT-01 — generated-tree preview and final-suffix characterization (2026-12-02):** [#448](https://github.com/Rofikali/Messy-File-Cleaner/pull/448) merged at `da00232d2c4c28fe42105780e3287e16e02f5025`, exact head `c60b005941458129d13e411981a43b49cf69a44d`, 13/13 required and three conditional TSan PASS, identical merge tree, no review threads; [C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46849762294/job/143351149988) config destination and CLI terminal-join integration passed; integrated-main workflows not independently verified. Owner requests Windows 11 client/Codespaces testing with existing root create_files.c. Reuse generator in three nested levels, deterministic seeds, nonempty fallback sentinels and two symlinks to a disposable outside-root sentinel; assert exact sorted path/route previews and aggregate counts at 1 and 4 workers, zero moves, unchanged tree/mode/inode/hash and no output/journal creation. Existing CTest matrix runs 32 files per directory (99 total); manual script 1..10000 per directory, default-config routing only, private temporary workspace and scoped cleanup. Runbook: `docs/CODESPACES_GENERATED_TREE_PREVIEW.md`; no Windows-native or independent physical host claim. Config grammar accepts compound extension keys but classifier matches final suffix; characterize `.tar.gz` versus `.gz` without grammar change or implicit migration. Reevaluate scoped acceptance after exact-head CI; manual Codespaces run not yet performed. Generator unconfirmed join-failure cleanup needs separate lifecycle review; no claim about that path. Local full build NOT RUN (no local checkout and GitHub DNS unavailable in execution container); candidate CI pending. No production behavior, dependency, workflow/protection, source import, release, paid capacity, scheduler or destructive activation changes. Ordinary scoped revert.

**CLASSIFIER-ROUTING-CONTRACT-01 — scanner saturation and config routing consistency candidate (2026-12-02):** [#447](https://github.com/Rofikali/Messy-File-Cleaner/pull/447) merged at `5e75feddcb8d39185abe0f151b37edf851216bb8`, exact head `05ee5aede557914d5b8abda73ccf2f6ab8330aa4`, 13/13 required plus [watcher TSan](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46846888342/job/143341341147), worker TSan and FCJ4 TSan PASS; identical merge tree, no review threads; integrated-main workflows not independently verified. Watcher log confirms admitted=1024 rejected=1 previewed=1023 abandoned=1. Batch next compatible tests: extend existing CLI linker fixture with 1025 disposable JPGs, gate first real classifier after dequeue, fill remaining 1023 ring slots, observe actual failed 1025th enqueue before releasing worker to reject malformed private map view and drain. Worker observes registered producer while cancelled/empty; release failed attempt, require one backoff, ECANCELED scan, EIO worker, incomplete JSON, exit 1, exact FIFO path comparison of 1023 previews, ring wrap, descriptor ownership and unchanged file hashes/modes/inodes. Synchronize first dequeue before relying on capacity. Config destination suite links actual classifier: four-entry full map, dotted/undotted keys, case-sensitive routing, fallback, full-table update, three late failure cases (invalid mode, capacity, unsafe destination) preserve bytes/scalars/borrowed pointer, subsequent successful recovery. Clarify caller serialization and reacquisition of borrowed values after successful update; no concurrent reload or whole-map validation. No production behavior, new dependency, CI workflow/branch protection, release, spending, scheduler or destructive activation changes. Local full build NOT RUN; candidate CI pending. After acceptance, evaluate scoped classifier closure and configuration key reachability separately; independent host, fatal poll errors and whole-engine race freedom remain outside this evidence. Ordinary scoped revert.

**CLASSIFIER-ROUTING-CONTRACT-01 — full-ring abandonment and batch scanner candidate (2026-12-02):** [#446](https://github.com/Rofikali/Messy-File-Cleaner/pull/446) merged at `3c24da97798a0198b2723624d33cb0b6e825f031`, corrected exact head `877884771aa855f87514f76e3a863e45cf9a54c7`, 13/13 required jobs plus [worker TSan](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46845345511/job/143336084967) and [watcher TSan](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46845345645/job/143336085290) PASS, identical merge tree, no review threads; integrated-main workflows not independently verified. Batch compatible tests on one branch: actual watcher full-ring failed enqueue, gate after failed attempt, real worker rejects malformed map and drains 1024 admitted records (1023 previews, one rejection), observes outstanding producer, then watcher abandons pending event on release. Require exact FIFO trace with no pending preview, ECANCELED/EIO, wrap indices, registration clear, descriptors and disposable file/map invariants. Existing focused watcher TSan and full integration. Extend existing Linux test-only CLI linker fixture with lf_enqueue/classify_checked/poll wrappers to gate second actual batch scanner callback, pass a malformed private map view to real classifier for first record, observe consumer waiting, publish second event and require incomplete JSON report, exit 1, exact queue/count/descriptor invariants and preserved source contents/mode/inode. No shared-map mutation, no production wrapper symbols, no runtime behavior/dependency/CI workflow or protection changes. Local full build NOT RUN; candidate CI pending. Scanner abandonment under saturation, configuration consistency, independent host and whole-engine race freedom remain unverified. No speed claim, release, spend, scheduler, source import or destructive activation. Ordinary scoped revert.

**PR #446 — in-buffer cancellation test correction (2026-12-02):** Exact head `249a4ccf93ef123d4203436183eecc7289821538` failed 12/15 jobs (11 required plus watcher TSan); worker TSan, Docker smoke and governance passed. [C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46840587795/job/143319880971), [Ubuntu C17](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46840587564/job/143320016350), [Makefile](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46840587571/job/143319879050) and [watcher TSan](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46840587580/job/143319879038) show rejected malformed event and late preview followed by incorrect assertion watcher_error==0. Existing process_event_buffer returns ECANCELED on running=0 after enqueue; start_watcher propagates it unless stop_signal is set. Idle-loop cancellation (#444) differs from this in-buffer cancellation; assert exact ECANCELED, unchanged worker_error/EIO, no stop signal, registration clear, exact indices/counts and resource/file/map preservation. Do not normalize production errors or remove assertions. Inspected logs show assertion failure, not a reported sanitizer race; complete corrected execution remains unverified. Same PR, unchanged CI and production behavior. Local build NOT RUN; corrected exact-head CI pending.

**CLASSIFIER-ROUTING-CONTRACT-01 — real watcher in-flight admission candidate (2026-12-02):** [#445](https://github.com/Rofikali/Messy-File-Cleaner/pull/445) merged at `6c97b1fa0cc670d4e7fde55e510f5ae83a1509f9`, exact head `63ca29acd729db44e3151cf2516f105b6bdbdad9`, 13/13 required jobs plus [worker TSan](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46839177267/job/143315085190) and [watcher TSan](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46839177256/job/143315085358) PASS, identical tree, no review threads; integrated-main checks not independently verified. Candidate real inotify watcher paused after intake check and before SPSC publication, actual malformed-map worker triggers running=0, both consumers observe empty/cancelled with registered producer (test-only sticky slot bitmask), then release watcher and drain late event on same or different queue. Exact admission, failure, preview, per-queue indices, EIO, descriptor closure and unchanged disposable file bytes/mode/identity and map. Existing full and focused watcher TSan suites; test-only hooks compile out of production, no production behavior, dependency, workflow, release, spending, scheduler or destructive activation changes. Full-ring abandoned actual publication and real scanner callback boundary remain separate; no whole-engine race-freedom or hard latency claim. Local build NOT RUN; candidate CI pending. Ordinary scoped revert.

**CLASSIFIER-ROUTING-CONTRACT-01 — in-flight producer admission candidate (2026-12-02):** [#444](https://github.com/Rofikali/Messy-File-Cleaner/pull/444) merged at `d740986023dfe7cebf68415c8dacce73a342fb63`, exact head `253a01f67a96aea44ac28e75e8a3684f661d9aa3`, 13/13 required jobs plus [watcher TSan](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46834235202) PASS, identical tree, no review threads; integrated-main checks not independently verified here. Found scanner callback and watcher check running separately from SPSC publication, so a consumer could exit after observing empty and cancellation while an earlier admitted attempt remains in flight. Candidate: one SC atomic registration for the sole batch/daemon producer, set before intake check and clear after publication/notification or abandonment; cancelled empty worker waits with existing poll and rechecks dequeue after observing registration clear. Signal stores use SC lock-free atomic_int. Retain per-event drain, stop producers before join, no concurrent producer/consumer lifetime expansion, no instantaneous cancellation or fatal-poll-error drain guarantee. Real worker regression simulates a registered producer delayed past worker routing failure: late publication and abandonment, no notification, exact drain counts/indices, EIO and unchanged disposable files/map. Actual scanner/watcher enqueue-boundary interleaving, multi-queue acceptance, local build and candidate CI NOT RUN; assess after exact-head checks and add real producer tests. No release, spending, scheduler, dependency, kernel source import or destructive activation. Ordinary scoped revert.

**CLASSIFIER-ROUTING-CONTRACT-01 — watcher/worker cancellation candidate (2026-12-02):** [#443](https://github.com/Rofikali/Messy-File-Cleaner/pull/443) merged at `d7fd91ab84f65a56b4741110e3cb11d4c366b5cb`, exact head `72e9f3ccfe8cb4c0db49b4d4958357981d80a5e7`, 13/13 required jobs plus [worker TSan](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46830418037/job/143285812054) and watcher TSan PASS; worker_checked_routing=PASS corrupt=2 empty=1 invalid_map=1 recovery=1. Identical tree, no review threads; integrated main 13/13 PASS. Candidate test real inotify and worker with immutable corrupt map, three admitted paths while worker gated, observed idle poll after admission, worker-originated running=0 without controller stop, normal watcher exit, per-event drain (one rejected/two preview), EIO join, exact counts/indices, fd and file/map preservation; restored valid map recovery (three previews). Existing full suite and focused watcher TSan. Deliberately exclude concurrent enqueue-at-cancellation race: a producer may have passed running check before consumer failure; investigate scanner/watcher producer quiescence and admitted-event ownership separately, no instant stop or whole-map claim. No production, ABI, dependency, workflow, release, spending, scheduler or destructive activation changes. Local build NOT RUN; candidate CI pending. Ordinary scoped revert.

**CLASSIFIER-ROUTING-CONTRACT-01 — worker checked-routing candidate (2026-12-02):** [#442](https://github.com/Rofikali/Messy-File-Cleaner/pull/442) merged at `aa334fefd375900803bf9dc44a390bfd2f38358e`, corrected head `951479e28aa75d1b3c2a791799bc88a41b65936d`, 13/13 required jobs plus worker/watcher TSan PASS; integrated main 13/13 PASS, identical tree, no review threads. Migrate preview worker to classify_checked: only FOUND/FALLBACK with nonempty result accepted; reject detected map errors and invalid destinations via existing move_failures/worker_error/running=0. Preserve per-event drain of admitted records, no global discard policy or claim of instantaneous cross-thread intake stop. Actual worker regression with immutable per-case maps, malformed occupied value, invalid used marker, empty hit, invalid map header and restored valid map; exact preview/failure counts, error before controller join, EIO propagation, fd closure, empty queue, unchanged map bytes and disposable file content/mode/inode. Run in full suite and existing focused worker TSan mode. No extension still uses fallback without lookup; this is not whole-map validation. No new ABI symbols, dependencies, workflows, release, spending, scheduler or destructive activation. Local build NOT RUN; candidate CI pending. Next evaluate cross-component scanner/watcher stop/drain on routing error and configuration consistency. Ordinary scoped revert.

**PR #442 optimized archive correction (2026-12-02):** Exact head `94b102771693991f8e32da2bf4195ebbdee5ab73` failed C11/C17/C23 Release dependency oracle; Debug, Docker, Makefile and worker/watcher TSan passed. [GCC C17](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46828062610/job/143277984134) and [Ubuntu C23](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46828062633/job/143278039292) show `classifier.c.o` undefined `__stack_chk_fail`, consistent with strong stack protection for address-taken local result in classify_checked. Permit only that exact compiler runtime failure symbol in classifier member (already permitted in hash-map member); retain both mandatory lookup edges, exact seven-symbol definition boundary, strict symbol-type and other dependency checks, and stack hardening. Production code, shared exports, workflows and branch protection unchanged. Future native ABI changes must review compiler-generated edges from address-taken locals/fixed arrays under optimized hardening before acceptance. Corrected exact-head CI pending; full local compilation NOT RUN.

**CLASSIFIER-ROUTING-CONTRACT-01 — checked-status candidate (2026-12-02):** [#441](https://github.com/Rofikali/Messy-File-Cleaner/pull/441) merged at `bb1f102a4cf2680371c1eaba61258a6813ff4cdd`, exact head `08a2cc3ffc6016fba086472167d4e2de1358a6b9`, 13/13 required jobs plus worker/watcher TSan PASS, identical tree, no review threads. [C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46826195724/job/143271752728) classifier unit, string extension benchmark smoke and static/shared boundary PASS; all four integrated-main workflows PASS. Add internal opt-in hashmap_lookup (hit/miss/invalid key/invalid map/corrupt encountered slot/invalid output) and classify_checked (found/fallback/invalid input/map error/invalid destination). Legacy get/classify returns unchanged, existing worker remains on legacy API; no whole-map validation or new public SDK/ABI. No extension can use fallback without lookup; overwidth extension fallback only with valid map header. Empty hit or empty/NULL fallback rejected by checked API. No mutation, allocation or new dependency; caller output disjoint, borrowed ownership remains. Update exact private archive definition oracle from five to seven symbols and require exact existing and new lookup edges, shared export unchanged. Unit and private static consumer regressions; candidate local build NOT RUN, CI pending. Next: verify exact head and integrated gates, evaluate worker fail-closed adoption with drain semantics and tests, then configuration boundaries and end-to-end native library lifecycle/ABI/benchmark evidence; independent host and release/destructive acceptance separate. No release, spend, scheduler or destructive activation. Ordinary scoped revert.

**Hash-map scoped acceptance / CLASSIFIER-ROUTING-CONTRACT-01 candidate (2026-12-02):** [#440](https://github.com/Rofikali/Messy-File-Cleaner/pull/440) merged at `fa286b8f9177fb8a890967db31c845c7c8a08b40`, exact head `96a2eb0a9d60bf3e475979e34901f4e6cab2cb1c`, 13/13 required jobs PASS, identical merge tree, no review threads; [C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46824930986/job/143267564473) hashmap_unit and static dependency PASS. Integrated main 13/13 PASS. Scoped hash-map DONE; no arbitrary-pointer safety or performance claim. Next objective: document existing classifier routing contract and test fallback pointer identity, empty mapped value, NULL fallback, rejected map metadata/malformed occupied value, update ownership, 12 protected-page valid strings plus page-length valid string and post-unmap result ownership. No changes to classifier implementation, hash/probe algorithm, API/ABI, workflows or dependencies. Retain legacy fallback for rejected lookup; distinct error-status API would require separate design/consumer compatibility evidence. Valid NUL-terminated strings only; not a path validator. Local full build NOT RUN, candidate CI pending. No release, spending, source import, scheduler or destructive activation. Ordinary scoped revert.

**HASHMAP-INPUT-BOUNDARY-01 — protected-page acceptance candidate (2026-12-02):** [#439](https://github.com/Rofikali/Messy-File-Cleaner/pull/439) merged at `94996f4bcf36b13bef7f02f89c4a13956aa75964`, corrected exact head `8174e6d2b6740eb62b4f8dfe9e7fe516234b200b`, 13/13 required jobs plus worker/watcher TSan PASS, identical merge tree, no review threads. [C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46823270128/job/143261965899) hash-map unit, four hash-map benchmark smokes, static dependency and shared ELF boundary PASS; integrated main 13/13 PASS. Next test-only candidate places exact-width nonterminated key/value arrays at separate Linux mmap PROT_NONE boundaries, protects readable input pages against mutation, verifies rejection and unchanged backing bytes, then max-valid, short, empty and existing-key updates. Unmap inputs and verify stored values remain independently owned. No change to production, ABI, dependencies, CI workflows, release, spending, scheduler or destructive activation. Guard-page execution not yet verified; no arbitrary-pointer safety, performance delta or independent-host claim. Local full build NOT RUN. Ordinary scoped revert.

**PR #439 optimized archive correction (2026-12-02):** Failed exact head `3e20c53a88f57e214d975c9e5705edc6f7847af9`: CMake C11/C17/C23 Release and Ubuntu Release tests failed only the static classifier dependency boundary in inspected GCC and Ubuntu C17 logs; Debug matrix, hashmap_unit and hash-map benchmark smokes PASS. [GCC](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46822825726/job/143260498059) and [Ubuntu](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46822825684/job/143260605098) report exact new undefined symbol `__stack_chk_fail` in `hashmap.c.o`, consistent with compiler stack protector for 16/64-byte insertion snapshots. Permit that exact compiler failure symbol only for the hash-map archive member, retain strict symbol/type validation, classifier edge, all other dependency restrictions, stack protection, production source and all CI gates. Not a new third-party dependency or export. No measured speed claim. Corrected CI pending; full local repository build NOT RUN.

**Watcher scoped acceptance / HASHMAP-INPUT-BOUNDARY-01 candidate (2026-12-02):** [#438](https://github.com/Rofikali/Messy-File-Cleaner/pull/438) merged at `29c8a1cf76eab2f570263d827a2205f295fd85b1`, exact head `d7a0cf9aa0ccf69e2d57a3a9f7d34c54891b9531`, 13/13 required jobs plus [watcher TSan](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46821809844/job/143257126152) PASS: four synthetic interruptions, two real no-consumer cancellations, two live resume/cancel cases with exact FIFO. Identical merge tree, no review threads; integrated main 13/13 PASS. Scoped watcher DONE; actual signal storm, independent host, whole-engine race freedom and latency unverified. Next native objective: bound hash-map key/value scanning to field widths, reject exact-width nonterminated input without mutation; snapshot both insertion sources before writes to support caller-owned aliases into unused destination fields. Existing update memmove, DJB2 probing, capacities, entry validation and caller synchronization unchanged. Four alias cases plus boundary/recovery regression; no claim that invalid pointers or undersized arrays are safe, no evidence of current production caller using such aliases, no performance claim. Candidate local build NOT RUN, exact-head CI pending. No dependency, import, CI weakening, release, spending, scheduler or destructive activation. Ordinary scoped revert.

**WATCHER-BACKOFF-CANCEL-01 — FIFO identity and focused concurrency candidate (2026-12-02):** [#437](https://github.com/Rofikali/Messy-File-Cleaner/pull/437) merged at `2042a2872fb3e9ff79f76ab195e299a19bb2bb40`, corrected head `65db797e997415c5e099c4952d4578b5f07bdabb`, 13/13 required jobs plus worker and FCJ4 TSan PASS; zero changed paths, no review threads. [PR C17 Release watcher_integration](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46820509547/job/143252754858) PASS; integrated main 13/13 plus benchmark PASS. Extend existing gated resume/cancel tests to capture actual preview diagnostics in anonymous tmpfile, restore stderr after joins, verify all 1023 fixture paths in FIFO order followed by exactly admitted paths, reject missing/extra records and check capture descriptor cleanup. Assertions before stderr restoration may report via captured stream on failure. Add focused no-fork --backpressure-only mode and isolated conditional watcher TSan workflow using existing checkout pin, 30-second execution and 10-minute job bounds, halt on error; register both direct build inputs in inventory. Preserve baseline gates; no production source, installed ABI, dependencies, source imports, release, spending, scheduler or destructive activation. Candidate local build NOT RUN; no actual signal storm, hard real-time, independent host or whole-engine race-freedom claim. Ordinary scoped revert.

**WATCHER-BACKOFF-CANCEL-01 — active consumer recovery candidate (2026-12-02):** [#436](https://github.com/Rofikali/Messy-File-Cleaner/pull/436) merged at `84330a024f228f96fe44972f190469344f521b68`, exact head `b950cfd3ddac3e07bd7d1e8c3b2719486cbd7ed5`, 13/13 required jobs PASS, zero changed paths, no review threads; integrated main 13/13 PASS; [C17 Release watcher integration](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46819209391/job/143248422327) PASS. Continue same objective: test_watcher target alone enables existing FC_TESTING worker gate; prefill 1023 ring entries, hold the actual consumer after one dequeue, admit a real first inotify event, observe a blocked second event, then either release consumer and admit pending plus later event, or stop watcher before releasing and draining admitted work. Exact aggregate counts and terminal ring indices, error-free joins, descriptor baseline and disposable file bytes/mode/identity required. No concurrent controller queue access, production source, installed ABI, CI workflow or dependency changes. Existing synthetic and real no-consumer cancellation tests retained. No per-path output-order proof, actual signal storm, hard real-time latency, local build or new candidate CI yet verified. Existing worker-specific TSan is not a watcher-specific sanitizer. No release, spend, source import, scheduler or destructive activation. Ordinary scoped revert.

**WATCHER-BACKOFF-CANCEL-01 — live saturation follow-up candidate (2026-12-02):** [#435](https://github.com/Rofikali/Messy-File-Cleaner/pull/435) merged at `c1d35762bf88eab986cdcabc534b60df8d64118c`, exact head `baf4ed06311d0e03e0ce848ee0368681e34f5299`, 13/13 required jobs PASS, zero changed paths head-to-merge, no review threads; [integrated C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46816104002/job/143237993809) watcher_integration PASS, integrated main 13/13 PASS (Ubuntu and Makefile also verified). Continue same objective with two real inotify/full-SPSC-ring cases, no consumer or active worker, real nanosleep and no injected error; observe actual backpressure then set stop_signal or clear running, verify exact error contract, join, descriptor baseline, no publication/notification/preview, exact FIFO and unchanged disposable file bytes/mode/identity. Reuse fixture fill/drain helpers; preserve synthetic EINTR coverage. No production or CI changes. Candidate not locally executed; actual signal storm, active-consumer recovery under saturation and hard real-time latency unverified. No release, imports, dependencies, spending, destructive activation or scheduler. Ordinary scoped revert.

**Worker ownership accepted / WATCHER-BACKOFF-CANCEL-01 candidate (2026-12-02):** [#434](https://github.com/Rofikali/Messy-File-Cleaner/pull/434) merged at `7e4d8aec7a2d2cbcc62d192401923beeb3052423`, exact head `5f57ffe355d8f8136ddf76f1292a9bf82fb64f8a`, 13/13 required checks plus [focused worker TSan](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46811413929/job/143222296994) PASS; integrated main 13/13 PASS, zero changed paths, no review threads. Worker ownership scoped DONE; actual pthread error and independent host remain unverified. Next: watcher full-queue backoff performs one sleep attempt per failed enqueue, returning to existing cancellation/capacity checks even after EINTR. Four exclusive synthetic interruption cases use a real full SPSC ring; verify stop and running paths, preserved prior error, exact FIFO and indices, wait counts, no enqueue/preview or following record. Normal real watcher lifecycle retained. No hard real-time or speed claim; actual signal storm and live saturated watcher acceptance not yet verified. No new dependencies, source imports, workflow changes, release, spend, scheduler or destructive activation. Local full build NOT RUN; candidate CI pending; ordinary scoped revert.

**WORKER-JOIN-OWNERSHIP-01 — focused concurrency acceptance candidate (2026-12-02):** [#432](https://github.com/Rofikali/Messy-File-Cleaner/pull/432) merged at `f933a7cc7cb70a2c64ce95f412cb320ed0d942fa`, corrected head `08803a67398308ecfd4ce781ae37c1d86a0bf684`, 13/13 required checks PASS on both exact head and integrated main, zero changed paths head-to-merge, no review threads. [Integrated C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46659696078/job/142685578182) worker_lifecycle and cli_terminal_join PASS, 123 registered, 116 passed, two skipped, five disabled. Maximum-progress policy integrated, duplicate #433 closed unmerged. Remaining scoped concurrency evidence: add a gated real in-flight worker scenario with synthetic pre-call join refusal, verify live context/descriptor retained, no preview before gate release, restart refused, controlled retry drains exactly one event and closes descriptor. Run this scenario in normal lifecycle suite and an explicit focused mode including existing two-position/partial-start ownership tests without fork. Add isolated Ubuntu 24.04 C17 Release ThreadSanitizer CI lane using existing pinned checkout, same lifecycle binary, 30-second execution/10-minute job limits, halt on first sanitizer error. Additive conditional check; all existing CI and protection contexts unchanged. No production source or installed artifact changes, no real invalid pthread_t use. Scope is caller-serialized worker ownership only, not general race freedom or independent human certification. Candidate test execution/local build NOT RUN; require exact-head required and conditional TSan evidence; diagnose environment or real failures without suppression. No new dependency, source import, release, spending, scheduler or destructive activation. Rollback ordinary revert.

**Maximum-progress manual engineering (2026-12-01):** Follow the [binding policy](MAXIMUM_PROGRESS_MANUAL_ENGINEERING.md); batch related work, preserve checks, no numerical cap, no autonomous continuation, rules only adapted from IMGENGINE Free. Existing independent safety and release gates control.

**WORKER-JOIN-OWNERSHIP-01 — daemon worker shutdown regression (2026-12-01):** [#431](https://github.com/Rofikali/Messy-File-Cleaner/pull/431) merged at `e56aaad4f82adf6789199be06aabf7574a8b4ac8`, exact head `064fcba366e3b487f45b740070633dbcb9587dec`, 13/13 required checks plus conditional FCJ4 append TSan PASS; integrated main 13/13 plus benchmark PASS, zero changed paths head-to-merge, no review threads. [Integrated C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46639924113/job/142616086793): worker_lifecycle and cli_terminal_join PASS, 123 registered, 116 passed, 2 skipped, 5 disabled. Extend existing Linux test-only CLI linker wrapper: real watcher joins after SIGTERM to disposable process, then simulate EINVAL at first worker join; marker order, exit 1, no free_config/success/report and unchanged fixture required. Existing startup/batch/watcher failures and positive control retained. No production runtime changes; FCJ4 TSan is not worker TSan; actual pthread errors and independent worker concurrency evidence unverified. Local build NOT RUN; candidate CI pending. No spend, release, destructive activation or scheduler. Ordinary revert.

**WORKER-JOIN-OWNERSHIP-01 — CLI terminal-path candidate (2026-12-01):** [#430](https://github.com/Rofikali/Messy-File-Cleaner/pull/430) merged at `7ae1acd2e00665ee5fc827ff12171d9a2ce6825d`, exact head `862891feecbea4dece4d09dd05f70aeb364907f6`; 13/13 required jobs PASS on PR and integrated main. Continue the same objective with a Linux test-only executable using the unchanged production source list and linker-wrapped pthread_create, pthread_join and free_config. Simulate terminal errors during partial startup, batch shutdown and watcher join; require explicit injection and matching diagnostic, exit 1, no configuration cleanup or success/report output and unchanged fixture. Positive control proves normal cleanup and report; production executable checked for absent wrapper definitions. No runtime hooks, new dependency, publication, cost, scheduler or destructive activation. Daemon worker-join branch, actual pthread errors and independent concurrency validation remain unverified. Candidate CI pending; local build NOT RUN; rollback ordinary revert.

**WORKER-JOIN-OWNERSHIP-01 — terminal join ownership regression (2026-12-01):** [#429](https://github.com/Rofikali/Messy-File-Cleaner/pull/429) merged at `876dbc3484a3cdefeb6c9c2b33699a37b385a04f`, exact head `80e59585ae9827209fd66eb5e9b33e61c3bd6cda` 13/13 required checks PASS; zero changed paths head-to-merge. [C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46555798272/job/142330409646) worker_lifecycle PASS; integrated-main 10/13 completed successfully at observation, three pending. Continue same objective: refuse public notification to a terminal join slot; deterministic FC_TESTING-only terminal EINVAL simulation at join boundary (not a real invalid pthread_t call), distinct from retryable pre-call EBUSY. Two isolated child scenarios, normal shutdown and partial startup, verify retained eventfd, confirmed slot release, original startup error, owner and non-owner restart refusal, six repeat shutdown refusals without additional join-boundary attempts, parent unaffected. Disposable children exit for kernel reclamation, never attempt unsafe recovery. Existing controlled retry and normal drain/restart tests retained. CLI actual terminal-path injection, real pthread errors, independent concurrency evidence and local build remain unverified; no claim of production safety, speed or arbitrary join recovery. No dependency, source import, destructive activation, release, spend or scheduler. Ordinary scoped revert; candidate CI pending; manual-only engineering.

**WORKER-JOIN-OWNERSHIP-01 — first implementation (2026-12-01):** [#428](https://github.com/Rofikali/Messy-File-Cleaner/pull/428) merged at `5533ccf8d97a9087a04b44ee3c1ef229b4439a3b`, exact head `2100d1b81aa9169983bf92df34ebef9a69314665` 13/13 required checks PASS; identical merge tree; integrated-main validation not fully verified at observation. Caller audit: CLI global context references configuration and canonical root; startup, batch/daemon shutdown and watcher join previously permitted cleanup after an unconfirmed termination. Implement shared shutdown for startup unwind and normal join with per-slot pending and terminal error state; original slot span retained until all joins succeed, only confirmed-joined slots close descriptors once, unresolved slots retain ownership, real pthread_join error is terminal for its slot and never retried, test-only pre-call refusal can be retried. Preserve first shutdown error and original startup error. CLI uses _Exit(EXIT_FAILURE) for unresolved worker/watcher termination rather than freeing referenced resources; no successful report promised on that terminal path. Tests inject pre-call EBUSY at both positions of a two-worker shutdown and partial pthread_create failure, verify descriptors, restart refusal, retry, released descriptor reuse safety and final restart. Existing notification and drain regressions retained. No actual pthread_join error, CLI terminal-path injection, independent concurrency validation or local build yet verified; further acceptance required. Caller must retain context/configuration and stop producers, serialize lifecycle and not alter owned metadata. No new dependency, source import, destructive activation, release, spend or scheduler; ordinary revert for rollback. Candidate CI pending.

**Scoped resource-management acceptance and next objective (2026-12-01):** RESOURCE-CHECKED-SIZE-01 accepted on [#427](https://github.com/Rofikali/Messy-File-Cleaner/pull/427), main `5492575b329b0857176b8735a0c19560ce1e7687`, exact PR head `64f9f556f5177fd0eef705ce44eadece6ded2cf4`, 13/13 required jobs PASS on each, zero changed paths head-to-merge, no review threads. [Integrated C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46553953147/job/142324155255) 122 registered, 115 passed, 2 skipped, 5 disabled; hashmap_unit, config_stream_fault, scanner_security, FCJ4 writer and FCJ3 read-only report integration PASS. Nine merged implementation PRs #418, #419, #421–#427 cover independent checked addition/multiplication, scanner/map/path/config extents, FCJ2/3/4 encoding/replay and read-only report count. Numeric, malformed, allocation/stream failure, exact/short-capacity and recovery controls established within scope. Fixed-count calloc, fixed arrays, libc strdup and unreachable legacy mover deliberately retained. This is a scoped arithmetic consolidation acceptance, not proof of arbitrary caller storage, whole-program memory safety, new sanitizer/independent host evidence, benchmark improvement or production readiness. Rollback via ordinary scoped revert; preserve prior validated contracts. **Next ACTIVE objective: WORKER-JOIN-OWNERSHIP-01** — `src/core/thread_pool.c` currently closes worker eventfds and clears pool ownership even when pthread_join returns an error; partial-start cleanup ignores join errors. Hypothesis: failed join is not proof of termination, so retaining per-worker ownership until confirmed join prevents premature descriptor reuse and owner/context release. First characterize actual caller lifetime, startup unwind and shutdown contracts, then design bounded explicit ownership/retry or terminal fail-closed handling; never claim arbitrary pthread errors are recoverable. Acceptance: deterministic test-only join-failure injection in normal shutdown and partial-start unwind, confirmed-joined resources released once, unconfirmed worker descriptors/context ownership retained, second start refused while ownership unresolved, successful retry only for a controlled pre-join injected failure, first-error propagation, no double join/close, normal queue drain/restart preserved; audit main caller behavior before implementation, C11/17/23 and all required CI plus appropriate concurrency evidence. No new source imported, dependency, cost, release, destructive activation or scheduler. Design/acceptance proposal only, implementation NOT STARTED; documentation PR CI pending. Manual-only engineering.

**RESOURCE-CHECKED-SIZE-01 — read-only report extent and scoped allocation review (2026-11-30):** [#426](https://github.com/Rofikali/Messy-File-Cleaner/pull/426) merged at `87c32d7d4ab42551418e497b1b00bf5ac37253b2`, exact head `ce5e97e945dd5002044e14a39de7039f233063b3` 13/13 required checks PASS, zero changed paths head-to-merge. [C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46477322784/job/142054869555) FCJ4 writer unit PASS; 122 registered, 115 passed, 2 skipped, 5 disabled. Integrated-main checks not yet fully verified. Scoped textual inventory of all 27 src C files and relevant utility/core headers found remaining dynamic manual multiplication guard in FCJ3 read-only report. Use fc_size_mul on effective report count (minimum one) before existing calloc; add empty/17-transaction integration checks in existing Python test harness only, no Python runtime change. Fixed-count calloc (FCJ2 recovery, FCJ4 writer), constant line allocation, libc strdup, fixed arrays and unreachable legacy mover allocation are not changed solely for uniformity; mover remains disabled, no bypass. Inventory is not whole-program pointer/extent proof, allocator-fault coverage, sanitizer proof or full acceptance. Preserve report schema, read-only behavior, journal formats and error contracts. No performance claim, new dependency, source import, destructive activation, release or spend. Local build NOT RUN; candidate CI pending. Manual-only engineering.

**RESOURCE-CHECKED-SIZE-01 — FCJ4 writer buffer extents (2026-11-30):** [#425](https://github.com/Rofikali/Messy-File-Cleaner/pull/425) merged at `f7f9f01c3bb8573a3bae977f3d09c97bdd2ac874`, exact head `f41f2fa03b4323c8cf9243d9e76d18adb21b3533` 13/13 required checks PASS, zero changed paths head-to-merge. [C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46476134210/job/142050690304) FCJ3 writer unit PASS; integrated-main checks not yet fully verified. Continue same active objective: FCJ4 writer validates append end with fc_size_add and entire hex field with fc_size_mul/add before writing; preserve successful canonical bytes, LF framing, error semantics and unpublished transition authority. Failed serialization output remains unspecified; written remains zero. Test every insufficient capacity and exact fit for representative BEGIN record, prefix/suffix guards, parser round-trip and failed prepare followed by successful prepare/abort with unchanged revision. No demonstrated exploitable overflow under previous valid invariants, actual backing extent proof, format/ABI change, measured speed claim, dependency, source import, destructive activation, release or spend. Local build NOT RUN; candidate CI pending. Manual-only engineering.

**RESOURCE-CHECKED-SIZE-01 — FCJ3 writer encoded extent (2026-11-30):** [#424](https://github.com/Rofikali/Messy-File-Cleaner/pull/424) merged at `fa6513bd609870475f519e089c0b65f251d9450f`, exact head `44d2d4b39d484b3e51dec06c3825dd4c53b47ddd` 13/13 required checks PASS, integrated main 13/13 PASS, zero changed paths head-to-merge. [C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46473814026/job/142042478142) journal recovery security PASS. Continue same active objective: FCJ3 writer uses checked multiplication and addition for hex bytes and terminator, avoiding capacity-minus-one underflow and preserving format and error semantics. Test maximum lexical source/destination and staging lengths with UINT64_MAX timestamp, parser round-trip and unchanged precommit state; reject PATH_MAX source before initialization. Synthetic paths only, no actual move or publication. Legacy mover split allocation remains intentionally unreachable under FS-01B preview-only containment; do not expose it for this work. Existing valid bounds already constrain encoding; no demonstrated exploitable overflow, speed claim, ABI change, new dependency, source import, destructive activation, release or spend. Local build NOT RUN; candidate CI pending. Manual-only engineering.

**RESOURCE-CHECKED-SIZE-01 — FCJ2 hex buffer sizing (2026-11-30):** [#423](https://github.com/Rofikali/Messy-File-Cleaner/pull/423) merged at `06a0dded4a80beef9ca37388f7a8257877d86951`, exact head `48494ca0e0c5315a4ceef6136698cd8a22419f0f` 13/13 required checks PASS, zero changed paths head-to-merge. [C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46472678146/job/142038457351) FCJ3 and FCJ4 parser unit tests PASS; integrated-main checks not fully verified. Continue same active objective: FCJ2 hex encode/decode and buffer allocation use shared checked multiplication and addition including terminator; retain existing fixed allocation capacity, record bytes, accepted hex case and public error behavior. Test synthetic terminal records at PATH_MAX-1, reject PATH_MAX without append, four malformed declarations with unchanged journal bytes and EBADMSG; no real long-path file access. Existing valid bounds already limit sizing; no demonstrated exploitable overflow, format/ABI change, performance claim, dependency, external source import, destructive activation, release or spend. Local build NOT RUN; candidate CI pending. Manual-only engineering.

**RESOURCE-CHECKED-SIZE-01 — journal encoded extents (2026-11-30):** [#422](https://github.com/Rofikali/Messy-File-Cleaner/pull/422) merged at `df258336afd3872be7bed6a1fae536d8e4e296ec`, exact head `d9c95ac42988aa925e68db37404384168ce4015d` 13/13 required checks PASS; zero changed paths head-to-merge. [C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46471582361/job/142034544846) FCJ3 and FCJ4 parser unit tests PASS; integrated-main checks pending at observation. Continue same active objective: reuse fc_size_mul for encoded field byte counts, preserve existing length caps, canonical encoding and error semantics; FCJ4 verifies uint64 length below size_t capacity before narrowing. Seven declared-source length cases per format (zero, short, exact, long, PATH_MAX, huge and UINT64_MAX), validate correct decode and malformed refusal/empty replay. Existing caps already bounded valid lengths; no demonstrated exploitable overflow, arbitrary storage extent proof, journal format change, speed claim, new source import, dependency, destructive activation, release or spend. Local build NOT RUN; candidate CI pending. Manual-only engineering.

**RESOURCE-CHECKED-SIZE-01 — journal replay growth (2026-11-30):** [#421](https://github.com/Rofikali/Messy-File-Cleaner/pull/421) merged at `0ac3f9978e086c21eda061872506e21406a566c6`, exact head `8e0a2cec279299f591d9c4b3c93572bb7013253b` 13/13 required checks PASS, zero changed paths head-to-merge. [C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46470186855/job/142029635717) five config invalid extent cases PASS with zero allocation/open and recovery; integrated-main not yet fully verified. Same active objective: FCJ3/FCJ4 in-memory replay capacity doubling and allocation extent use shared checked multiplication, preserve caps, error codes, realloc ownership and zero initialization. FCJ3 full-capacity test checks growth transitions, preserved identities and refusal without mutation; FCJ4 tests 8/9/16/17 records, views and malformed-tail atomic failure. Existing bounds already constrained valid growth; no claim of exploitable overflow fixed, actual allocation extent proof, speed, new dependency, source import, journal format change, destructive activation, release or spend. Local build NOT RUN; candidate CI pending. Manual-only engineering.

**RESOURCE-CHECKED-SIZE-01 — configuration staging (2026-11-30):** [#420](https://github.com/Rofikali/Messy-File-Cleaner/pull/420) merged at `740c2cd8d9ba03d4d77874adef12242180a7b2d9`, exact head `b336745fd97e066e38e334b49cede800786862b3` 13/13 required checks PASS; zero changed paths head-to-merge, integrated-main checks pending at observation. Release tag unchanged. Continue shared checked arithmetic: config staging reuses fc_size_mul for bytes before allocation, preserving -1, errno-neutral metadata refusal and transactional parse/copy semantics. Five invalid metadata cases (NULL backing, zero/non-power-of-two capacity, size above capacity, overflowing power-of-two capacity), no allocation/open/stream calls, unchanged scalars/map/entries and recovery on actual 64-entry storage. Existing allocation/stream fault tests retained. No actual storage extent proof, allocator replacement, speed claim, new dependency, source import, destructive activation, release or spend. Local build NOT RUN; candidate CI pending. Manual only.

**RESOURCE-CHECKED-SIZE-01 continuation (2026-11-30):** [#418](https://github.com/Rofikali/Messy-File-Cleaner/pull/418) merged at `cd5a7920498544b55a66ae9a4241fc6d42742d33`, exact head `020b8ef501251626f30d609ba0252495e9f99675`, 13/13 required jobs PASS, zero changed paths head-to-merge. [C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46462357259/job/142001721815) hashmap_unit and scanner_security PASS, 122 registered, 115 passed, 2 skipped, 5 disabled. Integrated main not separately verified. Continue same objective: add errno-neutral checked addition, optional output unchanged on overflow; path sizing checks separator, parent/name extent and terminator transactionally before allocation; root copy uses checked addition. Reuse computed extent for copy, retain lexical behavior, ownership, EINVAL/EOVERFLOW and allocator failure propagation. Nine addition and eight path-layout numeric cases, alias and errno sentinels, ordinary real allocated lexical joins/root copies and invalid-input cases. Huge numeric boundaries do not allocate. No path confinement, actual allocation extent proof, source import, new dependency, allocator replacement, speed claim, spend, release or destructive activation. Manual-only engineering; local full build NOT RUN, candidate CI pending.

**RESOURCE-CHECKED-SIZE-01 (2026-11-30):** [#417](https://github.com/Rofikali/Messy-File-Cleaner/pull/417) merged at `a3e1b203cf8cbb1e45f774c949db465717059a26`, exact head `b74c781a36087f2b1f9ab43a4829202048bd9eb7`, all 13 required jobs PASS, zero changed paths head-to-merge. [C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46432735752/job/141896490135) worker_lifecycle PASS, 122 registered, 115 passed, 2 skipped, 5 disabled. Close WORKER-WAIT-EINTR-01 scoped DONE; integrated-main and actual signal storm not separately verified. Next concrete resource contract: independently authored header-only checked size multiplication, optional output, no output mutation on overflow and no errno mutation. Consolidate existing scanner capacity/byte preflight and hash map capacity extent guards without altering allocator, layout, ownership or caller error conventions. Scanner retains EOVERFLOW and transactional outputs; hash map retains invalid-map refusal. Test 11 arithmetic boundary cases including zero, max, overflow and optional output, alias recovery, errno sentinel; retain scanner growth and hash map malformed-capacity tests. No assertion of actual allocation extent from arithmetic alone, no new performance claim, no reopening MEMORY-POOL-EVAL-01; existing allocator retained. No imported kernel source, dependency, spend, release or destructive activation. Manual-only engineering, evidence-based acceptance; local build NOT RUN; candidate CI pending.

**WORKER-WAIT-EINTR-01 live acceptance candidate (2026-11-30):** [#416](https://github.com/Rofikali/Messy-File-Cleaner/pull/416) merged at `9d835c8d5795b40928a4b187f96690954addcdcb`, exact head `f1331323641a267084ccaff199b35f9209056563`, all 13 required jobs PASS, zero changed paths head-to-merge. [C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46431358258/job/141891691686) worker_lifecycle PASS, 122 registered, 115 passed, 2 skipped, 5 disabled. Separate integrated-main runs not returned by connector. Continue the SAME active objective: add exclusive single-worker test-only fixture configured before start and observed after join; use existing gate before first wait on empty queue, queue and notify while paused, run real worker poll/read with six synthetic interruption combinations, verify exact first-batch result/attempts, live progress and healthy running before shutdown, second preview event, drain, no destructive/error counters, actual fd closure and restart. All fixture state is configured with no pool live, read after join; existing thread-local injection retained. No production behavior change, actual signal-storm, wall-clock deadline, performance, new dependency, source import, spending, release or destructive activation. Manual-only engineering; local full build NOT RUN; candidate CI pending.

**WORKER-WAIT-EINTR-01 (2026-11-30):** [#415](https://github.com/Rofikali/Messy-File-Cleaner/pull/415) merged at `db21536a603c9cad96cfa2b72fd3cb98bfed6dee`, exact head `c5f658141557e612ac0cebb68d95046f8682a378`, all 13 required jobs PASS, zero changed paths head-to-merge. [Ledger/CI tests](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46425148008/job/141870075927) 20 APT retry scenarios and both mirror controls PASS, [Ubuntu image job](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46425147934/job/141870076581) PASS. Close GOV-MANUAL-ENGINEERING-01 scoped DONE; integrated-main not separately verified, actual 503 recurrence not established. Manual-only owner-directed work; no numerical PR ceiling. New objective: wait_for_work previously retried poll/read EINTR indefinitely. Bound each batch to three total syscalls; EINTR exhaustion returns nonfatal 0 so outer loop rechecks queue/running, never abandons a consumer solely on interruption. Unread eventfd counter stays pending; retain fatal errors, timeout and EAGAIN policy, notification writes and shutdown drain. Test-only thread-local injection and actual disposable eventfd, 25 poll/read interruption combinations, exact attempts, counter preservation, fresh recovery, timeout and POLLNVAL. No wall-clock latency bound, no real signal-storm or performance claim; live worker acceptance is next if needed. Existing EVENTFD-SATURATION-EVAL-01 and TIMERFD-DEADLINE-EVAL-01 decisions retained, no automatic reactivation. No source import, dependency, spend, publication or destructive activation. Local full build NOT RUN, candidate CI pending.

**Controlling owner instruction — manual-only engineering (2026-11-30):** The owner has retired Messy-File-Cleaner's hourly/autonomous coding autopilot. Work only in an explicitly owner-requested manual session (`go ahead`, `continue`, `next` or another scoped request). No timer, scheduled invocation, inactivity trigger, automatic follow-up, unattended coding or merge, or agent self-start; do not resume or recreate the retired task without a new explicit owner instruction. GitHub Actions CI still runs normally on repository events. During a manually authorized session, retain the existing ordinary, eligible PR implementation, review and exact-head merge authorization under all 13 required jobs, applicable conditional checks, strict current base, resolved reviews and no bypass; do not fabricate independent approval. End the session after reporting actual results. Keep one stable feature objective until evidence-based acceptance, without a numerical PR ceiling; do not automatically switch unfinished work or waive an external blocker. Preserve synchronized documentation, FS-01B preview-only containment, license/provenance, spending, dependency, security, release, SDK and FFI gates. Historical hourly/autopilot references are superseded, not instructions to start a scheduler; legacy filenames and check/ruleset identifiers are retained to preserve links and branch protection. Other projects are unaffected.

**Verified handoff:** [#414](https://github.com/Rofikali/Messy-File-Cleaner/pull/414) merged at `676fdb8a96102ca577b15de0262eeab93270ebe6`, exact head `fb0d1307391ee50bee74cafecf445654e7b519b0`, all 13 required jobs PASS, head-to-merge zero changed paths. [Ledger validation](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46420099990/job/141852740063) 12 tests PASS, including 100 registered PRs with no cap and matching active selector. Close GOV-FEATURE-COMPLETION-01 scoped DONE. Integrated-main CI not separately verified at this observation. Owner-directed GOV-MANUAL-ENGINEERING-01 is the sole active governance change. Existing saved hourly task was confirmed paused, then explicitly disabled with retired/no-action instructions; permanent deletion not available through the current task interface. No new task. No changes to source, CI commands, branch rules, release or spending. Candidate CI pending.

**Controlling owner amendment (2026-11-30):** The [evidence-based completion policy](FEATURE_DELIVERY_AND_ACCEPTANCE_POLICY.md) supersedes every earlier numerical feature PR limit, count-driven closure/handoff and exhausted-budget instruction. One stable active feature remains selected until scoped acceptance is demonstrated; register actual PRs without a numerical ceiling. Only genuine gates and explicit owner-approved deferral permit changing an unfinished objective (or separately approved safety interruption). Historical evidence and prior PR numbers remain audit records, not limits. Revisit incomplete work on its original ID when justified, not automatically; retain accepted/rejected alternatives unless new evidence warrants change. All exact-head/latest-base checks, independent safety, preview-only, license/provenance, spending, dependencies, distribution and FFI gates remain binding. The old CI check name is retained solely for branch-protection compatibility.

**WORKER-NOTIFY-EINTR-01 live lifecycle acceptance (2026-11-30):** [#412](https://github.com/Rofikali/Messy-File-Cleaner/pull/412) merged at `a16f599ea4afc3b355b201cf042600c1dfde7da6`, exact head `6e95ecdc1f0fc92f48d3e1bd9931904acb4eab83` 13/13 returned required jobs PASS, head-to-merge zero changed paths; [C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46416928429/job/141841874132) worker_lifecycle PASS, 122 registered, 115 passed, 2 skipped, 5 disabled. Separate integrated-main CI not verified. Second bounded attempt: exclusive test-only arm/counter, real paused worker with two preview events, public notify_worker and join_workers under 0/1/2/4 synthetic interruptions each. Verify exact attempts, poll readiness while consumer held, EINTR exhaustion, queue drain, two preview increments, no moved/failed events, actual fd closure and fresh pool restart. Caller remains sole notifier; worker never writes eventfd; no concurrent hook configuration. Existing saturation and FIFO tests retained, no reset of EVENTFD-SATURATION-EVAL-01. No production code change, poll/read alteration, actual signal-storm/latency/throughput claim, source import, dependencies, expenditure, publication or destructive activation. Local full build NOT RUN; candidate CI pending; close early on scoped acceptance.

**WORKER-NOTIFY-EINTR-01 (2026-11-30):** [#411](https://github.com/Rofikali/Messy-File-Cleaner/pull/411) merged at `1069567f1a35696841e4802c035527f4a80d7b76`, recovered exact head `0a657565275e4b4ecc9c9bcd89c4c2c1027e6fec` 13/13 returned required jobs PASS, head-to-merge zero changed paths. [C11 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46402867345/job/141793568243) and [C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46402867345/job/141793568389) scanner_security PASS, each 122 registered, 115 passed, 2 skipped, 5 disabled. Original workflow 46398719569 interrupted (owner UI exit 143), targeted rerun rejected while active; identical-tree fast-forward recovery commit triggered fresh CI; old run cancelled, underlying cause unconfirmed. Close SCANNER-ROOT-IDENTITY-EINTR-01 scoped DONE 1/5, integrated main not separately verified. New distinct production gap: notify_worker writes eventfd in an unbounded EINTR loop. Independently authored bounded write helper, three total attempts, preserve exact success, EAGAIN coalescing, non-EINTR and short-write policy. Do not suppress shutdown wakeups based on running/stop; caller failure/drain contract unchanged. Existing EVENTFD-SATURATION-EVAL-01 PARTIAL 5/5 remains closed, no reset; saturation control is regression only. Real disposable eventfd with synthetic 0–4 interruptions verifies attempts, exact count one or empty on exhaustion, actual saturation after two interruptions, rearm and EBADF. Existing live worker tests retained; follow-up live notification/cleanup acceptance if needed. Poll/read waits unchanged. No real signal-storm or latency/throughput claim, kernel source import, new dependency, expenditure, publication or destructive activation. Local full build NOT RUN; candidate CI pending, revert on regression, five-PR cap.

**SCANNER-ROOT-IDENTITY-EINTR-01 (2026-11-30):** [#410](https://github.com/Rofikali/Messy-File-Cleaner/pull/410) merged at `a09ded2c5182f2d48f2b31db7d2d02b498c0a3e1`, exact head `1f31a76f724e189caeafac934f3634d56be40927` 13/13 returned required jobs PASS, head-to-merge zero changed paths; [C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46396045769/job/141770184432) scanner_security PASS, 122 registered, 115 passed, 2 skipped, 5 disabled. Close SCANNER-OPENED-IDENTITY-EINTR-01 scoped DONE 2/5; six deterministic cancellation cases accepted, integrated-main CI not separately verified. Distinct root acquisition boundary: root fstat previously single attempt. Reuse existing independently authored bounded helper on same owned root descriptor, only EINTR retried, three attempts, stop check before each and after final interruption; preserve root cleanup and errno, never reopen path. Root fault fixture independent of child hook. Real root/child fixture tests 0/1/2/3 interruptions, non-EINTR ENOMEM/EIO, cancellation on each attempt, exact attempts, no child open or callback on failure, fd balance, unchanged bytes and successful rescans. Existing child/ancestry tests retained. No real signal-storm, new mount/path confinement or performance claim. No kernel source import, new dependency, expenditure, destructive activation or publication. Local full build NOT RUN; candidate CI pending; revert on regression, close early within five-PR cap.

**SCANNER-OPENED-IDENTITY-EINTR-01 cancellation acceptance (2026-11-30):** [#409](https://github.com/Rofikali/Messy-File-Cleaner/pull/409) merged at `a80c238faa08aa227e52de2380204e9feb250db9`, exact head `8707468c87f30761448644e5de2358bb502e1a4c` 13/13 returned jobs PASS, head-to-merge zero changed paths; [C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46394619305/job/141765341896) scanner_security PASS, 122 registered, 115 passed, 2 skipped, 5 disabled. Separate integrated-main CI not verified. Second bounded attempt tests six deterministic cancellation scenarios: first/second real child identity at interruption 1/2/3, require ECANCELED, exact attempts and child opens, zero callback, descriptor balance, unchanged fixture bytes and complete rescan after every failure. Test-only exclusive hook stores caller-owned signal on last injected EINTR, clears on consumption/reset; no production change. Retain previous ancestry, growth, errno and ordinary interruption regressions. No actual kernel signal storm, general cancellation-latency, performance or mount-isolation claim. Independent userspace code; no kernel source import, new dependency, expenditure, release or destructive activation. Local full build NOT RUN; candidate CI pending. Close early and revert on regression.

**SCANNER-OPENED-IDENTITY-EINTR-01 (2026-11-30):** [#408](https://github.com/Rofikali/Messy-File-Cleaner/pull/408) merged at `8ba6829d477deb6ec5feffb1f48f6ccf2d91361c`, exact head `55909f68ece11372fdf2f4a128e58b3866262343` 13/13 returned required jobs PASS, head-to-merge zero changed paths; [C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46393119399/job/141760248553) scanner_security PASS, 122 registered, 115 passed, 2 skipped, 5 disabled. Close SCANNER-FRAME-SIZE-01 DONE 2/5; 65-child multi-growth failure/recovery accepted; integrated-main CI not separately verified. New distinct gap: opened-child fstat identity validation previously performed one call despite bounded entry fstatat retry. Independently authored Linux/POSIX adaptation: retry only EINTR on the same owned descriptor, three total attempts, check cooperative cancellation before each and on final exhaustion; retain identity checks, first-error cleanup, non-EINTR and resource policies, stop on ECANCELED. Root fstat unchanged. Real single-child fixture with injected 0/1/2/3 interruptions and ENOMEM tests exact attempts, one child open, no callback on failure, preserved bytes, descriptor balance and successful rescan. Existing tests retained; cancellation injection follow-up may be needed. No real signal-storm, mount isolation, performance, kernel source import, new dependency, distribution or spend. Local full build NOT RUN; candidate CI pending. Revert on regression, close early under five-PR cap.

**SCANNER-FRAME-SIZE-01 multi-growth acceptance (2026-11-30):** [#407](https://github.com/Rofikali/Messy-File-Cleaner/pull/407) merged at `59b7d42dd29708995cb2b03259be0df8c4756ae9`, exact head `925bc3d87493b616f7d8420e020c97626c49032f` 13/13 returned required jobs PASS, head-to-merge zero changed paths; [C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46390609941/job/141751824391) scanner_security PASS, 122 registered, 115 passed, 2 skipped, 5 disabled. Separate integrated-main CI not verified. Second bounded acceptance: 65 real nested child directories, only deepest file; inject ENOMEM at initial allocation and after 16/32/64 active frames, require exact 0/16/32/64 child opens, no callback, descriptor balance, exact unchanged fixture bytes and a successful complete 65-child rescan after every failure. Numeric preflight regression retained; no production code, ABI or allocation strategy change. Owner endorses long-term reusable kernel-grade C engine; document explicit consumer/interface/eight-subsystem/platform target and staged promotion gates in architecture, not a release claim. No actual kernel source import, new dependency, publication, destructive activation or spend. Local full build NOT RUN; candidate CI pending. Close early on scoped acceptance and revert on regression.

**SCANNER-FRAME-SIZE-01 (2026-11-30):** [#406](https://github.com/Rofikali/Messy-File-Cleaner/pull/406) merged at `f616d8aca12c3c342dede37b4b442124d288f751`, exact head `a641b5d064e7590f329c98aa43b4451995038e02` 13/13 returned required jobs PASS, head-to-merge zero changed paths; [C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46388559404/job/141744962535) watcher_integration PASS, 122 registered, 115 passed, 2 skipped, 5 disabled. Close WATCHER-READ-EINTR-01 scoped DONE 2/5; real watcher lifecycle with synthetic interruptions accepted; actual signal storm and integrated-main CI not verified. Owner explicitly requests kernel-grade engineering and actual kernel code reuse when appropriate across scanner, watcher, SPSC, hashmap, workers, classifier, config, resource management. Normative roadmap: `docs/architecture/LINUX_INSPIRED_LIBRARY_ARCHITECTURE.md#eight-subsystem-kernel-grade-delivery-roadmap`. Evaluate literal reuse seriously but do not import until project/component licensing, exact pinned source, notices, rights, compatibility and component authorization clear; current registry empty/BLOCKED. New distinct bounded feature: existing scanner checks unsigned growth wrap and frame byte size; make preflight explicit before both multiplications, independently authored after official [memory allocation guide](https://docs.kernel.org/core-api/memory-allocation.html) and [coding style](https://docs.kernel.org/process/coding-style.html). Hypothesis: isolate arithmetic to test representable boundary and overflow without allocation; unchanged valid growth, ownership, failure errno and fault injection; no prior exploitable overflow claimed. Test initial/doubled sizes, maximal safe arithmetic, both overflow branches, unchanged outputs and retry; existing deep growth/ENOMEM tests retained. No performance, kernel certification, imported source, new dependency, publication, destructive activation or spend. Local build NOT RUN; candidate CI pending. Revert on regression; close early, five PR maximum.

**WATCHER-READ-EINTR-01 lifecycle acceptance follow-up (2026-11-30):** [#405](https://github.com/Rofikali/Messy-File-Cleaner/pull/405) merged at `0aabc0c06b91bbc3ea0b56779d5abf6bae24efcf`, exact head `a32a3d657620e2f429900d59c54e3d293e3df322` 13/13 returned required jobs PASS, head-to-merge zero changed paths; [C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46387646822/job/141741907128) watcher_integration PASS, 122 registered, 115 passed, 2 skipped, 5 disabled. Integrated-main jobs not separately verified. Second bounded attempt exercises real inotify registration, poll, root rename, cleanup and repeated registration with test-only deterministic read interruptions: transient EINTR then actual ESTALE, exhausted EINTR, cancellation on attempts 1/2/3, clean subsequent registration and exact read. Verify return/error, exact attempts, fd balance, unchanged dispatch/move metrics and fixture bytes. Exclusive test fixture config/consume in watcher thread, result inspected after join; no production logic or ABI change. No real signal-storm, general race-freedom, throughput or cancellation-latency claim. Independently authored Linux/POSIX userspace test; upstream registry empty, no source import or dependency. Local full build NOT RUN; candidate CI pending. Preserve preview-only and distribution hold, no spend or release; close early on scoped acceptance.

**WATCHER-READ-EINTR-01 (2026-11-30):** [#404](https://github.com/Rofikali/Messy-File-Cleaner/pull/404) merged at `c22ac3f84a1a867676f3e4ffc2b330eaaf7659ea`, exact head `ab90948f4e0f88525063978c4dfb15b97819c315` 13/13 returned jobs PASS, head-to-merge zero changed paths. [C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46386225888/job/141737127665) queue_unit PASS; 122 registered, 115 passed, 2 skipped, 5 disabled. Close SPSC-RING-INDEX-01 scoped DONE 2/5; exact 8,229-event concurrent payload and empty rejection accepted, no TSan or performance claim. Separate integrated-main CI not verified. New distinct feature: watcher read retry previously looped indefinitely on EINTR without a stop check. Bound to three total attempts, check cooperative stop before each and after final interruption, return ECANCELED for stop, otherwise preserve EINTR exhaustion; non-EINTR, EAGAIN and positive reads retain existing policy. Actual read helper fixture uses disposable nonblocking pipe plus test-only injected interruptions; verifies attempts, untouched buffer, cancellation including final attempt, pre-cancel, preserved bytes and exact subsequent read. Not actual kernel signal-storm or full watcher-thread cancellation proof. Poll/backoff policies unchanged. Independently authored C; no kernel import, dependency, destructive activation, release or spend. Local full build NOT RUN; candidate CI pending. Revert on regression, preserve distribution hold and five-PR ceiling.

**SPSC-RING-INDEX-01 concurrent acceptance follow-up (2026-11-30):** [#403](https://github.com/Rofikali/Messy-File-Cleaner/pull/403) merged at `4ee5d3cdf60f18b1e29ad226a74fc63c834f949b`, exact head `6e2c5d9066da6d0515e0d9e32140bb8b2d20635b` 13/13 returned required jobs PASS, head-to-merge zero changed paths. [C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46385357129/job/141734199547) queue_unit, mutex_queue_boundary and queue benchmark smoke PASS; 122 registered, 115 passed, 2 skipped, 5 disabled. Integrated-main CI not separately verified. Second bounded attempt strengthens existing 8,229-event SPSC producer/consumer oracle: distinct sequence, alternating event types and exact comparison of every path byte including bytes after NUL, across eight complete ring index wraps; final empty rejection preserves sentinel output. Prior exclusive invalid-index and near-full recycling tests retained. No production source, ABI, ordering or capacity change, no arbitrary concurrent corruption, race-freedom proof, TSan or speed claim. Local full build NOT RUN; candidate CI pending. No dependencies, imports, publication or spend; retain preview-only and separate distribution hold. Close early on scoped acceptance; ordinary revert on regression.

**SPSC-RING-INDEX-01 (2026-11-30):** [#402](https://github.com/Rofikali/Messy-File-Cleaner/pull/402) merged at `82f8dc93c917a9309d29614b7c75d0d111ac00ae`, corrected exact head `0edba596bf3899cd6c9f7319d30437e785d3ff1d` 13/13 returned jobs PASS, zero changed paths head-to-merge; separate integrated-main CI not verified here. Distinct bounded feature: existing SPSC ring uses observed head/tail as indices and increments before checking validity. Hypothesis: reject either observed index outside [0, QUEUE_SIZE) before arithmetic or transfer; malformed predicate returns false rather than misreporting empty. Preserve valid ring capacity, layout and acquire/release ordering; no general corruption recovery, arbitrary pointer, concurrent corruption or multi-producer guarantee. Exclusive initialized fixture covers negative, capacity, INT_MIN/MAX, both invalid, unchanged fields and output, reinitialization and subsequent exact event transfer. Existing wraparound and concurrency oracles retained. Extra branches on hot path; no measured performance claim. Independently authored C, no kernel source copied or dependency added. Candidate CI pending, local full build NOT RUN; revert on regression. Maintain distribution hold, preview-only operation, no release or expenditure authorization; five-PR ceiling and close early. Review L1–L7, Linux/SRE, CISSP, CCIE, CA/MBA and management proportionately.

**SCANNER-ANCESTOR-IDENTITY-01 scoped acceptance (2026-11-30):** [#401](https://github.com/Rofikali/Messy-File-Cleaner/pull/401) merged at `6bb35616028761b8cc32bae5f38aa5000ab1eed5`, exact head `f040c78b1a0dc7b886eae2ebebd11cb08ee2b45a` 13/13 returned required jobs PASS, head-to-merge comparison zero changed paths. [C17 Release log](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46383390259/job/141727636282) scanner_security PASS; 122 registered, 115 passed, 2 capability skips, 5 disabled. Scoped DONE 2/5: deterministic root and deep non-root parent alias regressions verify ELOOP, 18 child opens in deep fixture, zero callbacks, descriptor balance and exact successful rescan after frame growth. No actual mount-cycle test, arbitrary alias detection, throughput claim or independent acceptance. Separate integrated-main CI not verified here. Close early; do not consume unused slots just to reach five. Reconcile stale live board and public README. Restore temporary OWNER-DECISION-01 selector pending evidence-based selection of the next distinct engineering feature; independent engineering remains authorized, distribution hold and preview-only refusal unchanged. Governance-only closure; no product code, dependencies, imports, licensing, release, account or expenditure changes. Candidate CI pending; local full build NOT RUN.

**SCANNER-ANCESTOR-IDENTITY-01 acceptance follow-up (2026-11-30):** [#400](https://github.com/Rofikali/Messy-File-Cleaner/pull/400) merged at `f1809bb78fd7bf246b4a1ced1a22be01911c08ea`, exact head `0af201e3fee59bf56e4aefc6c726902fb5a996c4` 13/13 returned jobs PASS; [C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46382302534/job/141724049963) scanner_security PASS. Integrated-main jobs not verified here. Second bounded attempt: test-only frame-depth injection aliases the active non-root parent after the frame array has grown beyond 16 entries. A single-chain disposable subtree requires ELOOP, exactly 18 child opens, zero callbacks, descriptor balance, fixture preservation and exact subsequent recovery. No production behavior change, real mount-cycle proof, performance claim, external source import, dependency, publication or spend. Local build NOT RUN; candidate CI pending. Retain preview-only operation and independent distribution hold. Close early after scoped acceptance; ordinary revert on regression.

**Engineering handoff — scanner ancestry identity (2026-11-30):** #399 merged at `fe5e62627c6474e43a762dc077df019391d29aea`, exact head `625f8166b3357e4f593e44c773ebd7c19b45b347` 13/13 required jobs PASS; head-to-merge zero changed paths. [C17 Release log](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46376565458/job/141705354378) scanner_security PASS, 122 registered, 115 passed, 2 skipped, 5 disabled; integrated main not fully verified at observation. SCANNER-METADATA-EINTR-01 scoped DONE 2/5: deterministic cancellation on first/second injected EINTR, exact attempts, callback refusal, descriptor balance and successful rescan. New distinct SCANNER-ANCESTOR-IDENTITY-01: retain device/inode identity for each active directory frame, including root fstat; after successful child stat/open identity match, reject repeated active ancestor identity with ELOOP, release child fd/path and unwind all frames, preserving first failure. This is active ancestry only, not global deduplication, mount boundary enforcement, or path-race resolution. Rationale: directory aliases need not be symlinks; avoid continued cyclic traversal until resource exhaustion. Independently authored userspace Linux/POSIX design, no kernel source copied. Trade-off: one root fstat, additional dev_t/ino_t per frame, O(depth) comparison per directory descent; performance impact not measured. Test-only alias injection after real child identity validation exercises decision and cleanup; no privileged mount or actual mount-cycle reproduction, no production test hook. Disposable fixture verifies ELOOP, one child open attempt, descriptor balance, file existence and successful rescan. Candidate CI pending; local execution NOT RUN. Existing preview-only, rights/trust/publication restrictions and five-PR budgets unchanged; no new dependencies/spend. Rollback by revert. Review L1–L7, Linux/SRE, CISSP, CA/MBA and management proportionately; no network change. Close early after scoped acceptance.

**SCANNER-METADATA-EINTR-01 — kernel-inspired failure acceptance (2026-11-30):** #398 merged at `758b93b10cb01eb6be0ec1debc79d24d68742c82`, exact head `0a850a8b820d0b51a3ad21c09b339b835aeb1c41` 13/13 baseline jobs PASS; integrated main 13/13 PASS; head-to-merge zero changed paths. [C17 Release log](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46375280159/job/141701242639) shows scanner_security PASS, 122 registered, 115 passed, 2 skipped, 5 disabled. Remaining scoped regression: deterministic cancellation on first or second injected EINTR, zero callback and no next metadata attempt, ECANCELED, unchanged fixture existence and descriptor count, successful subsequent scan with exact two-file identities. Test-only hook compiled under FC_SCANNER_TESTING; caller retains signal lifetime until consumed/reset, single-threaded fixture, no production behavior change. Owner requests kernel-grade target and copy/paste if appropriate: use [official kernel fault-injection method](https://docs.kernel.org/fault-injection/fault-injection.html), [kernel testing guide](https://docs.kernel.org/dev-tools/testing-overview.html) and [memory allocation guidance](https://docs.kernel.org/core-api/memory-allocation.html) as design references. Adapt deterministic attempt-indexed failure tests independently in userspace; kernel fail-nth is a methodological analogy, not copied code or required kernel instrumentation. Literal reuse remains gated per [Linux licensing rules](https://docs.kernel.org/process/license-rules.html) and upstream registry: exact source revision/file, license, notices, userspace compatibility, approved distribution model and component-specific authorization. GPL-2.0-only kernel code is not generally cleared by syscall exception; no copy, license grant or new dependency in this PR. Kernel-grade is an engineering objective, not achieved certification. Second bounded PR in existing feature, no extra spend, destructive operations or publication; candidate CI pending, local execution NOT RUN. Reject on any extra callback/attempt, lost errno, descriptor imbalance or fixture mismatch; rollback by revert. No performance claim or arbitrary asynchronous signal proof. Close early after scoped acceptance.

**SCANNER-METADATA-EINTR-01 (2026-11-30):** #397 README modernization merged at `1b60ac53d9b70206f8c29dfe480bb0b54fcbfb86`, exact head `92d307ba2eeb48223e29cb3e675d1956990fc354` 13/13 required jobs PASS; integrated push not fully verified at observation. Select distinct scanner read-only metadata interruption boundary: existing fstatat failure EINTR previously skipped an entry and marked scan incomplete. Hypothesis: at most three total attempts per entry, checking cooperative cancellation before each attempt; retry only EINTR, preserve existing ENOENT/ordinary error/resource exhaustion policy, abort on cancellation with first-error retention. No retries for close, callback, openat, fstat or readdir; no infinite retry or new syscall. Test-only repeated metadata fault injection covers one/two transient interruptions, exact complete two-file identity, three persistent interruptions with one remaining entry visited, attempt counts, descriptor balance and fixture preservation. Existing error regressions retained. Cancellation during retry not independently injected yet; no broad cancellation, signal storm, throughput or production reliability claim. Independently authored POSIX defensive implementation; no external source import, dependencies, release/license changes or spend. Candidate CI pending, local execution NOT RUN; revert bounded patch on regression. Keep distribution hold, preview-only refusal and existing budgets; use new feature ceiling 5 and close early after acceptance. Review L1–L7, CISSP/Linux/SRE, CCIE where relevant, CA/MBA and management; no networking or financial change.

**HASHMAP-ENTRY-BOUNDARY-01 acceptance follow-up (2026-11-30):** #395 merged at `ca28e24e9bac591b74f40e2c58a8700237f166ef`, corrected exact head `e7acc04f462b765a450db15bbaefebbd903eda17` 13/13 required jobs PASS; integrated push 13/13 PASS, head-to-merge comparison zero changed paths. [C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46364700346/job/141667567454) explicitly passed hashmap_unit and static_classifier_dependency_boundary. [Ubuntu container job](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46364700414/job/141667571088) also passed both archive members and two negative dependency controls (unapproved classifier dependency and reverse hashmap dependency). The narrow libc memchr allowance resolved the Release failure without disabling the gate. Remaining scoped oracle: one-slot fixture does not exercise a malformed occupied slot preceding a valid colliding entry. Add independent in-memory regression using four slots, colliding keys .d/.h wrapping from slot 3 to slot 0, unrelated .b at slot 1; all four malformed occupied-slot scenarios must reject downstream lookup/update and insertion of colliding .l, preserve bytes/size and allow unrelated lookup. Restore fixture, verify update and fill to capacity. Negative used flag covered in addition to earlier positive invalid flag. No production source or dependency change, no hash/layout change, no full-map validation claim or measured speed improvement. Second PR within same feature budget; no reopening exhausted features. Candidate CI pending; local execution NOT RUN. Preserve separate distribution hold, preview-only refusal, licensing and publication gates, no imports or authorized spend. Revert test/docs on regression; close early after scoped acceptance.

**PR #395 CI correction (2026-11-30):** Original head `09147c6483b87c25a477c7b3a3458ceac46dbfeb`: C11/C17/C23 Release failed `static_classifier_dependency_boundary`; all three Debug jobs and feature contract passed; Docker workflow passed, Ubuntu/Makefile not complete at observation. [C17 Release log](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46364306425/job/141666320606) shows unexpected archive dependency `memchr` in hashmap.c.o, introduced by bounded NUL checks. This is a real dependency-contract mismatch missed during initial patch review, not a compiler error or hash map unit-test failure. Update only the member-specific libc allowlist in scripts/tests/check_static_classifier_dependencies.sh to accept memchr for hashmap.c.o, preserving exact symbol matching, classifier dependency direction, and unapproved/reverse-dependency negative controls. No third-party library or ABI shape change; memchr is existing libc. No gate disabled or bypassed; rerun all required/applicable checks on corrected exact head. Same PR #395 and HASHMAP-ENTRY-BOUNDARY-01 1/5 budget. Candidate verification pending, local tests NOT RUN; no performance claim. Distribution hold, preview-only refusal and zero authorized spend unchanged.

**Engineering handoff — mutex queue closed; hash map slot safety selected (2026-11-30):** #394 merged at `15c2a7631c1fd5c082deeebcf611d80ec2a9d871`, exact head `52516af788a95256da6a2f631f4c925c730956cc` 13/13 returned baseline jobs PASS, head-to-merge zero changed paths. [C17 Release log](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46363414405/job/141663474757) shows mutex_queue_boundary PASS and CTest reports 100% of 117 non-disabled registered tests; no credit for skips or disabled tests. Integrated push not fully verified at observation. MUTEX-QUEUE-BOUNDARY-01 scoped DONE 2/5: actual error-checking mutex EDEADLK, retained ownership, unchanged rejected transfer and unique FIFO oracle pass; no claim of mutex-specific TSan, arbitrary concurrency or corruption recovery. New independent HASHMAP-ENTRY-BOUNDARY-01 addresses occupied-slot contents rather than prior completed map-header/capacity/overlap features: require used==1, nonempty key and NUL within each fixed-size key/value field before comparing or returning that occupied slot. Reject malformed encountered slot without mutation; no full map validation, arbitrary-pointer or concurrent mutation guarantee. Retain hash, layout, valid full-capacity updates, empty values and borrowed-value behavior. Four malformed slot regression cases, lookup/update/miss rejection, byte preservation and valid recovery. Linux-style bounded field checking, independent C implementation, no source import/dependency/ABI shape change. Candidate CI pending, no speed claim, no local acceptance yet. Rollback by ordinary revert. Preserve distribution hold, preview-only refusal, no license/publication/spend, five-PR ceilings and existing closed budgets. No networking, release, Docker or finance changes needed for this scoped patch.

**MUTEX-QUEUE-BOUNDARY-01 acceptance follow-up (2026-11-30):** #393 merged at `24b6a559305f9e4855c3595fd8ad92f68c609a2e`, exact head `048cc812478b3ad3a9a8bf84ef59459f7aee1a54` 14/14 returned jobs PASS (13 baseline plus FCJ4 TSan, not mutex-queue TSan); head-to-merge zero changed paths. [C17 Release log](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46362865277/job/141661752095) explicitly shows mutex_queue_boundary PASS. Integrated push CI in progress at initial observation. Missing acceptance: previous regression never exercised actual failed lock acquisition and repeated path names did not distinguish individual FIFO identities. Extend same existing test with POSIX non-robust PTHREAD_MUTEX_ERRORCHECK: observed EDEADLK expected for same-thread acquisition, failed enqueue/dequeue must leave caller's original lock owned, ring state and rejected output unchanged, original event delivered and subsequent normal reuse succeeds; full FIFO now uses individually named synthetic events. No undefined uninitialized-mutex tests, no robust-mutex support or concurrency/performance claims. This is the second attempt within the same existing feature, no new feature/budget reset, no production source change or external imports. Candidate CI pending; local execution NOT RUN. Preserve distribution hold, preview-only refusal, no license, publication, permissions or spend changes; close early after bounded acceptance. Rollback by reverting test/docs patch.

**Owner-approved separate engineering/distribution tracks (2026-11-30):** Owner replied 'Go ahead' to the explicit recommendation to amend the governance-only hold to allow separately scoped engineering while retaining distribution restrictions. This current amendment supersedes older statements forbidding all implementation during OWNER-DECISION-01; it does not waive RIGHTS-03/05/06, license, trust, independent acceptance (DEFERRED/NOT_RUN), destructive-operation, registry, SDK production/FFI-specific approval or publication gates. Single live selector remains required; distribution hold is recorded as BLOCKED while bounded engineering is active. No external source import, new dependencies, spending, destructive activation, public binary upload or release/tag/license changes. Preserve five-PR ceiling and all existing budgets, 13 required checks and applicable conditional checks, mandatory documentation and measured evidence. First distinct feature MUTEX-QUEUE-BOUNDARY-01: existing mutex EventQueue (not active SPSC LFQueue) dereferences null inputs and uses unvalidated ring indices. Hypothesis: validate null arguments before locking, reject failed acquisition, inspect indices under initialized non-robust mutex before arithmetic/indexing; preserve 1/0 transfer contract, rejected dequeue output and ring indices, capacity and FIFO behavior. No promise to recover corrupted/uninitialized mutexes, arbitrary pointers, robust mutexes, or concurrent lifetime violations; no production worker replacement or measured speed claim. Independently authored POSIX defensive design, no imported kernel code. New CTest mutex_queue_boundary checks null/invalid indices, unchanged rejection, full/empty and wraparound FIFO on in-memory events only; existing SPSC tests retained. Candidate CI pending; local test not yet run. Revert bounded patch if regression. No licensing clearance or product distribution; this is a new independently scoped engineering feature, not a renamed exhausted feature. Apply L1–L7, security/CISSP, Linux/SRE, CCIE where relevant, CA/MBA and management review; no network/finance change or cost authorization.

**Future adapter contract:** [Reuse policy](upstream/UPSTREAM_REUSE_POLICY.md) requires explicit allocation/free ownership, lifetimes, errno/cancellation, resource bounds, fallback, concurrency semantics and isolated fault tests. No production module replacement without measured or verified advantage.

---

# 1. Overview

This document defines a **production-grade, performance-oriented LLD** for a file cleaner system.

Key upgrades in this version:

* Explicit **DSA integration**
* **IO-bound optimization focus**
* **Queue-based event pipeline**
* **Cache-friendly structures**
* **Concurrency-ready design**

---

# 2. Design Principles (Critical)

1. **IO-bound optimization over CPU tricks**
2. **Minimize syscalls**
3. **Avoid unnecessary memory allocations**
4. **Use cache-friendly data structures**
5. **Design for extension without modification**

---

# 3. Architecture at LLD Level

```text
[Producers]
   ├── Scanner (DFS)
   └── Watcher (inotify)

        ↓

   [Event Queue]  ← (DSA Core)

        ↓

   [Processing Pipeline]
   ├── Classifier
   ├── Resolver
   ├── Mover

        ↓

   [Observers / Logger]
```

---

# 4. Core Data Structures (DSA Focus)

---

## 4.1 File System Traversal → Graph

### Choice:

* **Iterative DFS (stack-based)**
* BFS can be added later behind configuration if directory-depth behavior requires it

### Why:

* Avoid recursion stack overflow
* Better control over memory
* Predictable memory growth under deep directory trees

```c
typedef struct {
    char* paths[MAX_STACK];
    int top;
} PathStack;
```

---

## 4.2 Event Queue → Circular Buffer (CRITICAL)

### Problem:

High-frequency file events (scanner + watcher)

### Solution:

**Bounded circular queue**

Initial implementation should use a mutex-protected queue for correctness. Lock-free SPSC queues are a future optimization and must only be used when the producer/consumer model is explicitly SPSC.

```c
#define QUEUE_SIZE 1024

typedef struct {
    FileEvent buffer[QUEUE_SIZE];
    int head;
    int tail;
} EventQueue;
```

### Properties:

* O(1) enqueue/dequeue
* Cache-friendly
* No malloc

---

## 4.3 Config Lookup → Hash Table

### Problem:

Extension lookup must be fast

### Solution:

Open-addressing hash map

```c
typedef struct {
    char* key;      // ".jpg"
    char* value;    // "Jpeg/"
} HashEntry;

typedef struct {
    HashEntry* entries;
    int size;
} HashMap;
```

### Complexity:

* Average: O(1)
* Worst: O(n) (rare with good hashing)

---

## 4.4 Rule Chain → Linked List

```c
typedef struct Rule {
    int (*match)(const char*);
    const char* target;
    struct Rule* next;
} Rule;
```

### Why:

* Dynamic extensibility
* Ordered evaluation

---

## 4.5 String Handling → Fixed Buffers

### Policy:

* Avoid dynamic allocation
* Use stack buffers

```c
char path[PATH_MAX];
char filename[256];
```

---

# 5. Core Patterns (Refined with DSA Awareness)

---

## 5.1 Strategy Pattern → Classification

* Uses hash map internally (DSA)
* Constant-time lookup

---

## 5.2 Factory Pattern → Strategy Creation

* Builds hash map once
* Avoids runtime branching

---

## 5.3 Singleton → Config

* Single hash map instance
* Read-only after initialization

---

## 5.4 Producer–Consumer Pattern (NEW CORE)

### Producers:

* Scanner (batch)
* Watcher (event)

### Consumer:

* Processing pipeline

---

## 5.5 Chain of Responsibility → Rule Matching

* Lightweight linked list traversal

---

## 5.6 Command Pattern → File Operations

* Encapsulates move/copy logic

---

## 5.7 Observer Pattern → Logging

* Non-blocking logging pipeline

---

# 6. Event Model (New Core Abstraction)

```c
typedef enum {
    FILE_CREATED,
    FILE_MODIFIED
} EventType;

typedef struct {
    char path[PATH_MAX];
    EventType type;
} FileEvent;
```

---

# 7. Scanner (DFS Optimized)

---

## Algorithm:

* Iterative DFS using stack
* Avoid repeated syscalls

```c
void scan_directory(const char* root) {
    push(root);

    while (!empty()) {
        char* path = pop();

        // readdir loop
        // enqueue FileEvent
    }
}
```

---

## Optimization:

* Reuse buffers
* Avoid stat() unless needed

---

# 8. Watcher (inotify Integration)

---

## Flow:

```text
inotify → read() → parse → enqueue
```

---

## Key Handling:

* Coalesce duplicate events
* Delay processing (debounce)

---

# 9. Classification (O(1) Lookup)

---

## Flow:

1. Extract extension
2. Hash lookup

```c
const char* folder = hashmap_get(ext);
```

---

## Optimization:

* Avoid repeated parsing
* Pre-normalize extensions

---

# 10. Collision Handling (Atomic + Efficient)

---

## Strategy:

* Atomic file creation (O_EXCL)
* Incremental probing

---

## Optimization:

* Avoid string realloc
* Precompute base length

---

# 11. File Movement (IO-Critical Path)

---

## Step 1: Try rename()

* Fast path (no data copy)

---

## Step 2: Handle EXDEV

* Buffered copy (8KB blocks)
* fsync()
* atomic rename

---

## Optimization:

* Use large buffers (reduce syscalls)
* Avoid small writes

---

# 12. Rollback Strategy (Crash-Safe)

---

## Temp File Pattern

```text
file.tmp → fsync → rename → final
```

---

## Guarantees:

* No partial file exposure
* Safe recovery

---

# 13. Concurrency Model (Future-Ready)

---

## Upgrade Path:

```text
[Producers] → [Queue] → [Worker Threads]
```

---

## DSA Considerations:

* Lock-free queue (future)
* False sharing avoidance
* Cache alignment

---

# 14. Memory Management

---

## Rules:

* No heap allocation in hot path
* Preallocate buffers
* Reuse structures

---

## Why:

* Predictable performance
* No fragmentation

---

# 15. IO Optimization (MOST IMPORTANT)

---

## Key Insights:

* Disk IO dominates cost
* Reduce syscalls
* Batch operations where possible

---

## Techniques:

* Buffered reads/writes
* Avoid unnecessary stat()
* Prefer rename over copy

---

# 16. Failure Handling

---

## Strategy:

* Fail fast
* Cleanup aggressively
* Log everything

## Error Contract:

Every module must return explicit status codes. No silent failure is allowed.

```c
typedef enum {
    FC_OK = 0,
    FC_ERR_INVALID_PATH,
    FC_ERR_PERMISSION,
    FC_ERR_QUEUE_FULL,
    FC_ERR_IO,
    FC_ERR_COLLISION_LIMIT,
    FC_ERR_UNSUPPORTED
} FcStatus;
```

### Rules:

* Preserve `errno` for filesystem failures
* Log source path, destination path, operation, and error
* Treat missing source file as a stale event, not a fatal system failure
* Treat destination collision as expected behavior
* Treat partial copy as a hard failure and cleanup temp files

---

# 17. File System Correctness Contract

---

This is the most important correctness section because the system moves user data.

## Guarantees:

* Source file is deleted only after destination is fully created
* Partial destination files are never exposed as final files
* Cross-filesystem moves use copy + fsync + rename
* Temporary files are cleaned after failure
* Destination collision resolution is atomic
* Crash recovery can identify incomplete operations

## Move Algorithm:

```text
1. Validate source path
2. Validate destination directory
3. Create destination placeholder with O_CREAT | O_EXCL
4. Try rename(src, final)
5. If EXDEV:
   a. copy src -> final.tmp
   b. fsync final.tmp
   c. rename final.tmp -> final
   d. fsync destination directory
   e. unlink source
6. Write operation result to journal
```

## Required `errno` Handling:

| Error | Behavior |
| ----- | -------- |
| `EXDEV` | Use copy + atomic rename |
| `EEXIST` | Generate new destination name |
| `ENOENT` | Stale event; skip safely |
| `EACCES` / `EPERM` | Log and skip |
| `ENOSPC` | Stop mover, preserve source |
| `EINTR` | Retry syscall when safe |
| `ENAMETOOLONG` | Log and skip |

## Startup Recovery:

At startup, scan for leftover temp files and journal entries marked `STARTED`.

Policy:

* If source still exists, delete incomplete temp destination
* If final destination exists and source exists, keep both and log conflict
* If final destination exists and source is gone, mark operation complete

---

# 18. Queue Contract

---

The queue is a correctness boundary, not only a DSA component.

## Initial Contract:

* Stage 1/2: mutex-protected bounded circular queue
* Future Stage 3/4: lock-free SPSC or sharded SPSC queues
* MPSC requires a different design; do not use SPSC atomics with multiple producers

## Required Semantics:

```c
int enqueue(EventQueue* q, const FileEvent* e);
int dequeue(EventQueue* q, FileEvent* out);
```

Return values:

* `1` = success
* `0` = queue empty/full
* `-1` = invalid state

## Queue Rules:

* Never overwrite unread events
* Always unlock mutex before return
* Define full condition as `next_tail == head`
* On overflow, apply configured backpressure policy
* Shutdown must wake blocked consumers

## Backpressure Policies:

| Policy | Behavior |
| ------ | -------- |
| `block` | Producer waits for capacity |
| `drop_duplicate` | Drop event if same path already pending |
| `rescan` | Mark root dirty and schedule full scan |
| `fail_fast` | Stop processing and return error |

Default policy should be `block` for scanner and `rescan` for watcher bursts.

---

# 19. Idempotency and Duplicate Events

---

Filesystem events are at-least-once, unordered, and sometimes stale.

## Idempotency Rules:

* Moving an already moved file must not crash the pipeline
* Missing source means event is stale
* Destination folders may already exist
* Repeated collision checks must remain atomic
* Duplicate events for the same path should be coalesced where possible

## Event Coalescing:

Use a small fixed-size hash/set or ring cache for recent paths.

```text
key = normalized_absolute_path
value = last_event_time + event_type
```

If the same path appears within debounce window, merge events.

---

# 20. Safety Policy

---

The cleaner must protect users from destructive mistakes.

## Default Restrictions:

* Refuse to run on `/`
* Refuse system directories like `/bin`, `/usr`, `/etc`, `/var`
* Refuse home directory root unless `--force`
* Skip symlinks by default
* Skip device files, sockets, FIFOs, and special files
* Do not follow hardlinks unless explicitly configured
* Do not move files that are still being written

## Write-Stability Check:

Before moving a file from watcher mode:

```text
stat file
wait debounce interval
stat file again
move only if size and mtime are stable
```

---

# 21. Recovery Journal / Move Ledger

---

Every mutating operation should be recorded.

## Journal Record:

```c
typedef enum {
    OP_STARTED,
    OP_COMPLETED,
    OP_FAILED
} OperationState;

typedef struct {
    char source[PATH_MAX];
    char destination[PATH_MAX];
    EventType event_type;
    OperationState state;
    int error_code;
    long timestamp_ns;
} MoveJournalRecord;
```

## Journal Uses:

* Crash recovery
* Undo support
* Debugging user reports
* Auditing data movement

Write the journal before mutating the filesystem and update it after completion.

---

# 22. Symlink Handling

---

## Policy:

* Skip (default)

---

## Reason:

* Prevent cycles
* Avoid graph complexity

---

# 23. Performance Characteristics

---

| Component | Complexity   |
| --------- | ------------ |
| Traversal | O(N)         |
| Lookup    | O(1)         |
| Queue ops | O(1)         |
| Move      | O(file size) |

---

# 24. Bottleneck Analysis

---

## Real Bottleneck:

* Disk IO

## Not Bottleneck:

* CPU
* Algorithm complexity (mostly)

---

# 25. Performance Budget

---

Performance claims should be measured, not guessed.

## Initial Targets:

| Metric | Target |
| ------ | ------ |
| Memory usage | O(queue size + config size) |
| Queue operation | O(1) |
| Classification | Average O(1) |
| Same-filesystem move | One `rename()` fast path |
| Cross-filesystem copy | Buffered sequential IO |
| Watcher latency | Configurable debounce window |

## Metrics to Capture:

* files processed per second
* bytes copied per second
* queue depth
* queue overflow count
* move failures by `errno`
* duplicate event count
* average processing latency

---

# 26. Future Optimizations

---

* Lock-free queue
* SIMD string parsing
* Zero-copy (sendfile)
* Parallel workers

---

# 27. Final Execution Flow

```text
Scanner/Watcher
    ↓
Event Queue (circular buffer)
    ↓
Classifier (hash map)
    ↓
Resolver (chain)
    ↓
Mover (rename/copy)
    ↓
Rollback/cleanup
    ↓
Observer (logging)
```

---

# 28. Summary

This design achieves:

* **DSA-driven efficiency**
* **Pattern-based extensibility**
* **IO-optimized execution**
* **Concurrency readiness**
* **Crash safety**

---

## Final Insight

> This system is not algorithm-heavy—it is **system-performance-heavy**.
> The real engineering lies in **minimizing IO cost, structuring data flow, and ensuring correctness under failure**.

---

**End of Document**
