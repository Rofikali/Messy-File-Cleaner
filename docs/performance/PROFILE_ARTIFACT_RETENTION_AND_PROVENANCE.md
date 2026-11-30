# HYGIENE-01 — Profiling Artifact Provenance and Retention

**Bounded profiling artifact inspection (2026-11-30):** #388 merged at `188b3553efcbc764c0268b074db9eab61d0c4731`, exact PR head `0fb9f9350bc596292bcdf7d57c82e61945a31cbc` 13/13 jobs PASS; integrated push CMake, Docker and performance workflows completed successfully, Ubuntu and Makefile still running at observation. Contrary to earlier binary-content access limitation, retrieved exact tracked perf.data blob `2fd9b393e9da503740cd98a233254e67dc03e5f4` as base64 and decoded in bounded in-memory inspection: 526,942 bytes, PERFILE2 magic, little-endian header length 104, attribute size 152, attribute section offset 120/size 152, data section offset 272/size 507,112 in bounds. This is a partial structural check, not full perf-record parsing or authenticity/corruption certification. ASCII printable runs of at least eight characters: 188; path-like matches 8, including workspace-path matches 2 and home-path matches 1 (overlap possible); zero matches to the narrow credential-marker, email-like and IPv4-like regexes used. Counts are strings matching patterns, not distinct paths, users or secrets; encoded, compressed, short, non-ASCII or other sensitive records may be missed. No raw matched strings reproduced, no profile executed, no credentials or sensitive-data absence certified. Text gprof remains historical evidence. Existing tag and main retain both files; private owner review and explicit separate HYGIENE-02 index-cleanup decision remain required. Recommend retain necessary evidence, then remove only these two tracked generated artifacts in a separate approved PR with existing ignore rules; no historical erasure, retag, history rewrite or forced push. Generic continuation authorizes investigation, not a claim that owner completed private review. No deletion, release mutation, source/dependency/license changes, spend, or new implementation. Preserve OWNER-DECISION-01 hold, all exhausted five-PR budgets, preview-only safety and deferred independent host acceptance. RIGHTS-03 PARTIAL; RIGHTS-05/06 BLOCKED. This new bounded inspection supersedes earlier binary-uninspected statements only within its actual scope.

**Tagged source distribution audit (2026-11-30):** [Full tagged-source inventory](../upstream/TAGGED_SOURCE_DISTRIBUTION_INVENTORY.md). #387 merged at `da8e7bca9bc66c352c6109ffa4c31b75f20566dc`, exact PR and integrated push 13/13 jobs PASS. Direct release/tag/tree read-back confirms v0.1.0-alpha.1 public source-only pre-release, zero uploaded assets, exact tag `3211072a4baa5def17630e35a97c9f3f0ea53350`, 347 tracked blobs/48 directories, non-truncated; current main 348 blobs. Native 24-file identity review is not entire tagged distribution clearance. Tagged test-only Rust manifest has no declared dependencies and publish=false; lock has one self-package, not full licensing proof. Previously known profiling risk persists at both refs: gprof.txt 17,460 bytes and perf.data 526,942 bytes remain tracked despite ignore rules; text contains development path-like lines, binary uninspected, no confirmed secret exposure. Owner private review and separate approval required for any HYGIENE-02 index cleanup; no deletion/history rewrite/retag. Release notes state limitations, rights/trust incomplete; preserve draft recommendation. Exact historical Ubuntu notices still inaccessible; RIGHTS-03 PARTIAL, RIGHTS-05/06 BLOCKED. Governance-only OWNER-DECISION-01 and exhausted budgets preserved, independent host DEFERRED/NOT_RUN. No code, dependency, license, release, permissions, upload or expenditure change. New distribution-scope evidence, not new implementation.

**Status:** Audit and cleanup proposal only; reviewed remote `main` at `0184cc1b3fb8b70f599578a025bd134fec0c9618` on 2026-11-16. Do not interpret this document as a new benchmark or approval to delete historical evidence.

## Source findings

