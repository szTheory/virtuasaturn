---
phase: 17-original-audible-guest-and-headless-proof
plan: 06
subsystem: audio-qualification
status: complete
tags: [audio, gap-closure, stale-state, tap, mutation-controls, docs, headless]
requires:
  - phase: 17-05
    provides: docs/original-audio-game.md, qualification Phase 17 delta, runner docstrings, 17-VALIDATION.md rows 17-06-01/02 (pending)
provides:
  - audio_fault_contract TAP case 14 slot_state_cleared with 32 in-file skip-clear controls (CTest name unchanged)
  - corrected stale_state cover and register-replay wording in docs/original-audio-game.md, docs/qualification.md (Phase 17 delta only) and the runner docstrings
  - AUD-10 gap-closure row in the docs/audio-profile.md executable preservation map
affects: [phase-17-verification, phase-18]
tech-stack:
  added: []
  patterns: [skip-clear controls (restore one field from a pre-operation heap snapshot; the predicate must name that field), scratch-copy source mutation gate in mktemp -d]
key-files:
  created: []
  modified:
    - tests/audio_fault_contract.c
    - docs/original-audio-game.md
    - docs/qualification.md
    - docs/audio-profile.md
    - tests/original_audio_game_runner.py
    - .planning/phases/17-original-audible-guest-and-headless-proof/17-VALIDATION.md
key-decisions:
  - "17-06: slot_state_cleared is the designed AUD-10 cover for slot-internal state after reset and load; stale_state covers the init gate, sound RAM, guest-view registers and FIFO only"
  - "17-06: the host-scripted register replay is described as a generated SH-2 store program (a different guest program, not a second hand-written game); the control name is kept"
  - "17-06: 17-05-SUMMARY readings 5 and 7 are historical and superseded by this plan"
requirements-completed: [AUD-10, AUD-09]
coverage:
  - id: D1
    description: "audio_fault_contract slot_state_cleared: ENDED and PLAYING pre-states cleared by vs_instance_reset and vs_instance_load_direct, 32 skip-clear controls rejected, two scratch vs_scsp_reset mutations caught"
    requirement: "AUD-10"
    verification:
      - kind: unit
        ref: "tests/audio_fault_contract.c#slot_state_cleared (ctest -R '^audio_fault_contract$', headless and sanitizer)"
        status: pass
      - kind: other
        ref: "Task 1 <verify> scratch mutation chain (none/ended/all in mktemp -d)"
        status: pass
    human_judgment: false
  - id: D2
    description: "Docs and runner docstrings state what stale_state and the register replay observe and cite slot_state_cleared"
    requirement: "AUD-09"
    verification:
      - kind: other
        ref: "Task 2 python regex gate (bad=0, good=[True, True, True]), qualification prefix guard, runner AST docstring-only guard"
        status: pass
      - kind: integration
        ref: "ctest -R '^(original_audio_game_contract|audio_oracle_self_check|audio_profile_contract|audio_fault_contract)$'"
        status: pass
    human_judgment: false
duration: "about 7 min (16:29:20Z to 16:36Z)"
completed: 2026-11-25
actuals:
  tokens: 4000
  tasks: 2
  commits: 2
commits: 2
plan_head_before: f37b29b3610325c55f00dd0339eb73c9c0afb46f
plan_head_after: bb27168bd2950bb1741ae1bd82850a607f81d33a
---

# Phase 17 Plan 06: Slot-state gap closure Summary

**`audio_fault_contract` gains TAP case 14, `slot_state_cleared`. It makes reset and load clear an ENDED slot 6 and a PLAYING slot 17, together with the init gate, MVOL, FIFO count, carry and produced counter. It has 32 skip-clear controls, and two scratch `vs_scsp_reset` mutations make it fail. The docs no longer say that `stale_state` covers ENDED slots or that the replay runs with no SH-2 guest image.**

This closes the single gap in 17-VERIFICATION.md. No engine code, vector or CTest name changed.

## Task commits

| Task | Name | Commit | Files |
|------|------|--------|-------|
| 1 | slot_state_cleared with skip-clear controls | aa84675 | tests/audio_fault_contract.c |
| 2 | Correct the stale-state cover and the replay wording; preservation-map row; gates; VALIDATION rows | bb27168 | docs/original-audio-game.md, docs/qualification.md, docs/audio-profile.md, tests/original_audio_game_runner.py, 17-VALIDATION.md |

## Gate evidence

