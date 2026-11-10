---
phase: 01-executable-instance-and-profile-contract
verified: 2026-11-10T07:36:00Z
status: passed
score: 7/7 must-haves verified
covered_files:
  - .gitignore
  - .planning/milestones/v1.0-phases/01-executable-instance-and-profile-contract/01-01-PLAN.md
  - .planning/milestones/v1.0-phases/01-executable-instance-and-profile-contract/01-01-SUMMARY.md
  - .planning/milestones/v1.0-phases/01-executable-instance-and-profile-contract/01-02-PLAN.md
  - .planning/milestones/v1.0-phases/01-executable-instance-and-profile-contract/01-02-SUMMARY.md
  - .planning/milestones/v1.0-phases/01-executable-instance-and-profile-contract/01-CONTEXT.md
  - .planning/milestones/v1.0-phases/01-executable-instance-and-profile-contract/01-REVIEW-DISPOSITION.md
  - .planning/milestones/v1.0-phases/01-executable-instance-and-profile-contract/01-REVIEW.md
  - .planning/milestones/v1.0-phases/01-executable-instance-and-profile-contract/01-SECURITY.md
  - .planning/milestones/v1.0-phases/01-executable-instance-and-profile-contract/01-VALIDATION.md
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
  - tests/installed/CMakeLists.txt
  - tests/installed/consumer.c
  - tests/installed_consumer.py
  - tests/interaction_record.py
  - tests/lifecycle_smoke.c
  - tests/profile_contract.c
covered_digest: "v4:sha256:0b210db17e931ae608d816feff336443d8670d669ffeb18a56ac080683a414fe"
behavior_unverified: 0
overrides_applied: 0
re_verification:
  previous_status: passed
  previous_score: "7/7"
  gaps_closed: []
  gaps_remaining: []
  regressions: []
decision_coverage:
  honored: 5
  total: 5
  not_honored: []
human_verification: []
---

# Phase 1: Executable Instance and Profile Contract Verification

**Phase Goal:** As a core integrator, I want to build a small native executable, use isolated public machine instances, and inspect the diagnostic profile and host/core contract, so that I can integrate the core without mistaking unavailable behavior for support.
**Verified:** 2026-11-10T01:51:57Z
**Status:** passed
**Re-verification:** No

## User Flow Coverage

User story: As a core integrator, I want to build a small native executable, use isolated public machine instances, and inspect the diagnostic profile and host/core contract, so that I can integrate the core without mistaking unavailable behavior for support.

| Step | Expected | Evidence | Status |
|---|---|---|---|
| Build and run the local check | The documented command builds the native C17 library and runs the public checks. | ./scripts/check.sh completed; all 4 CTest cases passed. | ✓ |
| Run the headless executable | It exercises two public handles and prints its profile and evidence limits. | build/native/virtuasaturn-headless exited 0; it reports profile=direct-diagnostic, unavailable boot/A/V and lifecycle-only evidence. | ✓ |
| Inspect the integration contract | Implemented APIs, future operation requirements, refusal rules and LibFuturo uncertainty are distinct. | README links docs/api-contract.md and docs/libfuturo-fit.md; review disposition records removal of unsupported historical claims. | ✓ |

## Goal Achievement

### Observable Truths

| # | Truth | Status | Evidence |
|---|---|---|---|
| 1 | Profile fields distinguish machine/revision, area, video timing, boot, media and peripherals, with unqualified dimensions explicit. | ✓ VERIFIED | src/core.c:11-23; src/headless.c:24-39,107-115; profile_contract checks each field. |
| 2 | Direct-diagnostic injection is distinguished from unavailable retail IPL, firmware and disc boot. | ✓ VERIFIED | Profile route and three unavailable flags are queried, tested and printed. |
| 3 | A documented native command builds the dependency-light C17 core and runs the headless diagnostic. | ✓ VERIFIED | README documents the command and tool/host limits; fresh ./scripts/check.sh passed all 4 CTest cases. |
| 4 | Two public lifecycle handles have separate reset observations; resetting/destroying one leaves the other usable, with no host-service I/O in lifecycle code. | ✓ VERIFIED | src/core.c keeps reset metadata per handle; tests/lifecycle_smoke.c and the named lifecycle_contract test exercise isolation and cleanup. This does not qualify guest CPU/RAM isolation: no guest state or execution exists. |
| 5 | Integrators can inspect implemented versus future lifecycle, time, input, A/V, media, persistence and refusal semantics. | ✓ VERIFIED | include/virtuasaturn/core.h and docs/api-contract.md document implemented declarations and future requirements; the semantic review and disposition are recorded. |
| 6 | Raw video/audio queries report unavailable formats and metadata without fabricated output. | ✓ VERIFIED | tests/profile_contract.c checks unavailable descriptors and refusal preservation; the executable prints unavailable A/V. |
| 7 | LibFuturo fit is mapped for currentness and all required fields; unknown current sources block adoption only and native work has no dependency. | ✓ VERIFIED | docs/libfuturo-fit.md contains nine rows; CMakeLists.txt has no LibFuturo dependency. |

