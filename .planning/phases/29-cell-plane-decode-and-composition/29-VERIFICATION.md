---
phase: 29-cell-plane-decode-and-composition
verified: 2026-12-09T21:24:00Z
status: passed
score: 11/11 must-haves verified
behavior_unverified: 0
overrides_applied: 0
re_verification: false
covered_files:
  - .planning/phases/29-cell-plane-decode-and-composition/29-01-PLAN.md
  - .planning/phases/29-cell-plane-decode-and-composition/29-01-SUMMARY.md
  - .planning/phases/29-cell-plane-decode-and-composition/29-02-PLAN.md
  - .planning/phases/29-cell-plane-decode-and-composition/29-02-SUMMARY.md
  - CMakeLists.txt
  - README.md
  - docs/qualification.md
  - docs/tile-profile.md
  - scripts/check.py
  - src/core.c
  - src/vdp2.c
  - src/vdp2.h
  - tests/qualification_evidence_contract.py
  - tests/tile_plane_contract.c
  - tests/tile_profile_cram_contract.c
covered_digest: "v4:sha256:41ee679e70afa65e20097c772bcfff87ec89cb88f976ed85b178ca79f15ec93c"
---

# Phase 29: Cell plane decode and composition Verification Report

**Phase Goal:** Profile 7 renders a 16-colour cell-mode NBG0 plane beneath existing sprites at the pinned priority tuple, with atomic publication and last-good retention.
**Verified:** 2026-12-09T21:24:00Z
**Status:** passed
**Re-verification:** No — initial verification

## Goal Achievement

### Observable Truths

| # | Truth | Status | Evidence |
|---|-------|--------|----------|
| 1 | CHCTLA `0x0000` admits the pinned tile tuple, `0x0032` keeps the inherited bitmap tuple, any other active value faults `GRAPHICS_CONFIGURATION` before publication, and profiles 1-6 still refuse the five new offsets | ✓ VERIFIED | `src/core.c:1215-1238` dispatches on CHCTLA and returns 0 for anything else; `src/core.c:1071-1077` gates the five offsets on `is_tile_profile`. `tile_plane_contract` cases `literal_pixel`, `bitmap_path`, `chctla_refusals`, `profiles_refuse_tile_offsets` pass |
| 2 | Only the pinned tuple is admitted; an off-pinned value commits at the register (mask `0xffff`) but the composition trigger refuses and retains the last good frame, so atomicity lives at publication | ✓ VERIFIED | `vdp2_tile_configuration_admitted` checks every pinned value (`src/core.c:400-432`); the trigger refuses before flipping (`src/core.c:1295-1325`). `tuple_refusals` reads back the stored offset and asserts frame A is byte-identical; `atomic_last_good` repeats for CHCTLA/PNCN0 |
| 3 | A 4bpp cell decodes as 32 bytes / 16 words, row-major, high nibble leftmost; character n reads at `n * 0x20`; the one-word PNT supplies palette, H/V flip and character with the PNCN0 supplement | ✓ VERIFIED | `vs_vdp2_cell_nibble` (`src/vdp2.c:125-130`), `vs_vdp2_pnt_decode` (`132-141`); `cell_decode`, `pnt_decode`, `character_base` assert hand-computed literals including dot (0,0)/dot (3,0), row 1 at +04H and `0x102 * 0x20` |
| 4 | One literal pixel renders end to end through the public frame with the plane otherwise transparent | ✓ VERIFIED | `check_literal_pixel` drives the guest tuple/CRAM/VRAM/PNT and VDP1 composition and asserts pixel (1,0) equals `cram[1] & 0x7fff` and the surrounding dots are 0 |
| 5 | The register mask/readable extension is profile-7 gated, `src/vdp2.c` adds no allocation or POSIX use, and the headless gate counts 48 | ✓ VERIFIED | Mask gate `src/core.c:1071-1077`; `src/vdp2.c` includes only `<string.h>` and uses no `malloc`/POSIX; `scripts/check.py:38,63` list `tile_plane_contract` in REQUIRED+HEADLESS; `tests/qualification_evidence_contract.py:856` asserts `len(HEADLESS) == 48`; `README.md:23` says "runs the 48 tests". `./scripts/check.sh --headless` exits 0 |
| 6 | The one-word PNT form drives the pinned palette, H/V flip and character fields; a non-`0x8000` PNCN0 form fails admission; flips render the cell mirrored | ✓ VERIFIED | `render_flip` proves `7-x`/`7-y` mirroring against literal CRAM colours; `tuple_refusals` stores PNCN0 `0x0000` and the trigger faults `GRAPHICS_CONFIGURATION`; PNT fields are asserted in `pnt_decode` |
| 7 | Integer SCX/SCY over the 512x512 plane with modulo wrap produces the literal scrolled pixels and never reads outside the plane | ✓ VERIFIED | `vs_vdp2_tile_render` uses `(scx+x) & 511` / `(scy+y) & 511` (`src/vdp2.c:149-150`); `render_scroll` asserts one-dot (SCX 129 and plane-origin 1), one-cell (136/8) and 511 wrap literals |
| 8 | The tile plane composes beneath sprites at PRINA=1/PRISA=2; TVMD=0 is black and BGON bit 0 clear is transparent | ✓ VERIFIED | Composition gate `src/core.c:1221-1236`; per-pixel sprite-over-tile selection `src/core.c:1378-1381`. `composition_tvmd_black`, `composition_bgon_transparent`, `composition_sprite_over_tile`, `priority_refusals` pass |
| 9 | Publication is atomic: an unsupported tuple faults and retains frame A; an out-of-range character returns `GRAPHICS_RANGE` at the seam; the back buffer flips only after 71680 pixels | ✓ VERIFIED | `atomic_last_good` (byte-identical frame A after CHCTLA/PNCN0 mutation), `render_out_of_range` (seam call with a 0x30-byte buffer), `publication_atomic` (NOT_READY at 71679, OK after flip) |
| 10 | The docs record the admitted tuple and render-implemented status (with the seam-only out-of-range qualifier), plus the 47 -> 48 delta | ✓ VERIFIED | `docs/tile-profile.md:119-142` records the admitted tuple, PLSZ `0x0000`-only and the seam-only `GRAPHICS_RANGE`; no "Deferred to the next phase" render items remain; `docs/qualification.md:2196-2216` records the Phase 29 delta and 48-entry/47 -> 48 count |
| 11 | The deliberate public-contract update lands: profile-7 mask is HARDWARE_TIMING only, the Phase 28 literal and machine string match, `hardware_timing_qualified` stays 0 | ✓ VERIFIED | `src/core.c:875` mask, `src/core.c:620-623` machine string; `tests/tile_profile_cram_contract.c:161` asserts HARDWARE_TIMING only; `hardware_timing_qualified = 0` at `src/core.c:876`. Phase 28 test passes |

