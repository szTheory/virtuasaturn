---
phase: 18-installed-and-host-playback-qualification
plan: 02
subsystem: verification-budget
status: complete
tags: [ctest, resource-lock, concurrency, measurement, headless, asan, ubsan, budget, aud-14]
requires:
  - phase: 18-01
    provides: host_audio_sink_contract (headless selection 32 tests)
  - phase: 14
    provides: .planning/milestones/v1.2-evidence/{native,sanitize}.json canonical costs (read-only)
provides:
  - RESOURCE_LOCK groups vs_build_tree, vs_sh2_tracer, vs_appkit_process in CMakeLists.txt
  - LOCK_GROUPS, check_lock_groups (importable) and test_resource_lock_groups in tests/qualification_evidence_contract.py
  - evidence/headless-parallel.json with ctest_parallel 4, the projection, deadline headroom and lever dispositions
affects: [18-05, 18-06, 18-07, 18-08]
tech-stack:
  added: []
  patterns: [CTest RESOURCE_LOCK groups pinned by a json-v1 registry drift control, measured -j(N-1) wall as the non-installed projection input]
key-files:
  created:
    - .planning/phases/18-installed-and-host-playback-qualification/evidence/headless-parallel.json
  modified:
    - CMakeLists.txt
    - tests/qualification_evidence_contract.py
key-decisions:
  - "18-02: ctest_parallel = 4 by the plan rule (sanitizer -j4/-j3 = 8.84/11.25 = 0.786 <= 0.85; contended sanitizer installed_consumer inference 31.72 s <= 34 s); 18-07 applies it in check.py"
  - "18-02: the writer audit found no unlocked build-root or shared-fixture writer and no unlocked AppKit launcher; Task 2 changed no lock membership"
  - "18-02: the projection adds installed_graphics_public to the non-chain side and qualification_evidence_contract (same vs_build_tree lock) to the chain; both are conservative and the result stays chain-bound"
requirements-completed: []
duration: "about 12 min (18:51Z to 19:03Z)"
completed: 2026-11-25
actuals:
  tokens: 6546
  tasks: 2
  commits: 2
commits: 2
plan_head_before: ab49c2cf27c3c146f1086aa1254513bfcef95895
plan_head_after: a26dce75182ac6e3dfbb217ecf62a3209f051e29
---

# Phase 18 Plan 02: CTest lock groups and headless parallel measurement Summary

**Three CTest lock groups make `ctest -j` safe. vs_build_tree holds 6 tests now (installed_audio_contract joins in 18-06), vs_sh2_tracer holds 3, and vs_appkit_process holds installed_consumer (appkit_audio_smoke joins in 18-05). `test_resource_lock_groups` reads `ctest --show-only=json-v1` and fails on drift, with four mutation controls. On CTest 4.4.3 a probe showed a shared lock serializes: 2.02 s locked against 1.02 s unlocked. In the AppKit-OFF sanitizer tree, the 32-test headless selection took 31.99 s serially and 8.84 s at -j4, and two random-order -j4 runs passed. N = 4. The projected sanitizer canonical wall is 31.18 s, an inference that is installed-chain-bound.**

No canonical check, installed_* test, AppKit process or AppKit-ON tree (build/native, build/sanitize) was run, configured or built. No TIMEOUT changed (counts of TIMEOUT 10/15/20/30/45: 25/5/1/4/2).

## Task commits

| Task | Name | Commit | Files |
|------|------|--------|-------|
| 1 | Tracer: three lock groups and the registry drift control | 2648dd0 | CMakeLists.txt, tests/qualification_evidence_contract.py |
| 2 | Writer audit, lock probe, headless serial vs parallel measurement, N, projection, levers | a26dce7 | .planning/phases/18-installed-and-host-playback-qualification/evidence/headless-parallel.json |

## Writer audit (build/audio-headless registry, 37 tests, plus AppKit-only source text)

