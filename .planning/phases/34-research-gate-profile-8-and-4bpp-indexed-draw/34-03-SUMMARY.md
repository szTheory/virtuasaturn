---
phase: 34-research-gate-profile-8-and-4bpp-indexed-draw
plan: 03
subsystem: graphics
tags: [profile-8, indexed-sprites, vdp1, vdp2, cram, tile-marker, headless-gate]
requires:
  - 34-01 (enum, sprite query, gate record)
  - 34-02 (identity, inheritance, 58-test registration)
  - profile-7 tile/CRAM seam
provides:
  - profile-8 command admission (CMDPMOD mode 0/ECD, CMDCOLR bank, span, EWDR)
  - 4bpp source decode and raw colour-bank-word surface write
  - live CRAM composition decode to RGB555
  - internal tile bit-15 opacity marker with marked/unmarked render split
  - runtime D-06 live-CRAM and D-07 raster-sample oracles
  - finalized profile-8 public API contract and process-brakes checks
affects:
  - Phase 35 (per-sprite priority and the unavailable PRIORITY_COMPARATOR bit)
tech-stack:
  added: []
  patterns:
    - profile-gated additive draw/composition branch (is_indexed_profile)
    - shared render loop with a marked/unmarked wrapper
    - TAP-style headless C contract linked to the public library
key-files:
  created: []
  modified:
    - src/core.c
    - src/vdp2.c
    - src/vdp2.h
    - tests/sprite_profile_contract.c
    - docs/graphics-profile.md
    - docs/qualification.md
    - docs/api-contract.md
    - tests/process_brakes_contract.py
decisions:
  - "Profile 8 is gated on one predicate, is_indexed_profile; profiles 1-7 keep their RGB555 draw and digests."
  - "CMDPMOD admits {0x0000, 0x0080} via (c[2] & 0xFF7F) == 0; CMDCOLR admits 0x0000-0x07F0 via (c[3] & 0xF80F) == 0."
  - "The source span is width*height/2 with one charged read per pixel; EWDR is pinned 0x0000."
  - "The tile pre-render is marked only for profile 8; the unmarked render keeps profile-7 output byte-identical."
  - "The compositor masks the internal bit-15 tile marker on publication; a leak test asserts no published word carries it."
metrics:
  duration: "~45m"
  completed: "2026-12-10"
status: complete
actuals:
  tokens: 17665
  tasks: 3
  commits: 3
plan_head_before: bdb8c1b1a904d301dedddddb10f39bc6b0b9c880
plan_head_after: bc305519bba084968e222669780f7c7c1c9a9ac5
---

# Phase 34 Plan 03: Profile-8 4bpp indexed draw Summary

Implement the profile-8 indexed draw end-to-end: admit only `CMDPMOD` mode 0
with ECD 0/1, accept the `CMDCOLR` palette bank, decode the 4bpp source, write
the raw 16-bit colour-bank word into the drawing surface, compose code!=0 live
through CRAM to RGB555, and pin the internal tile opacity marker plus the D-07
tile-latched vs bitmap-live sample split with runtime oracles.

## What changed

- `src/core.c`
  - Added `is_indexed_profile` beside `is_tile_profile`; it is the single gate
    for the new draw/composition branches.
  - `graphics_composition_admitted` now requires `SPCTL == 0x0000` for profile 8
    (profiles 1-7 keep `0x0020`), with `PRISA == 2` and `CCCTL == 0` unchanged.
  - `graphics_register_write` refuses a profile-8 `EWDR` (offset 6) other than
    `0x0000` with `GRAPHICS_CONFIGURATION`.
  - FETCH admits `CMDCOLR` for profile 8 only, requires
    `(CMDPMOD & 0xFF7F) == 0`, `(CMDCOLR & 0xF80F) == 0`, a 0x20-aligned
    `CMDSRCA` and `CMDSIZE` bits 15-14 zero, and bounds the source by
    `width*height/2` instead of `width*height*2`.
  - READ decodes the packed byte at `source + pixel/2` (high nibble left), with
    code 0 transparent and end code 0xF undrawn and row-ending on its second
    occurrence unless ECD=1; the work record's source address is the byte
    address and each pixel keeps one charged source read.
  - COMPOSING resolves `code != 0` through
    `CRAM[((word >> 4) & 0x7F) * 16 + (word & 0xF)]` and falls through to the
    background/zero path for code 0; the `& 0x7fff` publication stays.
  - The trigger pre-render calls the marked tile render for profile 8 and the
    unmarked render otherwise; `tile_background_word` treats a marked tile word
    with bit 15 clear as transparent and masks the marker on publication.
- `src/vdp2.c` / `src/vdp2.h`
  - Factored the shared loop into `vdp2_tile_render_internal`; added
    `vs_vdp2_tile_render_marked`, which ORs `0x8000` onto an opaque pixel so an
    opaque-black CRAM entry is distinguishable from a transparent cell.
    `vs_vdp2_tile_render` calls the same helper unmarked, so its output is
    byte-identical to before.
- `tests/sprite_profile_contract.c`
  - Added the copied opcode builder and 12 new TAP cases: `indexed_literal_pixel`,
    `indexed_transparency`, `indexed_end_code`, `indexed_ecd`,
    `indexed_spd_fault`, `indexed_cmdmod_fault`, `indexed_cmdcolr_fault`,
    `indexed_span_fault`, `tile_marker_leak`, `profile7_preserved_frame`,
    `indexed_cram_live` and `raster_sample_split` (15 cases total).
- `docs/graphics-profile.md`
  - Added the "Profile-8 draw contract" (CMDPMOD/CMDCOLR/span/EWDR/CRAM/marker
    rules) and updated the call-site table from 34-03-pending to landed.
