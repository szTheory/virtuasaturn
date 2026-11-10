---
phase: 02-bounded-sh-2-diagnostic-execution
reviewed: 2026-11-10T03:08:51Z
depth: deep
partial_scope: true
reviewed_commit: 49d814a096e9e1dea0f52b2707d08b403d913359
files_reviewed: 5
files_reviewed_list:
  - include/virtuasaturn/core.h
  - src/core.c
  - tests/execution_contract.c
  - tests/execution_overflow.c
  - CMakeLists.txt
findings:
  critical: 0
  warning: 1
  info: 0
  total: 1
  necessity: 1
status: issues_found
---

# Phase 2 Core Slice: Partial Code Review

**Reviewed:** 2026-11-10T03:08:51Z  
**Depth:** deep within the assigned core slice  
**Files Reviewed:** 5  
**Status:** issues_found (one non-blocking necessity finding)

## Summary

Reviewed the public core API, interpreter, public contract tests, private overflow test, and their CMake registration against Plan 02-01, the SH-2 manual research notes, and the phase threat model. The inspected implementation bounds dispatch and memory accesses, validates load/read ranges before mutation, uses unsigned 32-bit guest arithmetic, and publishes sticky guest faults. No blocker or concrete correctness/security defect was found in this slice. The only finding is a provably unreachable fetch-alignment guard. No build or tests were run because the parent review is coordinating verification and another agent owns the runner/fixture work. This report covers only the files listed above; it does not establish that the whole phase passed.

## Warnings

### WR-01: Necessity — unreachable fetch-alignment fault path

**Category:** necessity  
**File:** `src/core.c:334-337`  
**Classification:** WARNING  
**Issue:** The odd-PC check cannot be reached through the public API. Successful loads require an even `entry_address` (`src/core.c:252-264`), reset sets `pc` to zero (`src/core.c:92-100`), and every implemented instruction update advances `pc` by exactly two (`src/core.c:353,368,372,377,394,397,400`). There is no other PC mutation path. Consequently `VS_GUEST_FAULT_FETCH_ALIGNMENT` describes a state this interpreter cannot produce, and this branch cannot protect a current trust boundary.
**Fix:** Remove the redundant check and alignment fault kind, or replace the branch with an internal assertion documenting the even-PC invariant. If a future instruction/API can set PC, add the guest-visible alignment fault alongside that feature.

## Revision Fingerprints

The reviewed checkout was exactly commit `49d814a096e9e1dea0f52b2707d08b403d913359`; `git diff 49d814a -- <reviewed files>` was clean. SHA-256 fingerprints of the reviewed file contents:

| File | SHA-256 |
|---|---|
| `include/virtuasaturn/core.h` | `2a48a9228e01021509dcc9f5d5d22d0e4ca74ad89978d366fa3e1aa51f1c59e8` |
| `src/core.c` | `0e4e545cb34a130b83892abd9abaacb06d554d4903ff55651f3bb9f24b813e73` |
| `tests/execution_contract.c` | `3634f4b38758b51d1110603c959e5f3997bef8515c1fd9e7fb507c42ac1682b7` |
| `tests/execution_overflow.c` | `c07c725122dd2f32a25d4a0d39c340a3cb8480ce82dcb14531c59b9dae48e37e` |
| `CMakeLists.txt` | `06cf791462faeaa80ced085d95fd225ea8d74d9cf2d18af2ca4da54eee1d4536` |

---

_Reviewed: 2026-11-10T03:08:51Z_  
_Reviewer: gsd-code-reviewer (partial core-slice review)_  
_Depth: deep within assigned scope_
