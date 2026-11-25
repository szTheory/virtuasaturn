---
phase: 17-original-audible-guest-and-headless-proof
verified: 2026-11-25T16:14:02Z
status: gaps_found
score: 15/16 must-haves verified
covered_files: [".planning/phases/17-original-audible-guest-and-headless-proof/17-01-PLAN.md", ".planning/phases/17-original-audible-guest-and-headless-proof/17-01-SUMMARY.md", ".planning/phases/17-original-audible-guest-and-headless-proof/17-02-PLAN.md", ".planning/phases/17-original-audible-guest-and-headless-proof/17-02-SUMMARY.md", ".planning/phases/17-original-audible-guest-and-headless-proof/17-03-PLAN.md", ".planning/phases/17-original-audible-guest-and-headless-proof/17-03-SUMMARY.md", ".planning/phases/17-original-audible-guest-and-headless-proof/17-04-PLAN.md", ".planning/phases/17-original-audible-guest-and-headless-proof/17-04-SUMMARY.md", ".planning/phases/17-original-audible-guest-and-headless-proof/17-05-PLAN.md", ".planning/phases/17-original-audible-guest-and-headless-proof/17-05-SUMMARY.md", "CMakeLists.txt", "docs/api-contract.md", "docs/audio-profile.md", "docs/original-audio-game.md", "docs/original-graphics-game.md", "docs/qualification.md", "scripts/build_sh2_tracer.py", "scripts/check.py", "scripts/sh2_audio_game_admission.py", "src/core.c", "src/scsp.c", "tests/audio_access_contract.c", "tests/audio_fault_contract.c", "tests/audio_oracle_self_check.py", "tests/audio_slot_player.c", "tests/fixtures/audio-four-cell-game/expected-vectors.json", "tests/fixtures/audio-four-cell-game/manifest.json", "tests/fixtures/audio-four-cell-game/oracle.py", "tests/fixtures/audio-four-cell-game/program.s", "tests/original_audio_game_consumer.c", "tests/original_audio_game_runner.py"]
covered_digest: "v4:sha256:67aa1591939948c7271e6b28837fbf539d4862f64bff8082f8cb27a5c493f505"
behavior_unverified: 0
overrides_applied: 0
gaps:
  - truth: "docs/original-audio-game.md documents the lifecycle and recognition checks with their stated limits (17-05 must-have), and the qualification record says what each check observes"
    status: partial
    reason: "Two stated covers are false. (1) The docs say Phase 16 audio_access_contract stale_state covers a surviving ENDED slot. It does not. That case holds a PLAYING normal-loop slot, and its probe faults at tick 2, before any frame renders. A scratch mutation that keeps every ENDED slot across vs_scsp_reset still passes stale_state. So does a mutation that keeps every slot. The only committed test that fails on the ENDED mutation is audio_fault_contract: mutation row 6 plays its admitted twin, which leaves slot 6 ENDED, then loads the refused program and expects a fault. That depends on the load clearing the ENDED slot, but the test does not state it as a stale-state check and never exercises reset. (2) The docs say the host-scripted register replay runs 'no SH-2 guest image'. audio_slot_player --script compiles the script into SH-2 store code and loads it with vs_instance_load_direct (tests/audio_slot_player.c:326-334). It therefore runs a generated SH-2 guest program."
    artifacts:
      - path: "docs/original-audio-game.md"
        issue: "lines 278-280 cite stale_state as the ENDED-slot cover; lines 304-308 say each replay runs with no SH-2 guest image loaded"
      - path: "docs/qualification.md"
        issue: "requirement reading 5 (lines 889-890) cites stale_state as the ENDED-slot cover; reading 7 (lines 897-899) says the replay runs no SH-2 guest image"
      - path: "tests/original_audio_game_runner.py"
        issue: "module docstring lines 23-24 and 26-27 repeat both claims"
    missing:
      - "Correct the ENDED-slot cover in all three places. stale_state covers the init gate (its AUDIO_UNINITIALIZED probe), sound RAM, registers and the FIFO. It does not cover slot-internal state. The committed check that catches a surviving ENDED slot is audio_fault_contract mutation row 6, on the load path, as an implicit dependency."
      - "Recommended hardening, so the claim cites a designed check: after vs_instance_reset and after vs_instance_load_direct, assert that every vs_scsp_slot is zero, with a slot ENDED beforehand. This is a few lines in audio_fault_contract, and it would also cover the reload-after-cue cell that the D-11 consolidation dropped. Then cite that check."
      - "Reword the register replay as a host-authored script compiled into a generated SH-2 store program: a different guest program that makes the same register writes. That is what CONTEXT D-09 asked for, and it is not 'no SH-2 guest image'."
