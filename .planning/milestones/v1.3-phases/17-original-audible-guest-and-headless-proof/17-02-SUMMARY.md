---
phase: 17-original-audible-guest-and-headless-proof
plan: 02
subsystem: audio-guest-fixture
status: complete
tags: [audio, admission, provenance, oracle, self-check, in-04, headless]
requires:
  - 17-01 fork, admission module, oracle, runner and CMake wiring
  - Phase 16 slot-case oracle (Script, simulate, cases) and AUD-15 record parser
provides:
  - AUDIO hunk SHA-256 pins (manifest audio_hunks) and the hunk register/mnemonic lint
  - 34 reject_audio_game_* admission controls (41 negative_admission_tests in total), pinned by the runner
  - game oracle self_check/--self-check with hand-worked literals, POLICY_ROWS and SOURCE_ROWS
  - tests/audio_oracle_self_check.py and the audio_oracle_self_check CTest (closes Phase 16 IN-04)
  - cue_script(game, slot, name) for 17-04
affects: [17-03, 17-04, 17-05]
tech-stack:
  added: []
  patterns: [fail-closed operand grammar lint, per-check in-memory admission controls, exact-list control pinning, child oracle self-check with exact PASS line, two-author render cross-check]
key-files:
  created:
    - tests/audio_oracle_self_check.py
  modified:
    - scripts/sh2_audio_game_admission.py
    - tests/fixtures/audio-four-cell-game/manifest.json
    - tests/fixtures/audio-four-cell-game/program.s
    - tests/fixtures/audio-four-cell-game/oracle.py
    - tests/original_audio_game_runner.py
    - CMakeLists.txt
decisions:
  - "The register lint has no positional exception: the boot copy loop now uses r4 (written by the original mov #0,r4 before any read) instead of r2"
  - "Code hunks refuse data directives, because a .word could encode an instruction the mnemonic lint never sees"
  - "The runner compares negative_admission_tests to REQUIRED_ADMISSION_CONTROLS as an exact list, so order and count are checked as well as the names"
  - "The v1.2 manifest bytes are pinned (cd922438...) beside program.s, so a drift in either is audio_game_baseline_drift"
metrics:
  duration: "about 10 min after context load"
  completed: 2026-11-25
actuals:
  tokens: 12100
  tasks: 2
  commits: 4
commits: 4
plan_head_before: ba302c79bfce3596b0c9de13be21952564601244
plan_head_after: fff4f298ca71eab48d4c30f506129c565b097fcc
---

# Phase 17 Plan 02: Hunk pins, admission controls and oracle self-check Summary

Every AUDIO hunk is now pinned by SHA-256 and linted. The lint admits only direct-load forms and the immediate/write_word macros, refuses any write to r2 or r8-r15, and lets the tables hunk hold data only. Each admission check has its own named exact-code rejection control, 41 in total, and the runner pins that list. The game oracle gains a TAP self-check built on hand-worked literals. The new audio_oracle_self_check CTest runs both oracle self-checks and class-checks 238 record citations. It also requires the game render of each cue to equal the slot oracle's simulate of the same register writes, which closes Phase 16 IN-04.

## Task commits

| Task | Name | Commit | Files |
|------|------|--------|-------|
| 1 (RED) | Runner requires one named admission control per check | acc78d3 | tests/original_audio_game_runner.py |
| 1 (GREEN) | Hunk pins, hunk lint, baseline drift pin, 34 game controls | ba1e4aa | scripts/sh2_audio_game_admission.py, audio-four-cell-game/{manifest.json,program.s} |
| 2 (RED) | audio_oracle_self_check runner and CTest | eb3edb3 | tests/audio_oracle_self_check.py, CMakeLists.txt |
| 2 (GREEN) | Game oracle self_check literals, POLICY_ROWS, SOURCE_ROWS | fff4f29 | tests/fixtures/audio-four-cell-game/oracle.py |

## TDD gate

- Task 1 RED: `ctest ... -R '^original_audio_game_contract$'` failed with `original audio game contract failed: admission_controls_mismatch`. That is the planned assertion: the evidence listed 10 names and the runner now requires 41. GREEN: the contract passed with `admission controls=41 (+1 runner control)`.
- Task 2 RED: `ctest ... -R '^audio_oracle_self_check$'` failed with `audio oracle self-check failed: oracle_self_check_failed:game`. That is the planned assertion: after linting both oracles, main runs the game self-check first, and with no `--self-check` option the game oracle's argparse exited 2. GREEN: the test passed with 5 controls.
- The RED output is CTest console text, a format the tdd-red-evidence classifier does not parse. The semantic assessment above is the record.

