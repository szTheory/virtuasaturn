---
phase: 17-original-audible-guest-and-headless-proof
plan: 01
subsystem: audio-guest-fixture
status: complete
tags: [audio, scsp, sh2-guest, oracle, wav, headless, tracer]
requires:
  - Phase 16 SCSP PCM slot engine (profile 5, KYONEX latch, gain_division, 512-tick frame cadence)
  - v1.2 original-four-cell-graphics fixture (program.s digest 4187836b...5251)
provides:
  - tests/fixtures/audio-four-cell-game (fork with five AUDIO hunks, oracle, manifest, literal vectors)
  - scripts/sh2_audio_game_admission.py reached through the builder's audio- prefix dispatch
  - tests/original_audio_game_consumer.c (public-API consumer writing audio.wav and run.json)
  - tests/original_audio_game_runner.py (parse_wav, window/semantic/onset matching)
  - CMake audio_game_fixture target and original_audio_game_contract CTest
affects: [17-02, 17-03, 17-04, 17-05, phase-18]
tech-stack:
  added: []
  patterns: [whole-line AUDIO hunk markers with strip-digest admission, lint-then-exec oracle loading, onset-relative literal audio vectors, strict precedence WAV parser]
key-files:
  created:
    - tests/fixtures/audio-four-cell-game/program.s
    - tests/fixtures/audio-four-cell-game/oracle.py
    - tests/fixtures/audio-four-cell-game/manifest.json
    - tests/fixtures/audio-four-cell-game/expected-vectors.json
    - scripts/sh2_audio_game_admission.py
    - tests/original_audio_game_consumer.c
    - tests/original_audio_game_runner.py
  modified:
    - scripts/build_sh2_tracer.py
    - CMakeLists.txt
decisions:
  - "Admission pins AUDIO hunks in file order boot, hook-replay, hook-collect, cues, tables (the replay hook site precedes the collect hook site in v1.2)"
  - "sh2_audio_game_admission.py keeps its own copy of the v1.2 recipe and archive digest so build-evidence builder_sources names every admission source"
  - "The consumer schedules all (at most 16) input events before the first advance, as the research probe that measured the onsets did"
metrics:
  duration: "about 35 min"
  completed: 2026-11-25
actuals:
  tokens: 32400
  tasks: 3
  commits: 4
commits: 4
plan_head_before: 42cd14fbda676dff6c2a32653cfd3ce6f63300a6
plan_head_after: ebadddcb530c1813f37218f2b96fb6e979b8a085
---

# Phase 17 Plan 01: Original audible guest tracer Summary

The v1.2 four-cell game is forked with five marked AUDIO hunks that play guest-owned collect, win and replay cues on SCSP slots 8-10. The fork is admitted through a new builder module at net -85 builder bytes. A public-API consumer drains the audio, writes a labeled WAV and run.json, and a runner matches all 16 step windows and 17 checkpoints frame for frame and word for word against committed oracle literals.

## Task commits

| Task | Name | Commit | Files |
|------|------|--------|-------|
| 1 | Tracer build half: fork, cue oracle, admission module, net-zero builder dispatch | b7fda52 | audio-four-cell-game/{program.s,oracle.py,manifest.json}, scripts/sh2_audio_game_admission.py, scripts/build_sh2_tracer.py |
| 2 | Tracer run half: public-API consumer, strict WAV runner, collect cue matched | 18a0d67 | tests/original_audio_game_consumer.c, tests/original_audio_game_runner.py, CMakeLists.txt (+ admission constants, see deviation 3) |
| 3 (RED) | Runner requires literal vectors, semantic words and pinned onsets | 1c327ae | tests/original_audio_game_runner.py |
| 3 (GREEN) | Oracle vectors, rule-derived checkpoints, manifest observations | ebadddc | audio-four-cell-game/{oracle.py,expected-vectors.json,manifest.json} |

## Measurements (D-13)

- Builder bytes: 63,088 before, 63,003 after (limit 63,088). Byte ledger: registry entry plus `startswith("audio-")` dispatch at the four sites and the required-tool tuple, +320 (63,408); shared `LD` constant replacing the 7 identical linker lines, -307 (63,101); shorter `audio_admission` docstring, -98 (63,003). Net -85, the same as the research figure. INPUT_LIMIT is unchanged.
- Fork image: 9,024 bytes, program.bin sha256 `96def635...13a3d`, program.elf sha256 `e9b0f057...43f6c`. Cue tables: 352 words (704 bytes), sha256 `3ca8b901...8ba5b`. Admission self-test: 10 negative controls.
- Onsets, in frames after the window start, measured through the public API (profile 5, regular partition): step 2: 4, step 7: 4, step 10: 0, step 13: 5, step 15: 2. All are within the 16-frame bound and identical to 17-RESEARCH.md. They are pinned in manifest `observations.onset_frames`.
- Boot ticks: 2,389. This is the research measurement, recorded in the manifest as recorded-only and not re-measured; the public API has no boot-ready tick.
- Stream: 10,240 frames for 5,242,880 ticks, from 1,280 advance calls. audio.wav is 41,130 bytes and expected-vectors.json is 17,366 bytes (limit 65,536). The oracle is 20,639 bytes and passes the unchanged lint.
- Wave gate: `ctest -N` lists 30 tests and includes original_audio_game_contract. All 30 passed in 10.9 s; original_audio_game_contract took 0.27 s (Debug tree).

