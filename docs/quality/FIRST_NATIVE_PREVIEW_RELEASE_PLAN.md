# First native preview release — owner-approved preparation scope

**REL-01 native candidate verification (2026-11-29):** #375 merged at `3f5661e626a8566faf2d939f9ef62f2e3950f84b`, exact PR head `d6cccf866e9a4adbbcef2122c5a6703e8c886901` 13/13 jobs PASS, zero changed files head-to-merge. [Ubuntu C17 PR job](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46262939946/job/141346534270) confirmed archive, version, preview/refusal/preservation, checksum tamper/missing rejection and temporary-only CI. Integrated-main initially still running. Fourth REL-01 candidate adds a non-executing local verifier requiring an independently obtained manifest SHA-256 and expected commit; strict expected filenames/manifest rows, safe local copies, archive member types and payload cross-binding, ELF architecture, runtime search paths and actual version requirements; negative controls reject wrong commit, wrong manifest hash and modified/rehashed metadata with original trusted digest. CI self-generated digest is a test oracle, not publisher trust. No signature, complete SBOM, legal clearance, independent operator acceptance or public binary upload; live protection still six. No release/tag/license/spend, destructive activation, DEB/GHCR/SDK/FFI distribution or product source changes. Local full suite NOT RUN; candidate CI pending.

**REL-01 native archive preparation (2026-11-29):** #374 merged at `74d806788ce19a7e595cfd5e344175ea28f60d98`; exact PR head `72252b12ccc39202ab17cb5fd68a0f9c2f57cff5` 13/13 jobs PASS, integrated main 14/14 PASS (13 baseline plus performance), zero changed files head-to-merge. [Performance](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46262470564) explicitly recorded real_move_benchmark=NOT_RUN_DISABLED, preview_refusal=PASS, fixture_preservation=PASS. Third REL-01 candidate adds an operator-local native amd64 archive builder from exact Git source snapshot and fresh GCC C17 Release build, checks private version and symbol boundary, exact archive members/bytes, preview/refusal/preservation, metadata and SHA256SUMS with tamper/missing negative controls. Ubuntu 24.04 C17 CI exercises the builder in a temporary directory then removes bytes; no candidate binary or archive upload from this public repository. Local operator may retain a private candidate using a new mode-0700 output directory, not distribute. Native ELF observation and manifest are not a complete SBOM, trusted signature or legal clearance. Independent host acceptance, actual notices/rights, all-13 live protection (still six), final trust and exact-version/asset GO remain outstanding. No tag, public release, runtime source change, external import, new dependency, destructive activation, DEB/GHCR/SDK/FFI distribution or spend. Local full suite NOT RUN; candidate CI pending.

**REL-01 preview acceptance correction (2026-11-29):** #373 merged at `a0c8a52edcda9cec168f130457201d6247eb1e09`; PR head `2c403849db734ed9c30bbcde5e9e9a560a51c067`, 14/14 PR jobs PASS including FCJ4 TSan, zero changed files head-to-merge. Integrated main baseline 13/13 PASS, additional performance run [46261097917](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46261097917) failed at legacy real-move benchmark (exit 1) after all four dry-run worker measurements completed. Preview policy correctly refuses destructive operation; do not re-enable it or hide failures. REL-01 acceptance correction replaces obsolete real-move workflow invocation/dispatch parameters with explicit refusal/preservation oracle on disposable files and an explicit NOT_RUN_DISABLED marker; dry-run benchmark and existing metrics-only upload retained. Historical real-move script retained but not invoked. No sixth CI/performance feature PR; this is the current native preview acceptance incompatibility, not a new benchmark optimization or a budget reset. Native archive preparation next after exact CI. Publication BLOCKED; no tag, license, actual release, destructive activation, product source change, new dependency or spend. Live ruleset still six; all 13 baseline and applicable conditional jobs mandatory. Local full suite NOT RUN; candidate CI pending.

