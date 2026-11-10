---
phase: "02"
slug: bounded-sh-2-diagnostic-execution
status: validated
nyquist_compliant: true
wave_0_complete: true
created: 2026-11-09
---
# Phase 2 Validation Strategy

C17/CMake/CTest with existing native and ASan/UBSan modes. Quick/full command: `./scripts/check.sh`; sanitizer command `./scripts/check.sh --sanitize`. Expected feedback under 30 seconds on this host. Run after each meaningful implementation task and plan wave. No watch modes.

| Task | Requirements | Coverage | Command | Status |
|---|---|---|---|---|
| 02-01 Task 1 | CORE-02, CORE-03 | copied public load/advance/read tracer, real guest store and SLEEP waiting | `./scripts/check.sh` | green |
| 02-01 Task 2 | CORE-02, CORE-03 | all admitted ISA semantics, fault atomicity, bounds, counter overflow, reset and isolation | `./scripts/check.sh` and `./scripts/check.sh --sanitize` | green |
| 02-01 Task 3 | CORE-02, CORE-03 | profile/header/docs alignment and retained lifecycle/unavailable-output regressions | `./scripts/check.sh` | green |
| 02-02 Task 1 | EVID-01, RUN-01, CORE-02, CORE-03 | original fixture rebuild/identity, public runner, independent stores, JSON/time/A-V, wrong expectation and budget controls | `./scripts/check.sh` then `python3 tests/headless_record.py --runner build/native/virtuasaturn-headless` | green |
| 02-02 Task 2 | EVID-01, RUN-01 | canonical CTest admission/record integration, reproducibility and sanitizer runner coverage | `./scripts/check.sh` and `./scripts/check.sh --sanitize` | green |

Wave0 creates execution contract tests and fixture admission checks with the implementation, no new framework required. All observable phase behaviors are automated. Independent ISA/source and rights review is semantic agent review; no human is essential unless new rights material is introduced. No claim of hardware truth.

Coverage audit: every Phase 2 task maps to retained executable coverage, and fresh canonical native and sanitizer runs pass after all five review fixes. No missing requirement-specific automated check remains; therefore the installed validate-phase no-gap route applies without spawning a gap generator. Exact task map is synchronized to both plans. Independent hardware/source/rights judgment remains semantic review, not a hardware test.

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

## Review regression coverage

`tests/headless_record.py` retains bounded source/candidate/fixture reads and over-limit controls, false-success rejection under optimized Python, and a POSIX closed-stdout delivery failure control. Native closed-stdout executes here; unsupported hosts report an explicit skip. Fresh native check took 1.57 seconds and sanitizer check 2.35 seconds (warm local builds); neither measurement is a guest performance claim. Plain no-build-type CMake/CTest also passed in the fix report. No human UAT is required for these observable behaviors.

## Validation Audit 2026-11-10

| Metric | Count |
|---|---|
| Gaps found | 0 |
| Resolved | 0 |
| Escalated | 0 |
