---
phase: "04"
slug: bounded-media-and-refusal-safe-lifecycle
status: draft
nyquist_compliant: false
wave_0_complete: false
created: 2026-11-10
---
# Phase4 Validation Strategy

C17/CMake/CTest and existing sanitizer mode. Canonical `./scripts/check.sh`, `./scripts/check.sh --sanitize`; same configured GSD regression command. Planner fills exact task map. No new framework/dependency, watch mode or manual UAT.

| Slice | Requirements | Retained observable behavior | Command | Status |
|---|---|---|---|---|
| Native media tracer | MEDIA-01 | actual copied descriptor/ticket/response/read bytes, no host I/O or fake guest CD | `./scripts/check.sh` | pending |
| Bounds/lifecycle | MEDIA-02/03 | malformed/overflow/range/missing/stale/unsupported refusal plus peer continuation, identity/reset/eject/replace | `./scripts/check.sh` | pending |
| Unsupported persistence | SAVE-01 | every declared backup/snapshot operation preserves caller/state and returns unsupported | `./scripts/check.sh` | pending |
| Safety/regression | all | private unreachable counter limits, all previous native/headless checks | `./scripts/check.sh --sanitize` | pending |

Original sector source/recipe/rights and independent expected bytes must be inspectable. Manual semantic review stays explicit; it does not qualify physical media, protected rights or durable storage. Exact task map/status updates follow actual plans and fresh checks.
