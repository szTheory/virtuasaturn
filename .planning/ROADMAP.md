# Roadmap: VirtuaSaturn

## Milestones

- ✅ **v1.0 Diagnostic Proof** — Phases 1–5 completed locally 2026-11-10. Engineering evidence only; no software release/tag.
- 🚧 **v1.1 Rights-cleared playable Saturn route** — Phases 6–8 complete; Phases 9–10 in progress/preparation.

## Completed Scope

<details>
<summary>v1.0 Diagnostic Proof — five verified phases, eight plans</summary>

- [x] Phase1: Executable Instance and Profile Contract —2/2 plans.
- [x] Phase2: Bounded SH-2 Diagnostic Execution —2/2 plans.
- [x] Phase3: Shared-Machine Interaction Evidence —2/2 plans.
- [x] Phase4: Bounded Media and Refusal-Safe Lifecycle —1/1 plan.
- [x] Phase5: Installed Consumer and Milestone Qualification —1/1 plan.

[Full roadmap](milestones/v1.0-ROADMAP.md), [requirements](milestones/v1.0-REQUIREMENTS.md), [audit](milestones/v1.0-MILESTONE-AUDIT.md), [phase evidence](milestones/v1.0-phases/), [observations](milestones/v1.0-evidence/README.md).

</details>

## v1.1 — Rights-cleared playable Saturn route

**Milestone goal:** A user can play and restart one original silent 2D SH-2 game in a native macOS AppKit window, with guest-configured VDP2 pixels and guest-read SMPC input, independently reproduced through an installed public C package.

The selected route follows [research synthesis](research/SUMMARY.md) and the 24 current [requirements](REQUIREMENTS.md). It uses emulator-side direct RAM injection, bypassing normal IPL/firmware/CD boot and area checks. It preserves the diagnostic profiles and the wider Saturn goal. GSD v1.1 is a local engineering identifier, not a software release or a rights grant.

## Phases

- [x] **Phase 6: Direct-load Profile and SH-2 Tracer** - Run a reproducibly assembled original guest with bounded, independently observed semantics. (completed 2026-11-10)
- [x] **Phase 7: Guest-configured VDP2 Frames** - Copy and verify raw pixels produced from guest-written display state. (completed 2026-11-10)
- [x] **Phase 8: Guest-visible SMPC Pad** - Observe deterministic press, hold and release through the guest's controller protocol. (completed 2026-11-10)
- [x] **Phase 9: Original Game and AppKit Play** - Play, finish and restart guest-owned gameplay in a visible native window. (completed 2026-11-10)
- [x] **Phase 10: Installed Playable-route Qualification** - Reproduce the real AppKit route through an installed, relocated public C package and failure-sensitive checks. (completed 2026-11-10)

## Phase Details

### Phase 6: Direct-load Profile and SH-2 Tracer
**Goal**: A public C caller can load an original SH-2 tracer into a distinct direct-load profile and observe bounded guest execution with explicit state, stops and refusals.
**Depends on**: None in the active milestone (uses the completed v1.0 package and diagnostic baseline)
**Requirements**: PROF-03, LOAD-01, CORE-05, CORE-06
**Success Criteria** (what must be TRUE):
  1. An integrator can query the new profile's CPU/device subset, entry/reset state, available outputs and unsupported behavior, with area/firmware uncertainty separate from video timing and diagnostic claims unchanged.
  2. A caller can copy a bounded image into the declared WorkRAM-H range and start at a validated aligned entry; invalid image, address, entry and size requests preserve the specified state and caller storage.
  3. An original tracer built with the locally validated pinned SH-2 tools produces independently expected guest stores through the shared generic decoder and source-supported memory/bus operations; unsupported opcodes/addresses, alignment errors and guest faults produce explicit stops.
  4. Finite public advance requests report exact consumed model time and stops, including budget/counter limits and mutation-free refusals, without claiming hardware cycle accuracy.
**Plans**: 3/3 plans complete

Plans:
- [x] 06-01-PLAN.md — Public literal direct-load tracer and original offline assembled-fixture admission
- [x] 06-02-PLAN.md — Assembled generic CPU/bus, delay-slot and exact refusal/time contract
- [x] 06-03-PLAN.md — Headless evidence, failure controls and canonical native/sanitizer qualification

**Research gate**: Before implementation, validate the candidate build-only GNU SH-2 Binutils on the observed macOS host and pin its source/revision, build recipe, emitted opcodes, linker map and image bounds. Resolve conflicting proposed entry addresses, RAM reservations, aliases, bus widths, entry/register/stack/reset state, admitted opcode semantics and delay slots from exact manual sections. Tool failure requires revisiting tooling before adding dependencies; an upstream target listing alone is insufficient evidence.
**Tracer boundary**: This phase starts EVID-02 tooling/provenance and RUN-05 public headless observations; EVID-02 remains pending until the final Phase 9 game/source manifest satisfies its full scope. Decode a source-justified instruction subset generically; no core or host game-specific shortcut is admissible.

