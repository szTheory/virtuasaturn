---
phase: 17-original-audible-guest-and-headless-proof
plan: 04
subsystem: audio-headless-consumer
status: complete
tags: [audio, lifecycle, reset, reload, recognition, absence, preempt, lint, headless]
requires:
  - 17-03 consumer (partitions, slot 0/1 words, run.json) and runner (classify, exact_control, digest)
  - 17-02 cue_script(game, slot, name) and the slot-case oracle
  - Phase 16 audio_slot_player --script and audio_access_contract stale_state
provides:
  - consumer --lifecycle reset|reload --at TICK with heap snapshots of sound RAM and registers
  - runner lifecycle cases, diagnostic absence, patched-table run, host-scripted register replay, scripted preempt and src lint, each with exact-code controls
affects: [17-05, phase-18]
tech-stack:
  added: []
  patterns: [stop-tick run loop shared by the recorded run and the lifecycle prefix, pre-operation state recorded beside the post-operation checks, host-scripted register replay through the slot player]
key-files:
  created: []
  modified:
    - tests/original_audio_game_consumer.c
    - tests/original_audio_game_runner.py
key-decisions:
  - "Each lifecycle case records the state it interrupted (frames, nonzero frames, last frame, slot +00 words, and the same zero checks on the live sound state) so the during/ENDED names are verified, not asserted"
  - "The scripted preempt places the key-off triple and the replay key-on from the first tick of sounding frame 20; the runner requires both KYONEX stores in that frame"
  - "The src scan covers src/*.c and src/*.h only, lowercased, and is reported as a lint; the no-recognition claim rests on the patched-table run and the host-scripted register replay"
requirements-completed: [AUD-09, AUD-10]
duration: "about 11 min from the recorded start (15:12:32Z, after context load)"
completed: 2026-11-25
actuals:
  tokens: 11900
  tasks: 2
  commits: 3
commits: 3
plan_head_before: 6285c531657ca03a59933224cf4c6ddb71048f5e
plan_head_after: 95646cbc9ce89807b92cd9daa636a7d6a73b2565
---

# Phase 17 Plan 04: Lifecycle, diagnostic absence and no-recognition controls Summary

The consumer can now interrupt a run with a reset or a reload. It snapshots all 512 KiB of sound RAM and the 0xEE4 register bytes into heap buffers, drains once, and reruns the whole schedule. In all four cases (reset or reload, at 810,000 during the collect cue or at 880,000 after the slot ENDED with KYONB=1) every byte reads zero, the drain returns 0 frames from frame id 0, and the rerun equals a fresh run byte for byte.

The runner also shows the diagnostic cues are absent. No diagnostic table run, slot or SA byte appears in the game, and slot 0/1 words are zero in every fork run. The engine follows guest bytes and registers: a patched collect table plays the oracle's render of the replaced bytes, and a host-scripted register replay through audio_slot_player, with no SH-2 guest image, equals both oracles. The scripted preempt equals the slot oracle. The src scan is reported as a lint, not proof.

## Task commits

| Task | Name | Commit | Files |
|------|------|--------|-------|
| 1 (RED) | Runner requires the reset/reload lifecycle cases | 499a8f2 | tests/original_audio_game_runner.py |
| 1 (GREEN) | Consumer --lifecycle reset/reload --at with heap snapshots and a rerun | c9e3a0c | tests/original_audio_game_consumer.c |
| 2 | Absence, patched table, host-scripted register replay, scripted preempt, src lint | 95646cb | tests/original_audio_game_runner.py |

## TDD gate

- Task 1 RED: `original audio game contract failed: consumer_failed:lifecycle-reset_during:2:`. The fresh lifecycle reference had already passed its checks: the collect cue was onset-relative at onset 5 (frames 1567-1662), and the cue record named one collect cue. The first lifecycle child was then refused (exit 2, unknown argument `--lifecycle`). The planned behavior was absent, but the failure is a refused child, not a lifecycle field assertion. GREEN: all four cases passed with no runner change.
- Task 2 changes only the runner, and it passed on its first run. The engine and fixture it tests already existed, so it is committed as `test(17-04)`. Each new check is shown to be sensitive by an exact-code control: the mutated input fails with the exact code, and expecting a different code is refused.
- The RED output is CTest console text, which the tdd-red-evidence classifier does not parse. The assessment above is the record.

