# v1.4 route candidate: graphics (indexed colour vs VDP2 scroll plane)

**Researched:** 2026-12-01. **Status:** scoping input only; nothing approved, built or run. Builds on [v1.3 GRAPHICS](../v1.3-scope/GRAPHICS.md).
**Labels:** [S] source fact; [O] repo observation; [I] inference or recommendation; [U] unknown.
V1/V2 = `https://www.infochunk.com/saturn/segahtml_en/hard/vdp1/hon/` and `.../vdp2/hon/` (append `.htm`; archived Sega manuals, facts only).

## 1. Verdict
- [I] The indexed-sprite slice as proposed is **not** the best graphics milestone. Do a **tile slice** first: Color RAM (CRAM) plus one VDP2 cell-mode scroll plane (NBG0, 16 colours) under the existing RGB sprites.
- [I] Palette sprites, per-dot priority and command-list control follow on the same CRAM seam. Do not combine both in one milestone.
- [I] Graphics versus SH-2/interrupts is an owner priority call (section 8). Choose graphics now only if visible output is the goal of v1.4.

| Option (1-5; risk 5 = highest) | User value | Verifiability | Risk | Fit |
|---|---|---|---|---|
| **B. Tile slice (recommended)** | 4 | 4 | 2 | 4 |
| A. CRAM + 4/8bpp sprites + priority + list jump/call/clip | 3 | 4 | 3 | 4 |
| A and B together | 5 | 4 | 4 | 3 |
| SH-2 + interrupts (rolling-page figures, not re-rated) | 2 | 3 | 4 | 3 |

Why B over A:
- [I] A scrolling world larger than the screen, tile art and palette animation are plainly new. Palette sprites mostly look like today's RGB sprites; list control is invisible.
- [I] Oracle strength matches: both are table lookups with source-stated addressing (section 3).
- [I] Smaller blast radius: VDP1 engine untouched, and the new profile keeps profile 4's palette-sprite-word fault verbatim.
- [O] Correction to v1.3 IDX-04 ("recolour without redrawing VDP1"): composition starts only after list END, erase and change, which swaps surfaces (`src/core.c:1103-1127`). Every new frame, A or B, needs a full transaction and A must redraw its sprites.

## 2. Previously open unknowns
- **Priority tie:** [S] closed. Equal numbers rank Sprite, RBG0, NBG0/RBG1, NBG1/EXBG, NBG2, NBG3 (V2 p11_10 Table 11.1). Number 0 is not displayed (p11_10; sprite registers p09_21).
- **Flip anchor:** [S] closed. Vertex A is the upper-left of the drawn area (V1 p07_40); Dir bits 5-4 mirror the pattern in place (V1 p06_10 Figure 6.4). End codes act in read order, also when mirrored (V1 p06_34 figure).
- [S] Pre-clipping (Pclp=0) may reverse drawing direction (V1 p06_32, p06_34). [I] Admit partly clipped sprites only with Pclp=1.
- [S] User-clip boundary counts as inside: drawn in inside mode, not in outside mode (V1 p07_20; p06_32 figure). The English prose on p06_32 reads otherwise; treat as translation noise [I].
- **CRAM modes:** [S] mode 0 = 1024 RGB555 with first-half writes mirrored to the second; mode 1 = 2048 RGB555; mode 2 = 1024 RGB888; selected by RAMCTL bits 13-12 (V2 p03_40). Word/long access only (p01_20), area offset 100000H. 15-bit entry is CC, B, G, R from bit 15 down. [I] Mode 2 does not fit the RGB555 frame; refuse it.
- **CRAM offset:** [S] NBG0 field CRAOFA (1800E4H) bits 2-0, sprite field CRAOFB bits 6-4; modes 0/2 ignore the address top bit (V2 p10_10). Trap: the figure places the 3 bits atop an 11-bit colour index (steps of 100H entries) while the formula says x200H (modes 0/1), x400H (mode 2). [I] They agree only if the formula counts bytes; pin with a nonzero-offset vector.
- **Lookup table:** [S] 16 words at CMDCOLR x 8, 32-byte boundary, not address 0; the entry is written unchanged; VDP2 reads MSB 1 as RGB, else bank code (V1 p05_20, p06_40). Transparent and end codes are defined on the pattern's 4-bit code (p06_34, p06_35) [I: test before lookup]. Table sampling time against CPU writes is [U].
- **Shadow trap for A:** [S] dot data all ones except bit 0 (type 0: 7FEH) means normal shadow, not a colour (V2 p09_10, p14_10). A must fault on it.

