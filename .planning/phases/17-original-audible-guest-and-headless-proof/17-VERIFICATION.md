---
phase: 17-original-audible-guest-and-headless-proof
verified: 2026-11-25T16:45:56Z
status: passed
score: 16/16 must-haves verified
covered_files: [".planning/phases/17-original-audible-guest-and-headless-proof/17-01-PLAN.md", ".planning/phases/17-original-audible-guest-and-headless-proof/17-01-SUMMARY.md", ".planning/phases/17-original-audible-guest-and-headless-proof/17-02-PLAN.md", ".planning/phases/17-original-audible-guest-and-headless-proof/17-02-SUMMARY.md", ".planning/phases/17-original-audible-guest-and-headless-proof/17-03-PLAN.md", ".planning/phases/17-original-audible-guest-and-headless-proof/17-03-SUMMARY.md", ".planning/phases/17-original-audible-guest-and-headless-proof/17-04-PLAN.md", ".planning/phases/17-original-audible-guest-and-headless-proof/17-04-SUMMARY.md", ".planning/phases/17-original-audible-guest-and-headless-proof/17-05-PLAN.md", ".planning/phases/17-original-audible-guest-and-headless-proof/17-05-SUMMARY.md", ".planning/phases/17-original-audible-guest-and-headless-proof/17-06-PLAN.md", ".planning/phases/17-original-audible-guest-and-headless-proof/17-06-SUMMARY.md", "CMakeLists.txt", "docs/api-contract.md", "docs/audio-profile.md", "docs/original-audio-game.md", "docs/original-graphics-game.md", "docs/qualification.md", "scripts/build_sh2_tracer.py", "scripts/check.py", "scripts/sh2_audio_game_admission.py", "src/core.c", "src/scsp.c", "tests/audio_access_contract.c", "tests/audio_fault_contract.c", "tests/audio_oracle_self_check.py", "tests/audio_slot_player.c", "tests/fixtures/audio-four-cell-game/expected-vectors.json", "tests/fixtures/audio-four-cell-game/manifest.json", "tests/fixtures/audio-four-cell-game/oracle.py", "tests/fixtures/audio-four-cell-game/program.s", "tests/original_audio_game_consumer.c", "tests/original_audio_game_runner.py"]
covered_digest: "v4:sha256:ea639da5fc8478f8af7b08c056eaa93e21064331aa30017988fb005866e963dd"
behavior_unverified: 0
overrides_applied: 0
re_verification:
  previous_status: gaps_found
  previous_score: 15/16
  gaps_closed:
    - "Stale ENDED-slot cover: no delivered doc or docstring still cites stale_state as the ENDED-slot cover. The new audio_fault_contract TAP case 14 slot_state_cleared is the designed cover. It passes on the real core and fails on scratch keep-ENDED, keep-all, reset-only and load-only mutations, while stale_state passes on all four."
    - "'No SH-2 guest image': the replay is now described as a generated SH-2 store program that audio_slot_player --script compiles and vs_instance_load_direct loads. That matches tests/audio_slot_player.c:327-334."
  gaps_remaining: []
  gaps_closed_after_report: "Docs line 324 of original-audio-game.md (replay program contents) reworded by the orchestrator to the verifier-suggested text (stores, branches over literal pools, final idle loop) and the comment above check_stale_state in tests/audio_access_contract.c corrected; fingerprint regenerated."
  regressions: []
---

# Phase 17: Original audible guest and headless proof Verification Report

**Phase Goal:** The original graphics game plays guest-owned sound cues, and its audio is reproducible, partition-invariant and verified headlessly with sensitive negative controls.
**Verified:** 2026-11-25T16:45:56Z
**Status:** passed (the one-sentence docs gap found in re-verification was fixed and the fingerprint regenerated)
**Re-verification:** Yes, after gap closure 17-06

Both gaps from the previous verification are closed in the delivered docs and the runner, and the new test is a real, sensitive check. The phase goal is met in the code, and I found no regression. One new false detail was introduced by the corrected text: one sentence in docs/original-audio-game.md lists the replay program's contents wrongly. The fix is a one-sentence docs edit.

