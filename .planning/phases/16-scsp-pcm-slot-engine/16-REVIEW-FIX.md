---
phase: 16-scsp-pcm-slot-engine
fixed_at: 2026-11-24T04:56:15Z
review_path: .planning/phases/16-scsp-pcm-slot-engine/16-REVIEW.md
iteration: 1
findings_in_scope: 8
fixed: 7
skipped: 1
status: partial
---

# Phase 16: Code Review Fix Report

**Fixed at:** 2026-11-24T04:56:15Z
**Source review:** .planning/phases/16-scsp-pcm-slot-engine/16-REVIEW.md (committed first as `16c8eea`)
**Iteration:** 1

**Summary:**
- Findings in scope: 8. The caller asked for WR-01 to WR-03, IN-01 to IN-03, and IN-04 and IN-05 if trivial.
- Fixed: 7, each in its own local commit on `main`. Nothing was pushed or tagged.
- Skipped: 1 (IN-04).

## Fixed Issues

### WR-01: The `loop_end` row says loop overshoot is never observable

**Files modified:** `docs/audio-profile.md`, `tests/fixtures/audio-slot-cases/oracle.py`, `tests/fixtures/audio-slot-cases/expected-vectors.json`, `tests/audio_profile_contract_runner.py`
**Commit:** 0ba4ee8
**Status:** fixed
**Applied fix:**
- **New row.** Added a `loop_wrap` model-policy row. It states the modular wrap, notes that the validator does not require LEA - LSA to be a multiple of the step, gives the observed indices 0,4,3,2,1,5,4,3, states the loop-off rule pos >= LEA, and cites 16-CONTEXT D-08. A matching entry was added to Unknowns.
- **`loop_end` row.** It no longer claims overshoot is never observable. It now says overshoot is defined by `loop_wrap`.
- **Slot oracle.** `loop_wrap` was added to `POLICY_ROWS`. The cases `loop_step_overshoot` and `loop_off_end_step2` now cite it.
- **Vectors.** I regenerated them with the oracle's `--emit-vectors`. Only those two `policy_rows` lists changed; every stream and script digest is the same.
- **Profile runner.** `loop_wrap` is now required and pinned as `model-policy`, and the `loop_end` note must defer to it. Three new exact-predicate record controls cover this.
- **One-off scratch check.** Every row the slot oracle cites exists in the record in the correct class family.

### WR-02: The oracle lint accepts variants that break the promises in its docstring

**Files modified:** `tests/audio_profile_contract_runner.py`, `tests/audio_slot_contract_runner.py`, `docs/audio-profile.md`
**Commit:** de8a668
**Status:** fixed: requires human verification (judgment on the rule set)
**Applied fix:** I took option (b), extending the lint.
- **argv and writes.** Argv parsing (`parse_args`, `parse_known_args` and the intermixed variants) and `write_text` are allowed only inside the body of the single top-level `main()`. Defaults, decorators and annotations of `main` do not count as its body. `main` may be called only from the `__name__ == '__main__'` guard. Assigning or deleting a dunder name is refused.
- **Refused attributes.** Added `parts`, `with_segments`, `relative_to`, `from_uri`, the filesystem probes, `touch`, `rmdir`, `symlink_to`, `hardlink_to`, `link_to`, `chmod`, `lchmod`, `copy`, `copy_into`, `move` and `move_into`.
- **Call shapes.**
  - `Path.replace` is refused. `.replace` is accepted only as the str/bytes call with at least two arguments.
  - `.open` is accepted only as `.open('rb')`.
  - `pathlib.Path` must be called with exactly one plain positional argument. That refuses the current-directory path `Path()`, starred arguments and aliasing.
- **Reference list.** Added `scsp.c`, `scsp.h`, `headless.c` and `audio_slot_player`.
- **Controls.** 17 new exact-predicate controls: the review's probes verbatim, plus their siblings.
- **Wording.** The docstrings and record line 214 now describe exactly what is checked. They say it is a static lint that follows no values: a path built at run time, or a path relative to the caller's directory, can still evade it. It is not a sandbox.
- **Evidence.**
  - A scratch probe reproduced every bypass the review found, and rejected `read_bytes`, before the fix. After the fix all 38 probes (19 on each oracle) are rejected.
  - Both oracles pass the lint with no change to their source.
  - The diagnostic vector digest equals the baseline, and the slot vector digest equals the post-WR-01 value.
- **Kept narrow.** I dropped `_contract_tests` from the reference list. Breadth-first order would otherwise have made the existing `build_path` control reject on that literal instead of reaching its own `oracle_path_literal` rule.

### WR-03: The installed header omits the profile-5 busy stop rule and the read view

**Files modified:** `include/virtuasaturn/core.h`
**Commit:** 7e8f57c
**Status:** fixed
**Applied fix:** Comments only.
- **Busy stop rule.** Added to the `VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT` enum value and the `vs_instance_advance` comment: a sleeping guest with a PLAYING normal-loop slot never reports a waiting stop, so the advance ends only at its tick budget or a guest fault, and hosts must bound by ticks.
- **Read view.** Added to the `vs_instance_read_memory` comment: profile 5 serves sound RAM and the SCSP guest view at any alignment with no init gate; KYONEX, holes, +400 and the common words read 0; a span crossing a window end is refused and a zero-length read at a window end is admitted.
- **Consistency.** Checked against `src/core.c` (`terminal_waiting`, the read path through `vs_scsp_peek`) and `docs/api-contract.md` D-13, D-15 and D-16; no mismatch found.
- **Check.** A strict `-Wall -Wextra -Wpedantic -Werror` syntax-only compile of the header passes.

