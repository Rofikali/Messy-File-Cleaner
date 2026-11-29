# GHCR-01 — Registry publication decision (blocked)

**GHCR-01 registry authorization and cost-control candidate (2026-11-29):** #359 merged at `0a6927907d5881ebce435d9d10525b0cfdd8c029`; exact head `39e9bcf9766bc0379b8a9971da9aeb49542a4344`, four returned workflow families, 13/13 jobs PASS; GCC C17 Release 113 passed/2 capability skips/5 historical disabled (120 registered), all packaging tests PASS, zero changed files head-to-main. FCJ4 TSan not returned; separate integrated-main CI and independent review NOT VERIFIED. Docker job 141267583999: 29,839,872-byte archive, five ordered layers, SHA-256 b18735494af638bb5fa888d76795781f39f4cbb6c1a070fa0cc07107a3bcae7b, descriptor chain, stored config/diffids, tamper rejection, reload and post-reload hardened runtime PASS. Fourth local-only candidate adds explicit machine-readable BLOCKED/UNVERIFIED publication policy and CI contract with eight negative mutation controls, no publication workflow or credentials. Repository public; registry visibility, actual account billing/budgets and package inventory NOT VERIFIED. No claim of a universal security gate or permanent zero-cost service. Full local project NOT RUN; CI pending. No registry push, permission/billing account changes, upload of candidate image, new product dependency, authorized spend or release.

[Exact Docker archive job](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46237799832/job/141267583999). Actual target image ID sha256:a7f0356dcf697327d0384bd209d3f9a40937ded91e79e5c4bfc7ea9875f26dd1; AMD64 manifest sha256:41704c3c5b014e3e546e56baf268afa63638599275d69c30ca014154514839ec; config sha256:5b0465d6c539a4ec6a24f0f896ab55bf1fab924792c50a5427f438a54eebb8c9. These are local observations, not a published registry digest.

## Authorization and permissions

- Proposed namespace ghcr.io/rofikali/messy-file-cleaner is not a verified registry package. Public source repository does not establish package visibility. No login, token, package creation, push, visibility change or deletion now.
- Existing CI remains contents:read, push:false. Future publication must be separate from PR/ordinary merge CI, explicitly approved for exact version and exact artifact identities, and restricted to an approved workflow/ref with least privilege. Evaluate short-lived workflow GITHUB_TOKEN and job-scoped contents:read/packages:write only for the approved publish job. No broad classic PAT, persistent credentials or repository-wide write grant by default. Do not add executable publication path before authorization.
- Verify package association, inherited versus granular access, authorized maintainer roles, intended visibility and actual pull access before announcing. Initial staging must not imply public release; public visibility needs separate explicit approval. Never publish an unlicensed component bundle even to a private external registry without appropriate authorization.
- Verify exact remote digest, smoke test from a clean target and record rollback/withdrawal procedure before recommending a pull command. Mutable tags are not immutable identities.

## Financial controls

As of 2026-11-29 GitHub's public documentation says container registry storage and bandwidth are currently free. This is not a perpetual guarantee or account-specific verification. Actions runner and artifact storage usage are distinct; the existing Docker build action uploads a build-record artifact. No paid runner or service authorized. Owner must review Billing and licensing, current usage, plan, applicable budgets and stop-usage controls where supported, alerts, payment settings and retention before any future publication. A budget notification alone is not a spending cap. If any additional charge could occur or settings cannot be verified, stop and request approval; incremental authorized spend INR 0. No billing settings changed.

Official documentation checked 2026-11-29:
- https://docs.github.com/en/packages/working-with-a-github-packages-registry/working-with-the-container-registry
- https://docs.github.com/en/packages/learn-github-packages/configuring-a-packages-access-control-and-visibility
- https://docs.github.com/en/billing/concepts/product-billing/github-packages
- https://docs.github.com/en/billing/concepts/product-billing/github-actions
- https://docs.github.com/en/billing/how-tos/set-up-budgets

## Decision

Local evidence only. The policy JSON and eight negative controls are an advisory CI contract and deliberately reject publication-enabling edits until a separate approved design replaces it. They do not enforce every workflow, account policy, or provider billing setting. REL-01, license rights, filesystem acceptance and production trust remain blocked. No automatic publication on a merge. No feature-budget bypass.

## Final local workflow regression candidate

**GHCR-01 final local distribution candidate (2026-11-29):** #360 merged at `ae0756980c9c00db16338fe53d0f47726d427d13`; exact head `4253bfe0fccb542cb52cc44957fcee83475eed94`, four returned workflow families, 13/13 jobs PASS; GCC C17 Release 113 passed/2 capability skips/5 historical disabled (120 registered), packaging tests PASS; zero changed files head-to-main. FCJ4 TSan not returned; separate integrated-main CI and independent review NOT VERIFIED. Docker job 141270826600: policy PASS/eight negative controls, publication BLOCKED, spend authorization INR 0; archive 29,839,360 bytes, five layers, SHA-256 7af6cb4e2ea07078ab83cd58de16d551e18e6e2e08aae02bddea97a65fb5abe1, reload/runtime/security/signature/cross-binding PASS. Fifth local-only candidate adds narrow exact-text regression contract for the existing Docker workflow preamble and pinned build action settings, plus seven mutation controls. This is not a general YAML parser, adversarial workflow analyzer or account-wide publication gate. Full project NOT RUN locally; candidate CI pending. Close GHCR-01 PARTIAL 5/5 after verified merge, no sixth PR. No registry login, push, permission/account change, product dependency, authorized spend or release. Existing build-record artifact behavior retained.
The regression oracle is deliberately narrow, not an enforcement boundary against an actor able to modify workflow or test together. Separate platform-side access, protected workflow/ref, billing, legal and release review are required.
