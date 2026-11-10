---
phase: 01-executable-instance-and-profile-contract
verified: 2026-11-10T01:51:57Z
status: passed
score: 7/7 must-haves verified
covered_files:
  - .gitignore
  - .planning/phases/01-executable-instance-and-profile-contract/01-01-PLAN.md
  - .planning/phases/01-executable-instance-and-profile-contract/01-01-SUMMARY.md
  - .planning/phases/01-executable-instance-and-profile-contract/01-02-PLAN.md
  - .planning/phases/01-executable-instance-and-profile-contract/01-02-SUMMARY.md
  - .planning/phases/01-executable-instance-and-profile-contract/01-CONTEXT.md
  - .planning/phases/01-executable-instance-and-profile-contract/01-REVIEW-DISPOSITION.md
  - .planning/phases/01-executable-instance-and-profile-contract/01-REVIEW.md
  - .planning/phases/01-executable-instance-and-profile-contract/01-SECURITY.md
  - .planning/phases/01-executable-instance-and-profile-contract/01-VALIDATION.md
  - CMakeLists.txt
  - README.md
  - docs/api-contract.md
  - docs/libfuturo-fit.md
  - include/virtuasaturn/core.h
  - scripts/check.sh
  - src/core.c
  - src/headless.c
  - tests/lifecycle_smoke.c
  - tests/profile_contract.c
covered_digest: "v4:sha256:5069212e6f9a680a00a5a59bd98f495d402759041280e1659e1a025170b02c4d"
behavior_unverified: 0
overrides_applied: 0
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
