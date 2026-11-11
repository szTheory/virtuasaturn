---
phase: "14"
slug: "installed-and-background-host-qualification"
status: approved
shadcn_initialized: false
preset: none
created: "2026-11-11"
---

# Phase 14 — Installed and Background Host UI Contract

> Inherit the approved native presentation and exact guest raster. This phase qualifies the installed route and background automation; it adds no visual redesign.

## Design System

| Property | Value |
|----------|-------|
| Tool | none — native AppKit APIs |
| Preset | not applicable |
| Component library | none |
| Icon library | none |
| Font | AppKit system font; no bundled font |

Visual source: [Phase 9 UI contract](../../milestones/v1.1-phases/09-original-game-and-appkit-play/09-UI-SPEC.md); installed parity inherits [Phase 10 contract](../../milestones/v1.1-phases/10-installed-playable-route-qualification/10-UI-SPEC.md). Guest raster source: [Phase 13 UI contract](../13-vdp2-composition-and-original-graphics-play/13-UI-SPEC.md). No component inventory applies.

## Spacing Scale

Inherit the native 4-point scale: 4, 8, 16, 24, 32, 48, 64 points with Phase 9 usages. Keep the 320×224 guest raster at its existing 10:7 aspect ratio; no spacing or layout exceptions.

## Typography

Inherit AppKit system font, exactly four sizes and two weights; preserve roles and line heights from Phase 9: 12/16px regular (400), 20/24px semibold (600); line heights 1.3/1.35/1.2/1.2 respectively. No guest text or new font.

## Color

Inherit Phase 9 semantic host colors: 60% `NSColor.windowBackgroundColor`, 30% `NSColor.controlBackgroundColor`, 10% `NSColor.controlAccentColor`; destructive fault text uses `NSColor.systemRedColor`. Accent remains reserved for keyboard focus and the Return/Start legend. Preserve the guest's exact Phase 13 RGB555 raster palette and composition; do not retint or overlay it.

## Native Layout and Interaction

- Preserve the existing resizable VirtuaSaturn window, 800×560 initial content size, 480×400 minimum, 1280×960 maximum, frame-first layout, exterior objective/control/scope copy, letterboxing, nearest-neighbor scaling, and full visibility/wrapping at minimum size as specified in Phase 9.
- Preserve keyboard accessibility and mapping: Left/Right movement, Space=A, Return=Start; focus indicator, key-repeat suppression, and held-input clearing on focus loss/reset/fault. Keep guest rules and pixels guest-owned.
- Phase 14 profile 4 selection is explicit CLI/API routing; it does not add visible controls or change the ordinary host layout.
- Ordinary interactive launch remains usable and retains its current activation, focus, input, and close behavior.
- Automation mode must never activate, request key focus, raise/order a window front, or fall back to foreground. It may run the real timer and production view hidden/offscreen with bounded lifetime and capture; that observes software view rendering, not physical display scanout or keyboard input.
- Close keeps the inherited bounded cleanup: invalidate timer, clear held input, release the instance, and exit without confirmation.

## Copywriting Contract

| Element | Copy |
|---------|------|
| Primary CTA | Inherit: “Start or restart: press Return (Start).” No new clickable control. |
| Empty state heading/body | Inherit: “Waiting for guest frame” / “The first guest frame will appear here when startup completes.” |
| Error state | Inherit: “Guest stopped: {readable fault}. Close and relaunch VirtuaSaturn to start a fresh run.” Retain detail and next step. |
| Destructive confirmation | Restart: none; Return resets the unsaved run. Close: none; perform bounded cleanup. |

## UI Considerations

Applicable states: 6 covered. The [Phase 13 guest audit](../13-vdp2-composition-and-original-graphics-play/13-UI-REVIEW.md) inspected retained public-copy initial, win, and replay PNGs: geometry/color/state match the contract; replay equals initial. Phase 14 must add actual production-view capture pixels tied to guest/frame/state identities; source inspection or raw RGB555 alone is insufficient. Capture is not scanout evidence.

| Category | Element(s) | Status | Resolution / Reason |
|----------|------------|--------|---------------------|
| not-ready/loading | Window and frame | ✅ covered | Inherit Phase 9 waiting/starting copy; do not invent a host frame. Background setup remains bounded and nonactivating. |
| complete | Guest frame and host chrome | ✅ covered | Preserve Phase 13 initial, interaction, collected, win, and replay pixels/state; collect real production-view pixels for the explicitly selected installed route. |
| fault-retained | Frame, status, input | ✅ covered | Keep the last completed frame and readable fault; clear/disable input to the faulted instance per inherited contract. |
| reset | Frame, timer, input | ✅ covered | Start edge/reset restores the guest's initial raster and state; input clearing and frame identities remain consistent with inherited semantics. |
| close | Window and instance | ✅ covered | Bounded cleanup releases timer, held input, and instance; no confirmation dialog. |
| ordinary vs automation | Window activation, responder, view | ✅ covered | Ordinary mode retains interactive behavior; automation neither activates nor takes key focus/raises a window, while any view capture uses production rendering and reports no physical scanout claim. |

### Post-check state probe

The compiled probe uses frame=media, controls=interactive-control, status=static-content; all9 rows resolve explicitly, with no unclassified/backstop item.

| Category / elements | Explicit predicate |
|---|---|
| Empty / frame | Before first completion, retain the inherited waiting state and report no fabricated frame. |
| Loading / frame,controls | In-flight startup/frame work stays bounded; controls map logical input and repeat suppression as before; no partial frame or foreground fallback. |
| Error / frame,controls | Fault retains last completed image, exposes readable bounded status and clears/disables held input; close remains bounded. |
| Populated / frame | Actual production-view capture matches independent current raw-frame pixels and identity on the explicitly selected route. |
| Long text / controls,status | Inherited objective/control/scope/fault labels wrap within minimum native size; messages are bounded known strings, no new text surface. |
| Overflow / status | Existing native bounds/wrapping remain; no new unbounded label, image-path disclosure or clipped status introduced. |

## Registry Safety

No registries, component tools, external dependencies, web UI, or new artwork. Inherit AppKit system APIs only.

## Checker Sign-Off

- [x] Dimension 1 Copywriting: inherited from Phase 9
- [x] Dimension 2 Visuals: inherit Phase 9/13; Phase 14 production-view capture pending
- [x] Dimension 3 Color: inherit Phase 9/13
- [x] Dimension 4 Typography: inherit Phase 9
- [x] Dimension 5 Spacing: inherit Phase 9/13
- [x] Dimension 6 Registry Safety: N/A — none
- [x] Dimension 7 Inventory Provenance: N/A — no design system

**Approval:** approved after independent seven-dimension check; no new visual design. Actual background production-view evidence remains required during execution.
