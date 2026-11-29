# Release owner decision dossier — 29 November 2026

**Owner-directed governance reconciliation and ownership review (2026-11-29):** #366 merged at `5e36ae5e30d708c46bda181225dadbd3cd3979d5`; exact PR and integrated-main 13/13 jobs PASS. Checked-in protection and agent full-13 gate verified; live ruleset 27873400 still six contexts, zero mandatory approvals and no bypass. CI-RECONCILIATION-01 closes PARTIAL 5/5 on administrative enforcement gap; no sixth PR. Owner directs moving to rights evidence while the admin dependency remains outstanding; not a waiver of any merge, safety or release gate. OWNER-DECISION-01 becomes ACTIVE governance-only hold, prioritizing [ownership evidence and decision register](../upstream/OWNER_RIGHTS_DECISION_REGISTER.md). Six sampled file histories (maximum ten records each; 40 returned path-history rows, not unique commits) include two account attributions, not established legal identities or rights. LICENSE-01 remains PARTIAL 5/5, no sixth PR. Obtain private rights evidence and qualified legal review; no license selected or granted, no redistribution, release, imports, destructive activation or spend. Agents must require all 13 baseline exact-head/latest-base checks and applicable conditional security checks even before owner/admin updates live protection.

**Owner commercial-direction evaluation (2026-11-29):** [Decision and acceptance gates](../OWNER_COMMERCIAL_AND_LICENSE_DIRECTION.md). Owner continuation on 2026-11-29 authorizes documenting and evaluating the commercial direction: keep the current preview C engine under existing no-redistribution-approval restrictions; evaluate Apache-2.0 only for independently owned future SDK code, subject to rights, provenance, compatibility and qualified legal review; evaluate paid support/integrations and proprietary products as hypotheses; prefer Linux/POSIX API study and independently implemented, measured hypotheses over unauthorized kernel source copying. This is not a license selection/grant, release GO, SDK/FFI implementation authorization, destructive activation, external import, pricing decision, or spend authority. OWNER-DECISION-01 remains a governance-only hold; no reset of any feature budget.