## Verification

- Task 1: the configure and build passed with all fixture targets re-admitted (audio-diagnostic still admits with 38 controls). The builder is 63,003 bytes (63,088 limit). The oracle lint and `--check-program` passed. The direct fork build with `--verify --self-test` admitted, and `builder_sources` names `scripts/sh2_audio_game_admission.py`. The four pre-existing tests passed.
- Tracer gate, after Task 2: the five-test selection passed. The step-2 collect cue showed zeros, then the oracle's 96 literal frames from onset 4, then zeros.
- Task 3: `--check-vectors` exits 0. A changed frame value gives `vectors_mismatch:document.cues.collect.frames.0.0` with exit 1. The contract passes with 16 windows, 17 checkpoints and onsets 2:4,7:4,10:0,13:5,15:2. Six runner controls run with exact predicates: vectors_not_regenerated, vectors_duplicate_json_key, audio_vector_mismatch:2:3086:1, wav_truncated (raw cut), wav_truncated (header-consistent frame drop) and wav_trailing_bytes. A manual check with a temp manifest pinning step 2 at 5 gave `onset_observation_mismatch:2`.
- Guards: `git diff --quiet 6a970eb -- tests/fixtures/original-four-cell-graphics src include .planning/REQUIREMENTS.md scripts/check.py` exits 0. No `__pycache__` exists under scripts/ or tests/.

## Deviations from Plan

1. **[Plan count] `grep -c 'audio-four-cell-game' scripts/build_sh2_tracer.py` prints 2, not 1.** The single registry entry is written on two lines, the key and its `directory`. This is the research-measured edit, so nothing else matches; the plan miscounted.
2. **[Rule 1] Hunk order.** In v1.2 the replay hook site (Start restart block) comes before the collect hook site, so the file order is boot, hook-replay, hook-collect, cues, tables. Admission requires exactly that order (`audio_game_marker_grammar:order`). The must-have's list is a set of names, not an order. 17-02's hunk pins should use these names and this order.
3. **[Rule 2] Admission source completeness (committed in 18a0d67).** The Task 1 module first imported the recipe and archive constants from `scripts/sh2_audio_admission.py`. That file is not in the fork's `builder_sources`, so the module now carries its own copy and imports no sibling admission module. Admission behavior is unchanged.
4. **[Ordering] `--vectors` existence.** The Task 2 runner did not require `--vectors` to exist, because the file is only generated in Task 3. Task 3 restored the requirement, so every input path is now required.
5. **[Rule 2] Consumer additions.** `--control no-drain` turns a VS_NOT_READY advance into `fifo_full`, a research-described control that is not exercised yet. Profile 4 skips draining and writes an empty data chunk, for 17-03's baseline runs. `run_audio_self_tests` returns the builder's generic controls plus three game controls (strip_digest, malformed_marker, product_identity) rather than an empty list; 17-02 extends it.
6. **[Naming] Labels.** The research guest's `.A_*` labels are renamed `.L_A_*` so they stay local, and the unused `.A_KEYON` label is dropped. The instruction stream is the measured research guest: the image is 9,024 bytes, the strip digest matches, and the onsets are unchanged.

## Notes for later plans

- The runner imports sibling test modules, so it must run as `python3 -B` (CTest's form). `python3 -I` drops the script directory from sys.path.
- The runner already accepts `--baseline-fixture`, `--baseline-manifest`, `--slot-oracle`, `--diagnostic-oracle` and `--player` and requires them to exist, but it does not use them yet (17-02, 17-03 and 17-04 do). `--partition irregular` exits 2 until 17-03.
- `parse_wav(data, expected_frames)` is the only producer of `wav_truncated`.

## Self-Check: PASSED

- All 7 created files and both modified files exist.
- Commits b7fda52, 18a0d67, 1c327ae and ebadddc are ancestors of HEAD. `git rev-list --count 42cd14f..HEAD` is 4 before this docs commit.
- The tracer gate was green before Task 3 started, and the wave gate passed 30 of 30.