**Score:** 11/11 truths verified (0 present, behavior-unverified)

### Required Artifacts

| Artifact | Expected | Status | Details |
|----------|----------|--------|---------|
| `src/vdp2.h` | Declarations for cell nibble, PNT decode, tile render | ✓ VERIFIED | Lines 63, 69, 82; substantive and used |
| `src/vdp2.c` | Pure 4bpp accessor, PNT decode, 320x224 render loop; integer-only, no allocation | ✓ VERIFIED | Lines 119-177; bounds-checked; only `<string.h>` included |
| `src/core.c` | Offset mask/readable extension, tile admission, CHCTLA dispatch, back-buffer pre-render, composition source | ✓ VERIFIED | `400-432`, `1071-1097`, `1215-1238`, `1299-1325`, `1378-1381` |
| `tests/tile_plane_contract.c` | 18-case public + private-seam contract | ✓ VERIFIED | 975 lines, 18 TAP cases, all pass in both build trees |
| `CMakeLists.txt` | Executable/test, no UNIX/TARGET guard | ✓ VERIFIED | Lines 786-792, adjacent to the Phase 28 registration and above the final sanitizer block |
| `scripts/check.py` | REQUIRED + HEADLESS membership | ✓ VERIFIED | Lines 38 and 63 |
| `tests/qualification_evidence_contract.py` | `len(HEADLESS)` 47 -> 48 | ✓ VERIFIED | Line 856 |
| `README.md` | "runs the 48 tests" | ✓ VERIFIED | Line 23 |
| `tests/tile_profile_cram_contract.c` | Expected mask updated to HARDWARE_TIMING only | ✓ VERIFIED | Line 161 |
| `docs/tile-profile.md` | Admitted tuple, render implemented, PLSZ closure | ✓ VERIFIED | Lines 119-142 |
| `docs/qualification.md` | Phase 29 delta, count 47 -> 48 | ✓ VERIFIED | Lines 2196-2216 |

### Key Link Verification

The automated `verification.key-links` verb returned "Target not referenced in source" for all links because it searches for the literal target *path string*, which no source file contains. Each link was verified manually and is **WIRED**:

| From | To | Via | Status | Details |
|------|----|-----|--------|---------|
| `tests/tile_plane_contract.c` | `src/vdp2.c` | `vs_vdp2_cell_nibble` / `vs_vdp2_pnt_decode` / `vs_vdp2_tile_render` | ✓ WIRED | Includes `../src/vdp2.h` (line 8) and calls all three (lines 456-684) |
| `src/core.c` | `src/vdp2.c` | `#include "vdp2.h"` then `vs_vdp2_tile_render` after COMPOSING entry | ✓ WIRED | Call at `src/core.c:1315-1319` writes `graphics_frames[published ^ 1]` |
| `src/vdp2.c` | `include/virtuasaturn/core.h` | `vs_guest_fault_kind` return for out-of-range fetch | ✓ WIRED | Returns `VS_GUEST_FAULT_GRAPHICS_RANGE` at `src/vdp2.c:158,164` |
| `tests/tile_plane_contract.c` | `src/core.c` | `vs_instance_copy_video_frame` after a refused frame | ✓ WIRED | `atomic_last_good`/`publication_atomic`/`priority_refusals` use the public copy API |
| `tests/tile_plane_contract.c` | `src/vdp2.c` | tiny `vram_capacity` and scx/scy/flip inputs | ✓ WIRED | `render_out_of_range`, `render_flip`, `render_scroll` |

