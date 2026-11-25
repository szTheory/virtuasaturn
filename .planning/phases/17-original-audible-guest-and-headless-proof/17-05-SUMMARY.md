---
phase: 17-original-audible-guest-and-headless-proof
plan: 05
subsystem: audio-qualification
status: complete
tags: [audio, docs, check-py, required-set, phase-gates, sanitizer, headless]
requires:
  - 17-01..17-04 fork, admission, oracle, consumer, runner, audio_oracle_self_check and their CTests
provides:
  - docs/original-audio-game.md (Phase 17 game-audio contract, consumer and digest contract, claim limits, Phase 18 deferrals)
  - cue_onset_bound, wav_header_rate and cue_retrigger_keyoff record rows; two owner rows in the preservation map
  - additive Phase 17 deltas in docs/qualification.md, docs/api-contract.md and docs/original-graphics-game.md
  - scripts/check.py REQUIRED with original_audio_game_contract and audio_oracle_self_check (37 on Darwin), plus identities for the three new scripts
  - measured Phase 17 stage costs and the D-11 consolidation record for Phase 18
affects: [phase-18]
tech-stack:
  added: []
  patterns: [D-11 measured consolidation (lever, one rerun, both runs recorded), additive per-phase qualification delta]
key-files:
  created:
    - docs/original-audio-game.md
  modified:
    - docs/audio-profile.md
    - docs/qualification.md
    - docs/api-contract.md
    - docs/original-graphics-game.md
    - scripts/check.py
    - tests/original_audio_game_runner.py
    - .planning/phases/17-original-audible-guest-and-headless-proof/17-VALIDATION.md
key-decisions:
  - "D-11 applied: the first sanitizer ctest stage measured 50.12 s (> 45 s) at load average about 12; the runner dropped reload_ended@880000 and the one permitted rerun measured 41.63 s. The shared lifecycle reference and the patched-table run on the lifecycle schedule were already in place from 17-04."
  - "Phase 18 risk (inference): the canonical sanitizer wall projects to about 61 s against the 58 s deadline (Phase 14 50.37 s, plus about 4.7 s for Phases 15-16, plus about 5.9 s for Phase 17)"
requirements-completed: [AUD-09, AUD-10, AUD-11]
duration: "about 10 min from the recorded start (15:25:29Z, after context load)"
completed: 2026-11-25
actuals:
  tokens: 7800
  tasks: 2
  commits: 2
commits: 2
plan_head_before: a87a1d69791fa1948e7efcf55a8669d15ebb95eb
plan_head_after: c927a25274c2c95b2341866d5108a3e332db3bb9
---

# Phase 17 Plan 05: Docs, check.py wiring and phase gates Summary

The Phase 17 contract is now documented in `docs/original-audio-game.md`. It covers the fork, the hunks, the cues and triggers, the schedule, the onset-relative vectors, the consumer and digest contract (the WAV header rate is a playback convention), the four controls, the lifecycle and recognition limits, and the Phase 18 deferrals. Three model-policy and inference rows join the audio record, and the record still validates.

`scripts/check.py` REQUIRED now names both Phase 17 CTests, and its identity list names the three new scripts. All phase gates are green, and no bound was raised:

- headless 31/31;
- registry sync `[]`;
- sanitizer 31/31, after one D-11 consolidation and its rerun;
- protected paths unchanged since 6a970eb.

## Task commits

| Task | Name | Commit | Files |
|------|------|--------|-------|
| 1 | Phase 17 docs and check.py REQUIRED/identity wiring | b4553b0 | docs/original-audio-game.md, docs/audio-profile.md, docs/qualification.md, docs/api-contract.md, docs/original-graphics-game.md, scripts/check.py |
| 2 | Phase gates, D-11 lifecycle consolidation, VALIDATION sign-off | c927a25 | tests/original_audio_game_runner.py, docs/original-audio-game.md, 17-VALIDATION.md |

## Gate evidence