| Tracked artifact | Git tree size | Inspection | Risk/decision |
| --- | ---: | --- | --- |
| `gprof.txt` | 17,460 bytes | Text profile was read from GitHub. It contains an old build log with `/workspaces/Messy-File-Cleaner/` absolute development paths and a roughly 100,000-file execution sample. | **Historical only**: no exact current HEAD/runner/input provenance, not a reproducible present-day benchmark; absolute path and function names may disclose local environment. |
| `perf.data` | 526,942 bytes | GitHub lists this tracked binary blob, but contents were **not inspected** by this audit (connector cannot safely decode binary profile data). | Treat as potentially containing command lines, kernel/function symbols, filesystem paths and execution/environment metadata until privately inspected by owner. Do not assert safety, corruption or reproducibility. |

- The existing root `.gitignore` **already** ignores `/gprof.txt` and `/perf.data`, yet both remain tracked. Ignore rules do not remove files from Git's index or history.
- The current `Makefile` has `make perf-record` using `sudo perf record`, and `make gprof` using `gprof ... gmon.out | less`; `make clean` removes some generated artifacts. None of these commands automatically preserves verified benchmark provenance.
- Historical `gprof.txt` refers to an older CMake source list and old output paths; do not use its percentages to rank bottlenecks in the current code.
- Structured performance evidence already lives in [CI performance baseline](CI-BASELINE-2026-11-04.md), [benchmark runbook](CLI-BENCHMARK-RUNBOOK.md) and CI artifacts. These have documented limitations and are preferable for comparison.

## Adopted operating policy proposed by this PR

1. **Never commit raw `perf.data`, `gmon.out`, `*.profraw`, unredacted `gprof` text or ad hoc local benchmark output.** Treat locally generated profiles as private artifacts because they can contain paths, process names and other operational details.
2. Keep generated profiles and benchmark CSV/JSON in ignored local output paths or GitHub CI artifacts with explicit retention and access policy. Do not put real customer filenames or data in fixtures.
3. Preserve **sanitized** summary reports only when they record exact Git SHA, compiler/build flags, CPU/OS/kernel, filesystem, storage, workload construction, file sizes/count, timing method, samples and resource limits.
4. Do not call an execution safe merely because it uses disposable fixtures: inspect harness-generated paths and cleanup logic, and avoid following symlinks or deleting paths not created by that invocation.
5. When saving a security-relevant failure profile, use restricted-access retention and a documented disclosure/cleanup process rather than publishing binary process traces.
6. For public performance claims, use repeatable median/tail results and environment data; never convert a historical gprof percentage into a modern speed guarantee.
7. **Owner action required:** inspect the binary `perf.data` privately, decide whether the two tracked historical files have a legitimate audit/archival value, and approve index cleanup in a **separate small PR**. Removing them from current Git tracking would not erase previous commits. History rewriting, if ever needed for sensitive information, requires a distinct security/legal review.

## Why no tracked-file deletion in HYGIENE-01

The current branch intentionally does **not** delete or rewrite either tracked artifact. The existing milestone explicitly requires owner review before deletion. The GitHub connector exposes the blob's size but not enough safely decoded content to determine what the binary contains. Preserve evidence and report uncertainty instead of erasing or claiming it is harmless.

## Native scanner evidence

The manual-only native scanner workflow retains only successful JSON reports and selected hosted-runner provenance for 30 days. It uses generated disposable inputs, exact Git SHA and binary SHA-256, bounded inputs and timeout. The final feature slot adds independent saved-report checks for matching binary hash, workload, sample count and derived statistics before upload. This is a consistency check, not an artifact signature. It does not upload raw compile commands, profiles or user data; runner measurements do not establish target-host performance or release readiness. No dispatch is implied by adding the workflow.

## Technical follow-up

- Add appropriate ignored local profiling and benchmark paths (this PR), including non-root build locations where relevant.
- Separately evaluate `make profile`, `make perf-record`, `make gprof` and `make clean` for generated-artifact location, least privilege (`sudo perf` should not be a default developer dependency), no-pager CI behavior and ownership-safe cleanup.
- Benchmark source and runner metadata should use the established performance CI, not old checked-in profiles.
- Keep `HYGIENE-02` (owner-approved tracked-artifact removal) blocked until reviewed; do not automatically run `git rm`, `git filter-repo` or force-push.

## Evidence and limitations

This is a remote-source and documentation audit; **no** profiling commands, CI builds, root commands, file deletions, sanitizers or user-data operations were run locally. A passing docs PR CI does not certify the contents of `perf.data` or justify deleting it.
