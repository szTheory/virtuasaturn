# Phase 7: Guest-configured VDP2 Frames - Context

**Gathered:** 2026-11-10
**Status:** Ready for planning after exact source-gate disposition

<domain>
## Phase Boundary

Deliver VIDEO-02/03/04: guest-written admitted NBG0 bitmap state produces a
copied 320×224 RGB frame through the public deterministic C API. This phase
adds raw output, not a host frontend; AppKit remains Phase 9.
</domain>

<decisions>
## Implementation Decisions

### Guest-owned output
- Use one source-supported 512×256 direct-color bitmap and zero-scroll visible
  crop. The guest initializes registers, cycle patterns and pixels; host code
  neither supplies favorable state nor draws a substitute frame.
- Resolve exact bank/size/register facts in the focused research and adversarial
  disposition before implementation; never treat a proposed numeric value as
  source evidence. Distinguish model reset from hardware reset.
- Keep profiles 1/2 unchanged in meaning; admit new VDP2 behavior only in
  profile 3, with explicit unsupported modes, addresses and access widths.

### Copied API and time
- Expose fixed dimensions, pixel format, row stride and frame identity in
  caller-owned storage. Validate every required pointer and complete buffer
  capacity before publication; every refusal preserves state and all outputs.
- Use a fixed cumulative attempted-dispatch boundary independent of advance
  call chunking. Model frames and display transition policy are synthetic,
  without hardware cycle, V blank, NTSC/PAL or physical scanout claims.
- Reset and successful reload clear device/output state; invalid reload does
  not. Define blank versus unavailable and unsupported behavior explicitly.

### Independent evidence
- Reuse the pinned offline GNU SH-2 builder for an original display fixture.
  Check geometry, first/last visible coordinates, backing stride/crop, RGB
  bit/byte order, blank/reset and unsupported paths using independent literals.
- Begin public and installed API checks now and retain canonical native and
  sanitizer regressions. Final full playable-route qualification stays Phase 10.
- Keep records concise and additive, with one authoritative API/provenance
  record per topic. Reuse useful passed checks for documentation-only edits.

### the agent's Discretion
- Choose reversible names, exact frame quantum, immutable output representation
  and test organization consistent with the source gate and existing API.
- Whole-milestone owner delegation accepts evidence-supported reversible
  recommendations; no repeated phase or routine implementation approval.
</decisions>

<code_context>
## Existing Code Insights

### Reusable Assets
- `07-PATTERNS.md` maps the existing copied operations, decoder bus, reset and
  advance seams; offline GNU tools and original SH-2 fixture builder exist.
### Established Patterns
- Portable C17, opaque instances, full-span preflight, typed guest faults,
  atomic public refusals, bounded CTest and canonical local check.
### Integration Points
- `include/virtuasaturn/core.h`, `src/core.c`, original fixture, public tests,
  CMake and installed consumer; no frontend implementation in this phase.
</code_context>

<specifics>
## Specific Ideas

Research questions were split into exact VDP2 facts and codebase/API seams;
the focused adversarial check resolves remaining numeric ambiguities. This is
the autonomous smart-discuss contract under the owner's accepted-default
delegation, not a new owner preference or hardware qualification.
</specifics>

<deferred>
## Deferred Ideas

SMPC, final game/AppKit and final installed qualification follow in Phases 8–10.
Broader VDP2, VDP1, audio, firmware/CD boot and hardware timing remain deferred.
</deferred>