### IN-01: An odd RAM address at the SCSP seam indexes past `ram[]`

**Files modified:** `src/scsp.c`, `src/scsp.h`
**Commit:** 9d259cd
**Status:** fixed: requires human verification (new seam condition)
**Applied fix:**
- **Change.** `scsp_classify` now applies fault-table row 1 first: a misaligned word or long is refused as `VS_GUEST_FAULT_DATA_ALIGNMENT`. A byte access keeps row 3.
- **No core-visible change.** The core's only seam store (core.c:1543) and load (core.c:1568) check alignment first, so the new check cannot be reached from the core.
- **Evidence.** A scratch textual-include probe under ASan and UBSan reproduced the review's report on the pre-fix copy ("index 524288 out of bounds" at scsp.c:311). With the fix the same input is refused with the right `fault_address`.

### IN-02: The `sndon_fault` row says profiles 1-4 keep DATA_RANGE

**Files modified:** `docs/audio-profile.md`
**Commit:** 41bdc17
**Status:** fixed
**Applied fix:** The row now says profiles 3 and 4 keep DATA_RANGE, and profiles 1 and 2 do not decode byte stores, so the same instruction is UNKNOWN_OPCODE there. I confirmed this in the core.c decoder (MOV.B and MOV.W stores are gated by `direct_load`, then fall through to the unknown-opcode branch). The runner pins only that the row exists, so no runner change was needed.

### IN-03: qualification.md claims 16 slot-contract rejection controls

**Files modified:** `docs/qualification.md`
**Commit:** 570a583
**Status:** fixed
**Applied fix:** Changed 16 to 15, counted mechanically: 7 `expect_rejected` controls, plus the floor-division and mutated-script controls, plus 6 `PLAYER_REFUSALS` entries. WR-02 added no controls to this runner; its controls live in the profile runner.

### IN-05: The access-contract encoder drops overflow silently, and a refusal check targets a 4-byte buffer

**Files modified:** `tests/audio_access_contract.c`
**Commit:** 135d63b
**Status:** fixed
**Applied fix:**
- **Encoder.** `emit()` and `literal()` now set `encode_bad`, `begin()` clears it, and `finish()` refuses when it is set, matching `fc_emit` and `fc_lit`. A dropped literal was the silent case; word overflow was already caught because `cursor` stops at the limit.
- **Span check.** The oversized-span refusal now reads into a static 0x80004-byte buffer and checks that its leading bytes are unchanged.
- **Evidence.** A scratch probe confirmed that a literal overflow and a word overflow each make `finish()` return 0, and that a normal program still encodes. The TAP count is unchanged at 16.

## Skipped Issues

### IN-04: The slot oracle self-check never runs in CTest, and case policy rows are not checked against the record

**File:** `tests/audio_slot_contract_runner.py:116-131`, `CMakeLists.txt:327-333`
**Reason:** Not trivial, so it is out of the caller's "skip unless trivial" scope. It needs:
- a new `--record` argument in the CTest command;
- a new runner path that captures the oracle's TAP output in-process;
- new exact-predicate controls for both checks.

The WR-01 one-off scratch check already confirmed that every row the slot oracle currently cites exists with the correct class. That observation is not wired into CTest.
**Original issue:** `--self-check` holds the only hand-computed expectations, and no CTest runs it. The slot runner never validates case `policy_rows` and `source_rows` against `docs/audio-profile.md`.

## Verification

All runs were in the main checkout (`workflow.use_worktrees=false`, no worktree), under the AGENTS.md headless boundary: `VS_ENABLE_APPKIT=OFF`, `--fixture-exclude-any '.*'`, and each selection inspected with `ctest -N` first. I ran no installed, native or AppKit tests and did not run `check.sh`/`check.py`.

- **Fresh builds.** I deleted the top-level executables and `libvirtuasaturn.a` in both `build/audio-headless` and `build/audio-headless-san` and rebuilt. The artifacts postdate every edited source.
- **Headless.** `ctest -N --fixture-exclude-any '.*' -E '^(installed_.*|original_game_contract|appkit_.*)$'` listed 29 tests, and all 29 passed (3.08 s).
- **Sanitizer.** The four audio CTests passed in `build/audio-headless-san` with no ASan or UBSan report.
- **Oracles.**
  - `--check-vectors` and `--self-check` pass for both oracles.
  - The diagnostic vector digest is unchanged: `53afc9d1...`.
  - The slot vector digest changed only through WR-01's `policy_rows`: `c48c4810...`.
- **Repository checks.** No stray `__pycache__`, no private paths in the diff, `.planning/REQUIREMENTS.md` untouched, no tags.

A passing check establishes only what it observes. The lint remains a static name-and-shape check, not isolation.

---

_Fixed: 2026-11-24T04:56:15Z_
_Fixer: Claude (gsd-code-fixer)_
_Iteration: 1_
