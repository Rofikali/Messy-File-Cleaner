# Messy File Cleaner

**Hash-map scoped acceptance / CLASSIFIER-ROUTING-CONTRACT-01 candidate (2026-12-02):** [#440](https://github.com/Rofikali/Messy-File-Cleaner/pull/440) merged at `fa286b8f9177fb8a890967db31c845c7c8a08b40`, exact head `96a2eb0a9d60bf3e475979e34901f4e6cab2cb1c`, 13/13 required jobs PASS, identical merge tree, no review threads; [C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46824930986/job/143267564473) hashmap_unit and static dependency PASS. Integrated-main gate initially pending. Scoped hash-map DONE subject to integrated verification; no arbitrary-pointer safety or performance claim. Next objective: document existing classifier routing contract and test fallback pointer identity, empty mapped value, NULL fallback, rejected map metadata/malformed occupied value, update ownership, 12 protected-page valid strings plus page-length valid string and post-unmap result ownership. No changes to classifier implementation, hash/probe algorithm, API/ABI, workflows or dependencies. Retain legacy fallback for rejected lookup; distinct error-status API would require separate design/consumer compatibility evidence. Valid NUL-terminated strings only; not a path validator. Local full build NOT RUN, candidate CI pending. No release, spending, source import, scheduler or destructive activation. Ordinary scoped revert.

**HASHMAP-INPUT-BOUNDARY-01 — protected-page acceptance candidate (2026-12-02):** [#439](https://github.com/Rofikali/Messy-File-Cleaner/pull/439) merged at `94996f4bcf36b13bef7f02f89c4a13956aa75964`, corrected exact head `8174e6d2b6740eb62b4f8dfe9e7fe516234b200b`, 13/13 required jobs plus worker/watcher TSan PASS, identical merge tree, no review threads. [C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46823270128/job/143261965899) hash-map unit, four hash-map benchmark smokes, static dependency and shared ELF boundary PASS; integrated main 13/13 PASS. Next test-only candidate places exact-width nonterminated key/value arrays at separate Linux mmap PROT_NONE boundaries, protects readable input pages against mutation, verifies rejection and unchanged backing bytes, then max-valid, short, empty and existing-key updates. Unmap inputs and verify stored values remain independently owned. No change to production, ABI, dependencies, CI workflows, release, spending, scheduler or destructive activation. Guard-page execution not yet verified; no arbitrary-pointer safety, performance delta or independent-host claim. Local full build NOT RUN. Ordinary scoped revert.

**PR #439 optimized archive correction (2026-12-02):** Failed exact head `3e20c53a88f57e214d975c9e5705edc6f7847af9`: CMake C11/C17/C23 Release and Ubuntu Release tests failed only the static classifier dependency boundary in inspected GCC and Ubuntu C17 logs; Debug matrix, hashmap_unit and hash-map benchmark smokes PASS. [GCC](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46822825726/job/143260498059) and [Ubuntu](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46822825684/job/143260605098) report exact new undefined symbol `__stack_chk_fail` in `hashmap.c.o`, consistent with compiler stack protector for 16/64-byte insertion snapshots. Permit that exact compiler failure symbol only for the hash-map archive member, retain strict symbol/type validation, classifier edge, all other dependency restrictions, stack protection, production source and all CI gates. Not a new third-party dependency or export. No measured speed claim. Corrected CI pending; full local repository build NOT RUN.

**Watcher scoped acceptance / HASHMAP-INPUT-BOUNDARY-01 candidate (2026-12-02):** [#438](https://github.com/Rofikali/Messy-File-Cleaner/pull/438) merged at `29c8a1cf76eab2f570263d827a2205f295fd85b1`, exact head `d7a0cf9aa0ccf69e2d57a3a9f7d34c54891b9531`, 13/13 required jobs plus [watcher TSan](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46821809844/job/143257126152) PASS: four synthetic interruptions, two real no-consumer cancellations, two live resume/cancel cases with exact FIFO. Identical merge tree, no review threads; integrated main 13/13 PASS. Scoped watcher DONE; actual signal storm, independent host, whole-engine race freedom and latency unverified. Next native objective: bound hash-map key/value scanning to field widths, reject exact-width nonterminated input without mutation; snapshot both insertion sources before writes to support caller-owned aliases into unused destination fields. Existing update memmove, DJB2 probing, capacities, entry validation and caller synchronization unchanged. Four alias cases plus boundary/recovery regression; no claim that invalid pointers or undersized arrays are safe, no evidence of current production caller using such aliases, no performance claim. Candidate local build NOT RUN, exact-head CI pending. No dependency, import, CI weakening, release, spending, scheduler or destructive activation. Ordinary scoped revert.

**WATCHER-BACKOFF-CANCEL-01 — FIFO identity and focused concurrency candidate (2026-12-02):** [#437](https://github.com/Rofikali/Messy-File-Cleaner/pull/437) merged at `2042a2872fb3e9ff79f76ab195e299a19bb2bb40`, corrected head `65db797e997415c5e099c4952d4578b5f07bdabb`, 13/13 required jobs plus worker and FCJ4 TSan PASS; zero changed paths, no review threads. [PR C17 Release watcher_integration](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46820509547/job/143252754858) PASS; integrated main 13/13 plus benchmark PASS. Extend existing gated resume/cancel tests to capture actual preview diagnostics in anonymous tmpfile, restore stderr after joins, verify all 1023 fixture paths in FIFO order followed by exactly admitted paths, reject missing/extra records and check capture descriptor cleanup. Assertions before stderr restoration may report via captured stream on failure. Add focused no-fork --backpressure-only mode and isolated conditional watcher TSan workflow using existing checkout pin, 30-second execution and 10-minute job bounds, halt on error; register both direct build inputs in inventory. Preserve baseline gates; no production source, installed ABI, dependencies, source imports, release, spending, scheduler or destructive activation. Candidate local build NOT RUN; no actual signal storm, hard real-time, independent host or whole-engine race-freedom claim. Ordinary scoped revert.

**WATCHER-BACKOFF-CANCEL-01 — active consumer recovery candidate (2026-12-02):** [#436](https://github.com/Rofikali/Messy-File-Cleaner/pull/436) merged at `84330a024f228f96fe44972f190469344f521b68`, exact head `b950cfd3ddac3e07bd7d1e8c3b2719486cbd7ed5`, 13/13 required jobs PASS, zero changed paths, no review threads; integrated main 13/13 PASS; [C17 Release watcher integration](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46819209391/job/143248422327) PASS. Continue same objective: test_watcher target alone enables existing FC_TESTING worker gate; prefill 1023 ring entries, hold the actual consumer after one dequeue, admit a real first inotify event, observe a blocked second event, then either release consumer and admit pending plus later event, or stop watcher before releasing and draining admitted work. Exact aggregate counts and terminal ring indices, error-free joins, descriptor baseline and disposable file bytes/mode/identity required. No concurrent controller queue access, production source, installed ABI, CI workflow or dependency changes. Existing synthetic and real no-consumer cancellation tests retained. No per-path output-order proof, actual signal storm, hard real-time latency, local build or new candidate CI yet verified. Existing worker-specific TSan is not a watcher-specific sanitizer. No release, spend, source import, scheduler or destructive activation. Ordinary scoped revert.

**WATCHER-BACKOFF-CANCEL-01 — live saturation follow-up candidate (2026-12-02):** [#435](https://github.com/Rofikali/Messy-File-Cleaner/pull/435) merged at `c1d35762bf88eab986cdcabc534b60df8d64118c`, exact head `baf4ed06311d0e03e0ce848ee0368681e34f5299`, 13/13 required jobs PASS, zero changed paths head-to-merge, no review threads; [integrated C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46816104002/job/143237993809) watcher_integration PASS, integrated main 13/13 PASS (Ubuntu and Makefile also verified). Continue same objective with two real inotify/full-SPSC-ring cases, no consumer or active worker, real nanosleep and no injected error; observe actual backpressure then set stop_signal or clear running, verify exact error contract, join, descriptor baseline, no publication/notification/preview, exact FIFO and unchanged disposable file bytes/mode/identity. Reuse fixture fill/drain helpers; preserve synthetic EINTR coverage. No production or CI changes. Candidate not locally executed; actual signal storm, active-consumer recovery under saturation and hard real-time latency unverified. No release, imports, dependencies, spending, destructive activation or scheduler. Ordinary scoped revert.

**Worker ownership accepted / WATCHER-BACKOFF-CANCEL-01 candidate (2026-12-02):** [#434](https://github.com/Rofikali/Messy-File-Cleaner/pull/434) merged at `7e4d8aec7a2d2cbcc62d192401923beeb3052423`, exact head `5f57ffe355d8f8136ddf76f1292a9bf82fb64f8a`, 13/13 required checks plus [focused worker TSan](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46811413929/job/143222296994) PASS; integrated main 13/13 PASS, zero changed paths, no review threads. Worker ownership scoped DONE; actual pthread error and independent host remain unverified. Next: watcher full-queue backoff performs one sleep attempt per failed enqueue, returning to existing cancellation/capacity checks even after EINTR. Four exclusive synthetic interruption cases use a real full SPSC ring; verify stop and running paths, preserved prior error, exact FIFO and indices, wait counts, no enqueue/preview or following record. Normal real watcher lifecycle retained. No hard real-time or speed claim; actual signal storm and live saturated watcher acceptance not yet verified. No new dependencies, source imports, workflow changes, release, spend, scheduler or destructive activation. Local full build NOT RUN; candidate CI pending; ordinary scoped revert.

**WORKER-JOIN-OWNERSHIP-01 — focused concurrency acceptance candidate (2026-12-02):** [#432](https://github.com/Rofikali/Messy-File-Cleaner/pull/432) merged at `f933a7cc7cb70a2c64ce95f412cb320ed0d942fa`, corrected head `08803a67398308ecfd4ce781ae37c1d86a0bf684`, 13/13 required checks PASS on both exact head and integrated main, zero changed paths head-to-merge, no review threads. [Integrated C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46659696078/job/142685578182) worker_lifecycle and cli_terminal_join PASS, 123 registered, 116 passed, two skipped, five disabled. Maximum-progress policy integrated, duplicate #433 closed unmerged. Remaining scoped concurrency evidence: add a gated real in-flight worker scenario with synthetic pre-call join refusal, verify live context/descriptor retained, no preview before gate release, restart refused, controlled retry drains exactly one event and closes descriptor. Run this scenario in normal lifecycle suite and an explicit focused mode including existing two-position/partial-start ownership tests without fork. Add isolated Ubuntu 24.04 C17 Release ThreadSanitizer CI lane using existing pinned checkout, same lifecycle binary, 30-second execution/10-minute job limits, halt on first sanitizer error. Additive conditional check; all existing CI and protection contexts unchanged. No production source or installed artifact changes, no real invalid pthread_t use. Scope is caller-serialized worker ownership only, not general race freedom or independent human certification. Candidate test execution/local build NOT RUN; require exact-head required and conditional TSan evidence; diagnose environment or real failures without suppression. No new dependency, source import, release, spending, scheduler or destructive activation. Rollback ordinary revert.

**PR #432 correction (2026-12-01):** Prior exact head `176d6751b00d07dc57ad8a6e5e9dbc591fb43a17` failed `cli_terminal_join` due to malformed generated shell text ([C17 Release failure](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46657410820/job/142677486787), line 71). Reconstruct from verified #431 script, add one daemon-worker scenario with exact ordered markers from the real watcher join followed by simulated EINVAL, preserve prior cases/production symbol guard and fixture invariants. Overlapping PR #433 was opened during parallel session; retain its history without integrating a duplicate, use #432 as sole active integration candidate. No runtime or workflow changes. Candidate CI pending; full local build NOT RUN; no worker TSan or actual pthread-error evidence.

**Engineering workflow:** Manual owner-directed [maximum-progress development](docs/MAXIMUM_PROGRESS_MANUAL_ENGINEERING.md) with evidence-based completion, coherent PRs and independent safety/release gates. Native Linux C scope remains unchanged.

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

**Release status (observed 30 November 2026):** [v0.1.0-alpha.1](https://github.com/Rofikali/Messy-File-Cleaner/releases/tag/v0.1.0-alpha.1) is an experimental source-only prerelease, not a production binary or license clearance. Main has advanced; the existing tag is intentionally preserved. The next possible version is v0.1.0-alpha.2, not yet tagged or approved. Destructive operations remain disabled; new distribution remains blocked. See [release lifecycle and roadmap](docs/RELEASE_PACKAGING_DISTRIBUTION_ROADMAP.md#controlling-release-and-tag-lifecycle-policy--30-november-2026).

**PR #415 second CI recovery (2026-11-30):** Exact head `d82b31b738171dea8b9456b6a485e7e7ef811835` 12/13 jobs PASS, production [Docker smoke](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46424067501/job/141866393106) passed with regional mirror. Remaining [Ubuntu development image](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46424067522/job/141866540399) failed on clang-tidy-18 package HTTP 503 after successful mirror configuration; APT exit 100, no compiler defect demonstrated. Development image previously single update/install chain. Apply existing production authenticated refresh and download-only retry structure to development image with identical existing package list, three attempts each, fail closed on exhausted download or refresh, offline install exactly once, no retry after dpkg failure. Extend disposable shell oracle to both actual RUN bodies, exact package vectors, 20 scenarios, preserve mirror controls. Retain production image and mirror selection unchanged, no new package, source, publication or paid service. Local real container build NOT RUN; retry effectiveness pending exact-head CI. Continue same #415, no skipped checks, manual-only engineering.

**PR #415 CI recovery (2026-11-30):** Docker workflow 46421756964 first job 141858417796 and targeted retry 141860587240 failed on default Ubuntu archive/security HTTP connection timeouts, before compilation; eleven required jobs PASS, Ubuntu image job initially pending. [Failed retry](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46421756964/job/141860587240); [hosted C17 job](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46421757310/job/141858571660) successfully fetched signed noble/noble-updates/noble-backports/noble-security via us-east-1.ec2.archive.ubuntu.com. Hypothesis: same regional endpoint is reachable from CI container builds. Allow only fixed opt-in CI argument FC_CI_REGIONAL_APT=1; default 0 unchanged, unknown argument/layout fails, preserve suites/components/keyring/authentication, no arbitrary mirror input or insecure APT flag. Both image definitions and CI call sites, GHCR no-push contract oracle and disposable source rewrite fixture updated. No dependency or runtime release policy change; no source import or paid service. Reuse #415, same objective; exact new head CI required. Local real image build NOT RUN; regional reachability from containers not yet proven. Roll back alternate endpoint if it fails. Manual-only execution remains binding; no scheduler restart.

**A native C, Linux-first file organization engine — currently a read-only developer preview.**

[![CMake](https://github.com/Rofikali/Messy-File-Cleaner/actions/workflows/cmake-single-platform.yml/badge.svg?branch=main)](https://github.com/Rofikali/Messy-File-Cleaner/actions/workflows/cmake-single-platform.yml)
[![Ubuntu 24.04](https://github.com/Rofikali/Messy-File-Cleaner/actions/workflows/ubuntu-24.04-validation.yml/badge.svg?branch=main)](https://github.com/Rofikali/Messy-File-Cleaner/actions/workflows/ubuntu-24.04-validation.yml)
[![Docker](https://github.com/Rofikali/Messy-File-Cleaner/actions/workflows/docker-build.yml/badge.svg?branch=main)](https://github.com/Rofikali/Messy-File-Cleaner/actions/workflows/docker-build.yml)
[![Makefile](https://github.com/Rofikali/Messy-File-Cleaner/actions/workflows/makefile-validation.yml/badge.svg?branch=main)](https://github.com/Rofikali/Messy-File-Cleaner/actions/workflows/makefile-validation.yml)

[Quick start](#quick-start) · [Architecture](#architecture) · [Safety](#security-and-data-preservation) · [Roadmap](#engineering-and-product-roadmap) · [Documentation](#documentation)

> **Safety and distribution status:** Experimental source-only preview. The executable refuses destructive operation requests, including requests with `--force` but without `--dry-run`. Use disposable fixtures, not important files. The existing [v0.1.0-alpha.1 pre-release](https://github.com/Rofikali/Messy-File-Cleaner/releases/tag/v0.1.0-alpha.1) has zero uploaded binary assets as of 30 November 2026. License, independent acceptance and authenticated distribution remain gated. A public repository is not an open-source license grant.

## What it does

Messy File Cleaner is designed to reduce the manual work of inspecting and organizing local directories. The current executable discovers regular files, classifies extensions using configurable rules and reports proposed organization through a bounded worker pipeline. It **does not move or delete user files** in its current preview mode.

| Available in source now | Research, restricted or future |
| --- | --- |
| Batch directory scanning and classification | Real moves, source retirement and production recovery: disabled |
| Dry-run watcher and worker pipeline | Journal FCJ3/FCJ4: isolated diagnostic/test research |
| Config validation, bounded queues and defensive error handling | Private static/shared classifier references: not an installable SDK |
| Aggregate JSON dry-run summary | Rust: isolated test support; no production FFI |
| C11/C17/C23 compatibility CI, Ubuntu and Docker validation | Native binary release, DEB/APT, GHCR: gated |
| Local disposable-fixture tests and benchmark tools | Enterprise features, paid services and public SDK: proposals |

The intended users are Linux developers and operators evaluating file-organization workflows. Suitability for production workloads, actual customer demand and business results are not established.

## Quick start

### Requirements

- Ubuntu 24.04 LTS is the canonical validation environment; native preview evidence is limited to Linux amd64.
- GCC or Clang supporting the selected C standard, CMake 3.21+, Git, POSIX threads and ordinary Linux development tools.
- Python 3 for selected test and benchmark helpers; not part of the production executable. Ninja is needed for the Makefile wrapper; Rust tooling is only needed for the separate Rust test-support checks.

### Build and test

From an authorized source checkout, run as a non-root user from the repository root:

```sh
cmake -S . -B build/readme-preview -DCMAKE_BUILD_TYPE=Release \
  -DBUILD_TESTING=ON -DFC_C_STANDARD=17
cmake --build build/readme-preview --parallel 2
ctest --test-dir build/readme-preview --output-on-failure
```

### Preview with disposable files

```sh
demo=$(mktemp -d)
mkdir "$demo/input" "$demo/output"
printf 'synthetic example\n' > "$demo/input/example.jpg"
printf 'synthetic example\n' > "$demo/input/example.html"
repo=$PWD
(
  cd "$demo/output" || exit 1
  "$repo/build/readme-preview/file-cleaner" \
    --root "$demo/input" --config "$repo/configs/default.conf" \
    --dry-run --once --report-json
)
```

Inspect the diagnostics and JSON summary. This example creates synthetic files only; it does not install the application or request real moves. Keep the temporary directory for inspection and remove only that directory when no longer needed.

| Option | Purpose |
| --- | --- |
| `--root PATH` (or positional root) | Select a directory |
| `--config FILE` | Select the rules file; default `configs/default.conf` |
| `--dry-run` | Required preview mode |
| `--once` / `--watch` | Batch or watcher mode |
| `--workers N` | Override worker count |
| `--report-json` | Aggregate batch preview record; not a per-file plan |
| `--help` | Show usage |

The JSON record includes schema version, completeness and event/preview/failure counts. It does not contain filenames; ordinary diagnostic output may contain paths. Do not parse all stdout as JSON. No real execution or recovery command is supported by this preview.

Example configuration from [configs/default.conf](configs/default.conf):

```ini
mode=batch
worker_threads=2
batch_size=64
idle_sleep_ms=1
ext.jpg=Jpeg/
ext.jpeg=Jpeg/
ext.png=Png/
ext.html=Html/
```

Docker is a local development option: [Compose configuration](compose.yaml) and [Docker runbook](docs/docker/DOCKER-RUNBOOK.md). The default service runs non-root, mounts input read-only, drops capabilities, disables networking and has resource limits. Use disposable directories and do not use execution overlays to attempt destructive work.

## Architecture

A modular C17 monolith with narrow module contracts, not a distributed service.

```mermaid
flowchart LR
  A[CLI and configuration] --> B[Root validation]
  B --> C[Scanner or watcher]
  C --> D[Bounded SPSC queues]
  D --> E[Worker pool]
  E --> F[Classifier and hash map]
  F --> G[Preview diagnostics and counters]
```

| Layer | Design |
| --- | --- |
| CLI/config | Explicit parsing, validated roots and routing rules |
| Discovery | POSIX directory traversal, Linux watcher and cancellation |
| Dispatch | Bounded SPSC topology, worker notifications and lifecycle |
| Classification | Fixed-capacity extension map and explicit ownership |
| Preview | Proposed destinations and aggregate diagnostics |
| Test/reference | Mutex queue, fault injection, journal/recovery and library experiments |

The ten production translation units are explicitly listed in [CMakeLists.txt](CMakeLists.txt); the historical mover and writable journal are excluded from the preview executable. The mutex queue remains compiled but is not a replacement for the existing SPSC worker queue. See [HLD](docs/HLD.md), [LLD](docs/LLD.md), and [C API/ABI/FFI roadmap](docs/architecture/C-API-ABI-FFI-ROADMAP.md).

## Security and data preservation

Data integrity takes precedence over throughput or release speed.

- Refuse non-preview operations before configuration or path access. Never use force as a substitute for an accepted safety model.
- Treat filenames, paths, configuration and events as untrusted; preserve ownership, resource limits and fail-closed behavior.
- Validate memory bounds and queue state; test error paths, cancellation and preservation with disposable fixtures.
- FS-01B source-retirement and same-UID interference remain unresolved for destructive operation. Historical journal tests and process-exit replay do not prove power-loss recovery.
- Keep private paths, raw profiling captures, credentials and customer data out of public evidence. No remote service is required by the current CLI.
- Preserve least privilege, isolated tests, approved dependency boundaries and artifact provenance.

See [threat model](docs/security/THREAT_MODEL.md), [FS-01B safety acceptance](docs/quality/FS_01B_FIX_SECURITY_ACCEPTANCE_PLAN.md), and [profiling evidence policy](docs/performance/PROFILE_ARTIFACT_RETENTION_AND_PROVENANCE.md). Report vulnerabilities privately through an appropriate owner-approved channel; no verified support SLA is promised.

## Engineering quality and performance

| Validation | Scope |
| --- | --- |
| CMake | C11/C17/C23, Debug and Release; feature-delivery contract |
| Debug | Configured ASan/UBSan; additional scoped sanitizer workflows where applicable |
| Release | Portable optimized build, stack protection, FORTIFY, RELRO/NOW |
| Ubuntu / Docker / Makefile | Build, test, runtime and developer workflow contracts |
| Evidence | Exact Git revision, CI logs, scoped regressions, skips and known gaps |

**Dated checkpoint — 30 November 2026:** [PR #418](https://github.com/Rofikali/Messy-File-Cleaner/pull/418) merged at `cd5a7920498544b55a66ae9a4241fc6d42742d33`. All 13 returned PR-head jobs passed. C17 Release registered 122 tests: 115 passed, two capability skips, five disabled historical destructive tests. The scanner security and hash map regressions and all required CI jobs passed. Separate integrated-main checks were not fully verified at this observation. Live badges and [Actions](https://github.com/Rofikali/Messy-File-Cleaner/actions) show workflow status, not independent security or release certification.

Recent merged improvements include mutex queue argument/index validation, real lock-failure and FIFO acceptance, bounded hash map entry validation, narrow libc dependency approval with rejection controls, and malformed collision-chain regressions. Bounded scanner entry-metadata EINTR retries and cancellation regression are merged. Repeated active directory device/inode identity rejection and root/deep non-root simulated alias regressions are merged and scoped acceptance passed. This is not a mount-isolation guarantee. Defensive SPSC ring index validation and exact concurrent payload regressions merged; valid memory-ordering protocol unchanged. Bounded watcher read retries and real lifecycle acceptance with synthetic interruptions merged. Scanner allocation preflight and real multi-growth failure/recovery acceptance merged. Bounded opened-child identity fstat retries and six cooperative cancellation boundary regressions merged. Root identity acquisition bounded retry and cancellation tests merged after identical-tree CI recovery. Bounded worker eventfd write retries and live worker notification/shutdown recovery acceptance merged. Evidence-based completion and manual-only engineering governance merged; bounded worker poll/read interruption and live acceptance merged; shared checked multiplication merged; checked addition and lexical path sizing is the current resource-management candidate. Kernel-grade reliability is a design objective, not a certification: independently implement kernel-inspired techniques and require measured acceptance; literal source reuse needs component-specific license/provenance clearance. See [live work board](next.md) for current evidence and the [eight-subsystem kernel-grade roadmap](docs/architecture/LINUX_INSPIRED_LIBRARY_ARCHITECTURE.md#eight-subsystem-kernel-grade-delivery-roadmap) for owner-directed future subsystem work and gated literal source reuse. The [long-term target architecture](docs/architecture/LINUX_INSPIRED_LIBRARY_ARCHITECTURE.md#long-term-target-architecture) describes the reusable C engine and separately gated .a/.so/Rust FFI interfaces.

Use `make test`, `make validate`, `make self-check` and the [benchmark runbook](docs/performance/CLI-BENCHMARK-RUNBOOK.md). Measure representative workloads, CPU time, RSS, throughput, storage/filesystem, cache state, compiler and variance. No unmeasured speedup, real-move benchmark or nanosecond-scale filesystem claim. Linux-inspired research uses documented interfaces, independent implementations, negative controls and portable fallbacks; source reuse requires provenance and permission. See [upstream reuse policy](docs/upstream/UPSTREAM_REUSE_POLICY.md).

## Engineering and product roadmap

Engineering may proceed in separately scoped features while distribution remains gated.

| Track | Direction |
| --- | --- |
| Current engineering | Defensive C, memory/resource management, scanner and concurrency correctness |
| Performance | Repeatable measurements, cache locality and justified Linux-native improvements |
| Internal API/ABI | Ownership, lifetime, compatibility and test isolation |
| Distribution | Rights, exact notices, authenticated artifact and separate acceptance before native publication |
| Packaging | DEB/APT and GHCR after their independent gates |
| Developer ecosystem | Rights-cleared C SDK and compatible Rust FFI after consumer/ABI approval |
| Commercial | Free-of-charge preview CLI, Apache-2.0 SDK candidate, paid support/integrations and independently developed premium products |

The commercial model is an intended direction for legal review, **not a license, price, revenue forecast or product launch**. No additional expenditure is authorized; actual development time, CI usage, maintenance, support and potential liability still have costs. Validate customer need, support capacity and adoption before making commercial commitments.

[Development roadmap](docs/GATED_PRODUCT_DEVELOPMENT_ROADMAP.md) · [Product strategy](docs/PRODUCT_AND_BUSINESS_STRATEGY.md) · [Licensing direction](docs/OWNER_COMMERCIAL_AND_LICENSE_DIRECTION.md)

## Engineering governance

Changes are reviewed proportionately using seven engineering levels and cross-functional perspectives, not a claim of seven independent engineers or professional certifications.

| Review lens | Focus |
| --- | --- |
| L1–L2 | Reproduction, correctness, tests and cleanup |
| L3–L4 | Failure behavior, concurrency, module contracts and design |
| L5–L7 | Compatibility, architecture, evidence, tradeoffs and rollback |
| Security / CISSP | Threat model, least privilege, provenance and data protection |
| Linux / SRE | POSIX semantics, platform capabilities, build and operational reliability |
| CCIE | Network isolation and future distribution trust; no unnecessary network service |
| CA / CFO | Cost, cash exposure, support and liability |
| MBA / management | Customer value, priority, acceptance criteria and accountable delivery |

Manual owner-directed engineering only. One stable active feature ID, no numerical PR ceiling; continue until evidence-based acceptance, not a PR count. [Completion policy](docs/FEATURE_DELIVERY_AND_ACCEPTANCE_POLICY.md). Fix failures in the same PR; never bypass required checks. Reconcile actual GitHub state before choosing work. Maintain the four root documents and affected scoped docs in the same PR. Engineering is manual-only: the owner retired the hourly autopilot. Explicit owner requests authorize engineering sessions; GitHub CI continues normally. No unattended engineering or automatic follow-up.

[Operating model](docs/ENGINEERING_OPERATING_MODEL.md) · [Feature policy](docs/FEATURE_DELIVERY_AND_ACCEPTANCE_POLICY.md) · [Agent instructions](AGENTS.md) · [Operational skills](skills.md)

## Documentation

| Need | Authoritative location |
| --- | --- |
| Current work and PR budgets | [next.md](next.md), [feature ledger](docs/feature-budget.json) |
| Architecture and technical contracts | [HLD](docs/HLD.md), [LLD](docs/LLD.md), [docs index](docs/README.md) |
| Testing and operations | [CI/Makefile](docs/CI_CD_AND_MAKEFILE_OPERATIONS.md), [Docker](docs/docker/DOCKER-RUNBOOK.md) |
| Product, release and rights gates | [Roadmap](docs/GATED_PRODUCT_DEVELOPMENT_ROADMAP.md), [release dossier](docs/quality/RELEASE_OWNER_DECISION_DOSSIER.md), [rights register](docs/upstream/OWNER_RIGHTS_DECISION_REGISTER.md) |
| Historical evidence | [next-history.md](next-history.md), [README before modernization](https://github.com/Rofikali/Messy-File-Cleaner/blob/a4d3c4c7328084ae6f4caed87c01bcc7520a3ace/README.md) |

Keep this README concise and user-facing; replace stale claims instead of appending chronological checkpoint blocks. Put exact PR/CI history in the live board, historical register or scoped evidence documents, and link them here. Preserve the historical revision above for auditability.

## Contributing and license

Before proposing a change, read [AGENTS.md](AGENTS.md), [skills.md](skills.md), the [feature policy](docs/FEATURE_DELIVERY_AND_ACCEPTANCE_POLICY.md) and relevant technical/security documents. Use disposable fixtures, describe the hypothesis and acceptance criteria, and preserve existing release restrictions.

No project-wide redistribution license is selected or granted by this README. Do not assume that public visibility, an AI-generated implementation, or a passing CI check grants copyright rights. The public source-only pre-release exists; native distribution, actual license selection and production SDK remain subject to the [rights and release gates](docs/upstream/OWNER_RIGHTS_DECISION_REGISTER.md).
