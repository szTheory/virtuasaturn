---
phase: 20-cpu-seam-and-oracles
fixed_at: 2026-12-04T20:38:59Z
review_path: .planning/phases/20-cpu-seam-and-oracles/20-REVIEW.md
iteration: 1
findings_in_scope: 2
fixed: 2
skipped: 0
status: all_fixed
---

# Phase 20: Code Review Fix Report

**Fixed at:** 2026-12-04T20:38:59Z
**Source review:** `.planning/phases/20-cpu-seam-and-oracles/20-REVIEW.md`
**Iteration:** 1

**Summary:**
- Findings in scope: 2
- Fixed: 2
- Skipped: 0

## Fixed Issues

### WR-01: First-failure verification does not validate the classification claim

**Files modified:** `scripts/build_sh2_kernels.py`
**Commit:** `de73f02`
**Status:** fixed and verified
**Applied fix:** The reader now validates the classification object's exact keys, value types, both lowercase SHA-256 digests against profile 4's digest in `CLASSIFICATION_BASELINE`, and the supported equality statement. The record self-test controls now include malformed classification cases.

### WR-02: Signed immediate decoding relies on an implementation-defined conversion

**Files modified:** `src/sh2_decode.c`
**Commit:** `8fa9f4b`
**Applied fix:** The initial portable form used a conditional and representable positive magnitude. After the sanitizer run showed the graphics contract crossing its 10-second child deadline by a small margin, commit `edc86ac` replaced it with branchless bounded subtraction. The decoder only passes masked 8-bit or 12-bit fields, so both casts and the signed subtraction stay in range; no CTest timeout changed.

## Verification

Verification ran in the main checkout because `workflow.use_worktrees` is `false`. The Python script passed an AST syntax check. The independent code review marked the fixes clean, including a C17 range proof for all decoder call sites. Final `scripts/check.sh --headless` and `scripts/check.sh --headless --sanitize` both passed all 40 selected tests with zero failures or skips. The sanitized decoder oracle, first-failure self-test controls, kernel oracle, and original graphics contract passed. A final QUAL-01 comparison matched all five guests against the retained baseline at `edc86ac`; the check records remain headless and non-canonical.

The first conditional portable decoder implementation narrowly exceeded the original graphics runner's internal child deadline (10.14 seconds; the pre-fix comparison passed in 9.92 seconds). Replacing it with branchless bounded subtraction removed that added conditional work. The final full sanitizer gate passed without a timeout or changed bound; these measurements are not a performance claim.

---

_Fixed: 2026-12-04T20:38:59Z_
_Fixer: the agent (gsd-code-fixer)_
_Iteration: 1_
