---
phase: 35-sprite-vs-background-priority-and-clipping
validated: 2026-12-10T11:20:00Z
status: validated
score: "4/4 requirements; 4/4 ROADMAP success criteria; 15/17 single-line mutants killed, 2 justified survivors"
requirements: [PRI-01, PRI-02, PRI-03, PRI-04]
tests_added:
  - "tests/sprite_profile_contract.c#priority_helper_truth_table (both-zero falsifiable control)"
  - "tests/sprite_profile_contract.c#indexed_clip_oversurface_y (new TAP case)"
headless_gate: "58 tests pass"
sanitizer_contract: "sprite_profile_contract 32/32 pass"
---

# Phase 35: Sprite-vs-background priority and clipping — Validation Audit

**Phase goal:** Composition compares sprite and NBG0 priority per pixel, distinguishes opaque black from transparent, and clips profile-8 coordinates instead of faulting.
**Audited:** 2026-12-10
**Status:** validated
**Method:** read the plans/summaries/verification/review, then falsify every named property with a one-line source mutation in a `/tmp` copy tree. The repository's implementation files were not modified.

## Coverage verdict

| Requirement / criterion | Status | Observing evidence | Mutation proof |
|---|---|---|---|
| **PRI-01** `PRINA` admits 0-7; `PRISA` fixed at 2; 0 is transparent | COVERED | `indexed_priority_admission_sweep` (0-7 compose), `indexed_priority_bitmap_admission` (bitmap tuple 0 and 7), `indexed_priority_prisa_fault`, `indexed_priority_reserved_prina_fault`, `indexed_sprites_only_reserved_prina_fault`, `indexed_priority_literals` PRINA=0 row | `prina_upper_bound_6` → sweep fails; `prina_reserved_accepted` → reserved fault fails; `prisa_not_fixed` → PRISA fault fails; `prina_zero_fallback_ignores_priority` → literal fails |
| **PRI-02** per-pixel compare; larger wins; equal tie to sprite; transparent falls through; opaque black ≠ transparent | COVERED | `priority_helper_truth_table`, `indexed_priority_sprite_above`, `indexed_priority_transparent_fallthrough`, `indexed_priority_literals`, `indexed_priority_midcomposition_prina` | `comparator_larger_wins`, `comparator_tie_to_nbg0`, `compositor_sprite_always_opaque`, `tile_marker_not_set`, `helper_transparent_sprite_wins`, `prina_not_latched` all killed by the owning cases |
| **PRI-03** literal `PRINA=0/1/2/3` at identical coordinates incl. opaque black | COVERED | `indexed_priority_literals` (four fresh instances, one fixed scene; only PRINA changes) | tie/larger/marker/fallback mutants all fail this case; `tile_marker_not_set` specifically falsifies the opaque-black row |
| **PRI-04** clip profile 8 to 0..511 × 0..255; profiles 1-7 keep the typed fault | COVERED | `indexed_clip_negative`, `indexed_clip_oversurface`, `indexed_clip_vertical`, **`indexed_clip_oversurface_y` (added)**, `profile7_clip_fault_preserved`, `graphics_profile_contract#malformed_commands` | `clip_negative_unsigned`, `clip_x_upper_512`, `clip_y_upper_256`, `profile7_rect_fault_disabled` all killed |
| **ROADMAP SC1** PRINA 0-7, PRISA=2, PRINA=0 transparent | COVERED | as PRI-01 | as PRI-01 |
| **ROADMAP SC2** per-pixel, larger wins, sprite tie, fall-through, opaque black | COVERED | as PRI-02; the literal matrix proves per-pixel (x=0 and x=2 disagree in one frame) rather than per-frame order | as PRI-02 |
| **ROADMAP SC3** literal 0/1/2/3 incl. opaque black | COVERED | `indexed_priority_literals` | as PRI-03 |
| **ROADMAP SC4** profile-8 clip, profiles 1-7 fault | COVERED | as PRI-04 | as PRI-04 |

**Score:** 4/4 requirements and 4/4 ROADMAP success criteria are covered by passing behavioral tests that fail when the property is violated.

## Tests added (test-only)

Both close cheap gaps; no implementation or bound changed.

1. `tests/sprite_profile_contract.c#priority_helper_truth_table` — added
   `vs_vdp2_priority_sprite_wins(0U, 1, 0U, 1) == 0`. The prior zero-priority
   lines were not falsifiable: a visible sprite with priority 2 wins 2-vs-0
   regardless of the field-0 guard. The both-zero case makes the sprite
   field-0 rule observable.
2. `tests/sprite_profile_contract.c#indexed_clip_oversurface_y` — new TAP case.
   An 8×2 sprite at `CMDYA=255` must store source row 0 at surface row 255 and
   skip source row 1 (y=256): 16 source reads, 8 drawing writes, literal row-255
   bank words. This is the upper-y branch the prior verification record listed
   as residual risk.

