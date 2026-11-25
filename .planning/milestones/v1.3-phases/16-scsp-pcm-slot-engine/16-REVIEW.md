---
phase: 16-scsp-pcm-slot-engine
reviewed: 2026-11-24T04:37:28Z
depth: standard
files_reviewed: 23
files_reviewed_list:
  - include/virtuasaturn/core.h
  - src/core.c
  - src/scsp.c
  - src/scsp.h
  - src/headless.c
  - CMakeLists.txt
  - scripts/check.py
  - scripts/sh2_audio_admission.py
  - tests/audio_access_contract.c
  - tests/audio_fault_contract.c
  - tests/audio_profile_contract.c
  - tests/audio_profile_contract_runner.py
  - tests/audio_slot_contract_runner.py
  - tests/audio_slot_player.c
  - tests/execution_overflow.c
  - tests/fixtures/audio-diagnostic/oracle.py
  - tests/fixtures/audio-diagnostic/manifest.json
  - tests/fixtures/audio-diagnostic/expected-vectors.json
  - tests/fixtures/audio-slot-cases/oracle.py
  - tests/fixtures/audio-slot-cases/expected-vectors.json
  - docs/audio-profile.md
  - docs/api-contract.md
  - docs/qualification.md
findings:
  critical: 0
  warning: 3
  info: 5
  total: 8
  necessity: 0
status: issues_found
---

# Phase 16: Code Review Report

**Reviewed:** 2026-11-24T04:37:28Z
**Depth:** standard, plus the cross-file contract (core.h, core.c, scsp.c/.h, tests, oracles)
**Files Reviewed:** 23 (scope `git diff 2af5861..HEAD`, `.planning/` excluded; HEAD `862fdbd`)
**Status:** issues_found

## Summary

**Engine and core hooks: no blocker found.** I traced every guest-controlled index and checked each one:

- **Sound RAM and register file.** `scsp_classify` gates every write and read. Word alignment is already enforced by `step_cpu`. `ram + 1` stays below 0x80000, the slot index stays below 32 and the word index stays below 12.
- **Sample reads.** Every sample read in `scsp_sample` is masked.
- **Validator range check.** `SA + LEA*bytes` fits easily in 32 bits (at most 0x11FFFD).
- **Position math.** `pos + step` is at most 0xFFFF + 128, so it cannot overflow.
- **Gain.** The largest shift is 15 + 6 + 7 = 28, and the gain is a C division, so a negative sample never meets a right shift.
- **Mix.** The 32-slot int32 sum is at most 2^20 in magnitude.

Behaviour also matches the record:

- **KYONEX.** It is all-or-nothing. A refusal restores the staged `+00` word.
- **Fault table.** Rows 1-9 fire in the documented order (alignment, range, width, hole, init gate, common words, +400 value, KYONEX, SNDON).
- **Faulting tick.** It still advances the frame clock.
- **Busy flag.** It keeps a SLEEP running only while a slot is PLAYING. Each advance is still capped by its tick budget and the `VS_NOT_READY` FIFO preflight.
- **Unchanged areas.** Reset and load clear the SCSP on profile 5 only. The enum is appended at 13-16. The `data_access_fault` rename leaves profile-4 reports unchanged: same kind, and the same address, because `graphics_register_write` passes the accessed address. `test_skip_mask` has no production writer.

**Builds and runs.**

- I built `VS_ENABLE_APPKIT=OFF` with `-fsanitize=address,undefined` in the scratchpad. `ctest -N` listed exactly 4 tests, and all 4 audio CTests passed (`--fixture-exclude-any '.*'`).
- The slot oracle's `--self-check` (6/6) and `--check-vectors` both pass.
- A textual-include probe confirmed one point: the SCSP seam itself does not refuse an odd RAM address. The core never passes one (IN-01).

**What the findings are about.** They cover two record and documentation statements that contradict the engine, an oracle lint that enforces less than its docstring says, and gaps in the installed header and in test wiring.

**Rights and privacy.** The diff has no private paths, personal names or reproduced manual text. SEGA material is cited and paraphrased.

**Necessity pass.** I read the necessity rubric. I found no necessity finding:
- The remaining guards cover a trust or seam boundary: `scsp_classify`'s window check protects the externally linked seam.
- Others support the documented test seam: masked `lsa >= lea` and OCT 8-15.
- The rest are Phase 15 dispositions, such as the unreachable FIFO-full guard.

## Narrative Findings (AI reviewer)

## Warnings

### WR-01: The AUD-15 `loop_end` row says loop overshoot is never observable, but the engine accepts it, the tests check it, and the wrap rule has no record row

**File:** `docs/audio-profile.md:54`, `src/scsp.c:160-170`, `tests/fixtures/audio-slot-cases/oracle.py:571-572`, `tests/audio_access_contract.c:696`
**Issue:**
- **The claim.** Phase 16 edited the `loop_end` row (class `inference`) and kept the sentence "loop lengths stay multiples of the step so overshoot is never observable".
- **The engine.** The validator does not require `(LEA - LSA) % step == 0`. `scsp_advance` defines overshoot by "exact modular arithmetic" (`pos = lsa + (pos - lsa) % (lea - lsa)`). 16-CONTEXT.md:28 records this as a decision that would be costly to reverse.
- **The tests.** Two suites observe the wrap:
  - `audio_slot_contract` case `loop_step_overshoot` (LSA 1, LEA 6, step 4, expects indices 0,4,3,2,1,5,4,3);
  - `audio_access_contract` `pitch_steps` row 3 (the same indices).
