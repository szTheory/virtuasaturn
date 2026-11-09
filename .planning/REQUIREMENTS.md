# Requirements: VirtuaSaturn

**Defined:** 2026-11-09
**Core Value:** Run Saturn software faithfully through one deterministic machine whose behavior and host integration can be independently verified.

## v1 Requirements

Here v1 means the first engineering milestone: an authored direct-diagnostic machine and installed-consumer proof. It is not a retail emulator release or a software-version promise. The reversible default follows research synthesis; no protected firmware, owner files or physical hardware are prerequisites. All requirements remain unvalidated.

### Profile and evidence contract

- [ ] **PROF-01**: A developer can identify the initial diagnostic profile with separate machine/revision assumptions, area, video timing, boot route, media and peripheral fields; unsupported dimensions are explicit.
- [ ] **PROF-02**: A developer can distinguish direct diagnostic injection from retail IPL, firmware and disc boot in every result and support statement.
- [ ] **EVID-01**: A contributor can admit an authored diagnostic only with source revision, reproducible build recipe/toolchain, output identity, rights record and independently justified expected results.
- [ ] **API-01**: An integrator can inspect a documented instance/lifecycle, system/profile, media, input sampling, bounded time, raw output, reset/eject/replace and error contract with refusal postconditions before interface freeze.
- [ ] **FIT-01**: An integrator can read a field-by-field LibFuturo fit report covering currentness, time, media/sector delivery/swap, input, video, audio, backup and snapshots; unavailable current sources are explicitly blocking adoption, not native-core work.

### Portable executable machine slice

- [ ] **BUILD-01**: A contributor can build and run the dependency-light C core and headless diagnostic with one documented local command on the available native host; language edition, tool versions and unqualified hosts are explicit.
- [ ] **CORE-01**: A caller can create two isolated machine instances, reset and destroy them without shared mutable guest state or host I/O in machine execution.
- [ ] **CORE-02**: A caller can advance by a finite integer guest-time budget and observe exact consumed time, stop reason and deterministic same-time event ordering, including bounded failure paths.
- [ ] **CORE-03**: An authored SH-2 guest diagnostic executes a documented instruction/memory subset with guest-side semantic results; unsupported instructions fail explicitly rather than silently succeeding.
- [ ] **CORE-04**: A diagnostic observes shared-memory ordering across both SH-2 execution contexts and one explicitly modeled SCU DMA or interrupt interaction through the common scheduler; expectations cite independent source rationale.

### Host interaction and bounded media

- [ ] **INPUT-01**: A caller can supply fixed logical digital-pad state at named guest-time sampling boundaries and reproduce its guest-visible observations.
- [ ] **MEDIA-01**: A host can admit a small documented in-memory track/sector descriptor and supply deterministic sector data through an explicit identity/request/result boundary without core filesystem access.
- [ ] **MEDIA-02**: A caller receives bounded typed refusals for malformed layouts, overflow, out-of-range sectors, missing data and unsupported media, with specified guest/output state preservation.
- [ ] **MEDIA-03**: A caller can exercise reset, eject and replacement lifecycle cases using authored media and observe the documented active-media identity and failure postconditions.
- [ ] **SAVE-01**: An integrator can distinguish durable backup bytes from snapshots and exercise declared unsupported-operation refusals without mutation; no unimplemented save feature is advertised.

### Headless evidence and raw outputs

- [ ] **OUT-01**: A caller can inspect raw video geometry/format and audio cadence/format capabilities, with unimplemented outputs explicitly unavailable rather than fabricated as Saturn output.
- [ ] **RUN-01**: A headless runner builds/adopts the authored diagnostic, starts fresh state, applies fixed inputs and finite budgets, and emits machine-readable semantic results plus separate guest-time and implemented raw-output artifacts.
- [ ] **RUN-02**: Repeated isolated runs with identical profile/content/input/budget produce matching semantic results and deterministic implemented raw outputs, without promoting repeatability to hardware accuracy.
- [ ] **RUN-03**: The evidence harness distinguishes wrong expectations, missing/malformed output, timeout, boot/guest failure, crash and harness failure through deliberate negative controls; skipped evidence cannot pass.
- [ ] **RUN-04**: Each run records build, profile, content provenance, input schedule, time bounds, expected-result origin and unsupported behaviors without protected content or private paths.

### Independent consumption and milestone qualification

