---
phase: 18-installed-and-host-playback-qualification
plan: 07
subsystem: canonical-check
status: complete
tags: [check-py, required-set, ctest-parallel, cost-record, native-run, n-c, n-d, sanitizer, background-only, aud-14]
requires:
  - phase: 18-02
    provides: RESOURCE_LOCK groups, evidence/headless-parallel.json (ctest_parallel 4, levers)
  - phase: 18-05
    provides: appkit_audio_smoke and its appkit-audio record, renewed N-a pass, preflight_fresh.py
  - phase: 18-06
    provides: installed audio route, installed_audio_contract, N-b pass
provides:
  - scripts/check.py with 40 REQUIRED names on Darwin (38 elsewhere), ctest -j 4 and cost_record
  - docs/audio-profile.md Phase 18 record rows and owners; docs/original-audio-game.md Phase 18 status
  - N-c and N-d normalized records under evidence/N-c/ and evidence/N-d/ (both pass)
affects: [18-08]
tech-stack:
  added: []
  patterns: [ctest wall kept apart from the per-test sum under -j, record summary factored and unit-checked against a retained record before a single-shot run]
key-files:
  created:
    - .planning/phases/18-installed-and-host-playback-qualification/evidence/N-c/check-summary.json
    - .planning/phases/18-installed-and-host-playback-qualification/evidence/N-d/check-summary.json
  modified:
    - scripts/check.py
    - docs/audio-profile.md
    - docs/original-audio-game.md
    - .planning/phases/18-installed-and-host-playback-qualification/18-BACKGROUND-PREFLIGHT.md
key-decisions:
  - "18-07: CTEST_PARALLEL is the literal 4 from evidence/headless-parallel.json, capped at the CPU count. cost_record keeps the ctest stage wall apart from the per-test sum (renamed ctest_test_seconds_sum), with N, CPU count, load averages and the critical-path test. The 58 s expressions are byte-unchanged"
  - "18-07: the graphics Debug twin lever stays rejected. installed_graphics_public stays registered and REQUIRED, and CMakeLists.txt was not edited"
  - "18-07: N-c passed in 21.31 s and N-d in 43.38 s, both under the unchanged 58 s deadline, once each. AUD-14 is observed met. The ctest wall is the vs_appkit_process chain, installed_consumer followed by appkit_audio_smoke"
  - "18-07: under -j 4 the sanitizer installed_consumer used 32.26 s of its 40 s internal deadline, leaving 7.74 s. That is above the 18-06 inference of 25.33 s. It is recorded with no bound change. Change trigger: an internal time above 36 s in a later canonical run goes to the owner"
requirements-completed: [AUD-14]
duration: "about 13 min (20:46Z to 20:59Z)"
completed: 2026-11-25
actuals:
  tokens: 21147
  tasks: 2
  commits: 5
commits: 5
plan_head_before: 8093bd270d651f64c23ac616bb3e09c7cc17adf8
plan_head_after: 30a0b64ab2eb8664e11dafb453c3342194cb2a88
---

# Phase 18 Plan 07: Canonical check wiring, N-c and N-d Summary

**`scripts/check.py` now requires all three Phase 18 owners, which makes 40 names on Darwin. It runs `ctest -j 4` and records the ctest wall separately from the summed test time. It reads the appkit-audio record and checks its invocation. The two canonical checks ran once each, in the background and in sequence, and both passed under the unchanged 58 s deadline:**

- **N-c** (`./scripts/check.sh`): 21.31 s. The v1.2 baseline was 37.73 s.
- **N-d** (`./scripts/check.sh --sanitize`): 43.38 s. The v1.2 baseline was 50.37 s.

## Task commits

| Task | Name | Commit | Files |
|------|------|--------|-------|
| 1 | Tracer: REQUIRED +3, identities, ctest -j N, cost_record, appkit-audio read; docs rows | dd5e3e3 | scripts/check.py, docs/audio-profile.md, docs/original-audio-game.md |
| 2 | N-c/N-d commands, reviewed delta, churn probe, re-bound preflight | 832d73e | 18-BACKGROUND-PREFLIGHT.md |
| 2 | N-c record (pass) | e302f41 | evidence/N-c/check-summary.json |
| 2 | N-d record (pass) | 9e4f5af | evidence/N-d/check-summary.json |
| 2 | N-c and N-d results in the preflight | 30a0b64 | 18-BACKGROUND-PREFLIGHT.md |

