---
phase: 29-cell-plane-decode-and-composition
plan: "02"
subsystem: graphics
tags: [vdp2, profile-7, tile-plane, pnt-flip, scroll-wrap, composition, atomic-publication, last-good]

# Dependency graph
requires:
  - phase: 29-cell-plane-decode-and-composition
    plan: "01"
    provides: profile-7 tile tuple admission, the pure 4bpp/PNT/render seam and one literal composed pixel
provides:
  - PNT H/V per-cell flip proven against literal mirrored pixels
  - integer SCX/SCY over the 512x512 plane with modulo wrap proven against literal scrolled pixels
  - tile-under-sprite composition at PRINA=1/PRISA=2, TVMD=0 black and BGON bit 0 transparent
  - atomic publication with public last-good retention on an unsupported tuple and seam-verified out-of-range refusal
  - profile-7 unavailable_features reduced to HARDWARE_TIMING (RENDER cleared) and the machine string refreshed
  - docs/tile-profile.md and docs/qualification.md record the admitted tile tuple and the 47 -> 48 count
affects: [30 (guest/oracle), 31 (proof ladder and timing qualification)]

actuals:
  tokens: 6892
  tasks: 3
  commits: 3
  plan_head_before: 3c34c1fbe38d1d0ee996e41a61e9f0a46476559d
  plan_head_after: 5ba55f8ff45ad9c0eef19e68f4edd08953febb85

tech-stack:
  added: []
  patterns:
    - literal-pixel contract tests over the private device seam (flip/scroll/wrap without guest overhead)
    - in-guest sprite command records to prove the tile/sprite composition order
    - single-tick advance to observe the composition flip boundary

key-files:
  created: []
  modified:
    - tests/tile_plane_contract.c
    - src/core.c
    - tests/tile_profile_cram_contract.c
    - docs/tile-profile.md
    - docs/qualification.md

key-decisions:
  - "Flip and scroll are proven directly through vs_vdp2_tile_render so the literal arithmetic is isolated from guest bus work; the public API keeps the end-to-end composed-pixel case."
  - "The scroll pattern stays anchored at PNT cell 16 (byte 0x20) with SCX=128 as the baseline so character 0 keeps the all-zero PNT table transparent; the one-dot shift is SCX=129 and a plane-origin SCX=1 case exercises the literal x+1 rule."
  - "The profile-7 RENDER unavailable bit is deliberately cleared and the Phase 28 tile_profile_cram_contract expected literal plus the vs_profile_get machine string are updated together; HARDWARE_TIMING stays set and hardware_timing_qualified remains 0."
  - "The last-good case mutates CHCTLA and PNCN0 after frame A publishes, re-arms and re-triggers, and asserts the public copy is byte-identical to frame A."

requirements-completed: [TILE-04, TILE-05, COMP-01, COMP-02]

coverage:
  - id: D1
    description: "PNT H/V flip bits render their cell mirrored against hand-computed literal pixels."
    requirement: TILE-04
    verification:
      - kind: unit
        ref: "ctest -R '^tile_plane_contract$' (render_flip)"
        status: pass
    human_judgment: false
  - id: D2
    description: "Integer SCX/SCY over the 512x512 plane wrap modulo 512, proven at 1-dot, one-cell and 511 literals including the SCX=1 plane-origin rule."
    requirement: TILE-05
    verification:
      - kind: unit
        ref: "ctest -R '^tile_plane_contract$' (render_scroll)"
        status: pass
    human_judgment: false
  - id: D3
    description: "The tile plane composes beneath sprites at PRINA=1/PRISA=2; TVMD=0 is all-zero, BGON bit 0 clear is transparent, and a sprite pixel overlays the tile colour."
    requirement: COMP-01
    verification:
      - kind: integration
        ref: "ctest -R '^tile_plane_contract$' (composition_tvmd_black, composition_bgon_transparent, composition_sprite_over_tile, priority_refusals)"
        status: pass
    human_judgment: false
  - id: D4
    description: "Publication is atomic: an unsupported tuple faults GRAPHICS_CONFIGURATION and retains frame A byte-for-byte, an out-of-range character returns GRAPHICS_RANGE, and the back buffer flips only at 71680 pixels."
    requirement: COMP-02
    verification:
      - kind: integration
        ref: "ctest -R '^tile_plane_contract$' (atomic_last_good, render_out_of_range, publication_atomic)"
        status: pass
      - kind: contract
        ref: "ctest -R '^tile_profile_cram_contract$'"
        status: pass
    human_judgment: false

metrics:
  duration: ~40min
completed: 2026-12-09
status: complete
---

# Phase 29 Plan 02: Cell Plane Decode and Composition Summary

**PNT flip, 512x512 wrap, tile-under-sprite composition and atomic last-good publication are proven with literal pixels, and the profile-7 render bit is cleared with the tile tuple recorded.**

## Performance

- **Duration:** ~40 min
- **Completed:** 2026-12-09
- **Tasks:** 3
- **Files modified:** 5

