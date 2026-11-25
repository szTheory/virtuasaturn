---
phase: 17-original-audible-guest-and-headless-proof
reviewed: 2026-11-25T15:50:45Z
depth: standard
files_reviewed: 16
files_reviewed_list:
  - tests/fixtures/audio-four-cell-game/program.s
  - tests/fixtures/audio-four-cell-game/oracle.py
  - tests/fixtures/audio-four-cell-game/manifest.json
  - tests/fixtures/audio-four-cell-game/expected-vectors.json
  - scripts/sh2_audio_game_admission.py
  - scripts/build_sh2_tracer.py
  - tests/original_audio_game_consumer.c
  - tests/original_audio_game_runner.py
  - tests/audio_oracle_self_check.py
  - CMakeLists.txt
  - scripts/check.py
  - docs/original-audio-game.md
  - docs/audio-profile.md
  - docs/qualification.md
  - docs/api-contract.md
  - docs/original-graphics-game.md
findings:
  critical: 0
  warning: 3
  info: 8
  total: 11
  necessity: 1
status: issues_found
---

# Phase 17: Code Review Report

**Reviewed:** 2026-11-25T15:50:45Z
**Depth:** standard, plus a check of the cross-file contracts (guest to `src/scsp.c` validator, consumer to `core.h`, runner to oracle to manifest to admission, check.py to ctest)
**Files Reviewed:** 16
**Status:** issues_found

## Summary

Scope was `git diff 6a970eb..HEAD` with `.planning/` excluded. I checked the following against source, and with headless probes in a scratch build (`VS_ENABLE_APPKIT=OFF`, `--fixture-exclude-any '.*'`). No native, AppKit or `installed_*` code was run.

**Guest (`program.s`).**
- The fork is insert-only: 148 lines added and 0 removed against the v1.2 `program.s`.
- Stripping the five hunks gives `4187836b...5251`, and all five hunk pins match. I recomputed both with my own code.
- The hunks write only r0, r1 and r3-r7, plus PR through `bsr`. None of r0-r7 is live in v1.2 at either hook point.
- Every SCSP store is an aligned word store, and the init word 0x0200 is the first one.
- Each slot word set (SA, LEA, TL, OCT, DISDL, DIPAN and the EG stub) passes every `scsp_rules[]` predicate in `src/scsp.c`.
  - Slot 10 is PCM8, has OCT 1, TL 0x10 and DIPAN 0x12, and its range ends at 0x12C0.
  - +0E and +12 are never written, so they keep their reset value of 0.
- The trigger stores the key-off words first, and the slot-10 store carries KYONEX, before the key-on store.
- The upload loop copies exactly 352 words to 0x25A01000-0x25A012BF.

**Consumer (`original_audio_game_consumer.c`).**
- It calls only public API functions.
- A refused advance writes nothing to `vs_advance_result`, so the consumer keeps its own tick counter.
- The 512 KiB snapshots are heap allocated and freed on every path. WAV and JSON sizes are bounded, and output files are opened with `O_NOFOLLOW`.

**Wiring.**
- `check.py` REQUIRED has 36 names, which equal `ctest -N` exactly with AppKit off. On Darwin it has 37 with `appkit_background_smoke`.
- The headless selection has 31 tests.
- The builder is 63,003 bytes, down from 63,088.

**Test runs.**
- Both new tests pass in the scratch tree: 1.19 s and 0.30 s.
- The D-11 drop of `reload_ended@880000` is recorded consistently in the runner and in `docs/original-audio-game.md`, and no stale four-case reference remains.
- I found no protected content, private paths or personal names.

No blocker was found. The three warnings are verification gaps or overclaims:

- **WR-01:** the stale-state FIFO check cannot fail, and the stated limit of the lifecycle cases is incomplete. `qualification.md` claims the cases clear the FIFO.
- **WR-02:** the first 2,048 frames (20%) of the primary evidence stream are never checked. A probe confirmed that a 100-frame burst of injected audio there is accepted.
- **WR-03:** half of every `exact_control` call is an assertion that cannot fail (necessity).

