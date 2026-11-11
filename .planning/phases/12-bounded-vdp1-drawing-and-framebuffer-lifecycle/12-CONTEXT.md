# Phase 12: Bounded VDP1 drawing and framebuffer lifecycle - Context

**Gathered:** 2026-11-10
**Status:** Ready for planning

<domain>
## Phase Boundary
Implement DRAW-01..05 in canonical profile 4: VDP1 bus admission, resumable normal RGB drawing, explicit manual framebuffer lifecycle, finite real device work and deterministic faults. Activate retained independent drawing/lifecycle vectors. Phase 13 owns VDP2 composition, complete public frames and separate graphics gameplay. No native launch yet.
</domain>

<decisions>
## Implementation Decisions

### Reuse settled contract
- The Phase 11 context and authoritative docs/graphics-profile.md freeze the source-backed control tuple, one-device-unit/timestamp policy, category/transaction caps, ordered CPU/device access and deterministic initialization. Preserve profiles 1–3 and the original-game fixture exactly.
- No repeated hardware survey or timing expansion. Use TVMR=0, PTMR=0/1, FBCR=2 erase current front after END then FBCR=3 change after erase; word-only register accesses. Unsupported values/directions/widths and illegal pending transitions fault before side effects.
- Sequential command tables at VRAM offset 0 use normal RGB mode5/CMDPMOD0028 and END8000 with validated unused words, complete source ranges/dimensions and nonnegative fully fitting coordinates. Handle 0000 transparency, 8000 opaque black and second 7fff row-end separately from command END.

### Real bounded engine
- Persist phase/cursor, command word latch, pending source/write and erase position across calls. Due input -> SMPC -> at most one CPU attempt -> at most one device work unit; CPU fault prevents that tick's device work. Live reads see the CPU write that precedes them.
- Charge every fetched command word, source read, destination write and erase pixel, including invalid work already performed. CPU and device counters remain separate; retain category/transaction counts across draw/erase/change. Administrative transitions must be bounded constant work.
- Device jobs continue while CPU sleeps. WAITING requires no pending input/SMPC/device work. Zero ticks do nothing; whole requested budget overflow preflight remains atomic. Idle does no drawing. Reset/reload clear buffers, registers, cursors, status, faults and counters.
- Append typed graphics fault kinds without renumbering old enums. Async device faults must not invent valid CPU PC/opcode attribution. Sticky faults prevent future device progress until reset/reload; partial back/erase work never becomes a new successful frame.

### Observation and Phase 13 seam
- Use a narrowly admitted source-backed READ of the CPU drawing framebuffer through existing guest/public diagnostic memory reads to observe literal VDP1 words after END. The archival source pin in 12-ENGINE-RESEARCH.md establishes relative 080000..0bffff / canonical05c80000..05cbffff, CPU drawing surface only. No arbitrary public mutator or fixture recognition.
- Raw diagnostic memory can expose current machine memory; it is explicitly separate from completed host frame output. Assert CPU drawing-buffer ownership across erase/change, not only counters.
- Phase 12 changes front/back ownership on accepted completed change; it does not compose or publish a host frame. vs_instance_copy_video_frame remains NOT_READY and preserves storage. Phase 13 adds bounded staged composition and atomic bytes/identity publication, retaining prior valid output on any fault. Do not implement a fake composition pass in Phase 12.
- Expose drawing stage/availability truthfully and retain composition/video unavailable. Update profile-4 stage assertions as scheduled capability evolution; profiles1–3 preservation assertions stay unchanged. No invented hardware erase/composition busy bits; guest waits use finite documented synthetic delays. A copied typed diagnostic state query is permitted only if necessary to observe real ownership/progress, never as a success oracle by itself.

### Diagnostic, robustness and review
- Activate retained literal surface/lifecycle expectations through independently authored guest sequences and public reads; include a sequence absent from future gameplay. Keep expected literals independent of renderer/generator and deliberately wrong expectations sensitive.
- Exercise malformed tables, boundary widths/alignment/addresses, max and exhausted category/transaction limits, tiny/irregular partitions, CPU sleep and mutation of not-yet-consumed pattern/command words, reset during work and illegal early/duplicate control writes.
- Reuse the existing offline provenance builder, strict malformed/duplicate-key handling and bounded runner. Keep source/product identities current without new dependencies/assets. Focused headless checks only; no canonical/native app test until automation is background-safe. No routine human UAT is needed.

### Agent discretion
- Internal struct/helper layout, exact copied observation fields and plan slices are reversible choices within these constraints. Resolve ordinary implementation gaps autonomously; material scope/rights/cost or historical allowance changes retain owner stops.
</decisions>

<code_context>
## Existing Code Insights
- Profile4 canonical direct-load predicate, typed work metadata/preflight and sleeping pending input/SMPC scheduler exist from Phase11. Add device work to the same canonical machine.
- Existing tests/graphics_profile_contract.c, graphics_work_overflow.c and vdp1_diagnostic_contract.c are early feedback seams; retain old-profile preservation owners in docs/graphics-profile.md.
- Existing original diagnostic source/manifest/expected-vectors and strict offline admission are the fixture/provenance seam. Use 12-PATTERNS.md for concrete analogs.
</code_context>

<specifics>
## Specific Ideas
Literal vectors distinguish 8000 black vs0000 transparency, red/green and second-source overlap, second endcode row termination, END vs switch, live not-yet-read mutation and ownership/erase. Keep public composition assertions pending13 honestly.
</specifics>

<deferred>
## Deferred Ideas
Composition/play phase13, installed/background-host acceptance14; broader commands, clipping, palette, blending, cycle timing/interrupts, audio, normal boot and extra hosts remain excluded.
</deferred>