### Phase 7: Guest-configured VDP2 Frames
**Goal**: A caller can view and independently check a copied 320×224 RGB frame derived from the guest's own admitted VDP2 NBG0 configuration and VRAM writes.
**Depends on**: Phase 6
**Requirements**: VIDEO-02, VIDEO-03, VIDEO-04
**Success Criteria** (what must be TRUE):
  1. Starting from the declared reset state, an original guest configures the admitted NBG0 bitmap registers and backing memory and produces the selected visible image without host display setup or substitute drawing.
  2. A public C caller can copy a frame into owned storage with explicit pixel format, dimensions, row stride and frame identity; unavailable, invalid and short-buffer requests preserve all specified machine, metadata and destination state.
  3. Independent expectations establish geometry, pixel order, representative colors, blank/reset behavior and explicit unsupported-mode response through guest-authored state, rather than a digest or VRAM dump alone.
**Plans**: 2/2 plans complete

Plans:
- [x] 07-01-PLAN.md — Guest-driven raw NBG0 frame, offline fixture and transactional deterministic public contract
- [x] 07-02-PLAN.md — Installed public frame observations and authoritative API/provenance delta

**UI hint**: raw API only; frontend evidence false, no UI specification required
**Research gate**: Before related implementation, pin exact VDP2 register masks, address/alias and access semantics, VRAM banks/memory-cycle requirements, bitmap layout/offset/crop, pixel order and admitted mode/reset behavior from primary manual sections. Resolve source gaps or narrow admission explicitly; synthetic frame policy must not imply hardware timing or broad VDP2 accuracy.

### Phase 8: Guest-visible SMPC Pad
**Goal**: A guest reads real admitted SMPC controller reports and changes its state and pixels deterministically for logical press, hold and release.
**Depends on**: Phase 7
**Requirements**: INPUT-02, INPUT-03, INPUT-04
**Success Criteria** (what must be TRUE):
  1. A guest issues the admitted INTBACK command, observes command/status behavior and reads source-supported active-low standard-pad reports from OREG; the host supplies logical buttons without private game-state writes or the diagnostic latch.
  2. Identical bounded input sequences at named guest-time boundaries yield identical guest state and raw frames across fresh instances and different advance chunking.
  3. An independent public-path run observes distinct guest-driven state/pixel effects for press, hold and release, plus reset/no-input and explicit unsupported-command behavior.
**Plans**: 1/1 plans complete

Plans:
- [x] 08-01-PLAN.md — Real SMPC pad protocol, original guest memory/pixel causality and installed public input evidence

**Research gate**: Before related implementation, pin the canonical SMPC alias, byte/access semantics, INTBACK parameters, command window, status/OREG layout and report bits from exact manual sections. Define input sampling and command/frame ordering as explicit deterministic profile policy; do not substitute guessed hardware cycles, interrupts or broad SMPC support.

### Phase 9: Original Game and AppKit Play
**Goal**: A user can pursue an objective, reach a terminal outcome and restart one reproducible original guest game in a visible macOS AppKit window.
**Depends on**: Phase 8
**Requirements**: EVID-02, PLAY-02, PLAY-03, HOST-02, HOST-03, HOST-04, HOST-05
**Success Criteria** (what must be TRUE):
  1. A contributor can rebuild the final original game image from project-authored source/data using the pinned, locally validated tools and a manifest containing source/tool revisions, image identity, component provenance, local-use rights status and independent expectation sources; no protected input is required.
  2. A user can move, make visible progress/score through collision or collection, reach a terminal result and restart through a guest-readable controller action; actual SH-2 code and guest memory own the objective, rules, progress, outcome and restart, and a fixed-input run independently verifies them.
  3. A user can launch a visible native AppKit window that presents copied guest frames with a clear objective/control map and readable failure states, use mapped keyboard state, lose focus or reset without stuck held keys, and close with bounded shutdown.
  4. Automated integration exercises the actual AppKit window/view/responder path with synthetic press/release, bitmap capture, guest progress, terminal result, restart and close; evidence identifies the unobserved physical keyboard and monitor scanout boundary.
  5. Varying host pacing, rendering and scaling while holding guest input and guest-time requests fixed preserves guest results and raw frames; the host contains no substitute gameplay or guest-frame drawing.
**Plans**: 2/2 plans complete

Plans:
- [x] 09-01-PLAN.md — Reproducible original guest game and independent public-C fixed-schedule evidence
- [x] 09-02-PLAN.md — Native AppKit public consumer, real responder/view capture and bounded automation

