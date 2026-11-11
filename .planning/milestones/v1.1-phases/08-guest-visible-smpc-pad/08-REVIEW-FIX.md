---
phase: 08-guest-visible-smpc-pad
fixed_at: 2026-11-10T21:28:55Z
review_path: .planning/milestones/v1.1-phases/08-guest-visible-smpc-pad/08-REVIEW.md
iteration: 1
findings_in_scope: 1
fixed: 1
skipped: 0
status: all_fixed
---

# Phase 8: Code Review Fix Report

**Summary:** One finding in scope, one fixed, none skipped.

## Fixed Issues

### CR-01: INTBACK can remain busy at terminal guest time

**Source:** [Original finding](08-REVIEW.md#cr-01-intback-can-remain-busy-at-terminal-guest-time)  
**Status:** fixed; independently confirmed by the narrow
[semantic recheck](08-REVIEW.md#independent-fix-confirmation). No owner UAT is required.  
**Files modified:** `src/core.c`, `tests/smpc_contract.c`, `docs/api-contract.md`  
**Commit:** `03fcb72`  
**Applied fix:** Refuse COMREG before any device mutation when cumulative time
is at least `UINT64_MAX-1`. Document this as model-counter admission policy.
Earlier SF/parameter writes remain earlier operations. The full requested-budget
overflow preflight and input/completion/CPU order are unchanged.

## Verification

All checks ran in the **main checkout** (`workflow.use_worktrees=false`).
Modified sections were reread and `git diff --check` passed.

- **RED:** Build succeeded, then the unmodified production guard failed the new
  assertion `!write_guest_data(m,0x2010001f,1,0x10)` at `UINT64_MAX-1` (exit 1).
- **GREEN:** Rebuild and focused `smpc_contract` CTest passed, including its three
  process-level wrong-report, wrong-pixel and absent-input-effect controls.
  Regression checks cover atomic COMREG refusal at the last two counter values;
  a real guest store consuming one tick and reporting the exact typed fault,
  PC/opcode/address; preservation of SF/IREG/SR/OREG/pending/snapshot/due time;
  unchanged whole-request overflow refusal and zero-budget observations; and
  last-safe issue at `UINT64_MAX-2`, completing at `UINT64_MAX-1` with the issue
  snapshot despite changed input. `1+1` versus `2` ticks yields identical complete
  machine state. Only the unreachable cumulative counter is injected; ordinary
  source-built and installed public guest paths remain required.
- **Canonical checks:** `./scripts/check.sh` passed in **11.364947 s**;
  `./scripts/check.sh --sanitize` passed in **23.539194 s**. Both ran all 18
  required tests without failure or skip, including the existing all-button,
  press/hold/release, earlier-profile and installed-consumer observations.
  Evidence: `build/native/check-evidence.json`,
  `build/sanitize/check-evidence.json`. The unchanged 58-second deadlines were
  met without retries. CTest dominated elapsed time (9.608478 / 21.247647 s);
  no cache, concurrency, dependency or matrix change was needed.

The orchestrator recorded independent review closure after this fix report
was produced. Phase completion remains the separate goal-verification gate.
