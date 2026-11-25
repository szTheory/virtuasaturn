---
phase: 15-audio-profile-stream-seam-and-oracle-provenance
reviewed: 2026-11-24T00:42:14Z
depth: standard
files_reviewed: 24
files_reviewed_list:
  - include/virtuasaturn/core.h
  - src/core.c
  - src/scsp.c
  - src/scsp.h
  - CMakeLists.txt
  - scripts/build_sh2_tracer.py
  - scripts/sh2_audio_admission.py
  - scripts/check.py
  - tests/audio_profile_contract.c
  - tests/audio_profile_contract_runner.py
  - tests/fixtures/audio-diagnostic/oracle.py
  - tests/fixtures/audio-diagnostic/program.s
  - tests/fixtures/audio-diagnostic/manifest.json
  - tests/fixtures/audio-diagnostic/expected-vectors.json
  - tests/graphics_profile_contract.c
  - tests/graphics_work_overflow.c
  - tests/profile_contract.c
  - tests/execution_overflow.c
  - tests/smpc_contract.c
  - tests/installed_consumer.py
  - docs/audio-profile.md
  - docs/api-contract.md
  - docs/libfuturo-fit.md
  - docs/qualification.md
findings:
  critical: 0
  warning: 5
  info: 5
  total: 10
  necessity: 2
status: issues_found
---

# Phase 15: Code Review Report

**Reviewed:** 2026-11-24T00:42:14Z
**Depth:** standard (per-file, plus the core.h / core.c / scsp.c contract)
**Files Reviewed:** 24
**Status:** issues_found

## Summary

Scope is `git diff 413106b..HEAD` with `.planning` excluded: 24 files. I checked every claim below against current source. The bypass and edge-case claims were also confirmed with throwaway headless probes in the session scratchpad. The probes compiled `src/core.c` and `src/scsp.c` under ASan/UBSan, ran a Python harness against `check_oracle_source`, and ran `oracle.py --self-check` (it passed). No native, AppKit or CTest run was made, and no source file was modified.

**Checked and found correct.** These seam properties hold under review:

- **`vs_instance_audio_read` checks.**
  - It runs the NULL check, then the profile check, then the overlap check, then the capacity check. The overlap check happens before any read of machine state.
  - `capacity_frames` is capped at 256 before the multiply by 4, so that product cannot overflow.
  - Every refusal happens before `scsp_drain` and before `*out_info` is written.
  - The bytes written (`pending * 4`) never exceed the overlap-checked range or `capacity_frames`.
- **Advance preflight.** It is `count + (carry + budget) / 512 > 256`. The budget is already capped at 4096, so the uint64 sum cannot wrap here. The check runs after `VS_LIMIT_EXCEEDED` and every `VS_OVERFLOW` check, and before the first mutation (`last_device_units = 0`).
  - Frames produced in one call are exactly `floor((carry + consumed) / 512)`, which is at most the preflight bound, so the FIFO cannot overflow.
- **`scsp_tick` placement.**
  - It runs once per consumed tick, right after `++diagnostic_ticks`, and still runs on the faulting tick.
  - The NO_IMAGE, sticky-fault and entry-WAITING paths consume no ticks and produce no frames. The invariant `produced == floor(diagnostic_ticks / 512)` holds.
- **Reset and load.** `clear_execution_state` (`core.c:502`) clears the carry and the FIFO on reset and on every load: `load`, `load_direct` and `load_shared`.
- **Predicate conversion.**
  - No `== VS_PROFILE_DIRECT_LOAD_GRAPHICS` comparison remains in `core.c`.
  - All 13 graphics-predicate sites and the `is_direct_load_profile` chain now include profile 5.
  - Profile 1–4 behavior is unchanged: profile 4 gets `audio_available = 0`, and `scsp_busy` always returns 0.
  - `src/host` is out of scope and still refuses profile 5.
- **Enum additions.** `VS_PROFILE_DIRECT_LOAD_AUDIO = 5` and `VS_AUDIO_FORMAT_S16 = 1` were appended without renumbering. `vs_audio_capability_info` is unchanged.
- **Textual-include tests.** The only file-scope static in `scsp.c` is `scsp_push_idle`. No test file defines a `scsp_*` or `SCSP_*` name.

