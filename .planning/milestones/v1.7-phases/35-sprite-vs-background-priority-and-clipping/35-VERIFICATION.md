---
phase: 35-sprite-vs-background-priority-and-clipping
verified: 2026-12-10T12:00:00Z
status: passed
score: 6/6 must-haves verified
covered_files:
  - ".planning/phases/35-sprite-vs-background-priority-and-clipping/35-01-PLAN.md"
  - ".planning/phases/35-sprite-vs-background-priority-and-clipping/35-01-SUMMARY.md"
  - ".planning/phases/35-sprite-vs-background-priority-and-clipping/35-02-PLAN.md"
  - ".planning/phases/35-sprite-vs-background-priority-and-clipping/35-02-SUMMARY.md"
  - ".planning/phases/35-sprite-vs-background-priority-and-clipping/35-03-PLAN.md"
  - ".planning/phases/35-sprite-vs-background-priority-and-clipping/35-03-SUMMARY.md"
  - "docs/api-contract.md"
  - "docs/graphics-profile.md"
  - "docs/qualification.md"
  - "src/core.c"
  - "src/vdp2.c"
  - "src/vdp2.h"
  - "tests/sprite_profile_contract.c"
covered_digest: "v4:sha256:35a2acdbeecf2669a3871bc74eacaba5c581be2d38aca23ed1a61d9099bacfab"
behavior_unverified: 0
overrides_applied: 0
re_verification:
  previous_status: passed
  previous_score: 6/6
  gaps_closed: []
  gaps_remaining: []
  regressions: []
  reason: "Re-audit on the settled HEAD after the Nyquist audit strengthened tests/sprite_profile_contract.c (32 internal cases, +1 CTest case indexed_clip_oversurface_y)."
---

# Phase 35: Sprite-vs-background priority and clipping Verification Report

**Phase Goal:** Composition compares sprite and NBG0 priority per pixel, distinguishes opaque black from transparent, and clips profile-8 coordinates instead of faulting.
**Verified:** 2026-12-10T12:00:00Z
**Status:** passed
**Re-verification:** Yes — re-audit on settled HEAD `a50305c` after the Nyquist test strengthening; the previous report had no gaps.

## Goal Achievement

### Observable Truths

