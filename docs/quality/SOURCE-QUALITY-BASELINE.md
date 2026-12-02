# Source Quality Baseline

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