| Gate | Result |
|---|---|
| Task 1 build and ctest | The build was clean under the target's warning flags. `-N` listed 1 test, `audio_fault_contract`, which passed in 0.04 s. Output: `1..14`, 0 `not ok`, `ok 14 - slot_state_cleared` and `# slot_state_cleared: 4 cells, 32 skip-clear controls rejected`. The first grep printed 2. |
| Scratch mutation gate (the plan's chain, run verbatim) | Exit codes: `none exit=0`, `ended exit=1`, `all exit=1`. The greps then printed 1, 1, 1, 2, 2, and the closing `git diff --quiet -- src include CMakeLists.txt scripts/check.py` exited 0. These equal the plan's validated values. |
| Mutation lines (ended) | `slot_state_cleared ended reset slot` and `slot_state_cleared ended load slot`, with `# slot_state_cleared: 4 cells, 16 skip-clear controls rejected`. Mutation row 6 also failed, as the verifier found. Both playing cells pass: the playing program's KYONEX keys off slot 6, because its register word is cleared. This is the same reason the game-level lifecycle cases cannot see a surviving ENDED slot. |
| Mutation lines (all) | All four cells fail with `slot`, and 0 controls are rejected. Cases 1, 2, 4-6 and 10-12 also fail. |
| Task 1 acceptance | Name greps 5 and 1. `1..14` count 1. `not ok` count 0. The `fc_mutations[6]` index count is 0: rows are selected by their `check` field. The protected diff against 01771b4 exits 0. |
| Sanitizer (`build/audio-headless-san`, stale binary deleted) | Exit 0 with 0 `ERROR: AddressSanitizer` / `runtime error:` lines. Real time 0.14 s in Task 1 and 0.15 s at the phase gate, against a 0.13 s baseline and a 1.0 s bound. The sanitizer ctest passed in 0.16 s. |
| Task 2 regex gate | `bad=0 good=[True, True, True]`, down from bad=7 at HEAD. The qualification text before the Phase 17 heading equals 01771b4 (exit 0). `host-scripted register replay` count 1, `clear_execution_state` count 1, and audio-profile `slot_state_cleared` count 1. |
| Runner guards | The argparse line is unchanged (exit 0). The AST with docstrings blanked equals 01771b4 (`True`, exit 0). No edited line is over 120 characters. There is no `__pycache__` under scripts/ or tests/. |
| Task 2 ctest | The four affected tests passed: audio_profile_contract 0.57 s, audio_fault_contract 0.04 s, original_audio_game_contract 1.15 s and audio_oracle_self_check 0.31 s. |
| Phase gate 1, headless | `-N` listed 31 tests, with no `installed_*`, `original_game_contract` or `appkit_*` name. 31/31 passed in 11.66 s wall at load average about 11, with 0 `***Failed` lines. |
| Phase gate 2, registry sync | Printed `[]` and exited 0. |
| Phase gate 3, sanitizer (fault contract only) | See the sanitizer row. The full sanitizer stage was not rerun, because no guest run was added. |
| Phase gate 4, protected paths | `git diff --quiet 01771b4 -- src include CMakeLists.txt scripts/check.py tests/fixtures .planning/REQUIREMENTS.md` exits 0. |
| VALIDATION | `17-06-0[12] .*✅ green` count 2, and the 17-06 sign-off is ticked. `status: validated`, `nyquist_compliant: true` and `wave_0_complete: true` are kept. |

Not run: the canonical `./scripts/check.sh` and `scripts/check.py`, and the installed_* and AppKit tests. This follows the AGENTS.md headless boundary; Phase 18 owns them.

**TDD note.** The engine already clears this state, as the verifier's direct probe showed, so the new case passes on the real core. Its failing side is shown by the scratch mutations, where `ended` and `all` both give `not ok 14` and name the cells. The plan type is `execute` and `tdd_mode` is false, so the RED/GREEN gate rules do not apply. The task has one `test(17-06)` commit.

## Superseded and follow-up

- **Superseded.** Requirement readings 5 and 7 in 17-05-SUMMARY.md are historical text, superseded by this plan. Reading 5 cited stale_state as the ENDED-slot cover. Reading 7 said the replay runs no SH-2 guest image. The current readings are in docs/qualification.md's Phase 17 delta.
- **Follow-up, not edited.** In tests/audio_access_contract.c, the comment above `check_stale_state` reads "Reset and reload both clear sound RAM, registers, slot state and the FIFO". That overstates its slot-state coverage: the case holds a PLAYING slot and does not observe slot-internal state. The file is outside this plan's file list.
- **Out of scope, unchanged.** tests/original_audio_game_runner.py has three lines over 120 characters (lines 580, 716 and 1049 now). All three were present at 01771b4.

## Deviations from Plan

1. **[Rule 1, planning baseline] The `nyquist_compliant: true` count is 2, not 1.** The plan gives the baseline as HEAD=1. The count was already 2 at 01771b4 and f37b29b, because sign-off line 82 quotes the same string. This plan did not touch either line. The anchored `^nyquist_compliant: true` count is 1, so the sign-off is intact. No assertion was weakened.
2. **[Rule 2, accuracy] Replay limit wording.** The plan suggested "only the stores and an idle loop". The compiled script also contains tick-count wait loops (`n` ops) and pool branches (tests/audio_slot_player.c header comment). The doc therefore says "only the stores, tick-count waits and a final idle loop".
3. **[Stricter than planned] Control predicate.** The plan required each skip-clear copy to be rejected. Each copy must also be rejected with the restored field's name: `slot` for the two slot controls, then `slot_reg`, `initialized`, `mvol`, `count`, `carry` and `produced`.
4. **[Scope, inside the delta] Qualification intro.** The Phase 17 delta's first sentence now also says "and by one gap-closure case in a Phase 16 CTest", so the new bullet does not contradict "two CTests". Nothing before the heading changed.

**Total deviations:** 4. One is a plan baseline correction, one is a wording accuracy fix, one makes a check stricter, and one is an in-scope sentence. **Impact:** none on scope. Nothing was weakened.

## Known Stubs

None.

## Next Phase Readiness

The 17-VERIFICATION.md gap is closed, and Phase 17 is ready for re-verification. Phase 18 still inherits the canonical-sanitizer deadline risk recorded in 17-05-SUMMARY.md, about 61 s projected against 58 s. This plan adds about 16.5k ticks, or 0.01-0.02 s in the sanitizer binary.

## Self-Check: PASSED

- All six modified files exist. Commits aa84675 and bb27168 are ancestors of HEAD, and `git rev-list --count f37b29b..HEAD` is 2 before this docs commit.
- The Task 1 and Task 2 acceptance criteria and phase gates 1-4 were run after the last code commit, with the results shown above.
