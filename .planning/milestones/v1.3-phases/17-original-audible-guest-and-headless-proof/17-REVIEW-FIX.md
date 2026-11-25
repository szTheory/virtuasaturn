---
phase: 17-original-audible-guest-and-headless-proof
fixed_at: 2026-11-25T16:04:20Z
review_path: .planning/phases/17-original-audible-guest-and-headless-proof/17-REVIEW.md
iteration: 1
findings_in_scope: 11
fixed: 8
skipped: 3
status: partial
---

# Phase 17: Code Review Fix Report

**Fixed at:** 2026-11-25T16:04:20Z
**Source review:** .planning/phases/17-original-audible-guest-and-headless-proof/17-REVIEW.md (committed as 52d4856)
**Iteration:** 1

**Summary:**
- Findings in scope: 11 (WR-01..WR-03, IN-01..IN-08)
- Fixed: 8 (WR-01, WR-02, WR-03, IN-01, IN-02, IN-03, IN-04, IN-08)
- Skipped: 3 (IN-05, IN-06, IN-07; the orchestrator said to skip them unless trivial)

`workflow.use_worktrees` is `false`, so every edit, build, test and commit ran in
the main checkout on `main`. No worktree was created. Nothing was pushed or tagged.

## Fixed Issues

### WR-01: The lifecycle FIFO check cannot fail, and the stated limit of the lifecycle cases is incomplete

**Status:** fixed: requires human verification
**Files modified:** `tests/original_audio_game_consumer.c`, `tests/original_audio_game_runner.py`, `docs/original-audio-game.md`, `docs/qualification.md`
**Commit:** f7ec627
**Applied fix:**
- **Consumer.** `run_to` without `record` (the lifecycle run to `--at`) now leaves the advance that reaches `--at` undrained. `run.json` gains two fields in `before`:
  - `pending_frames`: the frames produced at 512 ticks per frame, minus the frames drained.
  - `pending_refused`: true when `vs_instance_audio_read` with capacity `pending_frames - 1` is refused with `VS_LIMIT_EXCEEDED`. A refused read preserves the FIFO, so the refusal shows at least that many frames are pending.
- **Runner.** A new `lifecycle_precondition:<case>:pending_frames` requires `0 < pending_frames <= 8` and `pending_refused`. The `frames` precondition becomes drained plus pending equals `tick // 512`. As a result, `stale_state:<case>:drain_frames` and `drain_first_frame_id` now run against a FIFO that held frames.
- **Observed.** Every case had 6 frames pending and the read was refused. Afterwards the drain returned 0 frames from id 0.
  - At 810,000: 1,576 frames drained, 9 of them nonzero, last frame nonzero.
  - At 880,000: 1,712 frames drained, 96 nonzero, last frame zero.
- **New control.** A copy with `pending_refused` false must fail with exactly `lifecycle_precondition:<case>:pending_frames`, which brings the lifecycle controls to 3. No full run was added.
- **Docs.** `original-audio-game.md` (steps 1 and 3, the Sensitivity limit), `qualification.md` (the contract summary and requirement reading 5) and the runner's docstring and pass line now say what the cases observe:
  - The registers read are the guest view. In that view +400 reads 0, so a surviving init gate or MVOL is invisible.
  - With the init gate left set, the boot's 0x0200 store sets MVOL to 0 anyway, so the reruns cannot show it either.
  - Phase 16 `stale_state` covers the init gate: its AUDIO_UNINITIALIZED probe.

**What to verify by hand:**
- `pending_frames` is computed by the consumer from the cadence. The observation from the core is the refused read, which gives a lower bound.
- The docs keep the existing citation that "Phase 16 `stale_state` covers the ENDED slot". Reading `tests/audio_access_contract.c:545-583` shows that case holds a PLAYING slot, not an ENDED one, and its probe faults at tick 2, before any frame renders. It may not observe slot-internal ENDED state after the reset. That citation was not changed or re-verified here.

### WR-02: The main and irregular streams' frames [0, 2048) are never checked