## 3. What sources determine, and what they do not
- [S] Cells are 8x8, row-major; page entries row-major (V2 p04_20 figure, which draws the 32x32 case). A 2-word name has V-flip bit 31, H-flip bit 30, palette 22-16, character 14-0; character address = number x 20H (p04_61). PNCN0 bit 15 = 0 selects 2 words (p04_62).
- [S] Normal-screen map is 2x2 planes A B / C D (p04_81); for 1x1 plane, 2-word names, 1x1 cells, page address = map value x 4000H (p04_80 Table 4.8). Integer scroll repeats the display area (p05_10). A 16-colour dot is palette x 16 + code (p04_61).
- [S] For A later: bank addition with low bits zero, high nibble or byte is the left pixel, one call level, local coordinates not added to clip rectangles (V1 p06_36, p06_40, p06_10, p07_30); type-0 PR bit picks sprite priority register 0 or 1 (V2 p09_10, p09_20).
- [U] VDP2 treatment of a palette sprite word with dot code 0 but nonzero upper bits (pages read call only an all-zero word transparent, p14_10): fault it. Also unstated here: mode-0 second-half writes, CRAM power-on contents, display under illegal cycle patterns, mid-frame sampling. [I] Refuse, zero, admit one tuple, and label sampling as model policy.
- [U] Unchanged: no pixel rule found for scaled, distorted, polygon, line or blending (v1.3 report section 1).

## 4. Finding to resolve before any VDP2 work
- [S] V2 p03_31 Table 3.3 (HTML column spans checked): a 32,768-colour screen at 1x needs **four** pattern reads per cycle.
- [O] `src/core.c:363-364` admits CYCA0L=44EF, CYCA0U=FFFF, which holds **two** NBG0 reads (V2 p03_35 codes). The Phase 7 record `07-ADVERSARIAL.md:8` states the requirement as two, citing the same page; `tests/vdp2_frame_contract.c:33` pins the value. CYCB0L/U are outside the write list and stay 0000, the code for NBG0 pattern-name read.
- [I] Likely a table misread. No emulated pixel depends on it, but the "source-backed tuple" claim for profiles 3-5 appears wrong, and hardware display with it is doubtful. Recheck against a manual scan, correct the record, keep old profile behaviour, admit a compliant tuple in the new profile (candidate: CYCA0L=04EF, CYCA0U and CYCB0L/U=FFFF; verify against Table 3.4).

## 5. Smallest credible slice (new profile 6, shared implementation)
Admit: CRAM mode 0; NBG0 cell format, 16 colours, 1x1 cells, 2-word names, 1x1 planes, four map registers, integer scroll, both flips, CRAM offset, opaque plane (BGON=0101, so no back screen), priority 0-7 against RGB sprites at register 0. Composition stays one unit per output pixel (model policy).

| Phase | Content |
|---|---|
| 19 | Behaviour-preserving VDP1/VDP2 translation-unit split; profile-6 admission and preservation table; CRAM window |
| 20 | Tile fetch, map, scroll, priority, typed faults; independent vectors |
| 21 | Original scrolling guest, headless qualification, host profile admission, budget closeout |
| Cut line | Only if 19-21 leave room: system clip, local coordinates and negative coordinates for existing sprites |

Candidate requirements:
- TILE-01: profiles 1-5 results unchanged; CRAM and new registers (0018, 001A, 0030, 003A, 0040, 0042, 00E4) stay refused there. [O] The shared `is_graphics_profile` write mask (`core.c:917`) would leak new offsets if reused.
- TILE-02: CRAM word/long read and write, byte refusal, mode-0 mirror, defined upper-half policy, zero on reset and reload.
- TILE-03: exact register and cycle tuple; other values fault before publication; last good frame retained.
- TILE-04: literal vectors for dot order, flips, palette number, nonzero CRAM offset and index wrap.
- TILE-05: map planes A-D, cell, page and wrap boundaries on both axes; scroll latched at frame change.
- TILE-06: plane below, above and equal to sprites (sprite wins); priority 0 hides the layer.
- TILE-07: CRAM rewrite with identical VRAM and command list changes only the expected pixels; live-sampling and latch controls.
- TILE-08: original guest with input-driven scroll, palette animation, ending and replay; chunk invariance; wrong-pixel and withheld-input controls.

