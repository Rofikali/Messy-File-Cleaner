# RELEASE-PIPELINE-01 — Final evidence assessment (candidate)

Baseline main `ac9e04797da3b149d6fe9344a1859517b6deba67` (2026-11-29). Unpublished CI evidence only.

| Merged PR | Evidence |
| --- | --- |
| #352 | Private TGZ/DEB SHA256SUMS, modified and missing artifact rejection |
| #353 | Configured build identity, checkout observation where available, binary and artifact digests |
| #354 | Scoped SPDX 2.3-shaped image/component inventory |
| #355 | Ephemeral Ed25519 signature and wrong-key/modified-statement/modified-subject rejection |

[Exact #355 Docker job](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46235508781/job/141260523810): 92 installed packages, 92 notice records present, 94 component records and 94 relationships. Local image config ID sha256:763ced3a5908af6780f391e74b3d6f8a74998f7e36fcadb353158788fa42b9a4; actual checkout 8df2baa6f3f78d5f8c8cdda69ea321d609a4f103; binary SHA-256 86121bba6dede92afdd9058d8a81345c2b827cfea63a681bc66a9c883bf09472; scoped SBOM SHA-256 42b9bafd6a719d7188613a1fb64f7ecb3e35c12de5990c17d41e62c815f925a0; statement SHA-256 41f94e1366adef6e135983cfcf6dd485a614b510867b855cc3d552f008cddf27. Signature verification and all three negative controls reported PASS. Keys were temporary; this is not retained trusted signature evidence.

[Exact GCC C17 Release job](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46235508685/job/141260523394): 113 passed, 2 capability skips, 5 historical destructive tests disabled, 120 registered. 13/13 returned jobs in four workflow families passed at PR head dc4a275168a7c35a60d33df527b8750f1976cc57. Head-to-main comparison returned zero changed files. FCJ4 TSan not returned. Separate native main CI and independent review NOT VERIFIED.

Fifth candidate adds consistency checks before signing and negative image/revision/binary mismatch controls; exact package rows and inventory identities must agree. Full local repository test NOT RUN; CI pending.

## Remaining gaps and next boundaries

- Scoped SPDX-shaped metadata is not schema certification, a complete SBOM, transitive dependency graph or vulnerability clearance.
- Custom signed statement is not SLSA/in-toto provenance, a trusted publisher signature, or a signed OCI manifest. No keys retained. Production trust, verifier policy, rotation/revocation, permissions and independent review remain open.
- CMake version 1.0.0 is not an authorized public release version. No tag or changelog release, distributable assets, complete dependency policy, reproducible build or configured clean-target installation.
- LICENSE-01 and FS-01B-FIX remain PARTIAL. No redistribution or destructive execution. REL-01 remains BLOCKED pending exact-version owner GO and required acceptance.
- Close RELEASE-PIPELINE-01 PARTIAL 5/5 after verified merge; no sixth PR. Next GHCR-01 is separate local OCI staging only: no registry push, tag publication, paid service or credentials without approval. Distinguish image config ID from manifest digest; verify platform, non-root operation, preview/refusal and local digest evidence before any proposed distribution.

No new product dependency, external upload, registry push, release or spend.
