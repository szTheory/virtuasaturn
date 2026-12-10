---
phase: 35-sprite-vs-background-priority-and-clipping
plan: 01
subsystem: graphics
tags: [vdp2, vdp1, sprite-priority, indexed-sprites, profile-8, headless]

requires:
  - phase: 34-research-gate-profile-8-and-4bpp-indexed-draw
    provides: frozen opacity sources, PRISA/PRINA, the sprite-over-NBG0 tie order and the opaque-black bit-15 marker

provides:
  - pure per-pixel sprite-vs-NBG0 priority comparator
  - profile-8 compositor wiring with effective NBG0 opacity
  - end-to-end sprite-over-tile and transparency fall-through cases
  - profile-8 per-pixel priority contract in docs

affects: [35-02, 35-03, 36, 37]

actuals:
  tokens: 3636
  tasks: 2
  commits: 2
  plan_head_before: 72e49da
  plan_head_after: 0e4b5be

tech-stack:
  added: []
  patterns:
    - "Pure comparator helper beside the existing pure VDP2 helpers"
    - "Profile-gated compositor branch; non-indexed branch byte-identical"

key-files:
  created: []
  modified:
    - src/vdp2.c
    - src/vdp2.h
    - src/core.c
    - tests/sprite_profile_contract.c
    - docs/graphics-profile.md

key-decisions:
  - "The comparator applies the zero-priority transparency rule itself and receives raw opacity flags."
  - "Effective NBG0 opacity is the raw marker AND PRINA nonzero; the fallback publishes 0x0000 when it is false."
  - "Profiles 1-7 keep the fixed sprite-over-background order and the 0x13d34bad preservation digest."

patterns-established:
  - "Comparator truth table: pure helper is exercised directly before the end-to-end binding"
  - "Priority anchor: raw bank word 0x0011 proves the surface is not RGB555 before the trigger"

requirements-completed: [PRI-02]

coverage:
  - id: D1
    description: "Pure per-pixel sprite-vs-NBG0 comparator with the pinned tie order"
    requirement: PRI-02
    verification:
      - kind: unit
        ref: "tests/sprite_profile_contract.c#priority_helper_truth_table"
        status: pass
    human_judgment: false
  - id: D2
    description: "Profile-8 compositor reads PRISA/PRINA and the sprite/NBG0 opacity through the comparator"
    requirement: PRI-02
    verification:
      - kind: integration
        ref: "tests/sprite_profile_contract.c#indexed_priority_sprite_above"
        status: pass
    human_judgment: false
  - id: D3
    description: "Transparent layers fall through, opaque black stays opaque and the bit-15 marker never publishes"
    requirement: PRI-02
    verification:
      - kind: integration
        ref: "tests/sprite_profile_contract.c#indexed_priority_transparent_fallthrough"
        status: pass
      - kind: unit
        ref: "tests/sprite_profile_contract.c#preservation_digest"
        status: pass
    human_judgment: false
  - id: D4
    description: "Profile-8 per-pixel priority and opacity contract documented"
    requirement: PRI-02
    verification:
      - kind: other
        ref: "docs/graphics-profile.md#Profile-8 per-pixel priority"
        status: pass
    human_judgment: false

duration: 12min
completed: 2026-12-10
status: complete
---

# Phase 35 Plan 01: Sprite-vs-background priority and clipping Summary

**Profile-8 per-pixel sprite-vs-NBG0 priority: a pure comparator (larger 3-bit priority wins, equal gives the sprite the tie, zero priority is transparent), wired into the compositor with raw opacity flags and effective NBG0 opacity, proven end-to-end with literal sprite-over-tile and fall-through frames.**

## Performance

- **Duration:** ~12 min
- **Started:** 2026-12-10T10:00Z
- **Completed:** 2026-12-10T10:12Z
- **Tasks:** 2
- **Files modified:** 5

## Accomplishments

- Added `vs_vdp2_priority_sprite_wins` in `src/vdp2.c`/`.h`: a pure comparator over masked 3-bit priorities and raw opacity flags. It returns 0 when the sprite is not visible, 1 when NBG0 is not visible, and otherwise `sprite_priority >= nbg0_priority` so the sprite wins ties.
- Rewrote the profile-8 COMPOSING branch in `src/core.c` to read PRISA (`0x0f0`) and PRINA (`0x0f8`), derive sprite opacity from the raw 4-bit code, derive NBG0 raw opacity from the tile bit-15 marker or the raw-opaque bitmap path, and publish the NBG0 colour only when effective opacity (raw marker AND PRINA nonzero) holds. The final `& 0x7fff` publication mask and the non-indexed branch are unchanged.
- Added `indexed_priority_sprite_above`, the end-to-end anchor: the sprite wins two opaque layers at (1,0), a transparent tile falls through at (0,0), the tile shows at (8,0), every published word has bit 15 clear, and the pre-trigger drawing surface holds the raw bank word 0x0011.
- Added `priority_helper_truth_table` (every opacity/priority branch, including 2-vs-3/4/7, transparent sprite, transparent NBG0, sprite priority 0, NBG0 priority 0, both transparent) and `indexed_priority_transparent_fallthrough` (code 0 over opaque tile publishes the tile colour, code 0 over transparent tile publishes 0x0000, code 1 over transparent tile publishes the sprite colour).
- Documented the profile-8 per-pixel priority contract in `docs/graphics-profile.md` and updated the compositor call-site row.

