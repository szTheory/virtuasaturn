---
phase: 35-sprite-vs-background-priority-and-clipping
plan: 03
subsystem: graphics
tags: [vdp1, sprite-clipping, profile-8, signed-coordinates, headless]

requires:
  - phase: 35-sprite-vs-background-priority-and-clipping
    plan: 02
    provides: PRINA 0-7 admission, PRISA fixed at 2, per-pixel priority comparator and the reduced public mask

provides:
  - profile-8 signed CMDXA/CMDYA interpretation with clipping to 0..511 x 0..255
  - in-surface-only destination writes with truthful source-read and drawing-write accounting
  - preserved profiles 1-7 GRAPHICS_RANGE fault and 0x13d34bad preservation digest
  - public profile-8 query with clipping available
  - Phase 35 qualification delta with the measured gates

affects: [36, 37]

actuals:
  tokens: 6250
  tasks: 3
  commits: 3
  plan_head_before: 34c7722
  plan_head_after: 52d2b44

tech-stack:
  added: []
  patterns:
    - "Signed-coordinate clip helper: reject out-of-surface before the per-step charge and reuse the shared pixel tail"
    - "Profile-gated rectangle admission: the fault check stays non-indexed so profiles 1-7 are byte-identical"

key-files:
  created: []
  modified:
    - src/core.c
    - tests/sprite_profile_contract.c
    - docs/graphics-profile.md
    - docs/api-contract.md
    - docs/qualification.md

key-decisions:
  - "The clip guard runs before the cap check and per-step charge, so a skipped write charges no drawing write, transaction unit or device unit while the source READ still charges one read."
  - "The shared finish_sprite_pixel tail runs once for both a stored write and a skipped clipped pixel, so the pixel cursor and row-end state advance identically."
  - "The rectangle-fit fault remains non-indexed only; profile 8 admits any signed rectangle and clips it in the write path."
  - "The profile-8 unavailable mask drops only the clipping bit; the per-sprite-priority, 8bpp, mixed-mode, command-list and hardware-timing bits remain."

requirements-completed: [PRI-04]

coverage:
  - id: D1
    description: "Profile-8 negative x clips to row 0 x=0..3 without wrapping and charges 8 reads / 4 writes"
    requirement: PRI-04
    verification:
      - kind: integration
        ref: "tests/sprite_profile_contract.c#indexed_clip_negative"
        status: pass
    human_judgment: false
  - id: D2
    description: "Profile-8 over-surface x stores only x=508..511 without wrapping to row 1"
    requirement: PRI-04
    verification:
      - kind: integration
        ref: "tests/sprite_profile_contract.c#indexed_clip_oversurface"
        status: pass
    human_judgment: false
  - id: D3
    description: "Profile-8 negative y clips row 0, stores row 1 at row 0, and a fully clipped sprite publishes black with 0 writes"
    requirement: PRI-04
    verification:
      - kind: integration
        ref: "tests/sprite_profile_contract.c#indexed_clip_vertical"
        status: pass
    human_judgment: false
  - id: D4
    description: "Profiles 1-7 keep the typed GRAPHICS_RANGE fault for negative and over-surface rectangles"
    requirement: PRI-04
    verification:
      - kind: integration
        ref: "tests/sprite_profile_contract.c#profile7_clip_fault_preserved"
        status: pass
      - kind: integration
        ref: "tests/graphics_profile_contract.c#malformed_commands"
        status: pass
    human_judgment: false
  - id: D5
    description: "The public profile-8 mask no longer reports clipping unavailable and the docs state the contract"
    requirement: PRI-04
    verification:
      - kind: unit
        ref: "tests/sprite_profile_contract.c#query_contract"
        status: pass
      - kind: unit
        ref: "tests/sprite_profile_contract.c#preservation_digest"
        status: pass
      - kind: other
        ref: "docs/graphics-profile.md#Profile-8 clipping"
        status: pass
    human_judgment: false

duration: 20min
completed: 2026-12-10
status: complete
---

# Phase 35 Plan 03: Profile-8 clipping Summary

**Profile 8 interprets CMDXA/CMDYA as signed 16-bit coordinates and clips the destination to the 512x256 surface, storing only in-surface pixels with one source read per source pixel and one drawing write per stored pixel, while profiles 1-7 keep the exact GRAPHICS_RANGE fault and the 0x13d34bad preservation digest.**

## Performance

- **Duration:** ~20 min
- **Started:** 2026-12-10T05:05Z (approx.)
- **Completed:** 2026-12-10T05:26Z
- **Tasks:** 3
- **Files modified:** 5

## Accomplishments

- Added `indexed_surface_index` in `src/core.c`: it computes `(int16_t)CMDYA + pixel/width` and `(int16_t)CMDXA + pixel%width`, returns 0 when either coordinate is outside 0..511 / 0..255, and otherwise returns the word index `y*512+x`.
- Added `finish_sprite_pixel`, the single shared tail (increment the pixel cursor, clear the row-end state on a row boundary, switch to FETCH at the last pixel or READ otherwise). Both the stored-write path and the skipped-clipped-pixel path call it exactly once.
- Moved the rectangle-fit check behind a non-indexed guard. Profiles 1-7 keep the exact `GRAPHICS_RANGE` fault; profile 8 admits any signed rectangle. The nonzero-pixel, pixel-cap, source-alignment, source-span and VRAM-fit checks are unchanged.
- Added the profile-8-only WRITE guard before the cap check and per-step charge: an out-of-surface destination calls `finish_sprite_pixel` and returns without charging `drawing_writes`, `transaction_units`, `total_device_units` or `last_device_units`. The source READ still charges one read per source pixel.
- The WRITE branch now uses `indexed_surface_index` for profile 8 and keeps the existing index for profiles 1-7.
- Added `indexed_clip_negative` (x=0xFFFC: source pixels 4..7 at row 0 x=0..3, row-127/128 wrap sentinels clear, 8 reads / 4 writes), `indexed_clip_oversurface` (x=508: x=508..511 stored, row 1 x=0..3 clear, 8/4), `indexed_clip_vertical` (y=0xFFFF: row 1 at row 0, 16/8; fully clipped y=0xFFFE: 8/0 and a black frame) and `profile7_clip_fault_preserved` (x=0xFFFF and x=508 fault `GRAPHICS_RANGE` at `0x05c00000` with no published frame).
- Removed `VS_VDP1_SPRITE_UNAVAILABLE_CLIPPING` from the public mask; the exact-mask query test expects the reduced mask and the required-pointer/profile-refusal precedence is unchanged.
- Documented the clipping contract in `docs/graphics-profile.md`, replaced the pre-clipping wording in `docs/api-contract.md`, and appended the Phase 35 qualification delta with the measured gates.