**Score:** 7/7 truths verified (0 present, behavior-unverified)

### Required Artifacts

| Artifact | Expected | Status | Details |
|---|---|---|---|
| include/virtuasaturn/core.h | Public lifecycle/profile/capability API | ✓ VERIFIED | Substantive declarations, included by the executable and tests. |
| src/core.c | Instance-local lifecycle and profile/query implementation | ✓ VERIFIED | Substantive, linked into the static library; no file/clock/device I/O. |
| src/headless.c | Public-API native diagnostic | ✓ VERIFIED | Queries profile/capabilities and runs a two-handle lifecycle flow. |
| scripts/check.sh | Canonical native build/test command | ✓ VERIFIED | Configures, builds and runs nonempty CTest with failure propagation. |
| tests/lifecycle_smoke.c | Lifecycle/refusal regression checks | ✓ VERIFIED | Active behavioral checks for isolation, refusal preservation and cleanup. |
| tests/profile_contract.c | Profile and unavailable-output checks | ✓ VERIFIED | Active field-by-field value and refusal checks. |
| docs/api-contract.md | Implemented/future operation and refusal contract | ✓ VERIFIED | Complete operation-family table; linked from README. |
| docs/libfuturo-fit.md | Field-level fit assessment | ✓ VERIFIED | Currentness plus time, sectors, media swap, input, video, audio, backup and snapshots. |
| README.md | Build command and qualification boundary | ✓ VERIFIED | Documents native and sanitizer commands and evidence limits. |

### Key Link Verification

| From | To | Via | Status | Details |
|---|---|---|---|---|
| src/headless.c | include/virtuasaturn/core.h | Public API calls | WIRED | Header is included; profile, output and lifecycle calls are present. |
| scripts/check.sh | CMakeLists.txt | Configure/build/CTest | WIRED | Script configures repository root, builds and runs CTest; fresh run passed. |
| src/headless.c | src/core.c | Static-library queries | WIRED | CMake links the executable to the library built from src/core.c; observed output matches queried values. |
| docs/api-contract.md | include/virtuasaturn/core.h | Implemented-symbol list | WIRED | Relative link resolves and declarations match the header. |
| README.md | scripts/check.sh | Documented command | WIRED | Exact documented command was exercised. |

### Data-Flow Trace (Level 4)

| Artifact | Data | Source | Produces Real Data | Status |
|---|---|---|---|---|
| src/headless.c | Profile and boot fields | Immutable profile returned by vs_profile_get in src/core.c | Yes; declared profile metadata, not guest measurements. | ✓ FLOWING |
| src/headless.c | Video/audio values | Explicit unavailable descriptors in src/core.c | Yes; unavailable/unknown values, not fabricated output. | ✓ FLOWING |
| src/headless.c | Reset observations | Per-handle state in src/core.c | Yes; lifecycle metadata is stored on each handle. | ✓ FLOWING |

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
|---|---|---|---|
| Native build and checks | ./scripts/check.sh | Exit 0; 4/4 CTest cases passed. | ✓ PASS |
| Sanitized checks | ./scripts/check.sh --sanitize | Exit 0; 4/4 CTest cases passed under ASan/UBSan. | ✓ PASS |
| Instance reset/cleanup transition | ctest --test-dir build/native --output-on-failure -R '^lifecycle_contract$' | Exit 0; named test passed. | ✓ PASS |
| Inspect the integrator output | build/native/virtuasaturn-headless | Exit 0; profile, boot/A/V limits and lifecycle-only boundary printed. | ✓ PASS |

This verification relies on current implementation and test evidence, not a test-first history claim. The summaries state that Plan 2 has no separate RED/GREEN sequence and source work was committed together.