- **The citation.** That oracle case cites `loop_end`, an inference row whose text says the case cannot happen.

So the record states something false about the model, and a model-policy choice has no `model-policy` row. AGENTS.md requires policy, inference and source facts to stay separate.

**Fix:**
1. In `loop_end`, replace the stale sentence with "overshoot past LEA is defined by `loop_wrap`".
2. Add a row along these lines:
   ```
   | `loop_wrap` | model-policy | project policy | A normal loop whose position passes LEA wraps to LSA + (pos - LSA) mod (LEA - LSA), so step overshoot is defined and observable; loop-off ends once pos >= LEA. Hardware overshoot behavior is not stated (M p04_21). | project record |
   ```
3. Add it to the slot oracle's `POLICY_ROWS` and to the `policy_rows` of the `loop_step_overshoot` case.
4. Add a matching entry to `## Unknowns`, and optionally a `PINNED_CLASSES` pin in the profile runner.

### WR-02: The oracle lint accepts variants that break the specific promises in its docstring, and Phase 16 relies on it for a second oracle

**File:** `tests/audio_profile_contract_runner.py:8-11, 39-59, 250-303`, `tests/audio_slot_contract_runner.py:4-6, 82-94`, `docs/audio-profile.md:212`
**Issue:**
- **The promises.** The runner docstring says the lint allows "no dynamic code, reflection, open() or path step above the oracle's own directory". The record (line 212) repeats "no ... `open()` or core/build path literals".
- **Phase 16 reuse.** The new slot runner reuses `check_oracle_source` "unchanged" for a 39 KB oracle.
- **Probe results.** I ran the real `check_oracle_source` against the slot oracle with one line appended. It **accepted** each of these:
  - `pathlib.Path(argparse.ArgumentParser().parse_known_args()[1][1]).open('rb').read()`. `sys.argv` is deliberately refused, but argparse hands the oracle the runner's own argv, including the build-tree `--player` path. No string assembly is needed to open a build output.
  - `pathlib.Path(*pathlib.Path(__file__).resolve().parent.parts[:-3])`. This reaches the repository root with no literal, although `.parent` chains, `parents`, `anchor` and `root` are refused.
  - `pathlib.Path(p).write_text(...)`, `.touch()`, `.rmdir()` and `.replace()`. The lint refuses their siblings `write_bytes`, `unlink`, `rename` and `mkdir`, so the deny-list is inconsistent.
  - `'scsp.c'` as a literal. The Phase 16 engine lives in `src/scsp.c`, but `ORACLE_REFERENCES` has no `scsp` entry. The Phase 15 WR-03 fix list named `scsp`.
- **Control.** As expected, `read_bytes` was rejected.

The "not a sandbox" disclaimer covers names assembled at run time, but the first and third variants assemble nothing. Under AGENTS.md a check establishes only what it observes, and this one observes less than its docstring promises.

**Fix:** Choose one of these:
- **(a) Isolate the oracles.** Run both oracles out of process with `python3 -I`, an empty working directory and no inherited argv. Pass the case ids in and receive JSON on stdout. This is the "real guarantee" route from Phase 15 WR-03.
- **(b) Extend the lint and narrow the wording:**
  - add `parse_args`, `parse_known_args`, `parts`, `write_text`, `touch`, `rmdir`, `replace`, `symlink_to` and `hardlink_to` to the refused attributes, but allow them inside `main()` only (the oracles use `Path.open` and `write_text` there);
  - add `scsp` to `ORACLE_REFERENCES`;
  - reword the docstring and record to "no builtin `open()`; file APIs only in `main()`".

### WR-03: The installed header does not mention the Phase 16 change that a looping slot blocks the waiting stop, or the profile-5 host read view

**File:** `include/virtuasaturn/core.h:89`, `include/virtuasaturn/core.h:367-385`
**Issue:**
- **What changed.** Since Phase 16, profile 5 never reports `VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT` while any slot is PLAYING. A guest that SLEEPs with a normal-loop slot therefore returns `BUDGET_EXHAUSTED` forever (`check_busy_waiting`, `audio_access_contract.c:827-859`).
- **Where it is documented.** The rule is stated only in `docs/api-contract.md` (D-13) and in the private `src/scsp.h:98-100`.
- **The header.** Its `vs_instance_advance` comment is all an installed consumer sees, and it still describes only the budget cap and `VS_NOT_READY`. The enum value at line 89 has no comment. A host written from the header that advances "until waiting" will never stop on such a guest.
- **The read view.** The `vs_instance_read_memory` comment likewise omits the profile-5 behaviour: sound RAM and registers are served at any alignment with no init gate, and write-only, hole and common words read 0.
- **Precedent.** The Phase 15 review fixed this same gap class (WR-04) for the cadence fields.