| Gate | Command | Result |
|---|---|---|
| (a) headless `-N` | `ctest --test-dir build/audio-headless -N --fixture-exclude-any '.*' -E '^(installed_.*\|original_game_contract\|appkit_.*)$'` | 31 tests. Both new names are listed, and no `installed_*`, `original_game_contract` or `appkit_*` name appears. |
| (a) headless run | same selection, `--output-on-failure --no-tests=error` | 31/31 passed: 14.04 s with four lifecycle cases (load average about 12), then 9.69 s on the final code. There were 0 `***Failed` lines. |
| (b) registry sync | `python3 -I -B -c ... names^want` | `[]`, exit 0. REQUIRED has 37 names on Darwin. |
| (c) sanitizer | `build/audio-headless-san`, `VS_ENABLE_SANITIZERS=ON`, `VS_ENABLE_APPKIT=OFF`, Debug | Run 1 passed 31/31 in 50.12 s, over the threshold. The D-11 lever was applied, and run 2 passed 31/31 in 41.63 s. Neither run had a `***Failed`, `ERROR: AddressSanitizer` or `runtime error:` line. |
| (e) protected paths | `git diff --quiet 6a970eb -- .planning/REQUIREMENTS.md src include tests/fixtures/original-four-cell-graphics tests/original_graphics_game_runner.py tests/original_graphics_game_contract.c tests/fixtures/audio-diagnostic tests/fixtures/audio-slot-cases` | exit 0. The builder is still 63,003 bytes, and there is no `__pycache__` under scripts/ or tests/. |
| Task 1 verify | REQUIRED subset, grep chain, `ctest -R '^(audio_profile_contract\|audio_oracle_self_check)$'` | Both tests passed (0.49 s and 0.30 s). The record parses 68 rows, and the 3 new rows carry `project record`. |

The canonical native `./scripts/check.sh` and `scripts/check.py`, and the installed_* and AppKit checks, were not run (AGENTS.md headless boundary). Phase 18 owns them under the 58 s deadline.

## Stage costs (`/usr/bin/time -p`, wall seconds)

| Stage | Sanitizer `build/audio-headless-san` |
|---|---:|
| Configure | 0.52 |
| Build (Phase 17 targets new to this tree; all fixtures regenerated) | 3.24 |
| `-N` listing | 0.03 |
| ctest run 1 (four lifecycle cases; load average 12.2 to 12.0) | **50.12** (over 45) |
| ctest run 2 (three lifecycle cases; load average 10.5 to 9.2) | **41.63** (at most 45) |

**Estimate of record:** about +5.2 s for the four planned lifecycle cases (about 29.8M ticks, stage about 39.6 s of 45 s). The measured figures are:

- **Run 1:** the two new tests cost 7.51 s (original_audio_game_contract 7.13, audio_oracle_self_check 0.38), at 29,886,688 consumer ticks plus 240,640 player ticks.
- **Run 2:** they cost 5.89 s (5.59 and 0.30), at 28,106,688 consumer ticks.

**Host load:** most of the 8.5 s difference between the runs is host load, not the lever. The 29 unchanged tests summed to 42.62 s in run 1 and 35.77 s in run 2, against 34.42 s in 16-07. For example, original_graphics_game_contract took 11.02, then 10.22; headless_tracer_record 5.27, then 3.73; audio_slot_contract 5.08, then 4.29. A VM process was using about 7.6 of the 18 cores during both runs. Run 2's margin to 45 s is 3.37 s.

**Native per-test times:**

| Test | Four cases, in suite, load 12 | Alone | Final code, in suite |
|---|---:|---:|---:|
| original_audio_game_contract | 1.88 s | 1.90 s (four cases); 1.24 s (three cases) | 1.09 s |
| audio_oracle_self_check | 0.43 s | 0.50 s | 0.29 s |

The native headless total was 14.04 s, then 9.69 s.

**D-11 levers:**

- **Applied in 17-05:** drop `reload_ended@880000`, which saves 1.78M ticks and one consumer child.
- **Already in effect from 17-04:**
  - All lifecycle cases and the patched-table run share one lifecycle reference.
  - The patched-table run uses the 900k-tick lifecycle schedule against that reference, not the 5.24M main schedule.

**Phase 18 risk (inference):** the canonical sanitizer wall was 50.37 s in Phase 14. Phase 15-16 tests add about 4.7 s (16-07), and Phase 17 adds about 5.9 s. That projects to about 61 s against the 58 s deadline, before host-load variance of about ±8 s on the ctest stage. Phase 18 should measure this first. The levers, none of them applied or measured here, are:

1. Run the canonical ctest with `-j`, after checking that each test writes its own evidence paths.
2. Build sanitizer tests at -O1. Research measured a 5.24M-tick audio run at 0.20 s at -O1 against 0.84 s at -O0.
3. Shorten the irregular-partition run to a checkpoint prefix.
4. Share the v1.2 runs between original_graphics_game_contract and original_audio_game_contract.

## Deviations from Plan

