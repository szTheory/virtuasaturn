---
phase: 20-cpu-seam-and-oracles
plan: 07
subsystem: verification-gate
tags: [ORC-02, VER-01, launch-review, registrations, first-failing-run-record]
requires: [20-01, 20-03, 20-04, 20-06, 20-10]
provides:
  - first-failing-run record machinery in scripts/build_sh2_kernels.py (--record-first-failure, --verify --runner, --record-path, --profile), not executed
  - five registered and classified tests (profile6_contract, cpu_classification_sweep, sh2_decode_oracle, sh2_kernel_incomplete_control, sh2_kernel_oracle)
  - tests/cpu_classification_contract.py
  - 20-LAUNCH-CHECK.md with the approved independent verdict and the commands approved for plan 20-08
affects: [20-08]
tech-stack:
  added: []
  patterns: [exclusive-create immutable record, exact-match runner path rule, exit-code-only skip-capable tests]
key-files:
  created:
    - tests/cpu_classification_contract.py
    - .planning/phases/20-cpu-seam-and-oracles/20-LAUNCH-CHECK.md
  modified:
    - scripts/build_sh2_kernels.py
    - CMakeLists.txt
    - scripts/check.py
    - tests/qualification_evidence_contract.py
    - README.md
key-decisions:
  - "Runner path rule: exact resolved match of build/headless/kernel_runner or build/headless-sanitize/kernel_runner; the self-test-only path is separate and internal"
  - "All five TIMEOUTs are the 10 s minimum (3x rule gives under 10 s for each); the planned re-slice was not needed"
requirements-addressed: [ORC-02, VER-01]
status: complete
commits: 2
plan_head_before: 38897730129ccbc37ec86366354986da254cdcac
plan_head_after: 5987498e663afa1cd190bb6c45a2e5d7d72d7e40
actuals:
  tokens: 60000
  tasks: 3
  commits: 2
---

# Phase 20 Plan 07: Record machinery, batched registrations and launch review Summary

Launch or selection change: yes (Tasks 1 and 2), reviewed in Task 3, nothing executed before the verdict.

The first-failing-run record writer and runner comparison were authored (never run), five tests were registered and classified in one batched change (HEADLESS 40, registry 45), and an independent read-only reviewer approved commit `5987498e663afa1cd190bb6c45a2e5d7d72d7e40` on all ten items with no evidence discarded.

## Tasks

- Task 1 (cdf6ecf): pure record functions, exclusive-create writer, bounded json-only reader, `runner_path_allowed`, `--record-first-failure` and `--verify --runner` modes, 18 new pure self-test controls (26 total). `--verify` body moved into `verify_images` with unchanged behavior in the no-runner form.
- Task 2 (5987498): five registrations above the final FAIL_REGULAR_EXPRESSION statements, REQUIRED and HEADLESS, `len(HEADLESS)` pin 40, README count 40, `HeadlessGate.test_skipped_row_is_never_a_pass` (both skip-capable names raise required_tests_not_passed), `tests/cpu_classification_contract.py` with an in-process negative control, check.py identity list extended.
- Task 3: checkpoint decision, approved (see 20-LAUNCH-CHECK.md).

## Measurements and TIMEOUT rule

| Test | Measured | 3x rule | TIMEOUT |
|---|---|---|---|
| profile6_contract | 0.644 s | 1.9 s | 10 s |
| cpu_classification_sweep | 0.81 s (five profiles, 0.16 s each) | 2.4 s | 10 s |
| sh2_decode_oracle | 0.93 s | 2.8 s | 10 s |
| sh2_kernel_incomplete_control | 1.35 s (load 24.3) | 4.1 s | 10 s |
| sh2_kernel_oracle | 1.51 to 1.60 s | 4.8 s | 10 s |

Sum 5.33 s, within the 14.6 s cap. Host heavily loaded throughout. json-v1 listing 52,713 bytes (bound 60,000, margin 7,287; the five entries add about 3,700).

## Commands run before the verdict (all listing-only, build, pure-function or existing hermetic forms)

Launch guard over the eight pre-review tools (`pass files=8`) and its self-test (20 cases); `build_sh2_kernels.py --self-test` once (26 controls, exception item (i)); `--help`; in-process pure argument and path checks; `cpu_classification_contract.py --controls-only`; cmake configure and build of AppKit-OFF `build/headless`; `ctest -N`, `-N -V -R`, `--show-only=json-v1`; `check.parse_listing`, `check_registry`, `check_headless_selection` (`selection ok 45`); nine pure HeadlessGate tests (OK). No registered test, check.main, check.sh, installed_consumer.py or runner was executed.

## Deviations from Plan

None in behavior. Notes: the skipped-row control sits in `HeadlessGate` (the original `test_exact_required_set` class needs build artifacts in setUp); the help text uses a custom `usage=` so `--record-first-failure` appears on exactly one line (acceptance count 1); malformed commit maps to `first_failure_record_invalid`; production runner rule also refuses a tree with no readable CMakeCache.txt (fail closed).

## Deferred Issues

A, C, D, E, F from the review and the `host_audio_sink_contract` load timeout are logged in `deferred-items.md` and 20-LAUNCH-CHECK.md. None blocks plan 20-08 (headless only). The `sh2_kernel_oracle` 10 s TIMEOUT is tight under heavy load and its runner form is unmeasured.

## Known Stubs

None.

## Threat Flags

None beyond the plan's threat model (T-20-22 to T-20-24 mitigated as described).

## Self-Check: PASSED

Files exist (scripts/build_sh2_kernels.py, tests/cpu_classification_contract.py, 20-LAUNCH-CHECK.md); commits cdf6ecf and 5987498 are ancestors of HEAD; the record file is absent.
