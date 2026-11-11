---
phase: "9"
slug: "original-game-and-appkit-play"
status: draft
shadcn_initialized: false
preset: none
created: "2026-11-10"
---

# Phase 9 — UI Design Contract

> Native macOS presentation contract for the original guest game. The locked game, input, frame, and automation choices come from [09-CONTEXT.md](09-CONTEXT.md), [09-GAME-ADVISORY.md](09-GAME-ADVISORY.md), [09-APPKIT-RESEARCH.md](09-APPKIT-RESEARCH.md), and HOST-02–05 in [REQUIREMENTS.md](../../v1.1-REQUIREMENTS.md).

---

## Design System

| Property | Value |
|----------|-------|
| Tool | none — native AppKit APIs only |
| Preset | not applicable |
| Component library | none |
| Icon library | none — no custom icon assets |
| Font | AppKit system font; no bundled font |

No `components.json`, web styling configuration, or frontend component tree is present. This phase adds an Objective-C/AppKit host around the public C API; it does not add a web stack, registry, or runtime dependency.

---

## Spacing Scale

Use the 4-point scale for host-owned layout:

| Token | Value | Usage |
|-------|-------|-------|
| xs | 4px | Icon-free inline text separation |
| sm | 8px | Label and control-legend spacing |
| md | 16px | Gap between the game image and host copy |
| lg | 24px | Window content inset |
| xl | 32px | Separation between major host groups |
| 2xl | 48px | Reserved for larger window layouts |
| 3xl | 64px | Reserved for larger window layouts |

Exceptions: the guest raster is fixed at 320×224 logical pixels; this is guest content, not a host spacing token. No touch-target exception applies.

---

## Typography

Use the native system font with exactly these four sizes and two weights. Do not bundle fonts or introduce display lettering.

| Role | Size | Weight | Line Height |
|------|------|--------|-------------|
| Body and objective | 16px | Regular (400) | 1.35 |
| Control labels | 12px | Regular (400) | 1.3 |
| Section heading | 20px | Semibold (600) | 1.2 |
| Window/game heading | 24px | Semibold (600) | 1.2 |

---

## Color

Use AppKit semantic colors so the shell follows the active macOS appearance and contrast settings. The proportions apply to host-owned chrome only; the guest owns every pixel inside the game raster.

| Role | Value | Usage |
|------|-------|-------|
| Dominant (60%) | `NSColor.windowBackgroundColor` | Window background and letterbox area |
| Secondary (30%) | `NSColor.controlBackgroundColor` | Host information and status group surfaces |
| Accent (10%) | `NSColor.controlAccentColor` | Focus cue and emphasis on the `Return (Start)` legend only |
| Destructive | `NSColor.systemRedColor` | Readable guest/host fault text only |

Accent reserved for: the native keyboard-focus cue and emphasis on the Return/Start control legend. Keep all objective, controls, and fault text legible against their semantic surfaces. Do not recolor or draw over guest pixels.

---

## Native Layout and Interaction

- Use one resizable `NSWindow` titled **VirtuaSaturn** and one production `NSView` that both presents the guest frame and accepts keyboard events as the focused responder.
- The guest frame is the primary visual anchor. Objective, control legend and
  scope are secondary exterior content; fault status takes priority when present.
- Set the initial content size to 800×560 logical points, minimum to 480×400, and maximum to 1280×960. Keep the full control and objective copy visible at the minimum size; allow it to wrap as the window narrows.
- Present only a caller-owned copy of the guest's 320×224 `RGB555_BE` frame. Preserve its 10:7 aspect ratio, fit it inside the available image area, use nearest-neighbor interpolation, and letterbox unused space. The host must not draw game characters, score, progress, win state, or substitute frames.
- Keep the objective, complete key map, silence/direct-load scope, focus cue, and fault status outside the 320×224 guest image. Do not overlay host text or controls on guest pixels.
- Make the view accept first-responder status. Map Left/Right to movement, Space to guest A, and Return to guest Start. Ignore key-repeat as a new press; clear every held key on window focus loss and on reset/reload at the documented guest input-sampling boundary.
- Show the native keyboard-focus indicator around the game target. On focus loss, release held logical input and show a concise status that keyboard focus was lost; do not imply that guest execution paused.
- Keep pacing, scaling, event dispatch, and frame conversion in the host. Close invalidates the pacing timer, clears held input, releases the instance, and exits within the bounded shutdown path. No close confirmation is needed.
- Use static native labels for loading and errors; no custom artwork, decorative animation, sound, or motion flourish.
- On a fault/error transition clear held logical input and disable further
  input dispatch to the faulted instance; retain the readable relaunch guidance.