| # | Truth | Status | Evidence |
|---|-------|--------|----------|
| 1 | `PRINA` admits 0-7, `PRISA` stays fixed at 2, and `PRINA=0` is transparent including an opaque-marked tile; effective NBG0 opacity is the raw marker AND `PRINA != 0`. | ✓ VERIFIED | `vdp2_configuration_admitted`/`vdp2_tile_configuration_admitted` compare the whole PRINA word `> 7` only for `is_indexed_profile` and keep `PRINA==0x0001` for profile 7 (`src/core.c:411-416`, `:452-456`); `graphics_composition_admitted` refuses reserved PRINA before the `bg==0` early return (`src/core.c:1384-1388`) and requires `0xf0==2` (`src/core.c:1383`). The compositor's NBG0 fallback requires `nbg0_raw_opaque && nbg0_priority != 0` (`src/core.c:1636`). `indexed_priority_admission_sweep`, `indexed_priority_bitmap_admission`, `indexed_priority_prisa_fault`, `indexed_priority_reserved_prina_fault`, `indexed_sprites_only_reserved_prina_fault`, `indexed_priority_midcomposition_prina` and the PRINA=0 literal row all pass (TAP ok 21-27). |
| 2 | Priority is per pixel: larger wins, equal gives the sprite the tie, transparent falls through, opaque black is distinguishable from transparent. | ✓ VERIFIED | Pure comparator `vs_vdp2_priority_sprite_wins` (`src/vdp2.c:119-135`, declared `src/vdp2.h:69-76`) returns `sprite_field >= nbg0_field` for two visible layers, treats zero priority as transparent, and is called once per composition pixel (`src/core.c:1623-1624`). `priority_helper_truth_table` (TAP ok 17) exercises every branch including the falsifiable both-zero control; `indexed_priority_sprite_above` and `indexed_priority_transparent_fallthrough` prove sprite-over-tile and fall-through end-to-end with bit-15 clear. |
| 3 | Literal `PRINA=0/1/2/3` frames pin transparent/above/tie/below at identical coordinates, including an opaque-black case. | ✓ VERIFIED | `run_indexed_priority_literal` builds one scene and changes only PRINA; `check_indexed_priority_literals` asserts `0x7C00,0x0000,0x7C00,0x7C00` (0), `0x7C00,0x001F,0x7C00,0x7C00` (1), same (2 tie) and `0x0000,0x001F,0x7C00,0x03E0` (3), with bit 15 clear in every word (`tests/sprite_profile_contract.c:1265-1312`). The PRINA=3 row is the opaque-black case (CRAM[1]=0x0000 at x=0 wins) versus the transparent tile at x=2 falling through to the sprite. TAP ok 26. |
| 4 | Profile 8 clips 0..511 x 0..255 with no out-of-bounds writes; profiles 1-7 keep the typed fault; raw-surface wrap sentinels stay clear. | ✓ VERIFIED | `indexed_surface_index` casts CMDXA/CMDYA to `int16_t`, rejects `x<0||x>511||y<0||y>255`, and returns the in-surface word index (`src/core.c:1536-1545`). The WRITE guard skips out-of-surface pixels before the per-step charge (`src/core.c:1567-1573`); the store consumes the bounds result (`src/core.c:1737-1745`); the FETCH rectangle fault is `!indexed` only (`src/core.c:1681-1687`). `indexed_clip_negative` (8 reads/4 writes, row-127/128 sentinels clear), `indexed_clip_oversurface` (row-1 sentinels clear), `indexed_clip_vertical` (row 1 stored at row 0; fully clipped 8 reads/0 writes, black frame), `indexed_clip_oversurface_y` (16 reads/8 writes, source row 1 at y=256 clipped) and `profile7_clip_fault_preserved` (`GRAPHICS_RANGE` at `0x05c00000`, no frame) all pass (TAP ok 28-32). Drawing surface is `uint8_t[0x40000]`; max index `131071*2+2 == 0x40000`, in-bounds. |
| 5 | The public mask reports priority and clipping available; docs carry the Phase 35 contract; the stale `clipping remains unavailable` phrase is gone. | ✓ VERIFIED | `vs_vdp1_sprite_profile_get` mask (`src/core.c:1008-1012`) omits `VS_VDP1_SPRITE_UNAVAILABLE_CLIPPING` (0x0008) and `..._PRIORITY_COMPARATOR` (0x0010); `check_query_contract` asserts the exact reduced mask (TAP ok 1). `docs/graphics-profile.md` has "Profile-8 per-pixel priority" (line 322) and "Profile-8 clipping" (line 366); `docs/api-contract.md` states comparator and clipping available; `docs/qualification.md` records the Phase 35 delta (line 2483). `grep -rn "clipping remains unavailable" docs/` returns nothing. |
| 6 | No product bound raised, no native/AppKit or dependency, profiles 1-7 preserved, 58-test count, preservation digest `0x13d34bad`. | ✓ VERIFIED | `git diff --stat 72e49da..HEAD` changes only `src/core.c`, `src/vdp2.c`, `src/vdp2.h`, `tests/sprite_profile_contract.c`, three docs and planning artifacts; no `CMakeLists.txt`, `include/`, `scripts/` or dependency change. `check_preservation_digest` asserts `0x13d34bad` (TAP ok 3) and is stable across two calls. Headless evidence records 58 tests, 0 failed, 0 skipped; `--native` was not run. |

**Score:** 6/6 truths verified (0 present, behavior-unverified)

### Deferred Items

None. The one recorded deferred item (`process_brakes_contract` STATE length) is resolved: `process_brakes_contract` passes in the 58-test selection.

### Advisory (New Scope, Unevidenced)

None. Re-verification ran and produced no new-scope findings.

### Required Artifacts

| Artifact | Expected | Status | Details |
|----------|----------|--------|---------|
| `src/vdp2.c` | Pure per-pixel comparator | ✓ VERIFIED | `vs_vdp2_priority_sprite_wins` at line 119; substantive truth-table implementation; wired. |
| `src/vdp2.h` | Comparator declaration and rule comment | ✓ VERIFIED | Lines 69-76; external linkage used by `src/core.c`. |
| `src/core.c` | Per-pixel composition, PRINA admission, signed clipping | ✓ VERIFIED | Comparator call per pixel (1623), admission (411-416, 452-456, 1384-1388), latched PRINA (1472), `indexed_surface_index` (1536), shared `finish_sprite_pixel` (1548), non-indexed fault guard (1681), bounds-consuming store (1737). |
| `tests/sprite_profile_contract.c` | Comparator, literal, admission, clipping and fault-preservation cases | ✓ VERIFIED | 32 registered TAP cases; all new cases present and passing. |
| `docs/graphics-profile.md` | Profile-8 priority and clipping contract | ✓ VERIFIED | Sections at lines 322-386, including the four-row literal table and profiles 1-7 preservation. |
| `docs/api-contract.md` | Query row with comparator and clipping available | ✓ VERIFIED | Row at line 32; stale pre-clipping wording removed. |
| `docs/qualification.md` | Phase 35 delta, count, bounds, unobserved boundary | ✓ VERIFIED | Section at line 2483; 58-test count, no raised bound, unobserved boundary stated. |

