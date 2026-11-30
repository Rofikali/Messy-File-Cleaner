# Gated product development and commercialization roadmap

**Owner-approved intended licensing direction for legal review (2026-11-30):** In response to the explicit question whether to approve the proposed licensing model as the intended direction for further legal review, without yet granting a license or authorizing publication, owner replied 'Go ahead'. RIGHTS-04 direction approved: free-of-charge preview-only native CLI (actual license/redistribution terms remain undecided); Apache-2.0 candidate for independently rights-cleared future C SDK (.a/.so); compatible separately reviewed Rust FFI licensing; paid support and commercial enterprise integration; independently developed and rights-cleared proprietary premium features. No blanket Apache grant, dual-license commitment, pricing, ownership finding, or implication that free price means open source. Resolve shared-core/component boundaries and patent, attribution, notice, source-delivery and compatibility obligations before any scope-specific license grant; qualified counsel to review AI generation/human contributions, tool terms, contracts and actual third-party inputs, including the complete tagged source tree and exact artifact linkage. Do not publish private counsel records, identities, contracts or unredacted evidence in this repository. Prepare a private decision packet; record only nonconfidential outcome and unresolved items. #391 merged at `051cf94a249969cc88b8f7214c9c35f35cf15b7e`, exact PR head `f1db5c36d0d7071e8ea127e7931436a3d061a00f` 13/13 jobs PASS; integrated push 14/14 jobs PASS including performance. HYGIENE-02 DONE 1/5, OWNER-DECISION-01 ACTIVE governance-only hold. RIGHTS-03 PARTIAL; RIGHTS-05/06 BLOCKED; actual license grant, legal clearance, independent host acceptance (DEFERRED/NOT_RUN), trusted publisher and explicit exact-version release GO remain separate. No new implementation, source import, license/SPDX assignment, distribution, tag/release modification, signing, account/permissions change or expenditure. Preserve existing five-PR ceilings and fail-closed preview-only boundary. If further evidence/decisions are unavailable, stop rather than open status-only PRs.