## Lifecycle limits (state these in 17-05 docs)

- **Sensitivity limit.** Before each key-on, the guest's own trigger issues a key-off KYONEX, which clears a stale ENDED slot. So these lifecycle cases detect stale PLAYING slots, sound RAM, registers and FIFO, but not a surviving ENDED slot. That caveat covers only slot-internal state (play position, EG/ended flag, latched KYONB). Surviving sound RAM or register bytes are still caught here by `sound_ram_zero` and `registers_zero`. Phase 16's audio_access_contract `stale_state` case and its `reset_skips_scsp` mutation cover the ENDED slot. That test passed in both verify runs.
- **Reload is not independent of reset.** `vs_instance_load_direct` calls the same `clear_execution_state` helper (src/core.c) that `vs_instance_reset` uses. The two reload cases therefore exercise the load entry point and its ordering, not a second clearing mechanism. A defect inside `clear_execution_state` would fail reset and reload together.

## Measurements

- **original_audio_game_contract, native Debug:** 1.14-1.16 s alone (0.80-0.85 s before this plan) and 1.16 s in the full suite. These are the inputs to 17-05's sanitizer gate.
  - **Children:** 11 consumer children: the 5 from 17-03, plus the lifecycle reference, the 4 lifecycle cases and the patched-table run. 4 player children: the collect, win and replay register replays and the preempt.
  - **Ticks:** consumers run 29,886,688 ticks: 17-03's 21,106,688, plus 900,000 for the reference, 6,980,000 for the four lifecycle cases (4 x 900,000 + 2 x 810,000 + 2 x 880,000) and 900,000 for the patched run. Players run 240,640 ticks (104 + 201 + 72 + 93 frames x 512). The total is 30,127,328 ticks.
  - **Sanitizer estimate:** at the research's 0.16 s/Mtick, the +8.78M consumer ticks would add about 1.4 s under ASan. This is an estimate; 17-05 measures it.
- **Lifecycle record:**
  - Before the operation at 810,000: 1,582 frames drained, 15 of them nonzero, last frame nonzero.
  - Before the operation at 880,000: 1,718 frames drained, all 96 cue frames nonzero, last frame zero.
  - Both times, slot 8 +00 reads 0x0800 (KYONB=1), and sound RAM and registers read nonzero.
  - After every operation: everything reads zero, and the drain returns 0 frames with first_frame_id 0.
  - Every rerun makes 221 advance and 221 drain calls, the same as the reference.
- **Absence:**
  - 81 distinct 16-word runs of the diagnostic tables, none found in the 352 game table words read at `audio_cue_tables` (0x06006080, image offset 0x2080).
  - Slot 0/1 words are zero at 52 checkpoints across 8 fork runs: regular, irregular, the lifecycle reference, the 4 lifecycle reruns and the patched-table run.
- **Recognition:**
  - The negated collect table plays its own render at the reference onset. Words, frame ids, video and work equal the reference; only the audio differs.
  - The register replays key on at frames collect 0, win 1 and replay 0.
  - The preempt script has 192 ops. Collect keys on at player frame 1. The key-off triple and the replay key-on land in player frame 21, which is sounding frame 20.
- **src lint:** 4 files scanned (core.c, headless.c, scsp.c, scsp.h), with no token and no 64-hex-digit run.
- **Wave gate:** `ctest -N` with the HX selection listed 31 tests and no excluded name. All 31 passed in 9.72 s.

## Verification