---

# Phase 17: Original audible guest and headless proof Verification Report

**Phase Goal:** The original graphics game plays guest-owned sound cues, and its audio is reproducible, partition-invariant and verified headlessly with sensitive negative controls.
**Verified:** 2026-11-25T16:14:02Z
**Status:** gaps_found
**Re-verification:** No, initial verification

The phase goal is met in the code. I re-ran every behavior headlessly and probed it independently. The only gap is in the documentation: two coverage claims in the delivered docs are false, and they repeat in the qualification record and the runner docstring. Correcting them is required. A small explicit test is recommended.

## Evidence base (verifier-run, not SUMMARY claims)

**Headless build and suite**

- I deleted the Phase 17 consumer, the slot player, the library, the two audio contract executables and the fork fixture output from `build/audio-headless`, then rebuilt (`VS_ENABLE_APPKIT=OFF`, Debug).
- The fixture re-admitted with `negative admission controls: 44 passed`. The image is 9,024 bytes, `0fad450b...`.
- `ctest -N --fixture-exclude-any '.*' -E '^(installed_.*|original_game_contract|appkit_.*)$'` listed 31 tests, with no installed, original_game_contract or appkit name.
- The same selection passed 31/31 in 11.88 s.

**Sanitizer**

- I deleted the same stale outputs from `build/audio-headless-san` (`VS_ENABLE_SANITIZERS=ON`, AppKit off) and rebuilt.
- The ctest stage passed 31/31 in **33.90 s** wall (threshold 45 s), at load average about 10-11.
- The log has no `***Failed`, `ERROR: AddressSanitizer` or `runtime error:` line.
- original_audio_game_contract took 5.08 s and audio_oracle_self_check 0.29 s.

**Independent recomputation**

`scratchpad/verify17/independent.py` uses my own code and imports no project module:
- My own hunk parser strips the five hunks. The result equals v1.2 `program.s` byte for byte, and its SHA-256 is `4187836b...5251`.
- My own formula implementation reproduces all 352 committed cue frames (collect 96, win 192, replay 64).
- I parsed both the main and irregular WAVs. Each entire stream equals zeros plus the cue frames at the observed onsets. The onsets are {2:4, 7:4, 10:0, 13:5, 15:2}, equal to the manifest pins, with 544 nonzero frames.
- The PCM SHA-256 equals audio-digest.json. Main and irregular data, video.bin and checkpoint records are identical.
- The v1.2 image on profile 5 gives 10,240 frames, all zero.
- v1.2 on profile 4 equals profile 5 (8 words, frame ids, work, video). The fork equals v1.2 on profile 4 (words 0-6, frame ids, work, video).

**Source-mutation sensitivity**

`scratchpad/verify17/mutate.py` rebuilds the library and the audio test executables from scratch copies of src/ and runs the five audio contracts against them. The repository is never written. The unmutated scratch build passes all five.

