---
phase: 14-installed-and-background-host-qualification
reviewed: 2026-11-11T07:21:14Z
depth: standard
files_reviewed: 17
files_reviewed_list:
  - CMakeLists.txt
  - docs/qualification.md
  - scripts/build_sh2_tracer.py
  - scripts/check.py
  - scripts/sh2_admission.py
  - src/host/macos/appkit_host.h
  - src/host/macos/appkit_host.m
  - src/host/macos/main.m
  - tests/appkit_background_smoke.m
  - tests/appkit_host_integration.m
  - tests/appkit_host_runner.py
  - tests/installed/CMakeLists.txt
  - tests/installed/graphics_consumer.c
  - tests/installed_consumer.py
  - tests/installed_copy_contract.py
  - tests/qualification_evidence_contract.py
  - tests/tracer_record.py
findings:
  critical: 1
  warning: 1
  info: 0
  total: 2
  necessity: 0
status: issues_found
---

# Phase 14: Code Review Report

**Reviewed:** 2026-11-11T07:21:14Z
**Depth:** standard
**Files Reviewed:** 17
**Status:** issues_found

## Summary

Reviewed the full requested Phase 14 source delta and its phase plans, summaries, context, research, autonomy policy and background preflight. The background entry is Prohibited before launch, automation has no window/focus fallback, package copies are bounded and no-follow, and the installed graphics consumer uses literal expectations and full-frame comparisons. T14-01/08, T14-02/06, T14-03/10, T14-04/07, and the no-new-dependency T14-SC controls have concrete mitigations in the reviewed paths. T14-05/09 currentness is undermined by the stale canonical-currentness statement below; capture-file validation also accepts malformed PNG payloads. No tests or applications were launched during this review.

## Critical Issues

### CR-01: Phase 14 report claims an obsolete canonical pair is current

**Severity:** BLOCKER
**File:** docs/qualification.md:653-659
**Issue:** The report calls the 22.550813/46.908439-second native/sanitizer pair the current canonical result and says its identities bind source through 789ec1d. The later schema-3 smoke change adds a required shell-ink observation, and the phase preflight explicitly says the prior schema-2 pair is historical after that source change and canonical requalification is pending. Downstream qualification or milestone review can therefore treat old evidence as covering the current source.
**Fix:** Mark these hashes, counts and timings historical after 789ec1d; state that final canonical requalification is pending. Replace the current-result claims only after the bounded native and sanitizer commands pass against the current schema-3 source, using their resulting report identities and measurements.

## Warnings

### WR-01: Capture validation accepts non-PNG bytes as PNG evidence

**Severity:** WARNING
**File:** tests/installed_consumer.py:415-418; tests/qualification_evidence_contract.py:140-144
**Issue:** Persisted capture validation checks only the eight-byte PNG signature, byte count and digest. The offline evidence test's baseline capture is the PNG signature followed by plain text, yet it is accepted by the validator. A truncated or malformed capture with a matching report digest can therefore be recorded as a PNG artifact.
**Fix:** Validate bounded PNG chunk structure through IEND (including lengths and CRCs) and confirm dimensions agree with the recorded bitmap, or use an available image decoder. Change the offline baseline to valid PNG data and add a malformed/truncated capture rejection case.

---

_Reviewed: 2026-11-11T07:21:14Z_
_Reviewer: the agent (gsd-code-reviewer)_
_Depth: standard_
