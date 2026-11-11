# Phase 6: Direct-load Profile and SH-2 Tracer - Context

**Gathered:** 2026-11-10
**Status:** Focused source/tool research before planning

<domain>
## Phase Boundary

Create a distinct bounded direct-RAM-load profile that executes an original
assembled master SH-2 tracer through generic instruction/bus behavior and exposes
independent guest-memory results. This starts the playable route; display,
controller, final game and host are later phases. Covers PROF-03, LOAD-01,
CORE-05 and CORE-06 without prematurely completing EVID-02 or RUN-05.
</domain>

<decisions>
## Implementation Decisions

### Profile and loader
- Keep v1.0 direct/shared profiles and their synthetic time/refusal semantics.
- Add a named original direct-RAM-load profile, not a normal Saturn boot claim.
- Use source-supported WorkRAM-H mapping. Resolve conflicting entry-address
  proposals, aliases, initialization, image bounds and stack policy from manuals
  and actual linker output before locking the API or implementation.
- Preserve opaque CPU/register ownership and copied caller data. Full request
  validation precedes mutation; define reset/load and all refusal postconditions.

### Guest execution and tools
- Retain portable strict C17/CMake/CTest and one generic decoder; no game-specific
  core paths or host writes to guest game state.
- Prefer pinned build-only GNU SH-2 assembler/linker tooling over a second
  assembler; validate a local build, opcodes, linker map and bounded binary first.
  Inspect tool/source provenance and generated-output obligations; no SDK,
  firmware, IP.BIN or protected content.
- Start with the source-supported instruction/control-flow and bus subset needed
  for the original tracer and eventual simple bitmap game. Unknown opcodes,
  addresses and alignment errors stop explicitly. Delayed branches need precise
  documented PC/slot and fault behavior before implementation.
- Specify finite work and exact consumed model ticks/stops with overflow checks;
  do not qualify hardware cycle timing or interrupt resume.

### Evidence and automation
- Independent literal guest-store/opcode expectations, fresh instances, different
  advance chunking, failed-load preservation and wrong-result/fault controls.
- Extend useful canonical and sanitizer coverage at the earliest seam; preserve
  existing evidence classes and keep tool downloads outside recurring checks.
- Tool/source facts and local observations are separate from assumptions and
  recommendations. No hardware, broad host, playability or publication claims.

### Agent's Discretion
The owner delegated coherent reversible recommendations and whole-milestone
execution. Source-supported API names, bounds, entry/linker reservations and
instruction subset may be selected after focused research and adversarial review.
Explicit rights/hardware/publication/cost stops remain unchanged.
</decisions>

<code_context>
## Existing Code Insights

### Reusable Assets
- Public opaque instance/profile/load/read/advance and typed fault structures in
  include/virtuasaturn/core.h.
- src/core.c owns two private CPU contexts and current generic diagnostic decoder;
  current 4 KiB image/memory and 256-byte mapped windows are diagnostic bounds.
- CMake/CTest, scripts/check.sh and copied installed consumer provide regression
  and relocation seams. Current authored literal encoders remain for old fixtures.

### Established Patterns
- Pointer-first errors, preflight range/overflow checks, copied admission, explicit
  unsupported capability outputs and independently expected big-endian bytes.
- Keep private execution details out of public instance observations.

### Integration Points
- Add profile-scoped state/load/memory support and generic execution extensions;
  preserve old APIs or define new entry points with explicit profile admission.
- Add source-built guest fixture and public-path test/runner integration.
</code_context>

<specifics>
## Specific Ideas

Follow research/SUMMARY.md. Branch source/tool questions independently and use a
small pattern map, then synthesize once; exact VDP2/SMPC source gates remain in
Phases 7–8. Keep reports bounded and stop at diminishing returns.
</specifics>

<deferred>
## Deferred Ideas

VDP2 output, SMPC input, final original game/AppKit host, installed playable-route
qualification, audio, CD/firmware/retail boot, full dual-CPU/SCU behavior, hardware
accuracy, broad hosts and LibFuturo adoption.
</deferred>
