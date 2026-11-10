# VirtuaSaturn

## What This Is

VirtuaSaturn is a new Sega Saturn emulator for people who want faithful play and for developers integrating a portable deterministic core. It will make support claims against named machine, firmware, area, video timing, media, peripheral, build and evidence profiles. The native C17 core executes an original bounded SH-2 diagnostic through copied images and guest-memory observations on one macOS arm64 environment. A separate shared diagnostic profile now executes two SH-2 contexts, a bounded source-supported WorkRAM-H to VDP1-VRAM transfer and guest-observed logical input. The shared profile also exposes a bounded copied host-native media channel with transactional lifecycle and explicit unsupported persistence. Synthetic time, typed stops/refusals, independent semantic results and failure-sensitive repeatability evidence are verified; Saturn hardware timing, retail boot, A/V and playable profiles remain unqualified.

## Current Milestone: v1.0 Diagnostic Proof

**Goal:** An authored direct-diagnostic machine and independent installed-consumer proof across Phases 1–5.

This is a reversible GSD engineering milestone identifier, not a software release version, publication decision, or license grant.

## Core Value

Run Saturn software faithfully through one deterministic machine whose behavior and host integration can be independently verified.

## Requirements

### Validated

- ✓ Portable C17 static core with independent opaque lifecycle handles, typed refusals and truthful profile/unavailable-output queries — Phase 1; lifecycle/query evidence only.
- ✓ Implemented/future host contract and currentness-aware LibFuturo fit report — Phase 1; no LibFuturo adoption or stable ABI claim.

- ✓ Authored reproducible SH-2 diagnostic, bounded copied load/advance/read, independent semantic memory results and headless time/provenance evidence — Phase 2; synthetic dispatch ticks, no interrupt resume or hardware accuracy qualification.

- ✓ Dual-context shared-memory, scheduled SCU byte transfer and logical-input guest observations with three fresh runs and failure-class controls — Phase 3; synthetic profile policy, no hardware arbitration/SMPC/interrupt-resume qualification.

- ✓ Bounded authored-data media identity/request/supply/read and reset/load/eject/replacement, with mutation-free declared backup/snapshot refusals — Phase4; host-native channel only, no guest CD or durable storage feature.

### Active

- [ ] Select a small first machine and boot profile with explicit evidence limits.
- [ ] Reproduce the verified original headless diagnostics through an independent installed consumer.
- [ ] Retain distinct guest-time, semantic progress and raw-output availability evidence through installed qualification.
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
| Portable C starting point | Owner portability preference | C17/CMake/CTest selected and native Apple Clang validated in Phase 1; other hosts unqualified |
| Canonical deterministic core; explicit host boundary | Owner architecture direction | Accepted; interface pending validation |
| LibFuturo consideration from initial design | Owner integration direction | Adoption and extensions pending real consumer proof |
| Autonomous routine local work | Owner policy | Explicit stops preserved in AUTONOMY.md |
| Standard phase granularity | Reversible initialization default | Revisit if slices become too broad |
| First milestone scope | Authored direct-diagnostic machine and independent installed-consumer proof; small enough to verify without protected assets | Reversible default from research synthesis; no retail boot claim |
| License, visibility, publication and release channel | Material owner choices | Open; no publication authorized |

| Diagnostic time and wait boundary | One synthetic tick per attempted dispatch; SLEEP waiting only, no interrupt wake/resume; reconcile private PC against manual before adding resume | Phase 2 verified within named subset |
| Shared diagnostic profile | Fixed input/SCU/master/slave timestamp policy, actual four-byte source-memory transfer and guest reads; separate from Phase2 dispatch ticks | Phase3 verified within bounded windows; hardware/SMPC/interrupt/SCU-register claims unavailable |
| Native media boundary | Copied bounded metadata/bytes, instance-scoped monotonic tickets and distinct mount generation; reset/load retain mount and invalidate work | Phase4 verified; no guest CD protocol, parser, durable backup or snapshot support |
| Local Phase 1 commits on main | Owner explicitly approved reviewed source and remaining local closeout after automatic review stop | Accepted for this scope; no push/publication authorization |

## Evolution

At phase transitions, move verified requirements to Validated with evidence; move invalidated requirements to Out of Scope with reasons; add new requirements and decisions; update this description if reality changes. At milestone boundaries, review every section, core value, deferred scope, roadmap, lessons and current evidence. GSD milestone numbers are separate from software versions.

---
*Last updated: 2026-11-10 after Phase 4 verification and transition*
