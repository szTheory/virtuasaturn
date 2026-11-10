---
phase: 03-shared-machine-interaction-evidence
reviewed: 2026-11-10T05:09:41Z
depth: deep
partial_scope: true
reviewed_commit: 11822d2583531e4ee0fdc283915631c55a2627c0
files_reviewed: 5
files_reviewed_list:
  - tests/interaction_record.py
  - tests/fixtures/shared-interaction/manifest.json
  - tests/fixtures/shared-interaction/README.md
  - README.md
  - CMakeLists.txt
findings:
  critical: 0
  warning: 2
  info: 0
  total: 2
  necessity: 0
status: issues_found
---

# Phase 3: Partial Evidence Harness Review

**Reviewed:** 2026-11-10T05:09:41Z  
**Depth:** deep within the assigned evidence-harness scope  
**Files Reviewed:** 5  
**Status:** issues_found (partial review)

## Summary

Reviewed the bounded Python process collector, strict JSON parser, record and manifest validators, classifier, three-run aggregation, failure controls, fixture provenance, README instructions, and CMake registration at commit `11822d2583531e4ee0fdc283915631c55a2627c0`. The normal collection path caps both pipes while draining, uses a monotonic deadline, starts an isolated process group, and preserves typed classifications for the covered controls. The manifest keeps the original listing and local-use rights separate from public redistribution. Two robustness/privacy defects remain below.

This is static review only; I did not run builds or tests. The executor reports native, sanitizer, optimized-Python, and 15-control checks passing; these results are not independently verified here. The prior core and C/encoder review findings are outside this report. The final consolidated review should recheck any fixes and updated identities.

## Warnings

### WR-01: Excerpt redaction leaks paths that contain spaces

**File:** `tests/interaction_record.py:266-269`  
**Classification:** WARNING  
**Issue:** The excerpt sanitizer matches an absolute path only through the next whitespace. For example, `/Users/example/private project/file` becomes `[path] project/file`; the remaining suffix no longer matches the validator’s path pattern, and `stdout_excerpt`/`stderr_excerpt` are emitted without another privacy check. A child process can therefore place part of an absolute user path in the shareable report despite the README’s path-suppression claim.
**Fix:** Avoid publishing raw child text in the report. Keep structured classifications, return codes, byte counts, truncation flags, and fixed diagnostic markers; if excerpts remain, redact the whole line or field once it contains an absolute path, including paths with spaces and Windows paths.

### WR-02: Internal evidence-check exceptions discard already collected records

**File:** `tests/interaction_record.py:350-370,381-396,431-434,619-643,667-673`  
**Classification:** WARNING  
**Issue:** `require()` raises out of `failure_controls()` or `admission_controls()` when a control invariant fails. `run_evidence()` then aborts before returning its accumulated runs/controls, and `main()`’s broad exception handler emits a generic report with empty `runs` and `controls`. For example, a timeout cleanup assertion failure loses the three completed guest records and all controls collected before it, instead of retaining bounded partial evidence and the failure detail.
**Fix:** Catch control/admission failures at their point of occurrence, record a `harness_failure` envelope with the observed process data and detail code, continue where safe, and return the accumulated report with `FAIL` or `INCOMPLETE`. Reserve the empty generic report for failures that occur before any evidence is collected.

## Revision Fingerprints

Reviewed files matched commit `11822d2583531e4ee0fdc283915631c55a2627c0` at inspection time. SHA-256 fingerprints:

| File | SHA-256 |
|---|---|
| `tests/interaction_record.py` | `20add50d93374a0eb15c8d8841ee478c0b91df37084b4822ad26ebc05fd03d5d` |
| `tests/fixtures/shared-interaction/manifest.json` | `ae2f34da7bcb149e300cb05a6779aa32d98da6451d57e6c1fa91f22099de4d4d` |
| `tests/fixtures/shared-interaction/README.md` | `6b6fecee0d9e3e030280da8cf8fb2b5ecb834fd174de950cfe0f2066a4f9d9b4` |
| `README.md` | `598dcd7e54eb7a4f72ef4869edbb9ef38fe4e9d35427e2ac2a0bb96034ea0cd0` |
| `CMakeLists.txt` | `6fce0fff98483c7bec68ed6a3caaeb98f8f19df0ea3874d3ad032ac2d8c33e80` |

---

_Reviewed: 2026-11-10T05:09:41Z_  
_Reviewer: gsd-code-reviewer (partial evidence-harness review)_  
_Depth: deep within assigned scope_