| Mutation | Caught by | Code from original_audio_game_contract |
|---|---|---|
| `gain_floor` (floor shift, 1 LSB) | access, slot, game | `audio_vector_mismatch:10:7176:L` |
| `consumer_drop_3` (header-consistent WAV, 3 frames short) | game | `wav_truncated` |
| `no_overflow_preflight` (advance never refused) | profile, game | `fifo_control_mismatch:fields` |
| `silent_core` (every frame zero) | all five | `audio_vector_mismatch:2:3088:L` |
| `fifo_survives` (pending frames survive reset/load) | access, fault, profile, game | `stale_state:reset_during:drain_frames` |
| `produced_survives` | access, fault, profile, game | `first_frame_discontinuity` |
| `reset_skips_scsp` | access, fault, profile, game | `first_frame_discontinuity` |
| `init_mvol_survive` | access (`stale_state`), fault | not caught (as the docs state) |
| `slots_survive` (all slot structs survive) | fault, game | `lifecycle_mismatch:reset_during:audio`; `stale_state` **passes** |
| `ended_survives` (ENDED slots survive) | **fault only** (mutation row 6) | not caught (as disclosed); `stale_state` **passes** |

**Direct lifecycle probe**

`scratchpad/verify17/probe_ended.c` uses a textual include, as audio_fault_contract does. It runs the real fork image on the lifecycle schedule.
- At 810,000, slot 8 is PLAYING at pos 15. At 880,000, slot 8 is ENDED at pos 96 with +00 = 0x0800.
- After `vs_instance_reset` and after `vs_instance_load_direct`, at both ticks, every slot struct is zero, as are the init gate, MVOL, the FIFO count, carry and produced.
- The same probe built against the `ended_survives` mutation reports stale state at 880,000 for both reset and reload, so it is sensitive.
- I also ran the dropped `reload_ended@880000` case through the runner's own `run_consumer` and `check_lifecycle_case` in scratch. It passes: 1,712 frames, 96 nonzero, 6 pending, read refused, rerun equal.

## Goal Achievement

### Observable Truths

