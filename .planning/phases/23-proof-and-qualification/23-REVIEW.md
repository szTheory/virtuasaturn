---
phase: 23-proof-and-qualification
reviewed: 2026-12-06T00:24:08Z
depth: standard
files_reviewed: 7
files_reviewed_list:
  - src/sh2_run.c
  - tests/profile6_runner_contract.py
  - tests/profile6_contract.c
  - CMakeLists.txt
  - scripts/check.py
  - tests/bounded_process.py
  - tests/qualification_evidence_contract.py
findings:
  critical: 0
  warning: 0
  info: 0
  total: 0
  necessity: 0
status: clean
---

# Phase 23: Pre-execution Launch and Selection Review

**Reviewed:** 2026-12-06T00:24:08Z  
**Depth:** standard, limited to the Plan 23-01 launch and CTest selection gate  
**Files Reviewed:** 7  
**Status:** clean

## Summary

This artifact is a source-matched pre-execution review of the Plan 23-01 launch and selection gate. It can be superseded by the final integrated review. The initial review's WR-01 is closed: the runner now compares both seconds and nanoseconds for modification and change times, using Darwin's `st_mtimespec`/`st_ctimespec` fields and POSIX `st_mtim`/`st_ctim` fields. The supplied updated digest for `src/sh2_run.c` matches exactly.

**Verdict: GO for one targeted `qualification_evidence_contract` CTest run.** The refreshed full JSON registry has 47 registrations. The validator's headless set is explicitly 42 and now pins `profile6_runner_contract` membership; the runner test is also included in `scripts/check.py`'s `REQUIRED` and `HEADLESS` sets. The filtered JSON listing for `^(profile6_contract|profile6_runner_contract)$` contains exactly those two names; the validator filter `^qualification_evidence_contract$` contains exactly that one name. Neither listing has a fixture property, and the headless cache has AppKit and native tests OFF.

The build-tree-mutating runner contract and the evidence validator both carry `RESOURCE_LOCK=vs_build_tree`, so CTest serializes them when scheduled together. `profile6_contract` has no lock, but it only exercises the public API in memory and does not touch the build tree. The validator's nested child collection is limited to read-only CTest listings; its registered command is the Python validator, with no runner or AppKit/native command in the launch path. The runner target still links only the public `virtuasaturn` library. These changes add no launch-surface risk.

The supplied digests for `CMakeLists.txt`, `tests/qualification_evidence_contract.py`, and `23-01-PLAN.md` match exactly. The previously checked source digests also match. No expected checkpoint digest was supplied for `tests/bounded_process.py`; its current digest is recorded below. Only `ctest --show-only=json-v1` listings were inspected; no tests, builds, or runner were executed.

## Re-review Disposition

The previous finding, **WR-01: Same-second image changes can evade the post-read check**, is resolved by the subsecond timestamp comparison in `src/sh2_run.c:181-184,260-264`.

The corrected `typed_guest_fault` assertion matches the current exception path. Opcode `0xF000` selects `VBR + 0x10` in the profile-6 illegal-opcode path (`src/sh2.c:501-505`). Reset VBR is zero; the vector address `0x10` is outside direct-load memory, so `vs_core_exception_frame` records `VS_GUEST_FAULT_DATA_RANGE` (enum value 4) and the fault address `0x10` (`src/core.c:1602-1606`, `include/virtuasaturn/core.h:111-117`). The caller records the original PC and opcode (`src/sh2.c:425-428`), matching the assertion's PC `IMAGE_BASE` and opcode `0xF000`.

The current validator delta changes the expected headless count from 41 to 42, adds `profile6_runner_contract` to the pinned headless membership, and adds that test to the expected `vs_build_tree` lock group. The full current registry has 47 tests; the two exact filtered JSON listings returned 2 and 1 tests respectively, with no fixture properties. `qualification_evidence_contract` itself has a 10-second timeout and the `vs_build_tree` lock.

The approved targeted validator command is:

```sh
ctest --test-dir build/headless --fixture-exclude-any '.*' -R '^qualification_evidence_contract$' --no-tests=error --output-on-failure
```

No test rerun was performed as part of this review update.

## Refreshed Source Identity

```text
src/sh2_run.c                         56eafb42cfe5861cbc6235b3cf826e952540ed622a0f97afad19423cd499305b
tests/profile6_runner_contract.py     65d7b5f0f9e5e94508afa240a52091e1686cb854fa3632762b9725bf277d5058
tests/profile6_contract.c             7fcf4a35ff0a0388755f06a047b2ed6875d4ac0296ac1ece2c2da553acafc6b4
CMakeLists.txt                        7ce4de5b419244a5c9b05e7f630bedc6c4ac75a29f538fd3821be021fb7eaa33
scripts/check.py                      e54665d949ee22467dec511304723700cabaaf8db0dee5b9d23e74d74c030f78
tests/bounded_process.py              7afa38f4b23554110abde80f2c6fba3b84eec99bae538e493a5bca032947500b
tests/qualification_evidence_contract.py 4a39e66f834578b959399c6672781830f34dcad58aa05a052ac71144fa70c9f3
```

Reviewed planning artifact `23-01-PLAN.md`: `2e4f1196e4a1b0dca2b356826f4a615c423e6d73f671fe1f771a1dc615480b57`.

---

_Reviewed: 2026-12-06T00:24:08Z_  
_Reviewer: the agent (gsd-code-reviewer)_  
_Depth: standard; pre-execution launch/selection scope only_