| Tests | Writes to | Strict build-tree walk | AppKit launch | Lock |
|---|---|---|---|---|
| installed_consumer | build root (installed-run.json, installed-consumer.json, installed-artifacts/, appkit-captures/) and its system-temp home | yes | yes on AppKit-ON (copied wrapper) | vs_build_tree + vs_appkit_process |
| qualification_evidence_contract | build root (`TemporaryDirectory(dir=build)`). The nested listing writes Testing/Temporary/LastTest.log | yes | no | vs_build_tree |
| installed_copy_contract, installed_graphics_contract, original_game_contract, appkit_background_smoke (AppKit-only, a validator that launches nothing) | nothing in the build tree (installed_copy_contract uses system temp) | yes (reads the installed reports) | no | vs_build_tree |
| sh2_tracer_fixture_contract | shared fixture: rewrites fixtures/sh2-tracer and makes temp dirs inside it | no | no | vs_sh2_tracer |
| headless_tracer_record | shared fixture: a temp dir inside fixtures/sh2-tracer. It reads program.bin | no | no | vs_sh2_tracer |
| direct_load_assembled | nothing. It reads fixtures/sh2-tracer/program.bin | no | no | vs_sh2_tracer |
| original_graphics_game_contract, original_audio_game_contract | their own subdirectory (evidence/original-four-cell-graphics, evidence/audio-four-cell-game/*, mkdir exist_ok). The audio runner also uses system temp | no | no | none |
| headless_interaction_record, headless_diagnostic_record, vdp1_diagnostic_contract, audio_profile_contract, audio_slot_contract, audio_oracle_self_check | system temp only | no | no | none |
| installed_graphics_public | nothing. It makes plain reads of installed_graphics_consumer and two fixture images, and its children print JSON | no | no | none |
| lifecycle_headless, lifecycle_contract, vdp1_diagnostic_baseline, vdp1_diagnostic_drawing, graphics_profile_contract, audio_access_contract, profile_contract, output_capabilities, execution_contract, graphics_work_overflow, execution_overflow, audio_fault_contract, shared_machine_contract, direct_load_contract, host_audio_sink_contract, graphics_legacy_game, smpc_contract, vdp2_frame_contract, media_contract, persistence_contract | nothing (no write call in the C sources; the smpc and vdp2 runners have none either) | no | no | none |

Result: every build-root or shared-fixture writer, every strict walker and every AppKit launcher is already in its group. Task 2 changed no lock membership, so Task 1's verify still holds.

## Measurements (AppKit-OFF trees only, HX selection of 32 tests, `-N` inspected before every run, sequential)

| Run | build/audio-headless-san wall (s) | per-test sum (s) | build/audio-headless wall (s) | per-test sum (s) |
|---|---|---|---|---|
| serial | 31.99 | 31.97 | 9.82 | 9.81 |
| -j2 | 16.54 | 33.02 | 5.11 | 10.20 |
| -j3 | 11.25 | 33.70 | 3.41 | 10.22 |
| -j4 | 8.84 | 35.22 | - | - |
| -j4 --schedule-random (1) | 11.54 | 36.62 | - | - |
| -j4 --schedule-random (2) | 10.55 | 37.42 | - | - |

- All nine runs: 32/32 passed, 0 failures, ctest exit 0. The longest test in every run was original_graphics_game_contract: 7.72-8.25 s sanitizer, 2.20-2.28 s non-sanitizer. The 1-minute load average before each run was 5.1-7.7, with 18 CPUs.
- Baselines: Phase 17 headless sanitizer, 31 tests: 32.34 s quiet and 41.63 s loaded. Phase 14 canonical: native 37.73 s (ctest 31.85 s), sanitizer 50.37 s (ctest 49.33 s, installed_consumer 20.84 s). The sanitizer serial wall here (31.99 s for 32 tests) matches the Phase 17 quiet figure.
- Lock probe (scratch project build/audio-headless/phase18-measure/lock-probe, CTest 4.4.3, load 6.19): `-j2 -R '^locked_'` took 2.02 s real and `-j2 -R '^free_'` took 1.02 s. The shared lock serialized; the criterion was >= 1.95 s and < 1.8 s.
- Wave gate after both commits: HX `-N` listed 32 tests, and the run passed 32/32 (9.91 s).

## N, projection and headroom (inference)

- **ctest_parallel = 4.** The -j4/-j3 sanitizer ratio is 0.786, within the 0.85 limit. The contended installed_consumer inference is 31.72 s, within 34 s. N is below the CPU count of 18.
- **Sanitizer canonical projection: 31.18 s.** It is configure 0.28 + build 0.69 + smoke 3.0 + 1.0 slack + max(chain 26.21, other 13.98). The chain is installed_consumer 20.84 + D11 3.8 + validators 0.52 + installed_audio_contract 0.3 + qualification_evidence_contract 0.74. "Other" is the measured -j3 wall 11.25 + installed_graphics_public 2.73.
- **Native-path projection: 28.37 s.** Build 5.35, chain 18.54. The -j3 stand-in is 3.41 s, taken from the non-sanitizer headless tree.
- **N=3 projects the same totals.** Both N=3 and N=4 are chain-bound.
- **Sensitivity (sanitizer).** With a build stage of 3.24 s the projection is 33.73 s. With 8 s it is 38.49 s. With the contended chain it is 38.25 s. All stay below 58 s, and all remain inference until N-c/N-d.
- **40 s installed deadline headroom.** Sanitizer: 15.36 s quiet (installed_consumer 24.64 s) and 8.28 s contended (31.72 s, at the 1.287 ratio). Native: 23.20 s quiet and 18.37 s contended. The measured -j4 per-test-sum inflation was 1.10 in default order and 1.15-1.17 in random order, below the 1.287 ratio.
- **Levers.** ctest_parallel applied in 18-07. sanitizer_O1 held. graphics_debug_twin rejected. installed_partition_prefix applied in 18-03 (D-08). shared_v12_runs and python_launch_merges rejected. cmake_build_parallel deferred, with the trigger a build stage above 8 s.

## Deviations from Plan

1. **[Rule 2 - stricter projection] Two tests the formula left out.** The plan's formula omitted two canonical tests outside the HX selection. installed_graphics_public (2.73 s sanitizer, 1.05 s native) now adds to the non-chain side. qualification_evidence_contract shares vs_build_tree with the installed chain, so its measured serial seconds join the chain. The D11 upper estimate is used (sanitizer 3.8 s, from the 3.5-3.8 s range). The result is unchanged because the chain dominates.
2. **[Discretion] Test layout.** `test_resource_lock_groups` sits in its own `ResourceLockGroups` TestCase, so it skips the heavy evidence `setUp` copy. `ARGS` is parsed only under `__main__`, which keeps `check_lock_groups` importable for 18-05 (an import check returned 37 tests). The ctest path comes from `CMAKE_CTEST_COMMAND` in CMakeCache.txt and falls back to PATH.
3. **[Stricter] Extra controls.** Two in-memory controls were added beyond the planned two: an unknown lock name (`lock_unknown`) and a registry with every vs_sh2_tracer member removed (`lock_group_empty`). All four messages are distinct.
4. **[Tooling] Build parallelism.** The headless builds used `cmake --build --parallel 8`. Both trees were already up to date (0.57 s and 0.20 s), so this does not affect the measurements.

**Total deviations:** 4. No assertion was weakened and no bound was changed.

## Notes for later plans (inference unless marked)

- **18-07 / N-c, system-temp churn.** installed_consumer strict-reads files in its system-temp home: the fixture copy, the package metadata and the hidden-copy controls. `$TMPDIR` is an ancestor of all of them, and six or more unlocked tests create TemporaryDirectory entries there. Under `-j`, the per-component stat-then-open check in `read_regular` can see `$TMPDIR` change mid-read, which is the Phase 14 churn shape. A lock cannot cover this without serializing most of the suite, and no headless run can observe it. If N-c reports `copy_changed`, check this first. The fix would go in installed_consumer.py, which 18-03 and 18-06 own.
- **18-07, random order.** The two random-order -j4 walls (11.54 and 10.55 s) were 0.94-1.03 times the default-order -j3 wall. The plan rule uses default order, which is what check.py runs.
- **18-05.** `check_lock_groups(registry)` imports without arguments. The AppKit-OFF json-v1 output is 35,095 bytes, against the 65,536-byte collect cap [O]. If appkit_audio_smoke writes into the build root or strictly walks the build reports, it must also join vs_build_tree and LOCK_GROUPS.
- **18-06.** installed_audio_contract will strict-read under build/evidence. The only writers there are the two Phase 17 runners, each in its own subdirectory, so they change build/evidence itself only on first creation.
- **[O] Nested listing.** `ctest --show-only=json-v1` and `ctest -N` both rewrite Testing/Temporary/LastTest.log, so the drift control rewrites the enclosing run's log. check.py reads only its JUnit (check-ctest.xml).

## Known Stubs

None.

## Self-Check: PASSED

- The three key files exist. Commits 2648dd0 and a26dce7 are ancestors of HEAD, and `git rev-list --count ab49c2c..HEAD` is 2 before this docs commit.
- Task 1: the verify exited 0, with lock sets equal to the expected five/three/one and qualification_evidence_contract passing 1/1 (10 methods OK when run directly). Acceptance printed 5, 3, 2 and 1, TIMEOUT 10 = 25 with 15/20/30/45 at 5/1/4/2, and a check.py diff of 0. The tracer gate reran the verify after the commit, and it passed.
- Task 2: the record check printed `4 31.18 28.37` and exited 0, and the private-path grep found nothing. Acceptance: present; `"ctest_parallel"` count 2; AppKit-ON tree count 0; protected diff 0.
- Plan verification: the HX wave gate passed 32/32. `git diff --quiet 60c80f8 -- scripts/check.py src/core.c src/scsp.c src/scsp.h include .planning/REQUIREMENTS.md tests/fixtures` exited 0. There is no `__pycache__` under tests/ or scripts/.
