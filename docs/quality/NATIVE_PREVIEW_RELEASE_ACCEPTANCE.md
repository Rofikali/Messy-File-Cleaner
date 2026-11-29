# First native developer preview — acceptance plan

Owner approved narrow preparation on 2026-11-29. Baseline `db62e5d6e162344cb3caea795d5d8d82f252b76d` (#370), PR and integrated-main workflow families PASS, integrated main 13/13 jobs PASS. GitHub releases list empty. **PREPARATION GO / PUBLICATION NO GO.** Existing REL-01 becomes active for unpublished preparation only; no new feature alias or reset of exhausted budgets. Governance-only selection PR does not consume an implementation slot.

## Scope and version

- Candidate label `v0.1.0-alpha.1` proposed, not assigned public tag. CMake numeric project version currently 1.0.0; next bounded REL-01 work must reconcile numeric 0.1.0 and prerelease suffix explicitly, verify candidate metadata and private archive/DEB fixture regressions without authorizing DEB distribution. No automatic tag, release or asset upload.
- Native Linux amd64 preview CLI plus default config, reviewed instructions, checksums, accurate scoped SBOM/provenance and required license/notice material if cleared. GitHub automatically supplies source archives on published releases; source rights must be covered too.
- Only preview/read-only input inspection, explicitly pass --dry-run --once. No production mover, journal writer, source retirement, destructive recovery, DEB release, GHCR, SDK .a/.so publication or Rust FFI. Do not imply broad filesystem safety.
- No new infrastructure, dependencies or authorized incremental expenditure.

## Ordered acceptance gates

| Step | Required evidence | State |
| --- | --- | --- |
| A | Exact source/version, numeric and prerelease label consistency, private build and archive, no public release | READY for bounded REL-01 preparation |
| B | Clean supported Ubuntu amd64 host, unprivileged disposable fixtures; preserve input bytes, names, inode identities; reject destructive mode and verify no output/journal mutation; record unsupported cases and independent acceptance | PENDING |
| C | Rights-01/02 attestations, actual native binary/static/startup link map, applicable notice/license text and source obligations, AI provenance/human contributions, qualified legal clearance and explicit license scope | BLOCKED on missing evidence |
| D | Exact archive digest, verified release manifest, honest native-specific SBOM (not recycled container SBOM), trusted publisher signing/verification and rollback plan | PENDING |
| E | Live administrative ruleset 13/13, zero mandatory approvals, no bypass, exact PR and integrated-main CI, applicable conditional checks | PENDING: live six contexts |
| F | Owner explicit exact version, commit, asset list and publication scope GO after applicable gates; publish only authorized preview then verify release page and downloads | BLOCKED |

Steps A/B/D evidence collection may overlap C/E; no waiver. Existing historical destructive tests remain disabled and are not credited. Full destructive acceptance is deferred, not silently passed, and any change to destructive authority remains separately gated. Preview safety and applicable recovery/rollback limits still require acceptance.

## Draft and distribution boundary

A proposed GitHub pre-release title is "v0.1.0-alpha.1 — Developer Preview". Release notes must prominently state no file moves/deletions, supported Linux amd64 scope, known skips and disabled tests, no warranty/security certification, and verified usage. No actual draft created by this change; connector lacks a release-write action. Owner may use GitHub Releases UI to prepare a private draft, not publish until gate F. No tag or draft is required to collect evidence. Do not expose private user data or credentials. Revert docs if approval interpretation is rejected.

[Live board](../../next.md), [rights register](../upstream/OWNER_RIGHTS_DECISION_REGISTER.md), [release dossier](RELEASE_OWNER_DECISION_DOSSIER.md), [roadmap](../RELEASE_PACKAGING_DISTRIBUTION_ROADMAP.md).
