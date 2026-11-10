# VirtuaSaturn

## What This Is

VirtuaSaturn is a new Sega Saturn emulator for people who want faithful play and for developers integrating a portable deterministic core. It will make support claims against named machine, firmware, area, video timing, media, peripheral, build and evidence profiles. The native C17 core executes an original bounded SH-2 diagnostic through copied images and guest-memory observations on one macOS arm64 environment. A separate shared diagnostic profile now executes two SH-2 contexts, a bounded source-supported WorkRAM-H to VDP1-VRAM transfer and guest-observed logical input. The shared profile also exposes a bounded copied host-native media channel with transactional lifecycle and explicit unsupported persistence. The separate direct-load profile now also produces copied 320×224 RGB555 frames from guest-configured VDP2 NBG0 bitmap state and source-supported standard-pad reports through a narrow SMPC INTBACK path, with independent public and relocated-consumer memory/pixel/refusal observations. Synthetic time, typed stops/refusals and repeatability are verified; Saturn hardware timing, retail boot, audio and playable host behavior remain unqualified.

## Completed Engineering Milestone: v1.0 Diagnostic Proof

**Outcome:** The original direct/shared diagnostics and native media/refusal contract are independently reproduced through an installed and relocated public C package. All24 scoped requirements are verified; v1.1 is in progress.

This is a reversible GSD engineering milestone identifier, not a software release version, publication decision, or license grant.

## Current Milestone: v1.1 Rights-cleared playable Saturn route

**Goal:** Deliver one small, rights-cleared interactive Saturn program through a
named deterministic machine profile and usable host route, with independently
verified guest progress and raw video. The selected route is an original silent 2D SH-2 guest, direct RAM injection,
guest-configured VDP2 NBG0, guest-read SMPC INTBACK and a native AppKit host.
Exact CPU/device details and tooling remain phase research gates.

**Target features:**
- A pinned original or component-audited program, lawful firmware-free or
  permitted load route, reproducible build and explicit provenance.
- The source-supported CPU, memory, video and input interactions needed for
  that program, preserving the existing diagnostic profiles.
- A minimal usable host presentation/input path and automated semantic,
  integration, installed-consumer and failure-sensitive qualification evidence.

The owner requested research fan-out, adversarial synthesis and autonomous
execution/closeout following coherent reversible recommendations. The 24 scoped requirements map to Phases 6–10; no retail compatibility,
hardware accuracy, audio, disc boot, publication or rights grant is implied.

## Core Value

Run Saturn software faithfully through one deterministic machine whose behavior and host integration can be independently verified.

## Requirements

### Validated

- ✓ Guest-visible peripheral-only SMPC INTBACK pad, bounded logical input and independent press/hold/release memory/pixel/chunk observations — Phase 8; synthetic sampling/completion, no IRQ/hardware timing claim.

- ✓ Guest-configured NBG0 bitmap, atomic copied RGB555 frame API, independent public/installed pixel and boundary observations — Phase 7; synthetic frame policy only.

- ✓ Distinct bounded direct-load profile and original GNU-assembled SH-2 tracer through the public C API, independent guest-memory results, initialized reload state and sensitive headless controls — Phase 6; software-only synthetic-time evidence.

- ✓ Portable C17 static core with independent opaque lifecycle handles, typed refusals and truthful profile/unavailable-output queries — Phase 1; lifecycle/query evidence only.
- ✓ Implemented/future host contract and currentness-aware LibFuturo fit report — Phase 1; no LibFuturo adoption or stable ABI claim.

- ✓ Authored reproducible SH-2 diagnostic, bounded copied load/advance/read, independent semantic memory results and headless time/provenance evidence — Phase 2; synthetic dispatch ticks, no interrupt resume or hardware accuracy qualification.

- ✓ Dual-context shared-memory, scheduled SCU byte transfer and logical-input guest observations with three fresh runs and failure-class controls — Phase 3; synthetic profile policy, no hardware arbitration/SMPC/interrupt-resume qualification.

- ✓ Bounded authored-data media identity/request/supply/read and reset/load/eject/replacement, with mutation-free declared backup/snapshot refusals — Phase4; host-native channel only, no guest CD or durable storage feature.

- ✓ Independent installed/relocated public-only consumer, real package controls, exact native/sanitizer host matrix and all-requirement qualification — v1.0; no stable ABI or release claim.
- ✓ Named direct/shared diagnostic profiles with separate area/firmware/video uncertainty and guest time, semantic progress and unavailable raw outputs — v1.0.

