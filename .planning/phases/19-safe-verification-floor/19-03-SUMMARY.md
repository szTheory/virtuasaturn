---
phase: 19-safe-verification-floor
plan: 03
subsystem: size-headroom
status: complete
tags: [headroom, split, installed-copy, builder, ver-04]
requires:
  - phase: 19-02
    provides: reviewed headless gate, workflow.test_command is ./scripts/check.sh --headless
provides:
  - tests/bounded_process.py (STREAM_LIMIT, require, collect, bounded_read), AST-identical to 7c80d5c
  - scripts/sh2_vdp1_admission.py (VDP1 constants, validators, self-tests)
  - FIXTURE_SPECS "admission" key and one loader in the builder (closes P17 IN-06 dispatch debt)
  - import-closure test and cap-boundary tests in qualification_evidence_contract.py
affects: [19-04, 19-05, 19-06, 19-07]
tech-stack:
  added: []
  patterns: [data-keyed admission dispatch, mechanical launch-call equality gate before any test run]
key-files:
  created:
    - tests/bounded_process.py
    - scripts/sh2_vdp1_admission.py
  modified:
    - tests/interaction_record.py
    - tests/original_game_record.py
    - tests/appkit_host_runner.py
    - tests/installed_consumer.py
    - scripts/check.py
    - tests/qualification_evidence_contract.py
    - scripts/build_sh2_tracer.py
    - CMakeLists.txt
key-decisions:
  - "19-03: the builder keeps tool-hash requirements, INPUT_LIMIT and the audio modules unchanged; only dispatch moved to data (FIXTURE_SPECS admission entry plus function prefix)"
  - "19-03: run_vdp1_self_tests takes the audio parameter list (manifest, source, linker, output, versions, observations); output and versions are unused by it"
requirements-completed: [VER-04]
duration: "about 11 min (first command 15:21, SUMMARY write about 15:30)"
completed: 2026-12-01
actuals:
  tokens: 11700
  tasks: 2
  commits: 2
commits: 2
plan_head_before: a3948f4df2e1733e12b96ca92875d938983e8f16
plan_head_after: 1d3d4a52dee5ed75c68baf2422d7e0dee41a7b19
---

# Phase 19 Plan 03: Installed-copy and builder headroom Summary

**The copied installed payload went from 260,278 to 214,186 bytes (47,958 free of 262,144) and the builder from 63,003 to 51,459 bytes (14,077 free of 65,536), with no bound changed, builder controls and image digests equal to the pre-change capture, and every process-start call site AST-equal to the base commit.**

## Tasks

| Task | Name | Commit | Files |
| ---- | ---- | ------ | ----- |
| 1 | Split the two copied helpers into tests/bounded_process.py | 05e05b1 | bounded_process.py, interaction_record.py, original_game_record.py, appkit_host_runner.py, installed_consumer.py, check.py, qualification_evidence_contract.py |
| 2 | Move VDP1 admission out of the builder, dispatch by a per-fixture key | 1d3d4a5 | sh2_vdp1_admission.py, build_sh2_tracer.py, CMakeLists.txt, check.py, qualification_evidence_contract.py |

## Headroom (exact integers, no rounding)

| Quantity | Before (7c80d5c) | After | Free |
| -------- | ---------------- | ----- | ---- |
| Copy payload (`--inventory-only` actual, aggregate 262144) | 260,278 | 214,186 | 47,958 (cap 262,144 minus 214,186) |
| Builder scripts/build_sh2_tracer.py (limit 65,536; plan target at most 55,000) | 63,003 | 51,459 | 14,077 under 65,536; 3,541 under 55,000 |
| tests/interaction_record.py | 49,491 | 46,458 | n/a |

New files: tests/bounded_process.py 3,405 bytes, scripts/sh2_vdp1_admission.py 12,465 bytes. The literals FILE_CAP 65536, TOTAL_CAP 262144 and INPUT_LIMIT 65536 are asserted by the new tests and unchanged.

## Verification

