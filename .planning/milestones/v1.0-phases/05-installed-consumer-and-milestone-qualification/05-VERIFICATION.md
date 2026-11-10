---
phase: 05-installed-consumer-and-milestone-qualification
verified: 2026-11-10T07:36:00Z
status: passed
score: 5/5 must-haves verified
covered_files:
  - .planning/milestones/v1.0-phases/05-installed-consumer-and-milestone-qualification/05-01-PLAN.md
  - .planning/milestones/v1.0-phases/05-installed-consumer-and-milestone-qualification/05-01-SUMMARY.md
  - CMakeLists.txt
  - README.md
  - cmake/VirtuaSaturnConfig.cmake.in
  - docs/api-contract.md
  - docs/libfuturo-fit.md
  - docs/qualification.md
  - include/virtuasaturn/core.h
  - scripts/check.py
  - scripts/check.sh
  - src/core.c
  - src/headless.c
  - tests/execution_contract.c
  - tests/execution_overflow.c
  - tests/fixtures/sh2-diagnostic/README.md
  - tests/fixtures/sh2-diagnostic/encode.py
  - tests/fixtures/sh2-diagnostic/manifest.json
  - tests/fixtures/sh2-diagnostic/program.s
  - tests/fixtures/shared-interaction/README.md
  - tests/fixtures/shared-interaction/encode.py
  - tests/fixtures/shared-interaction/manifest.json
  - tests/fixtures/shared-interaction/program.s
  - tests/headless_record.py
  - tests/installed/CMakeLists.txt
  - tests/installed/consumer.c
  - tests/installed_consumer.py
  - tests/interaction_record.py
  - tests/lifecycle_smoke.c
  - tests/media_contract.c
  - tests/persistence_contract.c
  - tests/profile_contract.c
  - tests/shared_machine_contract.c
covered_digest: "v4:sha256:22f2a8a7fd8117b525ec6dbf1c1e9f5a501efecde0a23c85eece79302f6cc85b"
behavior_unverified: 0
overrides_applied: 0
decision_coverage:
  honored: 0
  total: 0
  not_honored: []
human_verification: []
---

# Phase 5: Installed Consumer and Milestone Qualification Verification

**Phase Goal:** As a downstream integrator, I want to reproduce the diagnostic proof using only an installed and relocated package, so that I can assess exactly what the milestone evidence qualifies.
**Verified:** 2026-11-10T07:36:00Z
**Status:** passed
**Re-verification:** No — initial Phase 5 verification; earlier phases receive explicit final-state revalidation.

## User Flow Coverage

| Step | Expected | Evidence | Status |
|---|---|---|---|
| Run the documented local check | Build the core and reproduce the diagnostic proof | Fresh `./scripts/check.sh` exited 0; all twelve named tests ran and passed | ✓ |
| Consume an installed and moved package | Public consumer builds/runs outside checkout/core build, with old prefix absent | Actual imported archive/header and compile/link inputs checked by `installed_consumer`; restricted lookup and removal controls pass | ✓ |
| Inspect guest results and refusals | Independent results distinguish semantics, time, unavailable outputs and refusal preservation | Real copied consumer observes direct 19 ticks and shared 20 timestamps/27 attempts/one transfer; peers/media/persistence checks pass | ✓ |
| Assess what is qualified | Exact host, artifact, timing, rights and capability limits remain inspectable | `docs/qualification.md`, public API/fit documents and current/historical evidence below | ✓ |

The centralized user-story validator returned valid=true. This is an integrator workflow, fully exercised by real automation and semantic document review; no artificial owner UAT is required.

## Goal Achievement

Roadmap criteria are non-negotiable. Plan truths 1/2 restate criteria 1/2; plan canonical/report details are merged into criteria 3/4. The additional package-control truth is retained as truth 5.

