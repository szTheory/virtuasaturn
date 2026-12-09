---
phase: 19-safe-verification-floor
reviewed: 2026-12-05T21:32:35Z
depth: standard
files_reviewed: 24
files_reviewed_list:
  - AGENTS.md
  - CMakeLists.txt
  - README.md
  - docs/api-contract.md
  - docs/qualification.md
  - scripts/build_sh2_tracer.py
  - scripts/check.py
  - scripts/check.sh
  - scripts/sh2_vdp1_admission.py
  - tests/appkit_audio_runner.py
  - tests/appkit_host_runner.py
  - tests/bounded_process.py
  - tests/fixtures/sh2-diagnostic/README.md
  - tests/fixtures/sh2-tracer/README.md
  - tests/headless_record.py
  - tests/host_audio_sink_contract.c
  - tests/installed/CMakeLists.txt
  - tests/installed_consumer.py
  - tests/interaction_record.py
  - tests/original_game_record.py
  - tests/qualification_evidence_contract.py
  - tests/sanitizer_halt_contract.py
  - tests/sanitizer_halt_control.c
  - tests/smpc_contract_runner.py
findings:
  critical: 0
  warning: 0
  info: 4
  total: 4
  necessity: 0
status: issues_found
---

# Phase 19: Code Review Report

**Reviewed:** 2026-12-05
**Depth:** standard
**Files Reviewed:** 24
**Status:** issues_found

## Narrative Findings (AI reviewer)

## Summary

I rebuilt the Phase 19 source scope from each 19-01 through 19-07 summary's recorded plan-head range and excluded planning artifacts, yielding 24 files. The installed evaluation-scope resolver returned `degraded` (`no-task-commit-rows`) and its phase-range fallback included unrelated Phase 20–22 files, so that wider fallback was not treated as the Phase 19 source list. I also inspected later changes to `CMakeLists.txt`, `scripts/check.py`, `tests/installed_consumer.py`, `tests/qualification_evidence_contract.py`, and `tests/host_audio_sink_contract.c` that affect the reviewed gate, record contracts, or test selection.

No tests, builds, check scripts, or native processes were run. The review is static.

Prior findings reassessed:

- **WR-01 resolved:** `check_headless_selection` now checks every command argument basename for native names and rejects `--native`; `main()` also requires both AppKit and native-test cache values to be `OFF` before listing or selecting tests.
- **WR-02 accepted as designed:** the default macOS installed route still refuses without `--native`, and fixture dependents may show as not run. This matches the documented fail-closed policy; the headless command excludes fixture setup.
- **WR-03 accepted/deferred:** the no-native installed route remains outside CTest because its recorded sanitized runtime exceeded the registration fit bound. It is now documented as a separate command, and the Phase 19 summary records one plain and one sanitized run. A later `source_identities` change only adds SH-2 source hashes; it does not alter the route.
- **IN-01 through IN-03 remain open advisory findings:** their test-property, timeout-margin, and source-position brittleness still appear in the current checkout.

The new issue is a stale current README test count: the literal headless set has 41 entries, while the README says 40.

## Critical Issues

None.

## Warnings

None. The two prior warnings listed above remain intentionally accepted/deferred and are not counted as current defects.

## Info

### IN-01: PASS_REGULAR_EXPRESSION can mask a nonzero self-test exit

**File:** `CMakeLists.txt:649-650`
**Issue:** CTest treats `PASS_REGULAR_EXPRESSION` as sufficient for a pass even if the test exits nonzero. The current self-test prints the success phrase only after its checks and returns immediately, so no false pass is evident today; a future failure added after that print could be hidden.
**Fix:** Remove the pass regex and rely on the self-test's exit code, or make the runner itself validate any required output before returning success.

### IN-02: The qualification contract's outer timeout matches each nested listing deadline

**File:** `CMakeLists.txt:128-131`; `tests/qualification_evidence_contract.py:193-210`
**Issue:** CTest allows the contract 10 seconds, while each nested `ctest` listing may also consume 10 seconds. If a listing reaches its own deadline, the outer test can be killed at the same boundary before it reports the classified listing failure; multiple listing forms also share this narrow overall window. The measured margin under load is not established.
**Fix:** Give nested listings a shorter deadline or raise the outer CTest timeout enough to allow the child timeout and cleanup to finish.

### IN-03: Several contract checks depend on source-text ordering

**File:** `tests/qualification_evidence_contract.py:1275-1299`
**Issue:** The route-order checks compare `inspect.getsource()` offsets. They can fail on behavior-preserving refactors and can pass semantically incorrect code that preserves the searched text order. The later additions still use this pattern for gate ordering and sanitizer scrub ordering.
**Fix:** Where practical, exercise `main()` hermetically with process, collection, and filesystem seams patched, and assert the observed calls and side effects.

### IN-04: README reports a stale headless test count

**File:** `README.md:22-27`
**Issue:** The current README says the headless check runs 40 tests, but `scripts/check.py` defines 41 names in `HEADLESS` and the current contract explicitly asserts `len(HEADLESS) == 41`. The documented count no longer matches the check users run.
**Fix:** Update the count to 41 or remove the count so adding tests does not stale the README again.

---

_Reviewed: 2026-12-05_
_Reviewer: the agent (gsd-code-reviewer)_
_Depth: standard_
