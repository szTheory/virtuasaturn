---
phase: 12-bounded-vdp1-drawing-and-framebuffer-lifecycle
reviewed: 2026-11-11T03:30:59Z
depth: standard
files_reviewed: 12
files_reviewed_list:
  - CMakeLists.txt
  - docs/graphics-profile.md
  - include/virtuasaturn/core.h
  - scripts/build_sh2_tracer.py
  - src/core.c
  - tests/fixtures/vdp1-diagnostic/expected-vectors.json
  - tests/fixtures/vdp1-diagnostic/manifest.json
  - tests/fixtures/vdp1-diagnostic/program.s
  - tests/graphics_profile_contract.c
  - tests/graphics_work_overflow.c
  - tests/vdp1_diagnostic_contract.c
  - tests/vdp1_diagnostic_contract_runner.py
findings:
  critical: 0
  warning: 2
  info: 0
  total: 2
  necessity: 0
status: issues_found
---

# Phase 12: Code Review Report

**Reviewed:** 2026-11-11T03:30:59Z  
**Depth:** standard  
**Files Reviewed:** 12  
**Status:** issues_found

## Summary

Reviewed the specified Phase 12 engine, guest diagnostic, fixture admission, contracts, runner, and profile documentation. The core’s bounded drawing and ownership paths are consistently gated to profile 4; two active evidence claims do not match or validate their recorded provenance and measurements.

## Narrative Findings (AI reviewer)

### Warnings

#### WR-01: Active overlap vector names a different source sequence

**Severity:** WARNING  
**File:** `tests/fixtures/vdp1-diagnostic/expected-vectors.json:97-123`

**Issue:** The active `second_source_overlap` vector claims sources `05c00200` and `05c00220` at `(3,2)`, with red/red followed by green/transparent. The guest actually uses `05c00200` at `(3,2)` for its separate row-end pattern, then overlaps sources `05c00240` and `05c00220` at `(3,3)`; `program.s:137-153` shows those command and pattern literals. The runner repeats the vector’s claimed values in `SURFACE_CASES` and validates the JSON against that duplicate (`tests/vdp1_diagnostic_contract_runner.py:26-30,151-160`), while owner validation only checks that a broader surface assertion was emitted (`:211-215`). Thus the active named vector does not describe the sequence it claims to cover.

**Fix:** Align the vector and runner literals with the executed overlap (`05c00240`, `05c00220` at `(3,3)`), or add a guest sequence that exercises the currently claimed inputs and assert its result directly.

#### WR-02: Recorded drawing measurements are not checked during fixture admission

**Severity:** WARNING  
**File:** `tests/fixtures/vdp1-diagnostic/manifest.json:96-108`

**Issue:** The manifest records `drawing_observed_dispatches`, `drawing_observed_device_units`, and a `drawing_behavior` description as current observations. `validate_vdp1_manifest` checks the entry, code end, and limits but omits these three fields (`scripts/build_sh2_tracer.py:690-700`). The runner checks its own hard-coded output counts (`tests/vdp1_diagnostic_contract_runner.py:189-196`) and never compares them with the manifest, so stale or changed measurement claims still pass fixture admission.

**Fix:** Validate the recorded counts and behavior against the approved expected values, and cross-check observed runner output against the manifest so the recorded measurements cannot drift independently.

---

_Reviewed: 2026-11-11T03:30:59Z_  
_Reviewer: the agent (gsd-code-reviewer)_  
_Depth: standard_
