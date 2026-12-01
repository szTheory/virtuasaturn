---
phase: 19-safe-verification-floor
plan: 04
subsystem: sanitizer-verdicts
status: complete
tags: [sanitizer, verdict, halting, ctest, comparisons, ver-03, ver-05]
requires:
  - phase: 19-03
    provides: tests/bounded_process.py collector, headroom in the installed copy
provides:
  - SANITIZER_REPORT, sanitizer_report_present, report_error in tests/bounded_process.py; collect sets error sanitizer_report
  - classify_attempt classification sanitizer_report (distinct from harness_failure)
  - headless_record.py and smpc_contract_runner.py reject a report before any exit-code assertion
  - -fno-sanitize-recover=all in both CMake files, required by the consumer compile mode check
  - FAIL_REGULAR_EXPRESSION (three report patterns) on all 38 registered tests; contract reason sanitizer_regex_missing
  - installed graphics/audio public checks compare against digests computed before the children run
  - host sink contract compares an untouched last frame instead of a stream with itself
affects: [19-05, 19-06, 19-07]
tech-stack:
  added: []
  patterns: [detector reads collected output only, registry equality gate before any test of new code]
key-files:
  created: []
  modified:
    - tests/bounded_process.py
    - tests/interaction_record.py
    - tests/headless_record.py
    - tests/smpc_contract_runner.py
    - tests/qualification_evidence_contract.py
    - tests/installed_consumer.py
    - tests/installed/CMakeLists.txt
    - tests/host_audio_sink_contract.c
    - CMakeLists.txt
key-decisions:
  - "19-04: the detector regex requires digits or letters around the markers, so the FAIL_REGULAR_EXPRESSION text in the json-v1 listing does not match it (asserted by a contract test)"
  - "19-04: headless_record.py inserts its own directory on sys.path before importing bounded_process, because its -O validator child loads the file through runpy.run_path with no script directory"
requirements-completed: []
duration: "about 30 min"
completed: 2026-12-01
actuals:
  tokens: 5000
  tasks: 3
  commits: 3
commits: 3
plan_head_before: f8f5705b36b3447c07c90fc9cdf9c16231124a89
plan_head_after: d8f7c72b90c6eece0f40e1712dd5508ddce33d31
---

# Phase 19 Plan 04: Sanitizer verdicts and comparisons Summary

**A sanitizer report in a child's output now fails its run on every existing path (collector, classifier, two direct-subprocess runners, every CTest registration), sanitized builds halt, and the self-comparing identity and stream checks can now fail; no process start, test registration, command or selection changed.**

## Tasks

| Task | Name | Commit | Files |
| ---- | ---- | ------ | ----- |
| 1 | Report detector and runner gates | 0d1dfa8 | bounded_process.py, interaction_record.py, headless_record.py, smpc_contract_runner.py, qualification_evidence_contract.py |
| 2 | Halting flags and the failure pattern on every test | 29485d5 | CMakeLists.txt, tests/installed/CMakeLists.txt, installed_consumer.py, qualification_evidence_contract.py |
| 3 | Replace comparisons that cannot fail | d8f7c72 | installed_consumer.py, host_audio_sink_contract.c, qualification_evidence_contract.py |

## Mechanical launch evidence (all before the first test of the new code)

- Task 1 gate A: `collect` in tests/bounded_process.py equals the 7c80d5c `collect` body once the single `report_error` assignment is removed (passed).
- Task 1 gate B: sorted `subprocess.*` call dumps equal 7c80d5c for bounded_process vs old interaction_record, headless_record and smpc_contract_runner (passed; re-run after the later headless_record edit, passed again).
- Task 2 registry gate: `ctest --show-only=json-v1` on build/gate-headless equals the snapshot (38 tests, names, commands, every other property) after removing FAIL_REGULAR_EXPRESSION, and every test carries it (passed, 38 tests).
- Task 3 gate: `collect(...)` call dumps in installed_consumer.py equal 7c80d5c (passed, also after removing a short-lived table refactor).
- The snapshot build/phase19-registry-19-04.json was taken after the Task 1 Python edits and before any CMake edit. It is equal to the 19-03 snapshot (build/phase19-registry-19-03.json), so Python edits did not touch the registry.
- `-fno-sanitize-recover=all` appears in build/gate-sanitize/CMakeFiles/virtuasaturn.dir/flags.make (2 occurrences). The halting behavior itself is proven by the 19-05 control, not here.

