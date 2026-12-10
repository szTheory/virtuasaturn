---
phase: 39-command-list-control
fixed_at: 2026-12-10T20:40:41Z
review_path: .planning/phases/39-command-list-control/39-REVIEW.md
iteration: 2
findings_in_scope: 2
fixed: 2
skipped: 0
status: all_fixed
---

# Phase 39: Code Review Fix Report

**Fixed at:** 2026-12-10T20:40:41Z
**Source review:** .planning/phases/39-command-list-control/39-REVIEW.md
**Iteration:** 2

**Summary:**
- Findings in scope: 2
- Fixed: 2
- Skipped: 0

## Fixed Issues

### WR-01: Public docs say a skip record's CMDLINK is not read, but skip-assign reads and validates it

**Files modified:** `docs/graphics-profile.md`, `docs/api-contract.md`
**Commit:** 29fee13
**Applied fix:** Replaced the inaccurate "a skip record validates only `CMDCTRL`,
and its `CMDLINK` and remaining words are not read" sentence in the profile-9
section of `docs/graphics-profile.md` and the `vs_vdp1_command_profile_get` row
of `docs/api-contract.md` with wording that matches `src/core.c:1790-1798` and
`check_skip_assign`: skip-next ignores `CMDLINK`; skip-assign reads `CMDLINK`
only for its validated jump target; the remaining record words are not
interpreted. The END-first termination rule is unchanged.

### IN-01: Residual "target marker" inline comment after the WR-01 truth-up

**Files modified:** `include/virtuasaturn/core.h`
**Commit:** 11b5d67
**Applied fix:** Changed the `command_list_available` field's inline comment from
`/* 1, target marker */` to `/* 1, implemented in Phase 39 */`, consistent with
the block comment above it and the Phase 39 truth-up. No value changed.

## Verification

- Tier 1: re-read both modified doc sections and the header field; the corrected
  wording is present and surrounding content is intact.
- Tier 2: documentation and comment-only changes; no syntax checker applies
  (Tier 1 accepted).
- Full gate: `./scripts/check.sh --headless` reports pass, 62 tests, 0 failed,
  0 skipped (evidence `build/headless/headless-evidence.json`, non-canonical).
- Location: `workflow.use_worktrees` is `false`, so all edits, commits and gate
  runs were performed in the main checkout (`/Users/example/projects/virtuasaturn`),
  not an isolated worktree; the numbers above are reproducible from this tree.
- No time, size or tick bound was raised; no profile 1-8 behavior or
  `0x13d34bad` preservation digest changed.

---

_Fixed: 2026-12-10T20:40:41Z_
_Fixer: Claude (gsd-code-fixer)_
_Iteration: 2_