- [ ] **PKG-01**: An independent consumer builds and runs against an installed/relocated core using only installed public headers and artifacts outside the source/build trees.
- [ ] **PKG-02**: That consumer exercises instance isolation, bounded advance, diagnostic semantics and refusal behavior through the public interface without internal headers or source-tree dependencies.
- [ ] **QUAL-01**: A contributor can run the canonical fast check locally, with sanitizer checks where supported and a recorded compiler/host qualification matrix that marks unavailable environments untested.
- [ ] **QUAL-02**: A maintainer can review a profile-scoped milestone evidence report, known gaps, measured local check critical path and next playable-route research, with publication, license and release authority still explicit.

## v2 Requirements

Next milestone outcome: one end-to-end rights-cleared playable Saturn route. Re-discuss exact machine, firmware/boot route, media and hardware dependencies at that boundary. Broad user-facing table stakes remain product scope, sequenced after the first proof.

- **PLAY-01**: A user can boot and interact with one rights-cleared playable homebrew/demo under a named machine/area/video/firmware/media/peripheral profile.
- **VIDEO-01**: A user sees implemented VDP1/VDP2 output with explicit raster, modes, fields/interlace and correct per-profile timing.
- **AUDIO-01**: A user hears verified SCSP/sound-CPU and required disc-audio behavior through a host whose pacing does not determine guest execution.
- **DISC-01**: A user loads a bounded supported disc format with track/index/sector/error and CD-DA/XA semantics qualified for the selected software.
- **BACKUP-01**: A user exports/imports identified internal backup memory with host-owned durable writes and refusal-safe recovery.
- **DEVICE-01**: A user selects additional area/timing, firmware, analog/multitap/specialty peripheral and expansion cartridge profiles only as independently qualified.
- **FIT-02**: A real independent Saturn consumer qualifies an optional LibFuturo adapter only after truthful current-contract mapping; shared changes need concrete evidence.
- **PERF-01**: A user runs named correct workloads at measured performance targets; optimization preserves their semantic and raw-output results.
- **HOST-01**: A user plays through a portable host frontend with physical input mapping, pacing, A/V presentation and clear errors.
- **SNAP-01**: An integrator uses optional versioned snapshots with explicit identity/compatibility and rejected-restore state guarantees.
- **RELEASE-01**: The owner selects license, visibility, publication and release channel before any public artifact is published.

## Out of Scope

| Feature | Reason |
|---------|--------|
| Protected firmware, commercial media or SDK assets without documented permission | Explicit owner stop; not needed for first proof |
| Physical hardware or owner-held file testing without authorization | Explicit owner stop; missing evidence stays missing |
| ST-V, licensed console variants and MPEG/VCD by implication | Separate systems/profiles; no automatic qualification |
| Broad compatibility percentages or universal accuracy claims | No supporting denominator or hardware evidence |
| Stable ABI, mandatory LibFuturo, JIT, enhancements, rewind/netplay/cloud services in first milestone | No demonstrated consumer need; grow after baseline |
| Public hosted CI, first publication or license selection during kickoff | Owner decisions remain open; local validation can proceed |

## Traceability

| Requirement | Phase | Status |
|-------------|-------|--------|
| PROF-01 | Pending roadmap | Pending |
| PROF-02 | Pending roadmap | Pending |
| EVID-01 | Pending roadmap | Pending |
| API-01 | Pending roadmap | Pending |
| FIT-01 | Pending roadmap | Pending |
| BUILD-01 | Pending roadmap | Pending |
| CORE-01 | Pending roadmap | Pending |
| CORE-02 | Pending roadmap | Pending |
| CORE-03 | Pending roadmap | Pending |
| CORE-04 | Pending roadmap | Pending |
| INPUT-01 | Pending roadmap | Pending |
| MEDIA-01 | Pending roadmap | Pending |
| MEDIA-02 | Pending roadmap | Pending |
| MEDIA-03 | Pending roadmap | Pending |
| SAVE-01 | Pending roadmap | Pending |
| OUT-01 | Pending roadmap | Pending |
| RUN-01 | Pending roadmap | Pending |
| RUN-02 | Pending roadmap | Pending |
| RUN-03 | Pending roadmap | Pending |
| RUN-04 | Pending roadmap | Pending |
| PKG-01 | Pending roadmap | Pending |
| PKG-02 | Pending roadmap | Pending |
| QUAL-01 | Pending roadmap | Pending |
| QUAL-02 | Pending roadmap | Pending |

**Coverage:** 24 first-milestone requirements; phase mapping is completed by the roadmapper.

---
*Last updated: 2026-11-09 after research-based scope definition*
