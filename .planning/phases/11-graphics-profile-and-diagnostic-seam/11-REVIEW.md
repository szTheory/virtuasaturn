---
phase: 11-graphics-profile-and-diagnostic-seam
reviewed: 2026-11-11T02:27:46Z
depth: standard
files_reviewed: 14
files_reviewed_list:
  - CMakeLists.txt
  - docs/api-contract.md
  - docs/graphics-profile.md
  - include/virtuasaturn/core.h
  - scripts/build_sh2_tracer.py
  - src/core.c
  - tests/fixtures/vdp1-diagnostic/expected-vectors.json
  - tests/fixtures/vdp1-diagnostic/manifest.json
  - tests/fixtures/vdp1-diagnostic/program.s
  - tests/graphics_profile_contract.c
  - tests/graphics_work_overflow.c
  - tests/profile_contract.c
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

# Phase 11: Code Review Report

**Reviewed:** 2026-11-11T02:27:46Z
**Depth:** standard
**Files Reviewed:** 14
**Status:** issues_found

## Summary

Reviewed the Phase 11 source delta, including profile-3 preservation paths and the profile-4 baseline. Drawing and composition remain explicitly pending Phases 12–13. Two robustness issues affect fixture admission and vector validation; no blocker was found. No tests were run as requested.

## Warnings

### WR-01: Malformed VDP1 manifest shapes escape admission handling

**Severity:** WARNING
**File:** `scripts/build_sh2_tracer.py:655`
**Issue:** `validate_vdp1_manifest` calls `.get()` on nested manifest values without first checking their types (`source_identity`, `toolchain_provenance.signature_trust`, and `execution_contract`). Valid JSON with one of these fields set to `null` or another non-object raises `AttributeError`; `main` catches only admission, I/O, and JSON decoding errors, so the intended rejection becomes an uncaught traceback.
**Fix:** Require each nested value to be a dictionary before reading it, including `signature_trust`, and raise `AdmissionError` with the corresponding field name for malformed shapes.

### WR-02: Duplicate JSON keys bypass manifest and oracle ambiguity checks

**Severity:** WARNING
**File:** `scripts/build_sh2_tracer.py:1098`; `tests/vdp1_diagnostic_contract_runner.py:93`
**Issue:** Both new readers use default `json.loads`, which silently keeps the last occurrence of a duplicate object key. A manifest or expected-vector file can therefore contain contradictory duplicate fields while validation sees only one value, leaving the admission record and independent oracle ambiguous to other readers.
**Fix:** Parse with an `object_pairs_hook` that rejects duplicate keys in both paths; `tests/interaction_record.py` already uses this pattern.

---

_Reviewed: 2026-11-11T02:27:46Z_
_Reviewer: the agent (gsd-code-reviewer)_
_Depth: standard_