| # | Truth | Status | Evidence |
|---|---|---|---|
| 1 | SC1: Guest code drives collect, win and replay with no host synthesis; named-checkpoint raw-audio vectors match literal expectations; a digest or non-silent buffer alone is not accepted | ✓ VERIFIED | The cue code is in the five AUDIO hunks of `program.s`: the boot upload, the `bsr` hooks and the shared trigger. The consumer only schedules input, advances, reads memory and drains, and never writes sound RAM or registers. The runner matches all 16 windows frame for frame, requires zeros outside the windows, pins the 17 checkpoints' words 0-6 and cue words, and pins the onsets. I reproduced the frames with my own code. See the onset-relative reading below. |
| 2 | SC2: Diagnostic cues are absent from gameplay; the engine plays the cues without recognizing a fixture | ✓ VERIFIED | Absence: 81 diagnostic 16-word runs, none in the 352 game words; slots and SA ranges disjoint; slot 0/1 words zero at 49 checkpoints of 7 runs. No recognition: the patched-table stream is exactly the negated reference (I checked this), with equal words, video and work. The same register writes, issued by a different generated SH-2 program through `audio_slot_player --script`, equal both oracles. The src lint is labeled a lint. The docs' description of the replay is inaccurate (gap). |
| 3 | SC3: Equal logical input schedules give equal audio, video and semantic results under regular and irregular partitions; reset/reload during or after a cue leaves no stale sound state | ✓ VERIFIED | Partitions: 1,280 vs 4,984 calls, with byte-identical WAV data, video.bin and checkpoint records (I compared them). Lifecycle: the three committed cases pass, with RAM and registers zero, 6 pending frames dropped, first id 0, and rerun equal byte for byte. My direct probe shows every slot-internal field cleared after reset and reload at both ticks. The dropped reload-after case passes in scratch. Reset and reload share `clear_execution_state` (src/core.c:804, 875). The coverage claims about this are partly false (gap). |
| 4 | SC4: A headless runner/consumer writes WAV and digest output; the wrong-sample, truncation, FIFO-full and silent-guest controls each fail | ✓ VERIFIED | The consumer writes `audio.wav`: PCM 2ch 16-bit, header rate 44100, ICMT label, 41,130 bytes. The runner writes `audio-digest.json`, recomputed from disk bytes; I recomputed the PCM SHA-256. All four controls fail with exact codes: `audio_vector_mismatch:2:3093:L`; `wav_truncated` by rule 4 and rule 1; `fifo_full` at call 33, 131,072 ticks, 256 pending; `silent_guest`. My mutations show each control is sensitive. |
| 5 | Fork: five whole-line AUDIO hunks; stripped bytes hash to the v1.2 digest; the v1.2 fixture is unchanged (17-01) | ✓ VERIFIED | The hunks in file order are boot, hook-replay, hook-collect, cues and tables. The independent strip is equal. `git diff --quiet 6a970eb -- tests/fixtures/original-four-cell-graphics` exits 0. |
| 6 | The builder reaches `sh2_audio_game_admission.py` through the `audio-` prefix dispatch and stays at or below 63,088 bytes; the existing fixtures still admit (17-01) | ✓ VERIFIED | The builder is 63,003 bytes (63,088 at 6a970eb). Build evidence `builder_sources` names the module, and the status is admitted. The diagnostic, v1.2 and other fixtures rebuilt, and their tests pass. |
| 7 | Hunk pins and hunk lint: r2 and r8-r15 refused, admitted mnemonics only (17-02) | ✓ VERIFIED | `REFUSED_DESTINATIONS`, `parse_hunks` and `lint_hunk` exist, and `reject_audio_game_hunk_*` controls run in `--self-test`. |
| 8 | Every admission check has a named reject control, and the runner requires the exact list (17-02) | ✓ VERIFIED | The evidence has 44 `negative_admission_tests`, equal to `REQUIRED_ADMISSION_CONTROLS`. The runner's removal control refuses a list with one name missing. |
| 9 | The game oracle's `--self-check` and the slot oracle's run in the `audio_oracle_self_check` CTest (closing Phase 16 IN-04) (17-02) | ✓ VERIFIED | The CTest passes: `self-checks=game,slot`, 5 controls. |
| 10 | Record-row class cross-check, and game render equals slot-oracle simulation (17-02) | ✓ VERIFIED | `record rows=36 (citations=238); cues=collect@0,win@1,replay@0`. |
| 11 | v1.2 preserved: profile 4 equals profile 5 on all 8 words, and the fork equals v1.2 on words 0-6, frames, video and work; v1.2 on profile 5 is all counted zeros (17-03, D-03) | ✓ VERIFIED | Recomputed independently. Word 7 at step-00 is 174 (fork) vs 175 (v1.2): the boot upload delays the counter. |
| 12 | The src scan is reported as a lint, not proof (17-04) | ✓ VERIFIED | 4 files are scanned, with 1 control. The pass line and docs say "lint, not proof". |
| 13 | check.py REQUIRED includes both new tests, and the identity list hashes the three new scripts; the registry sync is `[]` (17-05) | ✓ VERIFIED | Statically parsed REQUIRED has 37 names on Darwin. `ctest -N` has 36 names. REQUIRED minus ctest is only `appkit_background_smoke` (AppKit off), and ctest minus REQUIRED is `[]`. |
| 14 | The docs record the fork, cues, schedule, onset-relative vectors, consumer and digest contract, controls, lifecycle and recognition checks with their stated limits, and the Phase 18 deferrals; the record rows validate (17-05) | ✗ PARTIAL | Most content is accurate, and audio_profile_contract validates the three new rows. Two stated limits are false: the stale_state ENDED-slot cover and "no SH-2 guest image". See the gap. |
| 15 | The headless selection (31) and one sanitizer pass are green with no bound raised; the sanitizer stage takes at most 45 s (17-05) | ✓ VERIFIED | My runs: 31/31 in 11.88 s headless and 31/31 in 33.90 s sanitizer. No TIMEOUT or bound changed: CMake TIMEOUT 20 and 10 for the new tests, and check.py is unchanged apart from the list edits. |
| 16 | Protected paths are unchanged since 6a970eb, and 17-VALIDATION.md is signed off (17-05) | ✓ VERIFIED | `git diff --quiet 6a970eb -- .planning/REQUIREMENTS.md src include` exits 0. So does the same check on the v1.2 fixture, runner and contract, the audio-diagnostic and audio-slot-cases fixtures, and the slot player, access, fault, profile and slot runners. REQUIREMENTS.md has no commit since then. VALIDATION has `status: validated`, `nyquist_compliant: true` and `wave_0_complete: true`. |