`indexed_clip_oversurface_y` raises the internal TAP case count 31 → 32; the
headless CTest selection remains 58 tests. `sprite_profile_contract` passes under
the focused sanitizer build (32/32).

## Mutation results (one literal source change per row, `/tmp` copy tree)

15 of 17 single-line mutants were killed by their owning assertion. Two
survivors are justified below; neither leaves a requirement unobserved.

| Mutant | Result |
|---|---|
| comparator larger-wins (`>=` → `<=`) | killed by `indexed_priority_admission_sweep` |
| comparator tie (`>=` → `>`) | killed by `indexed_priority_literals` |
| sprite priority-0 guard removed | killed by `priority_helper_truth_table` (after the added both-zero line) |
| compositor treats every sprite pixel as opaque | killed by `indexed_priority_transparent_fallthrough` |
| tile bit-15 marker not set | killed by `indexed_priority_literals` (opaque-black row) |
| sprite transparent helper returns sprite-wins | killed by `indexed_priority_transparent_fallthrough` |
| PRINA=0 fallback ignores priority | killed by `indexed_priority_literals` |
| PRINA upper bound 7 → 6 | killed by `indexed_priority_admission_sweep` |
| reserved PRINA accepted (`>7` → `>0x7f`, all three sites) | killed by `indexed_priority_reserved_prina_fault` |
| PRINA read live instead of latched | killed by `indexed_priority_midcomposition_prina` |
| PRISA check 2 → 3 | killed by `indexed_priority_prisa_fault` |
| signed x → unsigned x | killed by `indexed_clip_negative` |
| x upper bound 511 → 512 | killed by `indexed_clip_oversurface` |
| y upper bound 255 → 256 | killed by `indexed_clip_oversurface_y` (added) |
| profile 1-7 rectangle fault disabled | killed by `profile7_clip_fault_preserved` |
| **NBG0 priority-0 guard removed** | **survives (justified: dead branch)** |
| **single-line profile-8 bit-15 mask removal** | **survives (justified: redundant second mask)** |

### Justification of the two survivors

- **NBG0 priority-0 guard is logically redundant.** With `nbg0_field == 0`, a
  visible sprite has `sprite_field` in 1..7 (field 0 makes it invisible), so
  `sprite_field >= 0` is always true. Removing the guard cannot change any
  return value. The requirement "PRINA=0 is transparent" is enforced
  observably by the compositor fallback (`nbg0_raw_opaque && nbg0_priority != 0`)
  and is falsified end-to-end by `indexed_priority_literals` (the
  `prina_zero_fallback_ignores_priority` mutant dies there). No behavioral gap.
- **The published bit-15 invariant has two masks.** The NBG0 fallback masks
  `nbg0_word & 0x7fff` and the publication write masks `color & 0x7fff`, so one
  removed mask does not leak. A compound mutant (fallback unmasked + a
  profile-8-conditional publication mask) is killed by `tile_marker_leak`,
  `indexed_priority_sprite_above` and
  `indexed_priority_transparent_fallthrough`. The invariant is observed; the
  literal's bit-15 loop is defense in depth.

## Non-vacuous controls checked

- `indexed_priority_sprite_above` distinguishes sprite-over-tile from
  tile-over-sprite by literal pixels at the same coordinates and proves the raw
  bank word `0x0011` before the trigger.
- `indexed_priority_literals` changes only PRINA across four fresh instances;
  x=0 (opaque black tile wins at PRINA=3) and x=2 (transparent tile falls
  through) prove per-pixel composition, not a per-frame order.
- `indexed_clip_negative`/`oversurface`/`oversurface_y` use raw-surface wrap
  sentinels and read/write counts, so a skipped write or a row wrap fails.
- `profile7_clip_fault_preserved` asserts the typed `GRAPHICS_RANGE` fault and
  `VS_NOT_READY`, so an accidental profile-8-style clip in profiles 1-7 fails.

## Residual observations (non-blocking)

- The comparator's NBG0 field-0 guard is dead code relative to observable
  behavior (above); kept as defensive documentation.
- The profile-8 bit-15 invariant needs two simultaneous mask failures to
  violate, so a single-line mutant cannot falsify it. This is defense in depth,
  not a coverage hole.
- Headless only; no native/AppKit run and no product bound raised. The
  unobserved boundary is unchanged: native/AppKit, Saturn hardware timing,
  scanout, the physical CRAM read point and retail/firmware boot.

## Gate evidence

- `./scripts/check.sh --headless`: pass, 58 selected tests,
  `build/headless/headless-evidence.json`.
- `sprite_profile_contract`: 32/32 cases pass, including the two added controls.
- `build/headless-sanitize/sprite_profile_contract`: 32/32 pass.
- `git diff` touches only `tests/sprite_profile_contract.c`; no implementation,
  header, dependency, native source or bound changed.