## Task Commits

Each task was committed atomically:

1. **Task 1: End-to-end profile-8 sprite-over-tile frame with a literal pixel** - `c5db640` (test)
2. **Task 2: Pure comparator, profile-8 compositor wiring, truth table and fall-through** - `0e4b5be` (feat)

_Note: Task 1 deliberately landed first with no production change so the end-to-end anchor passed on the existing fixed order._

## Files Created/Modified

- `src/vdp2.c` - `vs_vdp2_priority_sprite_wins` pure comparator.
- `src/vdp2.h` - comparator declaration and rule comment.
- `src/core.c` - profile-8 COMPOSING branch reads PRISA/PRINA and the sprite/NBG0 opacity through the comparator.
- `tests/sprite_profile_contract.c` - `indexed_priority_sprite_above`, `priority_helper_truth_table`, `indexed_priority_transparent_fallthrough`.
- `docs/graphics-profile.md` - profile-8 per-pixel priority contract and compositor row.

## Decisions Made

- The helper owns the zero-priority transparency rule and receives raw opacity flags, so the compositor does not duplicate the rule; the fallback separately checks effective NBG0 opacity for publication.
- The end-to-end PRINA=0 literal is deliberately not added here: profile-8 tile/bitmap admission still pins PRINA=1, so that literal lands with the PRINA 0-7 admission in Plan 35-02.
- The comparator is a private seam function with external linkage beside the existing pure VDP2 helpers, matching the established pattern.

## Deviations from Plan

None - plan executed exactly as written.

## Issues Encountered

- **Pre-existing full-gate failure (out of scope).** `./scripts/check.sh --headless` runs all 58 tests; 57 pass, including `sprite_profile_contract`, `tile_plane_contract` and `graphics_profile_contract`. `process_brakes_contract` fails on `FAIL: STATE is under 80 lines`: `.planning/STATE.md` is exactly 80 lines at HEAD and the check requires `< 80`. `STATE.md` is unmodified by this plan (`git diff HEAD -- .planning/STATE.md` is empty), so the failure predates this work and is orchestrator-owned bookkeeping. It was logged to `deferred-items.md` and not fixed, per the scope boundary and the instruction that the orchestrator owns STATE/ROADMAP writes.

## Verification Evidence

- Task 1: `cmake --build build/headless --target sprite_profile_contract && build/headless/sprite_profile_contract | grep -q 'sprite_profile_contract: PASS'` - pass.
- Task 2: `cmake --build build/headless --target sprite_profile_contract tile_plane_contract graphics_profile_contract` plus the three `PASS` greps - pass.
- `build/headless/sprite_profile_contract` reports `ok 16 - indexed_priority_sprite_above`, `ok 17 - priority_helper_truth_table`, `ok 18 - indexed_priority_transparent_fallthrough` and `sprite_profile_contract: PASS` (20 cases total).
- `preservation_digest` still asserts `0x13d34bad`; profiles 1-7 frames are unchanged.
- `./scripts/check.sh --headless`: 58 tests, 57 pass, only the pre-existing `process_brakes_contract` STATE-length assertion fails; no code test regressed.

## Known Stubs

None.

## Next Phase Readiness

- Plan 35-02 can widen PRINA admission to 0-7 and add the literal PRINA=0/1/2/3 frames plus the opaque-black case; the comparator, fallback rule and end-to-end scene helpers are in place.
- Residual risk: the PRINA=0 end-to-end literal is not yet exercised because admission pins PRINA=1; the helper's zero-priority rule and the compositor's `nbg0_priority != 0` fallback are covered by the truth table and code path, and the literal is pinned in 35-02.
- No new dependency, protected asset, native work or product bound was added. The headless selection stays 58 tests.

---
*Phase: 35-sprite-vs-background-priority-and-clipping*
*Completed: 2026-12-10*

## Self-Check: PASSED

- `35-01-SUMMARY.md` exists.
- `deferred-items.md` exists.
- Task commits `c5db640` and `0e4b5be` are ancestors of HEAD.
- `sprite_profile_contract`, `tile_plane_contract` and `graphics_profile_contract` pass.
- The only full-gate failure is the pre-existing `process_brakes_contract` STATE-length assertion, recorded in `deferred-items.md`.
