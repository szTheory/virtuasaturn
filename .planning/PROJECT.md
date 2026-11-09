# VirtuaSaturn

## What This Is

VirtuaSaturn is a new Sega Saturn emulator for people who want faithful play and for developers integrating a portable deterministic core. It will make support claims against named machine, firmware, area, video timing, media, peripheral, build and evidence profiles. There is no emulator implementation or qualified profile yet.

## Core Value

Run Saturn software faithfully through one deterministic machine whose behavior and host integration can be independently verified.

## Requirements

### Validated

None yet — implementation, correctness and adopter value remain unvalidated.

### Active

- [ ] Select a small first machine and boot profile with explicit evidence limits.
- [ ] Establish a portable C core and host contract, with bounded execution and defined refusal behavior.
- [ ] Run original or rights-reviewed diagnostics through a headless runner and independent installed consumer.
- [ ] Separate guest-time, semantic progress, raw video and raw audio evidence.
- [ ] Model disc-sector delivery, logical input and backup ownership without host nondeterminism.
- [ ] Evaluate LibFuturo against real Saturn requirements before adoption.
- [ ] Grow toward a playable rights-cleared Saturn path, then broaden measured compatibility and performance.

### Out of Scope

- Broad retail compatibility in the first proof — subsystem and interaction evidence must accumulate first.
- Automatic ST-V, V-Saturn/Hi-Saturn, all-region, all-peripheral or MPEG qualification — separate profiles need evidence.
- Stable public ABI, mandatory LibFuturo dependency and JIT in the first proof — premature commitments.
- Protected content redistribution or physical hardware use without documented permission — explicit owner stops.

## Context

The owner selected the working name VirtuaSaturn; this is not trademark clearance. Existing Saturn emulators already serve users. A clean deterministic API, inspectable evidence and deliberate LibFuturo fit are candidate adopter benefits, not established market differentiation.

Bootstrap documents are dated research inputs, not frozen specifications. The initial research must compare credible options and include an adversarial pass. Saturn's dual SH-2s, SCU, VDP1/VDP2, SCSP and sound CPU, SMPC and CD subsystem require interaction evidence; isolated instruction or frame hashes cannot establish whole-machine accuracy. Area/firmware admission and NTSC/PAL timing are distinct.

The dated LibFuturo review describes an experimental C source API with no Saturn profile and unresolved disc streaming/swap and time/output mappings. Reinspect its current contract before implementation relies on it. No shared API changes or adoption are authorized solely by a compile.

## Constraints

- **Language:** Owner prefers portable C. Select edition and build tools from host evidence; Rust/C++ require a concrete unmet need.
- **Architecture:** One deterministic instance; host owns clocks, files, physical input, presentation and durable storage. Parsing remains outside the machine where practical.
- **Security:** Bound malformed media and metadata processing; define failed-operation postconditions before API freeze. API boundaries are not a sandbox.
- **Dependencies:** Small justified tree with capability, maintenance, portability, security, license and copied-code provenance reviewed.
- **Evidence:** Separate source facts, observations, reports, measurements, inferences, recommendations, decisions and unknowns. Comparison with another emulator is not hardware truth.
- **Rights/privacy:** No private context, protected firmware, games, saves or SDK assets in tracked artifacts or public CI without documented authority.
- **Authority:** Follow AUTONOMY.md. Local reversible work continues; license, visibility, first publication, release channel, paid services and hardware use retain explicit stops.
- **Performance:** Measure named correct workloads and CI critical path before optimization; no invented speed or compatibility claims.

## Key Decisions

| Decision | Rationale | Outcome |
|----------|-----------|---------|
| VirtuaSaturn working name | Owner selection | Accepted direction; clearance unknown |
| Portable C starting point | Owner portability preference | Edition/toolchain pending evidence |
| Canonical deterministic core; explicit host boundary | Owner architecture direction | Accepted; interface pending validation |
| LibFuturo consideration from initial design | Owner integration direction | Adoption and extensions pending real consumer proof |
| Autonomous routine local work | Owner policy | Explicit stops preserved in AUTONOMY.md |
| Standard phase granularity | Reversible initialization default | Revisit if slices become too broad |
| First milestone scope | Authored direct-diagnostic machine and independent installed-consumer proof; small enough to verify without protected assets | Reversible default from research synthesis; no retail boot claim |
| License, visibility, publication and release channel | Material owner choices | Open; no publication authorized |

## Evolution

At phase transitions, move verified requirements to Validated with evidence; move invalidated requirements to Out of Scope with reasons; add new requirements and decisions; update this description if reality changes. At milestone boundaries, review every section, core value, deferred scope, roadmap, lessons and current evidence. GSD milestone numbers are separate from software versions.

---
*Last updated: 2026-11-09 after initialization context synthesis*
