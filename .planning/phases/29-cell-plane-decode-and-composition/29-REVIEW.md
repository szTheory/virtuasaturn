---
phase: 29-cell-plane-decode-and-composition
reviewed: 2026-12-09T21:06:39Z
depth: standard
files_reviewed: 11
files_reviewed_list:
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
findings:
  critical: 0
  warning: 3
  info: 6
  total: 9
  necessity: 0
status: issues_found
---

# Phase 29: Code Review Report

**Reviewed:** 2026-12-09T21:06:39Z
**Depth:** standard
**Files Reviewed:** 11
**Status:** issues_found

## Summary

Phase 29 was reviewed at `standard` depth, concentrated on the areas the
orchestrator named: the guest->VRAM/PNT/character trust boundary, scroll/flip
arithmetic and 512x512 wrap, tile-vs-bitmap CHCTLA dispatch and trigger-time
latch, atomic publication / last-good retention, tile-under-sprite composition,
profile 1-6 preservation, and contract-test strength.

The core decode and composition logic is sound: `vs_vdp2_cell_nibble`,
`vs_vdp2_pnt_decode` and `vs_vdp2_tile_render` match the pinned contract and the
documented address arithmetic; the scroll uses `(scx + x) & 511` correctly; flips
are applied per cell; bounds are checked before every PNT and character fetch;
publication flips `graphics_published` only after the last of 71680 pixels; and
the tile plane is composed under sprites at the pinned PRINA=1/PRISA=2 tuple.
`tile_plane_contract` (18 cases) and `tile_profile_cram_contract` (12 cases)
both pass in the `build/headless` and `build/headless-sanitize` trees, and
`len(HEADLESS) == 48` matches the registered CTest test.

Three issues need attention before this is treated as a clean preservation of
profiles 1-6 and a fully-supported public contract:

1. The new CHCTLA dispatch now refuses a composition with `BGON == 0`
   (NBG0 off, sprites still active) for any CHCTLA other than `0x0000`/
   `0x0032`, where every profile previously composed the sprite layer. This
   contradicts the function's own "NBG0-off ignores only its own bitmap
   controls" contract.
2. `docs/tile-profile.md` advertises a public `GRAPHICS_RANGE` refusal that the
   admitted one-word/PNCN0-supplement-zero configuration can never produce; the
   fault is only reachable through the private seam with a shrunken buffer.
3. A contract test relies on a hard-coded guest busy-wait with roughly a 0.4%
   tick margin over the composition, with no state assertion, which is brittle
   against any future CPU tick-accounting change.

No security vulnerabilities (injection, secrets, out-of-bounds write) were found:
the tile renderer bounds every fetch against `vram_capacity`, and the palette
index is `palette * 16 + dot` with `palette <= 127`, `dot <= 15`, so it cannot
index outside the 2048-entry CRAM.

## Warnings

### WR-01: BGON=0 no longer bypasses the CHCTLA gate; profiles 1-6 sprite-only composition can now fault

