# Phase 11: Graphics profile and diagnostic seam - Context

**Gathered:** 2026-11-10
**Status:** Ready for planning

<domain>
## Phase Boundary
Deliver executable profile discovery, preserved-profile baselines and a reproducible original diagnostic through public calls. Drawing assertions activate in Phase 12; composition/play in Phase 13. Owner-approved autonomous scope and reversible defaults apply without new acknowledgments.
</domain>

<decisions>
## Implementation Decisions

### Profile and compatibility
- Add profile 4, a named direct-load VDP1 graphics profile, sharing canonical CPU/SMPC/VDP2 helpers. IDs 1–3, numeric enum values, old refusals, frame cadence and original-game fixture remain unchanged.
- Public typed discovery identifies synthetic time, finite tick/device/list/pixel bounds, unavailable audio/firmware/disc/retail routes and current implementation stage. Do not advertise future drawing as implemented during Phase 11.
- Preserve caller storage on host refusals. Profile-4 drawing faults retain the last completed frame and identity. Reset/reload clear pending work and stale output.

### Source-backed admission for subsequent implementation
- Use the exact source facts in 11-LIFECYCLE-RESEARCH.md: normal 16-bpp framebuffer, explicit PTMR=1, separate FBCR=2 erase-front then FBCR=3 change after completed draw/erase; idle PTMR=0. Only aligned word register access; reject register byte/long accesses, unsupported values and illegal transitions deterministically.
- Reset/load initialize buffers/registers deterministically as model policy. TVMR=0; 512x256 drawing surfaces with 320x224 visible output. Admit bounded erase rectangles and sequential normal RGB sprites plus END, no branches/flips/blending/palette. Command ECD=0/SPD=0 and mode 5; distinguish 0000 transparency, 8000 opaque black and 7fff row end code.
- EDSR CEF/BEF use only documented bits, with the synthetic completion policy explicitly named. No new general timing/interrupt subsystem.
- Phase 13 uses SPCLMD=1, SPTYPE=0, sprite priority 2 and NBG0 priority 1, with other layers/color calculations inactive. Unsupported active tuples fault before new publication; disabled output is explicit.

### Bounded ordering and publication
- One synthetic timestamp applies due input, SMPC completion, at most one CPU attempt, then at most one resumable device work unit. Device reads observe live memory after that CPU write. Each command word, source read, pixel write, erase pixel or composition pixel is explicitly charged; zero ticks perform zero work.
- Device work drains while CPU sleeps; WAITING requires quiescent device state. CPU attempts and device work have separate counters. Keep the 4096-tick call cap and at most 4096 device units per call. Freeze finite per-list command/pixel/transaction caps in the public contract before implementing the engine.
- Persist device cursors across calls. Stage composition privately and publish bytes plus identity only after completed accepted change/composition. Never expose partial successful output or increment identity on a fault.
- Guest waits can use documented finite synthetic-work delays where hardware status has no erase/composition busy bit; do not invent hardware register bits. Model policies must remain distinct from manual facts.

### Diagnostic and evidence
- Build a separate original vdp1-diagnostic using existing offline GNU tools and twice-build provenance path. Phase 11 executes public load/advance/read baseline markers and retains separately authored literal lifecycle/pixel vectors for Phase 12, with honest inactive drawing status.
- Preserve v1.1 fixtures; no fixture-name/digest recognition in the core. Include meaningful refusal/boundary controls and independent expectations.
- Focused headless checks only until AppKit activation is background-safe. Historical allowances remain closed. No new runtime dependency or protected assets.

### Agent discretion
- Exact API names, finite caps and artifact layout are reversible implementation details within these decisions; document and test them. Apply adversarial resolutions in 11-ADVERSARIAL.md. No new rights, cost, publication or scope authority is inferred.
</decisions>

<code_context>
## Existing Code Insights
- Reuse src/core.c direct-load CPU/SMPC and VDP2 helpers, include/virtuasaturn/core.h copied API, CMake fixture/test patterns and scripts/build_sh2_tracer.py offline provenance.
- Preserve publish_vdp2_frame and profile-3 accounting paths; use shared predicates where they retain exact old behavior.
- Headless baseline selected existing contracts passed in 12.18 seconds (build/graphics-headless/Testing/Temporary/LastTest.log); no AppKit application was launched.
</code_context>

<specifics>
## Specific Ideas
Use an independent diagnostic sequence absent from gameplay and literal red/green/black/transparency/overlap vectors. Consult the three bounded Phase 11 research/review notes; the approved milestone synthesis remains authoritative.
</specifics>

<deferred>
## Deferred Ideas
Broader sprites, palette, blending, timing/interrupts, audio, normal boot, LibFuturo adoption and extra hosts remain outside this milestone. Drawing and composition are scheduled work, not Phase 11 completion claims.
</deferred>
