---
phase: 38-research-gate-contract-truth-up-and-profile-9-identity
fixed_at: 2026-12-10T18:41:19Z
review_path: .planning/phases/38-research-gate-contract-truth-up-and-profile-9-identity/38-REVIEW.md
iteration: 1
findings_in_scope: 3
fixed: 3
skipped: 0
status: all_fixed
---

# Phase 38: Code Review Fix Report

**Fixed at:** 2026-12-10T18:41:19Z
**Source review:** .planning/phases/38-research-gate-contract-truth-up-and-profile-9-identity/38-REVIEW.md
**Iteration:** 1
**Fix scope:** critical_warning

**Summary:**
- Findings in scope: 3
- Fixed: 3
- Skipped: 0

Out of scope for `critical_warning`: WR-02 (`Category: necessity`, removing
code is an owner scope decision) and Info findings IN-01 through IN-09. Those
remain in `38-REVIEW.md` unchanged.

## Fixed Issues

### WR-01: Public profile-9 identity advertises unimplemented command-record capability

**Files modified:** `include/virtuasaturn/core.h`, `src/core.c`, `tests/command_profile_contract.c`
**Commit:** 356ec02
**Applied fix:** Qualified the profile-9 enum comment and `vs_profile_get`
machine string as declaring the Phase 39-40 VDP1 command-record control and
per-sprite priority target contract (not implemented in Phase 38). Documented
`command_list_available` as a target marker in the struct comment without
renaming the public field or changing any query value. Added a `check_identity`
assertion that the machine string carries the "not implemented in Phase 38"
qualifier. The existing `built on profile 8` substring assertion is retained.

### WR-03: `vs_instance_copy_video_frame` row still names only profiles 4 and 5

**Files modified:** `docs/api-contract.md`
**Commit:** af57c44
**Applied fix:** Changed the NOT_READY-before-composition sentence to name
profiles 4-9, matching the already-widened direct-load profile range and the
`is_direct_load_profile` NOT_READY path in `vs_instance_copy_video_frame`.

### WR-04: Pointer-first refusal precedence is not actually exercised

**Files modified:** `tests/command_profile_contract.c`
**Commit:** 92ffca4
**Applied fix:** Added wrong-profile NULL cases (profile 8 and profile id 10)
expecting `VS_INVALID_ARGUMENT`. Together with the existing valid-profile NULL
case, these make the documented pointer-before-profile precedence observable:
a profile-first implementation would return `VS_UNSUPPORTED` instead.

## Verification

Worktrees were disabled (`workflow.use_worktrees=false`), so all edits, commits,
builds and gates ran in the main checkout at `/Users/example/projects/virtuasaturn`.

- Focused headless tests passed: `command_profile_contract`,
  `sprite_profile_contract`, `profile6_contract`,
  `qualification_evidence_contract`, `process_brakes_contract`.
- `./scripts/check.sh --headless` passed (mode headless, non-canonical record),
  with 62 selected tests and status `pass`.
- No time, size or tick bound was raised; profile 1-8 behavior and the
  `0x13d34bad` preservation digest are unchanged. `tests/sprite_profile_contract.c`
  was not touched.

---

_Fixed: 2026-12-10T18:41:19Z_
_Fixer: Claude (gsd-code-fixer)_
_Iteration: 1_
