# Seven-Level Engineering, Security, CTO and Business Operating Model

**Maximum-progress manual engineering (2026-12-01):** Follow the [binding policy](MAXIMUM_PROGRESS_MANUAL_ENGINEERING.md); batch related work, preserve checks, no numerical cap, no autonomous continuation, rules only adapted from IMGENGINE Free. Existing independent safety and release gates control.

**Controlling owner amendment (2026-11-30):** The [evidence-based completion policy](FEATURE_DELIVERY_AND_ACCEPTANCE_POLICY.md) supersedes every earlier numerical feature PR limit, count-driven closure/handoff and exhausted-budget instruction. One stable active feature remains selected until scoped acceptance is demonstrated; register actual PRs without a numerical ceiling. Only genuine gates and explicit owner-approved deferral permit changing an unfinished objective (or separately approved safety interruption). Historical evidence and prior PR numbers remain audit records, not limits. Revisit incomplete work on its original ID when justified, not automatically; retain accepted/rejected alternatives unless new evidence warrants change. All exact-head/latest-base checks, independent safety, preview-only, license/provenance, spending, dependencies, distribution and FFI gates remain binding. The old CI check name is retained solely for branch-protection compatibility.

**Root README modernization and engineering handoff (2026-11-30):** Owner requested a public-facing root README using L1–L7, security/CISSP, Linux/SRE, CCIE, CA/CFO, MBA and management review lenses. Replace accumulated historical checkpoint blocks and obsolete execution/recovery descriptions with current preview-only scope, safe disposable quick start, architecture, validation, limitations, business direction and canonical links. Preserve exact [pre-modernization README](https://github.com/Rofikali/Messy-File-Cleaner/blob/a4d3c4c7328084ae6f4caed87c01bcc7520a3ace/README.md) in Git history; no rewrite or loss of historical commit evidence. In future update root README in place, keep it concise, and put chronological PR/CI details in live board, history or scoped evidence; no repeated long banners. Review lenses are not professional certification. #396 merged at `a4d3c4c7328084ae6f4caed87c01bcc7520a3ace`, exact head `139eabaa4227f69261e0817822921156f99878f8` 13/13 returned required jobs PASS; head-to-merge zero changed paths; [C17 Release log](https://github.com/Rofikali/Messy-File-Cleaner/actions/runs/46373123746/job/141694346141) hashmap_unit PASS, 122 registered, 115 passed, 2 skipped, 5 disabled; integrated main not fully verified at observation. Close HASHMAP-ENTRY-BOUNDARY-01 scoped DONE 2/5, no performance or whole-map corruption guarantee. Restore OWNER-DECISION-01 as temporary single live selector pending selection of next distinct bounded engineering feature; owner-approved independent engineering track remains permitted, not a return to an all-engineering hold. Distribution/legal/publisher/independent acceptance gates remain; existing public pre-release is source-only with zero uploaded assets at read-back. No code, dependency, license, tag, release, permissions or expenditure change; governance-only reconciliation of actual feature completion and owner-requested README improvement. Candidate CI pending. Next eligible engineering selection should inspect evidence for memory/resource ownership or scanner correctness, not reopen exhausted features. Rollback by ordinary revert.

**Upstream review lenses:** [Reuse policy](upstream/UPSTREAM_REUSE_POLICY.md) applies L1–L7, CISSP, Linux/SRE, CCIE, CA, MBA, management and legal questions proportionately. Agents record evidence and accountable maintenance, not independent certification or legal approval.

**Status:** Review method; not a certificate, personnel hierarchy, auto-merge policy, or authority to deploy. Applies to Messy-File-Cleaner, a **local Linux/POSIX C17 production tool** with isolated Rust test support. It is not IMGENGINE's Rust API / Nuxt / SaaS architecture.

## Feature progression and fiduciary risk (2026-11-21)

Owner delivery boundary: [evidence-based feature policy](FEATURE_DELIVERY_AND_ACCEPTANCE_POLICY.md) — one stable user/security outcome, no numerical PR ceiling; continue until verified acceptance or explicit approved deferral. After historical PERF-01 through #128 and merged handoff PR #143, select PLAN-REPORT-01 for an independently scoped read-only operator preview, subject to current GitHub/board status. Apply software architecture, Linux/POSIX, QA/SDET, security/CISSP, network/CCIE only where local path/IPC design warrants it, release/SRE, finance/CA, MBA/management proportionately. Engineering effort and CI minutes are opportunity cost; unsafe real-data moves and same-UID race liability outrank PR throughput. Zero unauthorized paid infrastructure, false safety certifications or nanosecond file-move claims.

## Forward architecture and finance review

Use the [advanced feature roadmap](ADVANCED_FEATURE_ROADMAP.md) and [feature-specific acceptance criteria](ADVANCED_FEATURE_ACCEPTANCE.md) as proposal intake, **never** as an authorization to bypass `next.md`, FS-01B P0, REL-01 or owner decisions. For future SDK, Rust FFI, TUI, desktop or enterprise claims demand concrete consumers, licensing, support economics and platform/ABI/security evidence; CCIE-style network review is **N/A** for the current offline CLI and required only for an actual networked product. This proportional review avoids speculative tech and spending.

## Mission and decisions

**North star:** user file preservation and clear recoverability above throughput, feature count, language fashion and release speed. Risk priority: data integrity -> security -> operational correctness -> measurable throughput -> code clarity -> cost and delivery.

| Perspective | Primary question | Expected evidence |
| --- | --- | --- |
| L1 Junior | What is the exact behavior and affected code? | Small clean diff; focused regression; reproduction steps |
| L2 Mid-level | Does the bounded feature work end to end? | Happy/error paths, ownership, resource cleanup |
| L3 Senior | Is it reliable in failure and concurrency cases? | Negative cases, transaction sequencing, lifecycle proof |
| L4 Staff | Are subsystem boundaries and dependencies correct? | HLD/LLD changes, ports/adapters where needed, no leaked test modules |
| L5 Senior Staff | Does it cooperate with CI, packaging and adjacent modules? | Compatibility matrix, isolation/rollout/rollback, reproducible environments |
| L6 Principal | Is this the safest minimal long-term design? | Explicit tradeoffs, benchmark evidence, alternative evaluation |
| L7 Distinguished | What reusable engineering rule prevents a class of failures? | Documented invariant, regression strategy, accountable review gate |
| Security engineer | Can hostile path/journal/config/concurrency input lose files? | Threat model, symlink/TOCTOU/crash/fault tests, fail-closed result |
| SRE / release engineer | Can we reproduce, diagnose, restore and roll back? | Build provenance, resource behavior, non-root smoke, release runbook |
| CTO | Is this work necessary for user trust and strategic product direction? | Customer outcome, dependency order, cost, irreversible risk |
| CA / finance | What is total cost, liability and cash exposure? | Dev/CI/support/distribution cost assumptions, no invented sales figures |
| MBA / management | Who wants this and how will we measure adoption? | User interviews, activation/retention/support burden, opportunity cost |

Seven levels are **review lenses**, not seven independently acting AI agents or seven mandatory meetings. Scale scrutiny to blast radius. An innocuous doc fix is not a journal rewrite.

## Architectural rules

- C17 modular monolith and explicit production source list remain; C11/C23 tested compatibility; Linux/POSIX API boundaries.
- DDD only to express meaningful file-operation and journal domain concepts. Hexagonal ports for filesystem, journal, clock, I/O and test fault injection where testability benefits; no speculative framework.
- SOLID/DRY/KISS/YAGNI adapted to C: cohesive modules, narrow headers, fixed ownership, bounded allocations, single responsibility, clear status returns.
- FCJ2/legacy production; FCJ3 diagnostic/test-only; FCJ4 parser, writer and Linux test append adapter **test-only**. Never infer that valid replay authorizes source deletion or real recovery.
- Rust test tools only under accepted ADR. No production Rust, C API, static/shared library or cross-language ABI without reviewed consumer, acceptance tests and new authorization.
- No brokers, database, microservices, cloud, desktop shell or handwritten assembly without a demonstrated need. No remote network access requirement for current CLI.
- All filesystem mutation tests use disposable fixtures; never exercise customer data, host root or unreviewed production journal.

## Mandatory decision memo for nontrivial changes

Document: problem/customer outcome; exact baseline SHA; current behavior and violated invariant; options including doing nothing; scope/non-goals; C modules/ownership/lifetime/thread topology; syscall/security implications; tests (success/negative/crash); performance/resource budget; backward compatibility; support/CI cost; rollback; owner sign-off needed. Do not attach speculative nanosecond speedups or guarantees.

## Review gates by change

| Change class | Focused dev check | Mandatory review/CI gate |
| --- | --- | --- |
| Docs-only | Markdown links, truth of claims, changed-doc scope | Existing PR workflows; no false "new tests passed" |
| C scanner/config/classifier | Affected unit/integration | C11/C17/C23 + ASan/UBSan, security tests |
| Mover/journal/recovery | Focused fault-injection/crash fixtures | Full C matrix, non-root Docker, syscall/identity/adversarial review, owner approval |
| Queue/thread/watcher | Topology and lifecycle tests | Race/TSan as relevant, cancellation, C matrix, no SPSC to MPSC silent change |
| Rust test support | cargo fmt/clippy/test | Production-link isolation, existing C gates |
| Makefile/CI/Docker | Dry-run help/refusal, target-specific smoke | CI and non-root runtime checks; no skipped protections |
| External ABI / SDK | ABI review and independent consumers | Versioning, symbol/allocator/lifetime tests; separate decision |
| Public release | Exact candidate end-to-end + threat/resource evidence | Human go/no-go, rollback plan, operational restrictions |

## Management cadence and release decisions

- Weekly: reconcile `next.md` against merged PRs, failing CI and risk register. Select one eligible small milestone.
- Per PR: record exact changed SHA, tests/run URLs, known gaps, and rollback. Keep pending/failed/untested honest.
- Monthly: inspect defect classes, unresolved risk, CI minutes, engineering time and potential user/customer feedback. Do not fabricate revenue/COGS or ROI.
- At release: require a real user and distribution need, license decision, reproducible artifact, safety support matrix, backup guidance, safe default behavior, and explicit human approval.

Use [agent continuation](AGENT_CONTINUATION_AND_HANDOFF.md) for the operational sequence and [next.md](../next.md) for the current work, not this document as a duplicate backlog.