**CI incident closure (2026-11-29):** [#362](https://github.com/Rofikali/Messy-File-Cleaner/pull/362) merged at `b71b3a56c86346456750872733b2b55a3185ca2a`; tested PR head `95513826449d74f9157c6e012f6dcacdb40e88ca`, zero changed files head-to-merge. Exact PR and integrated-main push CI 13/13 jobs PASS each. APT stub oracle 10/10 on both; Docker actual refresh recovered after two failures on PR and one on main, then acquisition/install and runtime/archive verification PASS. Actual download-only retry recovery is stub-verified, not observed in successful Docker logs; underlying network cause and permanent recovery NOT VERIFIED. C17 Release PR: 113 passed/2 capability skips/5 disabled; FCJ4 TSan, independent review and manual real-filesystem recovery NOT VERIFIED. Close CI-RECONCILIATION-01 PARTIAL 3/5, no further polishing. Select OWNER-DECISION-01 as governance-only hold; no implementation PR while required decisions absent. GHCR-01 remains PARTIAL 5/5, FS-01B-FIX preview-only, REL-01 BLOCKED. No release, registry push, security bypass or authorized incremental spend.

**PR #362 CI incident correction (2026-11-29):** Original exact head `a3b9105e040ea41c2d0a1b8d3e3d2b9a1c5f8e3e`: 11/13 jobs PASS; Docker jobs 141284124038 and 141284993215 failed strict APT index refresh; third job 141286826977 passed refresh but package acquisition failed with exit 100; Ubuntu production image job 141284124429 failed refresh. Network connectivity failure observed, underlying routing/mirror cause unverified. Reclassify existing #362 under CI-RECONCILIATION-01 (3/5), not governance exemption or sixth GHCR PR. Candidate retains strict fresh authenticated index retries; separately retries download-only acquisition at most three times, then invokes offline install once without retrying dpkg. No mirror/key/suite/transport or product dependency change, no runtime source change, no security bypass, no release or authorized incremental spend. Stub oracle covers refresh, acquisition, install and cleanup boundaries; actual Docker acceptance and exact-head CI pending; local full project NOT RUN. OWNER-DECISION-01 remains planned until incident reconciliation.

Status: NO GO / governance-only hold. Baseline main 14d866124dc0c3518dc9ad6a5d4de3a8f1987aac; [PR #361](https://github.com/Rofikali/Messy-File-Cleaner/pull/361). This is not a new implementation feature, a GHCR sixth attempt, or approval to publish. The live board remains authoritative.

## Evidence and limits

| Evidence | Result |
| --- | --- |
| PR head 3d2079c1fa8f1500f330d7d9f77ae1b76695188d | 13/13 returned jobs PASS |
| Integrated main push | 13/13 returned jobs PASS |
| C17 Release | 113 passed, 2 skipped, 5 disabled (120 registered); no credit for skipped/disabled tests |
| Local Docker | Policy and workflow contract, non-root/least privilege, archive integrity, preview/refusal passed within CI scope |
| Independent review, FCJ4 TSan, manual host and real backup/crash recovery | NOT VERIFIED; local full project NOT RUN in this reconciliation |

Exact integrated runs: [CMake](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46240360226), [Ubuntu](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46240360217), [Docker](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46240360229), [Makefile](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46240360276). PR runs: 46239256792, 46239256799, 46239256803, 46239256798. CI pass does not constitute security clearance.

## Owner gate register and review lenses

| Gate | Evidence required before change of disposition | Owner/role | Current disposition |
| --- | --- | --- | --- |
| FS-01B source retirement | Preserve preview-only refusal; independent trust/crash design decision, same-UID race and supported-filesystem backup/recovery evidence; no sixth FS-01B-FIX PR | Owner + Linux/security review | PARTIAL 5/5; destructive scope blocked |
| Ownership/license | Identify rights holders, provenance and redistribution conditions; explicit license decision and appropriate legal review | Owner/legal | BLOCKED; LICENSE-01 5/5 exhausted |
| Packaging | Clean supported-host install/upgrade/uninstall and dependency review, candidate identity and rollback | Linux/SRE | PARTIAL 5/5; no sixth PR |
| Supply chain | Trusted publisher identity, version/artifact binding, real signing/verification, independent evidence and rollback | Security/SRE | RELEASE-PIPELINE-01 PARTIAL 5/5 |
| Registry/network | Actual account/package visibility, scoped permissions, TLS/digest/clean-host pull plan, no unnecessary credentials | CCIE/security/SRE | GHCR-01 PARTIAL 5/5; no publication |
| Finance | Actual account billing/limits and budget confirmation; record cash cost, time, maintenance and contingent liability separately | Owner/CA/CFO | INR 0 incremental authorized spend; actual billing/TCO not verified |
| Product/management | Exact preview audience, concrete need, support owner, acceptance, rollback and incident response; no commercial claims | Owner/MBA | Demand/support capacity unverified |
| REL-01 | All applicable gate evidence, explicit exact-version scope approval, independent acceptance and authorized publication plan | Owner | BLOCKED |
| SDK/FFI | Concrete consumer and separately approved C ABI scope; preserve private library budgets and Rust ADR | Owner/architecture | PLANNED / FFI BLOCKED |

## Bounded next action

OWNER-DECISION-01 is an ACTIVE selector **hold**, not an implementation-ready feature. PR #362 was reclassified from a docs-only governance exemption into the existing CI-RECONCILIATION-01 budget (3/5) after a real build incident; this is not a sixth GHCR PR. Hourly/manual continuation first reconciles all authors' actual GitHub state; obtain genuinely missing evidence or explicit decisions, otherwise stop without opening repeat PRs. Never relabel exhausted work. Do not choose a license, assign a version, publish, tag, push an image, spend, import upstream source, enable destructive execution, or start production SDK/FFI under this authorization.

Prefer supported Linux/POSIX interfaces and falsifiable comparisons over source copying; require negative controls, resource ownership, portable fallback, provenance, cost/benefit and rollback. Review lenses are not certification or independent approval. Manual acceptance must use disposable fixtures, no personal files, and record skips/failures. No external account settings changed. No new product dependencies. Revert the docs PR if reconciliation is wrong; do not weaken CI or runtime safety.

See [live board](../../next.md), [ledger](../feature-budget.json), [GHCR assessment](GHCR_01_EVIDENCE_ASSESSMENT.md), [release roadmap](../RELEASE_PACKAGING_DISTRIBUTION_ROADMAP.md), [FS-01B ADR](../architecture/ADR_FS_01B_SOURCE_RETIREMENT_BOUNDARY.md).

## Integrated CI incident evidence

[PR #362](https://github.com/Rofikali/Messy-File-Cleaner/pull/362) and integrated runs [CMake](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46246281567), [Docker](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46246281612), [Ubuntu](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46246281613), [Makefile](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46246281595). 13/13 each; no new production authorization. Remaining owner gates above unchanged.
