---
phase: "13"
slug: "vdp2-composition-and-original-graphics-play"
status: approved
shadcn_initialized: false
preset: none
created: "2026-11-10"
---

# Phase 13 — UI Design Contract

> Scope is the authored guest bitmap, observed through the existing copied frame API. No host UI redesign.

## Design System

| Property | Value |
|----------|-------|
| Tool | none — guest-authored C/SH-2 raster output |
| Preset | not applicable |
| Component library | none |
| Icon library | none; procedural pixel shapes only |
| Font | none; guest emits no text |

## Spacing Scale

Guest coordinates use a 4-pixel raster grid; preserve the exact anchors below. Host spacing and controls are existing native presentation and remain unchanged.

| Token | Value | Usage |
|-------|-------|-------|
| xs | 4px | Pixel-art detail/sample offsets |
| sm | 8px | Small token and target shapes |
| md | 16px | Player marker and cell stride unit |
| lg | 24px | Existing lane-art interval |
| xl | 32px | Existing lane-art height |
| 2xl | 48px | Existing lane-art width |
| 3xl | 64px | Cell stride and win-bar width |

Exceptions: none. Guest-visible canvas is 320×224; sprite artwork stays inside it.

## Typography
N/A for guest output: no text, font atlas, labels, or glyphs are present. Reuse existing host window/accessibility text unchanged.

## Color

The 60/30/10 surface hierarchy is not applicable to this fixed guest raster. Preserve these exact RGB555 words; do not retint to fit a UI ratio. Words have bit 15 clear and are copied big-endian.

| Role | RGB555 | Usage |
|------|--------|-------|
| Background | `0x0000` | Empty NBG0 field visible through transparent sprite pixels |
| Existing lane | `0x7c00` | Retained original four-cell lane mark |
| Player | `0x7fff` | Moving 16×16 marker |
| Target | `0x03ff` | Uncollected 8×8 target at cells 0, 2, and 3 |
| Collected / win | `0x03e0` | Lit collection pip and win bar |
| Inactive pip | `0x0421` | Unlit collection pip |

Accent reserved for: `0x7fff` player only; `0x03ff` remaining targets only; `0x03e0` collected pips and terminal bar only. `0x7c00` remains the existing lane treatment. Visual hierarchy: the white player plus is the primary anchor; gold targets, green progress pips, and the green win bar are secondary state cues.

## Copywriting Contract

No guest copy or text widgets exist. Interaction is guest-owned logical input: Left/Right moves one cell, A collects on a target, and a Start press edge restarts. Restart is immediate guest behavior with no host confirmation; there are no destructive host actions.

| Element | Copy |
|---------|------|
| Primary CTA | N/A — no on-screen text; guest action is logical A on a target |
| Empty state heading/body | N/A — the game field always renders the player |
| Error state | N/A on-frame; guest/device faults are reported by the public API and preserve the last completed frame |
| Destructive confirmation | None — guest Start edge restarts the game immediately |

## UI Considerations

Applicable guest visual states resolved: 5 covered. Generic list loading/empty/long-text states do not apply to a fixed raster.

| Category | Element(s) | Status | Resolution / Reason |
|----------|------------|--------|---------------------|
| Initial | Four-cell board | ✅ covered | Anchors at x=32, 96, 160, 224; initial player cell=1, count=0, targets at 0/2/3, no win bar. |
| Interaction | Player and target | ✅ covered | Primary player is a 16×16 `0x7fff` plus at `(cell_x+16,160)`: columns x=4..11 for all rows and rows y=4..11 for all columns; other corners are transparent. Secondary target is an 8×8 `0x03ff` diamond at `(cell_x+20,112)`, row widths 2/4/6/8/8/6/4/2 centered. |
| Collected | Target and progress pips | ✅ covered | Collected target disappears; pip k at `(136+16k,32)`, 8×8, is `0x03e0` iff k<count, else `0x0421`. |
| Ending | Win marker | ✅ covered | After all three targets, render a 64×16 `0x03e0` bar at `(64,64)`; it is absent before win. |
| Replay | Full frame | ✅ covered | Start press edge restores initial semantic/pixel state; held Start does not repeat. Replayed bytes equal initial bytes; published frame identity remains monotonic. |
| Overflow / fault | Visible frame and publication | ✅ covered | Keep art within 320×224. Unsupported active tuples or device faults publish no partial frame and retain prior completed bytes and identity. |

The sample pixels are independent literal evidence points: player `(cell_x+18,164)=0x7fff`; target `(cell_x+22,114)=0x03ff` while present, otherwise `0x0000`; pip `(138+16k,34)` follows the pip rule; win sample `(100,68)=0x03e0` only when won. Full RGB555 frame bytes and semantic state must also match for equal schedules under regular and irregular advances.

### State probe disposition

The compiled UI probe was run after approval. Authored kind confirmation uses player=static-content/interactive-control/media, targets=list-collection/media, ending=static-content/media, frame=media; no unclassified element remains. All23 surfaced rows resolve explicitly below; no backstop or silent dismissal.

| Category / elements | Explicit predicate |
|---|---|
| Empty / player,targets,ending,frame | Before first completion copy is NOT_READY; afterward player always exists, zero remaining targets shows completed pips/win, and ending bar is absent before win. |
| Loading / player,targets,ending,frame | In-flight work exposes no partial frame; retain previous complete bytes/id, or NOT_READY before the first frame. |
| Error / player,targets,ending,frame | Guest/device fault preserves last complete bytes/id; host refusal preserves destination/info. |
| Populated / player,targets,ending,frame | Exact geometry/color samples and guest state above hold at named fixed checkpoints. |
| Overflow / player,targets,ending | Four bounded cells, all artwork within320x224; no clipping/scrolling or extra item count. |
| Long text / player,ending | No guest text, labels, glyphs or fonts are emitted; shapes alone carry these states. |
| Partial / targets | Each collected target disappears while pips encode the exact count; remaining targets retain their fixed shapes. |
| Zero-one-many / targets | Counts0,1,2,3 have exact pip/target observations; win occurs only at3. |

## Presentation Boundary

Keep existing native frame presentation and input mapping. The guest owns all game rules, VDP1 command/pattern data, visual state, and replay; the host only supplies logical input and copies/presents completed 320×224 RGB555 frames (640-byte row stride). State changes are input-driven; no animation subsystem, web UI, host game logic, new widgets, assets, fonts, or runtime dependency. Phase 13 remains headless; Phase 14 owns background-native acceptance.

Use a separate named graphics variant (recommended fixture name: `original-four-cell-graphics`) with its own source and manifest. Preserve `tests/fixtures/original-game/program.s` and `manifest.json` unchanged. Reuse only project-authored rules with provenance; all shapes/patterns remain procedural. Verification must assert literal pixels/semantics and full-frame equality, not only image hashes or fixture recognition.

## Registry Safety

No registries, component tools, or external dependencies are used; no third-party blocks or code enter this contract.

## Checker Sign-Off

- [x] Dimension 1 Copywriting: N/A — no guest text
- [x] Dimension 2 Visuals: PASS — fixed geometry and states above
- [x] Dimension 3 Color: PASS — exact RGB555 palette above
- [x] Dimension 4 Typography: N/A — no guest text
- [x] Dimension 5 Spacing: PASS — 4px guest raster grid and exact anchors
- [x] Dimension 6 Registry Safety: N/A — no registry or dependency
- [x] Dimension 7 Inventory Provenance: N/A — no component library

**Approval:** approved after independent seven-dimension check and one geometry revision