**Score:** 15/16 truths verified (0 present but behavior-unverified).

### Disposition of the disclosed items and requirement readings

| # | Item | Judgment |
|---|---|---|
| 1 | Onset-relative vectors vs AUD-09 "named-checkpoint raw-audio vectors are literal" | **Met literally, no override needed.** The expectation is entirely literal: 352 committed frames, all-zero windows, zeros outside the windows, and the five onset integers pinned exactly in the manifest (`match_onsets` requires equality, not just the bound). The stream is therefore compared exactly at absolute frames. The onset values come from observing the core, not from an oracle timing model. The docs say so (`cue_onset_bound`, claim limit), and ROADMAP Phase 17 records this reading (ROADMAP line 93). A digest alone is never accepted. |
| 2 | WAV header rate 44100 is a playback convention | Accepted. AUD-11 requires WAV output only. The rate is labeled in ICMT, the digest JSON and the record row `wav_header_rate`, and no timing claim is made. |
| 3 | `fifo_full` is a consumer-detection control, not a core overflow | **Met literally.** The core FIFO really is full: 256 of 256 frames (`VS_AUDIO_FIFO_FRAMES`). The refusal is the Phase 15 preflight contract. The `no_overflow_preflight` mutation makes the control fail (`fifo_control_mismatch:fields`), so it is sensitive. |
| 4 | No in-guest preempt pair | Neither AUD-09/10/11 nor any roadmap SC requires one. Research C1's measured reason (146,267 ticks with no input poll) is recorded, and ROADMAP line 93 records the replacement. Informational. |
| 5 | Lifecycle: three cases, reload not independent, ENDED-slot limit, stale_state claim | The SC3 behavior holds, by direct probe on all four cells. The **claim that Phase 16 `stale_state` covers the ENDED slot is false**: mutation evidence shows stale_state passes when ENDED slots, or all slots, survive. Its probe faults at tick 2, before any frame renders, and it holds a PLAYING slot. The init-gate half of the claim is true: `init_mvol_survive` is caught by stale_state. The real committed cover for a surviving ENDED slot is the implicit dependency in audio_fault_contract mutation row 6, on the load path. This is the gap. |
| 6 | Recognition shown by disjointness, slot 0/1 zero, the patched-table run, the host-scripted replay and a lint | **Adequately supported.** A core that recognized the image by digest or program identity would fail the patched-table run, which uses a different image digest and must play the negated data. A core that synthesized cues from register values would fail it too, because the output must follow the sound-RAM bytes. The replay runs a different generated SH-2 program and gets the same output. The docs misdescribe that program as "no SH-2 guest image" (gap). |
| 7 | AUD-15 and TL overrides from Phases 15-16 | Already accepted; not re-raised. |
| 8 | Readings 6, 8, 9 and 10 in qualification.md | Consistent with the code and the requirements text. |

### Required Artifacts

| Artifact | Expected | Status | Details |
|---|---|---|---|
| `tests/fixtures/audio-four-cell-game/program.s` | Fork with five marked hunks | ✓ VERIFIED | 629 lines; insert-only diff against v1.2 |
| `tests/fixtures/audio-four-cell-game/oracle.py` | stdlib oracle, `render_cue` | ✓ VERIFIED | Passes `check_oracle_source`; my own render agrees |
| `tests/fixtures/audio-four-cell-game/expected-vectors.json` | Literal vectors | ✓ VERIFIED | 17,366 bytes (≤ 65,536); regenerates byte for byte (`vectors_not_regenerated` control) |
| `tests/fixtures/audio-four-cell-game/manifest.json` | Provenance and observations | ✓ VERIFIED | Onset pins labeled as observations; boot_ticks recorded only |
| `scripts/sh2_audio_game_admission.py` | Strip digest, hunks, controls | ✓ VERIFIED | 44 controls, and the build evidence names it |
| `tests/original_audio_game_consumer.c` | Public-API consumer | ✓ VERIFIED | Includes only `core.h`; writes WAV, video and run.json through `O_NOFOLLOW` |
| `tests/original_audio_game_runner.py` | Runner and controls | ✓ VERIFIED | Wired as `original_audio_game_contract`, TIMEOUT 20, no FIXTURES property |
| `tests/audio_oracle_self_check.py` | IN-04 runner | ✓ VERIFIED | Wired as `audio_oracle_self_check`, TIMEOUT 10 |
| `docs/original-audio-game.md` | Contract and limits | ⚠️ PARTIAL | Two false statements (gap) |
| `scripts/check.py` | REQUIRED and identities | ✓ VERIFIED | Registry sync `[]` |