## Warnings

### WR-01: The lifecycle FIFO check cannot fail, and the stated limit of the lifecycle cases is incomplete

**File:** `tests/original_audio_game_consumer.c:266-297` (line 295), `tests/original_audio_game_runner.py:16-18, 867-869`, `docs/original-audio-game.md:237-251`, `docs/qualification.md:862-863`

**Issue:**

*The FIFO check cannot fail.*
- On the way to `--at`, `run_to` drains after every advance (line 295). It returns only once `ticks == stop` and that drain is done, so the FIFO is always empty when `vs_instance_reset` or `vs_instance_load_direct` runs.
- `stale_state:<case>:drain_frames` (runner line 867) therefore cannot fail, even against a core whose reset leaves pending frames behind.
- No precondition records the pending count before the operation.
- Only `drain_first_frame_id` actually tests anything, because it is sensitive to a surviving `produced` counter.

*The stated limit is incomplete.*
- `registers_zero` reads the guest view. In that view, +400 and the common words always read 0 (`scsp_reg_word`, `src/scsp.c:288-293`), so a surviving init gate or MVOL is invisible to it.
- The guest's reruns cannot reveal one either. With `initialized` left set, the boot's 0x0200 store takes the MVOL path (`mvol = 0`), which has the same effect.
- The docs still say "The limit covers slot-internal state only... Surviving sound RAM or register bytes are still caught". `docs/qualification.md:862-863` says the reset and reload cases "clear sound RAM, registers and the FIFO".

*Mitigation.* Both properties are covered by the Phase 16 `audio_access_contract` `stale_state` case (`tests/audio_access_contract.c:559, 569-573`). It holds 2 frames pending at the reset or load, and its probe must fault AUDIO_UNINITIALIZED.

**Fix:** Either make the Phase 17 check sensitive or correct the claims.
- To make it sensitive, leave the last advance before `--at` undrained, for example with a final 1024-tick advance and no drain. Record `before.pending_frames` and require it to be greater than 0 as a `lifecycle_precondition`.
- Otherwise, correct the docs:
  - Change qualification.md item 5 and original-audio-game.md step 3 to say the FIFO was already drained when the operation ran.
  - Extend the limit to "slot-internal state, the init gate and MVOL (write-only, invisible to the host read)".
  - Cite Phase 16 `stale_state` as the cover for the FIFO, the init gate and MVOL.

### WR-02: The main and irregular streams' frames [0, 2048) are never checked, so injected pre-schedule audio passes

**File:** `tests/original_audio_game_runner.py:638-651` (`match_windows`), `700-716` (`classify`), `462-467` (`check_digest_onsets`)

**Issue:**
- The 16 windows cover frames [2048, 10240). Nothing asserts the first 2,048 frames of the main and irregular streams.
  - The digest records step-00's segment (`nonzero_frames`, `onset`) but never compares it with anything.
  - The stream-wide `nonzero_frames` is checked only against its own recomputation from the same WAV. Nothing pins the literal total of 544 (96 + 96 + 192 + 64 + 96).
- **Probe.** I wrote 0x10 into the left sample of frames 1800-1899 of the main `audio.wav` copy. `classify()` returned `None` and `match_windows()` returned the pinned onsets unchanged, so the contract accepted it. The probe is at `/private/tmp/claude-501/-Users-jon-projects-virtuasaturn/fc5358b3-83bd-47f4-aadb-b5122e775fcf/scratchpad/probe/p.py`.
- **Partial cover.** The lifecycle reference asserts frames [0, 1562) of its own run (line 831), and that run has no input before tick 600,000. That covers the boot, but not main-run frames 1172-2047.
- The docs' "every other window is all zero" is literally true but leaves 20% of the primary evidence stream unasserted.