**Fix:** Add to the `vs_instance_advance` comment:
```c
 * Profile 5: while any SCSP slot is PLAYING, a sleeping guest keeps consuming
 * ticks and producing frames; WAITING_FOR_INTERRUPT is reported only once no
 * slot plays (a normal-loop slot never ends), so bound every loop by ticks.
```
Add one sentence to the `vs_instance_read_memory` comment covering the profile-5 SCSP windows: any alignment, no init gate, write-only, hole and common words read 0, and a span crossing a window end is refused.

## Info

### IN-01: The SCSP seam relies on its caller for alignment; an odd RAM address indexes one byte past `ram[]`

**File:** `src/scsp.c:309-312`, `src/scsp.c:340-341`, `src/scsp.h:105-107`
**Issue:** `scsp_classify` checks fault rows 3-7 but not row 1. With address 0x25A7FFFF, `vs_scsp_write16` writes `s->ram[0x80000]` and `vs_scsp_read16` reads it. UBSan reports "index 524288 out of bounds for type 'uint8_t[524288]'" at `scsp.c:311` (textual-include probe). The core cannot reach this, because `step_cpu` checks alignment first and the header states that precondition. However, the functions have external linkage in the installed archive, and the "every RAM index is masked" comment (line 148) applies only to `scsp_sample`.
**Fix:** In `scsp_classify`, return `VS_GUEST_FAULT_DATA_ALIGNMENT` when `address & 1U`, or index `(ram + 1U) & SCSP_RAM_MASK`. Either keeps the seam memory-safe for any input.

### IN-02: The `sndon_fault` row says profiles 1-4 keep DATA_RANGE, but profiles 1-2 cannot execute a byte store

**File:** `docs/audio-profile.md:83`, `src/core.c:1537-1539`
**Issue:** MOV.B and MOV.W stores (`0x2nm0` and `0x2nm1`) are decoded only for direct-load profiles. On profiles 1 and 2, a byte store of 0x06 to COMREG is `VS_GUEST_FAULT_UNKNOWN_OPCODE`, not DATA_RANGE. `docs/api-contract.md` correctly says "Profiles 3 and 4"; the record row says "Profiles 1-4".
**Fix:** Change the row to "Profiles 3 and 4 keep DATA_RANGE for those stores; profiles 1 and 2 do not decode byte stores."

### IN-03: qualification.md claims 16 slot-contract rejection controls; the runner has 15

**File:** `docs/qualification.md:822`, `tests/audio_slot_contract_runner.py:228-290`
**Issue:** The runner has:
- 2 stream controls (flipped value, dropped line);
- 4 vector controls (window, duplicate key, size, NaN);
- 2 oracle controls (floor division, `import ctypes`);
- 1 mutated script;
- 6 player refusals.

That is 15, and the 16-06 summary lists the same 15.
**Fix:** Change the count to 15, or add the missing control.

### IN-04: The slot oracle's literal self-check never runs in CTest, and case policy rows are not checked against the record

**File:** `tests/fixtures/audio-slot-cases/oracle.py:878-895`, `CMakeLists.txt:327-333`, `tests/audio_slot_contract_runner.py:116-131`
**Issue:**
- **Self-check.** `--self-check` holds the only hand-computed expectations that do not come from the same formula code (for example `trunc16 == [-1,-2,0,-16383,1,16383]` and the `latch_rule` frames). No CTest runs it, so an oracle change made together with regenerated vectors would pass `audio_slot_contract` without that cross-check.
- **Policy rows.** The slot runner never validates the cases' `policy_rows` and `source_rows` against `docs/audio-profile.md` classes, although the profile runner does this for the diagnostic `SCENARIO` (`audio_profile_contract_runner.py:457-459`). That is why WR-01's mis-citation went unnoticed.

**Fix:**
- Call `oracle.self_check()` from `audio_slot_contract_runner.main`, requiring exit 0 with the TAP output captured, or register a separate CTest.
- Pass `--record` to the slot runner and require each cited row to exist, with policy rows in `{model-policy, inference}` and source rows in the source classes.

### IN-05: The `audio_access_contract` encoder silently drops overflowing words, and one refusal check targets a 4-byte stack buffer

**File:** `tests/audio_access_contract.c:30-38`, `tests/audio_access_contract.c:425`
**Issue:**
- **Silent drops.** `emit()` and `literal()` return without marking anything when `words[1024]` or `literals[256]` fill. A dropped `MOV.L` shifts the program, and `finish()` does not detect it. `audio_fault_contract` sets `fc_bad` for the same condition. Current programs stay well under the limits (the largest uses about 85 literals), so this is latent.
- **Stack buffer.** `check_host_read` passes size 0x80004 with the 4-byte stack array `b`. If the span check regressed, the call would overwrite the stack instead of failing cleanly; only a sanitizer build would show it.

**Fix:** Add a `bad` flag set by `emit()` and `literal()` and checked in `finish()`, as `fc_emit` and `fc_lit` do. Use a static 0x80004-byte buffer, or a NULL-destination probe, for the oversized-span refusal.

---

_Reviewed: 2026-11-24T04:37:28Z_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_