1. **[D-11 rule, planned contingency] Runner consolidation.**
   - **What happened:** the first sanitizer ctest stage measured 50.12 s, so the gate failed under the D-11 rule.
   - **Fix:** the per-test times were recorded, and `reload_ended` was dropped from `LIFECYCLE_CASES`. Of the plan's three levers, this was the only one not yet in effect.
   - **Rerun:** the one permitted rerun passed at 41.63 s.
   - **Doc updates:** docs/original-audio-game.md now lists three cases, records the dropped case and its reason, and gives 49 slot 0/1 checkpoints over 7 fork runs. Native, the contract passes with consumer children=10.
   - **Commit:** c927a25.
   - **Reversal:** if the owner reads run 1 as host noise, `reload_ended` can be restored by reverting the `LIFECYCLE_CASES` hunk. Reload shares `clear_execution_state` with reset, so the remaining `reload_during` case still covers the load entry point.
2. **[Orchestrator instruction] Additive pointers outside the plan's file list.** `docs/api-contract.md` gains a short Phase 17 section: no public API change, and the consumer contract is documented once, in original-audio-game.md. `docs/original-graphics-game.md` gains a two-line link to the audible fork. No existing line was edited in either file.
3. **[Constraint] REQUIREMENTS.md not edited.** `requirements.mark-complete` is not run. AUD-09, AUD-10 and AUD-11 are recorded in this frontmatter only, as in 17-03 and 17-04.

## For verification

The owner and verifier must accept these requirement readings. REQUIREMENTS.md and the ROADMAP success criteria are not edited.

1. Literal vectors are onset-relative: each cue window must be zeros, then exactly the oracle's literal frames from the first nonzero frame, then zeros; the onset is bounded (16 frames) and pinned as a labeled observation (observed onsets 4, 4, 0, 5, 2 at steps 2, 7, 10, 13, 15), not predicted by an oracle timing model.
2. The WAV header rate 44100 is a playback convention (ICMT chunk, digest JSON, docs), not hardware or tick timing; the cadence is the synthetic 512 ticks per frame.
3. fifo_full means a consumer that stops draining is refused by advance preflight at call 33 (131,072 ticks consumed, 256 pending, nothing consumed by the refused call) and reports it; it is a consumer-detection control, not a core overflow.
4. No in-guest preempt pair exists (research C1: the guest does not poll input for about 146k ticks after a trigger); the in-guest case is retrigger-after-ENDED at slot 8 (steps 2 and 7), and preemption is shown by a scripted control on the same register sets.
5. Lifecycle cases cannot detect a surviving ENDED slot because the guest's key-off KYONEX clears it; Phase 16 stale_state covers that state. The caveat covers slot-internal state only (play position, ended flag, latched KYONB): surviving sound RAM or register bytes are caught by sound_ram_zero and registers_zero. The reload case is not independent of reset: vs_instance_load_direct calls the same clear_execution_state helper as vs_instance_reset. After the D-11 consolidation, the lifecycle cases are reset_during, reset_ended and reload_during.
6. Semantic comparison with v1.2 uses words 0-6; word 7 (sample counter) differs by the 2,389 boot ticks (observations.boot_ticks is recorded-only, not checked).
7. The src scan is a lint, not proof; no-recognition rests on the patched-table run (guest image with replaced table bytes) and the host-scripted register replay through audio_slot_player --script (engine independence with no SH-2 guest image; it is not a second guest).
8. "Headless runner/consumer" is a test-only public-API consumer plus the Python runner; src/headless.c is not extended (Phase 18 scope).
9. The silent-guest control is the unmodified v1.2 image on profile 5 (counted zeros), which also proves preservation.
10. The schedule has 16 steps and 17 checkpoints (corrections), not about 20.

## Next Phase Readiness

Phase 17 is complete, and AUD-09, AUD-10 and AUD-11 each have a named owner in REQUIRED. Phase 18 inherits three things:

- the consumer contract in docs/original-audio-game.md;
- the stage costs above;
- the canonical-sanitizer deadline risk, about 61 s projected against 58 s.

## Self-Check: PASSED

- docs/original-audio-game.md exists. Commits b4553b0 and c927a25 are ancestors of HEAD, and `git rev-list --count a87a1d6..HEAD` is 2 before this docs commit.
- All Task 1 and Task 2 acceptance criteria were re-run after the last commit:
  - check.py greps 1/1/1/1, and `58-` is unchanged at 1;
  - the qualification delta 1, with additions-only 0;
  - `cue_onset_bound` 2, `playback convention` 3, `host-scripted register replay` 1, `clear_execution_state` 1;
  - `wave_0_complete: true` 1, `__pycache__` 0, and the protected diff exits 0.