### Data-Flow Trace (Level 4)

| Artifact | Data Variable | Source | Produces Real Data | Status |
|----------|---------------|--------|--------------------|--------|
| Published tile frame | `graphics_frames[graphics_published]` | guest-written CRAM/VRAM, decoded by `vs_vdp2_tile_render`, composed with the sprite surface | Yes | ✓ FLOWING |

The literal-pixel test observes a non-zero predicted CRAM colour at (1,0) and zeros elsewhere, so the chain is not a static fallback.

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
|----------|---------|--------|--------|
| Tile contract builds and passes (headless) | `cmake --build build/headless --target tile_plane_contract && ctest --test-dir build/headless -R '^(tile_plane_contract\|tile_profile_cram_contract)$'` | 2/2 passed (0.14 s) | ✓ PASS |
| Tile contract passes under ASan/UBSan | same ctest in `build/headless-sanitize` | 2/2 passed (0.66 s) | ✓ PASS |
| Full headless gate | `./scripts/check.sh --headless` | exit 0; all 48 selected tests pass | ✓ PASS |
| Headless count invariant | `tests/qualification_evidence_contract.py` line 856 | asserts 48 | ✓ PASS |

### Probe Execution

No phase-declared or conventional `scripts/*/tests/probe-*.sh` probes exist for this phase. SKIPPED (none declared).

### Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
|-------------|-------------|-------------|--------|----------|
| TILE-01 | 29-01 | Only the CHCTLA cell/16-colour/1x1 value is admitted; other active values fault before publication | ✓ SATISFIED | CHCTLA dispatch + `chctla_refusals` |
| TILE-02 | 29-01 | Only the pinned PLSZ/MPOFN/MPABN0/PNCN0/CRAOFA values are admitted; unsupported values refused atomically | ✓ SATISFIED | `vdp2_tile_configuration_admitted` + `tuple_refusals` |
| TILE-03 | 29-01 | 4bpp cell decodes 32 bytes/16 words, high nibble leftmost, character n at `n * 0x20` | ✓ SATISFIED | `cell_decode` + `character_base` |
| TILE-04 | 29-02 | Phase 28-pinned PNT form with pinned palette/flip/character; inconsistent form fails its contract | ✓ SATISFIED | `pnt_decode`, `render_flip`, PNCN0 admission refusal |
| TILE-05 | 29-02 | Integer SCX/SCY and 1x1 wrap produce literal scrolled pixels | ✓ SATISFIED | `render_scroll` |
| COMP-01 | 29-02 | Plane composes beneath sprites at PRINA=1/PRISA=2; TVMD=0 black; BGON bit 0 clear transparent | ✓ SATISFIED | `composition_*` and `priority_refusals` |
| COMP-02 | 29-02 | Publication is atomic; unsupported tuple or out-of-range access retains the last good frame with a typed fault | ✓ SATISFIED | `atomic_last_good`, `render_out_of_range` (seam-only, as the admitted 10-bit character field cannot exceed the modelled VRAM), `publication_atomic` |

No orphaned requirements: all seven IDs appear in the plans' `requirements` frontmatter and in REQUIREMENTS.md mapped to Phase 29.

### Anti-Patterns Found

None. No `TBD`/`FIXME`/`XXX`/`TODO`/`HACK`/`PLACEHOLDER` markers in any phase-modified file; no empty or stubbed implementation; no unreferenced debt markers.

### Environmental Caveat — sanitizer gate

`./scripts/check.sh --headless --sanitize` exits 1 on this host, but the only failing test is the pre-existing `original_graphics_game_contract` (Phase 13, byte-identical to its pre-Phase-29 state): it recorded `status: unknown`, `failed: true`, `elapsed_seconds: 10.1284` against its 10 s limit under a host load average of ~10-19. Every Phase 29 test passes under the sanitizer tree (`tile_plane_contract` 0.75 s, `tile_profile_cram_contract` 0.10 s), and the headless gate is fully green. This is recorded as an **environmental, load-sensitive flake, not a Phase 29 regression**; re-running the full sanitizer gate on an idle host is recommended but is not a Phase 29 acceptance condition.

### Gaps Summary

No gaps. The phase goal is observably achieved: the profile-7 tile tuple is admitted and refused atomically, the pure 4bpp/PNT decode and 320x224 render are wired into composition, the plane composes beneath sprites at the pinned tuple, and publication/last-good retention is proven. Evidence is headless and non-canonical; native/AppKit behavior and Saturn hardware timing are **not** claimed (hardware timing remains unqualified, `hardware_timing_qualified = 0`).

---

_Verified: 2026-12-09T21:24:00Z_
_Verifier: Claude (gsd-verifier)_
