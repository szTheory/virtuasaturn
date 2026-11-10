# Phase 9 Research Synthesis

Use the original four-cell collection game recommended in
[09-GAME-ADVISORY.md](09-GAME-ADVISORY.md). Its explicit edge/conflict/restart
rules are recorded in CONTEXT; all gameplay, visible rectangles and semantic
state stay in the guest. This small route satisfies the selected objective
without guest hardware timers, external assets or host game logic.

[09-APPKIT-RESEARCH.md](09-APPKIT-RESEARCH.md) records official Apple APIs for
native event delivery, focus loss, actual view capture, nearest-neighbor
presentation and bounded timer/window shutdown. AppKit remains an isolated host
consumer; portable C17 stays dependency-free. Code must use the completed Phase
8 SMPC contract, not the older diagnostic latch description.

## Validation Architecture

Bounded public guest semantics/raw-pixel checks precede actual native responder
and view-capture automation. The same guest/event schedule must survive uneven
advance chunks and varied host render/pacing policy. Native capture establishes
software rendering only, not physical input/scanout or Saturn timing. Retain
manual source/provenance review separately from automated observations; original
local content does not grant publication/license authority.