| # | Truth | Status | Evidence |
|---|---|---|---|
| 1 | An independent consumer builds and runs outside the source/build trees against an installed and relocated core using only installed public headers and artifacts. | ✓ VERIFIED | `tests/installed_consumer.py` copies only consumer.c/CMakeLists.txt, installs already-built core, moves prefix and checks old-prefix absence; imported paths and actual compile/link inputs remain inside moved installation or copied consumer/toolchain. Fresh installed_consumer passed. |
| 2 | That consumer exercises instance isolation, finite advance, guest diagnostic semantics and refusal behavior through the public interface, without internal headers or source-tree dependencies. | ✓ VERIFIED | `tests/installed/consumer.c` includes only public/core and standard headers; real copied direct/shared images use independent literal oracles. Tests exercise copied ownership, reset/load/destroy peers, partitioned advancement, input/SCU, media lifecycle and persistence/sentinel refusals. Fresh installed_consumer passed. |
| 3 | A contributor can run one canonical fast local check, with sanitizer checks where supported, and inspect actual compiler/host qualification results; unavailable environments are marked untested rather than supported. | ✓ VERIFIED | Wrapper performs one configure/build/CTest and requires the eleven earlier tests plus installed_consumer once, without skip/failure. Fresh native result and source/artifact-matching retained final-code sanitizer result pass. Actual host/tool/generator tuple and untested rows are explicit; bounded collection omits raw private text. |
| 4 | A maintainer can inspect a profile-scoped milestone evidence report with known gaps, measured local-check critical path and next playable-route research, preserving diagnostic versus playability and publication/license/release authority. | ✓ VERIFIED | Semantically compared `docs/qualification.md` against implementation and both normalized results: all 24 requirements mapped, exact identities and measured stages distinguished, conditional primary-source research retains unresolved boot/component/assets/toolchain rights. API and LibFuturo statements remain truthful. |
| 5 | Real missing-config/archive/header and wrong-expectation controls fail; sanitizer package supplies required final-link runtime options while native export stays clean. | ✓ VERIFIED | Each artifact is actually hidden before a fresh external configure/build; intended failure is classified, artifact restored, correct executable rerun. Wrong-value invocation runs actual guest and returns recognized mismatch/exit 1 under NDEBUG. Imported target/link command sanitizer options are checked in both modes; consumer adds no compensating link flags. |

**Score:** 5/5 truths verified; zero behavior-unverified, failed or uncertain truths. Every state-transition/order/refusal truth has passing runtime evidence. No override, prohibition or backstop declaration applies.

## Required Artifacts

| Artifact | Expected | Status | Substantive implementation and wiring |
|---|---|---|---|
| `cmake/VirtuaSaturnConfig.cmake.in` | Relocatable installed package | ✓ VERIFIED | PACKAGE_INIT loads neighboring exported namespaced target; CMake uses relative install paths and INSTALL_INTERFACE include path. |
| `tests/installed/consumer.c` | Public independent diagnostic | ✓ VERIFIED | Embedded authored direct/shared instructions, independent bytes, real typed checks effective with NDEBUG; copied/compiled/linked/executed externally. |
| `tests/installed_consumer.py` | Bounded relocation and adversarial proof | ✓ VERIFIED | Forty-second overall/ten-second child bounds, outside-root temp ownership, path inspection, real negative controls; registered CTest passes. |
| `scripts/check.py` | Canonical result collection | ✓ VERIFIED | One core configure/build/CTest, required exact test set, bounded result reads, source/artifact hashes and normalized stage timings; shell entry invokes it. |
| `docs/qualification.md` | Scoped milestone evidence and limits | ✓ VERIFIED | Real observed matrix, individual requirement links, identities, timing, rights and conditional next-route research; linked from README. Historical executor observations remain dated evidence. |

Canonical artifact query passed 5/5; this report also inspected substance, actual usage and data origin rather than relying on existence.

## Key Link Verification