### Active

- [ ] Execute the selected original direct-load route under the source/tool
  research gates and explicit rights limits in the milestone requirements.
- [ ] Implement and independently verify the selected playable route; scope
  specific devices, outputs and evidence in the milestone requirements.

### Future Direction

- [ ] Broaden playable content after this milestone establishes a lawful,
  verified narrow route.
- [ ] Evaluate current LibFuturo source/revision and an actual consumer before adoption.
- [ ] Broaden measured hardware/profile accuracy, platforms, host presentation and correct-workload performance after a verified baseline.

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
| Canonical deterministic core; explicit host boundary | Owner architecture direction | Validated bounded public native contract and independent installed consumer; stable ABI remains unclaimed |
| LibFuturo consideration from initial design | Owner integration direction | Adoption and extensions pending real consumer proof |
| Autonomous routine local work | Owner policy | Explicit stops preserved in AUTONOMY.md |
| Standard phase granularity | Reversible initialization default | Revisit if slices become too broad |
| First milestone scope | Authored direct-diagnostic machine and independent installed-consumer proof; small enough to verify without protected assets | Reversible default from research synthesis; no retail boot claim |
| License, visibility, publication and release channel | Material owner choices | Open; no publication authorized |
| Diagnostic time and wait boundary | One synthetic tick per attempted dispatch; SLEEP waiting only, no interrupt wake/resume; reconcile private PC against manual before adding resume | Phase 2 verified within named subset |
| Shared diagnostic profile | Fixed input/SCU/master/slave timestamp policy, actual four-byte source-memory transfer and guest reads; separate from Phase2 dispatch ticks | Phase3 verified within bounded windows; hardware/SMPC/interrupt/SCU-register claims unavailable |
| Native media boundary | Copied bounded metadata/bytes, instance-scoped monotonic tickets and distinct mount generation; reset/load retain mount and invalidate work | Phase4 verified; no guest CD protocol, parser, durable backup or snapshot support |
| Direct-load raw video | Source-supported zero-scroll RGB555 NBG0 bitmap; 1024-attempt publication is synthetic policy | Phase 7 verified through public and relocated consumers; masks independently corrected/reviewed |
| Direct-load pad protocol | Documented byte-wide SMPC view, peripheral-only INTBACK and issue snapshot/next-tick completion | Phase 8 verified through public and installed consumers; terminal-time admission independently corrected |
| Local Phase 1 commits on main | Owner explicitly approved reviewed source and remaining local closeout after automatic review stop | Accepted for this scope; no push/publication authorization |

## Current State

The local C17/CMake/CTest engineering proof is complete on the observed native macOS arm64 tuple, including ASan/UBSan core/runtime-link evidence and a copied Release/NDEBUG consumer. Milestone v1.1 has a five-phase roadmap. Phase 6 is verified: the separate direct-load profile executes the original tracer with bounded generic SH-2 semantics, explicit stops/refusals and reset state; Phase 7 is verified: guest-written VDP2 state yields independent copied raw-frame observations, with reviewed register masks and atomic refusals; Phase 8 is verified: the original guest reads real admitted SMPC reports and changes memory/pixels for logical press, hold and release; Phase 9 begins the original game and native AppKit route. The [milestone audit](milestones/v1.0-MILESTONE-AUDIT.md) and [qualification report](../docs/qualification.md) preserve exact coverage, observations, limits and conditional next-route research. The completed diagnostic/tracer scopes have no open blocking finding; game/host and final playable-route qualification remain active milestone work. API/fit document semantics remain completed independent manual review rather than fake automated prose checks.

LibFuturo currentness, lawful playable content/boot, hardware evidence, broader hosts and the owner publication/license/visibility/software-version/release choices remain unresolved. No tag or publication follows automatically. Core value, portability/small-dependency direction and explicit stops remain unchanged; there is no business-context section to revise.

## Evolution

At phase transitions, move verified requirements to Validated with evidence; move invalidated requirements to Out of Scope with reasons; add new requirements and decisions; update this description if reality changes. At milestone boundaries, review every section, core value, deferred scope, roadmap, lessons and current evidence. GSD milestone numbers are separate from software versions.

---
*Last updated: 2026-11-10 after Phase 8 verification*