### Key Link Verification

| From | To | Via | Status |
|---|---|---|---|
| `scripts/build_sh2_tracer.py` | `sh2_audio_game_admission.py` | `audio_admission(fixture)` with `fixture.startswith("audio-")` at 4 sites plus the tool-hash tuple | WIRED (build evidence names the module) |
| `CMakeLists.txt` | `original_audio_game_runner.py` | `add_test(NAME original_audio_game_contract ...)` | WIRED |
| runner | oracle | `check_oracle_source`, then `exec(compile(tree))` | WIRED (no `__pycache__` under scripts/ or tests/) |
| runner | build-evidence controls | `REQUIRED_ADMISSION_CONTROLS` equality | WIRED |
| `CMakeLists.txt` | `audio_oracle_self_check.py` | `add_test(NAME audio_oracle_self_check ...)` | WIRED |
| runner | consumer | runner owns the schedule and expectations; only `fifo_full` comes from the consumer | WIRED |
| runner | `audio_oracle_self_check.cue_script` and the diagnostic oracle | imports and `load_oracle` | WIRED |
| `scripts/check.py` | CTest registry | REQUIRED equals the `ctest -N` names | WIRED |
| `docs/audio-profile.md` | `audio_profile_contract_runner.py` | `validate_record` | WIRED (audio_profile_contract passes) |

### Data-Flow Trace (Level 4)

| Artifact | Data | Source | Real data | Status |
|---|---|---|---|---|
| `audio.wav` | PCM frames | `vs_instance_audio_read` after every advance, from guest-programmed slots | yes: 544 nonzero frames, equal to independent formulas | ✓ FLOWING |
| `audio-digest.json` | pcm_sha256 and per-checkpoint digests | recomputed by the runner from the WAV, video and run.json on disk | yes: I recomputed it | ✓ FLOWING |
| `run.json` checkpoints | semantic and cue words | `vs_instance_read_memory` at 0x06020400 and 0x06020420 | yes: equal to the oracle's rule-derived literals | ✓ FLOWING |

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
|---|---|---|---|
| Headless selection | `ctest ... -E '^(installed_.*\|original_game_contract\|appkit_.*)$'` | 31/31, 11.88 s | ✓ PASS |
| Sanitizer selection | same, in `build/audio-headless-san` | 31/31, 33.90 s, no sanitizer report | ✓ PASS |
| Independent recompute | `python3 -I -B scratchpad/verify17/independent.py` | RESULT: PASS | ✓ PASS |
| Control sensitivity | `python3 -B scratchpad/verify17/mutate.py ...` | each of the 4 controls' mutations caught with the expected code | ✓ PASS |
| ENDED and PLAYING slot cleared by reset and reload | `scratchpad/verify17/probe_ended_real` | `probe_ended: PASS`; the mutated build FAILs | ✓ PASS |
| Dropped `reload_ended@880000` | `python3 -B scratchpad/verify17/reload_ended.py` | passes `check_lifecycle_case` | ✓ PASS |

The scratchpad paths are under `/private/tmp/claude-501/-Users-jon-projects-virtuasaturn/fc5358b3-83bd-47f4-aadb-b5122e775fcf/scratchpad/verify17/`.

### Probe Execution

Step 7c is not applicable. The phase declares no `scripts/*/tests/probe-*.sh` probe, and none exists for it.

### Requirements Coverage