| From | To | Via | Status | Observed evidence |
|---|---|---|---|---|
| CMakeLists.txt | Installed config/export | configure_package_config_file/install(EXPORT) | WIRED | Actual cmake --install succeeds before move; no source/build include paths exported. |
| External consumer CMake | VirtuaSaturn::virtuasaturn | CONFIG lookup at moved prefix, NO_DEFAULT_PATH | WIRED | Registries disabled; actual imported header/archive and compiler/link inputs inspected; missing files cannot fall back. |
| CMakeLists.txt | installed_consumer.py | CTest with existing build and mode | WIRED | Fresh native CTest executes actual installed proof, not a nested core build. |
| scripts/check.sh | scripts/check.py | exec Python with native/sanitizer option | WIRED | Fresh documented entry completed; native and retained sanitizer mode evidence match source. |

Canonical key-link query passed 4/4. Core/header/API and earlier tests remain substantive; their phase reports preserve old observations and append current requirement-by-requirement revalidation with fresh canonical fingerprints.

## Data-Flow Trace (Level 4)

| Observation | Source → actual output | Status |
|---|---|---|
| Direct guest values | Embedded original words → copied public load → interpreter stores → public memory read → independent literal comparison | ✓ FLOWING |
| Shared values/input/SCU | Guest WorkRAM-H stores + copied input schedule → input/SCU/master/slave ordering → guest VRAM/latch loads and result stores → public reads | ✓ FLOWING |
| Media bytes and identity | Caller descriptor/sector buffer → owned per-instance records/bytes → correlated request/read → literal bytes and lifecycle/refusal checks | ✓ FLOWING |
| Qualification records | Actual process/CTest outcomes, CMake metadata, source/artifact hashing and clocks → normalized JSON → reviewed documentation | ✓ FLOWING |

Immutable profile fields and unavailable A/V descriptors are declared capabilities, not fabricated measurements or hollow dynamic results.

## Behavioral Evidence and Probe Execution

| Check | Result | Status |
|---|---|---|
| Fresh verifier `./scripts/check.sh` | Exit 0; all twelve required tests ran once, none failed/skipped; 4.715406s total | PASS |
| Prior final-code `./scripts/check.sh --sanitize` | Retained result: pass, 9.858806s, all twelve tests ran/passed; independently matched all 27 source hashes, built archive/headless/CTest XML identities and installed JSON hash | PASS — reused, not rerun |
| Installed direct/shared/refusal checks | Direct five values and 19 ticks; shared five values and 20 timestamps/27 attempts/one transfer; media/persistence/isolation/waiting true | PASS in both modes |
| Installed actual negative controls | Missing config/archive/header, wrong expectation, private-output omission, failed and missing child | PASS in both modes |
| Earlier behavioral regression checks | lifecycle/profile/output, execution and overflow, shared scheduler, media and persistence; headless direct/shared process classifiers and provenance | PASS in fresh canonical native run |

The full local command ran once for this verification. No server, service, protected input or hardware was used. No shell probe path is declared or present under scripts; embedded skip/absence probes execute in the retained interaction test and must classify INCOMPLETE, never pass as evidence.

## Current Versus Historical Result Identity

The public report and executor summary contain the earlier execution run's observed identities/timings. They are historical observations, not a claim that rerun binaries or installed archive metadata are reproducible. The fresh native check overwrote only native build-local reports; its installed archive changes through the generated macOS install ranlib operation. Built and installed identities are kept separate.