- **Task 1 verify:** the build had no warnings. `ctest -N` listed both tests, and audio_access_contract and original_audio_game_contract passed.
  - Acceptance greps: `lifecycle` 22, `stale_state:` 3, `malloc` 3, `surviving ENDED slot` and `clear_execution_state` in this file.
  - Consumer refusals (exit 2): a bad operation, `--at` without `--lifecycle` and the reverse, `--at` of 0 or end, `--control no-drain` with `--lifecycle`, profile 4 with `--lifecycle`, and a repeated `--lifecycle`.
- **Task 2 verify:** the four selected tests (original_audio_game_contract, audio_oracle_self_check, audio_slot_contract, audio_profile_contract) passed.
  - Acceptance greps: `lint, not proof` 2, `preempt_control_mismatch` 3, `diagnostic_table_present` 2, `recognition_patched_mismatch` 7, `host-scripted register replay` 4.
  - The guard `git diff --quiet 6a970eb -- src include tests/fixtures/audio-diagnostic tests/fixtures/audio-slot-cases tests/audio_slot_player.c` exits 0.
  - No runner text calls the replay a different or second guest.
- **Controls,** each through `exact_control`:
  - `stale_state:reset_during:sound_ram_zero` and `lifecycle_mismatch:reset_during:audio` (frame 1580 changed), on temp copies.
  - `diagnostic_table_present`: a diagnostic run spliced into a temp image copy.
  - `diagnostic_slot_touched:main:step-07`: a run.json copy with slot 0 +00 = 0x0820.
  - `diagnostic_slot_overlap` twice: slot 8 added, and one shared SA byte.
  - `recognition_patched_mismatch` twice: the patched stream against the unpatched render, and the reference against the patched render.
  - `preempt_control_mismatch:21`: the expectation shifted by one frame.
  - `src_fixture_reference:src/scsp.h:audio-four-cell-game`: a temp copy.

## Deviations from Plan

1. **[Rule 2] Pre-operation record.** The lifecycle record adds `before` (frames, nonzero frames, last frame, the 32 slot +00 words, and the same two zero checks on the live state). The runner requires the named state with `lifecycle_precondition:<case>:<field>`. This is additive and changes none of the plan's fields.
2. **[Rule 1, own check] Reference words at end.** My first draft expected the rules' post-collect semantic words at tick 900,000. The guest republishes that record only after its redraw, about 146k ticks after the trigger, so the check now compares the words at the A tick and the cue record at end. This was fixed before the RED commit and is not a plan assertion.
3. **[Rule 2] Additive strictness:**
   - Every run.json must have exactly the expected top-level keys.
   - `consumer_failed` now names the child and its exit status.
   - The patched run must keep words, frame ids, video and work equal to the reference, and its onset must equal the reference onset.
   - The slot 0/1 check covers all 8 fork runs, matching the must-have's "every fork run".
   - Two overlap controls and two recognition controls were added.
4. **[Detail] Preempt placement.** The plan describes the triple as placed "after the `p` that ends player frame o+19". The script instead puts the first store at the first tick of sounding frame 20 with `w_at`, the Script's pool ops land automatically, and the runner asserts both KYONEX stores fall in that frame.
5. **[Detail] Scope of the scans.** The diagnostic runs come from `table_words()`, the whole table including the square/triangle boundary, which is a superset of the per-waveform runs. The src scan lowercases each file, so uppercase hex spellings are caught too.
6. **[Constraint] REQUIREMENTS.md not edited.** `requirements.mark-complete` was not run because REQUIREMENTS.md is out of bounds for this plan. AUD-09 and AUD-10 are recorded in this frontmatter only.

## Self-Check: PASSED

- Both modified files exist. Commits 499a8f2, c9e3a0c and 95646cb are ancestors of HEAD, and `git rev-list --count 6285c53..HEAD` was 3 before this docs commit.
- The wave gate passed 31 of 31. The protected-path guards exit 0: v1.2 fixture, runner and contract, src, include, REQUIREMENTS.md, check.py, the diagnostic and slot fixtures, and the slot player. The builder is unchanged at 63,003 bytes. There is no `__pycache__` under tests/ or scripts/.