- `docs/qualification.md`
  - Extended the Phase 34 delta with the draw rules, the new oracle cases and
    the marker/live/sample split; the headless count stays 58.
- `docs/api-contract.md` / `tests/process_brakes_contract.py`
  - Named `VS_PROFILE_DIRECT_LOAD_SH2_INDEXED` in the create/cpu-state/load/
    video/frame rows, changed the direct-load rows to
    `profiles 3, 4, 5, 6, 7 and 8`, added the `vs_vdp1_sprite_profile_get` row,
    and updated the process-brakes assertions accordingly.

## Tasks

| Task | Name | Commit |
| ---- | ---- | ------ |
| 1 | End-to-end profile-8 indexed draw: one literal pixel through CRAM | `a5cca1f` |
| 2 | Transparency, end code, ECD/SPD and atomic fault admission | `076ff45` |
| 3 | Tile opacity marker, live-CRAM split, raster sample split and docs | `bc30551` |

## Verification evidence

- Task 1 automated verify: configure + build `sprite_profile_contract` + run it
  → PASS. Acceptance greps: `is_indexed_profile` 7, `indexed_literal_pixel` 2,
  `0xF80F` 1, `0x001F` 5, `palette 16` 2, `Phase 34` 1.
- Task 2 automated verify: build + run `sprite_profile_contract` → PASS (11
  cases at that point). Acceptance greps for `indexed_end_code`, `indexed_ecd`,
  `indexed_spd_fault`, `indexed_cmdcolr_fault` each ≥ 1.
- Task 3 automated verify: build `sprite_profile_contract`,
  `tile_plane_contract`, `graphics_profile_contract`, `profile6_contract`; all
  pass; `python3 -B tests/process_brakes_contract.py` passes; the API-contract
  greps pass.
- Acceptance greps: `vs_vdp2_tile_render_marked` in `vdp2.h`/`vdp2.c`/`core.c`
  each 1; `tile_marker_leak`, `indexed_cram_live`, `raster_sample_split`,
  `profile7_preserved_frame` each ≥ 1; `CMDPMOD admits only 0x0000/0x0080` 1;
  `direct-load profiles 3, 4, 5, 6, 7 and 8` 3; `vs_vdp1_sprite_profile_get` 1.
- Full gate: `./scripts/check.sh --headless` **pass**, 58/58 headless tests,
  `build/headless/headless-evidence.json` status `pass`.
- `ctest -N` inspection: 63 total tests; the filtered headless selection stays
  58 (no new CTest registration).
- Literal oracles proven: bank 0/code 1 publishes `CRAM[1]`, bank 1/code 1
  publishes `CRAM[17]`, source `0x1234` decodes 1,2,3,4 left-to-right, palette
  16 (`CMDCOLR 0x0100`) publishes `CRAM[257]`; the pre-trigger surface read is
  the raw bank word (`0x0001`, `0x0011`, `0x0101`).
- Negative controls proven: SPD=1, non-mode-0 `CMDPMOD`, PR/CC/low `CMDCOLR`
  bits and an unaligned `CMDSRCA` fault `GRAPHICS_COMMAND` with no pixel, no
  frame and an untouched drawing surface; a `width*height/2` span that a `*2`
  span would reject draws correctly.
- D-07 proven: a post-`FBCR=3` VRAM/CRAM write leaves the tile pixel `0x041F`
  and changes the live bitmap pixel from `0x001F` to `0x03E0`; the live-CRAM
  test shows pixel 0 old (`0x001F`) and pixel 1 new (`0x03E0`) on consecutive
  ticks, bracketed by store-before (both new) and store-after (both old).
- Marker proven: the marked render returns `0x8000` for opaque black and
  `0x0000` for transparent; no published word has bit 15 set; the profile-7
  sprite-over-tile literals (`0x001F`, `0x041F`) are unchanged.

## Deviations from Plan

None - plan executed exactly as written. No `src/core.c` correction was exposed
by the task-2 controls.

## Known Stubs

None.

## Threat Flags

None beyond the plan's threat model. T-34-05/06/07/08 mitigations are
implemented: every command field is validated before effects with an atomic
typed fault; the CRAM index is a masked 11-bit value inside the 2048-entry
array; the tile marker is internal and masked before publication with a leak
test; the span is `width*height/2` under the existing pixel cap and VRAM-fit
checks, with no allocation.

## Deferred / out of scope

- Per-sprite priority and the `PRIORITY_COMPARATOR` unavailable bit remain
  Phase 35 work; profile 8 still requires PR/CC-zero banks and refuses SPD=1.
- 8bpp/256-colour and mixed mode remain deferred.
- STATE.md and ROADMAP.md are orchestrator-owned and were not modified by this
  plan.

## Residual risk

- One charged source read per pixel overcharges 4bpp (four pixels share a word);
  this is a labelled model policy that preserves the existing caps.
- The sprite path samples CRAM live while the tile plane is trigger-latched;
  hardware likely samples both per scanline. This is a labelled model
  simplification pinned by `raster_sample_split`, not hardware truth.
- The raw-word surface and the tile marker are model-policy-backed; the
  headless oracles prove the chosen contract, not Saturn hardware timing.

## Self-Check: PASSED

- Created/modified files exist: `src/core.c`, `src/vdp2.c`, `src/vdp2.h`,
  `tests/sprite_profile_contract.c`, `docs/graphics-profile.md`,
  `docs/qualification.md`, `docs/api-contract.md`,
  `tests/process_brakes_contract.py`.
- Commits exist: `a5cca1f`, `076ff45`, `bc30551` are ancestors of HEAD
  (measured `git rev-list --count bdb8c1b..HEAD` = 3).
- Task verifies and the full 58-test headless gate pass.