Mechanical launch evidence, all run before any test (the first test run was after each task's gates):

- Plan gates, Task 1: unresolved-name gate, unresolved-import gate (all importers of interaction_record), collector gate (`collect`, `bounded_read`, `require` in tests/bounded_process.py are `ast.dump`-equal to 7c80d5c), plan launch-multiset gate. All passed.
- Plan gates, Task 2: plan launch-multiset gate across builder plus the new module (the plan's predicate; see the carried warning below), registry equality (`ctest --show-only=json-v1` of build/gate-headless equals the snapshot, 38 tests, names, commands, properties), builder size at most 55000. All passed.
- Moved code: after stripping the `builder.` prefix, `validate_vdp1_manifest`, `verify_vdp1_product`, `run_vdp1_self_tests` (parameters excluded; it gained the audio parameter list) and the four `VDP1_*` constants are `ast.dump`-equal to the base builder.
- Builder equality: tree built fresh (`cmake -E rm -rf build/gate-builder`, AppKit OFF, VS_ENABLE_NATIVE_TESTS OFF per cache) both before the edit (baseline written to build/phase19-builder-baseline.json) and after; `negative_admission_tests` and primary `binary_sha256` of all 8 fixtures are equal (control counts: audio-diagnostic 38, audio-four-cell-game 44, original-four-cell-graphics 17, original-game 9, sh2-tracer 0, smpc-pad 9, vdp1-diagnostic 19, vdp2-frame 6). `builder_sources` of vdp1-diagnostic now also lists scripts/sh2_vdp1_admission.py; sh2-tracer lists only the builder and sh2_admission.py; audio-four-cell-game lists its own module.
- Targeted tests (listing with `-N` first, `--fixture-exclude-any '.*'`, AppKit-OFF trees only): build/gate-headless 6 of 6 passed (qualification_evidence_contract now runs 29 tests including the new ones); build/gate-builder 8 of 8 passed. `tests/installed_consumer.py --inventory-only` reported pass, actual 214,186.
- The wave gate `./scripts/check.sh --headless` was not run by this executor; it is the orchestrator's gate.

### Carried warning: extended builder and runner launch gate (CONTEXT.md)

The plan's predicate (`subprocess.*`, `os.exec*`, `collect`, `Popen`) does not match the builder's `run_bounded(...)` calls, so it counts 0 on both sides. Proof: with the mutation below the plan's predicate printed `plan predicate counts 0 0 equal True`.

Gate written to the session scratchpad (`launch_gate.py`, not part of the repository, so it will not be rerun automatically). Predicate: any call whose callee spelling starts with `subprocess.`, `os.exec`, `os.spawn`, `os.posix_spawn`, `os.system`, `os.popen`, `os.fork`, `pty.`, or ends in `Popen`, `collect` or `run_bounded`. For each group it takes the multiset of `(enclosing function path, ast.dump(call))`, where the dump includes the callee, positional arguments with values, and keywords with values, and compares the union over the base-commit files (via `git show a3948f4...:path`) with the union over the new files.

Commands and results (base commit `a3948f4df2e1733e12b96ca92875d938983e8f16`, read from build/phase19-19-03-base):

| Group (old = new) | Sites | Result |
| ----------------- | ----- | ------ |
| interaction_record, original_game_record, appkit_host_runner, installed_consumer, check.py, qualification_evidence_contract = same plus tests/bounded_process.py | 25 | equal |
| tests/interaction_record.py = interaction_record.py + bounded_process.py | 16 | equal |
| original_game_record.py, appkit_host_runner.py, installed_consumer.py, check.py, qualification_evidence_contract.py (each alone) | 1, 2, 4, 1, 1 | equal |
| scripts/build_sh2_tracer.py = build_sh2_tracer.py + sh2_vdp1_admission.py (union) | 6 | equal |
| scripts/check.py (after Task 2 edit) | 1 | equal |

The six builder sites are all `run_bounded(...)` in `build_once`; none of the moved VDP1 code starts a process.

Mutation proof (copies in the scratchpad, repository files untouched, copies deleted afterwards):

1. Builder copy with `"--big"` changed to `"--little"` in the assembler `run_bounded` argv: gate printed `MISMATCH` with only-old and only-new `run_bounded` sites, `launch_gate FAIL`, exit 1.
2. installed_consumer copy with `collect(command, deadline=10)` changed to `deadline=11`: `MISMATCH` on `graphics_public.child` and `audio_public.child`, `launch_gate FAIL`.
3. bounded_process copy with `start_new_session=True` changed to `False`: `MISMATCH` on the `Popen` site in `collect`, `launch_gate FAIL`.

The plan's own predicate was blind to mutation 1 (0 and 0 sites). Note a limit: the deadline of `run_bounded` is `SUBPROCESS_TIMEOUT_SECONDS` in scripts/sh2_admission.py, which this plan did not edit (`git diff` on it is empty); the gate would only see a literal deadline at a call site.

## Deviations from Plan

### Auto-fixed Issues

None needing a fix. Two choices to record:

**1. [Interpretation] Builder-headroom assertion placed in Task 2**
- The plan lists the 55,000-byte check under Task 2; I first wrote it into the shared contract test in Task 1, saw that it would fail before the move, and added it in the Task 2 commit instead, so Task 1's commit is green on its own.

**2. [Additional check, not a failure] build/gate-builder registry differs from the build/gate-headless snapshot**
- I also compared the gate-builder tree's registry to the snapshot while exploring; it differs only because test commands embed the build directory path. The plan compares only build/gate-headless, which is equal. No launch or selection logic changed.

Otherwise: plan executed as written. No launch, selection or process-start change occurred, so no launch-review checkpoint was needed.

## Observations

- The shell is zsh: `$BASE:scripts/...` expands `:s` as a history modifier and mangles the string; use `${BASE}:` or pass the value to Python. The plan's own `<automated>` commands read the base from a file inside Python and are unaffected.
- Running tests created an untracked `tests/__pycache__/` (and `scripts/__pycache__/` from `py_compile`); both were deleted, nothing generated is left untracked.
- scripts/sh2_audio_game_admission.py line 4 still mentions `audio_admission` in a docstring (the name no longer exists in the builder). Audio modules were to stay unchanged, so the stale wording is left; a one-word docs fix could follow later.
- Wave-gate guidance: no change to selection logic, so the 19-02 approval stands.

## Known Stubs

None.

## Threat Flags

None. T-19-09 (reader, manifest closure, caps unchanged: boundary and import-closure tests), T-19-10 (new module in the vdp1 DEPENDS, digests equal) and T-19-11 (builder_sources derived from the loaded module, identity lists updated in check.py) are mitigated as planned.

## Self-Check: PASSED

- FOUND: tests/bounded_process.py, scripts/sh2_vdp1_admission.py, this SUMMARY
- FOUND: commits 05e05b1 and 1d3d4a5 (ancestors of HEAD)
- Measured commit count since plan start: 2
