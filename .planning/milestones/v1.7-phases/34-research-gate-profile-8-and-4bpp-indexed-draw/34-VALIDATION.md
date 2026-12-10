---
phase: 34-research-gate-profile-8-and-4bpp-indexed-draw
status: validated
validated: 2026-12-10
head: 525ab59663e970fc8b3af7fd9120d1ad9c98995f
score: "6/6 SPR requirements COVERED; 5/5 ROADMAP success criteria COVERED; 24/24 behavioral mutants killed"
requirements:
  SPR-01: covered
  SPR-02: covered
  SPR-03: covered
  SPR-04: covered
  SPR-05: covered
  SPR-06: covered
gaps:
  - id: G1
    severity: warning
    status: closed
    requirement: SPR-02
    summary: "CMDPMOD refusal covered only modes 1 and 5; a mask admitting only bit 4 (mode 2) or only bit 5 (mode 4) survived. Closed by sweeping every disallowed CMDPMOD bit."
  - id: G2
    severity: warning
    status: closed
    requirement: SPR-03
    summary: "CMDCOLR refusal covered bits 15, 11 and 0 only; a mask admitting CC bits 13-12 or low bits 1-3 survived. Closed by sweeping every reserved CMDCOLR bit."
  - id: G3
    severity: warning
    status: closed
    requirement: SPR-05
    summary: "The end-code scene was 8x1, so 'ends a row' and 'ends the sprite' were indistinguishable; a whole-sprite-end mutant survived. Closed by an 8x2 scene whose second row must still draw."
  - id: G4
    severity: warning
    status: closed
    requirement: SPR-05
    summary: "The first-0xF-undrawn assertion was vacuous because CRAM[15] was unset; drawing the end code also published 0. Closed by setting CRAM[15]=0x7C00."
  - id: G5
    severity: info
    status: closed
    requirement: SPR-04
    summary: "No assertion pinned the 'one charged source read per pixel' model policy. Closed by asserting source_reads == 8 for an 8-pixel sprite."
  - id: G6
    severity: info
    status: closed
    requirement: SPR-06
    summary: "The profile-8 SPCTL=0x0000 admission had no negative control. Closed by indexed_spctl_fault (SPCTL=0x0020 faults GRAPHICS_CONFIGURATION at FBCR)."
  - id: R1
    severity: info
    status: recorded
    requirement: SPR-06
    summary: "Opaque black is distinguishable from transparent only in the internal marked tile render; the published Phase-34 frame collapses both to 0x0000. The per-pixel comparator is Phase 35 by design."
  - id: R2
    severity: info
    status: recorded
    requirement: ROADMAP SC1
    summary: "The frozen gate record is documentary evidence; no automated test asserts its seven rows, labels, run ID or frozen SHA."
  - id: R3
    severity: info
    status: recorded
    requirement: SPR-01
    summary: "The preservation digest covers public metadata plus the profile-7 tile and profile-6/7 raster scalars. Full profile 1-6 behavioral preservation rests on the pre-existing suite, not a new per-profile frame digest."
tests_added: "0 new executables; 1 new TAP case (indexed_spctl_fault) and 5 expanded cases in tests/sprite_profile_contract.c (17 TAP cases total)"
tests_modified:
  - tests/sprite_profile_contract.c
implementation_changes: none
gate: "./scripts/check.sh --headless -> pass, 58 tests, 0 failed/skipped; source_dirty true (test-only edit); headless, no native, no product bound raised"
---

# Phase 34: Validation coverage audit

**Scope:** SPR-01..06 and the five Phase 34 ROADMAP success criteria. Headless-only;
no native/AppKit work, no implementation change, no product bound raised.
**Baseline:** HEAD `525ab59`; headless gate passes 58 tests.
**Method:** map each requirement to its automated owner or evidence, then mutate the
observed property in a throwaway copy (`/tmp/vs-mut34`, excluded from the repo) and
confirm the owning test fails. Implementation files were not modified. Twenty-four
mutants were run; none survived.

## Requirement-to-evidence map