**Python, rights and docs.**
- The admission and runner scripts use bounded reads, JSON parsing that rejects duplicate keys and non-finite numbers, and list-form `Popen` with no shell.
- I found no protected content, private paths or personal names. SEGA manual material is cited and paraphrased; the only quoted text is short tokens such as the "25B0040H" typo.
- The bit layouts in the manifest's register-write labels match the recorded `slot_bit_positions` inference.

**Concerns** (all WARNING; there are no BLOCKERs):
- `src/scsp.c` adds unprefixed global `scsp_*` symbols to the installed archive.
- The safety of the drain's overlap check depends on a constant relationship that nothing asserts.
- The oracle "independence" check is a syntax lint that is easy to get around, but the record lists it as machine-checked.
- The public header does not say what unit `cadence_numerator`/`cadence_denominator` use, and the value 512/1 reads like a rate.

## Warnings

### WR-01: Unprefixed global `scsp_*` symbols are now exported from the installed static library

**File:** `CMakeLists.txt:26`, `src/scsp.h:4`, `src/scsp.h:21-30`, `src/scsp.c:21-65`
**Issue:** Before this phase, every symbol `libvirtuasaturn.a` exported used the `vs_` prefix. `nm -g build/audio-headless/libvirtuasaturn.a` now also lists `_scsp_reset`, `_scsp_tick`, `_scsp_would_overflow`, `_scsp_pending`, `_scsp_first_frame_id`, `_scsp_drain` and `_scsp_busy`. `scsp.h` says "Private SCSP seam for profile 5; not installed": the header is private, but its functions have external linkage in an installed archive. "SCSP" is a common module name in Saturn emulator code. A consumer that links another core or its own audio module with a `scsp_reset` or `scsp_tick` would get a duplicate-symbol link error, or silently bind to the wrong definition depending on archive order. That risk matters for the LibFuturo multi-core host this project is evaluating.
**Fix:** Give the private seam a reserved project prefix, so that only the `vs_` public API carries unprefixed-looking names:
```c
/* src/scsp.h */
void vs__scsp_reset(vs_scsp *s);
void vs__scsp_tick(vs_scsp *s);
int vs__scsp_would_overflow(const vs_scsp *s, uint64_t tick_budget);
/* ... same for pending, first_frame_id, drain, busy; update core.c call sites */
```
Another option is to define the seam as `static inline` functions in `scsp.h`, so it adds no external symbols at all. The three textual-include tests would keep working. Consider adding an installed-package check that fails on any exported symbol without the `vs_` prefix (`nm -g --defined-only | grep -v ' _\?vs_'`).

### WR-02: The drain's overlap check is sized by `READ_FRAMES_PER_CALL`, but the write is sized by the FIFO count, and nothing ties the two together

**File:** `src/core.c:766-777`, `src/scsp.c:11-19`, `src/scsp.c:50-59`, `include/virtuasaturn/core.h:38-40`
**Issue:** `vs_instance_audio_read` checks overlap for `min(capacity_frames, VS_AUDIO_READ_FRAMES_PER_CALL) * 4` bytes. `scsp_drain` then writes `count * 4` bytes, where `count` can reach `VS_AUDIO_FIFO_FRAMES`. The check covers the write only because both constants are 256 today. If a later phase enlarges the FIFO for host pacing, a read with `capacity_frames >= pending > 256` would pass the overlap check but write past the checked range. `out_info` could then sit inside the samples, and `*out_info = info` would corrupt them. That breaks the documented disjointness rule and the `read_frames_per_call` limit. Neither `scsp_push_idle` nor `scsp_drain` checks `count` locally either. Both rely entirely on the `vs_instance_advance` preflight, so a future second caller of `scsp_tick` would overwrite the ring and drain more than 256 frames with no warning.
**Fix:** State the invariant in the build and size the check by what can actually be written:
```c
/* src/core.c, near vs_instance_audio_read */
_Static_assert(VS_AUDIO_FIFO_FRAMES <= VS_AUDIO_READ_FRAMES_PER_CALL,
               "all-or-nothing drain must fit one read call");
...
checked_frames = capacity_frames < (size_t)VS_AUDIO_FIFO_FRAMES ?
    capacity_frames : (size_t)VS_AUDIO_FIFO_FRAMES;
```
Optionally, make `scsp_push_idle` refuse to push when `count == SCSP_FIFO_FRAMES` (or assert in debug builds) instead of wrapping.

