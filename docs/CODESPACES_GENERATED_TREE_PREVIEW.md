# Windows 11 client / GitHub Codespaces — disposable native preview test

**2026-12-02 — classifier scoped acceptance and fixture-generator ownership candidate:** [#450](https://github.com/Rofikali/Messy-File-Cleaner/pull/450) merged at `8047f6bb83036ea06f95cbea45135cccc6dbc67c`, exact tested head `b3c3dc97d25c2d1eaf4b7ad9afb3419a6f7be74a`, all 13 required jobs PASS, identical merge tree, no review threads; separate integrated-main runs not returned. [C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46853015104/job/143362305837) classifier_unit and generated_tree_preview PASS. Owner [Codespaces evidence](https://github.com/Rofikali/Messy-File-Cleaner/pull/450#issuecomment-7341335172) on #449 main `7593a2b2d88fb58439dc825c41ee27bb10d61bcb`: 3003 and 30003 files at 1 and 4 engine workers, four successful runs (66012 previews total), exact routing, two symlinks skipped per fixture, tree/hash preservation, no actual moves or failures. Three generation intervals total 0.891542319 s for 30000 empty files (~33650/s), two generator threads, not engine throughput or comparative benchmark. Close CLASSIFIER-ROUTING-CONTRACT-01 for its scoped routing/borrowed lifetime, cancellation and configuration evidence; no whole-map validation, concurrent reload, compound suffix support, arbitrary-pointer safety, independent host or Windows-native claim. Start FIXTURE-GENERATOR-JOIN-01: hypothesis a failed pthread_join does not establish termination; ordinary cleanup could free worker state/stack atomics or close a referenced directory fd. Standalone generator now sets stop and exits via _Exit(EXIT_FAILURE) without unsafe unwind or retry, retaining partial output; partial startup uses first-error CAS, joins successfully started workers normally. Linux linker fixture injects second-create EAGAIN and first-join EINVAL with live held workers; requires nonzero exit, no success output, no post-failure free/close/retry, preserves sentinel, tests positive control and absence of wrappers in ordinary generator. New CTest target bounded 25 s; no production cleaner change. Owner-requested root `.gitignore` rule `__pycache__/` excludes only generated Python cache directories without deleting them or ignoring source. Existing test/reference warning review remains separate. Local build/test NOT RUN; candidate CI pending. No release, spending, destructive activation, scheduler, CI protection changes or new dependencies. Revert scoped candidate if regression fails.

**CLASSIFIER-ROUTING-CONTRACT-01 — checked protected-path boundary and owner evidence (2026-12-02):** [#449](https://github.com/Rofikali/Messy-File-Cleaner/pull/449) merged at `7593a2b2d88fb58439dc825c41ee27bb10d61bcb`, exact head `fd94050a6865aa3ae249270b44ae8add8fced895`, 13/13 required and three conditional TSan jobs PASS; identical merge tree, zero review threads. [C17 Release](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46851580463/job/143357391155) generated_tree_preview PASS, classifier_unit and config_destination_security PASS. Separate integrated-main workflows not returned. Owner-supplied Codespaces terminal log tested earlier #448 main `da00232d2c4c28fe42105780e3287e16e02f5025` (Ubuntu 24.04.3, GCC 13.3, Clang 18.1.3 installed, CMake 3.28.3, two vCPU, C17 GCC Release): 3003 files, 4 workers, complete=true, seen/enqueued/previewed=3003, failures=0, moves=0, backpressure=0; elapsed 0.392 s (~7661 previews/s, single run including diagnostics); before/after SHA-256 and tree comparisons passed. C17 Debug `make test JOBS=2`: 118 registered, 112 passed, one reflink skipped, five historical destructive disabled, zero failures, 30.53 s. Six warnings in four test/reference sources (path_arena_benchmark -Wrestrict twice, cpu_opt_reference -Wshadow once, test_queue -Wshadow twice, test_linux_scanner_cloexec -Wrestrict once); separate scoped warning review, no zero-warning claim. New script missing in owner log because checkout predated #449; rerun after fast-forward. No owner verification of #449 script, one/four-worker route oracle, symlink cases, C11/C23 owner tests, native Windows or independent physical host; owner evidence is supplied log, not agent-executed test. Extend existing classifier protected-page tests to exercise checked production routing too: 12 boundary strings plus page-length valid path, exact statuses, pointer identity, input/map unchanged, result valid after unmap. No runtime behavior or CI/protection changes; current candidate CI/local build NOT RUN. Keep active until scoped acceptance evidence; generator join-failure ownership and test warning corrections separate. No new spending, release, source import, scheduler or destructive activation.

This is a remote Ubuntu 24.04 Linux development environment, not a Windows native build or an independent physical Windows acceptance test. Open an existing Codespace from the repository Code > Codespaces menu. Check Git status before switching or updating branches; preserve any local edits. No paid capacity, new installation, sudo, force, destructive mode, release or deployment is required. Codespaces usage is subject to the owner's available quota; stop the Codespace after use.

## Build and run

From the repository root in a Bash terminal:

~~~bash
git status --short
git branch --show-current
git rev-parse HEAD
cat /etc/os-release
cmake -S . -B build/codespaces-preview -G Ninja -DCMAKE_BUILD_TYPE=Release -DFC_C_STANDARD=17 -DBUILD_TESTING=ON
cmake --build build/codespaces-preview --parallel 2 --target file-cleaner create-files
bash tests/system/test_generated_tree_preview.sh \
  build/codespaces-preview/create-files \
  build/codespaces-preview/file-cleaner \
  configs/default.conf 1000
~~~

The script merged with #449. On clean main run `git pull --ff-only origin main` before configuring/building; if the script is absent, inspect `git rev-parse HEAD` and `git status --short` rather than attempting a reset or copying an unverified script. It accepts 1–10,000 files per generated directory. Start with 32 or 100 before 1,000. It uses the existing root create_files.c, which creates empty files in a new directory, with deterministic seeds and mixed suffixes; it refuses an existing output path. Three generator invocations create a root and two nested levels. Three additional nonempty files exercise fallback and case sensitivity. Two symlinks refer only to a sentinel within the same disposable workspace; they must not be followed. All commands use preview-only batch mode. No caller-supplied data path is accepted by the script.

The expected terminal marker for 1000 is:

~~~text
generated_tree_preview=PASS files=3003 directories=3 worker_counts=1,4 symlinks_skipped=2 exact_routes=1 preserved=1
~~~

Verify exact aggregate JSON for both worker counts, exact sorted path/route diagnostics, zero actual moves and unchanged tree, file hashes, modes and identities. The script cleans only its private mktemp workspace, including on ordinary failure, after printing bounded failure diagnostics. No guarantee of cleanup after SIGKILL or infrastructure termination. Build products stay under build/codespaces-preview. Record the exact HEAD, compiler, OS, commands, output and exit status. Do not publish logs containing user filenames; this fixture uses synthetic names only.

For full suite:

~~~bash
cmake --build build/codespaces-preview --parallel 2
ctest --test-dir build/codespaces-preview --output-on-failure
~~~

The CTest case generated_tree_preview uses 32 files per directory (99 total) to keep CI bounded. watcher_integration covers real inotify, including nonrecursive watcher behavior, saturation and cancellation. The manual generated-tree test is not a performance benchmark, whole-engine race-freedom claim, Windows-native validation or independent physical host acceptance. The generator currently creates empty files; nonempty sentinels provide basic content-preservation evidence, not a content-processing workload. The generator join-ownership candidate adds a simulated failure test; normal fixture runs do not establish that failure path. Candidate verification is pending. No new production feature or activation is implied.