| Item | Requirement | Status | Observing test / evidence | Adversarial check |
|------|-------------|--------|---------------------------|-------------------|
| SPR-01 | Profile 8 public enum/name/query, inherits profile 7, profiles 1-7 preserved | COVERED | `query_contract` asserts enum 8, every pinned field, the unavailable mask, NULL precedence and unchanged-output refusals for 7/99. `identity` asserts the exact name/machine, tile/raster/graphics/video/CPU inheritance, `vs_instance_create(8)` and `VS_NOT_READY`. `preservation_digest` pins FNV-1a `0x13d34bad` and recomputes it twice. `profile7_preserved_frame` pins profile-7 pixels `0x001F`/`0x041F`. `profile6_contract`, `profile_contract`, `tile_plane_contract`, `graphics_profile_contract` and `tile_profile_cram_contract` stay green. | `profile8_name_changed` -> `identity`; `profile8_expected_spctl_rgb` -> nine cases incl. `indexed_spctl_fault`; `query_palette_bits_wrong` -> `query_contract`; `unmarked_tile_colour_changed` -> `profile7_preserved_frame`. |
| SPR-02 | `CMDPMOD` admits mode 0 only; other modes fault before publication | COVERED | `indexed_cmdmod_fault` sweeps every disallowed bit 0-15 except ECD bit 7 (all seven colour modes, SPD, MON/HSS/Pclp/Clip/Cmod/Mesh and colour calculation). `indexed_spd_fault` covers SPD=1 and ECD=1/SPD=1. `expect_command_fault` asserts `GRAPHICS_COMMAND` at `0x05c00000`, a `NOT_READY` frame and an untouched drawing surface. ECD=1 admission is proven by `indexed_ecd`. | `cmdmod_mode2_admitted`, `cmdmod_mode4_admitted`, `spd_admitted` all killed by `indexed_cmdmod_fault`/`indexed_spd_fault`. |
| SPR-03 | `CMDCOLR` bank; `bank*16+code`; out-of-range/reserved bank faults atomically | COVERED | `indexed_literal_pixel`: bank 0/code 1 -> `CRAM[1]`, bank 1/code 1 -> `CRAM[17]`, palette 16 (`0x0100`) -> `CRAM[257]`. `indexed_cmdcolr_fault` sweeps every reserved bit (PR 15-14, CC 13-11, low 3-0); palettes 10-4 are admitted. | `bank_shift_x16_to_x1` -> `indexed_literal_pixel`; `cmdcolr_cc_bits_admitted` and `cmdcolr_lowbit1_admitted` -> `indexed_cmdcolr_fault`. |
| SPR-04 | 4bpp two pixels/byte high-nibble-left; address/span rules; one read per pixel | COVERED | `indexed_literal_pixel` source `0x1234` decodes 1,2,3,4 left-to-right and now asserts `source_reads == 8` for 8 pixels. `indexed_span_fault` draws a 128x128 sprite whose `/2` span fits VRAM where `*2` would cross it, and refuses an unaligned `CMDSRCA`. | `nibble_order_swapped` -> four draw cases; `span_times2` and `unaligned_source_admitted` -> `indexed_span_fault`. |
| SPR-05 | Code 0 transparent; end code `0xF` second occurrence; ECD/SPD pinned; ECD=0/SPD=1 refused | COVERED | `indexed_transparency` publishes the background for code 0 and `0x0000` for code 1 with `CRAM[1]=0`, so opaque black is not collapsed. `indexed_end_code` now sets `CRAM[15]=0x7C00` (first `0xF` undrawn is observable) and adds an 8x2 scene (second `0xF` ends only its row). `indexed_ecd` draws `CRAM[15]`; `indexed_spd_fault` refuses SPD=1. | `transparent_code_treated_opaque` -> `indexed_transparency`; `end_code_first_occurrence`, `end_code_first_drawn`, `end_code_ends_whole_sprite` -> `indexed_end_code`; `ecd_ignored` -> `indexed_ecd`; `spd_admitted` -> `indexed_spd_fault`. |
| SPR-06 | Surface encoding pinned/documented; CRAM lookup to RGB555; profile-8 raw surface | COVERED | Gate item 1 and `docs/graphics-profile.md` pin the raw bank word. `indexed_literal_pixel` reads the pre-trigger surface (`0x0001`, `0x0011`, `0x0101`) and the published CRAM RGB555. `indexed_cram_live` proves live per-unit CRAM; `raster_sample_split` proves tile-latched vs bitmap-live; `tile_marker_leak` proves the marker is internal and masked; `profile7_preserved_frame` proves profiles 1-7 keep RGB555. | `marker_mask_removed`, `tile_marker_never_set` -> `tile_marker_leak`; `cram_latched_at_trigger` -> `indexed_cram_live`; `bitmap_reads_fixed_pixel` and `tile_reads_live_vram` -> `raster_sample_split`. |
| SC1 | Seven gate items cited/labelled before any oracle freezes | COVERED (documentary) | `34-GATE.md` carries run ID `gate-34-7f3a9c2b1d4e`, frozen SHA `861a82c`, seven labelled rows and the headless boundary; the research (`c9fcd60`) precedes the gate/query (`1ce8de3`). No executing assertion (R2). | File inspection; commit order. |
| SC2 | Profile 8 public enum/name/query, inherits 7, profiles 1-7 preserved | COVERED | Same evidence as SPR-01. | Same mutants as SPR-01. |
| SC3 | Profile-8 draw admits only `CMDPMOD` mode 0; other modes fault | COVERED | Same evidence as SPR-02. | Same mutants as SPR-02. |
| SC4 | 4bpp decode, transparency, end code, ECD/SPD admission/refusal | COVERED | Same evidence as SPR-04 and SPR-05. | Same mutants as SPR-04/05. |
| SC5 | `CMDCOLR` `bank*16+code`, atomic fault, documented surface | COVERED | Same evidence as SPR-03 and SPR-06. | Same mutants as SPR-03/06. |

