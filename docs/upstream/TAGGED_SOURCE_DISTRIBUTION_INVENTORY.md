# Tagged source distribution inventory — v0.1.0-alpha.1

2026-11-30, governance-only evidence. This is a bounded distribution-scope audit, not a license, security certification or full content/provenance review.

## Exact release read-back

- [Release v0.1.0-alpha.1](https://github.com/Rofikali/Messy-File-Cleaner/releases/tag/v0.1.0-alpha.1): published 2026-11-29 14:38:08 UTC, draft=false, prerelease=true, zero uploaded assets. Release notes explicitly say source-only, experimental, destructive operations disabled and rights/trust review incomplete.
- Git ref read-back resolves directly to commit `3211072a4baa5def17630e35a97c9f3f0ea53350`. Recursive Git tree returns 395 entries, 347 blobs, 48 directories, truncated=false, regular files/executable files/directories only. This is the tagged tree, not a downloaded generated archive or verified archive digest.
- Current main `da8e7bca9bc66c352c6109ffa4c31b75f20566dc` (#387) returns 348 blobs, truncated=false. Exact PR-head 13/13 CI PASS; separate integrated push runs [CMake](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46348310567), [Makefile](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46348310668), [Ubuntu](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46348310648), [Docker](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46348310545): all 13 returned jobs PASS. No open PRs at initial check.

| Tagged tree category | Blobs |
| --- | ---: |
| Root | 18 |
| .devcontainer | 2 |
| .github | 11 |
| configs | 3 |
| docs | 118 |
| include | 27 |
| scripts | 35 |
| src | 27 |
| tests | 106 |
| Total | 347 |

## Rights and privacy implications

- The native candidate inventory is 24 files; it cannot stand for the entire distributed source tree. Scope legal review to all distributed source, tests, research, scripts, documentation, configurations, tracked generated artifacts and any associated third-party material. No root LICENSE/COPYING/NOTICE file observed; upstream registry at tag still PENDING_OWNER_DECISION, external imports BLOCKED, components empty. Empty registry is not a proof of originality or absence of dependencies.
- Tagged test-only Rust crate `tests/rust/fcj4-test-support/Cargo.toml` sets publish=false, no declared dependencies; Cargo.lock has one self-package entry. This is manifest/lock evidence, not Rust toolchain licensing clearance, complete generated/build inputs or production FFI approval.
- Previously documented profiling risk is confirmed at the public tag **and** current main: `gprof.txt`, 17,460 bytes, blob `f5ad32f41e9137602061c0b1f2901f91950a2269`; `perf.data`, 526,942 bytes, blob `2fd9b393e9da503740cd98a233254e67dc03e5f4`. The text profile was read and contains development path-like lines; binary content uninspected. No actual secret or personal-data exposure established. Existing .gitignore already excludes both, but tracking persists. Refer to [existing retention policy](../performance/PROFILE_ARTIFACT_RETENTION_AND_PROVENANCE.md). Review privately, preserve evidence, and require separately scoped owner approval before any index cleanup. No deletion, retag, history rewrite or public disclosure of raw trace contents; removing files from main would not erase the existing tag, history, forks or copies.
- Release notes contain typographical errors but correctly identify scope. Recommend owner return release to draft pending rights review, and correct notes; this does not revoke previous access or remove public repository history. No release mutation performed.

## Next decision

RIGHTS-03/05 remain partial/blocked; exact Ubuntu-patched notices and exact linked inputs could not be retrieved/verified. Current source package acceptance announcement identifies 2.39-0ubuntu8.6; other Ubuntu package page shows different version. Do not substitute. Qualified legal review, scoped license choice, trusted publisher, deferred independent acceptance and explicit version/asset release GO remain required. No further native implementation or repeated host testing under current hold.

Preserve OWNER-DECISION-01, all exhausted five-PR budgets, preview-only refusal and zero additional expenditure. This audit does not activate HYGIENE-02 or authorize removal or history rewriting. No code, license, tag, release, permissions or asset change.

Related: [rights register](OWNER_RIGHTS_DECISION_REGISTER.md), [source provenance](PREVIEW_SOURCE_PROVENANCE_INVENTORY.md), [gated roadmap](../GATED_PRODUCT_DEVELOPMENT_ROADMAP.md), [live board](../../next.md).