| Artifact | Fresh verifier native SHA-256 | Retained final-code sanitizer SHA-256 |
|---|---|---|
| check-evidence.json | `8e6f0328abbb61ef2c43353ac8981a7c13b51c3dbd4ee647c59870213d2d7c19` | `37a41d8b2b58b32e083048a44c2f4a7a333db11b1123ca75669051b6adcac762` |
| installed-consumer.json | `5b33119db44a35836618f5379de9474fc87f18eea6c4860e13c66b9dc5817c18` | `ecfb3b6cc6ea60192e5938963c64838f581c860795600ac8e0fc6b6577ba88d6` |
| Built core archive | `089030c34346ff64267d4fb6a054ba10107004e449e35ae372413cb8b9a3be92` | `1c90b8d9cd031b7e8c8ca59789e21e923c08a54a205405416c3b833bbd3f36bd` |
| Installed archive | `8c9088b9e02ee12e84bc5edf5106cf1a4a1d7a027b7814b17a73fa09efbda386` | `f43bb4dbd2e41f7577746b696ba7e6e4a753fbea482d2da6e234fd8388dcb905` |
| External executable | `9375f3935fef20d493f4ba6492141861f54adfc3720608382fb8228cfd4db95e` | `d8528eaf5c4a00f19caa5240157de161f96fa8fe3faea7e81fdb7c6c2bf55308` |

Both modes match the same current header/source/CMake/fixture identities, including installed public header `c9cc284ee6ac7496cdb03214157a391d380876b4cf671f5434a0cad255cd1eb4`. The seven package/wrapper source blob identities also exactly match the independent clean package review. The recorded sanitizer run followed the last code change; only documentation/workflow metadata changed afterward. No sanitizer rerun is needed for this prose verification.

Observed tuple: Darwin 25.6.0 arm64, AppleClang 21.0.0.21000101, CMake/CTest 4.4.3, Python 3.14.4, Unix Makefiles; C17 Debug core and Release/NDEBUG consumer. Core sanitizer instrumentation and exported final-link runtime are observed. The consumer target adds no project sanitizer compile flags; ambient compile/toolchain flags remain unqualified.

Fresh native configure/build/CTest: 0.267821/0.267791/4.162749s; total 4.715406s. Installed subtotal 1.577131s is inside CTest, not additional. Retained sanitizer stages: 0.433704/0.340858/9.061211s; total 9.858806s; installed subtotal 2.478793s. These measure developer-check cost, not emulator performance or hardware guest time. Core setup/build is not duplicated; no additional cache/concurrency/dependency/job is justified.

## Requirements Coverage — Final Milestone State

Every requirement's source, behavior and stated limit was checked; SUMMARY completion claims were not used as implementation evidence. All 24 requirements are still satisfied, assigned exactly once in roadmap traceability, with no orphaned requirement. Source plan references below identify claiming plans, including repeated claims within one phase.

