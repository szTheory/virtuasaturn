# Roadmap: VirtuaSaturn

## Milestones

- 🚧 **v1.0 Diagnostic Proof** — Phases 1–5; local engineering evidence only, not a software release.

## Overview

The first engineering milestone delivers an authored direct-diagnostic machine and independent installed-consumer proof through five executable slices. It establishes a portable C instance boundary, bounded SH-2 execution, shared-machine interaction evidence, deterministic host inputs/media, and a qualified native package. It does not qualify retail IPL, firmware or disc boot, or claim playability. Protected assets, owner-held files and physical hardware are not prerequisites. Phase 1 is verified; remaining requirements require observable implementation evidence.

Native macOS is the first validation host. C17, CMake and CTest are validated locally for the Phase 1 lifecycle slice; other compilers and hosts remain unqualified until actually run. Missing current LibFuturo sources block adoption only, not native-core development. Public ABI stability, license, visibility, first publication, hosted CI and release channel are not selected by this roadmap.

## v1.0 Diagnostic Proof

### Phases

**Phase Numbering:** Integer phases are planned milestone work; decimal phases are reserved for later insertions and execute between their neighboring integers. Only phases 1–5 belong to the active milestone.

- [x] **Phase 1: Executable Instance and Profile Contract** - Run a small native lifecycle smoke through the public interface and expose a truthful diagnostic profile. (completed 2026-11-09)
- [x] **Phase 2: Bounded SH-2 Diagnostic Execution** - Run an authored guest diagnostic with bounded time and independently justified semantic results. (completed 2026-11-09)
- [x] **Phase 3: Shared-Machine Interaction Evidence** - Observe dual-CPU/SCU and fixed-input behavior through a reproducible, failure-sensitive evidence harness. (completed 2026-11-10)
- [x] **Phase 4: Bounded Media and Refusal-Safe Lifecycle** - Exercise host-supplied sectors, reset/eject/replacement and explicit persistence refusals. (completed 2026-11-10)
- [x] **Phase 5: Installed Consumer and Milestone Qualification** - Reproduce the complete proof from an installed package and report its exact qualification limits. (completed 2026-11-10)

### Phase Details

### Phase 1: Executable Instance and Profile Contract
**Goal:** As a core integrator, I want to build a small native executable, use isolated public machine instances, and inspect the diagnostic profile and host/core contract, so that I can integrate the core without mistaking unavailable behavior for support.
**Mode:** mvp
**Depends on:** Nothing (first phase)
**Requirements:** PROF-01, PROF-02, API-01, FIT-01, BUILD-01, CORE-01, OUT-01
**Success Criteria** (what must be TRUE):
  1. A developer can identify separate machine/revision assumptions, area, video timing, direct-injection boot route, media and peripheral fields, and see explicitly which retail IPL, firmware and disc-boot paths are bypassed or unsupported.
  2. A contributor can use one documented command on native macOS to build the dependency-light C core and run a headless lifecycle diagnostic that creates, resets and destroys two isolated instances; guest state is not shared and machine execution performs no host I/O. The selected C edition, tool versions and unqualified hosts are recorded.
  3. An integrator can inspect the public lifecycle/profile, media, input-sampling, finite-time, raw-output, reset/eject/replace and typed-error contract, including refused-operation postconditions and the distinction between implemented and future operations, before interface freeze.
  4. A caller can query raw video geometry/format and audio cadence/format capabilities; unavailable outputs are reported as unavailable and the smoke does not fabricate Saturn A/V.
  5. An integrator can read a field-by-field LibFuturo fit report for currentness, time, sector delivery/swap, input, video, audio, backup and snapshots. Unavailable current sources are labeled an adoption blocker while the native executable remains usable without LibFuturo.
**Plans:** 2/2 plans complete
- [x] 01-01-PLAN.md
- [x] 01-02-PLAN.md
**UI hint**: yes
**UI scope:** Headless API only; the interface keyword triggers this hint, but no frontend is scoped.

