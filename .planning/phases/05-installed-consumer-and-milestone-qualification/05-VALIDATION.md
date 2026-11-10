---
phase: "05"
slug: installed-consumer-and-milestone-qualification
status: draft
nyquist_compliant: false
wave_0_complete: false
created: 2026-11-10
---
# Phase5 Validation Strategy

Existing C17/CMake/CTest/Pythonstdlib; canonical native/sanitizer commands and bounded test deadlines. Planner fills exact tasks. No new package, watchmode, CIpublication or humanUAT.

| Slice | Requirements | Retained observable evidence | Command | Status |
|---|---|---|---|---|
| Installed consumer tracer | PKG-01/02 | installed thenrelocated outside-root build/run usingonly publicheader/archive, actualguestsemantics/refusals | `./scripts/check.sh` | pending |
| Package adversarial/sanitizer | PKG-01/02 QUAL-01 | missingartifact nofallback, wrongexpectation failure, sanitizer importedruntime/link success, alloldtests | `./scripts/check.sh --sanitize` | pending |
| Qualification | QUAL-01/02 | actualhost/compiler matrix, measuredcanonical/consumer timings, artifactidentities and exactlimits/source-reviewednext-routefacts | `./scripts/check.sh` | pending |

Metadata prose is reviewed against implementation/evidence, not rubber-stamped by keyword tests. Rights/hardware/externalplatform unknowns are explicit limits. Independent native consumer is not physical Saturn truth. Final verifier reconciles all prior observable requirements against the final installed/native state.