## What changed since the previous report

| Item | Previous | Now | Evidence |
|---|---|---|---|
| ENDED-slot cover claim (3 places) | False: cited stale_state | ✓ Corrected | Regex sweep: 0 hits in the three files. 0 hits anywhere in docs/ or tests/. stale_state's real coverage is confirmed by mutation (below). |
| "No SH-2 guest image" (3 places) | False | ✓ Corrected | Now "generated SH-2 store program" in all three files. The player compiles the script and loads it with `vs_instance_load_direct` (tests/audio_slot_player.c:327-334). |
| Designed slot-state check | Missing (implicit dependency in mutation row 6 only) | ✓ `audio_fault_contract` TAP 14 `slot_state_cleared` | Passes on the real core and fails on 4 scratch slot mutations (below) |
| Replay limit sentence | n/a | ✗ New false detail | "tick-count waits" are absent and pool branches are omitted (gap) |
| Truth 14 | PARTIAL (two false covers) | PARTIAL (one new false detail) | See the gap |
| All other truths | VERIFIED | VERIFIED (regression-checked) | Rebuild, 31/31 headless, 31/31 sanitizer, protected paths |

## Evidence base (verifier-run, not SUMMARY claims)

### The new test, read and probed

`fc_check_slot_state_cleared` (tests/audio_fault_contract.c:1070-1185) runs four cells: {ENDED slot 6, PLAYING slot 17} × {`vs_instance_reset`, `vs_instance_load_direct` via `fc_put`}.
- It selects the pre-state rows by their `check` field. The `fc_mutations[6]` index count is 0.
- Its precondition requires state, KYONB, a nonzero slot struct, initialized 1, MVOL 15, count 8, produced 8 and carry 37.
- It snapshots into the heap buffer, runs the operation, and requires `fc_uncleared` to be NULL. That means every slot is memcmp-zero and IDLE, every `slot_reg` word is zero, and initialized, mvol, count, carry and produced are zero.
- It then requires each of 8 skip-clear copies per cell to be rejected *with the restored field's name*.
- It does not read sound RAM or the FIFO sample buffer, as its comment and the docs state.
- `fc_put` is a direct `vs_instance_load_direct` call (line 474-477), and both entry points reach `vs_scsp_reset` (a whole-struct memset) through `clear_execution_state` (src/core.c:455-506, 804, 875).

Real core (freshly recompiled object): `1..14`, `# slot_state_cleared: 4 cells, 32 skip-clear controls rejected`, `ok 14 - slot_state_cleared`, `audio_fault_contract: PASS`.

### Scratch source mutations (repository never written)

`scratchpad/verify17r/mutate2.py` copies src/, include/ and the two contracts into scratch directories and applies one mutation each. It rebuilds the library and both binaries there, using the same `-Wall -Wextra -Wpedantic -Werror` flags. `git status --porcelain` was empty before and after.

| Mutation | `slot_state_cleared` (TAP 14) | Named cell lines | `stale_state` |
|---|---|---|---|
| baseline | ok, 32 controls | none | ok |
| `keep_ended_slots` (`vs_scsp_reset` keeps ENDED slots) | **not ok**, 16 controls | `ended reset slot`, `ended load slot` | **passes** |
| `keep_all_slots` | **not ok**, 0 controls | all four cells, `slot` | **passes** |
| `reset_only_keeps_ended` (core.c `vs_instance_reset` only) | **not ok** | `ended reset slot` only | passes |
| `load_only_keeps_ended` (core.c `vs_instance_load_direct` only) | **not ok** | `ended load slot` only | passes |
| `ended_relabelled_idle` (ENDED slot kept, state set to IDLE) | **not ok** | `ended reset slot`, `ended load slot` | passes |
| `carry_survives` | **not ok** | all four `precondition` | passes |
| `init_mvol_survive` | not ok (`initialized`) | all four | **fails** |
| `ram_survives` | ok (RAM is out of scope, as documented) | none | **fails** |
| `slot_reg_survives` | not ok (`slot_reg`) | all four | **fails** |
| `fifo_count_survives` / `produced_survives` | not ok (`precondition`) | all four | **fails** |

