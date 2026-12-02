# Source Quality Baseline

**2026-12-02 — scanner test lifetime acceptance and final entry metadata cancellation candidate:** [#457](https://github.com/Rofikali/Messy-File-Cleaner/pull/457) merged at `aba0b1f35a070aba62a225cce9df28630e6411cc`, exact head `a5c140d6c2798eb70edfd3e3fd8610d02ada6ac5`, 13/13 required plus three TSan PASS, identical merge tree, no review threads. [C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46883542544/job/143468606732) zero warning lines; shallow and depth-20 CLOEXEC tests and paired smoke PASS. Accept SCANNER-TEST-PATH-LIFETIME-01 scoped warning correction; no universal warning-free claim, integrated-main workflow evidence unavailable. Start SCANNER-ENTRY-CANCEL-FINAL-EINTR-01: entry fstatat retry checks cancellation before each of three attempts but not after final EINTR; root and opened-directory fstat already check final exhaustion. Reuse that bounded policy: return ECANCELED when stop is observed after third EINTR, otherwise retain EINTR, no extra filesystem attempt or new retry; earlier traversal errors still take precedence. Extend deterministic real scanner fixture from cancellation on attempts 1/2 to 1/2/3, exact attempts, no callbacks, fd restoration, file preservation and recovery; retain uncancelled exhaustion and continuation test. No claim of wall-clock deadline, actual signal storm, ABI or throughput change. Candidate local full build NOT RUN; exact-head CI pending. Large paired measurement remains optional manual owner evidence, no automatic dispatch. No dependency, spending, source import, scheduler, release or destructive activation. Scoped revert if tests regress.

**2026-12-02 — paired benchmark acceptance and scanner test lifetime candidate:** [#456](https://github.com/Rofikali/Messy-File-Cleaner/pull/456) merged at `0978cacbbf785dcafcd16341976fdd2028d4ea38`, exact head `faa20bd42c39e409f9639726967955244b9024f6`, 13/13 required plus three TSan PASS, identical merge tree, no review threads. [C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46880795019/job/143458978077) cli_preview_pairs_smoke and linux_scanner_cloexec PASS. Accept LOGGER-PAIRED-MEASUREMENT-01 for scoped harness implementation only; large matched measurements remain NOT MEASURED, optional manual evidence, no speedup claim or automatic dispatch. Separate integrated-main workflows not independently verified. Start SCANNER-TEST-PATH-LIFETIME-01: previously reported GCC -Wdangling-pointer in scanner CLOEXEC test stores local fixture path globally; no failure observed. Replace both expected path and identity path pointer arrays with bounded owned buffers, refuse empty/oversized paths without changing destination, clear on both cleanup exits, preserve real scanner/inode/exec/cancel/recovery assertions. Test exact 255-byte fit, source mutation independence and transactional oversized/empty refusal. GCC >=12 only, target-scoped -Werror=dangling-pointer; no warning suppression or production scanner change. Local full build NOT RUN; candidate CI pending; verify exact-head C17 Release diagnostic and existing test assertions before acceptance. No new dependency, ABI, source import, spending, scheduler, release or destructive activation. Ordinary scoped revert on regression.

**2026-12-02 — quiet preview acceptance and matched diagnostic measurement candidate:** [#455](https://github.com/Rofikali/Messy-File-Cleaner/pull/455) merged at `c11d47631351d5e2ea48547cca0d113454596ede`, exact head `e506cf4527f7082680eed5ed83df0550dfe21326`, 13/13 required plus worker/watcher TSan PASS, identical merge tree, no review threads; FCJ4 TSan not triggered by this change; separate integrated-main workflows unavailable. [C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46862987911/job/143396868852) cli_terminal_join, generated_tree_preview, cli_benchmark_smoke and report unit PASS. Accept scoped quiet-mode implementation, not a measured speedup. Same Release log reports a separate `-Wdangling-pointer` diagnostic in tests/integration/test_linux_scanner_cloexec.c:201 (`expected_path = file`), a borrowed local address stored globally; review and clear/own callback path state in a separate bounded lifetime fix, no universal warning-free claim. Start LOGGER-PAIRED-MEASUREMENT-01: hypothesis normal/quiet output policy affects CPU and elapsed time. Reuse existing benchmark fixture, report validation, fingerprint and exclusive evidence helpers; one disposable fixture, normal/quiet warmups, alternating AB/BA measured pairs, identical binary/config/worker count and stderr discarded both modes. Retain raw per-child wait4 user/system CPU, peak RSS and monotonic elapsed, calculate paired ratios/deltas and actual paired total CPU (not sums of separate medians); fixture/fingerprint/workspace checks outside timed interval. No route oracle in quiet mode, retain existing verbose tests; no cold-cache or causal syscall breakdown, no performance threshold. 30-file two-pair smoke with synthetic summary oracle, no-clobber and zero-exit false-success refusal; opt-in 100k after capacity review, no automatic large workload/dispatch. Existing Python measurement tools only; production remains C, no new dependency, ABI change, spending, scheduler, release or destructive activation. Candidate local full build NOT RUN; CI pending; large paired result NOT MEASURED. Revert if evidence acceptance or existing tests regress.

**2026-12-02 — scoped warning acceptance:** [#453](https://github.com/Rofikali/Messy-File-Cleaner/pull/453) exact head `eacbb01388eb6e35841c35708111c98f62779d1b` passed 13/13 required and three conditional TSan jobs; identical merged tree `c2f3f3de54f4cdb6eb40a51703eaa4422f478f7e`, no review threads. [C17 Debug log](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46857111405/job/143376414234) contains zero `warning:` lines and all four affected tests passed. This accepts six diagnosed instances only, not universal warning freedom. Separate integrated-main workflows unavailable. Next benchmark candidate requires exact completed preview counts and per-child fixture integrity; no production changes. Candidate CI/local full build NOT RUN.

**2026-12-02 — native logger acceptance and scoped test warning hygiene candidate:** [#452](https://github.com/Rofikali/Messy-File-Cleaner/pull/452) merged at `1e90d44adcd6540fec2ddd0c4d0e1666e3692d1c`, exact head `8fdbb5caa924f918d4346a3c643669ac82ba323b`, 13/13 required plus three TSan PASS, identical merge tree, zero review threads; separate integrated-main workflows unavailable. [Worker TSan](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46855930224/job/143372340378) confirms logger_preview=PASS escaped_bytes=1 concurrent_records=512 errno_preserved=1; [C17 Debug](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46855930074/job/143372340361) logger_preview PASS. Close LOGGER-PREVIEW-CONTRACT-01 scoped acceptance; best-effort blocking diagnostics, no durable audit, signal safety, independent host or measured speed claim. Start TEST-WARNING-HYGIENE-01: the same C17 Debug log and owner Codespaces log exhibit six warning instances across four test/reference sources. Resolve three -Wrestrict diagnostics by copying the known NUL-terminated previous row to separate bounded stack storage before snprintf; preserve independent path oracle and all truncation/return checks. Resolve three -Wshadow diagnostics by descriptive identifiers, no assertion removal. Add target-scoped -Werror=shadow for four targets and GCC-only -Werror=restrict for affected path-arena/scanner targets; no global warning escalation, suppression, workload, production or protection changes. Hypothesis: separate source storage makes restrict disjointness compiler-verifiable, while preserving path bytes and timing boundaries; names change no behavior. Acceptance: all six instances absent in exact-head Debug build, affected tests pass C11/C17/C23 Debug/Release and required/applicable CI; no repository-wide zero-warning claim. Local full build NOT RUN; candidate CI pending. No release, spending, source import, scheduler or destructive activation. Revert scoped candidate if tests or toolchain compatibility regress.

**2026-12-02 — fixture generator acceptance and native diagnostic logger candidate:** [#451](https://github.com/Rofikali/Messy-File-Cleaner/pull/451) merged at `c11624f9f4363e7d59d8047f79ae4dbaf88dc2cb`, exact head `5bdb9715bd648ab63e32afeff7712555c55cb887`, 13/13 required plus worker/watcher/FCJ4 TSan PASS, identical tree, zero review threads; separate integrated-main workflows unavailable. [C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46854448281/job/143367242815) fixture_generator_join_ownership PASS; accept scoped generator join ownership and Python cache exclusion, not arbitrary generator/path safety or independent host. Owner requests logger review. Existing logger.c comment-only, header absent. Start LOGGER-PREVIEW-CONTRACT-01: extract existing worker byte escaping and whole-record stdio locking into explicit C module, caller-owned FILE and borrowed readable NUL strings, fixed preview text, escape controls/non-ASCII/backslash, preserve errno, no module heap/global mutable configuration/persistent files or public ABI. Keep stdout JSON, metrics, failure behavior and preview-only boundary unchanged; best-effort diagnostics may block, not an audit trail or signal-handler safe. Linux-inspired separation of mechanism/policy, own user-space code, not kernel printk or kernel-grade certification. Add exact escaped-byte, 512 concurrent record and /dev/full error tests; explicit source list, additive worker/watcher TSan filters and worker TSan logger test. No weakened checks. Candidate local build NOT RUN; CI pending. Six test/reference warnings and repeated benchmarks remain separate. No release, spending, source import, scheduler or destructive activation. Scoped revert if regressions fail.

## Current rule

The production executable uses an explicit source list in `CMakeLists.txt`.
A new production `.c` file must be added to `FC_SOURCES` in the same change
that introduces its implementation and tests.

Do not use recursive source globbing for the production target. Explicit
ownership makes build inputs reviewable and prevents empty or experimental
translation units from silently entering the binary.

## Placeholder modules

The following source files currently contain no implementation and are not
part of the production target:

- `src/core/event.c`
- `src/core/pipeline.c`
- `src/resolver/resolver.c`
- `src/utils/string.c`

Their presence is not evidence that the corresponding features are implemented.
Keep them out of the executable until a real module contract, implementation,
and tests are delivered together. Existing headers that are also placeholders
must not be treated as supported public APIs.

The logger is now a candidate implemented module with explicit source-list membership and tests; acceptance awaits exact-head CI. Other placeholders remain excluded.

## Warning policy

The project enables `-Wall -Wextra -Wpedantic -Wformat=2 -Wshadow` and
`-Wstrict-prototypes` for the production executable. Do not suppress a warning
globally just to obtain a clean log. Fix the underlying issue or document a
specific compiler/platform exception.

This change removes the five known empty-translation-unit warnings by excluding
those files from the build; it does not claim that the entire repository is
warning-free under every compiler.

## Validation

For every supported C language standard and build type, CI must configure,
compile, and run the complete CTest suite:

- C11 Debug and Release
- C17 Debug and Release
- C23 Debug and Release

The next quality pass should add compiler diversity and static analysis
(Clang diagnostics, clang-tidy, and cppcheck) after tool availability and
existing findings are assessed. Static-analysis findings must be triaged;
do not bulk-apply automated fixes to security-sensitive filesystem code.
