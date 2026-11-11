---
phase: 14-installed-and-background-host-qualification
reviewed: 2026-11-11T07:47:23Z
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
  critical: 0
  warning: 0
  info: 0
  total: 0
  necessity: 0
status: clean
---

# Phase 14: Code Review Report

**Reviewed:** 2026-11-11T07:47:23Z
**Depth:** standard
**Files Reviewed:** 17
**Status:** clean

## Summary

Focused re-review of CR-01 and WR-01 confirms both are resolved. The former 22.55/46.91-second pair is explicitly historical, and the new final schema-3 section records the current native/sanitizer pair. The on-disk canonical reports match the documented hashes, each records 31 tests with no failures or skips, and the reviewed source identities match the current validator and host files. PNG evidence validation now checks bounded structure, CRCs, decompression, dimensions and checkpoint binding; offline controls use valid PNG baselines and reject corruption with matching digests. No tests or applications were launched during this re-review.

## Narrative Findings (AI reviewer)

No unresolved findings. Two findings from the initial review are retained below as resolved history.

### CR-01 (RESOLVED): Phase 14 report claimed an obsolete canonical pair was current

**Severity:** BLOCKER (resolved)
**File:** docs/qualification.md:653-659 and final schema-3 acceptance
**Issue:** The initial report described the pair through 789ec1d as current after the schema-3 source change.
**Fix applied:** The prior pair is now labeled historical. The new final section records the current report hashes, source point, 31-test outcomes and measured costs. The report files on disk match the documented hashes and their source identities match current reviewed files.

### WR-01 (RESOLVED): Capture validation accepted non-PNG bytes as PNG evidence

**Severity:** WARNING (resolved)
**File:** tests/installed_consumer.py:301-357, 478-483; tests/qualification_evidence_contract.py:256-304
**Issue:** The initial validator checked only a PNG signature, size and digest.
**Fix applied:** The validator now checks chunk boundaries and CRCs, supported format, ordered image data, bounded exact decompression, scanline filters, IEND, trailing bytes and recorded dimensions. Offline controls use valid synthetic PNGs and cover corrupt and truncated images, recomputed report digests, dimensions and valid recovery. The documented final current-source reports include this validator and matching capture identities. This supports the planned T-14-05 evidence-acceptance mitigation. Together with the final digest, ownership and historical/current report records, the current canonical pair supports T-14-09 currentness mitigation; these are source/evidence closures, not security-isolation claims.

---

_Reviewed: 2026-11-11T07:47:23Z_
_Reviewer: the agent (gsd-code-reviewer)_
_Depth: standard_