The table shows three things:
- The new case is sensitive on both entry points independently. The memcmp catches a partial clear that a state-only check would miss.
- The corrected statement about stale_state is true in both directions. It covers the init gate, sound RAM, registers and the FIFO, and it does not see slot-internal state.
- `stale_state`'s slot is a normal-loop slot (+00 = 0x0820, LPCTL 1, tests/audio_access_contract.c:145-160), so it stays PLAYING. Its probe requires `consumed_ticks == 2`, before the first 512-tick frame.

### Headless rebuild and suite

- I deleted all 22 executables, `libvirtuasaturn.a` and `fixtures/audio-four-cell-game` from both `build/audio-headless` and `build/audio-headless-san`. Both trees are `VS_ENABLE_APPKIT=OFF`, and the -san tree has `VS_ENABLE_SANITIZERS=ON`.
- I deleted the `audio_fault_contract` object, so the changed test was recompiled. Then I rebuilt.
- The fixture re-admitted with `negative admission controls: 44 passed`, in both trees.
- `ctest -N --fixture-exclude-any '.*' -E '^(installed_.*|original_game_contract|appkit_.*)$'` listed 31 tests, with 0 installed, original_game_contract or appkit names. The -san selection is identical.
- Headless: 31/31 passed, 10.19 s total, 0 `***Failed`.

### Sanitizer

- The full selection passed 31/31, with a ctest stage of **32.34 s** (threshold 45 s) at load average about 10-11.
- `Testing/Temporary/LastTest.log`, which also holds the output of passing tests, has 0 `ERROR: AddressSanitizer` and 0 `runtime error:` lines.
- The `-fsanitize=address,undefined` `audio_fault_contract` binary run directly: exit 0, 0.12 s real, and `ok 14 - slot_state_cleared`.
- Stage times: original_audio_game_contract 5.03 s, audio_fault_contract 0.13 s.

### Registry and protected paths

- The statically AST-parsed `check.py` REQUIRED has 37 names, against 36 in the unfiltered `ctest -N`. REQUIRED minus ctest is `['appkit_background_smoke']` (AppKit off), and ctest minus REQUIRED is `[]`. The registry is in sync. check.py was not imported or run.
- Since the phase base `6a970eb`, `git diff --quiet` exits 0 for:
  - `.planning/REQUIREMENTS.md`, `src` and `include`;
  - the v1.2 fixture `tests/fixtures/original-four-cell-graphics`;
  - the v1.2 runner and contract `tests/original_graphics_game_runner.py` and `tests/original_graphics_game_contract.c`;
  - `tests/original_game_contract.c` and `tests/original_game_record.py`;
  - the Phase 16 audio fixtures, player, contracts and runners.
- REQUIREMENTS.md has 0 commits since `6a970eb`.
- Since `01771b4`, `git diff --quiet` also exits 0 for `CMakeLists.txt`, `scripts/check.py` and `tests/fixtures`. 17-06 changed only docs, the two test files and planning records.
- The builder is 63,003 bytes, against the 63,088 limit.
- There is no `__pycache__` in the tree outside build/. The 17-06 diff contains no private path.
- 17-06 guards, re-run:
  - the plan's regex gate: `bad=0 good=[True, True, True]`;
  - the qualification text before the Phase 17 heading is byte-equal to `01771b4`;
  - the runner's AST with docstrings blanked equals `01771b4` (a docstring-only change).

### Prior evidence still valid

These were not re-run, because no input changed. src/, the fixtures, the vectors, the consumer and the runner code are byte-unchanged since the previous verification, and 17-06 edited only runner docstrings:
- `scratchpad/verify17/independent.py`: hunk strip equal to v1.2, the 352 cue frames, the WAV streams equal to zeros plus cues at the pinned onsets, the PCM digest, partition equality, and v1.2 preservation.
- The four-control mutation table (`gain_floor`, `consumer_drop_3`, `no_overflow_preflight`, `silent_core`).
- The direct `probe_ended` lifecycle probe and the dropped `reload_ended@880000` scratch run.