### Probe Execution

Not applicable: no probe-based verification is declared or present under scripts/.

### Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
|---|---|---|---|---|
| PROF-01 | 01-01, 01-02 | Separate, explicitly qualified profile dimensions | ✓ SATISFIED | Profile query, executable output and field-by-field checks. |
| PROF-02 | 01-01, 01-02 | Distinguish diagnostic injection from retail boot routes | ✓ SATISFIED | Route and unavailable flags are tested and printed. |
| API-01 | 01-01, 01-02 | Inspect lifecycle, future host/core contract and refusal postconditions | ✓ SATISFIED | Header and implemented/future matrix reviewed against one another. |
| FIT-01 | 01-02 | Field-level LibFuturo mapping and currentness boundary | ✓ SATISFIED | Nine-row report labels unknown current sources as adoption-only blocker. |
| BUILD-01 | 01-01, 01-02 | One documented native build/run command with qualification limits | ✓ SATISFIED | Canonical checks pass; README records tool and host scope. |
| CORE-01 | 01-01 | Independent public lifecycle instances | ✓ SATISFIED | Lifecycle test and headless two-instance run pass; no guest isolation claim. |
| OUT-01 | 01-02 | Query raw outputs without fabricating unavailable A/V | ✓ SATISFIED | Descriptor values and refusal cases pass. |

No other requirement is mapped to Phase 1 outside these plans.

### Test Quality Audit

| Test File | Linked Requirement | Active | Skipped | Circular | Assertion Level | Verdict |
|---|---|---:|---:|---:|---|---|
| tests/lifecycle_smoke.c | BUILD-01, CORE-01, PROF-02 | Yes | 0 | No | Behavioral/value | PASS |
| tests/profile_contract.c | PROF-01, PROF-02, OUT-01 | Yes | 0 | No | Field/value/refusal | PASS |

No disabled tests or generated expected-value fixtures were found. API-01 and FIT-01 are semantic documentation requirements; the review artifacts record their independent review rather than treating prose checks as automated tests.

### Anti-Patterns Found

No unresolved TBD/FIXME/XXX markers, placeholder implementations, empty lifecycle handlers, or console-only stubs were found in implementation files.

### Decision Coverage

All 5 trackable decisions in 01-CONTEXT.md are honored; the decision-coverage gate reported no unhonored decisions.

### Human Verification Required

N/A — this native core/foundation phase has no visual UI or external-service behavior. The planned semantic document review is recorded, and the command-line flow/output were exercised above. No behavior-dependent truth remains untested.

### Gaps Summary

No Phase 1 goal gaps were found. Evidence is limited to native lifecycle handles, immutable profile queries and explicitly unavailable output descriptors. The code does not execute guest instructions or implement guest CPU/RAM, media, firmware/retail boot, or A/V; this report does not qualify guest isolation, hardware accuracy or retail compatibility. Current LibFuturo source uncertainty remains an adoption constraint as specified.

---

_Verified: 2026-11-10T01:51:57Z_
_Verifier: the agent (gsd-verifier)_


## Final-state revalidation — 2026-11-10T07:36:00Z

**Status: passed.** Original dated sections above remain historical evidence; statements such as “no guest execution” describe the earlier slice, not the final checkout. This revalidation supersedes their current-state interpretation and binds the frontmatter fingerprint to the final source. Previous verification: 2026-11-10T01:51:57Z; previous score 7/7; no gaps or regressions. All 7/7 previously established truths remain VERIFIED, with zero behavior-unverified items or overrides.

Fresh verifier `./scripts/check.sh` exited 0: all twelve named CTests ran and passed, including the earlier lifecycle/profile/output/execution/shared/media/persistence behavior and the independent installed consumer. Whole native check: 4.715406s; CTest: 4.162749s. The retained final-code sanitizer result reports 9.858806s and twelve passing, unskipped tests. Independently checked all 27 recorded source identities, built archive/headless/CTest-result identities, and installed-result hash against current files in both modes: no mismatches. Sanitizer evidence was reused, not rerun.

