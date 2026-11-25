---
phase: 18-installed-and-host-playback-qualification
plan: 06
subsystem: installed-audio-route
status: complete
tags: [audio, installed, relocated, copy-cap, digest-tie, native-run, n-b, background-only, aud-12]
requires:
  - phase: 18-03
    provides: tests/installed/audio_consumer.c, audio_public(), validate_audio(), AUDIO_RUNS, PHASE17_PCM_SHA256
  - phase: 18-04
    provides: TOTAL_CAP 262144, inventory_report, measured payload 229,097 B
  - phase: 18-05
    provides: 18-BACKGROUND-PREFLIGHT.md and preflight_fresh.py, N-a pass
provides:
  - audio consumer and audio image in the installed route (one install, relocation, configure and build)
  - validate_evidence audio component, validate_audio_digest and `--validate audio`
  - installed_audio_contract CTest (validator-only, DEPENDS original_audio_game_contract)
  - synthetic audio evidence, 13 audio mutations and test_audio_digest_tie
  - N-b command, re-bound preflight and evidence/N-b/installed-summary.json (pass)
affects: [18-07, 18-08]
tech-stack:
  added: []
  patterns: [comment/whitespace-only compaction proven by an identical comment-stripped C token stream, foreach target block in the copied CMake]
key-files:
  created:
    - .planning/phases/18-installed-and-host-playback-qualification/evidence/N-b/installed-summary.json
  modified:
    - tests/installed/audio_consumer.c
    - tests/installed_consumer.py
    - tests/installed/CMakeLists.txt
    - CMakeLists.txt
    - tests/installed_copy_contract.py
    - tests/qualification_evidence_contract.py
    - .planning/phases/18-installed-and-host-playback-qualification/18-BACKGROUND-PREFLIGHT.md
key-decisions:
  - "18-06: TOTAL_CAP stays 262,144. Copied bytes were cut by 4,158 B instead: audio_consumer.c was compacted 26,084 to 22,045 B (comments, two-space indent, packed tables; the comment-stripped token stream is identical) and the copied CMake gained a foreach block (+112 B, not +231 B). Measured actual is 260,278 B, leaving 1,866 B headroom"
  - "18-06: validate_audio_digest maps an absent, oversized, malformed or duplicate-key audio-digest.json to the single fail-closed code audio_digest_tie. It also requires the record's pcm_sha256 to equal the pinned literal, so a stale digest file that agrees with a wrong record still fails"
  - "18-06: N-b passed once, serially. The contended sanitizer installed_consumer inference is 25.33 s, at or below 36 s, so 18-07 may proceed"
requirements-completed: [AUD-12]
duration: "about 8 min of execution (20:35Z to 20:43Z), after context reading"
completed: 2026-11-25
actuals:
  tokens: 16469
  tasks: 3
  commits: 5
commits: 5
plan_head_before: e8a9ab95bd100a806bf8f7a46471b0733fa62f77
plan_head_after: af5f48607dae00cb369506404c85a504f03d43ff
---

# Phase 18 Plan 06: Installed audio consumer and native run N-b Summary

**The installed/relocated route now copies, builds and runs the audio consumer against the packaged core, with no second setup. Its five children go through the shared `run()`. `validate_evidence` requires the audio component, and `installed_audio_contract` ties the PCM digest to Phase 17's `audio-digest.json`. N-b ran once, serially and background-only, and passed 7/7 in 16.38 s. `installed_consumer` took 14.73 s, the audio PCM equals `12e55fe4…8c997b`, and policy was 2 throughout.** The copy cap is unchanged at 262,144. The payload was cut to 260,278 bytes instead.

## Task commits

| Task | Name | Commit | Files |
|------|------|--------|-------|
| 1 | Compact audio_consumer.c for the copy cap (token stream unchanged) | c4021ea | tests/installed/audio_consumer.c |
| 1 | Tracer: audio consumer in the installed route; installed_audio_contract | c6da895 | tests/installed_consumer.py, tests/installed/CMakeLists.txt, CMakeLists.txt |
| 2 | Offline validators: identities, admission, synthetic audio evidence, mutations, digest tie | 02a883a | tests/installed_consumer.py, tests/installed_copy_contract.py, tests/qualification_evidence_contract.py |
| 3 | N-b command, reviewed delta, re-bound preflight | 8be39bf | 18-BACKGROUND-PREFLIGHT.md |
| 3 | N-b record and result | af5f486 | 18-BACKGROUND-PREFLIGHT.md, evidence/N-b/installed-summary.json |

## Copy byte ledger (reader-only `--inventory-only`, build/audio-headless)

| Item | Bytes |
|---|---|
| 18-04 measured payload (18 inputs) | 229,097 |
| + audio_consumer.c as written in 18-03 | 26,084 |
| + resources/audio-four-cell-game.bin | 9,024 |
| + copied CMakeLists, three plain target lines | 231 |
| **Unreduced projection** | **264,436** (2,292 over) |
| audio_consumer.c 26,084 → 22,045 | −4,039 |
| CMake foreach block instead of three lines (+112) | −119 |
| **Measured actual (20 inputs)** | **260,278** (1,866 under 262,144) |

- **What the compaction changed.** Only comments and whitespace: condensed comments, two-space indentation, frame tables packed with no inner spaces in collect and win, and expression lines joined at 120 columns or less.
- **Proof that nothing else changed.**
  - After comments are removed, the C token stream is identical, with string literals kept whole.
  - `audio_consumer_literals` parses identical tables from the old and new files.
  - The drift control and its nine mutations still pass.
  - The `-Werror` dev build passes, and so does a `-O3 -DNDEBUG` compile with and without ASan/UBSan.
  - The native and sanitizer `--audio-public-only` runs give the same five details and PCM `12e55fe4…`.