## Task 1: check.py and the record docs

**REQUIRED.** It adds `host_audio_sink_contract` and `installed_audio_contract` on all platforms, and `appkit_audio_smoke` on Darwin. That gives 40 names on Darwin and 38 elsewhere. No name was removed.

**File identities** add:

- on all platforms: `audio_sink.h`, `tests/audio_reference.h` and `tests/installed/audio_consumer.c`;
- on Darwin: `appkit_audio_smoke.m` and `appkit_audio_runner.py`.

**New report entries.** `audio_public` and `audio_fixture_identities`. Also `appkit_audio`: artifact, sha256, elapsed, identities, the probe summary, policy, counters, engine counters and the pulled sha256. The stale `appkit-audio/appkit-audio-evidence.json` is unlinked before ctest. After ctest it must have status pass (`appkit_audio_evidence`) and this run's invocation (`appkit_audio_invocation`).

**ctest argv and costs.** The argv is unchanged apart from `-j str(min(4, cpu count))`. `cost_record(report, parallel, cpu_count, load_before, load_after)` returns:

- `ctest_wall_seconds` and `ctest_test_seconds_sum`
- `ctest_parallel`, `cpu_count` and `load_average` {before, after}, taken around the ctest stage
- `critical_path_test`
- the existing totals, counts and nesting note. The note now says the per-test sum can exceed the wall under -j.

**Record docs.**

- **Record rows** (each with provenance `project record` and a change trigger): `host_rate_label`, `host_drain_cadence`, `host_offline_claim` (inference, `18-RESEARCH.md`) and `installed_partition_prefix` (1,835,008 ticks).
- **Preservation map.** Rows for `host_audio_sink_contract` (AUD-13 sink, with its cases), `appkit_audio_smoke` (AUD-13 native host) and `installed_audio_contract` (AUD-12). The map's intro now says these Phase 18 rows name installed and native owners.
- **original-audio-game.md.** It gains `## Phase 18 status`. The deferral section is kept as history.

**Levers** (`headless-parallel.json`):

| Lever | Disposition |
|---|---|
| ctest_parallel | applied (N = 4) |
| graphics_debug_twin | rejected (`installed_graphics_public` kept) |
| sanitizer_O1 | held |
| cmake_build_parallel | deferred: the trigger is a build stage above 8 s, and N-d's was 7.22 s |
| shared_v12_runs, python_launch_merges | rejected |

CMakeLists.txt was not edited.

**Verify.**

- Registry sync printed `[]` for `build/audio-headless` (38, AppKit OFF) and for `build/native` (40).
- `cost_record` returned wall 6.0, sum 12.0, N 3 and critical path `a`.
- `audio_profile_contract` and `audio_oracle_self_check` passed 2/2. Their `-N` listing came first: #12 and #29.
- The acceptance greps printed 1, 1, 1, 2, 1/1 (the deadline expressions), 1/1 (installed_graphics_public), 1 and 1.
- In auto mode, the tracer gate re-ran verify. It passed.

## Task 2: phase gates

**Builds.** `cmake --build` succeeded for `build/audio-headless` and `build/audio-headless-san`, with exit 0 and 0 warnings each.

**Selection.** `-N --fixture-exclude-any '.*' -E '^(installed_.*|original_game_contract|appkit_.*)$'` listed 32 tests in each tree. The two listings were identical and held no installed, appkit or original_game_contract name.

**Timed `-j 4` runs** (`/usr/bin/time -p`):

| Tree | Result | real (s) | Per-test sum (s) | Longest | host_audio_sink_contract |
|---|---|---|---|---|---|
| build/audio-headless | 32/32 | 3.17 | 12.33 | original_graphics_game_contract 2.48 | 0.70 |
| build/audio-headless-san | 32/32 | 10.96 | 38.28 | original_graphics_game_contract 8.45 | 3.29 |

The sanitizer run includes the `reference_helper` case. It is the last headless ASan/UBSan observation of `audio_sink.h` and `tests/audio_reference.h` before N-d.

**Guard.** `git diff --quiet 60c80f8 --` over REQUIREMENTS.md, core.c, scsp.c/.h, include, tests/fixtures, the Phase 17 runner and consumer, appkit_background_smoke.m and appkit_host_runner.py exited 0.

