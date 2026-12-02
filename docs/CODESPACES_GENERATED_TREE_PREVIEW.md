# Windows 11 client / GitHub Codespaces — disposable native preview test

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

The script is present on the branch carrying this change, not on an earlier checkout. It accepts 1–10,000 files per generated directory. Start with 32 or 100 before 1,000. It uses the existing root create_files.c, which creates empty files in a new directory, with deterministic seeds and mixed suffixes; it refuses an existing output path. Three generator invocations create a root and two nested levels. Three additional nonempty files exercise fallback and case sensitivity. Two symlinks refer only to a sentinel within the same disposable workspace; they must not be followed. All commands use preview-only batch mode. No caller-supplied data path is accepted by the script.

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

The CTest case generated_tree_preview uses 32 files per directory (99 total) to keep CI bounded. watcher_integration covers real inotify, including nonrecursive watcher behavior, saturation and cancellation. The manual generated-tree test is not a performance benchmark, whole-engine race-freedom claim, Windows-native validation or independent physical host acceptance. The generator currently creates empty files; nonempty sentinels provide basic content-preservation evidence, not a content-processing workload. The existing generator's unconfirmed pthread_join failure cleanup needs separate lifecycle review; normal fixture runs do not establish that failure path. No new production feature or activation is implied.
