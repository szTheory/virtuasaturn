---
phase: 08-guest-visible-smpc-pad
reviewed: 2026-11-10T21:23:10Z
depth: standard
files_reviewed: 13
files_reviewed_list:
  - CMakeLists.txt
  - include/virtuasaturn/core.h
  - scripts/build_sh2_tracer.py
  - scripts/check.py
  - src/core.c
  - tests/direct_load_contract.c
  - tests/fixtures/smpc-pad/manifest.json
  - tests/fixtures/smpc-pad/program.s
  - tests/installed/consumer.c
  - tests/installed_consumer.py
  - tests/profile_contract.c
  - tests/smpc_contract.c
  - tests/smpc_contract_runner.py
findings:
  critical: 0
  warning: 0
  info: 0
  total: 0
  necessity: 0
status: clean
original_findings:
  critical: 1
  warning: 0
  info: 0
  total: 1
resolution_reviewed_at: 2026-11-10T21:29:56Z
resolution_files_reviewed: 3
resolution_files_reviewed_list:
  - src/core.c
  - tests/smpc_contract.c
  - docs/api-contract.md
resolution_status: fixed_confirmed
---

# Phase 08: Code Review Report

**Reviewed:** 2026-11-10T21:23:10Z  
**Depth:** standard  
**Files Reviewed:** 13  
**Status:** issues_found

## Summary

The original standard review covered 13 source files and recorded CR-01, preserved below. A narrow independent resolution review of the current `src/core.c`, `tests/smpc_contract.c`, and `docs/api-contract.md` confirms the fix and its boundary probes. CR-01 is resolved; this review did not repeat the phase-wide audit or rerun tests.

## Narrative Findings (AI reviewer)

### CR-01: INTBACK can remain busy at terminal guest time

**Resolution:** This preserves the original finding; it was fixed in `03fcb72` and independently confirmed below.

**Severity:** BLOCKER  
**File:** `src/core.c:837-842`  
**Issue:** If COMREG is written while `diagnostic_ticks == UINT64_MAX - 1`, this guard permits the command and sets `smpc_due` to `UINT64_MAX`. The current advance iteration then increments `diagnostic_ticks` to `UINT64_MAX`. `complete_smpc` only runs at the start of an advance iteration, but every later positive advance is rejected by the overflow preflight at `src/core.c:1199-1203`. The command therefore remains pending with SF set forever, and SR/OREG are never published.
**Fix:** Reject issue before mutating command state when no completion tick remains, for example:

```c
if (instance->diagnostic_ticks >= UINT64_MAX - 1U) return 0;
```

Keep the refusal atomic so the existing guest-fault path reports it without setting `smpc_pending` or changing the report.

---

_Reviewed: 2026-11-10T21:23:10Z_  
_Reviewer: the agent (gsd-code-reviewer)_  
_Depth: standard_

## Independent Fix Confirmation

**Reviewed:** 2026-11-10T21:29:56Z

**Scope:** Current fix changes in `src/core.c`, `tests/smpc_contract.c`, and `docs/api-contract.md`, plus the directly relevant SMPC completion and advance paths. This is a narrow CR-01 resolution review; the original 13-file review remains the phase-wide review.

The COMREG guard rejects an issue at `diagnostic_ticks >= UINT64_MAX-1` before changing the input snapshot, due tick, pending flag, or report state (`src/core.c:836-845`). The code comment and API contract correctly describe this as profile counter admission policy, not a Saturn timing restriction. An issue at `UINT64_MAX-2` schedules completion at `UINT64_MAX-1`; the advance loop completes it during the following dispatch tick before CPU work (`src/core.c:850-858, 1214-1237`).

The retained boundary regression verifies direct COMREG refusal at both `UINT64_MAX-1` and `UINT64_MAX` with a full machine-state comparison (`tests/smpc_contract.c:208-216`). It also runs the paused guest through its actual COMREG store at `UINT64_MAX-1`, confirming one consumed tick and a data-range fault with the expected PC, opcode, and address while preserving SMPC state (`:217-230`). Zero-budget advance leaves the machine observationally unchanged, and full-request overflow is rejected before execution or terminal-state inspection with both instance and result unchanged (`src/core.c:1200-1207`; `tests/smpc_contract.c:217-233, 240-242`). Finally, one two-tick advance and two one-tick advances reach identical complete instance state, including the issue snapshot and completed report (`tests/smpc_contract.c:236-251`).

The recorded native and sanitizer results were not rerun for this review-only confirmation.

**Disposition:** CR-01 is fixed and independently confirmed. Current findings: 0.