**Temporary-directory churn probe** (throwaway, headless; inference). This checks the 18-02 risk that `$TMPDIR` changes during a strict read. The probe looped `installed_consumer.read_regular` on a file under `$TMPDIR` during the same 32-test `-j 4` selection:

- It saw `copy_changed` in 5 of 31,876 calls on the AppKit-OFF native tree, and in 7 of 130,804 calls on the sanitizer tree.
- With about ten home reads per run, that infers about 0.2 % per canonical run. The risk was accepted, and no `copy_changed` occurred.

## Task 2: N-c and N-d

**Counted unit.** One invocation, whatever its outcome. Commands were written in the preflight before either run. The `--write` rebinding changed only `scripts/check.py`.

**Preflight.** For each run, in order:

1. `preflight_fresh.py --check` reported fresh (16 files).
2. The configure-only call with check.py's arguments exited 0.
3. `ctest -N` listed exactly the REQUIRED names (40, set difference `[]`, identical for both trees).
4. The access checks found `sandbox_check` 0, graphic access, not remote, and `launchctl managername` `Background`.
5. The exact-name `pgrep -x` check was clean before and after.

The `-N` listing (both trees):

```
Test project <repository>/build/native   (build/sanitize: same 40 entries)
 #1 installed_consumer  #2 installed_copy_contract  #3 qualification_evidence_contract
 #4 headless_interaction_record  #5 lifecycle_headless  #6 headless_diagnostic_record  #7 lifecycle_contract
 #8 vdp1_diagnostic_baseline  #9 vdp1_diagnostic_drawing  #10 vdp1_diagnostic_contract
 #11 graphics_profile_contract  #12 audio_profile_contract  #13 audio_slot_contract  #14 audio_access_contract
 #15 profile_contract  #16 output_capabilities  #17 execution_contract  #18 graphics_work_overflow
 #19 execution_overflow  #20 audio_fault_contract  #21 shared_machine_contract  #22 direct_load_contract
 #23 installed_graphics_public  #24 installed_graphics_contract  #25 original_graphics_game_contract
 #26 original_audio_game_contract  #27 installed_audio_contract  #28 host_audio_sink_contract
 #29 audio_oracle_self_check  #30 graphics_legacy_game  #31 original_game_contract  #32 appkit_background_smoke
 #33 appkit_audio_smoke  #34 smpc_contract  #35 vdp2_frame_contract  #36 direct_load_assembled
 #37 sh2_tracer_fixture_contract  #38 headless_tracer_record  #39 media_contract  #40 persistence_contract
Total Tests: 40
```

**Stage costs (s).**

| | N-c native | N-d sanitizer |
|---|---|---|
| Interval (UTC) | 20:54:23Z to 20:54:45Z | 20:56:02Z to 20:56:45Z |
| Result | pass, exit 0, 40/40 run, 0 failed/skipped | pass, exit 0, 40/40 run, 0 failed/skipped |
| cmake/ctest version | 0.01 / 0.01 | 0.01 / 0.01 |
| configure | 0.36 | 0.32 |
| build | 1.10 | 7.22 |
| ctest wall (`-j 4`, 18 CPUs) | 19.80 | 35.79 |
| per-test sum | 37.41 | 94.91 |
| validation | 0.016 | 0.014 |
| **total wall (deadline 58)** | **21.31** | **43.38** |
| critical path | installed_consumer 17.88 (internal 17.83 of 40) | installed_consumer 32.34 (internal 32.26 of 40) |
| load average before / after | 11.80 / 11.05 | 9.42 / 10.97 |

**Per-test seconds, largest first.** The full lists are in the records.

- **N-c:** installed_consumer 17.88, original_graphics_game_contract 3.27, headless_interaction_record 2.95, appkit_audio_smoke 1.74, original_audio_game_contract 1.53, qualification_evidence_contract 1.19, installed_graphics_public 1.13, host_audio_sink_contract 1.05, headless_diagnostic_record 1.04, graphics_legacy_game 0.91. The other 30 took 0.83 s or less each.
- **N-d:** installed_consumer 32.34, original_graphics_game_contract 11.90, original_audio_game_contract 7.92, headless_interaction_record 5.52, installed_graphics_public 4.51, audio_slot_contract 4.39, graphics_legacy_game 4.12, headless_tracer_record 4.02, host_audio_sink_contract 3.94, appkit_audio_smoke 3.43, vdp1_diagnostic_contract 2.81. The other 29 took 1.71 s or less each.