## Adversarial mutation matrix

Each mutant was applied to a throwaway copy of `src/core.c` or `src/vdp2.c`, rebuilt,
and run against the updated `sprite_profile_contract`. The column lists the cases that
failed (the owning assertion). No mutant survived.

| # | Mutant | Property violated | Owning case(s) |
|---|--------|-------------------|----------------|
| 1 | `nibble_order_swapped` | 4bpp high-nibble-left | `indexed_literal_pixel`, `indexed_transparency`, `indexed_end_code`, `indexed_ecd` |
| 2 | `bank_shift_x16_to_x1` | `bank*16+code` | `indexed_literal_pixel` |
| 3 | `cmdcolr_cc_bits_admitted` | reserved CMDCOLR bits | `indexed_cmdcolr_fault` |
| 4 | `cmdmod_mode2_admitted` | non-mode-0 CMDPMOD | `indexed_cmdmod_fault` |
| 5 | `transparent_code_treated_opaque` | code 0 transparent | `indexed_transparency`, `indexed_ecd`, `raster_sample_split` |
| 6 | `end_code_first_occurrence` | second-occurrence end | `indexed_end_code` |
| 7 | `end_code_ends_whole_sprite` | row-local end | `indexed_end_code` |
| 8 | `ecd_ignored` | ECD=1 draws `0xF` | `indexed_ecd` |
| 9 | `spd_admitted` | SPD=1 refused | `indexed_spd_fault`, `indexed_cmdmod_fault` |
| 10 | `ewdr_guard_removed` | nonzero EWDR refused | `indexed_ewdr_fault` |
| 11 | `marker_mask_removed` | marker never published | `tile_marker_leak`, `profile7_preserved_frame`, `raster_sample_split` |
| 12 | `tile_reads_live_vram` | tile trigger-latched | `raster_sample_split`, `profile7_preserved_frame` |
| 13 | `span_times2` | `width*height/2` span | `indexed_span_fault` |
| 14 | `unaligned_source_admitted` | 0x20-aligned source | `indexed_span_fault` |
| 15 | `profile8_name_changed` | one-way name | `identity` |
| 16 | `profile8_expected_spctl_rgb` | `SPCTL=0x0000` tuple | nine cases incl. `indexed_spctl_fault` |
| 17 | `query_palette_bits_wrong` | pinned query fields | `query_contract` |
| 18 | `tile_marker_never_set` | internal marker | `tile_marker_leak`, `raster_sample_split` |
| 19 | `unmarked_tile_colour_changed` | profile-7 tile literals | `tile_marker_leak`, `profile7_preserved_frame`, `raster_sample_split` |
| 20 | `cram_latched_at_trigger` | live per-unit CRAM | `indexed_cram_live` |
| 21 | `bitmap_reads_fixed_pixel` | bitmap live sampling | `raster_sample_split` |
| 22 | `cmdmod_mode4_admitted` | mode 4 (bit 5) refused | `indexed_cmdmod_fault` |
| 23 | `cmdcolr_lowbit1_admitted` | low CMDCOLR bit refused | `indexed_cmdcolr_fault` |
| 24 | `end_code_first_drawn` | first `0xF` undrawn | `indexed_end_code` |

