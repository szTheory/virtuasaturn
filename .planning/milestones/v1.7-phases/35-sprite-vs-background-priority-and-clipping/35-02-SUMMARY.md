---
phase: 35-sprite-vs-background-priority-and-clipping
plan: 02
subsystem: graphics
tags: [vdp2, vdp1, sprite-priority, prina, prisa, profile-8, headless]

requires:
  - phase: 35-sprite-vs-background-priority-and-clipping
    plan: 01
    provides: pure per-pixel sprite-vs-NBG0 comparator, profile-8 compositor wiring, effective NBG0 opacity

provides:
  - profile-8-only PRINA 0-7 admission in the tile and inherited bitmap tuples
  - PRISA fixed at 2 and reserved-PRINA refusal at the composition trigger
  - literal PRINA 0/1/2/3 frames at identical coordinates with the opaque-black case
  - reduced public unavailable mask with the priority comparator available

affects: [35-03, 36, 37]

actuals:
  tokens: 5095
  tasks: 3
  commits: 3
  plan_head_before: a0e7056
  plan_head_after: e0bcc70

tech-stack:
  added: []
  patterns:
    - "Profile-gated admission branch: indexed profiles admit the whole PRINA word in 0..7; profile 7 keeps the exact ==1 check"
    - "Literal matrix at one fixed scene with PRINA as the only changing input"

key-files:
  created: []
  modified:
    - src/core.c
    - tests/sprite_profile_contract.c
    - docs/graphics-profile.md
    - docs/api-contract.md

key-decisions:
  - "Profile 8 compares the whole PRINA word, not the masked 3-bit field, so reserved higher nibbles fault at the trigger instead of being silently masked."
  - "The four literal rows reuse one tile+sprite scene; only PRINA changes, so every priority rule has an owning pixel."
  - "The public mask drops only the priority-comparator bit; clipping stays unavailable until Plan 35-03."

patterns-established:
  - "Admission sweep plus two fault controls distinguish an admitted profile-8 value from the preserved profile-7 refusal."
  - "Opaque-black is proven at the same coordinates as the tie and transparency rows, so a colour-value mistake cannot hide behind a transparent cell."

requirements-completed: [PRI-01, PRI-03]

coverage:
  - id: D1
    description: "Profile 8 admits PRINA 0-7 in the tile and bitmap tuples, PRISA stays fixed at 2, and reserved fields fault"
    requirement: PRI-01
    verification:
      - kind: integration
        ref: "tests/sprite_profile_contract.c#indexed_priority_admission_sweep"
        status: pass
      - kind: integration
        ref: "tests/sprite_profile_contract.c#indexed_priority_bitmap_admission"
        status: pass
      - kind: integration
        ref: "tests/sprite_profile_contract.c#indexed_priority_prisa_fault"
        status: pass
      - kind: integration
        ref: "tests/sprite_profile_contract.c#indexed_priority_reserved_prina_fault"
        status: pass
      - kind: integration
        ref: "tests/tile_plane_contract.c#priority_refusals"
        status: pass
    human_judgment: false
  - id: D2
    description: "Literal PRINA 0/1/2/3 frames pin transparent/above/tie/below at identical coordinates, including opaque black"
    requirement: PRI-03
    verification:
      - kind: integration
        ref: "tests/sprite_profile_contract.c#indexed_priority_literals"
        status: pass
    human_judgment: false
  - id: D3
    description: "The public profile-8 query reports the comparator available, the profiles 1-7 digest is unchanged, and the docs state the contract"
    requirement: PRI-01
    verification:
      - kind: unit
        ref: "tests/sprite_profile_contract.c#query_contract"
        status: pass
      - kind: unit
        ref: "tests/sprite_profile_contract.c#preservation_digest"
        status: pass
      - kind: other
        ref: "docs/graphics-profile.md#Profile-8 per-pixel priority"
        status: pass
    human_judgment: false

duration: 22min
completed: 2026-12-10
status: complete
---

# Phase 35 Plan 02: PRINA admission and literal priority frames Summary

**Profile 8 admits PRINA 0-7 while PRISA stays fixed at 2, the reserved PRINA field faults at the trigger, and four literal frames at one scene pin transparent/above/tie/below plus the opaque-black case; the public query now reports the per-pixel priority comparator available.**

## Performance

- **Duration:** ~22 min
- **Started:** 2026-12-10T10:15Z
- **Completed:** 2026-12-10T10:37Z
- **Tasks:** 3
- **Files modified:** 4

## Accomplishments