**REL-01 native preview version candidate (2026-11-29):** #371 merged the owner-approved native preview plan; overlapping #372 closed unmerged. Under existing REL-01 budget, unpublished preparation only: numeric CMake 0.1.0 plus fixed alpha.1 suffix produces candidate label v0.1.0-alpha.1. Generate a separate private version record and test its exact content; keep existing six-field build identity and private numeric CPack archive/DEB tests unchanged. No public tag or version assignment, install of metadata, CLI behavior, dependencies, license grant, release, spend or destructive activation. REL-01 ACTIVE for preparation only; publication BLOCKED pending rights, manual safety, artifact trust, all-13 live protection and exact-scope GO. DEB distribution, GHCR, SDK and Rust FFI deferred. Candidate CI pending; local full suite NOT RUN.

Baseline `db62e5d6e162344cb3caea795d5d8d82f252b76d`, 29 November 2026. **PREPARATION APPROVED / PUBLICATION NO GO.** Owner explicitly approved narrowing the first release and keeping destructive operations disabled, postponing GHCR, production SDK and Rust FFI. No license selection, tag, draft on GitHub, publication, spend, or safety waiver. Existing REL-01 remains BLOCKED, OWNER-DECISION-01 ACTIVE governance-only; no sixth PR for exhausted features.

## Scope and proposed version

- Native Linux amd64 CLI only; Ubuntu 24.04 first manual acceptance target, non-root, disposable regular files. No claim of broad filesystem or distribution support.
- Candidate label v0.1.0-alpha.1; not assigned/published. CMake now declares numeric VERSION 0.1.0 and separately records alpha.1; #373 validated the candidate label and existing private packaging tests. CMake VERSION accepts numeric components, not a SemVer suffix. Exact version/commit and assets require separate release GO.
- Initial proposed asset: native executable/config TGZ, exact SHA256SUMS, scoped artifact-specific SBOM and provenance/verification material, applicable notices and source obligations. GitHub generated source archives also require review of the entire tagged tree, including test/research code. Private CI archives are deleted, not approved release assets.
- No DEB distribution, GHCR push, public .a/.so, production SDK/FFI, destructive execution, recovery or automated moves. Preview refusal must remain technically enforced, not a documentation-only restriction.

## Evidence and acceptance checklist

| Gate | Current state | Required evidence |
| --- | --- | --- |
| Baseline | #370 merged; 13/13 PR and integrated-main jobs PASS | Reverify exact candidate commit and all applicable jobs |
| Main branch | Live ruleset six of 13, admin write unavailable | Owner edits existing ruleset, verifies 13, zero approvals and no bypass |
| Ownership and license | RIGHTS-01/02 owner-attested, RIGHTS-03 partial, RIGHTS-04 evaluation approved | Actual source/rights and notice review; qualified counsel and explicit scoped license decision |
| Preview boundary | Existing CI private install/archive/refusal PASS | Independent supported-host disposable fixture acceptance, preservation and refusal; no destructive authorization |
| Version | #373 merged; numeric 0.1.0 + alpha.1 verified in CI | Exact candidate and asset binding; no public tag |
| Artifact integrity | Private checksum/ephemeral signature evidence | Retained exact native artifact, actual dependency map, notice/SBOM, publisher trust and independent verification |
| Release decision | REL-01 BLOCKED | Owner exact version, commit, audience, artifact list and applicable gate evidence, then explicit publication GO |
| Publication tooling | Release endpoint empty; no release-write connector action | Owner GitHub UI or separately authorized appropriate tool; no automatic tag |

## Manual host acceptance (unexecuted recipe)

On a clean disposable Ubuntu 24.04 amd64 environment, as non-root, with GCC, CMake, GNU binutils and existing test prerequisites installed, use a trusted checkout of the exact candidate commit. Do not point the program at personal data or run as root. Record actual OS/kernel, architecture, filesystem type, compiler, CMake and candidate SHA. Build in a fresh private directory with the normal C17 Release configuration and BUILD_TESTING enabled. Run the existing focused CTest oracles; this recipe is not a substitute for separate independent clean-target execution.

