---
phase: "05"
slug: installed-consumer-and-milestone-qualification
status: validated
nyquist_compliant: true
wave_0_complete: true
created: 2026-11-10
---
# Phase5 Validation Strategy

Existing C17/CMake/CTest/Python standard library provides the complete test infrastructure. No Wave 0 scaffold or dependency is needed: the first tracer creates a real failing restricted package lookup before adding the export. No public CI, publication or owner UAT is required. Compliance marks the plan's sampling coverage, not a passing implementation.

| Task | Requirements | Retained observable evidence | Automated command | Status |
|---|---|---|---|---|
| 05-01 Task 1: installed direct tracer | PKG-01, PKG-02 | `installed_consumer` CTest installs already-built core, moves prefix with old prefix absent, builds copied public-only consumer outside both roots, checks imported/build inputs and original direct results/isolation/refusals | `./scripts/check.sh` | green |
| 05-01 Task 2: shared/media and adversarial expansion | PKG-01, PKG-02, QUAL-01 | Same CTest runs original shared/input/SCU and media/persistence contracts; separately missing config/archive/header fail fresh builds, wrong actual expectation is nonzero; sanitizer target supplies runtime with no hidden link workaround; native export clean | `./scripts/check.sh && ./scripts/check.sh --sanitize` | green |
| 05-01 Task 3: final observed qualification | QUAL-01, QUAL-02 | Actual compiler/host/artifact identities, configure/build/test/consumer and total timings in `build/{native,sanitize}/check-evidence.json` and `installed-consumer.json`; all-requirement map and limits in `docs/qualification.md` | `./scripts/check.sh && ./scripts/check.sh --sanitize` | green |

`./scripts/check.sh` remains the canonical native entry; sanitizer mode has the same full coverage. Existing eleven tests observed by `ctest --test-dir build/native -N` during planning remain: headless_interaction_record, lifecycle_headless, headless_diagnostic_record, lifecycle_contract, profile_contract, output_capabilities, execution_contract, execution_overflow, shared_machine_contract, media_contract and persistence_contract. New installed_consumer runs once in each mode. Internal overflow evidence stays internal, distinct from installed public coverage.

Installed harness overall deadline is below its 45-second CTest timeout, individual commands at most ten seconds, and each final canonical command has a 60-second total budget with process-group cleanup. Reuse existing capped collector and raw-output omission policy; failure preserves prior normalized observations and returns nonzero. No required skip, absent control or fallback can pass. No extra core configure/build is nested in the installed proof.

Dependency sampling is sequential in one Wave 1 plan: direct installed tracer → shared/media/negative expansion → final measurement/report. Meaningful RED/GREEN observations precede behavior changes; rerun only after changes or unresolved failures. Fresh result fingerprints bind the final evidence to actual artifacts.

Metadata and rights prose are reviewed semantically against implementation, result files and cited primary research; keyword tests do not establish those facts. The report maps all twenty-four requirements individually, preserving synthetic timing/VRAM/native-media boundaries, unavailable raw A/V/retail boot/persistence/hardware and untested hosts. Conditional next-route research adopts/downloads nothing. Current LibFuturo source remains unknown and adoption blocked. Final verifier reconciles prior covered reports/fingerprints and still-true requirements with final installed/native regression evidence without re-executing completed plans or duplicating unchanged reviews. Temporary model routing restoration is an orchestrator handoff, not core configuration or disabled gates.

## Validation Audit

All three tasks are green against the final native and sanitizer canonical reports after the last source change. Every twelve named CTests ran exactly once without skip/failure in each mode, including real relocated external consumption and deliberate missing/wrong controls. Independent semantic document review corrected the ambient compiler-flag claim. No coverage gaps were found; no new infrastructure or gap-generation agent is needed. No hardware/rights/host evidence is fabricated.
