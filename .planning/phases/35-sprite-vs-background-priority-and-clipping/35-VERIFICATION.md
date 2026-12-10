---
phase: 35-sprite-vs-background-priority-and-clipping
verified: 2026-12-10T10:29:48Z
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
covered_digest: "v4:sha256:a99d6553751a0179ee240a410d7ad5960044731432ac69849c8824aeb14bef02"
behavior_unverified: 0
overrides_applied: 0
---

# Phase 35: Sprite-vs-background priority and clipping Verification Report

**Phase Goal:** Composition compares sprite and NBG0 priority per pixel, distinguishes opaque black from transparent, and clips profile-8 coordinates instead of faulting.
**Verified:** 2026-12-10T10:29:48Z
**Status:** passed
**Re-verification:** No — initial verification (no prior VERIFICATION.md existed)

## Goal Achievement

### Observable Truths

| # | Truth | Status | Evidence |
|---|-------|--------|----------|
| 1 | `PRINA` admits 0-7, `PRISA` stays fixed at 2, and `PRINA=0` is transparent including an opaque-marked tile; effective NBG0 opacity is raw marker AND `PRINA != 0`. | ✓ VERIFIED | `src/core.c:393-407` and `:450-458` branch on `is_indexed_profile` before the PRINA equality; whole word `> 7` is refused; profile 7 keeps `== 0x0001`. `graphics_composition_admitted` still requires `0xf0 == 2` (`src/core.c:1376-1381`). Comparator applies zero-priority transparency (`src/vdp2.c:119-135`); fallback requires `nbg0_raw_opaque && nbg0_priority != 0` (`src/core.c:1629`). Cases `indexed_priority_admission_sweep`, `indexed_priority_bitmap_admission`, `indexed_priority_prisa_fault`, `indexed_priority_reserved_prina_fault` and the PRINA=0 literal row pass. |
| 2 | Priority is per pixel: larger wins, equal gives the sprite the tie, transparent falls through, opaque black is distinguishable from transparent. | ✓ VERIFIED | Pure comparator `vs_vdp2_priority_sprite_wins` (`src/vdp2.c:119-135`, declared `src/vdp2.h:69-76`) returns `sprite_field >= nbg0_field` for two visible layers and handles transparent/zero priority. It is called once per composition pixel inside `graphics_step` (`src/core.c:1623-1624`). `priority_helper_truth_table` exercises every branch (2 vs 1/2/3/4/7, transparent sprite, transparent NBG0, sprite 0, NBG0 0, both transparent). |
| 3 | Literal `PRINA=0/1/2/3` frames pin transparent/above/tie/below at identical coordinates, including an opaque-black case. | ✓ VERIFIED | `run_indexed_priority_literal` builds one scene and changes only PRINA; `check_indexed_priority_literals` asserts `0x7C00,0x0000,0x7C00,0x7C00` (0), `0x7C00,0x001F,0x7C00,0x7C00` (1), same (2 tie), and `0x0000,0x001F,0x7C00,0x03E0` (3), with bit 15 clear in every word. The PRINA=3 row is the opaque-black case (x=0 blocked) versus the transparent tile at x=2 falling through to the sprite. Case `indexed_priority_literals` passes (ok 25). |
| 4 | Profile 8 clips 0..511 x 0..255 with no out-of-bounds writes; profiles 1-7 keep the typed fault; raw-surface wrap sentinels stay clear. | ✓ VERIFIED | `indexed_surface_index` (`src/core.c:1536-1545`) casts CMDXA/CMDYA to `int16_t`, rejects `x<0||x>511||y<0||y>255`, and returns the in-surface word index. The WRITE guard skips out-of-surface pixels before the per-step charge (`src/core.c:1567-1573`); the FETCH rectangle fault is now `!indexed` only (`src/core.c:1681-1687`). Cases `indexed_clip_negative` (8 reads/4 writes, row-127/128 sentinels clear), `indexed_clip_oversurface` (row-1 sentinels clear), `indexed_clip_vertical` (row 1 stored at row 0; fully clipped 8 reads/0 writes, black frame) and `profile7_clip_fault_preserved` (`GRAPHICS_RANGE` at `0x05c00000`, no frame) all pass. `graphics_profile_contract#malformed_commands` still passes in the 58-test selection. |
| 5 | The public mask reports priority and clipping available; docs carry the Phase 35 contract; the stale `clipping remains unavailable` phrase is gone. | ✓ VERIFIED | `vs_vdp1_sprite_profile_get` mask (`src/core.c:1008-1012`) no longer includes `VS_VDP1_SPRITE_UNAVAILABLE_CLIPPING` (0x0008) or `..._PRIORITY_COMPARATOR` (0x0010); `check_query_contract` asserts the exact reduced mask. `docs/graphics-profile.md` has "Profile-8 per-pixel priority" and "Profile-8 clipping"; `docs/api-contract.md` states comparator and clipping are available; `docs/qualification.md` records the Phase 35 delta. Repo-wide grep finds the stale phrase only in planning history, not in `docs/`. |
| 6 | No product bound raised, no native/AppKit or dependency, profiles 1-7 preserved, 58-test count, preservation digest `0x13d34bad`. | ✓ VERIFIED | `git diff --stat 72e49da..HEAD` changes only `src/core.c`, `src/vdp2.c`, `src/vdp2.h`, `tests/sprite_profile_contract.c`, three docs, and planning artifacts; no `CMakeLists.txt`, `include/`, `scripts/`, dependency or bound change. `check_preservation_digest` asserts `0x13d34bad` and passes. Headless selection is exactly 58 tests, all pass. `--native` was not run. |

