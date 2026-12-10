---
phase: 29-cell-plane-decode-and-composition
plan: "01"
subsystem: graphics
tags: [vdp2, profile-7, tile-plane, 4bpp-cell, pnt, composition, cram, rgb555]

# Dependency graph
requires:
  - phase: 28-boundary-research-gate-and-cram-seam
    provides: profile 7, the colour-RAM window and the pinned 04EF/FFFF tile contract in docs/tile-profile.md
provides:
  - profile-7 tile tuple admission selected by CHCTLA (0x0000 tile, 0x0032 inherited bitmap, else GRAPHICS_CONFIGURATION)
  - five new VDP2 register offsets (PNCN0/PLSZ/MPABN0/MPCDN0/CRAOFA) admitted for profile 7 only
  - pure 4bpp cell nibble, one-word PNT decode and 320x224 tile render in the private src/vdp2.c seam
  - tile background pre-render into the composition back buffer, composited under zero sprites, one literal RGB555 pixel end to end
  - tile_plane_contract classified headless; len(HEADLESS) 47 -> 48; README prose matched
affects: [29-02 (scroll/flip/composition edges), 30 (guest/oracle), 31 (proof ladder)]

# Actuals (#2632) — pairs with the plan's `estimate` to calibrate future estimates.
actuals:
  tokens: 10534
  tasks: 3
  commits: 3
  plan_head_before: afcb68d226b254ed6a2d56c8417b75e7b309d9c0
  plan_head_after: d08edbb988e2d5cda3cdd5799b7f5e8b45bddaae

# Tech tracking
tech-stack:
  added: []
  patterns:
    - pure device seam beside the CRAM helpers (integer-only, no allocation, bounds-checked, timing-independent)
    - double-buffered graphics publication with a pre-rendered background and last-good retention on refusal

key-files:
  created:
    - tests/tile_plane_contract.c
  modified:
    - src/vdp2.h
    - src/vdp2.c
    - src/core.c
    - CMakeLists.txt
    - scripts/check.py
    - tests/qualification_evidence_contract.py
    - README.md

key-decisions:
  - "Tile vs bitmap source is latched at the FBCR composition trigger (graphics_tile_mode) so a mid-composition CHCTLA write cannot switch the source under the pre-render."
  - "graphics_background for tile mode is derived from BGON bit 0 (N0ON), not the bitmap 0x0101 literal; the bitmap path keeps ==0x0101."
  - "The tile pre-render writes the composition back buffer after w->job becomes COMPOSING; an out-of-range character faults GRAPHICS_RANGE and never flips, retaining the last good frame."
  - "The test reads back VDP2 registers through a guest MOV.W fetch into WorkRAM because direct-load register reads are not exposed through vs_instance_read_memory."
  - "The test busy-waits ~72000 ticks in a 3-instruction guest loop so frame A publishes and the job reaches CHANGED before a second, deliberately refused composition attempt."

patterns-established:
  - "Off-pinned admission: a value commits at the register (mask 0xffff), and the FBCR trigger refuses without publishing, so atomicity lives at publication."

requirements-completed: [TILE-01, TILE-02, TILE-03]

coverage:
  - id: D1
    description: "Profile 7 admits the pinned tile tuple by CHCTLA 0x0000, renders one 4bpp cell through composition and publishes a literal RGB555 pixel; the inherited bitmap tuple still admits and any other active CHCTLA faults GRAPHICS_CONFIGURATION."
    requirement: TILE-01
    verification:
      - kind: integration
        ref: "ctest -R '^tile_plane_contract$' (literal_pixel, bitmap_path, chctla_refusals)"
        status: pass
    human_judgment: false
  - id: D2
    description: "Each off-pinned tuple value commits then refuses at composition, retaining frame A byte-for-byte and never entering COMPOSING; profiles 1-6 refuse the PNCN0 offset with DATA_RANGE."
    requirement: TILE-01
    verification:
      - kind: integration
        ref: "ctest -R '^tile_plane_contract$' (tuple_refusals, profiles_refuse_tile_offsets)"
        status: pass
    human_judgment: false
  - id: D3
    description: "Pure cell nibble order, one-word PNT palette/flip/character fields and character n at n*0x20, with dot-0 transparency and a second non-zero colour."
    requirement: TILE-02
    verification:
      - kind: unit
        ref: "ctest -R '^tile_plane_contract$' (cell_decode, pnt_decode, character_base, render_transparent)"
        status: pass
    human_judgment: false

# Metrics
duration: 11min
completed: 2026-12-09
status: complete
---

# Phase 29 Plan 01: Cell Plane Decode and Composition Summary

**Profile-7 tile tuple admission, a pure 4bpp cell / one-word PNT / 320x224 render in src/vdp2.c, and one literal RGB555 pixel composed under zero sprites in the public frame.**

