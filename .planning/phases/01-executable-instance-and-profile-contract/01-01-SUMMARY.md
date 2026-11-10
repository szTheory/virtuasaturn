---
phase: 01-executable-instance-and-profile-contract
plan: "01"
subsystem: core
tags: [c17, lifecycle, native, contract]
requires: []
provides: [native lifecycle static core and executable]
affects: [bounded-sh2-diagnostic-execution]
tech-stack:
  added: [C17, CMake, CTest]
  patterns: [opaque-instance, host-core-separation]
key-files:
  created: [CMakeLists.txt, include/virtuasaturn/core.h, src/core.c, src/headless.c, scripts/check.sh, tests/lifecycle_smoke.c, .gitignore]
  modified: []
requirements-completed: [BUILD-01, CORE-01, PROF-02, API-01]
metrics:
  duration: not-measured
  tasks: 2
  commits: 1
completed: 2026-11-09
status: complete
---

# Phase 1 Plan 01 Summary

**A strict C17 static core and public-header executable exercise isolated lifecycle handles and refusal-safe cleanup.**

## Accomplishments

- Native CMake/CTest entry point and ASan/UBSan option.
- Opaque create/reset/query/destroy lifecycle with instance-local reset generations.
- Runtime lifecycle/refusal checks remain effective with NDEBUG.

## Task Commits

Tasks 1 and 2 are contained in real commit `0417270` (`feat(01-01): add verified C17 lifecycle and profile scaffold`). This shared final-source commit also contains the Plan 2 profile/capability implementation; it is not represented as separate atomic task commits.

## Verification

Fresh `./scripts/check.sh` and `./scripts/check.sh --sanitize` both pass all four CTest checks on the native macOS arm64 host. Public lifecycle, null/unsupported/occupied-output refusals, independent cleanup, separate profile fields and unavailable A/V descriptors are exercised. Header/docs alignment was independently reviewed. No guest instructions, Saturn RAM/devices, firmware/disc boot or A/V generation is implemented.

## Decisions Made

C17 with libc-only static core, CMake/CTest and explicit unavailable capabilities. Host owns files, clocks, presentation and durable writes. LibFuturo current contract is unknown and adoption remains blocked only.

## Deviations from Plan

Task-by-task RED/GREEN commits were not created. Automatic approval review initially rejected the source commit on main. After explicit owner approval, the parent committed the final verified source as one shared source commit and the docs separately. This summary reports the real history and does not retroactively claim an atomic test-first sequence. Plan 1 recorded a valid initial behavioral RED run; Plan 2 did not retain a separate RED evidence sequence. Functional verification and workflow history are separate.

## Threat Flags

None newly found. Planned C boundary threats are reviewed in 01-REVIEW.md and the security audit; C pointer lifetimes/storage validity remain caller preconditions, not a sandbox claim.

## Issues Encountered

The commit approval stop is resolved by the owner's explicit authorization for local Phase 1 commits on main; no push/publication was authorized. The one independent review warning (uncited historical LibFuturo claims) was fixed by removing unsupported details; 01-REVIEW-DISPOSITION.md records the disposition.

## Next Phase Readiness

Lifecycle and query seam is available for later guest execution. This plan does not qualify CPU/RAM isolation, guest-time behavior or any Saturn hardware profile. Allocation-failure preservation is source-inspected, not dynamically forced. No owner setup needed for this native proof.

## Self-Check: PASSED

Implementation files exist, cited commits exist on this branch, and current normal/sanitized checks pass. Historical execution reports remain an audit trail of the earlier approval stop.