**Score:** 6/6 truths verified (0 present, behavior-unverified)

### Deferred Items

None. The one recorded deferred item (`process_brakes_contract` STATE length) is resolved: `.planning/STATE.md` is now 79 lines and `process_brakes_contract` passes in the 58-test selection.

### Required Artifacts

| Artifact | Expected | Status | Details |
|----------|----------|--------|---------|
| `src/vdp2.c` | Pure per-pixel comparator | ✓ VERIFIED | `vs_vdp2_priority_sprite_wins` at line 119; substantive truth-table implementation. |
| `src/vdp2.h` | Comparator declaration and rule comment | ✓ VERIFIED | Lines 69-76; external linkage used by `src/core.c`. |
| `src/core.c` | Per-pixel composition, PRINA admission, signed clipping | ✓ VERIFIED | Comparator call per pixel (1623), admission (393-407, 450-458), `indexed_surface_index` (1536), shared `finish_sprite_pixel` (1548), non-indexed fault guard (1681). |
| `tests/sprite_profile_contract.c` | Comparator, literal, admission, clipping and fault-preservation cases | ✓ VERIFIED | 29 registered cases; all new cases present in the TAP table and passing. |
| `docs/graphics-profile.md` | Profile-8 priority and clipping contract | ✓ VERIFIED | Sections at lines 322-371, including the four-row literal table and profiles 1-7 preservation. |
| `docs/api-contract.md` | Query row with comparator and clipping available | ✓ VERIFIED | Row at line 32; stale pre-clipping wording removed. |
| `docs/qualification.md` | Phase 35 delta, count, bounds, unobserved boundary | ✓ VERIFIED | Section at line 2483; 58-test count, no raised bound, unobserved boundary stated. |

### Key Link Verification

| From | To | Via | Status | Details |
|------|----|-----|--------|---------|
| `src/core.c` compositor | `src/vdp2.c` comparator | `vs_vdp2_priority_sprite_wins` called per pixel with PRISA/PRINA and raw opacity | ✓ WIRED | Call at `src/core.c:1623`; function defined `src/vdp2.c:119`. |
| `src/core.c` | `tile_background_word` | bit-15 marker supplies NBG0 raw opacity and is masked on publication | ✓ WIRED | `src/core.c:1527-1531`, `:1611-1614`, `:1629`. |
| `src/core.c` | `indexed_surface_index` | WRITE guard and store path share the in-surface index | ✓ WIRED | Guard `:1567-1573`; store `:1726-1731`. |
| `src/core.c` | `finish_sprite_pixel` | Stored and skipped pixels advance identically | ✓ WIRED | Called from the guard (`:1570`) and the shared tail (`:1734`). |
| `tests/sprite_profile_contract.c` | public API | Cases drive `vs_instance_advance`, `vs_instance_read_memory`, `vs_instance_copy_video_frame` | ✓ WIRED | All integration cases use the public boundary; no private state writes. |

### Data-Flow Trace (Level 4)

