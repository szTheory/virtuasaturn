---
phase: 17-original-audible-guest-and-headless-proof
plan: 03
subsystem: audio-headless-consumer
status: complete
tags: [audio, partition, wav, digest, preservation, negative-controls, headless]
requires:
  - 17-01 consumer, runner (parse_wav, window/semantic/onset matching) and CMake wiring
  - 17-02 hunk pins and fork image 0fad450b...05fa42
provides:
  - consumer --partition irregular, per-checkpoint video.bin, work totals and slot 0/1 words, profile-4 mode, --control no-drain report
  - runner partition equality, audio-digest.json writer and independent recompute, v1.2 preservation, classify() and the four D-07 controls with wrong-code checks
affects: [17-04, 17-05, phase-18]
tech-stack:
  added: []
  patterns: [drained-since-previous-checkpoint audio segments, canonical JSON digest re-read and recomputed from disk bytes, exact_control (exact code plus wrong-code rejection), one-line strict child JSON report]
key-files:
  created: []
  modified:
    - tests/original_audio_game_consumer.c
    - tests/original_audio_game_runner.py
key-decisions:
  - "A checkpoint's audio is the segment drained since the previous checkpoint (frames [previous tick // 512, tick // 512)); the window starting at step k is checkpoint k+1's segment, and its onset must equal the pinned onset"
  - "Work totals are job, total_cpu_attempts and total_device_units; the per-transaction counters reset at every plot, so they are not totals"
  - "audio_vector_mismatch names the channel L or R, as the plan's code does; the 17-01 flip control now expects :R"
requirements-completed: [AUD-10, AUD-11]
duration: "8 min from the recorded start (14:59:54Z, after context load) to the summary"
completed: 2026-11-25
actuals:
  tokens: 9600
  tasks: 2
  commits: 4
commits: 4
plan_head_before: 287fa6317ad0b3abbf640837022e219a873445a3
plan_head_after: 2db6fddf3887c2e3bc87338b7771c6d8de850904
---

# Phase 17 Plan 03: Partitions, digest file, v1.2 preservation and exact-code controls Summary

The consumer now runs the fork under a regular (4096) and an irregular (repeating 1/17/997/4096/211) partition. At every checkpoint it captures frame ids, work totals, slot 0/1 words and copied frames, and it reports fifo_full as a one-line JSON record. The runner shows the two partitions give equal evidence at all 17 checkpoints and byte-identical WAV data. It writes audio-digest.json and recomputes every field from the bytes on disk. It runs the unmodified v1.2 image on profiles 4 and 5 and shows it is preserved and silent. Each of the four D-07 controls fails with its exact code, and expecting a different code is itself refused.

## Task commits

| Task | Name | Commit | Files |
|------|------|--------|-------|
| 1 (RED) | Runner requires partitions, video/work capture and audio-digest.json | c51bf52 | tests/original_audio_game_runner.py |
| 1 (GREEN) | Consumer irregular partition, video/work capture, profile-4 mode, no-drain report | 543faed | tests/original_audio_game_consumer.c |
| 2 (RED) | v1.2 preservation, classify() and the four exact-code controls | 28fbae9 | tests/original_audio_game_runner.py |
| 2 (GREEN) | Channel named L/R; parse-rule guards | 2db6fdd | tests/original_audio_game_runner.py |

## TDD gate

- Task 1 RED: the contract failed with `original audio game contract failed: run_record`. This is the planned assertion: the 17-02 consumer's run.json lacked frame_id, work, slot_words, audio counts and drain_calls. GREEN: the contract passed with `partitions=regular(1280 calls),irregular(4984 calls) equal`.
- Task 2 RED: the contract failed with `wrong_control_predicate:audio_vector_mismatch:2:3086:1`. This is the planned assertion: the controls require the channel to be named, and match_window still emitted 0/1. Baseline identity, all four runs, preservation and its controls had already passed. GREEN was a runner-only fix, because the plan places every consumer behavior in Task 1.
- RED output is CTest console text, a format the tdd-red-evidence classifier does not parse. The semantic assessment above is the record.

## Measurements

