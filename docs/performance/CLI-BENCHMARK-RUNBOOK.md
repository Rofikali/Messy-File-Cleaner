# CLI performance benchmark

**2026-12-02 — paired benchmark acceptance and scanner test lifetime candidate:** [#456](https://github.com/Rofikali/Messy-File-Cleaner/pull/456) merged at `0978cacbbf785dcafcd16341976fdd2028d4ea38`, exact head `faa20bd42c39e409f9639726967955244b9024f6`, 13/13 required plus three TSan PASS, identical merge tree, no review threads. [C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46880795019/job/143458978077) cli_preview_pairs_smoke and linux_scanner_cloexec PASS. Accept LOGGER-PAIRED-MEASUREMENT-01 for scoped harness implementation only; large matched measurements remain NOT MEASURED, optional manual evidence, no speedup claim or automatic dispatch. Separate integrated-main workflows not independently verified. Start SCANNER-TEST-PATH-LIFETIME-01: previously reported GCC -Wdangling-pointer in scanner CLOEXEC test stores local fixture path globally; no failure observed. Replace both expected path and identity path pointer arrays with bounded owned buffers, refuse empty/oversized paths without changing destination, clear on both cleanup exits, preserve real scanner/inode/exec/cancel/recovery assertions. Test exact 255-byte fit, source mutation independence and transactional oversized/empty refusal. GCC >=12 only, target-scoped -Werror=dangling-pointer; no warning suppression or production scanner change. Local full build NOT RUN; candidate CI pending; verify exact-head C17 Release diagnostic and existing test assertions before acceptance. No new dependency, ABI, source import, spending, scheduler, release or destructive activation. Ordinary scoped revert on regression.

**2026-12-02 — quiet preview acceptance and matched diagnostic measurement candidate:** [#455](https://github.com/Rofikali/Messy-File-Cleaner/pull/455) merged at `c11d47631351d5e2ea48547cca0d113454596ede`, exact head `e506cf4527f7082680eed5ed83df0550dfe21326`, 13/13 required plus worker/watcher TSan PASS, identical merge tree, no review threads; FCJ4 TSan not triggered by this change; separate integrated-main workflows unavailable. [C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46862987911/job/143396868852) cli_terminal_join, generated_tree_preview, cli_benchmark_smoke and report unit PASS. Accept scoped quiet-mode implementation, not a measured speedup. Same Release log reports a separate `-Wdangling-pointer` diagnostic in tests/integration/test_linux_scanner_cloexec.c:201 (`expected_path = file`), a borrowed local address stored globally; review and clear/own callback path state in a separate bounded lifetime fix, no universal warning-free claim. Start LOGGER-PAIRED-MEASUREMENT-01: hypothesis normal/quiet output policy affects CPU and elapsed time. Reuse existing benchmark fixture, report validation, fingerprint and exclusive evidence helpers; one disposable fixture, normal/quiet warmups, alternating AB/BA measured pairs, identical binary/config/worker count and stderr discarded both modes. Retain raw per-child wait4 user/system CPU, peak RSS and monotonic elapsed, calculate paired ratios/deltas and actual paired total CPU (not sums of separate medians); fixture/fingerprint/workspace checks outside timed interval. No route oracle in quiet mode, retain existing verbose tests; no cold-cache or causal syscall breakdown, no performance threshold. 30-file two-pair smoke with synthetic summary oracle, no-clobber and zero-exit false-success refusal; opt-in 100k after capacity review, no automatic large workload/dispatch. Existing Python measurement tools only; production remains C, no new dependency, ABI change, spending, scheduler, release or destructive activation. Candidate local full build NOT RUN; CI pending; large paired result NOT MEASURED. Revert if evidence acceptance or existing tests regress.

**2026-12-02 — benchmark evidence acceptance and quiet preview candidate:** [#454](https://github.com/Rofikali/Messy-File-Cleaner/pull/454) merged at `0afc9104cd2944e6bb005fb5b32c36e31022f96d`, exact head `ae00482dfd01ace1f913289690b85be958551b65`, 13/13 required plus three conditional TSan PASS, identical merge tree, no review threads; separate integrated-main workflows unavailable. [C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46859098617/job/143383312390) cli_benchmark_smoke and cli_benchmark_report_unit PASS. Owner-supplied [Codespaces timing](https://github.com/Rofikali/Messy-File-Cleaner/pull/454#issuecomment-7342481925) and [CPU/RSS evidence](https://github.com/Rofikali/Messy-File-Cleaner/pull/454#issuecomment-7342589181) on exact #454 main portable GCC C17 Release: 100000 files/1000 dirs, 3 measured and 2 warmups per 1/2/4 workers; all 15 verified reports, 900000 measured and 1500000 including warmups. Median elapsed seconds/throughput: 7.181810048/13924.1, 8.225042473/12158.0, 7.843144743/12750.0; median user/system CPU seconds: 3.453318/4.300378, 3.973504/5.117718, 3.828124/4.892679; median peak RSS MiB: 30.4296875, 30.5078125, 30.375. Shared reported binary SHA256 `0207ba9092cf3b18180b6a2b938e4c1a02c56e960d8bdc78188af627e9f954b4`, config `a1a6f7af3e8250231079b68e066d503697c823d97ae0bf8034e9dfb3588c1bfa`. Raw files not independently inspected; n=3, sequential order and distinct fixture/cache effects, no causal attribution or robust tails; no 1M single fixture run. Accept BENCH-PREVIEW-EVIDENCE-01 scoped harness integrity. Start LOGGER-QUIET-PREVIEW-01: hypothesis per-file formatting/stream serialization contributes measurable overhead; explicit `--quiet-preview` requires `--dry-run --once --report-json`, default verbose unchanged. Set context policy before starting threads, immutable until confirmed joins, no new hot-path atomic or logger storage; skip only successful per-file record after checked classification, preserve errors, counts, aggregate schema, refusal, filesystem and lifecycle. No watcher quiet mode, runtime toggles or public ABI claim. Existing benchmark accepts same flag and records policy in metadata. Generated-tree default/quiet counts and preservation for 1/4 workers, invalid modes, real injected classification rejection with late drain and quiet failure diagnostics, both benchmark smoke modes. Candidate CI/local build NOT RUN. Compare matched normal/quiet runs on same binary/config and worker settings, same stderr policy; do not infer logger bottleneck until measured. No automatic expensive dispatch, spend, new dependency, destructive activation, release, scheduler or source import. Revert candidate if default or safety regressions fail.

**2026-12-02 — scoped warning acceptance and verified preview benchmark candidate:** [#453](https://github.com/Rofikali/Messy-File-Cleaner/pull/453) merged at `c2f3f3de54f4cdb6eb40a51703eaa4422f478f7e`, exact head `eacbb01388eb6e35841c35708111c98f62779d1b`, 13/13 required plus three TSan PASS, identical merge tree, no review threads; separate integrated-main workflows unavailable. [C17 Debug](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46857111405/job/143376414234) inspected log contains zero `warning:` lines, all four affected tests PASS; accept six diagnosed warning corrections, not all toolchains warning-free. Start BENCH-PREVIEW-EVIDENCE-01: existing CLI harness supports 1..1000000 files, but zero exit alone could accept incomplete work. Add canonical schema-1 aggregate JSON and completion-marker validation per warmup and sample, exact seen/enqueued/previewed counts, zero failures, bounded 4096-byte stdout read (not an output-write quota), reject missing/duplicate/oversized/false success; retain child wait4 RSS and CPU deltas. Check fixture and input fingerprints after each warmup and measured child, reject extra workspace entries, preflight known free inode count and no-clobber report paths before fixture generation; no capacity guarantee or arbitrary binary containment. Capture aggregate stdout and explicitly describe diagnostic stderr policy; elapsed includes report read/validation, so compare only identical harness revisions and diagnostic settings. Existing Python tooling only; production engine remains C. Test synthetic malformed/zero-work child reports and real CLI 30-file smoke, with disposable evidence output per CTest invocation to avoid stale report collisions. Preserve raw samples, independent exact-route system test, no destructive mode. No new dependencies, workflow dispatch, spending, release or scheduler. Local full build NOT RUN; candidate CI pending; 100k/1M measurements NOT RUN. Roll back candidate if existing measurement integrity or CI regresses.

**REL-01 preview acceptance correction (2026-11-29):** #373 merged at `a0c8a52edcda9cec168f130457201d6247eb1e09`; PR head `2c403849db734ed9c30bbcde5e9e9a560a51c067`, 14/14 PR jobs PASS including FCJ4 TSan, zero changed files head-to-merge. Integrated main baseline 13/13 PASS, additional performance run [46261097917](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46261097917) failed at legacy real-move benchmark (exit 1) after all four dry-run worker measurements completed. Preview policy correctly refuses destructive operation; do not re-enable it or hide failures. REL-01 acceptance correction replaces obsolete real-move workflow invocation/dispatch parameters with explicit refusal/preservation oracle on disposable files and an explicit NOT_RUN_DISABLED marker; dry-run benchmark and existing metrics-only upload retained. Historical real-move script retained but not invoked. No sixth CI/performance feature PR; this is the current native preview acceptance incompatibility, not a new benchmark optimization or a budget reset. Native archive preparation next after exact CI. Publication BLOCKED; no tag, license, actual release, destructive activation, product source change, new dependency or spend. Live ruleset still six; all 13 baseline and applicable conditional jobs mandatory. Local full suite NOT RUN; candidate CI pending.

## Purpose

The script at tests/performance/benchmark_cli.py measures the existing CLI dry-run scan/classification path using disposable files. It includes process startup, recursive traversal, classification, queue/worker work, and diagnostic formatting. It does not measure real file moves, journal durability, or isolated syscall latency.

The benchmark uses Python's monotonic time.perf_counter_ns() clock, two warm-up runs, repeated measurements, and reports elapsed time plus files/second. It writes raw samples to CSV and environment/configuration metadata and percentile summaries to JSON.

## Run a benchmark

~~~bash
make release
python3 tests/performance/benchmark_cli.py \
  --binary build/release/file-cleaner \
  --config configs/default.conf \
  --files 10000 \
  --runs 30 \
  --output benchmark-results/cli-dry-run
~~~

This produces benchmark-results/cli-dry-run.csv and benchmark-results/cli-dry-run.json. Input fixtures are created under a temporary directory and removed automatically. The app runs with --dry-run; no source files are moved.

## Compare results correctly

- Use the same machine, filesystem, build type, compiler, C standard, worker count, and fixture shape.
- Run at least 30 repetitions for useful tail-percentile context; more runs improve p95/p99 stability.
- Compare medians and distributions, not the fastest single sample.
- Keep cold-cache and warm-cache experiments separate. This harness includes warm-up and repeated filesystem cache effects.
- Record the exact commit and environment with results before making code changes.
- Benchmark real moves separately in disposable directories because filesystem type, storage, cross-filesystem copy, and journal fsync materially affect results.
- Nanosecond values are clock units/resolution, not a promise that each file operation takes nanoseconds.

## Assembly/SIMD gate

Do not add handwritten assembly based on intuition. First use profiling to identify a repeatable CPU-bound hotspot. Any optimized implementation must have a portable C fallback, correctness tests, ABI-safe calling conventions, and a measurable end-to-end improvement without weakening filesystem safety or durability.


## Historical real-move benchmark (NOT_RUN_DISABLED)

The preview-only policy prohibits executing the historical move harness. The following commands are historical reference, not current instructions; do not execute until separately authorized and accepted.

The separate tests/performance/benchmark_moves.py harness measures actual batch moves and journal durability. Each repetition gets a fresh temporary workspace; fixture generation is outside the timed interval. The harness verifies that the source tree is empty, all expected files exist in category output directories, and the journal is nonempty before accepting a sample.

~~~bash
make release
python3 tests/performance/benchmark_moves.py \
  --binary build/release/file-cleaner \
  --config configs/default.conf \
  --files 1000 \
  --bytes-per-file 1024 \
  --runs 10 \
  --output benchmark-results/cli-moves
~~~

Or use make benchmark-moves. Adjust MOVE_BENCH_FILES, MOVE_BENCH_BYTES, MOVE_BENCH_RUNS, and MOVE_BENCH_OUTPUT.

This benchmark measures same-filesystem disposable runs on the temporary filesystem: process startup, traversal, file copy/publish, source retirement, and journal durability. It does not model cross-filesystem mounts or per-file latency distributions. The reported amortized ns/file is total batch time divided by file count, not a measured individual-file latency. Use separate controlled experiments for cross-filesystem behavior and different storage/cache policies.


## Generated artifact retention

Keep local `benchmark-results/` files ignored and avoid committing raw profiles or data-dependent filenames. Export reviewed CSV/JSON with exact SHA/runner/workload metadata through CI artifacts as described below. See [profile artifact privacy and provenance](PROFILE_ARTIFACT_RETENTION_AND_PROVENANCE.md); the historic tracked `perf.data` and `gprof.txt` have **not** been deleted or validated for public distribution by the documentation review.

## Automated CI benchmark artifacts

The Performance benchmark artifacts workflow runs on benchmark-related pushes to main and can also be started manually from GitHub Actions. Manual inputs let you set scan fixture size/repetitions and real-move fixture size/repetitions/payload bytes.

The current workflow builds a portable C17 Release binary, runs preview benchmarks, verifies destructive refusal and uploads CSV/JSON plus environment details as a 30-day artifact. These numbers are a CI-runner baseline, not a substitute for measurements on the target workstation/VPS. Use identical workflow inputs and compare runs from the same runner image when possible.


## Worker-count scaling

Both harnesses accept --workers 1..16. The CI artifact workflow runs worker counts 1, 2, 4, and 8, producing separate scan-workers-N and move-workers-N result files. This helps determine whether extra workers improve throughput or instead increase synchronization/storage contention. Compare runs on the same runner and do not assume the optimal count transfers to a different CPU or filesystem.


## Large-scale scan benchmarks (5,000 to 1,000,000 files)

Use the dedicated manual workflow `.github/workflows/large-scale-scan-benchmark.yml` for large fixtures. It is intentionally not part of every pull request or every push because creating one million filesystem entries consumes substantial time, inodes, and runner resources.

The harness supports up to 1,000,000 files and reports fixture-creation time separately from scan measurements. The fixture contains small files arranged in directories of 100 entries; all files are created in a temporary workspace and removed automatically. Only dry-run scans are timed, so files are not moved.

Recommended scale tiers:
- 5,000 files: baseline/quick comparison.
- 100,000 files: medium-scale behavior.
- 1,000,000 files: large-scale scan stress run.

For a million-file run, use a manual workflow dispatch, 3–5 measured repetitions, and a single selected worker count. Compare worker counts with separate runs on the same runner image. Fixture creation time is not included in scan elapsed time, but should be retained as operational context. A million-file fixture can fail due to runner disk/inode limits; such a run should be marked resource-limited, not treated as a scanner failure or performance result.

The benchmark measures end-to-end dry-run process time including startup and scan/classification, not pure traversal syscall latency. The CLI harness now records Linux per-child peak RSS; it is process-wide, not a scanner allocation measurement.

## Native C scanner isolation (BENCH-SCALE-01)

The non-installed `scanner-benchmark` target links the real scanner without test hooks, workers, classifier, journal or mover. The existing Python test harness creates and verifies disposable fixtures outside the timed C interval. It checks callback counts and binary SHA-256 before accepting each sample. One warmup precedes 1–10 measured runs, with 1–10,000 files per case. Output is JSON on stdout with raw timings, CPU seconds, Linux process-lifetime peak RSS, environment and filesystem context. It is not a cold-cache or per-file latency measurement.

~~~bash
cmake -S . -B build/native-bench -DCMAKE_BUILD_TYPE=Release -DFC_C_STANDARD=17 -DBUILD_TESTING=ON
cmake --build build/native-bench --target scanner-benchmark
python3 tests/performance/benchmark_scanner.py --binary build/native-bench/scanner-benchmark --files 5000 --runs 5
~~~

For local comparisons record exact source SHA, build flags and host separately. The manual-only **Native scanner benchmark** workflow (`.github/workflows/native-scanner-benchmark.yml`) offers 1,000/5,000/10,000 files and 3/5/10 measured repetitions, a 15-minute job timeout, read-only contents permission, portable C17 Release hardening matching the main target, and 30-day successful JSON/provenance artifacts. It captures Git SHA, run ID/attempt, workload, CPU, kernel, RAM, filesystem type, descriptor limit, compiler path, CMake cache flags and binary hash. The target-specific Release options are documented in CMakeLists.txt. The harness adds binary fingerprint and filesystem capacity. It is opt-in only: review Actions quota and cost before dispatch. No automatic large run, real moves or system-wide limit changes. The 30-file CTest smoke checks harness integrity only. The report validator checks expected workload, sample count, finite nonnegative CPU/RSS values, positive elapsed time, binary SHA-256 and recomputed median/min/max/throughput before upload. A separate synthetic unit suite tests rejection of malformed evidence. The workflow records the compiler version. To validate saved evidence locally, add `--verify-report PATH` to the same benchmark command with matching file/run parameters and binary. This checks semantic consistency, not authenticity or independent execution. No million-file execution, host acceptance or performance target is claimed. The existing manual million-file CLI workflow remains unchanged.

## Verified large preview samples (candidate)

After this candidate merges, use the existing Codespace, check clean main, `git pull --ff-only origin main`, and build portable C17 Release. Check `df -h /tmp` and `df -i /tmp` before selecting workload. First run 5000, then 100000, with 3 measured repetitions and worker counts 1 and 4 separately; use fresh output bases each time. The 1000000-file tier remains opt-in after review of actual free blocks/inodes and quota. Two warmups per invocation, no cache flush, no destructive operations. Fixture creation and verification cost extra wall time. No measured scale result until actual execution; no new billing authorization.

~~~bash
cmake -S . -B build/codespaces-preview -G Ninja -DCMAKE_BUILD_TYPE=Release -DFC_C_STANDARD=17 -DBUILD_TESTING=ON
cmake --build build/codespaces-preview --target file-cleaner --parallel 2
df -h /tmp; df -i /tmp
python3 tests/performance/benchmark_cli.py --binary build/codespaces-preview/file-cleaner --config configs/default.conf --files 100000 --runs 3 --workers 1 --output "benchmark-results/$(git rev-parse --short HEAD)-100k-w1-$(date -u +%Y%m%dT%H%M%SZ)"
~~~

Repeat with workers 4 and a distinct output base only if capacity permits. Compare median batch throughput, CPU and per-child peak RSS; three repetitions are preliminary, not robust tail latency evidence. Save commit, environment and raw CSV/JSON. Use the existing Python harness for measurement tooling, not as a production dependency. Stop Codespaces after use. This candidate has not been independently compiled or scale-tested.

## Controlled diagnostic overhead experiment (candidate)

After candidate acceptance, rebuild clean portable Release on the same host. Use identical binary/config hashes, worker count, 100000 files, measured repetitions, stderr capture policy and fixture shape; alternate normal/quiet invocation order in repeated blocks to reduce order bias. Separate fixtures and warm-cache effects remain limitations. Quiet is opt-in, not the default; the CLI requires explicit batch preview and report. Use `--quiet-preview` on the existing benchmark command to request suppression; JSON metadata records `quiet_preview: true` (normal: false). Compare paired batch-level elapsed and CPU distributions, peak RSS, fingerprints and exact aggregate acceptance; no per-file route diagnostics exist in quiet mode, so retain verbose correctness controls. Do not directly compare earlier harness revisions. Three repetitions preliminary; use more only within existing quota. No mandatory owner run, no automatic dispatch or million-file requirement.

## Same-fixture paired diagnostic comparison (candidate)

After merge, use the same portable Release binary and config; the existing 100k baseline is preliminary context, not a matched normal/quiet experiment. The paired harness builds exactly one disposable fixture, runs one warmup per policy and alternates normal/quiet then quiet/normal. Both stderr streams go to /dev/null; stdout aggregate report is verified per child. Use an even pair count to balance order. Output JSON is exclusively created mode 0600, includes raw samples, order, binary/config hashes, paired elapsed ratios/deltas and paired total CPU medians. No output path is overwritten. Fixture verification and fingerprints outside timed interval; repeated cache effects and runner noise remain. Do not infer exact per-file latency or specific syscall cost.

~~~bash
python3 tests/performance/benchmark_preview_pairs.py --binary build/codespaces-preview/file-cleaner --config configs/default.conf --files 100000 --pairs 4 --workers 1 --output "benchmark-results/$(git rev-parse --short HEAD)-paired-100k-w1-$(date -u +%Y%m%dT%H%M%SZ).json"
~~~

Optional only after clean main rebuild and actual free inode/block/quota checks; start with 5000 if desired. 4 pairs means 8 measured and 2 warmup executions; no mandatory owner test, no automatic dispatch. The CTest smoke uses just 30 files, two pairs, and rejects false success and preexisting evidence; its tiny timings are not performance claims.