| Artifact | Data Variable | Source | Produces Real Data | Status |
|----------|---------------|--------|--------------------|--------|
| profile-8 compositor | `sprite` | raw drawing surface read at the pixel offset | Yes — real raw bank word, proven by pre-trigger read `0x0011` | ✓ FLOWING |
| profile-8 compositor | `nbg0_word` | `tile_background_word` from the marked tile frame, or VDP2 VRAM bitmap | Yes — live tile/bitmap word; opaque black `0x8000` marker proven | ✓ FLOWING |
| profile-8 compositor | `color` | live CRAM decode `CRAM[palette*16+code]` or masked NBG0 word | Yes — distinct CRAM colours appear in the published frame | ✓ FLOWING |
| profile-8 write | `index` | `indexed_surface_index` from signed CMDXA/CMDYA | Yes — bounded `0..131071`; sentinels prove no wrap | ✓ FLOWING |

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
|----------|---------|--------|--------|
| Headless gate (58 tests) | `./scripts/check.sh --headless` | exit 0, `pass`, 58 tests selected, 0 failed, 0 skipped; record `build/headless/headless-evidence.json`, commit `650fb6a` | ✓ PASS |
| Profile-8 contract cases | `cmake --build build/headless --target sprite_profile_contract && build/headless/sprite_profile_contract` | 29/29 cases ok, `sprite_profile_contract: PASS` | ✓ PASS |
| Test selection count | `ctest --test-dir build/headless -N` + evidence record | 58 selected by the gate; `sprite_profile_contract`, `tile_plane_contract`, `graphics_profile_contract`, `process_brakes_contract` all included | ✓ PASS |

### Probe Execution

No probe scripts are declared by the Phase 35 plans or summaries and this is not a migration/tooling phase; no `scripts/*/tests/probe-*.sh` is part of the phase contract. Step 7c: not applicable.

### Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
|-------------|-------------|-------------|--------|----------|
| PRI-01 | 35-02 | `PRINA` 0-7, `PRISA=2`, 0 transparent | ✓ SATISFIED | Admission sweep, bitmap admission, PRISA/reserved-PRINA fault cases pass. |
| PRI-02 | 35-01 | Per-pixel priority, larger wins, sprite tie, transparent fall-through, opaque black distinct | ✓ SATISFIED | Comparator truth table plus `indexed_priority_sprite_above` and `indexed_priority_transparent_fallthrough` pass. |
| PRI-03 | 35-02 | Literal `PRINA=0/1/2/3` frames including opaque black | ✓ SATISFIED | `indexed_priority_literals` passes with the exact four-row matrix. |
| PRI-04 | 35-03 | Profile-8 clipping to 0..511/0..255; profiles 1-7 fault | ✓ SATISFIED | `indexed_clip_negative/oversurface/vertical` and `profile7_clip_fault_preserved` pass. |

Bookkeeping observation: `.planning/REQUIREMENTS.md` still shows PRI-01..04 as Pending and the ROADMAP Phase 35 checkbox is unchecked. This is orchestrator-owned status bookkeeping that is expected to be updated after verification; it is not a code or goal gap.

### Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
|------|------|---------|----------|--------|
| — | — | No `TBD`/`FIXME`/`XXX`/`TODO`/`HACK`/placeholder markers in changed source, tests or docs | — | None |
| — | — | No stub returns or hardcoded empty data in the changed paths; all compositor values flow from real sources | — | None |

### Human Verification Required

None. Every Phase 35 truth is exercised by a passing headless integration test through the public API; no visual, real-time, or external-service behavior is part of the phase contract.

### Gaps Summary

No gaps. The phase goal is achieved in the codebase: the per-pixel comparator is wired into profile-8 composition, `PRINA` admits 0-7 with `PRISA` fixed at 2, opaque black is distinguished from transparent via the internal bit-15 marker, the four literal priority frames are pinned at identical coordinates, and profile-8 signed coordinates clip to the drawing surface with truthful accounting while profiles 1-7 keep their typed fault and preservation digest.

## Deviations and Residual Risks

- **Sanitizer gate not re-run.** The task scope required the headless gate and `sprite_profile_contract`; `35-03-SUMMARY.md` records `--headless --sanitize` passing all 58 tests. It is a Phase 37 closure gate and was not independently re-run here.
- **`y > 255` upper bound not directly exercised.** Clipping tests cover negative x, over-surface x, negative y and a fully clipped sprite. The upper y bound shares the same `indexed_surface_index` condition as the proven `x > 511` and `y < 0` branches; residual risk is low but the exact `y=256` case is not separately asserted.
- **Unobserved boundary (unchanged).** Native/AppKit behavior, Saturn hardware timing/scanout, the physical CRAM read point, hardware clipping registers, and retail/firmware boot remain unobservable in headless evidence. The gate record is headless and non-canonical.
- **Deferred item resolved.** The pre-existing `process_brakes_contract` STATE-length failure recorded in `deferred-items.md` no longer reproduces: `STATE.md` is 79 lines and the test passes in the 58-test selection.

---

_Verified: 2026-12-10T10:29:48Z_
_Verifier: Claude (gsd-verifier)_