### Phase 2: Bounded SH-2 Diagnostic Execution
**Goal:** As a core developer, I want to execute a narrow authored SH-2 diagnostic through the public machine boundary, so that I can distinguish semantic guest results from consumed guest time and raw outputs.
**Mode:** mvp
**Depends on:** Phase 1
**Requirements:** EVID-01, CORE-02, CORE-03, RUN-01
**Success Criteria** (what must be TRUE):
  1. A contributor can rebuild the admitted authored diagnostic from its recorded source revision and toolchain recipe, identify its output, and inspect its rights record and independently justified expected results.
  2. A caller can advance by a finite integer guest-time budget and observe exact consumed time, a typed stop reason and deterministic same-time event ordering; invalid or failing execution paths remain bounded.
  3. The authored SH-2 guest diagnostic produces semantic results for a documented instruction/memory subset; an unsupported instruction produces an explicit guest failure instead of apparent success.
  4. A contributor can run the headless diagnostic from fresh state with a fixed input schedule and finite budgets, obtaining machine-readable semantic results, separate guest-time accounting and separate artifacts for any implemented raw outputs. Unavailable A/V remains explicitly unavailable.
**Plans:** 2/2 plans complete
- [x] 02-01-PLAN.md — Public bounded SH-2 execution, semantic stores and refusal/fault safety.
- [x] 02-02-PLAN.md — Original reproducible fixture and machine-readable headless evidence.

### Phase 3: Shared-Machine Interaction Evidence
**Goal:** As a core developer, I want to reproduce source-justified dual-SH-2/SCU and logical-input observations, so that I can verify interactions and detect deliberately invalid evidence.
**Mode:** mvp
**Depends on:** Phase 2
**Requirements:** CORE-04, INPUT-01, RUN-02, RUN-03, RUN-04
**Success Criteria** (what must be TRUE):
  1. An authored diagnostic observes shared-memory ordering across both SH-2 execution contexts and one explicitly modeled SCU DMA or interrupt interaction through the common scheduler, with independent source rationale for expected results and stated model limits.
  2. A caller can apply fixed logical digital-pad states at named guest-time sampling boundaries and reproduce the diagnostic's guest-visible input observations.
  3. Repeated isolated runs with identical profile, content, input and budgets match in semantic results and implemented raw outputs; reports state that repeatability does not establish hardware accuracy.
  4. Deliberate negative controls separately expose wrong expectations, missing/malformed output, timeout, boot/guest failure, crash and harness failure; skipped evidence never becomes a pass.
  5. Each run records build/profile identity, content provenance, input schedule, time bounds, expected-result origin and unsupported behavior in a machine-readable evidence record without protected content or private paths.
**Plans:** 2/2 plans complete
- [x] 03-01-PLAN.md — Shared-profile dual-SH-2/SCU/input causal execution and refusal-safe deterministic bounds.
- [x] 03-02-PLAN.md — Original interaction fixture, three-run complete evidence and real bounded failure-classifier controls.

### Phase 4: Bounded Media and Refusal-Safe Lifecycle
**Goal:** As a host integrator, I want to supply small authored media deterministically and inspect media identity across lifecycle operations, so that I can rely on explicit state-preserving refusals.
**Mode:** mvp
**Depends on:** Phase 3
**Requirements:** MEDIA-01, MEDIA-02, MEDIA-03, SAVE-01
**Success Criteria** (what must be TRUE):
  1. A host can admit the documented bounded in-memory track/sector descriptor and supply authored sector bytes through explicit media identity, request and result records without core filesystem access or host-clock-dependent guest behavior.
  2. Malformed layouts, arithmetic overflow, out-of-range sectors, missing data and unsupported media receive bounded typed refusals; a caller can verify the specified preservation of guest and output state.
  3. A caller can exercise reset, eject, successful replacement and refused replacement with authored media, observing the documented active-media identity and operation postconditions.
  4. An integrator can distinguish durable backup bytes from machine snapshots and exercise the declared unsupported persistence/restore operations without mutation; no unimplemented save capability is advertised.