Owner-directed planning, 2026-11-29. Baseline main `ff768b209677c284bd35ac405eaa5ae207b04098` (#383); exact PR head `7c3fc42430915507a09401ee328957c49626842c` returned 13/13 successful jobs. Separate integrated-main checks not independently verified in this checkpoint. This roadmap records planned work, not approval to implement, publish, spend, grant licenses or waive gates.

## Current state and non-negotiable boundaries

- Public source-only pre-release v0.1.0-alpha.1 previously verified by #382; no uploaded native assets at that read-back. Current release metadata not reverified. Tag `3211072a4baa5def17630e35a97c9f3f0ea53350` differs from retained candidate source `9c5a0363ef5d66ed3bf68ce781e9029077283112`. Do not retag silently or claim equivalent provenance. Recommend return to draft pending rights review; no release-write action authorized here.
- Owner-observed exact private native candidate preparation, integrity and disposable-fixture acceptance PASS; separate-host acceptance DEFERRED / NOT_RUN (owner cannot test elsewhere). No repeat requests or purchases. An alternative assurance policy, if ever proposed, requires explicit decision and evidence, not an inferred pass.
- FS-01B-FIX, REL-01, LICENSE-01, PACKAGING-01, RELEASE-PIPELINE-01, GHCR-01 and CI-RECONCILIATION-01 retain exhausted budgets and existing PARTIAL statuses. OWNER-DECISION-01 stays ACTIVE governance-only. No new implementation feature activated, budget reset or sixth PR. New scope must have distinct acceptance criteria, owner authorization and ledger entry before implementation.
- Preview-only runtime; destructive moves, deletion, forced mutation, automatic source retirement and writable recovery remain disabled until their separate safety gates pass. No new dependencies or external code import. No spending; verify actual billing limits before any future commitment.

## Ordered roadmap and acceptance gates

| Phase / milestone | Work and measurable exit evidence | Present status |
| --- | --- | --- |
| 1. Engineering foundation | C11/C17/C23, protected main, preview boundary, private archive/manifest and operator observations; keep regression evidence and unsupported cases | Implemented foundation, not production certification |
| 2A. RIGHTS-03 | Trace exact native archive members, compiler startup/static link inputs, libc version and actual applicable notice/license text; distinguish build tools, installed runtime, bundled components and tagged source archives; artifact-specific SBOM and source obligations | PARTIAL; evidence missing |
| 2B. RIGHTS-05 | Review provenance, human/AI contributions and applicable terms, contracts and rights; qualified legal review and explicit scoped CLI license decision; keep confidential evidence private | BLOCKED |
| 2C. Source release reconciliation | Owner verifies current release metadata, corrects notes and considers draft until rights clearance; preserve tag/history, no assets or license claims | Owner action pending |
| 3A. Publisher mechanism | Separate approval of keyless CI build attestation proposal or owner detached-signature route; no retroactive CI-build provenance for private archive; review identity, least privilege, pinned actions, verification and revocation | Proposal documented, not implemented |
| 3B. Native release candidate | Build exact authorized ref, retain actual archive/manifest, artifact-specific SBOM, required notices and authenticated provenance; test exact resulting bytes and wrong identity/digest controls; resolve applicable independent acceptance requirement | BLOCKED |
| 3C. RIGHTS-06 / release GO | Explicit version, commit, audience, allowed assets, legal/acceptance/trust evidence, rollback/withdrawal and support scope; only then publish verified bytes | BLOCKED |
| 4A. DEB/APT | Separate authorized scope, actual clean install/upgrade/uninstall/purge and preservation tests; dependency metadata, signed repository/index if APT chosen, rollback and support matrix; no claim apt install works yet | LATER; PACKAGING-01 exhausted |
| 4B. Docker/GHCR | Separate authorized scope, hardened non-root image, exact OCI digest, actual SBOM/license/notice and source obligations, registry visibility, attestation, pulling by digest and lifecycle/rollback; check registry costs before push | LATER; GHCR-01 exhausted |
| 4C. Platform expansion | Evaluate ARM64 and additional distributions only with measurable user need, supported compiler/kernel/glibc/filesystem matrix and hardware-specific CI/acceptance | LATER |
| 5. Advanced engine promotion | Review existing research before changes: arenas/pools and cache locality, atomic queues/workers, filesystem boundary/race defenses, io_uring/batched I/O, inotify/epoll/timerfd, journal/crash recovery, SIMD/AVX2 fallback, fuzzing/sanitizers/fault injection, observability; require hypothesis, baseline, correctness/negative controls, portability, measured benefit and rollback for each | Research exists; production promotion separately gated |
| 6A. PRODUCTION-SDK-01 | Concrete consumer and approved license; stable versioned C API/ABI, opaque handles, allocator ownership/lifetime, error and thread-safety contracts, symbol visibility, compatibility tests for .a/.so, packaging and maintenance | LATER; no production SDK approval |
| 6B. RUST-FFI-EVAL-01 / future production FFI | Preserve test-only scope and existing budget; review ADR, safe ownership/borrowing, unwind boundary, ABI/version contract and C/Rust consumer tests after accepted SDK; production requires separate approval | Existing evaluation BLOCKED; no production FFI |
| 7. PRODUCT-ADOPTION-01 / BIZ-01 | Validate actual customers and support capacity with consent-based feedback, no private filenames/telemetry by default; evaluate free CLI, separately rights-cleared Apache-2.0 candidate SDK, compatible FFI, paid support/integration and independently developed commercial products | LATER; no prices, license grant or revenue claims |

Phase numbering reconciles the previous six-phase overview and its separate advanced engine section into seven phases. The ten immediate milestones remain RIGHTS-03, RIGHTS-05, public source release reconciliation, publisher mechanism approval, native candidate preparation, exact release authorization, DEB/APT, GHCR, C SDK and Rust FFI. These are dependencies, not completion checkmarks; the last four cannot proceed under the current hold.

## Proposed release assets (not present public assets)

Native `file-cleaner-v0.1.0-alpha.1-linux-amd64.tar.gz`, authenticated `SHA256SUMS`, artifact-specific SPDX SBOM, verified provenance material (format chosen with actual mechanism), approved LICENSE and applicable THIRD_PARTY_NOTICES/source obligations. Exact future version and asset set subject to approval; do not overwrite the retained candidate or public tag. Proposed APT and GHCR installation commands are not currently supported methods.

## Evidence-first engineering and multidisciplinary review

| Review lens | Exit criteria |
| --- | --- |
| L1–L2 | Correctness, failure handling and reproducible unit/integration tests |
| L3–L4 | Modular ownership, portable fallbacks, regression and benchmark evidence |
| L5–L6 | Interface stability, integration, runtime and lifecycle support |
| L7 | Architecture, dependency decisions, risk and rollback across releases |
| CISSP | Threat model, least privilege, provenance, fail-closed verification and disclosure |
| CCIE | Network isolation, trust boundaries, distribution integrity and minimum permissions |
| Linux/SRE | Supported kernel/FS matrix, resource limits, observability, recovery and lifecycle tests |
| CA/CFO | INR 0 incremental authorized expenditure; account for actual CI/storage/owner time/support cost and potential liability |
| MBA | Customer problem, differentiation, adoption, pricing hypotheses and measurable support economics |
| Management | Named dependencies, acceptance criteria, risk register, priority and explicit GO/NO-GO |

Use documented Linux/POSIX interfaces and independently implemented, falsifiable hypotheses; prefer measured improvements over copying kernel internals. Any proposed source reuse requires file-level provenance, license compatibility and prior authorization. Avoid rewriting proven features merely to generate PRs. Review lenses are not professional certification or independent legal review.

## Agent execution and handoff

Manual “go ahead” or hourly automation must first reconcile main, PRs, exact-head and latest-base required 13 baseline jobs plus applicable conditional checks, current ledger and external evidence. Keep the four mandatory root docs and all affected scoped docs synchronized in a single PR. Five opened PRs maximum per approved feature, stop earlier when acceptance is met or blocked; retry failures within the same PR, never bypass required checks, reset budgets or auto-mark completion. New roadmap planning is governance-exempt, not a new implementation cycle. When genuinely new evidence is absent, stop rather than churn status PRs.

Current actionable work: consolidate actual rights/linkage/notice evidence already available and prepare private counsel review material; do not infer legal clearance from an AI-generated codebase, public repository, checksum, CI pass or owner continuation. No qualified counsel response, externally authenticated publisher or independent host result available. No further runtime work or release publication authorized by this document. Preserve the owner-only acceptance decision. Rollback documentation by reverting the docs-only PR.

Related: [live board](../next.md), [feature ledger](feature-budget.json), [owner rights register](upstream/OWNER_RIGHTS_DECISION_REGISTER.md), [native preview plan](quality/FIRST_NATIVE_PREVIEW_RELEASE_PLAN.md), [owner decision dossier](quality/RELEASE_OWNER_DECISION_DOSSIER.md), [existing distribution roadmap](RELEASE_PACKAGING_DISTRIBUTION_ROADMAP.md), [commercial direction](OWNER_COMMERCIAL_AND_LICENSE_DIRECTION.md), [business strategy](PRODUCT_AND_BUSINESS_STRATEGY.md).