| Requirement | Source Plan | Description | Status | Evidence |
|---|---|---|---|---|
| PROF-01 | 01-02 | A developer can identify the initial diagnostic profile with separate machine/revision assumptions, area, video timing, boot route, media and peripheral fields; unsupported dimensions are explicit. | ✓ SATISFIED | tests/profile_contract.c checks both immutable profile records; core fields and docs/api-contract.md separate machine/revision/area/timing/boot/media/peripheral. |
| PROF-02 | 01-01, 01-02 | A developer can distinguish direct diagnostic injection from retail IPL, firmware and disc boot in every result and support statement. | ✓ SATISFIED | vs_profile_get plus profile_contract, headless runner and installed direct queries retain diagnostic injection and unavailable IPL/firmware/disc flags. |
| EVID-01 | 02-02 | A contributor can admit an authored diagnostic only with source revision, reproducible build recipe/toolchain, output identity, rights record and independently justified expected results. | ✓ SATISFIED | Original direct/shared listings, encoders and manifest provenance/rights/manual-derived literal oracles; headless_diagnostic_record and headless_interaction_record admit and rebuild pinned images. |
| API-01 | 01-01, 01-02 | An integrator can inspect a documented instance/lifecycle, system/profile, media, input sampling, bounded time, raw output, reset/eject/replace and error contract with refusal postconditions before interface freeze. | ✓ SATISFIED | include/virtuasaturn/core.h and docs/api-contract.md agree on implemented ownership, limits, lifecycle/refusal postconditions and future families; real contract tests exercise declared calls. |
| FIT-01 | 01-02 | An integrator can read a field-by-field LibFuturo fit report covering currentness, time, media/sector delivery/swap, input, video, audio, backup and snapshots; unavailable current sources are explicitly blocking adoption, not native-core work. | ✓ SATISFIED | docs/libfuturo-fit.md maps all nine fields as current-source unknown and adoption blocked; native CMake has no LibFuturo dependency. No compatibility inference. |
| BUILD-01 | 01-01, 01-02 | A contributor can build and run the dependency-light C core and headless diagnostic with one documented local command on the available native host; language edition, tool versions and unqualified hosts are explicit. | ✓ SATISFIED | README → scripts/check.sh → scripts/check.py configures/builds/tests once. Fresh native run passes; recorded actual host/compiler/generator and untested matrix are explicit. |
| CORE-01 | 01-01 | A caller can create two isolated machine instances, reset and destroy them without shared mutable guest state or host I/O in machine execution. | ✓ SATISFIED | Per-handle core storage, no host file/clock/service calls; lifecycle_contract and execution/shared/installed peers exercise reset/load/destroy independence. |
| CORE-02 | 02-01, 02-02 | A caller can advance by a finite integer guest-time budget and observe exact consumed time, stop reason and deterministic same-time event ordering, including bounded failure paths. | ✓ SATISFIED | vs_instance_advance preflight, exact consumed ticks and input→SCU→master→slave order; execution_contract, execution_overflow, shared_machine_contract and installed bounds/partition checks pass. |
| CORE-03 | 02-01, 02-02 | An authored SH-2 guest diagnostic executes a documented instruction/memory subset with guest-side semantic results; unsupported instructions fail explicitly rather than silently succeeding. | ✓ SATISFIED | Real decoder and independent five guest-store literals; execution_contract checks unknown opcode, sticky fault, prior commit and atomic bad stores; runner and installed direct proof pass. |
| CORE-04 | 03-01 | A diagnostic observes shared-memory ordering across both SH-2 execution contexts and one explicitly modeled SCU DMA or interrupt interaction through the common scheduler; expectations cite independent source rationale. | ✓ SATISFIED | shared_machine_contract causal_path/causal_mutations/isa_literals and original shared rationale; real guest-produced WorkRAM-H bytes reach VRAM and guest stores, with 20/27/1 installed predicate. |
| INPUT-01 | 03-01 | A caller can supply fixed logical digital-pad state at named guest-time sampling boundaries and reproduce its guest-visible observations. | ✓ SATISFIED | Copied input events at 0/12 update latch before guest dispatch; causal_mutations tests timing and value changes; headless and installed guest result is 5. |
| MEDIA-01 | 04-01 | A host can admit a small documented in-memory track/sector descriptor and supply deterministic sector data through an explicit identity/request/result boundary without core filesystem access. | ✓ SATISFIED | vs_instance_media_replace/request/supply/read own metadata and bytes; media_contract copied_path and installed literal bytes exercise real native identity/tickets/data with no guest-time or host I/O. |
| MEDIA-02 | 04-01 | A caller receives bounded typed refusals for malformed layouts, overflow, out-of-range sectors, missing data and unsupported media, with specified guest/output state preservation. | ✓ SATISFIED | media_contract refusal_peers/layout_and_missing/missing_peers use sentinels and active equal-history continuation; execution_overflow privately covers exhausted counters; installed malformed/range/data cases pass. |
| MEDIA-03 | 04-01 | A caller can exercise reset, eject and replacement lifecycle cases using authored media and observe the documented active-media identity and failure postconditions. | ✓ SATISFIED | clear_execution_state clears work without mount/counter rewind; media_contract lifecycle and installed reset/load/eject/replace loop observe retained identity and invalidated pending/ready tickets. |
| SAVE-01 | 04-01 | An integrator can distinguish durable backup bytes from snapshots and exercise declared unsupported-operation refusals without mutation; no unimplemented save feature is advertised. | ✓ SATISFIED | Four distinct pointer-first unsupported entrypoints; persistence_contract checks both profiles, SIZE_MAX, caller storage and active guest/input/SCU/media continuation; installed public refusal checks pass. |
| OUT-01 | 01-02 | A caller can inspect raw video geometry/format and audio cadence/format capabilities, with unimplemented outputs explicitly unavailable rather than fabricated as Saturn output. | ✓ SATISFIED | profile_contract output checks and both runner records report unavailable raw formats/geometry/cadence with zero metadata; installed queries do not fabricate A/V. |
| RUN-01 | 02-02 | A headless runner builds/adopts the authored diagnostic, starts fresh state, applies fixed inputs and finite budgets, and emits machine-readable semantic results plus separate guest-time and implemented raw-output artifacts. | ✓ SATISFIED | src/headless.c public copied load/finite advance/read produces semantic JSON separate from guest accounting and unavailable A/V; direct and shared harnesses exercise fresh state. |
| RUN-02 | 03-02 | Repeated isolated runs with identical profile/content/input/budget produce matching semantic results and deterministic implemented raw outputs, without promoting repeatability to hardware accuracy. | ✓ SATISFIED | headless_interaction_record runs three fresh processes and compares declared deterministic fields; shared/installed whole-versus-partition tests agree. Repeatability remains distinct from hardware accuracy. |
| RUN-03 | 03-02 | The evidence harness distinguishes wrong expectations, missing/malformed output, timeout, boot/guest failure, crash and harness failure through deliberate negative controls; skipped evidence cannot pass. | ✓ SATISFIED | interaction_record failure_controls uses actual wrong/missing/malformed/deadline/guest-fault/crash/harness paths; required skip/absence is INCOMPLETE; direct controls and installed missing-artifact/wrong-value checks also pass. |
| RUN-04 | 03-02 | Each run records build, profile, content provenance, input schedule, time bounds, expected-result origin and unsupported behaviors without protected content or private paths. | ✓ SATISFIED | Strict runner/enriched schema, pinned manifests and actual runner digest cover build/profile/content/rights/input/time/origin/limits; admission/privacy/late-failure controls validate bounded omission and partial evidence. |
| PKG-01 | 05-01 | An independent consumer builds and runs against an installed/relocated core using only installed public headers and artifacts outside the source/build trees. | ✓ SATISFIED | installed_consumer.py installs existing build, relocates prefix, copies two consumer files outside roots, restricts lookup and verifies actual import/compile/link inputs; config/archive/header removal fails fresh lookup/build. |
| PKG-02 | 05-01 | That consumer exercises instance isolation, bounded advance, diagnostic semantics and refusal behavior through the public interface without internal headers or source-tree dependencies. | ✓ SATISFIED | tests/installed/consumer.c includes public header only, embeds original images and independent values, and actually tests isolated lifecycle, direct/shared bounds/results, media and persistence/refusal preservation. |
| QUAL-01 | 05-01 | A contributor can run the canonical fast check locally, with sanitizer checks where supported and a recorded compiler/host qualification matrix that marks unavailable environments untested. | ✓ SATISFIED | Fresh native canonical result and hash-matching retained post-final-code ASan/UBSan result each contain all twelve active passing named tests and observed Darwin/arm64 AppleClang/Unix Makefiles tuple; all others untested. |
| QUAL-02 | 05-01 | A maintainer can review a profile-scoped milestone evidence report, known gaps, measured local check critical path and next playable-route research, with publication, license and release authority still explicit. | ✓ SATISFIED | docs/qualification.md semantically reconciles all requirements, source/artifact identities, measured costs, conditional next-route primary research and limits/authority; current observation versus historical identity distinguished below. |

