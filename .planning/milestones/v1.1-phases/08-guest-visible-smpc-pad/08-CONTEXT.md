# Phase 8: Guest-visible SMPC Pad - Context

**Gathered:** 2026-11-10
**Status:** Ready for planning; execution depends on completed Phase 7

<domain>
## Phase Boundary
Deliver INPUT-02/03/04: actual guest INTBACK commands observe one standard pad
and cause guest memory/pixel changes for deterministic press, hold and release.
</domain>

<decisions>
## Implementation Decisions
### Exact peripheral transaction
- Follow the minimal peripheral-only transaction in `08-ADVERSARIAL.md` and
  `08-SMPC-RESEARCH.md`: one port-1 digital pad, port 2 zero-byte mode; no RTC,
  system-status data, interrupts, multitap or continuation is implemented.
- Follow the primary command order: wait for SF clear, write SF=01, write
  IREG0/1/2 parameters, then COMREG=10; poll SF for completion.
- Byte-wide odd registers use the documented `0x201000xx` view. Treat any
  canonical alias admission separately as a source-supported bus/model choice.
- Keep active-high public logical buttons separate from the active-low SMPC
  report; do not reuse the diagnostic latch as a substitute device.

### Deterministic input and command policy
- Extend the existing bounded copied absolute input schedule to profile 3;
  preserve profile 2 ordering and validated behavior.
- Apply events before CPU at the same cumulative tick. At admitted COMREG issue
  latch logical buttons, become busy, and complete before the next tick's CPU
  work after that tick's input events. Completion uses the issue snapshot.
- This one-tick delay, reset-disabled status and absent IRQ are explicit model
  policy, not measured SMPC timing. Busy/invalid commands and malformed accesses
  stop explicitly without partial device mutation. Reset/reload clears all
  scheduled/latched/command state; refused calls preserve state and outputs.
- Unsupported commands/parameters/continuation must be observable; never fake a
  supported response or substitute host writes to guest gameplay state.

### Causal evidence
- Original source-built guests configure VDP2, issue/poll INTBACK and write
  semantic results/pixels themselves. Independent expectations check every pad
  bit and distinct press, hold, release/no-input behavior.
- Compare fresh instances and uneven advance chunking at identical cumulative
  input boundaries, including same-time issue/completion events and reset.
- Extend useful public/installed tests early; final qualification stays Phase 10.
  Keep records additive and reuse Phase 7 seams without repeating old audits.

### the agent's Discretion
- Reversible implementation names, exact fault classification and compact
  original guest/test organization; source evidence and atomicity remain binding.
- The owner delegated whole-milestone recommendations and local work; routine
  policy choices within this contract require no new acknowledgment.
</decisions>

<code_context>
## Existing Code Insights
### Reusable Assets
- Existing input queue, copied public C operations, private generic decoder,
  cumulative advance and original offline GNU fixture builder.
### Established Patterns
- Profile-gated devices, complete operand preflight, explicit guest faults,
  independent semantic/public frame checks and bounded native/sanitizer suites.
### Integration Points
- `08-PATTERNS.md` maps the current input/bus/reset seams; Phase 7 supplies raw
  frames, and Phase 9 supplies the game/AppKit frontend.
</code_context>

<specifics>
## Specific Ideas
Research and independent adversarial inspection resolved the minimal command
and conditional SR/report layout. This context records autonomous reversible
policy, separately from those primary source facts and hardware unknowns.
</specifics>

<deferred>
## Deferred Ideas
Other SMPC commands/peripherals, hardware timing/IRQ, physical input and broader
system behavior remain outside this profile; game/AppKit follows in Phase 9.
</deferred>