| Requirement | Source Plans | Description | Status | Evidence |
|---|---|---|---|---|
| AUD-09 | 17-01, 17-02, 17-04, 17-05 | Guest-owned collect/win/replay cues, no host synthesis; literal named-checkpoint vectors; diagnostic cues absent; no fixture recognition | ✓ SATISFIED | Truths 1, 2, 5-10, 12 |
| AUD-10 | 17-03, 17-04, 17-05 | Partition-equal audio/video/semantics; reset/reload leaves no stale sound state | ✓ SATISFIED | Truths 3, 11 and the direct probe; the coverage-claim gap does not change the behavior |
| AUD-11 | 17-01, 17-03, 17-05 | Headless runner/consumer writes WAV and digest; four controls fail sensitively | ✓ SATISFIED | Truth 4 and the mutation table |

All three IDs are claimed by plans and map to Phase 17 in REQUIREMENTS.md, so none is orphaned. REQUIREMENTS.md is unmodified and still lists them as Pending. That is by phase constraint: the orchestrator marks them complete.

### Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
|---|---|---|---|---|
| (all 16 phase-modified files) | - | TBD, FIXME, XXX, TODO, HACK, placeholder | none found | - |
| `docs/original-audio-game.md`, `docs/qualification.md`, `tests/original_audio_game_runner.py` | see gap | False coverage claims | ⚠️ Warning (gap) | Misstates what stale_state and the replay observe |
| `tests/original_audio_game_runner.py` | 723-740 | `classify()` (the only producer of `silent_guest`) runs only on control inputs | ℹ️ Info | A silent fork in the main path fails as `audio_vector_mismatch:2:3088:L`, not `silent_guest` (my `silent_core` mutation). The failure is still detected. |
| `tests/original_audio_game_consumer.c` | 288-298 | Review IN-05 (advance refusals reported as `guest_fault`) skipped | ℹ️ Info | Diagnosis only |
| `scripts/build_sh2_tracer.py` | 539-543, 1131 | Review IN-06 (suffix dispatch, `__file__` slice) skipped | ℹ️ Info | Fails closed today |
| `oracle.py`, runner, self-check | - | Review IN-07 (dead constants, duplicated loader, unbounded reads of tracked files) skipped | ℹ️ Info | Low risk |

The review's three warnings (WR-01 to WR-03) are fixed, and I re-observed each fix:
- **WR-01:** the lifecycle drain now runs with 6 frames pending, and `fifo_survives` is caught as `stale_state:reset_during:drain_frames`.
- **WR-02:** frames outside the windows are asserted, and the `pre_window_burst` control is present.
- **WR-03:** `exact_control` is removed, and one `harness_self_test` remains.

### Human Verification Required

None. Every truth has automated or verifier-run evidence. The owner readings that qualification.md surfaces are dispositioned above, and none needs an override.

### Gaps Summary

One gap, with a single root cause: the delivered docs make two false coverage claims.

1. **Stale ENDED-slot cover.** `docs/original-audio-game.md`, `docs/qualification.md` (reading 5) and the runner docstring say Phase 16 `audio_access_contract` `stale_state` covers a surviving ENDED slot.
   - It does not. Scratch mutations that keep ENDED slots, or every slot, across `vs_scsp_reset` leave stale_state passing.
   - The Phase 17 lifecycle cases cannot see ENDED survival either, as disclosed.
   - The only committed check that fails is audio_fault_contract mutation row 6, as an implicit dependency on the load path.
   - The behavior itself is correct (direct probe), so this is a documentation and test-design gap, not an engine defect.
   - Fix: correct the citation. Preferably also add an explicit assertion that reset and load clear an ENDED slot. That also restores the reload-after-cue cell dropped by the D-11 consolidation, at negligible cost.
2. **"No SH-2 guest image".** The register replay is described as running no SH-2 guest image. `audio_slot_player --script` compiles the script into SH-2 stores and loads that image.
   - The behavior satisfies CONTEXT D-09's original "different guest" wording better than the docs claim.
   - Fix: reword it in three places.

Nothing in the gap needs a code change in `src/`, a vector change or an owner decision.

---

_Verified: 2026-11-25T16:14:02Z_
_Verifier: Claude (gsd-verifier)_
