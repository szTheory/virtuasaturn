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
| Execution tracer | CORE-02, CORE-03 | public load/advance/read, bounds, faults, semantics, isolation | `./scripts/check.sh` | pending |
| Fixture/runner | EVID-01, RUN-01 | original reproducible fixture, independent result and separate time/A-V evidence | `./scripts/check.sh` | pending |
| Memory safety | CORE-02, CORE-03 | native sanitizer boundary regressions | `./scripts/check.sh --sanitize` | pending |

Wave0 creates execution contract tests and fixture admission checks with the implementation, no new framework required. All observable phase behaviors are automated. Independent ISA/source and rights review is semantic agent review; no human is essential unless new rights material is introduced. No claim of hardware truth.

Approval pending fresh implementation checks and verifier review. Update task map to exact plan tasks when plans exist.