**Critical path.** The `vs_appkit_process` lock serializes installed_consumer and appkit_audio_smoke:

- N-c: 17.88 + 1.74 = 19.62 s, against a 19.80 s ctest wall.
- N-d: 32.34 + 3.43 = 35.77 s, against 35.79 s.

**Installed stages under N-d (s).** original_game 5.07, build 4.54, appkit_background 3.79, restored_package_build 2.20, graphics_positive 1.82, audio_wrong_sample 1.79, audio_positive 1.69. Copy bounds: 260,278 of 262,144 bytes.

**Observed in both runs.**

- **Audio public.** It gave `none`, `audio_metadata`, `audio_sample`, `audio_cue_window` and `fifo_full`. The PCM was 40,960 bytes with sha256 `12e55fe4…8c997b`.
- **appkit_audio (smoke).** The record held this invocation and policy 2 before, after and at the end, with request_returned false. Counters: produced = enqueued = pulled = engine_frames = 10,240, overrun and underrun 0. Engine: 3 inits, 3 manual enables, 0 realtime starts, 0 live engines, 0 touches before enable and 0 input touches. The probe was exact, with max error 0 LSB and a wall of 10.19 ms (N-c) and 11.73 ms (N-d). `engine_frames_equal_pulled` was true. The runner took 1.68 s (N-c) and 3.38 s (N-d).
- **appkit_background.** It passed in 2.23 s (N-c) and 3.73 s (N-d).

**Dispositions.**

- **AUD-14** is observed met: both canonical checks pass under the unchanged 58 s deadline, with stage costs retained.
- **ASan/UBSan.** The installed audio consumer and the AppKit/AVFAudio smoke were first observed under ASan/UBSan here, in N-d. Both passed.
- **Headroom (observation).** The sanitizer installed_consumer under `-j 4` used 81 % of its 40 s internal deadline. That is above the 18-06 inference of 25.33 s and the 18-02 inference of 31.72 s. It is recorded for 18-08, and no bound was changed.
- **Not run.** No other native binary was launched, and there was no rerun.
- **For 18-08.** The records `evidence/N-c/check-summary.json` and `evidence/N-d/check-summary.json` hold no run ids, absolute paths or raw streams. 18-08 copies them to `.planning/milestones/v1.3-evidence/`.

## Deviations from Plan

1. **[Rule 2, safety] `appkit_audio_summary` factored and unit-checked before the run.** The record summary is a function. It was applied to the retained N-a record before N-c, so a missing key could not fail the single canonical run after a passing ctest.
2. **[Discretion] Throwaway temp-dir churn probe before N-c.** This was the 18-02 risk, measured headlessly. It is recorded as an inference in the preflight.
3. **[Discretion] Preservation-map intro amended.** It said that no installed or native test is part of the map, and the plan's new rows add both. It now says the Phase 18 rows name those owners.
4. **[Discretion] Results section in 18-BACKGROUND-PREFLIGHT.md.** It matches the N-a and N-b result sections.
5. **[Constraint] Requirements not marked.** The orchestrator forbids editing `.planning/REQUIREMENTS.md`, and the guard requires it unchanged since 60c80f8, so `requirements.mark-complete` was not run. AUD-14's observation is in this SUMMARY's frontmatter for 18-08 and verification.

**Total deviations:** 5. No assertion was weakened, no expectation was edited, no bound changed, no coverage was reduced, and nothing reran.

## Known Stubs

None.

## Self-Check: PASSED

- scripts/check.py, both doc files, the preflight and both `check-summary.json` records exist. The plan's Task 2 verify printed `[('pass', 21.31386), ('pass', 43.383475)]` with no absolute path.
- Commits dd5e3e3, 832d73e, e302f41, 9e4f5af and 30a0b64 are ancestors of HEAD. `git rev-list --count 8093bd2..HEAD` printed 5 before this docs commit.
- REQUIREMENTS.md and the guarded paths are unchanged since 60c80f8. The preflight binding is fresh, and there is no `__pycache__` outside build/.
