# GHCR-01 — Final local distribution assessment (PARTIAL)

**Release decision reconciliation (2026-11-29):** [#361](https://github.com/Rofikali/Messy-File-Cleaner/pull/361) merged at `14d866124dc0c3518dc9ad6a5d4de3a8f1987aac`; exact PR head `3d2079c1fa8f1500f330d7d9f77ae1b76695188d`, 13/13 returned PR jobs and 13/13 separate integrated-main push jobs PASS across CMake, Ubuntu, Docker and Makefile. GCC C17 Release: 113 passed, 2 capability skips, 5 historical disabled (120 registered). Docker policy/workflow contract, local archive and runtime checks PASS; no universal publication guarantee. GHCR-01 closed PARTIAL 5/5, no sixth PR. FCJ4 TSan, independent review, real filesystem recovery, license clearance, actual registry billing/visibility and manual owner acceptance NOT VERIFIED. FS-01B-FIX stays PARTIAL 5/5 with destructive execution refused; REL-01 BLOCKED. Select OWNER-DECISION-01 as governance-only hold for the independent cross-feature owner decision dossier; no automatic feature PR, no implementation, no repeat polishing, no license grant, release, registry push, account change or authorized spend. See [decision dossier](../quality/RELEASE_OWNER_DECISION_DOSSIER.md).

**GHCR-01 final local distribution candidate (2026-11-29):** #360 merged at `ae0756980c9c00db16338fe53d0f47726d427d13`; exact head `4253bfe0fccb542cb52cc44957fcee83475eed94`, four returned workflow families, 13/13 jobs PASS; GCC C17 Release 113 passed/2 capability skips/5 historical disabled (120 registered), packaging tests PASS; zero changed files head-to-main. FCJ4 TSan not returned; separate integrated-main CI and independent review NOT VERIFIED. Docker job 141270826600: policy PASS/eight negative controls, publication BLOCKED, spend authorization INR 0; archive 29,839,360 bytes, five layers, SHA-256 7af6cb4e2ea07078ab83cd58de16d551e18e6e2e08aae02bddea97a65fb5abe1, reload/runtime/security/signature/cross-binding PASS. Fifth local-only candidate adds narrow exact-text regression contract for the existing Docker workflow preamble and pinned build action settings, plus seven mutation controls. This is not a general YAML parser, adversarial workflow analyzer or account-wide publication gate. Full project NOT RUN locally; candidate CI pending. Close GHCR-01 PARTIAL 5/5 after verified merge, no sixth PR. No registry login, push, permission/account change, product dependency, authorized spend or release. Existing build-record artifact behavior retained.

| Merged PR | Verified local scope |
| --- | --- |
| #357 | Source/revision metadata and wrong revision rejection |
| #358 | Default UID/GID, Linux capability sets, NoNewPrivs, seccomp, read-only root, hardened tmpfs, isolated network, preview/refusal |
| #359 | Docker 29 index/manifest/config chain, stored layers and ordered DiffIDs, archive checksum, tamper rejection, same-daemon reload |
| #360 | Explicit local-only policy, eight negative controls, zero incremental spend authorization |
| #361 | Exact existing workflow preamble/build stanza contract and seven negative controls; merged and integrated CI passed |

[Exact Docker evidence](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46238842779/job/141270826600) and [GCC C17 Release evidence](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46238842797/job/141270826879). All 13 returned jobs passed; 113 passed, two capability skips and five historical destructive tests disabled. No separate integrated-main CI or independent review verified.

Fifth candidate verifies exact preamble/build stanza and rejects altered push/load/tag/permissions/event/exporter/login fixtures. Exact-head and integrated-main CI passed. This does not establish all-workflow prevention or enforce external registry permissions.

## Remaining publication gates

- Actual GHCR package existence, visibility, access, billing and budgets not verified. No account setting or credentials changed.
- Local archive is not a published registry digest; no clean-host pull or remote manifest check, full attestation graph, reproducibility or ARM64 acceptance.
- License rights, redistribution clearance, filesystem/backup/recovery acceptance, trusted publisher identity and exact-version owner GO remain BLOCKED.
- No public release, tag, registry login/push, candidate archive upload or new product dependency. Existing CI automatic build-record upload retained.
- Closed PARTIAL 5/5 after verified merge, no sixth PR. Next planned PRODUCTION-SDK-01 requires concrete consumer and bounded scope approval before production API/ABI work; do not assume approval or bypass existing blocked Rust FFI. Otherwise stop at owner decisions, not more cosmetic PRs.

See [publication decision](../security/GHCR_01_PUBLICATION_DECISION.md) and [local-only policy](../security/ghcr-publication-policy.json).