## Performance

- **Duration:** ~11 min
- **Started:** 2026-12-09T20:14:09Z
- **Completed:** 2026-12-09T20:24:42Z
- **Tasks:** 3
- **Files modified:** 8 (7 modified, 1 created)

## Accomplishments
- The five tile register offsets (PNCN0 0x030, PLSZ 0x03A, MPABN0 0x040, MPCDN0 0x042, CRAOFA 0x0E4) are profile-7-only with mask 0xffff; profiles 1-6 refuse them with DATA_RANGE unchanged.
- `graphics_composition_admitted` dispatches on CHCTLA: 0x0000 validates the pinned tile tuple, 0x0032 keeps the inherited profile-6 bitmap tuple, and any other active value refuses before publication.
- Pure `vs_vdp2_cell_nibble`, `vs_vdp2_pnt_decode` and `vs_vdp2_tile_render` live in src/vdp2.c: integer-only, no allocation, every PNT and character fetch bounds-checked, N0ON/dot-0 transparency.
- The composition fills `graphics_frames[published ^ 1]` with the tile background before the sprite overlay and publishes only after a complete, fault-free render.
- `tile_plane_contract` proves one literal RGB555 pixel at (1,0) through the public frame, the transparent dot-0 background, the bitmap path, the refusal taxonomy, the pure decode literals and character n at n*0x20.
- Wave-1 gate closes: `tile_plane_contract` in REQUIRED/HEADLESS, `len(HEADLESS) == 48`, README "runs the 48 tests".

## Task Commits

1. **Task 1: End-to-end profile-7 tile frame** - `f3fdf35` (feat)
2. **Task 2: Admission taxonomy hardening** - `8ca868c` (test)
3. **Task 3: Cell-decode and PNT-field literal hardening** - `d08edbb` (test)

_Plan metadata commit follows this summary._

## Files Created/Modified
- `src/vdp2.h` - private declarations for cell nibble, PNT decode and tile render
- `src/vdp2.c` - pure decode/render implementation (big-endian word helper, bounds checks)
- `src/core.c` - five-offset admission, tile-tuple admission sibling, CHCTLA dispatch, `graphics_tile_mode` latch, composition pre-render and tile background source
- `tests/tile_plane_contract.c` - nine-case public-API + private-seam contract
- `CMakeLists.txt` - `tile_plane_contract` target/test, no UNIX/TARGET guard
- `scripts/check.py` - `tile_plane_contract` in REQUIRED and HEADLESS
- `tests/qualification_evidence_contract.py` - `len(HEADLESS)` 47 -> 48
- `README.md` - headless prose 47 -> 48

## Decisions Made
- Latched the tile-vs-bitmap source at trigger time so a mid-composition CHCTLA write cannot switch the source under the pre-render.
- Tile `graphics_background` comes from BGON bit 0 (N0ON); the bitmap path keeps the `== 0x0101` form.
- The direct N0ON-clear sampler case uses a local `vs_vdp2`/VRAM buffer because `vs_instance` is opaque; the public loop skips the pre-render when BGON bit 0 is clear.
- Register read-back in the test is a guest `MOV.W` fetch into WorkRAM (`vs_instance_read_memory` does not expose VDP2 registers for direct-load profiles).

## Deviations from Plan

None - plan executed as written. Implementation-level choices (local sampler buffer for the direct render case, an in-guest busy-wait before the second composition, and register read-back via a guest fetch) follow the plan's intent and add no scope.

## Issues Encountered
- The VDP1 FETCH job consumes the 16-word command record one word per device tick, so the first test needed 20 no-op ticks (not 4) before the ERASE transition; corrected within Task 1 before commit.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness
- Plan 29-02 can build scroll/flip/composition-edge expansions on the proven slice: the sampler already applies per-cell H/V flips and 512x512 modulo scroll.
- Both gates pass: `./scripts/check.sh --headless` and `./scripts/check.sh --headless --sanitize`.
- Note for the planner: `docs/tile-profile.md` still says "Plane render is unavailable in this phase"; Plan 29-02/31 should update that prose when the phase closes.

---

## Self-Check

- `src/vdp2.h`, `src/vdp2.c`, `src/core.c`, `tests/tile_plane_contract.c`, `CMakeLists.txt`, `scripts/check.py`, `tests/qualification_evidence_contract.py`, `README.md` all present and committed.
- Task commits `f3fdf35`, `8ca868c`, `d08edbb` are ancestors of HEAD.
- `ctest -R '^tile_plane_contract$'` and both headless gates pass.

*Phase: 29-cell-plane-decode-and-composition*
*Completed: 2026-12-09*