## Measurements

- Builder: 63,003 bytes, byte-identical to the end of 17-01 (limit 63,088). Admission module: 25,909 bytes (builder_sources bound 65,536). Game oracle: 25,021 bytes (lint limit 64 KiB). audio_oracle_self_check.py: 10,696 bytes.
- Fork image after the r4 change: 9,024 bytes (unchanged), program.bin `0fad450b...05fa42`, program.elf `c17b777a...fef98e5`, program.s `bc2620de...26d8ad0e`. The cue tables (`3ca8b901...`) and strip digest are unchanged. These pins supersede 17-01's `96def635`/`e9b0f057`.
- Hunk pins (body lines): boot `45bea235` (50), hook-replay `129e1d43` (2), hook-collect `4f264029` (2), cues `267b7a8c` (35), tables `2b28a18d` (49).
- Admission self-test: 41 controls, made up of 4 builder, 34 `reject_audio_game_*` and 3 tool-identity. A direct fixture build with `--verify --self-test` takes 0.14 s real.
- original_audio_game_contract: 0.25 s. Onsets 2:4, 7:4, 10:0, 13:5, 15:2, all 16 windows and all 17 checkpoints are unchanged by the r4 change.
- audio_oracle_self_check: 0.38 s. It covers 36 distinct record rows over 238 citations. The cue key-on frames are collect 0, win 1 and replay 0, giving 104/201/72 simulated frames, the same as the 17-RESEARCH op and frame counts. Its 5 controls are game_literal, slot_literal, record_class, record_missing and cue_packing.
- Wave gate: `ctest -N` listed 31 tests, including both new names and none of installed_*, original_game_contract or appkit_*. All 31 passed in 9.36 s (Debug).

## Deviations from Plan

1. **[Rule 1] The boot hunk wrote r2.** The 17-01 copy loop used `immediate r2,audio_cue_tables` and `add #2,r2`, so the plan's register lint refused the real fork (`audio_game_hunk_register:boot:38`, observed against the committed source). I did not weaken the lint with a boot exception. Instead the loop now uses r4, which the original `mov #0,r4` overwrites four lines after the hunk, before any read. program.s and the manifest pins changed, though program.s is not in the plan's file list. The image size, vectors, checkpoints and onsets are unchanged, and the contract confirms it.
2. **[Control design] The cross-check control.** The plan says to change "one collect table formula constant", but a constant in `cue_samples` alone changes the render and the uploaded table words identically. A render-vs-simulate cross-check cannot see that change; the self-check literals and the runner's GENERATED-block and table-digest checks catch it instead. The control therefore changes the PCM16 packing constant (`value & 0xFFFF` to `0x7FFF`). The uploaded words then no longer decode to the rendered samples, and the exact result is `cue_cross_check_mismatch:collect`. A fifth control, a slot self-check literal, also exercises `oracle_self_check_failed:slot`.
3. **[Rule 2] Controls for every admission check.** The must-have requires a control for every admission check, so beyond the behavior list there are controls for manifest identity, a non-object section, source and linker digests, tool provenance, recipe, memory contract, cue-table record and oracle record. The lint has extra variants: a data word in a code hunk, an instruction in the tables hunk, a comment-wrapped instruction, and register writes through the macro and load forms. There is also a trailing-text malformed marker. The refusal code `audio_game_baseline_identity` was renamed to the plan's `audio_game_baseline_drift`, and it now covers the v1.2 manifest bytes too.
4. **[Refactor] Hunk parsing.** 17-01's `strip_hunks` and `strip_and_check` were replaced by `parse_hunks`, which also returns numbered bodies. The strip control now runs through `validate_audio_manifest` with the mutated program digest. The marker grammar and its codes are unchanged.
5. **[Literals]** Every literal in the plan's behavior block agreed with the oracle, so no literal needed a decision. The added literals (for example win[8] = (-3000, -6001) and replay[63] = (-16000, -8000)) were worked out by hand from the formulas.

## Self-Check: PASSED

- Files: tests/audio_oracle_self_check.py exists, and all six modified files are present.
- Commits acc78d3, ba1e4aa, eb3edb3 and fff4f29 are ancestors of HEAD. `git rev-list --count ba302c7..HEAD` was 4 before this docs commit.
- Guards: `git diff --quiet 6a970eb` exits 0 for the v1.2 fixture, src/, include/, .planning/REQUIREMENTS.md, scripts/check.py, the slot runner and the slot fixture. The builder is unchanged since 17-01. There is no `__pycache__` under scripts/ or tests/, and check.py does not name audio_oracle_self_check.