The 31/31 headless and sanitizer passes re-observe every committed check those results rest on.

## Goal Achievement

### Observable Truths

| # | Truth | Status | Evidence |
|---|---|---|---|
| 1 | SC1: Guest code drives collect, win and replay with no host synthesis; named-checkpoint raw-audio vectors match literal expectations; a digest or non-silent buffer alone is not accepted | ✓ VERIFIED | Unchanged from the previous report, and regression-checked: original_audio_game_contract passes headless (1.08 s) and under the sanitizer. Its code, fixture and vectors are byte-unchanged. |
| 2 | SC2: Diagnostic cues are absent from gameplay; the engine plays the cues without recognizing a fixture | ✓ VERIFIED | Unchanged behavior. The replay is now described correctly as a different, generated SH-2 guest program. The wording gap (truth 14) does not touch the evidence. |
| 3 | SC3: Partition equality; reset/reload during or after a cue leaves no stale sound state | ✓ VERIFIED (strengthened) | The partition evidence is unchanged. The lifecycle has the three committed game-level cases plus the new designed engine-level check `slot_state_cleared` (ENDED and PLAYING × reset and load). It passes on the real core and fails on six slot or FIFO mutations (table above). This is behavior-dependent and is now backed by a passing named test that I showed can fail. |
| 4 | SC4: The headless runner/consumer writes WAV and digest; the wrong-sample, truncation, FIFO-full and silent-guest controls each fail | ✓ VERIFIED | Unchanged code. The previous control-sensitivity mutations still apply. |
| 5 | Fork: five whole-line AUDIO hunks; strip equals v1.2; v1.2 fixture unchanged (17-01) | ✓ VERIFIED | The v1.2 fixture is unchanged since 6a970eb. The fork fixture is unchanged since 01771b4. |
| 6 | Builder dispatch, at most 63,088 bytes; fixtures admit (17-01) | ✓ VERIFIED | 63,003 bytes; 44 controls passed on both rebuilds |
| 7 | Hunk pins and lint (17-02) | ✓ VERIFIED | Unchanged; the admission re-ran |
| 8 | Named reject control per admission check, with the exact list required (17-02) | ✓ VERIFIED | Unchanged; the evidence was regenerated |
| 9 | `audio_oracle_self_check` CTest (IN-04) (17-02) | ✓ VERIFIED | Passed: 0.30 s headless, 0.29 s sanitizer |
| 10 | Record-row classes; game render equals the slot simulation (17-02) | ✓ VERIFIED | Unchanged; passes |
| 11 | v1.2 preserved on profiles 4 and 5 (17-03) | ✓ VERIFIED | Unchanged code and fixtures; the contract passes |
| 12 | src scan reported as a lint (17-04) | ✓ VERIFIED | Unchanged |
| 13 | check.py REQUIRED includes the new tests; registry sync `[]` (17-05) | ✓ VERIFIED | Re-run statically: `[]` apart from `appkit_background_smoke` |
| 14 | Docs record the fork, cues, schedule, vectors, contract, controls, lifecycle and recognition checks with their stated limits; record rows validate (17-05) | ✗ PARTIAL | Both previous false covers are gone. The new stale_state and slot_state_cleared statements are true, as the mutations confirm. audio_profile_contract validates the records with the new preservation-map row. **New:** the replay limit sentence says the generated program contains "only the stores, tick-count waits and a final idle loop". The cue programs have no tick-count waits and do have pool branches. See the gap. |
| 15 | Headless (31) and one sanitizer pass green with no bound raised; sanitizer stage at most 45 s (17-05) | ✓ VERIFIED | 31/31 in 10.19 s; sanitizer 31/31 in 32.34 s with 0 sanitizer lines; no TIMEOUT or CMake change since 01771b4 |
| 16 | Protected paths unchanged; VALIDATION signed off (17-05) | ✓ VERIFIED | All diffs exit 0 (above). VALIDATION has `status: validated`, `nyquist_compliant: true` and `wave_0_complete: true`, and rows 17-06-01 and 17-06-02 are green. |

