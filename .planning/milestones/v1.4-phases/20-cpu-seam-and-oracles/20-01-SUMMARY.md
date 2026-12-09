---
phase: 20-cpu-seam-and-oracles
plan: 01
subsystem: verification-gate
tags: [headless-gate, WR-01, D-15, check.py]
requires: []
provides:
  - NATIVE_COMMAND_NAMES per-argv native-name rule in check_headless_selection
  - headless_native_tests_cache assertion in check.main
affects: [20-07]
tech-stack:
  added: []
  patterns: [literal frozenset, mutation rows in both registry orders]
key-files:
  created: []
  modified: [scripts/check.py, tests/qualification_evidence_contract.py]
key-decisions:
  - "Native-name rule is a literal frozenset plus the extensionless appkit_ shape, applied to every argv basename"
  - "--native is rejected in every selected command, subsuming the installed_consumer-only check"
requirements-completed: [VER-01]
status: complete
commits: 1
plan_head_before: a7cb2389ababc77e5b7047cf5ac00aabc8f6fe4e
plan_head_after: a2a4e264c1df22a04c8e97fb3e73c3c4e227f3e4
actuals:
  tokens: 2500
  tasks: 2
  commits: 1
completed: 2026-12-01
---

# Phase 20 Plan 01: WR-01 headless selection hardening Summary

Launch or selection change: yes (WR-01), not yet executed, review in 20-07.

`check_headless_selection` now rejects a native executable or runner name in any argv slot and `--native` anywhere. `check.main` asserts `VS_ENABLE_NATIVE_TESTS:BOOL=OFF` in the cache after the AppKit assertion and before the registry stage, failing with `headless_native_tests_cache`.

## What changed

- `scripts/check.py`: `NATIVE_COMMAND_NAMES` (virtuasaturn-appkit, appkit_background_smoke, appkit_audio_smoke, appkit_host_runner.py); per-basename test also rejects extensionless `appkit_*` names; `--native` rejected for every command; the installed_consumer rule keeps its `--graphics-public-only`/`--no-native` requirement; the appkit_audio_runner `--self-test` rule is unchanged.
- `tests/qualification_evidence_contract.py`: four new `test_selection_mutations` rows (native name in a later slot, after an installed_consumer path, `--native` in a non-installed command, native name after a plain script), and new `HeadlessGate.test_native_cache_assertion` (source order, pattern, negative cache texts).

## Verification (pure and in-process only)

- Red run before the check.py edit: `test_selection_mutations` failed (2 subtests, both registry orders).
- Green after: the 7-test HeadlessGate verify command ran 7 tests, OK. Syntax check ok; `git status` listed only the two plan files (plus pre-existing staged .DS_Store files, not committed).
- Reverted-hunk runs on a scratch copy (scratchpad, not the repo): argv[0]-only rule restored -> `test_selection_mutations` fails; `--native` check removed -> 4 subtest failures; cache assertion removed -> `test_native_cache_assertion` fails; unmutated copy -> 0 failures.
- Real registered commands still pass (`test_real_registry_listings` in the 7-test run).
- Not run, by design: `check.main()`, the contract file as a script, any ctest test, `scripts/check.sh`, `tests/installed_consumer.py`.

## Deviations from Plan

**1. [Process] Tasks 1 and 2 share one commit.** Both tasks edit the same hunks in the same two files, so the work was committed once (a2a4e26) rather than per task. No functional impact. Tracer red/green was still observed before and after the check.py edit.

Otherwise the plan was executed as written. No stubs, no new threat surface.

## Self-Check: PASSED

- scripts/check.py and tests/qualification_evidence_contract.py exist and contain headless_native_tests_cache.
- Commit a2a4e26 is an ancestor of HEAD.
