---
phase: 19-safe-verification-floor
plan: 05
subsystem: sanitizer-control-and-host-record
status: complete
tags: [sanitizer, control, ctest, audio-host-record, self-test, launch-review, ver-03, ver-05]
requires:
  - phase: 19-04
    provides: report detector, halting flags, failure patterns on every test
provides:
  - tests/sanitizer_halt_control.c and tests/sanitizer_halt_contract.py (codes halt_not_observed, report_missing, wrong_failure), registered as CTest sanitizer_halt_contract
  - check.py scrub_sanitizer_environment and stage_failure_code (failure code <stage>_sanitizer_report ahead of <stage>_collection)
  - input_touches and config_changes asserted in both audio records with mutations, exact engine error bound, SELF_TEST_COMPLETING_DEADLINE 3.0
  - appkit_audio_runner_self_test registered on every platform; HEADLESS and REQUIRED at 35 names
  - second independent launch review and first-run observations in 19-LAUNCH-CHECK.md
affects: [19-06, 19-07]
tech-stack:
  added: []
  patterns: [author, independent review, then first run; mode-aware control whose halting half is vacuous in plain mode]
key-files:
  created:
    - tests/sanitizer_halt_control.c
    - tests/sanitizer_halt_contract.py
  modified:
    - CMakeLists.txt
    - scripts/check.py
    - tests/appkit_audio_runner.py
    - tests/qualification_evidence_contract.py
    - .planning/phases/19-safe-verification-floor/19-LAUNCH-CHECK.md
key-decisions:
  - "19-05: the must-fail evidence is one recover-mode build of the control plus a scratch CTest project under ignored build/, never a registered red test and never WILL_FAIL"
  - "19-05: the longer 3.0 s deadline applies only to the self-test's two completing synthetic children; every CHILD_DEADLINES entry, the native run's deadlines and every CTest TIMEOUT stay unchanged"
requirements-completed: [VER-03, VER-05]
duration: "about 45 min across the authoring and the continuation"
completed: 2026-12-01
actuals:
  tokens: 11000
  tasks: 3
  commits: 2
commits: 2
plan_head_before: 0f83fe0738ba507027d28ab6a97f78afe40e7d40
plan_head_after: 86167ae
---

# Phase 19 Plan 05: Sanitizer control, host-record counters and self-test Summary

**A halting sanitizer build now provably halts (control observed failing with halt_not_observed in recover mode), an output-matched CTest carrying the project's three patterns fails on a report while the plain one passes, the audio host record rejects input-touch or configuration-change contact, and the runner self-test runs in the 35-test headless allowlist; `./scripts/check.sh --headless --sanitize` passes with no undefined behavior exposed.**

## Tasks

| Task | Name | Commit | Files |
| ---- | ---- | ------ | ----- |
| 1 | Author control, registrations, scrub and host-record checks (not run) | 0a1e2ce | sanitizer_halt_control.c, sanitizer_halt_contract.py, CMakeLists.txt, check.py, appkit_audio_runner.py, qualification_evidence_contract.py |
| 2 | Independent native-launch review (checkpoint) | none (verdict `approved` at 0a1e2ce, from a separate read-only reviewer, resolved by the orchestrator) | none |
| 3 | First runs of the reviewed paths and the headless sanitizer run | 86167ae | 19-LAUNCH-CHECK.md |

## Observations (Task 3, each run once at the reviewed commit)

- Recover-mode control: the contract printed `sanitizer halt contract: halt_not_observed` and exited 1, the required failure.
- Scratch CTest project (two tests over the recover-mode binary): `recover_plain` Passed; `recover_pattern` (three failure patterns) `***Failed  Error regular expression found in output`. No WILL_FAIL, nothing registered. This closes roadmap criterion 2 for output-matched tests.
- Targeted plain tests: `qualification_evidence_contract`, `sanitizer_halt_contract` (0.06 s) and `appkit_audio_runner_self_test` (0.63 s) passed. json-v1 listing 48180 bytes (bound 60000).
- `installed_consumer.py --audio-public-only`: pass, component audio-public-evidence.
- `./scripts/check.sh --headless --sanitize`: pass, 35 tests, 7 native names not run, canonical false, 17.30 s elapsed, load about 10.3 to 10.9. Record SHA-256 `ff2380972ee0a0abaad08978fd8ec43762621d4891c9927030996c30557b3716`.

## Deviations from Plan

None - plan executed exactly as written. A generated `tests/__pycache__` directory appeared untracked after the check run and was removed (not committed). No halting sanitizer exposed undefined behavior, so no D-10 fix and no profile 1-5 question arose.

## Unobserved (stated limits, D-21)

- Behavior and timing margins under real host load: the self-test's 3.0 s completing-child deadline, the serial fallback and the 300 s bound were not exercised under load; no real load was generated.
- The new input_touches and config_changes assertions validate records only (mutations and synthetic records). Their effect on a native device run is unobserved, and a real configuration change would now fail such a run (flagged assumption, VER-05).
- The plain `./scripts/check.sh --headless` run is the orchestrator's wave gate and was not run here.

## Known Stubs

None.

## Threat Flags

None. No new network endpoint, auth path or trust-boundary file access beyond the plan's threat model; T-19-13, T-19-14, T-19-16, T-19-17 and T-19-27 mitigations are in place as written (scrub, ordered control checks, counters with mutations, `--self-test` returning before the run path with an independent review, review before first execution).

## Self-Check: PASSED

- tests/sanitizer_halt_control.c, tests/sanitizer_halt_contract.py, 19-LAUNCH-CHECK.md exist.
- Commits 0a1e2ce and 86167ae are ancestors of HEAD.
