# Owner commercial and licensing direction — 29 November 2026

**Owner-directed governance reconciliation and ownership review (2026-11-29):** #366 merged at `5e36ae5e30d708c46bda181225dadbd3cd3979d5`; exact PR and integrated-main 13/13 jobs PASS. Checked-in protection and agent full-13 gate verified; live ruleset 27873400 still six contexts, zero mandatory approvals and no bypass. CI-RECONCILIATION-01 closes PARTIAL 5/5 on administrative enforcement gap; no sixth PR. Owner directs moving to rights evidence while the admin dependency remains outstanding; not a waiver of any merge, safety or release gate. OWNER-DECISION-01 becomes ACTIVE governance-only hold, prioritizing [ownership evidence and decision register](upstream/OWNER_RIGHTS_DECISION_REGISTER.md). Six sampled file histories (maximum ten records each; 40 returned path-history rows, not unique commits) include two account attributions, not established legal identities or rights. LICENSE-01 remains PARTIAL 5/5, no sixth PR. Obtain private rights evidence and qualified legal review; no license selected or granted, no redistribution, release, imports, destructive activation or spend. Agents must require all 13 baseline exact-head/latest-base checks and applicable conditional security checks even before owner/admin updates live protection.

**Status:** owner approved documenting and evaluating the proposed direction; NOT a license grant, legal clearance, pricing approval, production authorization or release GO. Baseline `303f1616d7b37e00d67bb31b0bc96f4c17b41f41` (#363). PR and integrated-main CI each 13/13 returned jobs PASS. No open PRs at baseline. Current executable is preview-only; destructive operations refused. OWNER-DECISION-01 remains ACTIVE as governance-only hold. Preserve every existing feature budget.

## Product and distribution decisions

| Track | Direction for evaluation | Gate before implementation/distribution |
| --- | --- | --- |
| Current C engine / local CLI | Keep existing no-redistribution-approval restrictions; first candidate preview-only, not a completed file mover | Rights and legal review, exact supported host/fixture acceptance, trusted artifacts and explicit version/scope GO |
| Developer SDK (.a/.so) | Evaluate Apache-2.0 for independently owned future code; MIT, GPL-2.0-only and proprietary options remain open | Concrete consumer, independently established ownership, component license compatibility, stable versioned C API/ABI, symbol/ownership/lifetime and support plan; separate feature approval |
| Rust FFI | Retain test-only research; no production FFI | Accepted C ABI, concrete consumer, separate safety and maintenance evaluation |
| Services | Test hypotheses for paid support, integration and separately licensed proprietary products | Actual customer need, support capacity, agreed terms, ownership, cost and privacy/security review; no prices or revenue forecast |
| Linux kernel adaptation | Prefer documented UAPI/POSIX/native interfaces and independent implementations with hypothesis, alternatives, negative controls and measured cost/benefit | Per-file provenance/license/exception analysis before any proposed source reuse; no external import authorized |

A public repository does not by itself grant a redistribution license. Apache-2.0's express patent provisions can support SDK adoption but obligations and compatibility must be reviewed for the actual combined distribution. No blanket grant, SPDX assignment, dual-license promise, or assumption of ownership. Native syscall usage is distinct from copying internal kernel implementation. See [license decision packet](upstream/LICENSE_PROVENANCE_DECISION.md) and [upstream reuse policy](upstream/UPSTREAM_REUSE_POLICY.md).

## Evidence and limitations

- #363 merged at the exact baseline above. Integrated [CMake](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46246787134), [Docker](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46246787138), [Ubuntu](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46246787086) and [Makefile](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46246787074) all passed, 13/13 jobs. [C17 Release job](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46246787134/job/141295633145): 113 passed, two capability skips, five disabled historical destructive tests (120 registered); no credit for skipped/disabled cases. Preview binary boundary/private package tests PASS. [Docker job](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46246787138/job/141295632830): non-root, hardened runtime, preview/refusal, local archive integrity and ephemeral test signature PASS; not independent release trust.
- Compare `45e8fa95f694808e87e68e9944c74f4b9d01811e` to baseline: 65 commits, returned changed paths do not include the 24 historically inventoried production source/header/config paths. CMake confirms ten production units and exclusion of legacy mover and writable journal. This comparison is not a complete per-blob re-verification, ownership audit or history audit. Sampled ten recent src/main.c commits show repository owner account attribution, not rights proof. Contributor-list endpoint rejected; complete ownership unverified. [Historical inventory](upstream/PREVIEW_SOURCE_PROVENANCE_INVENTORY.md).
- Upstream registry reports PENDING_OWNER_DECISION, imports BLOCKED and empty registered components. No root LICENSE/COPYING/NOTICE observed in returned root listing; zero returned GitHub releases. Tags, actual GHCR inventory/visibility, billing and limits NOT VERIFIED. Issues disabled (issue creation HTTP 410); do not alter repository settings to bypass this.
- Independent local build/manual fixture acceptance NOT RUN; independent reviewer, FCJ4 TSan and full recovery acceptance remain unverified. Do not infer permanent network recovery or full license/SBOM compliance from CI.

## Acceptance plan and roles

| Gate | Evidence / decision | Review lens |
| --- | --- | --- |
| Rights | Identify rights holders, actual grants, contributor history, adapted/generated material, per-component obligations, intended distribution model; qualified legal review | Owner/legal, security |
| Filesystem | Exact preview candidate; no mutation on disposable files; record kernel, UID, mount/fs, supported/unsupported scenarios, byte/path/inode preservation and failure results; no destructive tests on personal data | L1–L7, Linux, CISSP |
| Packaging | Clean supported-host configured install, removal and rollback, dependency/notice mapping, exact binary/package hashes; private unpack is not configured installation | SRE, Linux |
| Supply chain | Trusted publisher identity, signed exact artifacts, independent verification, local-only policy until explicit authorization | CISSP, SRE, CCIE |
| Finance | Actual cash costs, CI minutes, owner time, maintenance, support, liability and registry limits; unknown values stay unknown; authorized incremental spend INR 0 | CA/CFO |
| Adoption | Intended preview audience, actual user need and support owner; collect consent-based feedback without collecting private filenames; compare support demand against capacity | MBA, management |
| Final GO | Explicit exact version, distribution scope, evidence and authorization after applicable gates; no automatic tag/package/registry push | Owner |

## Stop and rollback

This document is a decision record, not another feature attempt. CI-RECONCILIATION-01 PARTIAL 3/5; FS-01B-FIX, LICENSE-01, PACKAGING-01, RELEASE-PIPELINE-01 and GHCR-01 remain PARTIAL 5/5. REL-01 remains BLOCKED. No sixth PR, no arbitrary new feature, no automatic implementation while hold prerequisites are missing. Hourly/manual agents reconcile actual GitHub state; gather genuinely new evidence or stop. Do not alter code, dependency, license, account settings, publish, spend, activate destructive operations or import external code under this approval. Revert this docs-only change if direction is rejected. Candidate CI and independent review pending.

See [live board](../next.md), [feature ledger](feature-budget.json), [owner dossier](quality/RELEASE_OWNER_DECISION_DOSSIER.md), [release roadmap](RELEASE_PACKAGING_DISTRIBUTION_ROADMAP.md), and [product strategy](PRODUCT_AND_BUSINESS_STRATEGY.md).
