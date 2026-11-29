# LICENSE-01 — Licensing and provenance decision packet

**Owner commercial-model direction (2026-11-29):** In response to the explicit model-evaluation question, owner said go ahead: evaluate a free-of-charge native preview CLI (license undecided), Apache-2.0 candidate for a future independently owned and rights-cleared C SDK (.a/.so), compatible separately approved Rust FFI, and optional paid support, enterprise integration and separately developed premium products. This approves further evaluation only, not a license grant, final prices, production development, redistribution or release. RIGHTS-03 PARTIAL: latest integrated-main Docker evidence has 92 notice rows exactly matching historical TSV (66 distinct hashes), one direct ELF NEEDED libc.so.6, 94/94 metadata-only SPDX entries NOASSERTION; actual notice texts, complete linkage, corresponding-source arrangements and legal clearance unverified. RIGHTS-04 evaluation direction OWNER-APPROVED; RIGHTS-05 counsel and explicit scope/rights clearance BLOCKED; RIGHTS-06 release BLOCKED. [Evidence: PR #369](https://github.com/Rofikali/Messy-File-Cleaner/pull/369#issuecomment-7255202046), [model briefing](https://github.com/Rofikali/Messy-File-Cleaner/pull/369#issuecomment-7255232667). No sixth PR, source import, license/SPDX grant, destructive activation, paid commitment or publication. Existing 13-job agent gate, six-context live ruleset admin gap, and preview-only safety remain binding.

**Owner source-origin declaration (2026-11-29):** Owner reports that project source was generated with their AI coding agents and that they did not directly copy source code from Linux, GitHub repositories or other third-party projects. This records the owner's account, not a verified history audit, exclusive copyright title, a guarantee of generated-output originality, or proof that no agent introduced third-party material. RIGHTS-02 source-origin declaration OWNER-ATTESTED; underlying provenance, human contributions, applicable tool terms, dependencies, contracts and actual rights remain subject to review. No source import, license selection/grant, SPDX assignment, redistribution, release, or change to preview-only and merge gates. RIGHTS-03 dependency/notice review is next evidence task.

**Owner account-attribution clarification (2026-11-29):** The repository owner reports that the accounts under discussion are their own (three accounts in total). The sampled histories identify two labels, Rofikali and ramdasbhumi-ai; the third account handle was not supplied or verified. RIGHTS-01 account association is OWNER-ATTESTED, not independently verified identity, actual authorship, copyright title, or assignment. Do not infer a separate contributor merely from those two labels. RIGHTS-02 source/history/rights and RIGHTS-03 dependency obligations remain pending; no license grant, redistribution, release or change to safety/protection gates.

**Owner-directed governance reconciliation and ownership review (2026-11-29):** #366 merged at `5e36ae5e30d708c46bda181225dadbd3cd3979d5`; exact PR and integrated-main 13/13 jobs PASS. Checked-in protection and agent full-13 gate verified; live ruleset 27873400 still six contexts, zero mandatory approvals and no bypass. CI-RECONCILIATION-01 closes PARTIAL 5/5 on administrative enforcement gap; no sixth PR. Owner directs moving to rights evidence while the admin dependency remains outstanding; not a waiver of any merge, safety or release gate. OWNER-DECISION-01 becomes ACTIVE governance-only hold, prioritizing [ownership evidence and decision register](OWNER_RIGHTS_DECISION_REGISTER.md). Six sampled file histories (maximum ten records each; 40 returned path-history rows, not unique commits) include two account attributions, not established legal identities or rights. LICENSE-01 remains PARTIAL 5/5, no sixth PR. Obtain private rights evidence and qualified legal review; no license selected or granted, no redistribution, release, imports, destructive activation or spend. Agents must require all 13 baseline exact-head/latest-base checks and applicable conditional security checks even before owner/admin updates live protection.

**Owner commercial-direction evaluation (2026-11-29):** [Decision and acceptance gates](../OWNER_COMMERCIAL_AND_LICENSE_DIRECTION.md). Owner continuation on 2026-11-29 authorizes documenting and evaluating the commercial direction: keep the current preview C engine under existing no-redistribution-approval restrictions; evaluate Apache-2.0 only for independently owned future SDK code, subject to rights, provenance, compatibility and qualified legal review; evaluate paid support/integrations and proprietary products as hypotheses; prefer Linux/POSIX API study and independently implemented, measured hypotheses over unauthorized kernel source copying. This is not a license selection/grant, release GO, SDK/FFI implementation authorization, destructive activation, external import, pricing decision, or spend authority. OWNER-DECISION-01 remains a governance-only hold; no reset of any feature budget.

**Status: PROPOSED / NOT CLEARED FOR REDISTRIBUTION.** Baseline main `a5c845c0cb934cafcde50021f17ac9cc6b204079`, inspected 2026-11-28. No license selected or granted, code import, dependency, tag, package publication, or release authorization. FS-01B-FIX and REL-01 remain blocked.

## Observed baseline and inventory limits

- Exact-ref fetches of root LICENSE, LICENSE.md, COPYING and NOTICE returned HTTP 404. This is a limited filename check, not a complete recursive audit or proof of ownership.
- [Upstream registry](upstream-registry.json) reports PENDING_OWNER_DECISION, external imports BLOCKED, and an empty component list. This is a recorded status, not proof that no historical third-party implementation exists.
- CMake declares Threads for the C runtime; Python3 interpreter and private library experiments occur in the test configuration. Dockerfile uses ubuntu:24.04 in build/runtime, and build-essential, cmake and ninja-build for compilation. Existing [supply-chain evidence](../security/SUPPLY_CHAIN_REFERENCE.md) reports pinned action declarations, mutable base/runner/APT and a local-only Rust test crate at its earlier snapshot. Exact transitive packages, licenses, linked binaries, Cargo and container contents require fresh artifact-level verification; this packet does not certify them.
- The [reuse policy](UPSTREAM_REUSE_POLICY.md) distinguishes independent implementation and API study from imported source. Existing Linux-inspired C research and native API references are not a blanket claim of original authorship or kernel code ownership. Review source history, contributors, generated code, copied snippets and notices before asserting rights.

## Owner choices (options, not selected terms)

| Option | Distribution implications | Tradeoff |
| --- | --- | --- |
| MIT | Permissive; preserve required notice | Simple adoption; no explicit patent grant comparable to Apache-2.0 |
| Apache-2.0 | Permissive, express patent terms and notice obligations | Useful for SDK adoption if provenance and compatibility clear; not generally compatible with GPL-2.0-only combined distribution |
| GPL-2.0-only | Copyleft obligations for covered combined distributions | Suitable only if ownership, component compatibility and open-source distribution strategy align |
| Proprietary / separately negotiated terms | Owner retains control of owned material; third-party obligations still apply | Requires tailored terms and rights verification; no automatic permission to incorporate incompatible code |

Commercial use is possible under open-source licenses; charging fees and exclusive rights are different questions. No dual-license strategy without sufficient rights. Prefer evaluating Apache-2.0 for independently owned code if broad commercial SDK adoption is the goal, but keep the choice pending until history and legal review support it. No license text installed by this PR.

Linux kernel distribution is generally GPL-2.0-only with an explicit syscall exception for relevant UAPI use. Normal native API use does not by itself impose the kernel license on an application, but the exception does not automatically authorize copying internal kernel code. Check exact per-file SPDX terms, exceptions and derivative-work/combination questions; static or dynamic linkage alone does not settle compatibility.

## Evidence required before release or import

For each shipped component record source URL, exact version/commit, paths and hash, copyright, SPDX expression and exceptions, required notices, changes, build/runtime/test scope, distribution/linkage relationship, obligations and review decision. Inventory the actual binary dynamic dependencies, any static objects, package files, base image and transitive packages. Keep test tools separate from runtime; container redistribution requires its own inventory. Record unresolved provenance as BLOCKED, never guess a license. Maintain SBOM and license notices for the exact candidate; validate no unapproved source import. Document owner approval of license and redistribution scope separately from REL-01 safety approval. No external publication during this phase.

## Review and evidence

Sources: [GitHub licensing guidance](https://docs.github.com/en/repositories/managing-your-repositorys-settings-and-features/customizing-your-repository/licensing-a-repository), [Linux kernel licensing rules](https://docs.kernel.org/process/license-rules.html), [OSI license texts](https://opensource.org/licenses). Legal review and ownership confirmation remain pending; this is engineering/commercial planning, not a legal opinion. L1–L7: reproducible provenance and narrow scope; CISSP/SRE: supply-chain integrity and verified artifacts; CCIE: no networking change; CA/CFO: no authorized spend, review/maintenance costs unmeasured; MBA/management: licensing affects SDK adoption and commercial options, not automatic revenue. Local artifact inventory, exhaustive history review, legal signoff and manual release acceptance NOT RUN. Rollback by reverting this design documentation; runtime unchanged.

## 2026-11-29 evidence-only follow-up

[Exact preview source provenance inventory](PREVIEW_SOURCE_PROVENANCE_INVENTORY.md) records source/header/config blob IDs; no license choice or rights clearance. FS-01B-FIX closes PARTIAL; all release gates remain.

## Runtime evidence collection candidate

See [preview inventory](PREVIEW_SOURCE_PROVENANCE_INVENTORY.md#unpublished-runtime-evidence-candidate). No license decision or clearance; exact-head observations pending.

## Copyright record evidence follow-up

See [preview inventory](PREVIEW_SOURCE_PROVENANCE_INVENTORY.md#runtime-copyright-evidence-candidate). Evidence only; no license text installed, owner selection, legal clearance or redistribution.

## Final evidence assessment candidate

[Evidence assessment](LICENSE_01_EVIDENCE_ASSESSMENT.md) and [92-row metadata snapshot](preview-runtime-notice-evidence.tsv) preserve observed results and distinguish legal gates from technical evidence. No license choice or clearance; candidate CI pending.