**Gap confirmation against the HEAD test.** The pre-edit `tests/sprite_profile_contract.c`
(HEAD `525ab59`) was run against the four gap mutants: `cmdcolr_cc_bits_admitted`,
`cmdmod_mode2_admitted`, `end_code_ends_whole_sprite` and `end_code_first_drawn` all
**survived**, proving G1-G4 were real. The live-CRAM (`cram_latched_at_trigger`) and
raster (`bitmap_reads_fixed_pixel`) mutants were already killed by the HEAD test, so
those cases were already non-vacuous.

## Gaps closed (test-only, no implementation change)

All six closed gaps are in `tests/sprite_profile_contract.c`:

1. **G1** - `indexed_cmdmod_fault` now sweeps every disallowed `CMDPMOD` bit (all colour
   modes, SPD, control and colour-calculation bits), not just modes 1 and 5.
2. **G2** - `indexed_cmdcolr_fault` now sweeps every reserved `CMDCOLR` bit (PR 15-14,
   CC 13-11, low 3-0), not just bits 15, 11 and 0.
3. **G3** - `indexed_end_code` adds an 8x2 scene proving the second `0xF` ends the row,
   not the sprite; row 1 still draws.
4. **G4** - `indexed_end_code` sets `CRAM[15]=0x7C00`, so the first end code being
   undrawn is observable; drawing it would publish blue.
5. **G5** - `indexed_literal_pixel` asserts `work.source_reads == 8` for the 8x1 sprite,
   pinning the one-charged-read-per-pixel model policy.
6. **G6** - new `indexed_spctl_fault` writes `SPCTL=0x0020` on profile 8 and asserts
   `GRAPHICS_CONFIGURATION` at `0x05d00002` with no published frame.

The TAP case count is 17 (was 16); the CTest executable count stays 58, so no headless
count literal changes.

## Recorded boundaries (not Phase 34 gaps)

- **R1 - opaque black in the published frame.** The internal marked render distinguishes
  opaque black (`0x8000`) from transparent (`0x0000`), and the leak test proves the marker
  never publishes. The published Phase-34 frame collapses both to `0x0000`; the per-pixel
  comparator that consumes the marker is Phase 35 by design. The Phase-34 claim is the
  opacity source, not a public black/transparent distinction.
- **R2 - gate record is documentary.** SC1 is verified by inspection of `34-GATE.md`
  (run ID, frozen SHA, seven labelled rows, boundary) and commit order; no automated test
  asserts it. Closing this would need a new test executable and a headless-count change,
  which is out of scope for a validation audit.
- **R3 - preservation digest scope.** The digest pins profiles 1-7 public metadata and the
  profile-7 tile / profile-6-7 raster scalars. Full behavioral preservation for profiles
  1-6 rests on the pre-existing `tile_plane_contract`, `graphics_profile_contract`,
  `profile6_contract` and `tile_profile_cram_contract` suites, all green.

## Gate evidence

- `./scripts/check.sh --headless` -> `pass`; 58 tests, 0 failed, 0 skipped;
  `build/headless/headless-evidence.json` status `pass`, `source_dirty: true` (the
  test-only edit). Headless and non-canonical; no native/AppKit test run.
- Focused re-runs: `sprite_profile_contract` 17/17 PASS; `tile_plane_contract`,
  `graphics_profile_contract`, `tile_profile_cram_contract`, `profile6_contract` and
  `process_brakes_contract.py` all pass.
- No product time, size, tick, timeout or native-set bound was raised. The only changed
  file is `tests/sprite_profile_contract.c` (+103/-15).

## Files for commit

- `tests/sprite_profile_contract.c` (modified; 17 TAP cases)
- `.planning/phases/34-research-gate-profile-8-and-4bpp-indexed-draw/34-VALIDATION.md`
  (this record)