### Key Link Verification

| From | To | Via | Status | Details |
|------|----|-----|--------|---------|
| `src/core.c` compositor | `src/vdp2.c` comparator | `vs_vdp2_priority_sprite_wins` called per pixel with PRISA/PRINA and raw opacity | ✓ WIRED | Call at `src/core.c:1639`; function defined `src/vdp2.c:119`. |
| `src/core.c` | `tile_background_word` | bit-15 marker supplies NBG0 raw opacity and is masked on publication | ✓ WIRED | `src/core.c:1531`, `:1629-1631`, `:1641`. |
| `src/core.c` | `indexed_surface_index` | WRITE guard and store path share the in-surface index | ✓ WIRED | Guard `:1567-1573`; store `:1737-1745`. |
| `src/core.c` | `finish_sprite_pixel` | Stored and skipped pixels advance identically | ✓ WIRED | Called from the guard (`:1570`) and the shared tail (`:1751`). |
| `src/core.c` | `graphics_prina` latch | PRINA latched at the FBCR=3 trigger; compositor reads the latched field | ✓ WIRED | Latch `:1472`; read `:1620`; reset `:522`. |
| `tests/sprite_profile_contract.c` | public API | Cases drive `vs_instance_advance`, `vs_instance_read_memory`, `vs_instance_copy_video_frame` | ✓ WIRED | All integration cases use the public boundary; no private state writes. |

### Data-Flow Trace (Level 4)

| Artifact | Data Variable | Source | Produces Real Data | Status |
|----------|---------------|--------|--------------------|--------|
| profile-8 compositor | `sprite` | raw drawing surface read at the pixel offset | Yes — real raw bank word, proven by pre-trigger read `0x0011` | ✓ FLOWING |
| profile-8 compositor | `nbg0_word` | `tile_background_word` from the marked tile frame, or VDP2 VRAM bitmap | Yes — live tile/bitmap word; opaque black `0x0000` from CRAM[1] proven | ✓ FLOWING |
| profile-8 compositor | `color` | live CRAM decode `CRAM[palette*16+code]` or masked NBG0 word | Yes — distinct CRAM colours (red/green/blue/opaque-black) appear in the published frame | ✓ FLOWING |
| profile-8 write | `index` | `indexed_surface_index` from signed CMDXA/CMDYA | Yes — bounded `0..131071`; wrap sentinels prove no wrap | ✓ FLOWING |

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
|----------|---------|--------|--------|
| Headless gate (58 tests) | `./scripts/check.sh --headless` | exit 0, `pass`, mode headless, 58 tests selected, 0 failed, 0 skipped; record `build/headless/headless-evidence.json` (non-canonical) | ✓ PASS |
| Profile-8 contract cases | `cmake --build build/headless --target sprite_profile_contract && build/headless/sprite_profile_contract` | `1..32`, 32/32 ok, `sprite_profile_contract: PASS` | ✓ PASS |
| Focused sanitizer contract | `build/headless-sanitize/sprite_profile_contract` (built 05:57, after the 05:56 test edit) | 32/32 ok, `sprite_profile_contract: PASS` under ASan/UBSan | ✓ PASS |
| Test selection contents | `build/headless/headless-evidence.json` | `sprite_profile_contract`, `tile_plane_contract`, `graphics_profile_contract`, `process_brakes_contract` all included; 58 total | ✓ PASS |

### Probe Execution

No probe scripts are declared by the Phase 35 plans or summaries and this is not a migration/tooling phase; no `scripts/*/tests/probe-*.sh` is part of the phase contract. Step 7c: not applicable.

### Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
|-------------|-------------|-------------|--------|----------|
| PRI-01 | 35-02 | `PRINA` 0-7, `PRISA=2`, 0 transparent | ✓ SATISFIED | Admission sweep, bitmap admission, PRISA/reserved-PRINA and sprites-only reserved-PRINA fault cases pass; mask exposes priority_min/max/transparent. |
| PRI-02 | 35-01 | Per-pixel priority, larger wins, sprite tie, transparent fall-through, opaque black distinct | ✓ SATISFIED | Comparator truth table plus `indexed_priority_sprite_above`, `indexed_priority_transparent_fallthrough` and the literal matrix. |
| PRI-03 | 35-02 | Literal `PRINA=0/1/2/3` frames including opaque black | ✓ SATISFIED | `indexed_priority_literals` passes with the exact four-row matrix at fixed coordinates. |
| PRI-04 | 35-03 | Profile-8 clipping to 0..511/0..255; profiles 1-7 fault | ✓ SATISFIED | `indexed_clip_negative/oversurface/vertical/oversurface_y` and `profile7_clip_fault_preserved` pass; `graphics_profile_contract#malformed_commands` still passes. |

**ROADMAP Success Criteria:** SC1 → truth 1; SC2 → truth 2; SC3 → truth 3; SC4 → truth 4. All four are verified.

### Test Quality Audit

| Test File | Linked Req | Active | Skipped | Circular | Assertion Level | Verdict |
|-----------|-----------|--------|---------|----------|-----------------|---------|
| `tests/sprite_profile_contract.c` | PRI-01..04 | 32 | 0 | No | Behavioral (end-to-end frames, read/write counts, raw-surface sentinels, fault addresses) | SUFFICIENT |

**Disabled tests on requirements:** 0. **Circular patterns detected:** 0 (expected values are hand-written literal CRAM/bank words and counts; no capture-from-system generator). **Insufficient assertions:** 0.

### Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
|------|------|---------|----------|--------|
| — | — | No `TBD`/`FIXME`/`XXX`/`TODO`/`HACK`/placeholder markers in changed source, tests or docs | — | None |
| — | — | No stub returns or hardcoded empty data in the changed paths; all compositor values flow from real sources | — | None |

### Human Verification Required

N/A — infrastructure/foundation-style graphics-core phase with no user-facing UI, CLI output or real-time behavior in the phase contract. Every Phase 35 truth is exercised by a passing headless integration test through the public API. No truth is behavior-unverified (`behavior_unverified: 0`).

### Gaps Summary

No gaps. The phase goal is achieved in the codebase: the per-pixel comparator is wired into profile-8 composition, `PRINA` admits 0-7 with `PRISA` fixed at 2, opaque black is distinguished from transparent via the internal bit-15 marker, the four literal priority frames are pinned at identical coordinates, and profile-8 signed coordinates clip to the 512x256 drawing surface with truthful read/write accounting while profiles 1-7 keep their typed fault and the `0x13d34bad` preservation digest.

## Deviations and Residual Risks

- **PRISA is read live, not latched** (`src/core.c:1619`) while PRINA is latched (`:1472`). A mid-composition PRISA store that passes the `0x7777` mask (e.g. 3 or 7) changes the remaining pixels' sprite priority without revalidation. Recorded in `35-SECURITY.md` as residual risk 1 (medium, below `block_on: high`); it is a fidelity/model-policy asymmetry, not a host-boundary or memory-safety issue. Recommended fix (not required for this phase): latch PRISA at the trigger for symmetry.
- **`TVMD=0000` early return** (`src/core.c:1380`) skips PRINA/PRISA validation and publishes a documented black frame. This is intentional, consistent with the `TVMD=0000` rule in `docs/graphics-profile.md:443`; the reserved-PRINA "publishes no frame" wording is scoped to the display-on case (IN-02). Non-blocking.
- **`y > 255` upper bound now directly exercised** by the added `indexed_clip_oversurface_y` case (16 reads / 8 writes, source row 1 at y=256 clipped). The earlier residual risk is closed.
- **Nyquist coverage:** `35-VALIDATION.md` records 4/4 requirements and 4/4 ROADMAP success criteria covered, 15/17 single-line mutants killed, with two justified survivors (the NBG0 field-0 guard is logically dead relative to observable behavior, and the profile-8 bit-15 invariant requires two simultaneous mask failures). Neither leaves a requirement unobserved; both are defense in depth, not coverage holes.
- **Sanitizer gate:** the focused `sprite_profile_contract` was independently re-run here (32/32 under ASan/UBSan). The full `--headless --sanitize` 58-test gate is recorded in `35-03-SUMMARY.md` and `docs/qualification.md` and was not re-run in this pass.
- **Unobserved boundary (unchanged).** Native/AppKit behavior, Saturn hardware timing/scanout, the physical CRAM read point, hardware clipping registers, and retail/firmware boot remain unobservable in headless evidence. The gate record is headless and non-canonical.

---

_Verified: 2026-12-10T12:00:00Z_
_Verifier: Claude (gsd-verifier)_
