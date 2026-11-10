---
phase: "02"
slug: bounded-sh-2-diagnostic-execution
status: draft
nyquist_compliant: false
wave_0_complete: false
created: 2026-11-09
---
# Phase 2 Validation Strategy

C17/CMake/CTest with existing native and ASan/UBSan modes. Quick/full command: `./scripts/check.sh`; sanitizer command `./scripts/check.sh --sanitize`. Expected feedback under 30 seconds on this host. Run after each meaningful implementation task and plan wave. No watch modes.

| Task | Requirements | Coverage | Command | Status |
|---|---|---|---|---|
| 02-01 Task 1 | CORE-02, CORE-03 | copied public load/advance/read tracer, real guest store and SLEEP waiting | `./scripts/check.sh` | pending |
| 02-01 Task 2 | CORE-02, CORE-03 | all admitted ISA semantics, fault atomicity, bounds, counter overflow, reset and isolation | `./scripts/check.sh` and `./scripts/check.sh --sanitize` | pending |
| 02-01 Task 3 | CORE-02, CORE-03 | profile/header/docs alignment and retained lifecycle/unavailable-output regressions | `./scripts/check.sh` | pending |
| 02-02 Task 1 | EVID-01, RUN-01, CORE-02, CORE-03 | original fixture rebuild/identity, public runner, independent stores, JSON/time/A-V, wrong expectation and budget controls | `./scripts/check.sh` then `python3 tests/headless_record.py --runner build/native/virtuasaturn-headless` | pending |
| 02-02 Task 2 | EVID-01, RUN-01 | canonical CTest admission/record integration, reproducibility and sanitizer runner coverage | `./scripts/check.sh` and `./scripts/check.sh --sanitize` | pending |

Wave0 creates execution contract tests and fixture admission checks with the implementation, no new framework required. All observable phase behaviors are automated. Independent ISA/source and rights review is semantic agent review; no human is essential unless new rights material is introduced. No claim of hardware truth.

Approval pending fresh implementation checks and verifier review. Exact task map is synchronized to the two Phase 2 plans; pending is not a verification pass.

## Planning source coverage audit

| Source | Item | Plan/task | Status |
|---|---|---|---|
| GOAL | Public authored SH-2 execution with separate semantics, guest time and raw outputs | 02-01 T1–T3; 02-02 T1–T2 | COVERED |
| REQ | EVID-01 source revision, recipe/toolchain, output identity, rights and independent expectations | 02-02 T1–T2 | COVERED |
| REQ | CORE-02 exact finite budget, stops, ordering and bounded failures | 02-01 T1–T2 | COVERED |
| REQ | CORE-03 real documented instruction/memory subset and unsupported fault | 02-01 T1–T2; 02-02 T1 | COVERED |
| REQ | RUN-01 fresh runner, fixed empty input schedule, finite time, semantic JSON and unavailable A/V | 02-02 T1–T2 | COVERED |
| RESEARCH | MOV immediate/register, ADD immediate, MOV.L load/store, NOP/SLEEP; big-endian manual-derived stores | 02-01 T1–T2; 02-02 T1 | COVERED |
| RESEARCH | One attempted dispatch per synthetic tick including fault; waiting rather than halt | 02-01 T1–T3 | COVERED |
| RESEARCH | Copied load/read, full preflight preservation, alignment/range/overflow, fault details and reset/isolation | 02-01 T1–T2 | COVERED |
| RESEARCH | Original strict encoder, source/listing/recipe/digest/rights provenance and independent arithmetic control | 02-02 T1–T2 | COVERED |
| RESEARCH | Public-header runner, distinct time/semantic/A-V, capped exhaustion and canonical sanitizer checks | 02-02 T1–T2 | COVERED |
| CONTEXT | Diagnostic admission: original source/encoder, actual opcodes, stores and unknown fault | 02-01 T1–T2; 02-02 T1 | COVERED |
| CONTEXT | Bounded machine/time: copied API, refusal preservation, synthetic ticks, capped/zero/overflow, typed guest failure and ordering | 02-01 T1–T3 | COVERED |
| CONTEXT | Runner/evidence: C17/libc, host stdlib tools, versioned identities/time/A-V and retained controls | 02-02 T1–T2 | COVERED |
| CONTEXT | Discretion: concrete names/bounds/window/subset/layout | 02-01 T1–T2; 02-02 T1 | COVERED |

CONTEXT decisions are unnumbered; descriptive coverage is used without inventing owner decision IDs. The synthesis rejects nominal-cycle/in-flight accounting; it is an alternative, not an uncovered requirement. Comprehensive failure classification/repeatability, dual CPU/SCU/input, media/persistence and installed qualification remain in their assigned later phases. Hardware timing, protected content, publication and license selection remain excluded. No source item assigned to Phase 2 is missing.
