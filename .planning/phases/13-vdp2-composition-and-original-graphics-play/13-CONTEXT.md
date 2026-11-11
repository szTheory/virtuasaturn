# Phase 13: VDP2 composition and original graphics play - Context

**Gathered:** 2026-11-10
**Status:** Ready for planning

<domain>
## Phase Boundary
Implement COMP01..03 and GPLAY01..03: complete copied RGB555 composition and a separate original graphics guest or explicitly named graphics variant with guest-owned interaction, ending and replay. Keep installed/background-host qualification in14. Continue headless-only with the fixture guard; no native launch.
</domain>

<decisions>
## Implementation Decisions

### Bounded composition and output
- Reuse the source-backed tuple and finite quotas from docs/graphics-profile.md and Phases11/12; no new hardware survey or timing expansion. The source-supported priority relation is RGB sprite register0 priority2 over NBG0 priority1; no new palette/blending/general layers.
- After accepted completed draw/erase/change, charge one composition pixel per eligible synthetic timestamp, within71680 pixels and468992 total transaction units. Persist cursors and counters; device continues during CPU sleep. CPU-before-device live sampling remains explicit. No hidden full-frame pass in one guest tick.
- Compose privately; publish complete bytes and monotonic identity together only on success. A fault/unsupported active configuration/limit never exposes partial successful output and preserves previous completed bytes/id. Reset/reload discard pending work and stale output. Existing copied output refusal precedence/canaries remain unchanged; profile1–3 behavior/original-game fixture remain unchanged.
- Latch/validate configuration at accepted FBCR change before ownership effects; VDP2 register writes during composition affect the next transaction, while unread NBG0 pixels sample live afterCPU. Disabled TV display yields a complete black frame; disabled NBG0 with valid sprite setup yields sprite-only output. Unsupported active tuple/palette/color modes fault before new ownership/publication; never silently treat them as disabled/RGB. Identify implemented composition/video truthfully.

### Separate original guest and independent evidence
- Select a separate explicitly named original-four-cell-graphics variant under its own fixture directory, reusing only project-authored four-cell rules. Keep original-game source/manifest untouched; new source/manifest/name owns sprites, input interaction, ending and replay. Reuse original project-owned logic only with explicit provenance, no protected assets/dependency.
- Guest owns all rules and actual VDP1 commands/patterns/control waits. Host only supplies logical input and copies/presents raw output. No fixture/digest recognition in the core, no host-side game or drawing rule.
- Use a fixed first input boundary with ample bounded initialization room (recommend2097152 ticks) and524288-tick checkpoint spacing, then prove each action/render completes within it; input times cannot depend on host clocks or frame completion. State finite whole-run envelope and compare equal schedules under regular/irregular advances. Make initial/interaction/ending/replay state visibly distinct; independent literal semantic/frame expectations and meaningful wrong-result controls required.
- Retain an independent diagnostic sequence absent from gameplay; activate composed diagnostic vectors and last-frame-after-fault/copy/reset observations. Source-built fixture/provenance admission remains strict/offline/repeat-built.

### UI and qualification boundary
- UI contract focuses on the authored guest presentation/states and existing native frame presentation constraints; no host redesign or new UI dependency. Use original procedural pixel patterns and existing copied320x224 RGB555 output. Color and shape/state should both distinguish player, target, collected and ending state; no animation requiring a new timing subsystem.
- Ordinary host use and native background adaptation belong in14. Phase13 component/semantic/raw-frame verification is headless and automatable; no routine human UAT. All rights, hardware, paid-service, publication and historical budget stops persist.

### Agent discretion
- Internal compositor layout, supported disabled tuple subset, game variant name/art/rules reuse and exact finite input cadence are reversible in-scope choices. Apply the two bounded research notes and the checked13-UI-SPEC; material new scope/authority remains an owner decision.
</decisions>

<code_context>
## Existing Code Insights
- Canonical profile4 has live word/pixel latches, job/counter state and explicit changed ownership. Existing video_frame/copy API and profile3 compositor are reusable concepts; keep profile3 cadence/gates exact.
- Existing original-game source/build/public semantic/replay tests can inform a separate named variant; current VDP1 diagnostic owns distinct overlap/row-end vectors.
- Read13-PATTERNS for exact analogs. Preserve strict manifest/vector comparison and fixture-free headless verification learned in12.
</code_context>

<specifics>
## Specific Ideas
Use independent pixels for opaque RGB black vs transparency/background, sprite overlap, display/priority disable and unsupported-active faults after a valid frame. Make graphics play visibly separate while retaining guest ownership and original provenance.
</specifics>

<deferred>
## Deferred Ideas
Installed/background-host acceptance14; audio, normalboot, broader commands/palette/blending, interrupts/cycle accuracy and extra hosts remain excluded.
</deferred>