**Fix:** In `match_windows`, or in the main loop at line 1236, add the following:
```python
first = min(window["window_start_frame"] for window in vectors["windows"])
for index, frame in enumerate(stream[:first]):
    for channel, name in ((0, "L"), (1, "R")):
        require(frame[channel] == 0, "audio_vector_mismatch:pre:%d:%s" % (index, name))
```
Also consider deriving the expected `nonzero_frames` total from the vectors and requiring `audio["nonzero_frames"]` to equal it.

### WR-03: Impossible-state guard: the second half of `exact_control` cannot fail

**File:** `tests/original_audio_game_runner.py:724-728`
**Category:** necessity

**Issue:**
- `exact_control` first runs `expect_rejected(action, predicate)`. It then runs `expect_rejected(lambda: expect_rejected(action, wrong), "wrong_control_predicate:" + predicate)`.
- `expect_rejected` (`tests/vdp1_diagnostic_contract_runner.py:280-286`) raises `wrong_control_predicate:<actual>` whenever `str(error) != predicate`. Once the first call has shown that `action` raises exactly `predicate`, and `predicate != wrong`, the second call must raise `wrong_control_predicate:<predicate>`.
- Every wrapped action is a deterministic check over in-memory data or unchanged temp files. So for any action that passed the first call, the second assertion cannot fail.
- It re-proves a property of the harness on every control (about 25 call sites), and it runs each action twice.

**Fix:** Delete the second `expect_rejected` from `exact_control`. If the documented "expecting any other code is itself refused" behavior should keep an executable check, show it once in a single harness self-test of `expect_rejected`.

## Info

### IN-01: `wav_header:riff_size` cannot be reached in `parse_wav`

**File:** `tests/original_audio_game_runner.py:183`
**Issue:**
- The chunk walk bounds every `stop` by `size` (line 177) and exits once `offset >= riff_end`.
- Line 180 then requires `riff_end == size`.
- Together these leave `offset == riff_end` in every case, so `require(offset == riff_end, "wav_header:riff_size")` can never raise. The docstring still lists the code as a distinct parse outcome.

**Fix:** Remove the check and the code. Alternatively, bound the chunk walk by `riff_end` (`stop <= riff_end`) so that a chunk crossing the RIFF end gets its own code.

### IN-02: The admission docstring overclaims what the hunk lint covers

**File:** `scripts/sh2_audio_game_admission.py:9-13`
**Issue:** The docstring says game-state preservation "is covered by the hunk pins ... and the hunk lint". The lint covers only register destinations (r2 and r8-r15) and mnemonics. It does not cover:
- memory stores, for example `write_word` to the v1.2 record at 0x06020400 or to the command list;
- branches into v1.2 code through `bsr`, `bra` or `jsr`;
- PR or T clobbering;
- whether r0-r7 are live at the hook points.

In this phase, preservation is actually shown by the runtime words 0-6, video and work comparison with v1.2. The manifest's `audio_hunks.rule` ("bound what the inserted code may be") is accurate.

**Fix:** Reword the docstring: pins and lint bound the inserted code's form and register destinations, and the runtime preservation check against v1.2 shows that the game state is unchanged.

### IN-03: The oracle's rule for opposing directions differs from the guest's

**File:** `tests/fixtures/audio-four-cell-game/oracle.py:272, 285`
**Issue:**
- `rules_checkpoints` computes `move = Right_edge - Left_edge`, so opposing *edges* cancel.
- The guest (`program.s:227-253`) cancels on opposing *presses*. When either direction is held while the other is newly pressed, there is no move. The oracle moves.
- The literal schedule never presses both directions, so the vectors are correct. But the docstring claims the rules match the four-cell rules, and an extended schedule would get wrong expected tuples.

**Fix:** Model the guest: when both Left and Right are pressed (`buttons & 12 == 12`) there is no move; otherwise move on the single direction's edge. Alternatively, document that the rule holds only for schedules without opposing-direction overlap.