**Status:** fixed
**Files modified:** `tests/original_audio_game_runner.py`, `docs/original-audio-game.md`
**Commit:** 4b28c41
**Applied fix:**
- `match_windows` first requires every frame outside the 16 windows to be zero, failing as `audio_vector_mismatch:outside:<frame>:<L|R>`. For the literal schedule those are frames 0-2047. `classify()` and both partitions go through it.
- The main loop pins each partition's consumer `audio.nonzero_frames` to the cues' total, derived from the vectors (544). A mismatch fails as `audio_nonzero_frames_mismatch:<run>`.
- **New control.** The WAV control `pre_window_burst` (left sample 0x0010 in frames 1800-1899) must fail with exactly `audio_vector_mismatch:outside:1800:L`. There are now 10 WAV controls.
- **Probe.** The reviewer's probe now gets `audio_vector_mismatch:outside:1800:L` from `classify()`, and `match_windows` raises the same code.

### WR-03: The second half of `exact_control` cannot fail (necessity)

**Status:** fixed: requires human verification (a necessity fix that removes code)
**Files modified:** `tests/original_audio_game_runner.py`, `docs/original-audio-game.md`
**Commit:** 7658170
**Applied fix:**
- `exact_control` is deleted, and its 15 call sites call `expect_rejected` directly, so each control action runs once.
- A new `harness_self_test()` runs once at startup. It shows `expect_rejected` refusing a different code (`wrong_control_predicate:<actual>`) and an accepted mutation (`mutation_accepted:<expected>`).
- The docs say each control runs once and that one harness self-test shows both refusals.

### IN-01: `wav_header:riff_size` cannot be reached in `parse_wav`

**Status:** fixed
**Files modified:** `tests/original_audio_game_runner.py`
**Commit:** f753500
**Applied fix:**
- The unreachable check is removed.
- The `parse_wav` docstring notes that a chunk crossing the RIFF end gives one of the existing codes: `wav_truncated` (rule 1) or `wav_trailing_bytes` (rule 2). A probe confirmed both: a RIFF size 4 bytes short gave `wav_trailing_bytes`, and a 2-byte cut gave `wav_truncated`.

### IN-02: The admission docstring overclaims what the hunk lint covers

**Status:** fixed
**Files modified:** `scripts/sh2_audio_game_admission.py`
**Commit:** c3a4267
**Applied fix:**
- The docstring now says the pins and lint bound only the inserted code's form and its register destinations.
- It lists what they do not check: memory stores, branch targets, PR and T, and which of r0-r7 are live at the hook points.
- It says the unchanged game state is shown at runtime, by the runner's comparison with v1.2 (words 0-6, frame ids, video and work totals).

### IN-03: The oracle's rule for opposing directions differs from the guest's

**Status:** fixed (as a docs note; the oracle is unchanged)
**Files modified:** `docs/original-audio-game.md`
**Commit:** 2c7e66a
**Applied fix:**
- A short note says the oracle cancels opposing direction *edges*, while the guest cancels opposing *presses*.
- No literal schedule step holds Left and Right together: no button value has both bits 4 and 8, which was checked. The vectors are therefore unaffected.
- A schedule that holds both would need the guest's rule in the oracle.

### IN-04: Admission dict equality accepts bool or float in place of int fields

**Status:** fixed
**Files modified:** `scripts/sh2_audio_game_admission.py`, `tests/original_audio_game_runner.py`, `docs/original-audio-game.md`, `docs/audio-profile.md`
**Commit:** 04062c7
**Applied fix:**
- **Helper.** A recursive `same()` requires equal types at every level.
- **Where it applies.** It guards `schema_version`, the memory contract, the cue-table record and the oracle record. For the oracle record it replaces the cadence-only type guard.
- **New controls.** Each must fail with exactly the existing code for its record:
  - `reject_audio_game_manifest_identity_bool`: `schema_version` true.
  - `reject_audio_game_memory_contract_float`: `image_capacity_bytes` 65536.0.
  - `reject_audio_game_cue_table_record_float`: `words` 352.0.
- **Control list and docs.** The build evidence now lists 44 controls (it was 41), and the runner's `REQUIRED_ADMISSION_CONTROLS` requires that exact list. The doc counts are updated: 44 total and 37 `reject_audio_game_*`.
- **Probe.** All four of the reviewer's mutations are now refused. `words` 352.0 is refused by its new control. A scratch probe refused `schema_version` true, `bytes` 704.0 and `image_capacity_bytes` 65536.0, plus oracle `cadence` 512.0, with the expected code for each.
- **Image identity.** `program.bin` is unchanged (`0fad450b...`, 9,024 bytes).

### IN-08: Small inaccuracies in the docs