- **Headroom shortfall.** The reduction exceeds 4 KB, but the headroom is 1,866 B. Reaching 4 KB of headroom would need a change to the table representation and the drift control. That was not done.

## N-b (counted unit: one invocation)

Command, written in 18-BACKGROUND-PREFLIGHT.md before the run:

```sh
ctest --test-dir build/native -j1 -R '^(original_audio_game_contract|installed_consumer|installed_audio_contract|installed_copy_contract|installed_graphics_contract|original_game_contract|appkit_background_smoke)$' --output-on-failure --no-tests=error
```

**Preflight.** Each step ran once, and all passed:

- AppKit-ON Debug configure and `cmake --build build/native` built with 0 warnings.
- `preflight_fresh.py --write` re-bound three changed files (installed_consumer.py and both CMakeLists), and `--check` then reported 16 files fresh.
- The exact-name `pgrep -x` check was clean before and after.
- The access checks found `sandbox_check` 0, graphic access, not remote, and `Background`.
- The `-N` listing:

```
Test project <repository>/build/native
  Test  #1: installed_consumer
  Test  #2: installed_copy_contract
  Test #24: installed_graphics_contract
  Test #26: original_audio_game_contract
  Test #27: installed_audio_contract
  Test #31: original_game_contract
  Test #32: appkit_background_smoke

Total Tests: 7
```

**Result.** The run went from 20:41:20Z to 20:41:36Z, and ctest exited 0. Load average was 9.02 before and 8.47 after.

| Test | Seconds |
|---|---|
| installed_consumer | 14.73 (internal 14.66 of 40) |
| installed_copy_contract | 0.32 |
| installed_graphics_contract | 0.06 |
| original_audio_game_contract | 1.07 |
| installed_audio_contract | 0.06 |
| original_game_contract | 0.06 |
| appkit_background_smoke (validator) | 0.06 |

- **Stage costs (s).**
  - Main stages: appkit_background 2.33, restored_package_build 2.21, build 2.04, original_game 1.12.
  - missing_header_* 2.40, restored_* 2.40, missing_copy_* 1.76.
  - The six graphics children took 0.63 and the five audio children 0.60: positive 0.22, wrong-sample 0.22, withheld-input 0.15, no-drain 0.01, wrong-metadata 0.003.
  - install 0.03, execute 0.04, relocation under 0.001.
- **Setup counts.** 1 install, 1 relocation, 1 primary configure and 1 primary build. There were 8 configure probes and 3 build probes, and audio_consumers is 5.
- **Phase 14 comparison.** `installed_consumer` took 14.73 s here, against 15.53 s for v1.2 native. That is 0.80 s faster with the audio consumer added, on a machine at load average about 9.
- **Audio records.** All five matched exactly: positive `none` (10,240 frames, 544 nonzero), then `audio_metadata`, `audio_sample`, `audio_cue_window` and `fifo_full`. The PCM was 40,960 bytes with the pinned sha256, and the digest tie passed against the `audio-digest.json` written in the same invocation.
- **Background safety.** The copied wrapper kept policy 2 in every safety sample. There were 0 activation, window, key, order, responder or policy requests and 0 activation notifications.
- **Headroom (inference).** 14.73 × (20.84 / 15.60) × (41.63 / 32.34) = 25.33 s, at or below 36 s, so there is no stop before 18-07. The 18-02 inference was 31.72 s.
- **Disposition.** AUD-12 is observed natively through the installed/relocated route. The installed audio consumer under ASan/UBSan remains unobserved until N-d.

## Deviations from Plan

1. **[Owner guidance, copy cap] audio_consumer.c compacted rather than the cap raised.** As directed, the cap was not raised. The file was compacted with comment and whitespace changes only, and its token stream is identical (see the ledger). The file is outside the plan's `files_modified` list; the orchestrator's guidance authorized the edit.
2. **[Discretion] foreach in the copied CMake.** Both test consumers share one options/link block. The compile flags and link inputs are unchanged.
3. **[Discretion, stricter] Extra audio mutations.** The plan listed five: a control marked pass, a wrong detail, a changed digest, the block removed and the target removed. Thirteen were added, covering also pcm_bytes, image identity, the compile source, copy closure, admission, sources and a missing run. The digest-tie test adds the image identity, a missing key, a malformed file, an oversized file, an off-literal record and the CLI exit codes 0 and 1.
4. **[Discretion] One fail-closed code.** Every digest read or decode failure maps to `audio_digest_tie`, including duplicate keys, which the plan names "unreadable".

**Total deviations:** 4. No assertion was weakened, no expectation was edited, no bound changed, and nothing reran.

## Verification

- Task 1: the inventory printed `260278 262144 True`, and the json-v1 check passed. The acceptance greps printed 4, 1, 2, 1, 1 and 2.
- Task 2: py_compile passed, the offline copy contract passed, and `qualification_evidence_contract` passed 12/12 on both the native and sanitizer headless trees. The headless `-N` listed 32 tests with no installed, appkit or original_game_contract names, and 32/32 passed. The acceptance greps printed 12, 1, 9 and 32.
- Task 3: the plan's verify passed (fresh binding, summary pass, no absolute path). The grep counts were 3 and 1.
- `git diff --quiet 60c80f8 --` over core, scsp, include, check.py, fixtures, the Phase 17 runner and consumer, and REQUIREMENTS.md exited 0. The native host and smoke sources are unchanged since e8a9ab9, and there is no `__pycache__`.

## Known Stubs

None.

## Self-Check: PASSED

- All files under key-files exist, and evidence/N-b/installed-summary.json is retained.
- Commits c4021ea, c6da895, 02a883a, 8be39bf and af5f486 are ancestors of HEAD. `git rev-list --count e8a9ab9..HEAD` printed 5 before this docs commit.