## Test Quality and Anti-Patterns

| Test group | Linked requirements | Active / skipped | Oracle and assertion strength | Verdict |
|---|---|---|---|---|
| Installed C consumer and Python harness | PKG-01/02, QUAL-01 | Active / 0 | Independent original instruction/literal values; actual compile/link/run, peers, sentinels, lifecycle transitions and deliberately broken package/value controls | PASS |
| Public lifecycle/profile/execution/shared/media/persistence contracts; private overflow seam | PROF, API, CORE, INPUT, MEDIA, SAVE, OUT | Active / 0 | Literal field/byte results, causal mutations, order/partition checks, refusal/continuation behavior; private unreachable counter tests are identified as private | PASS |
| Direct/shared headless records and fixture admission | EVID, RUN | Active / 0 | Independent reviewed/manual-derived expectations, three fresh processes, actual failure classification, provenance/privacy controls | PASS |

No disabled requirement tests, circular output-generated semantic oracles or insufficient status-only assertions were found. Reports intentionally write observed results; those results are not fed back as correctness expectations. Repeated-run equality proves repeatability only and is separately paired with literal semantic predicates. Debt-marker/placeholder scans found no unresolved markers or user-visible stub flows.

Adversarial checks targeted source/build fallback, false semantic success and missing/skipped evidence. All have real negative controls. Unimplemented hardware/boot/output capabilities are explicit scope limits rather than partially implemented current requirements. Current tests do not prove allocator OOM or hostile forged-pointer safety; the documented valid live-handle/storage preconditions apply and no such broader safety claim is made.

