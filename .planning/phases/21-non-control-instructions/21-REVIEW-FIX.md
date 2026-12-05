---
phase: 21-non-control-instructions
fixed_at: 2026-12-05T04:31:26Z
review_path: .planning/phases/21-non-control-instructions/21-REVIEW.md
iteration: 1
findings_in_scope: 3
fixed: 3
skipped: 0
status: all_fixed
---

# Phase 21: Code Review Fix Report

**Fixed at:** 2026-12-05T04:31:26Z  
**Source review:** `.planning/phases/21-non-control-instructions/21-REVIEW.md`  
**Iteration:** 1

**Summary:**
- Findings in scope: 3
- Fixed: 3
- Skipped: 0

## Fixed Issues

### WR-01: Redundant special-register reset writes

**Files modified:** `src/core.c`  
**Commit:** `8d10526`  
**Status:** fixed and verified by the post-fix headless gates
**Applied fix:** Removed the six writes that repeated the whole-CPU-array zeroing already performed by `memset`.

### WR-02: Historical record contents are not pinned when outcomes are unpinned

**Files modified:** `scripts/build_sh2_kernels.py`  
**Commit:** `de46cbc`  
**Status:** fixed  
**Applied fix:** Added a canonical digest check for the Phase 20 historical record, normalizing only `outcome_pinned` to `false`. Verification and regeneration both enforce it. The hermetic self-test now confirms that changing only the flag is accepted while valid-looking commit and outcome changes are rejected.

### WR-03: Vector coverage does not verify each vector's intended form

**Files modified:** `tests/sh2_noncontrol_contract.c`, `tests/fixtures/sh2-noncontrol/vectors.h`  
**Commit:** `de216a1`  
**Status:** fixed  
**Applied fix:** Added a literal expected decoder form to every fixture row and require the decoded form to match before crediting form coverage.

## Verification

Verification ran in the main checkout on `main` (`workflow.use_worktrees=false`).

- WR-01: Re-read the reset section and confirmed the array `memset` remains with no later CPU writes in the reset block.
- WR-02: Python AST parsing passed; the current historical record matches the normalized digest; the hermetic self-test passed all 39 controls.
- WR-03: `git diff --check` and the C17 syntax-only compile of `tests/sh2_noncontrol_contract.c` passed.
- After the clean incremental re-review, `./scripts/check.sh --headless` and
  `./scripts/check.sh --headless --sanitize` both passed: 41 selected tests,
  zero failures and zero skips in each mode. The reset change is exercised by
  these full headless gates.
- Native checks were excluded; no native or hardware behavior is claimed.

---

_Fixed: 2026-12-05T04:31:26Z_  
_Fixer: the agent (gsd-code-fixer)_  
_Iteration: 1_