## Task Commits

Each task was committed atomically:

1. **Task 1: Profile-8 signed-coordinate clipping and in-surface write accounting** - `fc75eac` (feat)
2. **Task 2: Public clipping availability, docs and the Phase 35 qualification delta** - `225b931` (feat)
3. **Task 3: Final headless and sanitizer gates, test-timeout measurement and preservation** - `52d2b44` (docs)

## Files Created/Modified

- `src/core.c` - `indexed_surface_index`, `finish_sprite_pixel`, the profile-8 WRITE clip guard, the non-indexed rectangle fault and the reduced public mask.
- `tests/sprite_profile_contract.c` - the four clipping cases and the reduced exact-mask expectation.
- `docs/graphics-profile.md` - the profile-8 clipping subsection and the updated read/write call-site row.
- `docs/api-contract.md` - the clipping-available `vs_vdp1_sprite_profile_get` row.
- `docs/qualification.md` - the Phase 35 priority and clipping delta and the measured gate record.

## Decisions Made

- The clip guard runs before the cap check and per-step charge so a skipped write is genuinely free in the write/transaction/device accounting, while the already-charged source read stays meaningful.
- The shared `finish_sprite_pixel` tail is the only cursor advance, so a skipped pixel and a stored pixel cannot diverge in row-end or next-job behavior.
- The rectangle fault remains non-indexed only; profile 8 stores the raw 16-bit command coordinates and clips in the write path. This keeps profiles 1-7 byte-identical.
- The measured `sprite_profile_contract` runtime (0.20 s headless, 0.83 s sanitizer) is far below 8 s, so the CTest `TIMEOUT 10` is unchanged.

## Deviations from Plan

None - plan executed exactly as written.

## Issues Encountered

None. The known load-sensitive `original_graphics_game_contract` sanitizer child passed (11.89 s) and needed no retry.

## Verification Evidence

- Task 1: `cmake --build build/headless --target sprite_profile_contract graphics_profile_contract` plus both `PASS` greps - pass. `sprite_profile_contract` reports `ok 26 - indexed_clip_negative`, `ok 27 - indexed_clip_oversurface`, `ok 28 - indexed_clip_vertical`, `ok 29 - profile7_clip_fault_preserved` (29 cases total).
- Task 1 acceptance greps: `indexed_surface_index` 3, `finish_sprite_pixel` 3, all four case names present.
- Task 2: build plus `sprite_profile_contract: PASS`; `VS_VDP1_SPRITE_UNAVAILABLE_CLIPPING` count in `src/core.c` is 0; `0x13d34bad` still asserted; `headless count stays 58` appears twice in `docs/qualification.md`; `profiles 1-7 keep the GRAPHICS_RANGE fault` appears in `docs/graphics-profile.md`; `clipping remains unavailable` is absent from `docs/api-contract.md`.
- Task 3: `./scripts/check.sh --headless` pass, 58 tests (build 3.20 s, CTest 14.05 s); `./scripts/check.sh --headless --sanitize` pass, 58 tests (build 6.32 s, CTest 31.49 s); `git diff --check HEAD` clean.
- The raw-surface sentinels prove no row/column wrap; the read/write counts (8/4 and 16/8) prove skipped-write charging; `profile7_clip_fault_preserved` and `graphics_profile_contract` prove profiles 1-7 still fault.

## Known Stubs

None.

## Threat Flags

None beyond the plan's threat model. T-35-07 is mitigated by the signed in-surface index before any store; T-35-08 by the unchanged source-read/transaction/tick bounds; T-35-09 by the non-indexed fault guard, the profile-7 case and the unchanged digest; T-35-10 by the reduced mask landing with the behavior and the exact-mask query test. No new dependency or package install was added.

## Next Phase Readiness

- Phase 36 can drive an original assembly guest to literal indexed and priority frames; the clipping behavior and its accounting are now pinned and reachable.
- Residual risk: clipping is model-policy system clipping to the drawing area; user clipping (`Clip=1`/`Cmod`) and `Pclp=1` remain deferred. Hardware timing, scanout and native/AppKit behavior remain unobserved. The full gate is headless and non-canonical.
- No product time, size or tick bound was raised. The headless selection stays 58 tests.

---

*Phase: 35-sprite-vs-background-priority-and-clipping*
*Completed: 2026-12-10*

## Self-Check: PASSED

- `35-03-SUMMARY.md` exists.
- Task commits `fc75eac`, `225b931` and `52d2b44` are ancestors of HEAD.
- `sprite_profile_contract` (29 cases), `tile_plane_contract` and `graphics_profile_contract` pass.
- `./scripts/check.sh --headless` and `./scripts/check.sh --headless --sanitize` pass the 58-test selection.
- The preservation digest is still 0x13d34bad and no product bound was raised.