## Verification

- Task 1: build/gate-headless, 5 of 5 passed (qualification_evidence_contract, headless_interaction_record, headless_diagnostic_record, headless_tracer_record, smpc_contract). -N listed 5.
- Task 2: json-v1 listing size 45,834 bytes (limit 60,000; collector cap 65,536 unchanged). qualification_evidence_contract alone took 1.1062 s (gate 8 s, CTest TIMEOUT 10 s); it took 2.32 s in the Task 3 run alongside two other tests. Sanitizer tree build/gate-sanitize (AppKit OFF, VS_ENABLE_SANITIZERS=ON): lifecycle_contract, smpc_contract, headless_interaction_record, vdp2_frame_contract, host_audio_sink_contract, 5 of 5 passed under the halting flags and the failure pattern. No sanitizer report appeared.
- Task 3: host_audio_sink_contract, qualification_evidence_contract, installed_graphics_public (the `--graphics-public-only` registered test), 3 of 3 passed on build/gate-headless. The patched-sha stub test raises evidence_graphics_identity.
- Copy payload after this plan: 215,150 bytes (`installed_consumer.py --build-dir build/gate-headless --inventory-only`, pass; cap 262,144, was 214,186).
- All ctest runs used `--fixture-exclude-any '.*'` and a `-N` listing first, AppKit-OFF trees only. check.sh, any --native form, installed_consumer.py in a native-capable form, appkit runners and unfiltered ctest runs were not used. The wave gate `./scripts/check.sh --headless` was not run by this executor.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] headless_record.py import failed in its -O validator child**
- **Found during:** Task 1 first targeted run (headless_diagnostic_record failed, ModuleNotFoundError: bounded_process)
- **Issue:** `test_validator_rejects_false_success_under_optimized_python` loads headless_record.py with `runpy.run_path` from a `python -c` child, which has no tests directory on sys.path, so the new top-level import failed.
- **Fix:** headless_record.py puts its own directory on sys.path before importing the detector. No process start or argument changed (gate B re-run passed).
- **Commit:** 0d1dfa8 (the failing state was never committed)

### Interpretation recorded

**2. Full sanitize check run not performed here.** The dispatch text called the plan's full sanitize run a deliverable to run once in the foreground. The plan itself says the full sanitize mode is not run in this plan (Task 2: plan 19-05 Task 3 runs it once as its own deliverable, after the second launch review). I followed the plan and ran only its targeted sanitizer-tree tests. If the owner or orchestrator wanted `./scripts/check.sh --headless --sanitize` here, it has not run.

**3. Registry snapshot taken after Task 1 Python edits.** The plan asks for the snapshot before the first edit. Task 1 edits touched Python only and the snapshot equals the 19-03 snapshot, so it still represents the pre-CMake-edit registry.

Otherwise: plan executed as written. No launch-review checkpoint was needed and no exposed undefined behavior was found.

## Observations

- BSD sed here cannot take a path-with-slash script inline as I first wrote it; python edits were used instead (no repository effect).
- The audio public command-line form (`--audio-public-only`) was not run, as planned; its first run after this edit is in plan 19-05 Task 3. `audio_public` changes are covered only by import and by the shared `file_digest` path used by the graphics stub test.
- The `file_digest` helper reads with `bounded_read` (32 MiB), not `read_regular`, as the plan required.
- Running tests created untracked `tests/__pycache__/`; deleted. Only the pre-existing .DS_Store files remain untracked.
- Linux, LeakSanitizer and AppKit/Objective-C paths remain unobserved (carried flagged assumption on VER-03).

## Known Stubs

None.

## Threat Flags

None. T-19-12 is mitigated here by the collector and runner gates, halting flags and failure pattern; the must-fail control follows in plan 19-05. T-19-SC: no package install occurred.

## Self-Check: PASSED

- FOUND: tests/bounded_process.py, CMakeLists.txt, tests/installed/CMakeLists.txt, this SUMMARY
- FOUND: commits 0d1dfa8, 29485d5, d8f7c72 (ancestors of HEAD)
- Measured commit count since plan start: 3
