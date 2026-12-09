---
phase: 19-safe-verification-floor
plan: 06
subsystem: installed-route-no-native
status: complete
tags: [installed-consumer, no-native, appkit-off, launch-review, non-canonical-evidence, ver-08]
requires:
  - phase: 19-05
    provides: sanitizer halt control, host-record counters, second launch review pattern
provides:
  - "--no-native route of tests/installed_consumer.py (route_outputs, require_appkit_off, require_no_native_products; codes no_native_requires_appkit_off, no_native_product)"
  - "copied consumer option VS_CONSUMER_APPKIT (default OFF, ON only from the native route)"
  - "non-canonical headless evidence names installed-headless.json, installed-headless-run.json, original-game-headless-evidence.json, installed-headless-artifacts"
  - "No-native installed route section in 19-LAUNCH-CHECK.md with review verdict, measured times and registration decision"
affects: [19-07]
tech-stack:
  added: []
  patterns: [single native predicate, assertions before first write and before first built-binary execution, author then independent review then first run]
key-files:
  created: []
  modified:
    - tests/installed_consumer.py
    - tests/installed/CMakeLists.txt
    - tests/qualification_evidence_contract.py
    - README.md
    - AGENTS.md
    - .planning/phases/19-safe-verification-floor/19-LAUNCH-CHECK.md
key-decisions:
  - "19-06: installed_no_native is not registered in CTest; the sanitize route took 15.539 s against the 14.6 s fit bound (D-14)"
  - "19-06: no-native evidence uses distinct mode, names and canonical false, and validate_evidence rejects it as evidence_schema, so it cannot stand in for canonical installed evidence"
requirements-completed: [VER-08]
duration: "about 20 min for the continuation (Tasks 1 and 2 were earlier)"
completed: 2026-12-01
actuals:
  tokens: 14000
  tasks: 3
  commits: 3
commits: 3
plan_head_before: f9b1e9017be23d2d50ec20a9600194c0f361a018
plan_head_after: de550af
---

# Phase 19 Plan 06: No-native installed route Summary

**`tests/installed_consumer.py --no-native` installs, relocates and exercises the headless consumers on an AppKit-OFF tree without building or launching any AppKit or AVFAudio target, passed independent review before first use, and ran green in plain (5.46 s) and sanitize (15.54 s) modes with non-canonical evidence; it is not registered in CTest because the sanitize time exceeds the fit bound.**

## Tasks

| Task | Name | Commit | Files |
| ---- | ---- | ------ | ----- |
| 1 | Implement the no-native route (TDD) | e03157e (RED), addc747 (GREEN) | installed_consumer.py, installed/CMakeLists.txt, qualification_evidence_contract.py |
| 2 | Independent native-launch review (checkpoint) | none (verdict `approved` at addc747 from a separate read-only reviewer, resolved by the orchestrator) | none |
| 3 | First runs, measurement, registration decision, documentation | de550af | 19-LAUNCH-CHECK.md, README.md, AGENTS.md |

## Observations (Task 3, each run once at the reviewed commit addc747)

- Precondition re-checked: `git diff --exit-code addc747 -- scripts tests src include CMakeLists.txt` exited 0 before the first run.
- Plain (`build/headless`, `--no-native`): exit 0, status pass, mode headless, canonical false; route elapsed 5.463 s, command wall 6 s. Report SHA-256 `6c0efe263c3e3fb860add22eb8f88471ba4c4b0fe1a85e5a9aadde632db6f394`.
- Sanitize (`build/headless-sanitize`, `--sanitize --no-native`): exit 0, status pass, mode headless-sanitize, canonical false; route elapsed 15.539 s, command wall 16 s. Report SHA-256 `a52127e0cd771080cd13376b07f81d444f267e1398bc124dbd68a5b393894397`.
- Record assertion passed in both trees; no `installed-consumer.json` exists in either. Both runs are under 36 s of the 40 s internal limit; no deadline failure; no sanitizer report, so no D-10 question arose.
- Registration (D-14): not registered. Sanitize 15.539 s exceeds the 14.6 s fit bound by 0.94 s (plain 5.463 s fits). No CTest, REQUIRED, HEADLESS or LOCK_GROUPS change, so there was no selection change needing a further review.
- README.md and AGENTS.md document the separate headless installed command, its non-canonical evidence and that `--native` stays unauthorized.

## Deviations from Plan

None - plan executed exactly as written. Task 1 verification ran in the earlier session. The wave gate and `scripts/check.sh` were not run by this executor.

## Unobserved (stated limits, D-21)

- Behavior under real host load and run-to-run variance: each route ran once; the sanitize time sits 0.94 s above the fit bound, so a faster host could flip the registration decision, which stays a later, reviewed selection change.
- The canonical native installed route was never run, so the unchanged native branch and the `VS_CONSUMER_APPKIT=ON` path are validated only by pure tests and review, not by observation.
- The plain `./scripts/check.sh --headless` run is the orchestrator's wave gate.

## Known Stubs

None.

## Threat Flags

None. T-19-19 (default-off option, single predicate, cache and product assertions, review before first run), T-19-20 (distinct names and mode, canonical false, validator rejection test) and T-19-21 (native passes ON, compile-input closure still requires the Objective-C sources) are mitigated as written; T-19-SC: only the local `cmake --install` of this project ran, no package-manager install.

## Self-Check: PASSED

- tests/installed_consumer.py, tests/installed/CMakeLists.txt, 19-LAUNCH-CHECK.md exist.
- Commits e03157e, addc747 and de550af are ancestors of HEAD.
