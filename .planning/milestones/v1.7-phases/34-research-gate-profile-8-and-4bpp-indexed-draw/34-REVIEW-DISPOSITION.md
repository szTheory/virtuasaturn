---
phase: 34-research-gate-profile-8-and-4bpp-indexed-draw
review: 34-REVIEW.md
fixed_at: 2026-12-10T09:00:27Z
fixed:
  - WR-01
  - WR-02
  - IN-01
  - IN-02
  - IN-04
dispositions:
  - IN-03
  - IN-04
---

# Phase 34 review-fix dispositions

Scope: every Warning fixed; Info applied where cheap and safe. No Critical or
Blocker finding was present. Profiles 1-7 behavior, product bounds and test
assertions were not weakened, and no dependency was added.

## Fixed

| Finding | Commit | Summary |
|---|---|---|
| WR-01 | `7a1dae9` | Added the `indexed_ewdr_fault` oracle: a nonzero profile-8 `EWDR` (`0x83e0`) faults `VS_GUEST_FAULT_GRAPHICS_CONFIGURATION` at `0x05d00006`, leaves the drawing surface untouched and reports `VS_NOT_READY`. Confirmed the case fails when the value guard is removed. |
| WR-02 | `a0dc8e8` | Updated the profile-8 call-site table from the pending `(34-03)` wording to `(landed in 34-03)` and the closing sentence to the past tense. |
| IN-01 | `20229e4` | Removed the unused `RESULT` macro from `tests/sprite_profile_contract.c`. |
| IN-02 | `7e86a52` | `docs/tile-profile.md` now states profile 8 inherits the tile query through `is_tile_profile`. |
| IN-04 | `92ef6af` | Documented the deliberate nonzero-`EWDR` fault precedence in `src/core.c`; no behavior change. |

## Info dispositions

### IN-03: `LISTING_STREAM_LIMIT` is a fixed magic cap

**Disposition:** accepted as-is; no code change.

The `128*1024` cap is a harness-only limit for the trusted filtered
`ctest --show-only=json-v1` selection listing. It does not weaken the selection
gate: truncation still fails the run via `stdout_truncated`, and
`check_headless_selection` verifies the exact headless set. The shared
`STREAM_LIMIT` default for untrusted child output is unchanged, and the
constant's comment already records that the listing grows with the test count.
It will need bumping when the suite grows again (it crossed the 64 KiB shared
cap at 58 tests); that suite addition is the growth trigger. Deriving the cap
from the expected selection size is a possible future cleanup, not required to
keep the current gate sound.

### IN-04: Profile-8 `EWDR` fault-kind precedence differs from profiles 1-7

**Disposition:** documented in code (commit `92ef6af`); no behavior change.

The nonzero-`EWDR` value check runs before the `graphics_pending` check, so a
nonzero `EWDR` written while a job is pending reports `GRAPHICS_CONFIGURATION`
whereas profiles 1-7 report `GRAPHICS_TRANSITION` for the same write. Both are
typed refusals that change no state. The idle-path fault is now pinned by the
new `indexed_ewdr_fault` case, and a comment in `src/core.c` records the
deliberate precedence. Moving the check would only change profile-8 behavior;
the pending-path precedence remains a minor, untested inconsistency by design.