```sh
git rev-parse HEAD
uname -srmo
cat /etc/os-release
id -u
gcc --version
cmake --version
cmake -S . -B build-preview-review -DCMAKE_BUILD_TYPE=Release -DFC_C_STANDARD=17 -DBUILD_TESTING=ON
cmake --build build-preview-review --parallel
ctest --test-dir build-preview-review --output-on-failure -R '^(fs01b_preview_binary_boundary|packaging_private_install|packaging_private_archive)$'
```

Use a new checkout/build directory and disposable fixture only; do not reuse an existing build with unknown state. Existing private install and archive tests check exact contents and bytes, dry_run_moves=1, destructive refusal exit 1 and exact refusal message, preserved source and empty work directory. Independent operator must record actual results, environment, hashes, source bytes/path/inode and output preservation before/after, unsupported cases, and any skips. Failed/missing/skipped acceptance is not PASS. No sudo, source retirement or real-user file tests. Local checkout attempt in this review failed: Could not resolve host github.com; GCC/CMake available, Docker unavailable. No local or independent manual acceptance claimed.

## Draft release notes (not published)

**v0.1.0-alpha.1 — Developer Preview (proposed)**

Early preview of the native C file organization engine for supported Linux amd64 environments. Reports prospective organization in dry-run mode only. Destructive operations are intentionally refused. No production data migration, automatic moves/deletion, crash recovery, package repository, container publication or supported SDK. Use disposable fixtures, keep backups and review output. No production reliability, universal safety, performance or compatibility guarantee. Final release text must reflect actual accepted host, version, checksum, known limitations, license and support contact; do not publish placeholders.

## Stop and handoff

Do not create a tag or public GitHub release merely to activate its UI. Actual repository is public, but no published releases returned. A pre-release is still distribution. Draft-only planning is not an actual GitHub draft. Preserve the 13-check agent gate and no-spend boundary. Review [owner rights register](../upstream/OWNER_RIGHTS_DECISION_REGISTER.md), [release dossier](RELEASE_OWNER_DECISION_DOSSIER.md), [roadmap](../RELEASE_PACKAGING_DISTRIBUTION_ROADMAP.md) and [live selector](../../next.md). Candidate CI pending; no changes to runtime or workflow. Revert docs-only change if scope rejected.

## Operator-local archive preparation (unpublished)

On a non-root Linux amd64 host with existing GCC/CMake/binutils/Git/GNU tar tools, trusted checkout at the reviewed exact commit, choose an existing owner-only output parent (0700), outside the source tree. Run `bash scripts/prepare_native_preview.sh <exact-40-character-HEAD> <private-parent>`. It creates a unique mode-0700 candidate directory, builds from git archive snapshot, verifies extracted archive bytes and preview safety on disposable fixtures and writes SHA256SUMS. A failure cleans its own temporary directory; success retains the candidate privately. No public upload, installation, tag or release. The Ubuntu C17 CI step deletes its temporary candidate after checking. Review actual generated native ELF metadata and SHA256SUMS; these are unsigned observations, not a complete SBOM or independent operator approval. Do not publish the candidate until the remaining gates pass. No credentials, private file data or legal agreements in output.

## Verify a retained native candidate (unpublished)

From a reviewed trusted checkout on non-root Linux amd64, obtain the expected commit and SHA256SUMS SHA-256 independently of the candidate directory (e.g. record through a separately authenticated review channel). Run `bash scripts/verify_native_preview.sh PRIVATE_CANDIDATE EXPECTED_COMMIT EXPECTED_MANIFEST_SHA256`. The verifier copies the exact named regular files to private scratch space, authenticates the manifest against the supplied digest, validates all six listed files and cross-checks archive payload hashes and ELF observations. It streams the two allowed archive members to fixed scratch filenames, never executes the binary, installs or publishes anything. It emits actual ELF dynamic and version information for subsequent dependency review. Do not derive the expected hash solely from an untrusted bundle; SHA-256 is integrity evidence, not a publisher signature. CI derives the expected hash from its own local generation solely to exercise the oracle. Independent operator and legal review remain outstanding. The candidate directory must not be concurrently modified and must be owned by the operator with mode 0700. No public release permission follows from PASS.