**UI hint**: yes
**Evidence boundary**: Verify actual native view capture and responder delivery rather than a second host rendering path. Automate observable software behavior before considering human UAT; physical keyboard delivery, monitor scanout and hardware accuracy remain unknown. Original local authorship/provenance does not resolve project publication or license choices.

### Phase 10: Installed Playable-route Qualification
**Goal**: A maintainer can reproduce and assess the same playable AppKit route from copied public consumer sources against an installed, relocated C package, with trustworthy failures and profile-scoped evidence.
**Depends on**: Phase 9
**Requirements**: CORE-07, PKG-03, PKG-04, RUN-05, RUN-06, QUAL-03, QUAL-04
**Success Criteria** (what must be TRUE):
  1. An independent Release consumer builds the actual AppKit playable host/route from copied public consumer sources against an installed and relocated C package outside source/build roots; no private header, internal symbol or source-tree fallback is available.
  2. The relocated route reproduces guest semantics, input effects, raw pixels and public refusals; removing required installed headers, library or package metadata causes a real failure.
  3. A bounded public-API headless run records profile/build identity, original provenance, input schedule, finite guest work, independent semantic predicates and separate raw-video observations; deliberate wrong guest/pixel results, missing/malformed frames, absent input effect, unsupported profile, timeout, guest fault, launch failure, crash and cleanup/reap failure cannot pass, nor can a required skip.
  4. A contributor can run the canonical local check and supported sanitizer path for the new route while all existing direct/shared diagnostic, media, persistence-refusal and installed-package checks retain their validated meaning; retained runtime/build measurements justify useful coverage without duplicate work or unsupported performance claims.
  5. A maintainer can follow every requirement to observed evidence and independent implementation/security review dispositions in a qualification report that separates manual source review, automated observations and remaining rights, hardware, host, profile and publication limits.
**Plans**: 1/1 plans complete
- [x] 10-01-PLAN.md
**UI hint**: yes
**Qualification boundary**: Use the real native AppKit window/view/responder path in installed integration as well as public headless checks. Research's interim adversarial notes are not completed implementation review; obtain and disposition independent implementation/security findings before closeout. Record correctness and performance observations separately, with exact host/build/workload limits.

## Cross-phase Acceptance

Primary requirement assignment is unique; it does not postpone useful checks. Begin provenance/tool manifests and public bounded headless observations in Phase 6, extend independent pixel/input assertions in Phases 7–8, complete final-game provenance and native integration in Phase 9, and qualify the full installed route in Phase 10. Regress the v1.0 profiles and run useful component/seam, refusal, sanitizer and negative controls at their earliest practical boundary throughout; CORE-07, RUN-05/06 and QUAL-03/04 receive final primary acceptance in Phase 10. No requirement is marked complete by a preliminary tracer or partial evidence.

Use tracer-first vertical increments with observable guest output, source-derived independent expectations and finite work. Keep host clocks/files, physical input mapping, display/scaling and durable storage outside the canonical deterministic C17 machine. Retain a small dependency tree: GNU SH tools are build-only and AppKit is isolated host code; no SDL runtime or mandatory LibFuturo dependency.

## Progress

**Execution Order:** 6 → 7 → 8 → 9 → 10. Phases 6–8 are verified; both Phase 9 plans are executed and independent phase reviews remain.

| Phase | Plans Complete | Status | Completed |
|-------|----------------|--------|-----------|
| 6. Direct-load Profile and SH-2 Tracer | 3/3 | Complete    | 2026-11-10 |
| 7. Guest-configured VDP2 Frames | 2/2 | Complete    | 2026-11-10 |
| 8. Guest-visible SMPC Pad | 1/1 | Complete    | 2026-11-10 |
| 9. Original Game and AppKit Play | 2/2 | Complete    | 2026-11-10 |
| 10. Installed Playable-route Qualification | 1/1 | Complete    | 2026-11-10 |

## Limits and Next Action

Complete independent Phase 9 reviews, then the authorized milestone's final installed qualification, verification, audit and local closeout. Routine phase boundaries need no repeated owner acknowledgment; a new milestone remains a separate scope decision.

This route does not qualify normal IPL/firmware/CD/retail boot, audio, broad devices/platforms, hardware timing, physical keyboard/monitor delivery or LibFuturo adoption. Current LibFuturo source/contract evidence remains unavailable and blocks adoption only. Later milestones broaden verified accuracy, hosts, peripherals and measured performance.

[AUTONOMY.md](AUTONOMY.md) preserves explicit stops for protected content/SDK material, owner-held files or hardware, private information, paid resources, license, visibility, first publication, hosted CI and release. No such action is required for local original-game work. Phase research gates are unresolved technical questions to investigate, not accepted risk or a request to pause unrelated work.