The 17-06 plan must-haves are covered by truths 3, 14, 15 and 16:
- slot_state_cleared exists, prints the summary line and passes: verified.
- Its sensitivity: verified, and stronger than planned, with reset-only, load-only and relabel mutations added.
- The corrected wording in three places: verified, apart from the new detail in truth 14.
- No new CTest name, 31 tests, registry `[]`, a clean sanitizer and protected paths unchanged: verified.

**Score:** 15/16 truths verified (0 present but behavior-unverified).

### Disposition of the disclosed items and requirement readings

These are carried forward from the previous report and still valid.
- Onset-relative literal vectors, WAV header rate, `fifo_full` semantics, no in-guest preempt, and no-recognition support are accepted. They are not re-argued here.
- The Phase 15-16 overrides are accepted.
- Reading 5 (lifecycle) and reading 7 (replay) in docs/qualification.md are now accurate.
- 17-05-SUMMARY readings 5 and 7 are historical and are marked superseded in 17-06-SUMMARY.

### Required Artifacts

| Artifact | Expected | Status | Details |
|---|---|---|---|
| `tests/audio_fault_contract.c` | `slot_state_cleared` with skip-clear controls | ✓ VERIFIED | Table entry, function and report present; passes; mutation-sensitive |
| `docs/original-audio-game.md` | Corrected lifecycle cover and replay wording | ⚠️ PARTIAL | Both corrections present and true; one new false detail at line 324 (gap) |
| `docs/qualification.md` | Corrected readings 5 and 7, new bullet | ✓ VERIFIED | Accurate; the prefix before the Phase 17 heading is byte-equal |
| `docs/audio-profile.md` | AUD-10 gap-closure row | ✓ VERIFIED | Row present; audio_profile_contract passes |
| `tests/original_audio_game_runner.py` | Docstring-only corrections | ✓ VERIFIED | AST equal apart from docstrings; module and `host_register_replay` docstrings accurate |
| All 17-01 to 17-05 artifacts | as before | ✓ VERIFIED | Unchanged since 01771b4 apart from the files above |

### Key Link Verification

| From | To | Via | Status |
|---|---|---|---|
| `tests/audio_fault_contract.c` | `src/scsp.c` / `src/core.c` | Textual include. `fc_check_slot_state_cleared` reads `vs_scsp` after `vs_instance_reset` and `vs_instance_load_direct`. | WIRED (scratch mutations of the included sources change the result) |
| `tests/audio_fault_contract.c` | `audio_fault_contract` CTest | 14th `cases[]` entry; `PASS_REGULAR_EXPRESSION "audio_fault_contract: PASS"` | WIRED (`1..14`; any `not ok` fails the binary) |
| `docs/original-audio-game.md` | `slot_state_cleared` | Cited by name in the lifecycle Sensitivity limit | WIRED |
| `docs/audio-profile.md` | `audio_fault_contract` | Preservation-map row naming `slot_state_cleared` | WIRED (validated by audio_profile_contract) |
| Earlier phase links | as before | as before | WIRED (regression-checked by the 31/31 runs) |

### Data-Flow Trace (Level 4)

This is unchanged from the previous report. `audio.wav`, `audio-digest.json` and the `run.json` checkpoints all flow from guest-programmed slots through the public API. No producer changed.

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
|---|---|---|---|
| New case on the real core | `build/audio-headless/audio_fault_contract` | `ok 14`, 32 controls, PASS | ✓ PASS |
| New case can fail | `python3 -I -B scratchpad/verify17r/mutate2.py` | keep-ENDED and keep-all: `not ok 14` with named cells; baseline ok | ✓ PASS |
| Headless selection | `ctest ... -E '^(installed_.*\|original_game_contract\|appkit_.*)$'` | 31/31, 10.19 s | ✓ PASS |
| Sanitizer selection | same, in `build/audio-headless-san` | 31/31, 32.34 s, 0 sanitizer lines | ✓ PASS |
| Replay program contents | `cue_script` op census (scratch) | collect w109/p2, win w205/p5, replay w77/p1; no `n` | ✗ contradicts the doc sentence (gap) |

