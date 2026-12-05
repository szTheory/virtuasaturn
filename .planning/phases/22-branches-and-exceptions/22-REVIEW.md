---
phase: 22-branches-and-exceptions
reviewed: 2026-12-05T20:24:36Z
depth: standard
files_reviewed: 18
files_reviewed_list:
  - src/core.c
  - src/scsp.c
  - src/sh2.c
  - src/sh2.h
  - tests/profile6_contract.c
  - tests/sh2_noncontrol_contract.c
  - tests/fixtures/sh2-noncontrol/vectors.h
  - docs/api-contract.md
  - scripts/build_sh2_kernels.py
  - tests/kernel_runner.c
  - CMakeLists.txt
  - tests/kernels/README.md
  - src/sh2_decode.c
  - src/sh2_decode.h
  - src/scsp.h
  - include/virtuasaturn/core.h
  - scripts/check.py
  - scripts/sh2_admission.py
findings:
  critical: 0
  warning: 2
  info: 0
  total: 2
  necessity: 0
status: issues_found
---

# Phase 22: Code Review Report

**Reviewed:** 2026-12-05T20:24:36Z
**Depth:** standard
**Files Reviewed:** 18
**Status:** issues_found

## Summary

Reviewed the 12 Phase 22 changed implementation, test, build, and contract files, plus six relevant interfaces and launch-boundary callers. The phase security register and recorded pre-launch review were treated as evidence and checked against the current source. The inspected oracle launch uses fixed argv, bounded output, a dedicated process group, and fixture-free headless selection. Two warnings remain: exception-vector aliasing can select stale data, and a rejected runner path can erase a prior coverage receipt. No tests or runtime commands were run.

## Warnings

### WR-01: [WARNING] Exception vector lookup misses aliased frame writes

**File:** src/core.c:1585-1591
**Issue:** Exception entry reads the vector before committing the stack frame, then accounts for overlap only when the virtual addresses compare equal at lines 1586-1587. The core maps WorkRAM-H addresses 0x06000000 and 0x26000000 to the same backing bytes (src/core.c:952-959, 1249-1255). With R15=0x06001000 and VBR=0x26000ff8 for TRAPA #0, the vector address aliases the staged PC word through the cache-through mapping but does not compare equal to pc_address. The handler is therefore taken from the old bytes instead of the saved PC, despite the exact-address alias case being handled.
**Fix:** Resolve overlap using the prepared backing pointers (or normalized mapped ranges) before reading the old vector value:

```c
if (vector_bytes == pc_write.destination) handler = saved_pc;
else if (vector_bytes == sr_write.destination) handler = saved_sr;
else handler = read_u32_be(vector_bytes);
```

### WR-02: [WARNING] A refused oracle runner can erase its previous report

**File:** scripts/build_sh2_kernels.py:2041-2047, 1310-1311
**Issue:** main() calls clear_coverage_report() before require_runner_path() and require_semantic_runner_path() validate the supplied executables. An invalid --runner or --forms-runner is then refused, but only after an existing oracle-coverage.json has been deleted. mode_verify() also clears the report at its start, so the earlier deletion is unnecessary for a valid route and causes loss of the prior evidence on a refused invocation.
**Fix:** Validate both executable paths before mutating the report directory, remove the early clear in main(), and keep a single clear at the beginning of mode_verify().

---

_Reviewed: 2026-12-05T20:24:36Z_
_Reviewer: the agent (gsd-code-reviewer)_
_Depth: standard_