**File:** `src/core.c:1224-1234`
**Issue:** The previous admit function returned success for `bg == 0`
(NBG0 off, sprites-only) after evaluating only `TVMD` and the
`SPCTL`/`PRISA`/`CCCTL` trio; it never inspected `CHCTLA`. The new dispatch
falls through to `return 0` (line 1234) whenever `CHCTLA` is not `0x0000` or
`0x0032`, even when `BGON == 0`. Consequence: a profile-1..6 guest that has
written any other CHCTLA value (e.g. `0x0001`, `0x0002`, a different bitmap
format) and then disabled NBG0 to compose only sprites now faults
`VS_GUEST_FAULT_GRAPHICS_CONFIGURATION` at the FBCR trigger instead of composing
— a behavior change for the "profiles 1-6 keep their exact maps / paths"
preservation requirement, and a direct contradiction of the function's own
comment at `src/core.c:1210-1211` ("NBG0-off ignores only its own bitmap
controls, never other active layers"). `CHCTLA` is writable for all graphics
profiles (`vdp2_register_write_mask`, `src/core.c:1070`), so the state is
reachable. The same hole exists for profile 7 with `BGON == 0` and a non-admitted
CHCTLA.
**Fix:** Short-circuit the NBG0-off case before the source dispatch, and only
apply the strict CHCTLA taxonomy when the plane is actually on:

```c
if (bg == 0) return 1;                 /* NBG0 off: sprites only, other layers untouched */
if (chctla == 0x0000U) { ... }
if (chctla == 0x0032U) { ... }
return 0;
```

(or gate the whole dispatch on `is_tile_profile(m->profile_id)` and keep the
legacy boolean path for profiles 1-6).

### WR-02: `docs/tile-profile.md` claims a public out-of-range `GRAPHICS_RANGE` refusal that is unreachable

**File:** `docs/tile-profile.md:133-138`
**Issue:** The profile doc states "an out-of-range character reports
`VS_GUEST_FAULT_GRAPHICS_RANGE`, both retaining the last good frame." That is
only observable through the private seam. In the actual engine, the renderer
hardcodes PNCN0 supplements to zero (`src/vdp2.c:161`, `UINT16_C(0x0000)`), the
PNT map base is pinned to 0 (`vdp2_tile_configuration_admitted`), and the
one-word PNT supplies only `C[9:0]`, so `character <= 1023`. The largest
character fetch is then `1023 * 0x20 + 32 = 32768` bytes, and the largest PNT
fetch is `8192` bytes — both far below `VDP2_VRAM_CAPACITY == 0x40000`
(`src/core.c:12`). Neither bounds check in `vs_vdp2_tile_render`
(`src/vdp2.c:158`, `src/vdp2.c:164`) can fire in the admitted public
configuration; only `tests/tile_plane_contract.c:673` (which calls the seam
directly with a 0x30-byte buffer) exercises it. The project rule is that a
check establishes only what it observes; this profile doc omits the
"seam-only" qualifier that `docs/qualification.md:2206-2209` correctly adds.
**Fix:** Qualify the sentence to state the refusal is seam-verified and cannot
occur in the admitted engine configuration (or record the capacity invariant that
makes it unreachable). Do not claim it as guest-observable last-good behavior.

### WR-03: Contract test's fixed 24000-iteration busy-wait has ~0.4% margin and asserts no state

**File:** `tests/tile_plane_contract.c:158-167`
**Issue:** `composition_wait()` emits a 24000-iteration, 3-instruction guest loop
to wait for the 71680-tick composition. At one tick per instruction this is
72000 ticks against a 71680-tick composition — a margin of ~320 ticks (under
0.5%), with no assertion that the job actually reached `CHANGED` before the test
consumes that margin. Any future CPU tick-accounting change that reduces the
ticks produced per loop iteration (instruction batching, an added wait) makes
`arm_to_erased()`'s `store(0x05d00004, 1)` see `job == COMPOSING`, refuse with
`GRAPHICS_TRANSITION`, and the case fails for a reason unrelated to tile
composition. The comment "one 3-instruction loop iteration per tick" also
misstates the model: the loop is three single-tick instructions, i.e. three ticks
per iteration. `nops(20)`/`nops(10)` in `arm_to_erased` (lines 143-146) and
`nops(60)` in `drive_sprite_composition` (line 712) encode the same
tick-count coupling.
**Fix:** Replace the in-guest busy-wait with a host-side bounded loop that calls
`vs_instance_advance(m, n, &r)` and polls
`vs_instance_graphics_work_get(m, &work)` until `work.job == VS_GRAPHICS_JOB_CHANGED`
(asserting a bound), rather than consuming a fixed tick budget blind.

## Info

### IN-01: Scroll and flip are never proven through the public pre-render wiring

**File:** `tests/tile_plane_contract.c:558-669`
**Issue:** `render_flip` and `render_scroll` call `vs_vdp2_tile_render` directly
with literal `scx`/`scy`. No public case proves that the pre-render wiring in
`src/core.c:1312-1316` passes `SCXIN0` (0x070) and `SCYIN0` (0x074) into the
sampler (or that a flipped PNT word reaches the composed frame). A swapped
register offset there would pass every current test. TILE-05's end-to-end claim
therefore rests on the seam tests plus one unscrolled literal-pixel case.
**Fix:** Add one public composed-pixel case with a guest-written `SCXIN0`/`SCYIN0`
and a flipped PNT word, asserting a mirrored/scrolled pixel in
`vs_instance_copy_video_frame`.

### IN-02: `profiles_refuse_tile_offsets` exercises only PNCN0 of the five new offsets

**File:** `tests/tile_plane_contract.c:416-438`
**Issue:** The admission contract adds five profile-7-only offsets
(`0x030/0x03a/0x040/0x042/0x0e4`), but the profiles-1-6 refusal test writes only
`0x030`. A regression in the shared `vdp2_register_write_mask` fall-through
(`src/core.c:1071-1077`) that accidentally admitted e.g. `0x04a` or dropped the
`is_tile_profile` gate for one offset would not be caught unless it hit PNCN0.
**Fix:** Loop the four profile classes over all five offsets and assert
`DATA_RANGE` for each.

### IN-03: The trigger-time CHCTLA latch is untested

**File:** `src/core.c:1296-1299`, `tests/tile_plane_contract.c`
**Issue:** The stated key decision is that the tile-vs-bitmap source is latched at
the FBCR trigger so a mid-composition CHCTLA write cannot switch the source.
No case writes CHCTLA between the trigger and composition completion, so the
latch (`graphics_tile_mode`) could be removed or inverted and every test would
still pass.
**Fix:** Add a case that triggers a tile composition, writes `CHCTLA=0x0032`
while the job is `COMPOSING`, advances to completion, and asserts the published
frame still equals the tile reference (not the bitmap VRAM read).

### IN-04: Pre-render fault branch is dead in this stack

**File:** `src/core.c:1317-1321`
**Issue:** The `kf != VS_GUEST_FAULT_NONE` branch after `vs_vdp2_tile_render`
can never execute with `sizeof m->vdp2_vram` as the capacity (see WR-02's
32 KiB `<= 0x40000` proof). It also swaps the front/drawing surfaces before the
render, so if it ever did fire it would mutate surface pairing and leave
`job = CHANGED` rather than a no-op refusal. It is unreachable dead code today.
**Fix:** Either delete the branch (the seam test keeps the boundary check) or
add an assertion/comment documenting that the engine capacity makes it
unreachable, and move the surface swap after a successful pre-render.

### IN-05: `vdp2_register_readable` exposes tile-only offsets to every profile

**File:** `src/core.c:1092-1098`
**Issue:** The tile offsets (`0x030/0x03a/0x040/0x042/0x0e4`) are listed as
readable regardless of profile. Reads are still refused for profiles 1-6 only
because `vdp2_access_pointer` (`src/core.c:1125`) also consults the write mask,
which is tile-gated. That coupling is implicit; a future change to the read path
that stopped consulting `vdp2_register_write_mask` would silently expose
profile-7 registers to profiles 1-6.
**Fix:** Gate the tile offsets in `vdp2_register_readable` on `is_tile_profile`
(or route them through a single profile-aware register predicate).

### IN-06: `tuple_refusals` overstates what it verifies

**File:** `tests/tile_plane_contract.c:341-344`, `385-398`
**Issue:** The comment claims an off-pinned tuple commit "no register beyond the
stored offset changes", but the test only compares the published frame and
optionally reads back the one stored offset. The rest of the VDP2 register file
is never inspected, so a refusal that mutated another register would pass.
**Fix:** Read a small set of surrounding registers (or diff the whole register
window via `vs_instance_read_memory`) before and after the refused trigger and
assert equality.

---

_Reviewed: 2026-12-09T21:06:39Z_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_