- `vdp2_configuration_admitted` and `vdp2_tile_configuration_admitted` now branch on `is_indexed_profile` before the PRINA equality check. Profile 8 compares the whole PRINA word and refuses anything above 7; profile 7 keeps the exact `PRINA == 0x0001` expectation. The register write mask, the `graphics_composition_admitted` PRISA==2 check and every profile 1-7 expectation are unchanged.
- Added `indexed_priority_admission_sweep` (PRINA 0-7 with a tile+sprite scene; sprite wins 0-2, tile wins 3-7), `indexed_priority_bitmap_admission` (the inherited bitmap tuple publishes the sprite at PRINA=0 and the bitmap at PRINA=7), `indexed_priority_prisa_fault` and `indexed_priority_reserved_prina_fault` (both fault `GRAPHICS_CONFIGURATION` at `0x05d00002`, job stays `ERASED`, copy returns `NOT_READY`).
- Added `indexed_priority_literals`: one fixed tile+sprite scene with sprite priority 2, tile dots 1,2,0,3, an opaque-black CRAM[1], red CRAM[2], green CRAM[3] and a blue sprite CRAM[17]. PRINA=0 publishes blue,0x0000,blue,blue; PRINA=1 and 2 publish blue,red,blue,blue; PRINA=3 publishes 0x0000,red,blue,green. Every published word has bit 15 clear and each row is a fresh instance at identical coordinates.
- Removed `VS_VDP1_SPRITE_UNAVAILABLE_PRIORITY_COMPARATOR` from the profile-8 query mask; `VS_VDP1_SPRITE_UNAVAILABLE_CLIPPING` stays. The exact-mask query test expects the reduced mask and the profiles 1-7 preservation digest still returns `0x13d34bad`.
- Documented PRINA 0-7 admission, PRISA 2, the four literal rows, the opaque-black case and the profile-7 default-tuple note in `docs/graphics-profile.md`; updated the `vs_vdp1_sprite_profile_get` row in `docs/api-contract.md` with the comparator available and `clipping remains unavailable`.

## Task Commits

Each task was committed atomically:

1. **Task 1: Profile-8 PRINA 0-7 admission, PRISA fixed and reserved-field refusal** - `0cdaf89` (feat)
2. **Task 2: Literal PRINA 0/1/2/3 frames and the opaque-black case at the same coordinates** - `946191c` (test)
3. **Task 3: Public comparator availability, preservation digest and priority docs** - `e0bcc70` (feat)

## Files Created/Modified

- `src/core.c` - profile-8-only PRINA 0-7 admission in the tile and bitmap tuples; reduced public unavailable mask.
- `tests/sprite_profile_contract.c` - `indexed_priority_admission_sweep`, `indexed_priority_bitmap_admission`, `indexed_priority_prisa_fault`, `indexed_priority_reserved_prina_fault`, `indexed_priority_literals` and the reduced-mask query expectation.
- `docs/graphics-profile.md` - PRINA/PRISA admission, the four literal rows and the opaque-black contract.
- `docs/api-contract.md` - comparator-available query row with `clipping remains unavailable`.

## Decisions Made

- The admission compares the whole PRINA word, not the masked 3-bit priority field, so `0x0010` (admitted by the `0x7777` write mask) faults at the composition trigger instead of being silently masked.
- The four literal rows share one scene and differ only in PRINA, so the frame difference is attributable to priority alone.
- The bitmap admission case covers the inherited tuple half of the change independently of the tile literals.

## Deviations from Plan

None - plan executed exactly as written.

## Verification Evidence

- Task 1: `cmake --build build/headless --target sprite_profile_contract tile_plane_contract` plus the two `PASS` greps - pass. `sprite_profile_contract` reports `ok 21 - indexed_priority_admission_sweep`, `ok 22 - indexed_priority_bitmap_admission`, `ok 23 - indexed_priority_prisa_fault`, `ok 24 - indexed_priority_reserved_prina_fault`; `tile_plane_contract` still passes its profile-7 `priority_refusals` and `atomic_last_good`.
- Task 2: build plus `sprite_profile_contract: PASS` - pass; `ok 25 - indexed_priority_literals`.
- Task 3: build plus `sprite_profile_contract: PASS`, `grep -q 'priority comparator'`, `grep -q 'clipping remains unavailable'` and `grep -q 'PRINA'` - pass. `grep -c VS_VDP1_SPRITE_UNAVAILABLE_PRIORITY_COMPARATOR src/core.c` is 0; `VS_VDP1_SPRITE_UNAVAILABLE_CLIPPING` is still present; `preservation_digest` still asserts `0x13d34bad`.
- Wave end: `./scripts/check.sh --headless` reports `pass`, mode headless, 58 selected tests, non-canonical record `build/headless/headless-evidence.json`. No native test ran.

## Known Stubs

None.

## Threat Flags

None beyond the plan's threat model. The PRINA admission change is the T-35-04 mitigation (whole-word 0-7 with reserved-nibble refusal); the PRISA==2 check remains the T-35-05 mitigation; the exact-mask query test and docs row keep the T-35-06 claim truthful. No new dependency or package install was added.

## Next Phase Readiness

- Plan 35-03 can remove the clipping bit and clip profile-8 coordinates while profiles 1-7 keep the typed fault; the priority comparator and its admission are now reachable and pinned.
- Residual risk: the literal matrix is tile-only plus a separate bitmap admission; unstated priority ties remain model policy; hardware timing, scanout and native/AppKit behavior remain unobserved. The full gate is headless and non-canonical.

---

*Phase: 35-sprite-vs-background-priority-and-clipping*
*Completed: 2026-12-10*

## Self-Check: PASSED

- `35-02-SUMMARY.md` exists.
- Task commits `0cdaf89`, `946191c` and `e0bcc70` are ancestors of HEAD.
- `sprite_profile_contract` (25 cases) and `tile_plane_contract` pass.
- `./scripts/check.sh --headless` passes the 58-test selection.