### WR-03: The oracle "independence" scan is a syntax lint that is easy to get around, but the record lists it as a machine-checked guarantee

**File:** `tests/audio_profile_contract_runner.py:33-35`, `tests/audio_profile_contract_runner.py:178-215`, `docs/audio-profile.md:145`
**Issue:** `check_oracle_source` blocks only these things:
- import statements outside `{argparse, hashlib, json, pathlib, sys}`;
- the names or attributes `__import__`, `exec`, `eval` and `compile`;
- string constants that contain `libvirtuasaturn`, `virtuasaturn-headless` or `build/`.

The oracle then runs in the runner's own process, where `subprocess` is already loaded through `interaction_record`. A scratch harness ran the real `check_oracle_source` against four oracle variants, and it **accepted** all four:
- `open('include/virtuasaturn/core.h').read()`;
- `pathlib.Path('build') / 'audio-headless' / 'audio_profile_contract_tests'`;
- `sys.modules.get('subprocess')`;
- `getattr(__builtins__, '__imp' + 'ort__')`.

So nothing stops the oracle from reading core sources or build outputs, which is exactly the coupling "core output never supplies an expectation" is meant to exclude. The `docs/audio-profile.md:145` row and the runner docstring (line 7, "proves") present this as stronger evidence than it is. Under AGENTS.md, a check establishes only what it observes.
**Fix:** Either narrow the claim or strengthen the check, preferably both:
- Add `open`, `getattr`, `setattr`, `globals`, `vars`, `__builtins__` and `breakpoint` to the forbidden names, and `modules` to the forbidden attributes.
- Add `include/`, `src/`, `core.h`, `core.c` and `scsp` to `ORACLE_REFERENCES`, and reject any `Path(...)` or `/` join whose first literal part is `build`.
- Reword the docstring and record row to "lints the oracle for static imports and core/build references", not "proves independence".
- For a real guarantee, run the oracle's functions in a `python3 -I` child process with an empty working directory and no inherited modules, passing data through stdin and stdout.

### WR-04: The installed header does not say what unit `cadence_numerator`/`cadence_denominator` use, and profile 5 puts ticks per frame there

**File:** `include/virtuasaturn/core.h:236-242`, `src/core.c:717-724`
**Issue:** `vs_audio_capability` now reports `cadence_numerator = 512, cadence_denominator = 1` for profile 5. That means "512 synthetic ticks per frame", which is the inverse of the usual reading of a cadence or rate ratio (frames per unit time). The only place this is explained is `docs/api-contract.md:30`. The installed header, which is all an installed consumer sees, has no comment on the fields. A host that reads `numerator/denominator` as frames per tick would compute 512 frames per tick, a 262144× error, and size its buffers or pacing from that. The profile-info struct avoids the ambiguity with its explicit `ticks_per_frame` field. The capability struct has nothing equivalent.
**Fix:** Document the unit where the struct is declared:
```c
typedef struct {
    uint32_t available;
    vs_audio_format format;
    uint32_t channels;
    /* Synthetic ticks per frame as numerator/denominator (profile 5: 512/1);
     * not a sample rate. Zero when unavailable. */
    uint32_t cadence_numerator;
    uint32_t cadence_denominator;
} vs_audio_capability_info;
```

### WR-05: Generality without instantiation — the FIFO ring `head` is always 0

