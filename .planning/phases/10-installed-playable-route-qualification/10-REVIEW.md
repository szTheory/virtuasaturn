---
phase: 10-installed-playable-route-qualification
reviewed: 2026-11-11T00:04:23Z
depth: standard
files_reviewed: 7
files_reviewed_list:
  - tests/installed_consumer.py
  - tests/installed/CMakeLists.txt
  - CMakeLists.txt
  - tests/installed_copy_contract.py
  - scripts/check.py
  - tests/appkit_host_integration.m
  - docs/qualification.md
findings:
  critical: 1
  warning: 0
  info: 0
  total: 1
  necessity: 0
status: issues_found
---

# Phase 10: Code Review Report

**Reviewed:** 2026-11-11T00:04:23Z
**Depth:** standard
**Files Reviewed:** 7
**Status:** issues_found

## Summary

Reviewed the phase 10 installed-consumer, CTest fixture, native integration, and qualification-document delta. The copied-route admission and observation flow is bounded and failure-sensitive, but the installed report's source identity set omits the package configuration template, allowing stale package metadata evidence to remain accepted after that source changes.

## Narrative Findings (AI reviewer)

### CR-01: BLOCKER — Package configuration template is absent from evidence source identities

**File:** `tests/installed_consumer.py:127-134`
**Severity:** BLOCKER
**Issue:** `source_identities()` records the root CMake file, installed harness, core, and copied inputs, but omits `cmake/VirtuaSaturnConfig.cmake.in`. That template controls the imported target's installed header/archive paths and link options. A change to it does not invalidate `validate_evidence()`'s current-source comparison, so a fixture report generated from earlier package metadata can still validate against the changed source tree and overstate that the current package configuration was exercised.
**Fix:** Include the template in the source identity map and add a validator control that changes its expected identity and confirms rejection. Also bind the generated installed `VirtuaSaturnConfig.cmake` identity to the report so the validated package metadata is explicit.

---

_Reviewed: 2026-11-11T00:04:23Z_  
_Reviewer: the agent (gsd-code-reviewer)_  
_Depth: standard_

## Scoped Recheck — CR-01

**Disposition:** Closed by `f728a66` (`fix(10): CR-01 bind installed package metadata evidence`). The original finding and frontmatter counts remain as the review history; this recheck does not claim the original review was clean.

`source_identities()` now includes `cmake/VirtuaSaturnConfig.cmake.in` ([tests/installed_consumer.py:128-136](<project-root>/tests/installed_consumer.py:128)). The harness also snapshots the installed config, targets file, and single configuration targets file with bounded no-follow reads, then records their names and digests in the validated artifact set ([tests/installed_consumer.py:302-308](<project-root>/tests/installed_consumer.py:302), [tests/installed_consumer.py:166-180](<project-root>/tests/installed_consumer.py:166)). Focused controls mutate the template bytes and require source-identity rejection, and exercise absence/corruption of each metadata snapshot ([tests/installed_copy_contract.py:141-154](<project-root>/tests/installed_copy_contract.py:141), [tests/installed_copy_contract.py:170-183](<project-root>/tests/installed_copy_contract.py:170)). These changes close the stale-source identity gap identified by CR-01. The fixer report records successful focused controls and final native/sanitizer runs; I did not rerun checks during this read-only recheck.
