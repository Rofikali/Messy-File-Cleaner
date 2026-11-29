# Owner rights decision register — 29 November 2026

**Owner source-origin declaration (2026-11-29):** Owner reports that project source was generated with their AI coding agents and that they did not directly copy source code from Linux, GitHub repositories or other third-party projects. This records the owner's account, not a verified history audit, exclusive copyright title, a guarantee of generated-output originality, or proof that no agent introduced third-party material. RIGHTS-02 source-origin declaration OWNER-ATTESTED; underlying provenance, human contributions, applicable tool terms, dependencies, contracts and actual rights remain subject to review. No source import, license selection/grant, SPDX assignment, redistribution, release, or change to preview-only and merge gates. RIGHTS-03 dependency/notice review is next evidence task.

**Owner account-attribution clarification (2026-11-29):** The repository owner reports that the accounts under discussion are their own (three accounts in total). The sampled histories identify two labels, Rofikali and ramdasbhumi-ai; the third account handle was not supplied or verified. RIGHTS-01 account association is OWNER-ATTESTED, not independently verified identity, actual authorship, copyright title, or assignment. Do not infer a separate contributor merely from those two labels. RIGHTS-02 source/history/rights and RIGHTS-03 dependency obligations remain pending; no license grant, redistribution, release or change to safety/protection gates.

**Status: PENDING OWNER EVIDENCE / NOT CLEARED.** Exact baseline `5e36ae5e30d708c46bda181225dadbd3cd3979d5`. Owner authorized documenting branch protection and advancing ownership/licensing review; not a copyright assignment, license grant or release authorization. Governance-only reconciliation of exhausted feature cycles, no sixth PR under CI-RECONCILIATION-01 or LICENSE-01. Do not post private agreements, emails, identification, or confidential employer/client materials to the public repo.

## Branch-protection checkpoint

#366 exact PR head `310afce88604472b62360f547d51c85fa7df97e5` and integrated main returned 13/13 PASS. [CMake](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46255572899), [Ubuntu](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46255572926), [Docker](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46255572731), [Makefile](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46255572773). Current admin read-back: six required contexts, zero approving reviews, no bypass. [Existing ruleset](https://github.com/Rofikali/Messy-File-Cleaner/rules/27873400) requires owner/admin edit using [checked-in target](../../.github/rulesets/autopilot-main-no-human-review.json) and verified read-back; connector lacks administrative write. Seven missing contexts remain. Full 13 baseline exact-head/latest-base and applicable conditional security checks mandatory for agents regardless. No settings change made. CI-RECONCILIATION-01 PARTIAL 5/5; no sixth PR.

## New observed attribution evidence

Sampled per-path commit endpoint at exact baseline, maximum ten entries per path. 40 returned path-history rows (commits may repeat). Not full history, not content origin or legal rights verification. Account labels are public GitHub attribution only; may correspond to the same person, another contributor or an account used by an agent. Do not infer identity, ownership, assignment or wrongdoing.

| Path | Returned rows | Account labels | Selected trace |
| --- | ---: | --- | --- |
| src/main.c | 10 | Rofikali | [ea439b8](https://github.com/Rofikali/Messy-File-Cleaner/commit/ea439b85dd76f6383728ac7852a7d492d4f3ee30) |
| src/core/lf_queue.c | 4 | Rofikali; ramdasbhumi-ai | [3df1282](https://github.com/Rofikali/Messy-File-Cleaner/commit/3df12820ef84d3b92a25962115035c45bd6c81ad) |
| src/classifier/classifier.c | 6 | Rofikali; ramdasbhumi-ai | [a238912](https://github.com/Rofikali/Messy-File-Cleaner/commit/a23891248b3b5b3a8ca712a2cc52dd00c5511695), [4c9a3ca](https://github.com/Rofikali/Messy-File-Cleaner/commit/4c9a3cac4cd823acb5e0900bca79ddf5baa42277) |
| src/scanner/scanner.c | 10 | Rofikali | [1981089](https://github.com/Rofikali/Messy-File-Cleaner/commit/198108970989e96367c1aaca93b782308369fa41) |
| include/core/lf_queue.h | 5 | Rofikali; ramdasbhumi-ai | [3df1282](https://github.com/Rofikali/Messy-File-Cleaner/commit/3df12820ef84d3b92a25962115035c45bd6c81ad) |
| Dockerfile | 5 | Rofikali | [9551382](https://github.com/Rofikali/Messy-File-Cleaner/commit/95513826449d74f9157c6e012f6dcacdb40e88ca) |

## Owner and counsel decision register

| ID | Required evidence or decision | Status |
| --- | --- | --- |
| RIGHTS-01 | Owner reports common account ownership for the two observed labels and three accounts total; third handle unspecified; independent identity/authority verification and actual authorship/rights remain separate | OWNER-ATTESTED / NOT INDEPENDENTLY VERIFIED |
| RIGHTS-02 | Owner reports AI-agent generation and no direct copying from Linux, GitHub or other third-party projects. Independently review source/history, human contributions, tool terms, generated material, contracts and rights per component | OWNER-ATTESTED SOURCE ORIGIN / RIGHTS NOT VERIFIED |
| RIGHTS-03 | Review exact shipped artifact dependency/notice/source obligations, including base image and static/dynamic code; existing 92-row metadata inventory is not legal clearance | PENDING |
| RIGHTS-04 | Identify intended distribution model: current CLI, independently owned future SDK, commercial support/integrations; evaluate MIT, Apache-2.0, GPL-2.0-only and proprietary terms after provenance | PENDING |
| RIGHTS-05 | Qualified copyright counsel review for relevant jurisdictions, written owner license decision and precise scope; prepare required notices/source offers only after rights verified | BLOCKED |
| RIGHTS-06 | Separate REL-01 approval for exact version and assets after safety, clean-host, trust and registry gates | BLOCKED |

For Indian copyright review, [Copyright Act 1957 Chapter IV](https://copyright.gov.in/Copyright_Act_1957/chapter_iv.html), sections 17–19, addresses first ownership (subject to exceptions), assignment and form/scope of assignment. Account administration is not copyright title. Seek qualified counsel for contracts, AI-generated material, territorial scope and assignments; no legal conclusion here. [Linux kernel licensing rules](https://www.kernel.org/doc/html/latest/process/license-rules.html) distinguish GPL-2.0-only kernel licensing and syscall exception; native API use does not grant rights to copied kernel internals. Check actual file licenses and combination obligations. [Apache License 2.0](https://www.apache.org/licenses/LICENSE-2.0) remains an evaluation option for independently owned SDK code, not a blanket license. No source import.

## Stop conditions

Preserve preview-only C engine and private research, no production ABI/FFI, no license/SPDX grant, release, redistribution, registry push, account settings change, or spend. LICENSE-01 PARTIAL 5/5; no sixth PR. Owner/legal evidence is a governance hold not another implementation feature. No repeat status-only PR if evidence absent. Local/manual and independent legal acceptance NOT RUN. Candidate CI pending. Rollback by reverting this docs-only reconciliation. See [license assessment](LICENSE_01_EVIDENCE_ASSESSMENT.md), [commercial direction](../OWNER_COMMERCIAL_AND_LICENSE_DIRECTION.md), [live board](../../next.md).