| Requirement | Source Plan | Description | Status | Current source and behavioral evidence |
|---|---|---|---|---|
| PROF-01 | 01-02 | A developer can identify the initial diagnostic profile with separate machine/revision assumptions, area, video timing, boot route, media and peripheral fields; unsupported dimensions are explicit. | ✓ SATISFIED | tests/profile_contract.c checks both immutable profile records; core fields and docs/api-contract.md separate machine/revision/area/timing/boot/media/peripheral. |
| PROF-02 | 01-01, 01-02 | A developer can distinguish direct diagnostic injection from retail IPL, firmware and disc boot in every result and support statement. | ✓ SATISFIED | vs_profile_get plus profile_contract, headless runner and installed direct queries retain diagnostic injection and unavailable IPL/firmware/disc flags. |
| API-01 | 01-01, 01-02 | An integrator can inspect a documented instance/lifecycle, system/profile, media, input sampling, bounded time, raw output, reset/eject/replace and error contract with refusal postconditions before interface freeze. | ✓ SATISFIED | include/virtuasaturn/core.h and docs/api-contract.md agree on implemented ownership, limits, lifecycle/refusal postconditions and future families; real contract tests exercise declared calls. |
| FIT-01 | 01-02 | An integrator can read a field-by-field LibFuturo fit report covering currentness, time, media/sector delivery/swap, input, video, audio, backup and snapshots; unavailable current sources are explicitly blocking adoption, not native-core work. | ✓ SATISFIED | docs/libfuturo-fit.md maps all nine fields as current-source unknown and adoption blocked; native CMake has no LibFuturo dependency. No compatibility inference. |
| BUILD-01 | 01-01, 01-02 | A contributor can build and run the dependency-light C core and headless diagnostic with one documented local command on the available native host; language edition, tool versions and unqualified hosts are explicit. | ✓ SATISFIED | README → scripts/check.sh → scripts/check.py configures/builds/tests once. Fresh native run passes; recorded actual host/compiler/generator and untested matrix are explicit. |
| CORE-01 | 01-01 | A caller can create two isolated machine instances, reset and destroy them without shared mutable guest state or host I/O in machine execution. | ✓ SATISFIED | Per-handle core storage, no host file/clock/service calls; lifecycle_contract and execution/shared/installed peers exercise reset/load/destroy independence. |
| OUT-01 | 01-02 | A caller can inspect raw video geometry/format and audio cadence/format capabilities, with unimplemented outputs explicitly unavailable rather than fabricated as Saturn output. | ✓ SATISFIED | profile_contract output checks and both runner records report unavailable raw formats/geometry/cadence with zero metadata; installed queries do not fabricate A/V. |

Source→behavior links remain substantive: public calls reach per-instance implementation, guest results come from actual copied-image execution and memory reads, and native media bytes come from host supply into owned storage. Existing named tests exercise state transitions/refusal postconditions; none are verified on symbol presence alone. The relocated installed consumer independently checks direct 19-tick results and shared 20 timestamps/27 attempts/one transfer plus media/persistence isolation/refusals. Actual missing config/archive/header and wrong-expectation controls pass their required failure checks.

The public qualification document's native artifact/timing table identifies the earlier execution run. Fresh verifier identities are recorded in [Phase 5 verification](../05-installed-consumer-and-milestone-qualification/05-VERIFICATION.md); fresh installation changes archive metadata through macOS ranlib. No historical aggregate digest is represented as unchanged. Current canonical `verification.fingerprint` output supplies the exact covered set/digest above; mutable roadmap/state/model-routing configuration is not machine input and is excluded.

No unresolved debt markers, disabled requirement tests, circular semantic oracles, hollow data paths, newly unsupported behavior or human-verification items were found. Scope remains synthetic diagnostic execution/native media, waiting-only SLEEP (PC/resume must be revisited for interrupts), no hardware timing/accuracy, guest CD, raw A/V, retail/firmware boot, positive persistence or playability. Other host/tool tuples are untested; current LibFuturo source and complete playable-route rights remain unknown. Publication/license/hardware/new-milestone stops remain intact.

### Advisory (New Scope, Unevidenced)

None. No new blocking scope or deferred current-phase gap was introduced.


## Archive Location Reconciliation

The default installed milestone completion moved this phase without deleting evidence. Relative Markdown links and covered-file locations now point to the retained archive; canonical fingerprint recomputed from identical source and location-adjusted planning inputs. This is metadata maintenance, not a new behavior run or changed verdict. Final pre-archive fingerprint: `v4:sha256:563fdc70238cdfcd33561c880f308bba4508dd99a6856485b1ae539d24e312ad`.
