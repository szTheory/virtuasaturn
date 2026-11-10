# Phase 9: Original Game and AppKit Play - Context

**Gathered:** 2026-11-10
**Status:** Ready for planning; execution depends on Phases 7–8

<domain>
## Phase Boundary
Deliver one original silent guest game with visible objective, terminal outcome
and guest-readable restart, presented and automatically exercised through the
actual native AppKit window/view/responder. Complete final-game EVID-02 and
PLAY-02/03, HOST-02/03/04/05; installed qualification follows in Phase 10.
</domain>

<decisions>
## Implementation Decisions
### Original guest game
- Follow `09-GAME-ADVISORY.md`: a four-cell collectible lane. Start at cell 1;
  collectibles occupy 0, 2 and 3. Left/Right press edges move one cell, clamped
  to the lane; A collects only at the matching cell; three collected signals
  wins. Start press edge restarts fresh guest state, including after winning.
- All rules, edge detection, movement, collection/collision, progress, terminal
  and restart state live in SH-2 code/RAM. The guest writes all visible game
  rectangles and progress/terminal markers through its own VDP2 state.
- Define simultaneous controls deterministically: opposing directions cancel;
  process movement before collection; Start edge takes priority. Held buttons
  cause one edge action, and held Start never repeatedly restarts.
- Keep a declared guest semantic record for independent observations. Add only
  exact source-grounded generic instructions needed by the original game, with
  literal opcode/operand tests; no fixture-specific core hooks.
- Reuse pinned offline GNU tools and original project-authored source/data only.
  Final manifest records source/tool identity, image/layout, build recipe,
  component provenance/local-use status and independent expectations. This
  establishes the original local route, not publication or license clearance.

### Native presentation and controls
- Isolate Objective-C/AppKit host code from portable C17. No SDL/runtime
  dependency; use public package declarations only and prepare copied consumer
  sources for the later relocated build.
- Present copied RGB555 frames with nearest-neighbor scaling and letterboxing.
  Host conversion/presentation contains no guest drawing or gameplay rules.
- Window title identifies VirtuaSaturn; external UI explains the objective,
  Left/Right, Space/A and Return/Start mappings, silence and direct-load scope.
  Standard native typography, readable contrast and a clear focused-game target
  suffice; the guest owns score/outcome visuals inside its frame.
- Map key down/up to bounded logical input; ignore key-repeat as a new press.
  Clear held keys on focus loss and reset/reload at the documented sample
  boundary. Close invalidates pacing and frees the instance with bounded exit.
- Keep render/pacing/scaling outside deterministic guest work. A timer requests
  a fixed finite amount of guest work; it is not a guest hardware clock.

### Software automation
- First run a bounded public-C fixed-input route with independent initial,
  move/collect, wrong-cell/duplicate, hold, win and restart memory/pixel vectors.
- Then synthesize key down/up through the production application/window/
  responder route and capture the actual NSView bitmap, independently checking
  guest progress/raw frames, capture pixels, focus clearing, restart and close.
- Vary rendering/pacing/scaling while holding guest events and requested guest
  time constant. Assert identical guest state/raw frames across fresh instances
  and chunking; surface launch/fault/capture/timeout failures explicitly.
- Physical keyboard delivery, monitor scanout and Saturn timing remain
  unobserved. Exhaust useful software automation; no owner UAT is required for
  what this route can observe reliably.

### the agent's Discretion
- Reversible game title, exact guest layout/colors, native layout and host file
  organization consistent with the checked UI contract and public boundaries.
- Whole-milestone delegation accepts source-supported reversible defaults.
</decisions>

<code_context>
## Existing Code Insights
### Reusable Assets
- Offline GNU fixture builder/linker/provenance, generic C17 decoder, profile-3
  raw frame copy and Phase 8 public logical input/SMPC command path.
### Established Patterns
- Bounded public contracts, independent literal oracles, native/sanitizer
  canonical check, installed public consumer and failure-sensitive process harness.
### Integration Points
- Original guest fixture, public game contract, isolated AppKit consumer and
  actual responder/view integration; no frontend currently exists.
</code_context>

<specifics>
## Specific Ideas
Independent AppKit primary-source research and game/adversarial advice are in
`09-APPKIT-RESEARCH.md` and `09-GAME-ADVISORY.md`. Keep plans and records small,
additive and evidence-focused; retain required code/security/goal/UI reviews.
</specifics>

<deferred>
## Deferred Ideas
Installed relocated AppKit/game qualification is Phase 10. Firmware/CD boot,
audio, broader Saturn accuracy, additional hosts, hardware input/scanout,
publication, license and release remain outside this local milestone authority.
</deferred>
