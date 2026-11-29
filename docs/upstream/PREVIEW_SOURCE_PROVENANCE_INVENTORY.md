# LICENSE-01 — Preview source provenance inventory

Baseline main: `45e8fa95f694808e87e68e9944c74f4b9d01811e` (2026-11-29). Status: evidence preparation only; ownership, licensing and redistribution remain BLOCKED.

Ten production CMake FC_SOURCES translation units, thirteen recursively inspected quoted project headers (including core/queue.h's relative event.h), one default runtime config. journal.h is a type declaration dependency; journal.c excluded. This is not compiler-generated dependency closure, a complete repository inventory, history audit or SBOM. Git blob IDs, not artifact SHA-256. Case-insensitive marker inspection for SPDX-License-Identifier, copyright, licensed under, derived from and adapted from yielded zero matching lines in these files. Every row remains UNVERIFIED for authorship/rights. Absence is not permission.

| Path | Git blob SHA | Marker lines |
| --- | --- | ---: |
| `src/main.c` | `8d959f77982a490dead9cb6bc38fb24f33095a6b` | 0 |
| `src/classifier/classifier.c` | `87c3211c1de683e8eef31a74ddc700c2462c8214` | 0 |
| `src/config/config.c` | `477c6bbe4f4219f339a54a88c50c99fbd96da144` | 0 |
| `src/core/lf_queue.c` | `b26965dee6c8cd560e16725224473254d398ef78` | 0 |
| `src/core/queue.c` | `f5b59e1544f2ece0aa1e8d027b4be9a21ba0b876` | 0 |
| `src/core/thread_pool.c` | `d0f4b29c2679f507edfb25d4a1db895771df73e3` | 0 |
| `src/scanner/scanner.c` | `0219d81dfdee1726039d61e37f9e54796ed77134` | 0 |
| `src/utils/fs_utils.c` | `b829d17ab8ab18720e7928b3a004792959901f4b` | 0 |
| `src/utils/hashmap.c` | `51980e4b33677fe244c4b51bf20418164b767312` | 0 |
| `src/watcher/watcher.c` | `fbdc405b8295f750a6f750ceee01698c0eb39a1e` | 0 |
| `include/scanner/scanner.h` | `f32905238407d2774e427441ee2ad358f10f01d2` | 0 |
| `include/watcher/watcher.h` | `6896f16cbc06ea600be58566f11aeccb32780cd6` | 0 |
| `include/core/thread_pool.h` | `7da78dc0652d115c7de8ef9308f37eccbd604e4e` | 0 |
| `include/core/context.h` | `541214d9a7798e4cf1c57007c0be103b41a3150b` | 0 |
| `include/config/config.h` | `e5db8763f863acd2c0d0188fef7c9747667da43c` | 0 |
| `include/utils/hashmap.h` | `949f5915bad7be266e76a8bf689ee552041a46d5` | 0 |
| `include/utils/root_path.h` | `d1c1d80a41c47eac09d444d6181a55f00bc9e5c3` | 0 |
| `include/classifier/classifier.h` | `029e07bcc4794bdb1363ecb55a0b9f976e21008d` | 0 |
| `include/core/lf_queue.h` | `f0d50072239fe6b11f29ae1ef85a2dccfd0f4fd7` | 0 |
| `include/core/queue.h` | `e58732a8cb939494d95fe7fe694a5743e132525f` | 0 |
| `include/utils/fs_utils.h` | `3d4c975b76b34b64fc4ead6a40d99a013aca56c2` | 0 |
| `include/journal/journal.h` | `b854b0913a8dbbc9de0dc0849b1a4e6de9e234bd` | 0 |
| `include/core/event.h` | `e0813324e05b8968e2a1cff2f8a60cb6a812f0cf` | 0 |
| `configs/default.conf` | `63534cec22df7da2dffccf075ce7f577b3cef62a` | 0 |

## Declared build and distribution boundaries

- CMakeLists.txt blob bfc3500f0e29ecd267dd90de96cd305103f76e4e: declares Threads::Threads and m; installs runtime executable to bin. Actual ELF NEEDED and resolved package licenses NOT VERIFIED. Private library experiments and Python interpreter are test-side declarations.
- Dockerfile blob 20fc8cee7fdbadfe74a5039d5440738d877abe60: mutable ubuntu:24.04 build/runtime; build-essential, cmake, ninja-build installed in build stage; executable and configs copied to runtime. Exact digest/platform, complete runtime packages, notices, config and layer contents NOT VERIFIED.
- Registry blob fa130bbbdfa76105f1470268c53745c857a75379: PENDING_OWNER_DECISION, imports BLOCKED, empty components. Not proof of absence of historical third-party material.
- Native eventfd, inotify, poll and descriptor-relative interfaces observed; this does not establish a license for source implementation or system headers.

## Required subsequent evidence

1. Review history, contributors, generated material and exact imported/adapted snippets for each source row; unresolved rights stay BLOCKED.
2. For actual candidate binary capture SHA-256, ELF dependencies, resolved package versions and notices; distinguish static material and unused build inputs.
3. For container capture immutable digest/platform, complete runtime package/file inventory, notices and SBOM tied to candidate hash.
4. Explicit owner license decision and qualified legal review; no license grant, SPDX assignment, import or redistribution before clearance. REL-01 separate.

Local artifact/history/ownership/legal/manual acceptance NOT RUN. No production change, imports, dependencies, spend or publication.

## Unpublished runtime evidence candidate

**LICENSE-01 runtime evidence candidate (2026-11-29):** #343 merged at `9d9308e8e3c2c77648a55585e0cc949d052cd6e0`; exact head `07212ea1aeb538a4f4af175da48053687814a5c7`, four returned workflow families and 13/13 jobs PASS; C17 Release 110 passed/2 capability skips/5 disabled (117 registered), binary boundary PASS, head-to-main zero changed files. FCJ4 TSan not returned; separate integrated-main CI and independent review NOT VERIFIED. Third evidence-only candidate adds bounded Docker job evidence for exact locally loaded image ID/platform, copied executable SHA-256 and ELF interpreter/NEEDED (no ldd), rejects RPATH/RUNPATH, records installed runtime package names/versions/architectures and normalized inventory digest; no uploaded artifact or registry push. Actual new evidence pending CI; local/manual/history/legal NOT RUN. Not an SBOM, transitive dependency resolution or license clearance. No production code, imports, new dependencies, spend or release; FS-01B PARTIAL and REL-01 blocked.
The local Docker image ID is a configuration digest, not an OCI registry manifest digest. Package inventory is dpkg installed-state metadata only; it excludes non-package files and does not map NEEDED names to resolved library paths or establish license obligations. The runner inspects the copied ELF without executing it; dpkg-query runs in the already built image with no network, read-only root and dropped capabilities. Temporary evidence is cleaned; logs retain observations, not a signed artifact or full notice set.
