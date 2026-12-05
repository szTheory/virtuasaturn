---
phase: 21-non-control-instructions
reviewed: 2026-12-05T04:07:59Z
depth: standard
files_reviewed: 15
files_reviewed_list:
  - CMakeLists.txt
  - docs/api-contract.md
  - scripts/build_sh2_kernels.py
  - scripts/check.py
  - src/core.c
  - src/sh2.c
  - src/sh2.h
  - tests/fixtures/sh2-noncontrol/vectors.h
  - tests/kernels/README.md
  - tests/kernels/expected-vectors.json
  - tests/kernels/noncontrol_results.c
  - tests/kernels/provenance.json
  - tests/profile6_contract.c
  - tests/qualification_evidence_contract.py
  - tests/sh2_noncontrol_contract.c
findings:
  critical: 0
  warning: 3
  info: 0
  total: 3
  necessity: 1
status: issues_found
---

# Phase 21: Code Review Report

**Reviewed:** 2026-12-05T04:07:59Z  
**Depth:** standard  
**Files Reviewed:** 15  
**Status:** issues_found

## Summary

Reviewed all 15 scoped files at standard depth, including the changed SH-2 execution paths, bus call sites, kernel verification, and contract checks. I found three warnings: redundant reset writes, an unenforced historical-record immutability claim, and a test coverage check that does not bind each vector to its intended decoded form. No tests were run, per instruction.

## Warnings

### WR-01: Redundant special-register reset writes

**File:** `src/core.c:441-450`  
**Category:** necessity  
**Issue:** `memset(instance->cpus, 0, sizeof(instance->cpus))` at line 441 has already zeroed every CPU field. Nothing mutates the CPU array before the loop, so the six assignments at lines 444-449 cannot change the reset result and guard against no reachable state.
**Fix:** Remove the loop and keep the whole-array `memset`.

### WR-02: Historical record contents are not pinned when outcomes are unpinned

**File:** `scripts/build_sh2_kernels.py:839-852,1190-1194`  
**Issue:** Once `outcome_pinned` is false, `check_first_failure` compares only the historical source and image digests. The record reader validates the record's shape, but the verification and regeneration paths do not compare its commit, classification, or historical outcome fields with a fixed expected record. Changing those valid fields can therefore pass the normal checks, even though Phase 21 requires the historical record to preserve every value except `outcome_pinned`.
**Fix:** Pin the historical record body independently of the flag—for example, compare a canonical record digest after normalizing `outcome_pinned` to false—and reject changes to all other fields.

### WR-03: Vector coverage does not verify each vector's intended form

**File:** `tests/sh2_noncontrol_contract.c:424-432`; `tests/fixtures/sh2-noncontrol/vectors.h:26-31`  
**Issue:** A successful vector is credited to whatever form `vs_sh2_decode` returns, and the fixture has no expected-form field. If a vector word is accidentally changed to another valid encoding whose state expectations still pass, the test credits that decoded form instead of detecting that the vector no longer exercises its declared case. This weakens the per-form execution coverage evidence.
**Fix:** Add the expected decoded form to each fixture row and require `decoded.form == vector->expected_form` before recording coverage.

---

_Reviewed: 2026-12-05T04:07:59Z_  
_Reviewer: the agent (gsd-code-reviewer)_  
_Depth: standard_