## Decision Coverage and Phase Gates

Canonical decision gate: no trackable decisions, 0/0; no unhonored entries. Context's substantive package, bounded evidence, qualification and owner-stop choices were checked against shipped artifacts. Independent exact-blob review is clean; all seven plan-authored ASVS L1 mitigations are closed, no accepted/open risk. Validation is green. UI vocabulary refers to the native public API; authoritative UI gate has no frontend evidence, and no visual UI is scoped.

The deferred PLAN human-check asks for executor/reviewer semantic document comparison, not owner approval. That comparison is recorded in the reviewed documents and performed again here against actual result identities, source behavior and rights statements. No test was invented to validate prose by keywords.

## Human Verification Required

None. All in-scope native/package behavior has actual automated evidence and the documentation received semantic review. Missing hardware, rights, hosts or external-source evidence remains missing; it does not become a fabricated manual UAT item.

## Gaps Summary

No current-phase or milestone requirement gap found; no deferred current-phase gap or advisory finding. Earlier reports retain historical evidence and append explicit current-state reconciliation; all five report covered sets/digests come from canonical verification.fingerprint, excluding mutable planning-root progress/model configuration and transient build outputs.

Qualification remains narrow: synthetic ticks/timestamps and work counts, waiting-only SLEEP with PC/resume reevaluation required before interrupts, one modeled guest-data SCU transfer, diagnostic logical latch and native authored sectors. No hardware timing/arbitration/accuracy, SCU MMIO, SMPC, guest CD, firmware/retail/disc boot, raw A/V, positive backup/snapshot format, broad platform support or playability is qualified. Current LibFuturo source/revision and mapping remain unknown/adoption blocked. Jo/Yaul/original playable routes are conditional research with unresolved complete rights/boot requirements. Publication, license/visibility, software version/release/hosted CI, protected assets, hardware and a new milestone remain owner-held boundaries.

---
_Verifier: gsd-verifier_


## Archive Location Reconciliation

The default installed milestone completion moved this phase without deleting evidence. Relative Markdown links and covered-file locations now point to the retained archive; canonical fingerprint recomputed from identical source and location-adjusted planning inputs. This is metadata maintenance, not a new behavior run or changed verdict. Final pre-archive fingerprint: `v4:sha256:c83040e791a6bc160d9012336833b4f5d57c2bde5a77b502f6d4c9b5213ec3cd`.
