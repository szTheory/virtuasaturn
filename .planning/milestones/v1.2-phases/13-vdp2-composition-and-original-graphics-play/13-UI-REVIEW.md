# Phase 13 — UI Review

**Audited:** 2026-11-10  
**Baseline:** Approved [13-UI-SPEC.md](13-UI-SPEC.md) and Phase 13 scope  
**Screenshots:** No browser or app capture; inspected retained public-copy guest PNGs (`initial`, `win`, `replay`).  
**Interaction captures:** off (`workflow.ui_interaction_capture=false`); interaction findings below are source/test-derived.

---

## Pillar Scores

| Pillar | Score | Key Finding |
|--------|-------|-------------|
| 1. Copywriting | 4/4 | N/A by contract; guest frames intentionally contain no text. |
| 2. Visuals | 4/4 | Inspected initial, win, and replay frames match the specified shapes and state cues. |
| 3. Color | 3/4 | Frame words match the contract, but route docs call the `0x03ff` target cyan while the copied preview is yellow/gold. |
| 4. Typography | 4/4 | N/A by contract; no guest font or glyph output. |
| 5. Spacing | 4/4 | Raster anchors, silhouette, and target geometry match the 4-pixel grid contract. |
| 6. Experience Design | 4/4 | Fixed-input interaction, partial progress, win, replay, and pending-output behavior have explicit assertions. |

**Overall: 23/24**

---

## Top 3 Priority Fixes

1. **Correct the target hue description** — `docs/original-graphics-game.md:21` calls the target cyan, while the approved palette and actual copied frame show `0x03ff` as yellow/gold. Update the description (and optionally state the RGB555 channel order) so maintainers do not retint a correct frame.

No other shipping fix is supported by this guest-raster-only audit.

---

## Detailed Findings

### Pillar 1: Copywriting (4/4)

**N/A by design.** The approved contract excludes guest copy, labels, and widgets; the three actual PNGs contain only raster shapes. `docs/original-graphics-game.md:27` also records that the guest emits no text. No generic CTA or empty/error copy is expected on this surface.

### Pillar 2: Visuals (4/4)

The inspected 320×224 initial frame has the four lane anchors, the white plus at cell 1, and targets at cells 0/2/3. The win frame moves the player to cell 3, removes targets, lights the three pips, and adds the win bar. Replay is pixel-identical to initial; the retained metadata records frame IDs 1/7/8. The independent full-shape predicates in `tests/original_graphics_game_contract.c:115-136` check the plus silhouette, diamond rows, transparent corners, and win sample.

Only initial/win/replay PNGs were visually inspected. Count-1/count-2 shape states are established by the checkpoint predicates, not separate retained previews.

### Pillar 3: Color (3/4)

The actual copied frames use the contracted words: background `0x0000`, lane `0x7c00`, player `0x7fff`, target `0x03ff`, and inactive pip `0x0421`; the win frame also shows the `0x03e0` pips/bar. `evidence.json` binds each preview to a 143,360-byte public copy. The source-built preview maps RGB from bits 0–4, 5–9, and 10–14 (`tests/original_graphics_game_runner.py:134-143`), making `0x03ff` yellow. The route documentation instead calls those diamonds “Cyan” at `docs/original-graphics-game.md:21` — a developer-facing color inconsistency, not a raster mismatch. **WARNING.**

### Pillar 4: Typography (4/4)

**N/A by design.** No font, glyph, or guest text exists in the contract or inspected frames. The absence is consistent with the game’s shape-only state cues.

### Pillar 5: Spacing (4/4)

The 4-pixel guest grid and exact anchors are respected: `tests/original_graphics_game_contract.c:115-136` checks the four x anchors, 16×16 plus at the specified offset, 8×8 diamond masks, pip offsets, transparent corners, and in-frame samples. The copied-frame metadata confirms 320×224 geometry and 640-byte stride. Web/CSS spacing classes do not apply to this raster surface.

### Pillar 6: Experience Design (4/4)

No interaction capture was made. Source/test evidence covers wrong-cell and held A, movement/release/bounds, counts 0–3, win lock, Start edge priority/replay, and ignored input in `tests/original_graphics_game_contract.c:140-162`. Pending composition, NOT_READY canaries, a scheduled input during composition, reset/reload cancellation, and fresh replay are asserted at lines 164-212. These establish guest behavior; still frames alone do not.

## Files Audited

- `.planning/phases/13-vdp2-composition-and-original-graphics-play/13-CONTEXT.md`
- `.planning/phases/13-vdp2-composition-and-original-graphics-play/13-UI-SPEC.md`
- `.planning/phases/13-vdp2-composition-and-original-graphics-play/13-01-PLAN.md`, `13-01-SUMMARY.md`, `13-02-PLAN.md`, `13-02-SUMMARY.md`
- `tests/fixtures/original-four-cell-graphics/program.s`
- `tests/original_graphics_game_contract.c`
- `tests/original_graphics_game_runner.py`
- `docs/original-graphics-game.md`
- Retained `initial`, `win`, and `replay` `.png`, `.rgb555`, and `.json` artifacts plus `evidence.json` under `build/graphics-headless/evidence/original-four-cell-graphics/`

## Disposition

The documentation target-color wording is corrected to yellow/gold, matching RGB55503ff and the actual copied frames. No guest/core pixel change or retest is needed for this prose-only correction.