### Required exterior copy

Keep these three signals visible outside the guest raster:

1. **Objective:** “Collect all three tokens: move to each token, then press Space (A).”
2. **Controls:** “Left / Right: move · Space (A): collect · Return (Start): restart.”
3. **Scope:** “Silent, direct-loaded guest; firmware and CD boot are outside this route.”

---

## Copywriting Contract

| Element | Copy |
|---------|------|
| Primary CTA | “Start or restart: press Return (Start).” Use as keyboard guidance; a separate clickable button is not required. |
| Empty state heading | “Waiting for guest frame” |
| Empty state body | “The first guest frame will appear here when startup completes.” |
| Error state | “Guest stopped: {readable fault}. Close and relaunch VirtuaSaturn to start a fresh run.” Preserve the useful fault detail and next step. |
| Destructive confirmation | Restart run: no confirmation. Return (Start) immediately resets this short, unsaved guest run, as specified by the guest game contract. |

---

## UI Considerations

Applicable state considerations resolved: 6 covered, 0 backstop, 0 unresolved.

| Category | Element(s) | Status | Resolution / Reason |
|----------|------------|--------|---------------------|
| empty | Guest-frame media | ✅ covered | Before the first valid frame, show the documented waiting copy in the image area; never substitute host-drawn gameplay. |
| loading | Guest-frame media, keyboard controls | ✅ covered | Show “Starting VirtuaSaturn…” while setup is in progress; enable mapped input after the instance and focused responder are ready. |
| error | Guest-frame media, keyboard controls | ✅ covered | Show the readable fault and relaunch step from Copywriting Contract; preserve the fault status until close. |
| populated | Guest-frame media | ✅ covered | Show the current copied 320×224 guest frame with nearest-neighbor scaling and letterboxing. |
| overflow | Host objective/control/scope copy | ✅ covered | Wrap complete copy within the resizable layout; do not clip or silently truncate it. |
| long-text | Fault and status labels | ✅ covered | Wrap long readable fault detail and keep the next step visible; do not use ellipsis as the only fault message. |

Forms, collections, navigation, and partial-data states are not present in this single-window host. Guest score, progress, terminal state, and restart visuals remain guest-authored pixels.

---

## Registry Safety

| Registry | Blocks Used | Safety Gate |
|----------|-------------|-------------|
| shadcn official | none | not applicable — no shadcn design system |
| Third-party registries | none | not applicable — AppKit system APIs only |

---

## Verification Boundary

Automate synthetic press/release through the production `NSWindow` / responder path and capture the production `NSView` bitmap. Assert guest memory and raw guest frames separately from the captured view. These checks establish software event routing and software rendering only; physical keyboard delivery, monitor scanout, and Saturn hardware behavior remain unobserved. No human UAT is needed for the observable software path.

---

## Checker Sign-Off

- [ ] Dimension 1 Copywriting: PASS
- [ ] Dimension 2 Visuals: PASS
- [ ] Dimension 3 Color: PASS
- [ ] Dimension 4 Typography: PASS
- [ ] Dimension 5 Spacing: PASS
- [ ] Dimension 6 Registry Safety: PASS
- [ ] Dimension 7 Inventory Provenance: N/A — no design system is installed

**Approval:** Independent checker approved with non-blocking hierarchy and
typography flags; the focused amendments above address both and clarify fault
input clearing. See [09-UI-CHECK.md](09-UI-CHECK.md).