**File:** `src/scsp.h:17`, `src/scsp.c:13`, `src/scsp.c:53`, `src/scsp.c:57`
**Category:** necessity
**Issue:** `head` is written only by `memset` in `scsp_reset` (`scsp.c:23`) and by `s->head = 0` in `scsp_drain` (`scsp.c:57`). Nothing ever increments it. The only consumer, `vs_instance_audio_read` (`core.c:773-776`), is all-or-nothing by contract, which `core.h:397` documents and `check_drain_refusals` tests: it either refuses or drains every pending frame. A partial drain, the only thing that would move `head`, cannot happen. As a result, `(head + count) % 256` and `(head + i) % 256` always equal `count` and `i`. The "ring FIFO" in `scsp.h:12` is really a linear buffer, and the modulo suggests wrap behavior that the code never exercises or tests.
**Fix:** Drop `head` and index linearly (`s->fifo[s->count]`, `s->fifo[i]`). If you want to keep it for a planned partial-drain API, add a comment naming the phase that will use it.

## Info

### IN-01: `scsp_would_overflow` relies on the caller to cap the budget; the sum can wrap for budgets near `UINT64_MAX`

**File:** `src/scsp.c:33-38`
**Issue:** `(uint64_t)s->carry + tick_budget` wraps when `tick_budget > UINT64_MAX - 511`, and a wrapped sum makes a huge request look as if it fits. The only caller (`core.c:1598`) checks the budget against 4096 first, which the comment acknowledges. Nothing in the function itself enforces that.
**Fix:** `if (tick_budget > VS_DIRECT_LOAD_TICKS_PER_CALL) return 1;` at the top of the function, or a debug assert.

### IN-02: Zero-capacity overlap handling is inconsistent

**File:** `src/core.c:767-772`, `src/core.c:413-427`
**Issue:** With `capacity_frames == 0` and an empty FIFO, a probe confirmed two different results. `destination == (int16_t *)out_info` returns `VS_OK` and then writes `out_info` over the address the caller passed as the destination. `destination == (char *)out_info + 2` returns `VS_INVALID_ARGUMENT`. Neither is unsafe, since a zero-byte destination is never written. It is still an odd edge of the "destination untouched" promise.
**Fix:** Either treat a zero-length destination as never overlapping (skip the check when `checked_frames == 0`), or document that an empty range at a pointer inside `out_info` is refused.

### IN-03: Phantom requirement — `scsp_busy` is a constant 0 and is also evaluated for profile 4

**File:** `src/scsp.c:61-65`, `src/core.c:1570-1572`
**Category:** necessity
**Issue:** `scsp_busy` always returns 0 and is labeled a Phase 16 seam. `terminal_waiting` calls it for every graphics profile, including profile 4, where the SCSP state never ticks. It runs but guards against nothing in this phase. Whether Phase 16 will need it for profile 4 is a judgment call, so this is Info.
**Fix:** Gate the call with `is_audio_profile(...)`, or leave it with a comment that profile 4 always sees 0.

### IN-04: The oracle docstring has drifted from its behavior and its callers

**File:** `tests/fixtures/audio-diagnostic/oracle.py:8-15`
**Issue:**
- The docstring says the oracle "reads only the fixture files named on its command line". But `--self-check` (lines 752 and 695-703) takes no paths and reads `HERE/program.s` and `HERE/expected-vectors.json`.
- It lists the runner's calls as `frames_for_ticks`, `first_sounding_frame`, `build_vectors`, `program_block` and `table_sha256`. The runner also calls `keyon_ordinal`, `vectors_text` and `waveform_record` (`ORACLE_INTERFACE`, runner line 36).
**Fix:** Update the docstring: name the self-check's implicit fixture reads and the full list of functions the runner calls.

### IN-05: `build_sh2_tracer.py` is 2.4 KiB under its own source-size limit

**File:** `scripts/build_sh2_tracer.py:534-540`, `scripts/build_sh2_tracer.py:1128`
**Issue:** The builder hashes itself through `bounded_read(ROOT / name, INPUT_LIMIT)` with a 65,536-byte limit, and the file is now 63,088 bytes. The new `audio_admission()` docstring says the audio logic was split out to stay under that limit. The next fixture branch added to `validate_manifest`, `verify_product` or `main` will hit the limit, and the failure will show up as a builder-provenance read error rather than a clear message.
**Fix:** Move per-fixture dispatch into a table loaded from the per-fixture admission modules, or raise the bound for builder sources specifically and record why.

---

_Reviewed: 2026-11-24T00:42:14Z_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_