- original_audio_game_contract: 0.83 to 0.89 s alone and 1.20 s inside the full suite (Debug, native). It spawns **5 consumer children**: fork regular, fork irregular, v1.2 on profile 4, v1.2 on profile 5, and the no-drain control. Together they run 21,106,688 ticks: four runs of 5,242,880 ticks plus 135,168 for the fifo child (32 accepted advances and the retry after the drain). This is the input to 17-05's sanitizer gate.
- Fork, regular partition: 1,280 advance calls and 1,280 drain calls. Irregular partition: 4,984 of each. Both give 10,240 frames, 544 nonzero frames, peak 16,256, continuous first_frame_id and pcm_sha256 `12e55fe4...8c997b`. Frame ids at the 17 checkpoints are 1,1,2,3,3,3,4,4,5,5,6,7,7,7,8,9,10, the research observation; they are compared between runs, not pinned. total_cpu_attempts equals the tick count at every checkpoint, so the work totals also match across images.
- Evidence sizes: audio.wav 41,130 bytes, video.bin 2,437,120 (17 x 143,360), run.json 4,431 (limit 65,536), audio-digest.json 8,723. All 32 slot 0/1 words read zero at every fork checkpoint (17-04 asserts this).
- no-drain child: `{"failure":"fifo_full","advance_call":33,"consumed_ticks":131072,"pending_frames":256,"after_drain_first_frame_id":0,"next_advance_ok":true}`, exit 1, with no outputs written.
- Wave gate: `ctest -N` with the HX selection listed 31 tests and none of installed_*, original_game_contract or appkit_*. All 31 passed in 13.82 s. original_graphics_game_contract took 3.68 s (2.49 s alone), so most of the difference from 17-02's 9.36 s is machine-load variance, not this test.

## Verification

- Task 1 verify: the build passed with -Werror and no warnings. `ctest -N` found original_audio_game_contract, and it passed. Acceptance greps: `irregular` 5, `fifo_full` 3, `audio-digest.json` 5, `partition_mismatch` 4, `src/headless.c` 1 (unchanged). `git diff --quiet 6a970eb -- src include` exits 0.
- Task 2 verify: original_graphics_game_contract and original_audio_game_contract both passed. Acceptance greps: `silent_guest` 5, `wav_truncated` 15, `preservation_mismatch` 9, `wrong_control_predicate` 1, `wav_data_excess` 3. `git diff --quiet 6a970eb` exits 0 for the v1.2 fixture, its runner and its contract, and also for src, include, .planning/REQUIREMENTS.md and scripts/check.py.
- Controls, each through `exact_control` (the exact code, then a wrong expected code refused as `wrong_control_predicate:<actual>`):
  - wrong_sample gives `audio_vector_mismatch:2:3093:L`.
  - drop_3_frames gives `wav_truncated` through rule 4. A guard confirms it parses as a 3-frame-shorter stream.
  - cut_6_bytes gives `wav_truncated` through rule 1. A guard confirms the RIFF size points past the file end.
  - The 17-01 controls cut_3_bytes, drop_1_frame and trailing_4_bytes give `wav_truncated`, `wav_truncated` and `wav_trailing_bytes`.
  - The ownership controls give `wav_data_excess` and `wav_icmt_text`.
  - The v1.2 profile-5 WAV gives `silent_guest`.
  - The no-drain child gives `fifo_full`. Its stdout is one strict line, and a duplicate-key line is refused as `fifo_stdout_duplicate_json_key`.
  - Partition controls: `partition_mismatch:step-07:semantic` and `partition_mismatch:step-10:video` from temp copies; `frame_count_mismatch` and `first_frame_discontinuity` from in-memory changes.
  - Preservation controls: `preservation_mismatch:p4_p5:step-07:words`, `preservation_mismatch:fork:step-07:words` and `preservation_mismatch:audio`. A changed fork word 7 is accepted.
  - Digest controls: `digest_mismatch:pcm_sha256` and `digest_mismatch:peak`.
- The builder is 63,003 bytes (unchanged; limit 63,088). There is no `__pycache__` under scripts/ or tests/. The runner runs as `python3 -B`.

## Deviations from Plan

1. **[Naming] Channel label.** 17-01 emitted `audio_vector_mismatch:<step>:<frame>:0|1`. The plan's code is `...:L`, so match_window now emits L/R, and the 17-01 flip control expects `audio_vector_mismatch:2:3086:R`. That control is unchanged apart from the label.
2. **[Rule 2] Extra controls beyond the behavior block.** These are the frame-count and continuity controls, the two digest controls, four preservation controls, the duplicate-key stdout control, the two parse-rule guards and a `partition_not_irregular` check (the irregular run must make more advance calls). All are additive and none weakens a listed control.
3. **[Design] Per-checkpoint audio segment.** A checkpoint's audio digest, onset, peak and nonzero count describe the frames drained since the previous checkpoint. This is the only definition that covers the whole stream. Because of it, the collect onset of window step 2 appears at checkpoint step-03, and `check_digest_onsets` ties each segment's onset to the pinned window onsets.
4. **[Design] Comparison fields.** p4_p5 compares all 8 semantic words. The 3 words at the cue-record address are not a v1.2 record, so they are only in the same-image partition semantic digest. "Work totals" are job, total_cpu_attempts and total_device_units.
5. **[Refactor] 17-01 parse controls.** The three 17-01 parse_wav controls now run through classify() and exact_control. They keep the same codes and gain a wrong-code check.

## Self-Check: PASSED

- Both modified files exist. Commits c51bf52, 543faed, 28fbae9 and 2db6fdd are ancestors of HEAD, and `git rev-list --count 287fa63..HEAD` is 4 before this docs commit.
- The wave gate passed 31 of 31. The protected-path and core guards exit 0.