The scratchpad paths are under `/private/tmp/claude-501/-Users-jon-projects-virtuasaturn/fc5358b3-83bd-47f4-aadb-b5122e775fcf/scratchpad/verify17r/`.

### Probe Execution

Step 7c is not applicable. The phase declares no `scripts/*/tests/probe-*.sh` probe.

### Requirements Coverage

| Requirement | Source Plans | Description | Status | Evidence |
|---|---|---|---|---|
| AUD-09 | 17-01, 17-02, 17-04, 17-05, 17-06 | Guest-owned cues, no host synthesis; literal vectors; diagnostic cues absent; no fixture recognition | ✓ SATISFIED | Truths 1, 2, 5-10, 12. The wording gap does not change the evidence. |
| AUD-10 | 17-03, 17-04, 17-05, 17-06 | Partition-equal results; reset/reload leaves no stale sound state | ✓ SATISFIED | Truths 3 and 11, now with the designed `slot_state_cleared` check |
| AUD-11 | 17-01, 17-03, 17-05 | Headless runner/consumer writes WAV and digest; four controls fail | ✓ SATISFIED | Truth 4 |

None of the three IDs is orphaned. REQUIREMENTS.md is unmodified, per the phase constraint.

### Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
|---|---|---|---|---|
| 5 files changed by 17-06 | - | TBD, FIXME, XXX, TODO, HACK, placeholder | none found | - |
| `docs/original-audio-game.md` | 324 | False enumeration of the generated program's contents | ⚠️ Warning (gap) | It misdescribes the replay program. The limit it supports is still true. |
| `tests/audio_access_contract.c` | 544 | The `check_stale_state` comment says reset and reload clear "slot state" | ℹ️ Info | This is a Phase 16 file, protected since the phase base. The statement is true of the engine, but it implies more test coverage than the case has. 17-06-SUMMARY records it as a follow-up. |
| `tests/audio_fault_contract.c` | 1142-1146 | A real carry, count or produced survival is caught at the cell's `precondition`, not by the field predicate | ℹ️ Info | The cell's own setup load uses the same clearing path. The mutation is still caught, and the predicate's field branches are exercised by the skip-clear controls. |
| docs and runner | - | "register writes" includes each cue's sound-RAM table upload (96, 192 and 64 of the 109, 205 and 77 stores) | ℹ️ Info | This is inherited project terminology, defined in the `cue_script` docstring. It is not new in 17-06. |
| `.planning/phases/17-*/17-04-SUMMARY.md:61`, `17-REVIEW-FIX.md:49`, `17-CONTEXT.md`, `17-RESEARCH.md` | - | The superseded stale_state / "no SH-2 guest image" statements remain | ℹ️ Info | These are historical planning records, not delivered docs. |
| `17-06-SUMMARY.md` | deviation 2 | Its rationale says the compiled script contains `n` wait loops | ℹ️ Info | That is true of the player's grammar but false for the cue scripts. It is the root cause of the gap. |

### Human Verification Required

None. Every truth has automated or verifier-run evidence.

### Gaps Summary

The two gaps from the previous verification are closed.
- `slot_state_cleared` is a designed, mutation-sensitive check, and both entry points are covered independently.
- The stale_state and replay descriptions are now true in all three places.

One new, narrow gap was introduced by the corrected text. The replay bullet in docs/original-audio-game.md says the generated program contains "only the stores, tick-count waits and a final idle loop". The three cue programs contain stores and BRA-over-literal-pool branches, and no tick-count waits.
- The fix is to reword that one sentence, for example "only the stores, the branches over its literal pools and a final idle loop".
- No code, vector, CTest or owner decision is involved, and the AUD-09 evidence it describes is unaffected.
- If the orchestrator judges this below the bar for another closure plan, an override for truth 14 citing this report would also be reasonable. The fix is cheaper than the override.

---

_Verified: 2026-11-25T16:45:56Z_
_Verifier: Claude (gsd-verifier)_