**Plans:** 1/1 plans complete
- [x] 04-01-PLAN.md — Copied native media delivery, transactional lifecycle/refusals and distinct unsupported backup/snapshot operations.

### Phase 5: Installed Consumer and Milestone Qualification
**Goal:** As a downstream integrator, I want to reproduce the diagnostic proof using only an installed and relocated package, so that I can assess exactly what the milestone evidence qualifies.
**Mode:** mvp
**Depends on:** Phase 4
**Requirements:** PKG-01, PKG-02, QUAL-01, QUAL-02
**Success Criteria** (what must be TRUE):
  1. An independent consumer builds and runs outside the source/build trees against an installed and relocated core using only installed public headers and artifacts.
  2. That consumer exercises instance isolation, finite advance, guest diagnostic semantics and refusal behavior through the public interface, without internal headers or source-tree dependencies.
  3. A contributor can run one canonical fast local check, with sanitizer checks where supported, and inspect actual compiler/host qualification results; unavailable environments are marked untested rather than supported.
  4. A maintainer can inspect a profile-scoped milestone evidence report with known gaps, measured local-check critical path and next playable-route research. The report preserves the distinction between this diagnostic proof and retail boot/playability, and keeps publication, license and release authority explicit.
**Plans:** 1/1 plans complete
- [x] 05-01-PLAN.md — Relocatable installed consumer, adversarial package checks and observed milestone qualification.
**UI hint**: yes
**UI scope:** Headless API only; the interface keyword triggers this hint, but no frontend is scoped.

## Progress

**Execution Order:** 1 → 2 → 3 → 4 → 5. Each phase includes the checks and review needed for its delivered capability; future milestone targets below are not active phases.

| Phase | Plans Complete | Status | Completed |
|-------|----------------|--------|-----------|
| 1. Executable Instance and Profile Contract | 2/2 | Complete    | 2026-11-09 |
| 2. Bounded SH-2 Diagnostic Execution | 2/2 | Complete    | 2026-11-09 |
| 3. Shared-Machine Interaction Evidence | 2/2 | Complete    | 2026-11-10 |
| 4. Bounded Media and Refusal-Safe Lifecycle | 1/1 | Complete    | 2026-11-10 |
| 5. Installed Consumer and Milestone Qualification | 1/1 | Complete    | 2026-11-10 |

## Rolling Milestone Targets

These are outcomes to re-discuss and scope at their milestone boundaries, not additional active phases or software-version commitments.

| Target | Intended outcome | Promotion evidence and boundaries |
|--------|------------------|-----------------------------------|
| Next milestone: rights-cleared playable route | A user can boot and interact with one rights-cleared homebrew/demo under a named machine, area, video timing, firmware/boot, media and peripheral profile. | Identify an authorized end-to-end boot/content route and the minimum required CPU/device, video/audio, disc, host and backup behavior. Missing permission remains an owner stop; protected content or hardware is not a fallback. |
| Later milestones: accuracy and profile expansion | Broaden verified subsystem interaction, rendering, sound, track/error semantics, areas/timing, firmware, peripherals and expansion profiles against a stable playable baseline. | Promote one named dimension at a time with independently justified expectations, fixture rights and an explicit tested denominator. No implied ST-V, licensed-variant or universal support. |
| Later milestones: platforms, host experience and performance | Deliver useful host presentation/input, additional actually tested platforms and measured performance on named correct workloads; evaluate optional LibFuturo integration against a real consumer. | Preserve semantic/raw-output results, measure before optimizing or widening CI, and qualify each host. Current-contract fit and independent consumption precede adapter adoption; shared changes require concrete evidence. |

License, repository visibility, first publication, hosted/public CI and release channel remain explicit owner choices under [AUTONOMY.md](AUTONOMY.md). Local reversible work can proceed while those choices remain open.

---
*Created: 2026-11-09 from the first-milestone requirements and research synthesis. Coverage: 24/24 requirements assigned exactly once; no implementation claimed.*
