# Walking Skeleton — VirtuaSaturn

Phase: 1. Planned 2026-11-09; implementation evidence pending.

## Capability to Prove End-to-End

A contributor builds a native executable against the public C header and static library, creates two independent lifecycle instances, resets and destroys them, and queries a truthful diagnostic profile and unavailable raw outputs.

## Architectural Decisions

| Decision | Choice | Rationale |
|---|---|---|
| Language/build | Strict C17, CMake 3.21+, CTest, libc only | Installed Clang 21/CMake 4.4 probe supports the recommendation; full build remains to run. |
| Core | Static library, opaque allocated instances | Small source API, no early ABI promise; all mutable lifecycle state belongs to its instance. |
| Entry point | Public-header-only headless executable | Real caller-to-core path without frontend or internal-header dependencies. |
| State observation | Instance-local reset generation | Proves lifecycle observation separation only; no guest CPU/RAM isolation evidence. |
| Host boundary | Host owns files, clocks, physical input, presentation and durable writes | Core lifecycle invokes no host callbacks or I/O. |
| Data layout | Public header in include/virtuasaturn; core and immutable metadata in src/core.c; executable in src/headless.c; C checks in tests | One narrow native seam; no additional data framework. |
| Local run | ./scripts/check.sh; --sanitize for native sanitizers | Builds and runs a nonempty bounded CTest suite, propagating failures. |
| Integration | LibFuturo field report only | Current source is unverified; adoption blocked, native work independent. |

## Native Stack Coverage

The generic web skeleton is adapted to this library: no UI, database, authentication, routing, network service or deployment exists. Its real interaction is the executable invoking lifecycle/profile/capability calls; its read/write is instance-local lifecycle state. Native local execution is the complete stack. Neither an external API nor a database is needed.

Completion requires the actual strict build, headless run, public contract checks and supported native sanitizer run. This planning record claims none have run yet.

## Subsequent Slices

Phase 2 adds bounded authored SH-2 execution; Phase 3 adds shared-machine/input evidence; Phase 4 adds bounded media and refusal-safe lifecycle; Phase 5 adds installed/relocated consumer qualification. This phase does not implement those capabilities. No fake guest time, A/V or hardware qualification is part of the skeleton.
