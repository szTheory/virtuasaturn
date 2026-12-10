---
phase: 39-command-list-control
reviewed: 2026-12-10T20:44:34Z
depth: standard
files_reviewed: 6
files_reviewed_list:
  - docs/api-contract.md
  - docs/graphics-profile.md
  - include/virtuasaturn/core.h
  - src/core.c
  - src/headless.c
  - tests/command_profile_contract.c
findings:
  critical: 0
  warning: 0
  info: 0
  total: 0
  necessity: 0
status: clean
---

# Phase 39: Code Review Report (re-review)

**Reviewed:** 2026-12-10T20:44:34Z
**Depth:** standard
**Files Reviewed:** 6
**Status:** clean

## Summary

Re-review after the fixer's iteration 2 (commits `29fee13`, `11b5d67`) addressed
the two open findings from the prior review (1 warning, 1 info). I re-read each
changed site against `src/core.c`, re-traced the skip/jump control flow, and
reran the focused and full headless gates at HEAD `11b5d67`. No structural
findings block was provided, so this report contains narrative findings only.
Both fixes are verified; no new defect was found in this phase's diff.

**Fix verification:**

- **WR-01 (skip-record CMDLINK docs) — resolved.** The inaccurate "a skip
  record validates only `CMDCTRL`, and its `CMDLINK` and remaining words are
  not read" sentence is gone. `docs/graphics-profile.md:417-419` and the
  `vs_vdp1_command_profile_get` row in `docs/api-contract.md:33` now say:
  skip-next ignores `CMDLINK`, skip-assign reads `CMDLINK` only for its
  validated target, and the remaining record words are not interpreted. This
  matches `src/core.c:1790-1808` (JP=5 shares the `jp==1U||jp==5U` validated
  link path; JP=4 falls through to the sequential `+32`) and the
  `check_skip_assign` / `check_skip_next` cases.
- **IN-01 (stale target-marker comment) — resolved.** `include/virtuasaturn/core.h:514`
  now reads `/* 1, implemented in Phase 39 */`, consistent with the block
  comment above it and the rest of the Phase 39 truth-up. No value changed.

**Evidence (non-canonical, local, HEAD `11b5d67`):**

- `./scripts/check.sh --headless`: `status: pass`, 62 tests, ctest return 0
  (`build/headless/headless-evidence.json`, freshly regenerated for this run).
- `build/headless/command_profile_contract`: 17/17 cases pass.

**No critical issues:** no out-of-bounds read, no bound raised, no native/AppKit
change, and no profile 1-8 behavior change.

**Scope note:** Per the review request, pre-existing Phase 38 items and
pre-existing conditions outside this phase's diff are not re-raised. The
fetch-site guard (`src/core.c:1695-1706`) was evaluated again and is not a
necessity finding: it is a memory-safety second layer on a guest-derived
address crossing the guest-VRAM/device-model boundary (the rubric's
trust-boundary and defense-in-depth exclusions), not an impossible-state guard.

## Narrative Findings (AI reviewer)

No findings. The command-list control is internally consistent:

- END (bit 15) is checked before JP and requires exactly `0x8000` with an
  all-zero payload, so `0x9000` and END-with-payload fault `GRAPHICS_COMMAND`
  (`src/core.c:1780-1785`).
- JP is restricted to next/assign/skip-next/skip-assign; call/return fault
  (`src/core.c:1786-1788`).
- Every `CMDLINK` target (`target = CMDLINK * 8`) is validated for `0x20`
  alignment and the `0x7FFE0` bound before any fetch, and the sequential
  `+0x20` advance is rejected past `0x7FFE0` (`src/core.c:1790-1808`).
- The `0x7FFE0 + 16-word` record stays inside `vdp1_vram`; the fetch-site guard
  re-validates the offset before the per-word charge and the read.
- The list is bounded solely by the 4,096 fetched-word cap; profile-9 FETCH at
  the cap raises `LIST_EXHAUSTED`, every other cap/job keeps `GRAPHICS_LIMIT`
  (`src/core.c:1678-1691`), matching the docs and tests.
- Non-command profiles keep byte-for-byte the prior admission
  (`(i==1 && command)` and the `!command &&` rewrite reduce to the original for
  profiles 1-8), confirmed by the `0x13d34bad` preservation digest and the
  profile-8 preservation cases.

---

_Reviewed: 2026-12-10T20:44:34Z_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_