### IN-04: Admission dict equality accepts bool or float in place of int fields

**File:** `scripts/sh2_audio_game_admission.py:201, 223-233`
**Issue:**
- `== 1` and dict `==` against `CUE_TABLE_RECORD` and `MEMORY_CONTRACT` use Python's numeric equality. A probe set `schema_version: true`, `cue_tables.words: 352.0`, `bytes: 704.0` and `image_capacity_bytes: 65536.0`, and `validate_audio_manifest` admitted the manifest.
- The oracle record has an explicit `type(...) is int` guard (line 232), which shows the intent. That intent is not applied to the other records.

**Fix:** Before comparing, require `type(value) is int` (and not bool) for every integer field. A small `strict_equal` helper that compares types recursively would also work.

### IN-05: The consumer reports API refusals from `vs_instance_advance` as `guest_fault`, with stale fault fields

**File:** `tests/original_audio_game_consumer.c:288-292, 549`
**Issue:**
- An advance can be refused with `VS_INVALID_ARGUMENT`, `VS_LIMIT_EXCEEDED` or `VS_OVERFLOW`. These preserve `last_result`, but `failure` is set to `"guest_fault"` all the same.
- `fail()` then prints the previous successful advance's `fault_kind` and `fault_pc`, usually 0, and does not print the status.
- No runner check depends on this, but the diagnosis would be wrong.

**Fix:** Branch on `status != VS_OK` before the result checks, with `failure = "advance_refused"`, and include `(int)status` in the printed line.

### IN-06: Fragile module path derivation and suffix-based dispatch in the builder

**File:** `scripts/build_sh2_tracer.py:539-543, 1131`
**Issue:**
- `audio_admission(args.fixture).__file__[len(str(ROOT)) + 1:]` assumes that the module was imported from the resolved `ROOT`. A `PYTHONPATH` or symlinked checkout could break that, and the slice would then silently produce a wrong evidence key.
- `fixture.endswith("game")` picks the admission module by name suffix. It fails closed today because of `FIXTURE_SPECS` choices and the identity check, but it is easy to misroute later.

**Fix:** Use `Path(module.__file__).resolve().relative_to(ROOT).as_posix()`. Map fixtures to modules explicitly in `FIXTURE_SPECS`, for example `"admission": "sh2_audio_game_admission"`.

### IN-07: Dead constants, duplicated loader and unbounded control reads

**File:** `tests/fixtures/audio-four-cell-game/oracle.py:31-34`, `tests/original_audio_game_runner.py:132-145`, `tests/audio_oracle_self_check.py:52-65, 151-158, 172`
**Issue:**
- `HERE`, `PROGRAM` and `VECTORS` in the oracle are defined and never used.
- `load_game_oracle` is duplicated almost verbatim between the runner and the self-check (only the interface tuple differs), even though the runner already imports from the self-check.
- `mutated()` and `run_controls` read the oracle and the record with an unbounded `read_bytes()`. The inputs are tracked files that are read bounded earlier, so the risk is low.

**Fix:** Remove the unused constants. Share one `load_game_oracle(path, interface)` function. Use the existing bounded readers in the controls.

### IN-08: Small inaccuracies in the docs

**File:** `docs/original-audio-game.md:15, 50-51, 323-326`
**Issue:**
- Lines 50-51 say the boot hunk "writes the cue record, and finally writes 0x020F". In `program.s:77-85` it writes 0x020F (line 77) and then the cue record (lines 78-85).
- Lines 323-326 list the evidence directories but leave out `patched-table/`, which the runner writes.
- Line 15 says "Every check below is a headless software predicate through the public C API". Several checks run only in Python and never use the C API: the admission lint, the WAV parse, the src scan and the oracle self-check.

**Fix:** Correct the boot order. Add `patched-table` to the directory list. Change line 15 to "headless software predicates; machine observations go through the public C API".

---

_Reviewed: 2026-11-25T15:50:45Z_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard (plus cross-file contract)_
