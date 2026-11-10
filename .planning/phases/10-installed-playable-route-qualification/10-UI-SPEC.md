---
phase: "10"
slug: "installed-playable-route-qualification"
status: inherited
---

# Phase 10 — Installed Native UI Contract

The production design is unchanged. Inherit the complete checked
[Phase 9 UI contract](../09-original-game-and-appkit-play/09-UI-SPEC.md) and its
[independent disposition](../09-original-game-and-appkit-play/09-UI-CHECK.md).
Do not duplicate or modify game layout/rules/chrome for the installed route.

The additional acceptance seam is packaging parity: copied production sources
built against the relocated public C package must open the actual native window,
deliver synthetic events through the real responder, capture that same view,
preserve focus/error/reset/close behavior, and produce the independently expected
guest state/raw pixels. Compare capture geometry/colors separately from raw
determinism. No source/build fallback, fake host or silent required GUI skip.

The Phase 10 UI review assesses this installed parity and reuses unchanged
Phase 9 design evidence. Physical keyboard delivery/monitor scanout stay
unobserved; there is no new design-system, asset or dependency choice.
