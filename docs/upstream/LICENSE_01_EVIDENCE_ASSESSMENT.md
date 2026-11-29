# LICENSE-01 — Final evidence assessment (candidate)

Baseline main `4f40ce7d89f125072e7ac5d168e1274b6a75768b`, 2026-11-29. Evidence-only; no project license selection, redistribution or release approval.

## Verified results

- #345 merged; exact head 67c6618ce90d661d36c687e6e2f295068e2e1b47, four returned workflow families, 13/13 jobs PASS; C17 Release 110 passed, 2 capability skips, 5 historical destructive tests disabled (117 registered). Binary boundary PASS. Head-to-main compare returned zero changed files. FCJ4 TSan not returned for this head; independent review and separate integrated-main CI NOT VERIFIED.
- [Docker job 141218429754](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46221957792/job/141218429754) observed ELF64 PIE linux/amd64, interpreter /lib64/ld-linux-x86-64.so.2, sole direct NEEDED libc.so.6, no RPATH/RUNPATH. Installed libc6:amd64 2.39-0ubuntu8.9. This is direct dynamic metadata, not a complete linkage/ownership map.
- 92 installed packages; 92 conventional copyright records present, zero missing/unreadable or outside doc tree. The [TSV snapshot](preview-runtime-notice-evidence.tsv) transcribes all 92 six-field rows from the job log, with exact package identity/order matched to the same-job installed package list. Header added for review. CI-reported digest is of the headerless original, not the TSV with header; digest not independently recomputed in this review. No copyright text copied.
- Compare [#344 Docker job](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46221599383/job/141217310662): binary SHA-256 and normalized package inventory SHA-256 matched #345; local image config IDs differed. This is two observations, not a reproducible-build certification.

| Identity | Observed value |
| --- | --- |
| #345 local image config ID | sha256:b2a5660a2ce49f0b5efc774c3dfcc8675d702bad6765ad29f11cbc5e76df1a17 |
| #344 local image config ID | sha256:600b0d275e8df89ba45f854a271fbd53e3f54fcbf528f7d6ba3ec27a309ce969 |
| Binary SHA-256 (both) | 86121bba6dede92afdd9058d8a81345c2b827cfea63a681bc66a9c883bf09472 |
| Package inventory SHA-256 (both) | bf51d41e8e97a25ab58c403d6d37ea637a0c7826e6faa1b03bcf7b26cff2a10f |
| #345 notice inventory SHA-256 (CI reported) | 9d221e8f82febc5b549b17b5b13a3bae37526be91d774eee90354f1794f14905 |

## Remaining gates

| Gate | Status / required evidence |
| --- | --- |
| Source identity | 24 exact Git blobs recorded; not complete repo/history/ownership proof |
| Project license | BLOCKED: explicit owner decision after rights and compatibility review |
| Source history and contributor rights | NOT VERIFIED: audit source, copied/adapted snippets, generated material, authorship and grants |
| Third-party obligations | NOT VERIFIED: inspect actual notice text, common-license references, bundled material and distribution obligations; no inferred SPDX assignments |
| Artifact mapping | PARTIAL: exact image config ID and ELF metadata, but resolved library paths, static inputs, full container files/layers and complete SBOM not verified |
| Redistribution | BLOCKED: qualified legal review and explicit scope approval |
| Release | BLOCKED: FS-01B preview-only containment is PARTIAL; manual backup/recovery/operator acceptance and exact-version owner GO absent |

## Owner decision boundary

See [existing decision packet](LICENSE_PROVENANCE_DECISION.md). No choice between MIT, Apache-2.0, GPL-2.0-only or proprietary terms is made here. Apache-2.0 remains an option to evaluate for independently owned SDK code, not permission to license material or combine incompatible components. Owner must identify intended distribution model and confirm rights with qualified legal review. No import of kernel internals; native API research remains distinct from source copying. No spend or publication authorized.

## Delivery decision

This fifth candidate consolidates verified evidence, not legal acceptance. After applicable CI and merge, close evidence cycle PARTIAL 5/5, no sixth PR; owner/legal gates remain BLOCKED. No production change, dependency, license grant, SPDX assignment, source import, package/tag/image publication or release. Local/manual/history/legal acceptance NOT RUN. The candidate CI is pending. Revert documentation if evidence transcription is wrong; no runtime change.
