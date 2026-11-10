# Phase4: Bounded Media and Refusal-Safe Lifecycle - Context

**Gathered:** 2026-11-10
**Status:** Ready for planning
**Selection mode:** Owner-authorized reversible defaults within current milestone, no new owner decision.

<domain>
## Phase Boundary
MEDIA-01/02/03 and SAVE-01: real bounded copied native media descriptor/request/result data, lifecycle identity and explicit unsupported persistence. No guest CD device, filesystem format parser, retail media/boot, protected asset or hardware use.
</domain>

<decisions>
## Implementation Decisions
### Native authored-data channel
- Use the shared diagnostic profile's host-native channel; preserve legacy direct profile behavior and require explicit unsupported-profile refusals where appropriate. One canonical instance implementation, no parallel emulator or callback service.
- Copy up to4 authored track descriptors, total256 logical sectors, fixed2048 bytes per sector, up to4 sectors/8192bytes per request, one outstanding request and one bounded result buffer. These are synthetic profile bounds, not Saturn sector-format claims. Exact layout/range/status names remain planner discretion.
- Use a16-byte opaque media ID, core-owned mount generation and monotonic per-instance request IDs. Host ID is correlation, not a content digest, rights grant or authentication claim. No global mutable ticket state or host-clock IDs.
- Core actually copies supplied response bytes into owned storage and a public read copies them to caller storage. Refused data never replaces ready data/pending state. Host I/O/parsing stays outside; no guest visibility or CPU stall is fabricated. Serialized native calls establish deterministic ordering and consume zero guest time.
### Transactional lifecycle
- Reset and successful diagnostic load preserve mounted descriptor/identity while invalidating pending/ready sector work. Never rewind request tickets or use wrapping reset_generation as a stale-response token.
- Eject is idempotent when absent; successful eject/replacement invalidates old work, even replacement with same host ID. Full failed replacement preserves all previous media/guest/input/SCU/pending/output state. Validate counters before mutation; exhaustion refuses without wrap.
- Distinguish media identity, generation and exact request ticket/range in response admission. Reject stale/duplicate/wrong-size/missing/unsupported and malformed/range/overflow cases with explicit typed postconditions.
### Unsupported persistence
- Declare distinct real backup import/export and whole-machine snapshot capture/restore entrypoints. Valid calls return VS_UNSUPPORTED, preserve instance and every caller byte/size/result output. Required invalid pointers may return VS_INVALID_ARGUMENT, likewise without mutation. No fake empty-save or snapshot success/capability is allowed.
- Durable writes remain host responsibility; no actual backup/snapshot format or protection bypass is introduced.
### Verification and dependencies
- Existing C17/libc, strict CMake/CTest and sanitizer command; no new package/framework/parser. Original sector patterns and source/recipe/rights/independent expected bytes recorded locally; no external fixture.
- Public-header native tests exercise actual copied data, descriptor lifetime, every refusal/lifecycle, result sentinels, and matched-peer continuation including active input/SCU schedules. Extend existing private overflow seam only for unreachable counter limits; no public test setter.
- Preserve all Phase1–3 legacy/shared/runner/classifier/privacy/partial-evidence regressions. Retain useful media tests in canonical command. No human UAT is needed for observable paths; hardware/CD/retail/storage durability remains unqualified.
### the agent's Discretion
Concrete names/statuses, track range grammar, read-consumption rules, helpers and fixture/test layout are reversible. Prefer one compact vertical plan if coherent, not multiple paperwork slices. Distinguish source facts, recommendations and selected model policy.
</decisions>

<code_context>
## Existing Code Insights
### Reusable Assets
Opaque instance, independent CPU/memory, full-request preflight, shared profile and typed outcomes; public C tests and private include-core overflow regression; canonical local/native/sanitizer checks.
### Established Patterns
Copied content, bounds by subtraction/checked arithmetic, complete validation before commit, preserved outputs and continuation, no core I/O or clocks.
### Integration Points
Extend public header/core and lifecycle clear helper without rewinding existing reset_generation policy or new monotonic tickets. Add native media/persistence contract tests and accurate API/profile docs. No runner protocol is needed for this native channel proof.
</code_context>

<specifics>
## Specific Ideas
Independent research converges on native request/data flow rather than a pretend CD register bridge. A2048-byte block policy replaces the researcher's16-byte-only proposal to exercise representative bounded copies; it does not adopt a hardware format. Exact schema is planner work, no cross-agent naming delay.
</specifics>

<deferred>
## Deferred Ideas
Guest CD command/data/device behavior, full formats/sector errors/audio/TOC, durable backup and snapshots, retail boot/playability, hardware measurement and LibFuturo adoption. Phase5 independently installs/relocates/consumes the delivered native seam. Publication/license stops remain.
</deferred>