## Accomplishments

- `render_flip` drives `vs_vdp2_tile_render` over an asymmetric cell and proves H/V mirroring against hand-computed CRAM literals (dot `7-x`, `7-y`).
- `render_scroll` proves integer SCX/SCY modulo wrap at the 1-dot (SCX=129 plus a plane-origin SCX=1 case), one-cell (SCX/SCY=8 or 136) and 511 edges, including `(511+x)&511` and `(511+y)&511`.
- `composition_tvmd_black`, `composition_bgon_transparent`, `composition_sprite_over_tile` and `priority_refusals` prove the composition order and pinned priority tuple through the public frame.
- `atomic_last_good` proves frame A survives a CHCTLA/PNCN0 mutation byte-for-byte with `GRAPHICS_CONFIGURATION`; `render_out_of_range` reaches `GRAPHICS_RANGE` through the private seam; `publication_atomic` shows the copy is `NOT_READY` at 71679 composition pixels and `OK` at completion.
- Profile 7 now reports `unavailable_features == HARDWARE_TIMING`; the machine string records the available plane render; `hardware_timing_qualified` stays 0.
- `docs/tile-profile.md` records the admitted tuple, PLSZ `0x0000`-only with `0x0010` refused, and closes the "deferred" render items; `docs/qualification.md` records the Phase 29 delta and the 47 -> 48 count.
- `./scripts/check.sh --headless` passes with all 48 headless tests green.

## Task Commits

1. **Task 1: PNT flip and 512x512 scroll/wrap literals** - `bc6fbb1` (test)
2. **Task 2: Tile composition beneath sprites and the priority gate** - `efee528` (test)
3. **Task 3: Atomic publication, render-mask clear and docs records** - `5ba55f8` (feat)

_Plan metadata commit follows this summary._

## Files Created/Modified

- `tests/tile_plane_contract.c` - nine new cases: flip, scroll/wrap, out-of-range, TVMD black, BGON transparent, sprite-over-tile, priority refusals, atomic last-good, publication atomicity
- `src/core.c` - profile-7 mask reduced to `HARDWARE_TIMING`; `vs_profile_get` machine string refreshed; capability comment updated
- `tests/tile_profile_cram_contract.c` - Phase 28 expected-mask literal updated to `HARDWARE_TIMING`
- `docs/tile-profile.md` - render-implemented intro, capability row, admitted tuple and closure of the deferred render items
- `docs/qualification.md` - Phase 29 delta, 48-entry invariant and the RENDER-bit drop

## Decisions Made

- Proven flip/scroll through the private seam to keep the literal arithmetic isolated; the public API retains the end-to-end composed-pixel case.
- Kept the scroll pattern at PNT cell 16 with SCX=128 so character 0 remains the all-zero transparent PNT table; added a plane-origin SCX=1 case for the literal `x+1` rule.
- Cleared only the `RENDER` bit, keeping `HARDWARE_TIMING` and `hardware_timing_qualified = 0`; updated the Phase 28 contract literal and the machine string deliberately.

## Deviations from Plan

None - plan executed as written. The one-dot scroll case is anchored at SCX=129 relative to the cell-16 baseline (plus a plane-origin SCX=1 literal) because a nonzero PNT cell at the plane origin would alias character 0's data and make the surrounding PNT-zero cells non-transparent; this follows the plan's non-aliasing layout constraint.

## Issues Encountered

- **Sanitizer gate host-load flake (unrelated to this plan).** `./scripts/check.sh --headless --sanitize` passed once early in the session, but under sustained external host load (1-minute load average ~15-19 on 18 cores from an unrelated VM and another project's CI) the pre-existing `original_graphics_game_contract` exceeds its internal 10 s child deadline and reports `child_timeout`. Its correct-run child measured 8.8 s under that load versus ~0.6 s idle. The tile tests (`tile_plane_contract`, `tile_profile_cram_contract`) pass under sanitizer, and no Phase 29 file is involved. No bound was raised and no unrelated test was modified.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- Phase 30 (guest/oracle) can build on the proven TILE-04/TILE-05/COMP-01/COMP-02 contract.
- `./scripts/check.sh --headless` is green (48 tests); the focused sanitizer run of the tile tests is green. The full sanitizer gate is blocked only by the unrelated `original_graphics_game_contract` host-load flake above and should be re-run on an idle host.

---

## Self-Check

- `bc6fbb1`, `efee528` and `5ba55f8` are ancestors of HEAD; `git status` is clean.
- All nine new `tile_plane_contract` cases and both tile tests pass; the headless gate is green.
- `docs/tile-profile.md` no longer carries the "Deferred to the next phase" render items and records PLSZ `0x0000`-only.
- The profile-7 mask is `HARDWARE_TIMING` only; `hardware_timing_qualified` is 0.

*Phase: 29-cell-plane-decode-and-composition*
*Completed: 2026-12-09*