Excluded: NBG1-3, rotation, bitmap plus cell together, other colour depths, 2x2 characters, 1-word names, larger planes, zoom, fractional/line/cell scroll, windows, mosaic, special functions, blending, shadow, back screen, CRAM modes 1/2, all of A's VDP1 work, interrupts/VBlank, timing claims.

## 6. Architecture, host, demonstration
- [O] `src/core.c` is 1742 lines; `scsp.c` plus a private header is the precedent. A split also touches CMake and source-identity lists (`scripts/check.py:229-233`, `tests/installed_consumer.py:286-287`). [O] Model VDP2 VRAM is 256 KB (`core.c:9`); one cell plane fits.
- [O] Host needs profile admission and a name (`appkit_host.m:361,576-577`, `main.m:19-21`). It runs at most 65,536 ticks per 60 Hz callback (`appkit_host.m:538`, `main.m:44`); the v1.2 game saw action-to-frame up to 151,552 ticks (`docs/original-graphics-game.md`). [I] Expect roughly 26 updates per second at best: scroll is visible but not hardware-paced.
- [I] Demonstration: fork the original four-cell game into a scrolling tile room with palette-animated tiles. No retail or third-party program is needed; none should be expected to run.
- [O] The guest must be written in about two dozen SH-2 forms, with no shifts or register AND (`core.c:1494-1594`).

## 7. Canonical-check cost
- [O] v1.3 sanitizer run 43.38 of 58 s; `installed_consumer` 32.34 s (internal 32.26 of 40 s, owner trigger above 36 s). Installed graphics runs cost about 4 s there. `original_graphics_game_contract`: 3.27 s native, 11.90 s sanitizer, and it has timed out a child under external load.
- [O] Installed copy payload 260,278 of 262,144 bytes; `build_sh2_tracer.py` 63,003 of its 65,536-byte self-read bound.
- [I] One consolidated diagnostic-and-game runner, a separate admission module, and **no new installed route**; adding one would likely break the copy cap and cross the 36 s trigger.

## 8. Strongest argument against doing this next
[I] This is a third synthetic device slice on a CPU that cannot run ordinary compiled code. Each guest is hand-written around the emulator's own admitted subset, so more graphics adds registers, fixtures and test seconds without bringing any independent program closer. A scrolling demo exposes the missing VBlank interrupt most sharply: it paces on EDSR polling and counted delay loops, and its guest code, latch rules and cadence will likely be rewritten once interrupts and a better time model arrive. SH-2 completion has a strong cheap oracle (decode sweep against the pinned objdump, per the v1.3 route takeaways) and would let later graphics guests be written in C. Finishing it first makes every later slice cheaper. Counter: its visible value is low, its timing and exception behaviour has weaker oracles, and the tile pixel rules above survive any later timing model.

## 9. Owner decisions
1. Move graphics ahead of the recommended v1.4 fidelity route? (Only if visible output matters most now.)
2. If graphics: tile slice (recommended) or indexed sprites.
3. Cycle-tuple finding: recheck and correct the record, preserving profiles 3-5 (recommended), or change their admission.
4. Profile 6 on profile 4 behaviour only (recommended) or including profile-5 audio (more value, more preservation and budget).
5. Headless qualification only (recommended), or installed/native evidence, which needs a copy-cap raise and new native authority.

## 10. What would change the recommendation
- Owner wants compiled or third-party-style guests, or VBlank, within two milestones: do SH-2/interrupts first.
- Owner values character palette art over scrolling: take A, cut to CRAM, 4bpp bank, priority, clip and flip.
- A scan shows cell addressing or Table 3.4 differs from the translation, with no resolvable tuple: take A.
- A measured prototype cannot fit new tests under the unchanged bounds: consolidate first, or defer the playable guest.

**Confidence:** MEDIUM-HIGH for sections 2-4 (raw HTML and selected figures read, but machine-translated; p04_601-604 not read); MEDIUM for ratings, effort and cost. Pages: those cited above, retrieved 2026-12-01.