**Status:** fixed
**Files modified:** `docs/original-audio-game.md`
**Commit:** e97cefa
**Applied fix:**
- The boot order is corrected: 0x020F (MVOL Fh) is written before the cue record.
- The evidence directory list now names `lifecycle-reference`, the three `lifecycle-<case>` runs and `patched-table`.
- Line 15 now reads: headless software predicates; machine observations go through the public C API, while the admission lint, the WAV parse, the src scan and the oracle self-check run in Python only.

## Skipped Issues

### IN-05: The consumer reports API refusals from `vs_instance_advance` as `guest_fault`, with stale fault fields

**File:** `tests/original_audio_game_consumer.c:288-292, 549`
**Reason:** skipped: the orchestrator said to skip it unless trivial. The fix adds a failure name and a status field to the consumer's failure line. It affects diagnosis only, and no runner check depends on it.
**Original issue:** Advance refusals (`VS_INVALID_ARGUMENT`, `VS_LIMIT_EXCEEDED`, `VS_OVERFLOW`) are reported as `guest_fault`, with the previous result's fault fields and no status.

### IN-06: Fragile module path derivation and suffix-based dispatch in the builder

**File:** `scripts/build_sh2_tracer.py:539-543, 1131`
**Reason:** skipped: not trivial. It changes the builder, which has a 64 KiB source bound (now 63,003 bytes), and its fixture-to-module mapping. It currently fails closed.
**Original issue:** `__file__[len(str(ROOT)) + 1:]` assumes the module was imported from the resolved ROOT, and `fixture.endswith("game")` picks the admission module by name.

### IN-07: Dead constants, duplicated loader and unbounded control reads

**File:** `tests/fixtures/audio-four-cell-game/oracle.py:31-34`, `tests/original_audio_game_runner.py:132-145`, `tests/audio_oracle_self_check.py:52-65, 151-158, 172`
**Reason:** skipped: not trivial. Removing the dead constants would edit the oracle, which this pass leaves unchanged. Sharing the loader and bounding the reads are refactors across two runners.
**Original issue:** `HERE`, `PROGRAM` and `VECTORS` are unused in the oracle; `load_game_oracle` is duplicated; `mutated()` and `run_controls` read with unbounded `read_bytes()`.

## Verification

All of it ran in the main checkout (`<project-root>`, `main`); no worktree was used.

**Headless boundary.**
- Both trees are configured with `VS_ENABLE_APPKIT=OFF`.
- Every ctest call used `--fixture-exclude-any '.*'`.
- `ctest -N ... -E '^(installed_.*|original_game_contract|appkit_.*)$'` listed 31 tests in both trees, with no `installed_*`, `original_game_contract` or `appkit_*` name.
- No native or AppKit app, `scripts/check.sh` or `scripts/check.py` was run.

**Per fix.**
- A Python AST parse of each edited Python file.
- A rebuild of the edited target. The consumer binary was deleted before rebuilding. The fixture rebuilt with its self-test after each admission edit: "negative admission controls: 44 passed".
- A rerun of `original_audio_game_contract`. After the IN-04 docs edit, `audio_profile_contract` and `audio_oracle_self_check` were also rerun, because both read `docs/audio-profile.md`. All passed.

**Headless suite** (`build/audio-headless`, Debug): 31/31 passed, 9.95 s wall, 0 `***Failed`. original_audio_game_contract took 1.10 s and audio_oracle_self_check 0.31 s.

**Sanitizer suite** (`build/audio-headless-san`, `VS_ENABLE_SANITIZERS=ON`, AppKit off):
- The stale consumer binary was deleted and the tree rebuilt in 1.14 s. The fixture was regenerated with 44 controls and the same `0fad450b...` image. The library was unchanged because `src/` is unchanged.
- ctest stage: 31/31 passed in **35.27 s wall** (limit 45 s). Load average was 6.1 to 7.5.
- original_audio_game_contract took 5.22 s (5.59 s in the 17-05 run 2).
- There was no `***Failed`, `ERROR: AddressSanitizer` or `runtime error:` line.

**Protected paths.**
- `git diff 57d87c0 -- src include .planning/REQUIREMENTS.md scripts/check.py tests/fixtures` is empty. The oracles, the vectors (so their digests) and the manifests are unchanged.
- There is no `__pycache__` under `scripts/` or `tests/`.

---

_Fixed: 2026-11-25T16:04:20Z_
_Fixer: Claude (gsd-code-fixer)_
_Iteration: 1_
