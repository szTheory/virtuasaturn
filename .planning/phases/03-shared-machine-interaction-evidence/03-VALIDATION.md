---
phase: "03"
slug: shared-machine-interaction-evidence
status: draft
nyquist_compliant: false
wave_0_complete: false
created: 2026-11-09
---
# Phase3 Validation Strategy

Existing strict C17/CMake/CTest plus Python stdlib. Canonical `./scripts/check.sh`, sanitizer `./scripts/check.sh --sanitize`; GSD regression command is explicitly configured to canonical path. Fixed timeouts, no watch modes. Planner fills exact task map.

| Slice | Requirements | Required retained coverage | Command | Status |
|---|---|---|---|---|
| Shared machine tracer | CORE-04, INPUT-01 | real dualCPU stores, source-supported DMA/input guest reads, bounded scheduling/refusals and reset/isolation | `./scripts/check.sh` | pending |
| Complete evidence | RUN-02/03/04 | repeatability, all failure classes, skip incomplete, bounded capture, exact provenance/schedule/time records | `./scripts/check.sh` | pending |
| Safety/regression | all | full prior lifecycle/execution+new native sanitizer paths | `./scripts/check.sh --sanitize` | pending |

No human UAT is needed for observable behaviors. Primary-manual and original-fixture semantic review remains review, not hardware truth. Wave0 adds meaningful native/harness tests, no new package/framework. Source-backed PC-relative A+4 and word sign extension require independent literal cases. Admission/read/budget/refusal bounds preserve all state and outputs before mutation.
