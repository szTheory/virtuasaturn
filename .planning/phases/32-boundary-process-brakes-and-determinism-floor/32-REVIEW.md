---
phase: 32-boundary-process-brakes-and-determinism-floor
reviewed: 2026-12-09T00:00:00Z
depth: standard
files_reviewed: 26
files_reviewed_list:
  - CMakeLists.txt
  - include/virtuasaturn/core.h
  - src/core.c
  - src/vdp2.c
  - src/vdp2.h
  - src/headless.c
  - scripts/bookkeeping_ratio.py
  - scripts/build_sh2_kernels.py
  - scripts/check.py
  - scripts/verification_fingerprint.py
  - tests/core_determinism_lint.py
  - tests/determinism_replay.py
  - tests/execution_overflow.c
  - tests/fault_history_contract.c
  - tests/original_tile_game_contract.c
  - tests/original_tile_game_runner.py
  - tests/process_brakes_contract.py
  - tests/profile6_mutant_contract.py
  - tests/profile_contract.c
  - tests/qualification_evidence_contract.py
  - tests/scu_raster_contract.c
  - tests/tile_plane_contract.c
  - tests/tracer_record.py
  - tests/headless_record.py
  - tests/launch_guard_scan.py
  - docs/api-contract.md
findings:
  critical: 1
  warning: 7
  info: 7
  total: 15
status: findings
---

# Phase 32: Code Review Report

**Reviewed:** 2026-12-09
**Depth:** standard
**Files Reviewed:** 26
**Status:** findings

## Summary

The phase's product changes are conservative: the CRAM decode recomposition in
`vs_vdp2_tile_render` is byte-identical to the previous `& 0x7fff` mask, the PNCN0
supplement constant is still `0x0000`, and profiles 1-7 have no observable
behavior change in the reviewed paths. The process/determinism additions are
mostly sound, but the new `core_determinism_lint` test is **red on the
sanitizer tree**, so the `--sanitize` half of the headless gate is currently
broken. The fault-history ring has one real metadata bug (device faults report a
valid PC of 0) and one uninitialized-memory bug in its getter. The lint's
mutable-data and host-symbol checks have false-negative gaps, and the new public
API is missing from the documented contract. Findings are listed below with the
concrete failure scenario and fix.

## Critical Issues

### CR-01: `core_determinism_lint` fails on every sanitizer build

**File:** `tests/core_determinism_lint.py:26,46-58,78-79` (registration at `CMakeLists.txt:879-886`)
**Issue:** The lint treats every `b`/`B`/`d`/`D` symbol in the archive as a
mutable global. A sanitizer-instrumented archive contains compiler-generated
writable data symbols (`l___unnamed_*`, type `d`) from ASan/UBSan metadata, so
the test fails. `core_determinism_lint` is in `HEADLESS` and `REQUIRED`
(`scripts/check.py:66-68`), so `./scripts/check.sh --headless --sanitize` is
red. This was not caught because the phase ran only a focused sanitizer
selection that omitted this test.
**Failure scenario (observed):**
```text
$ ctest --test-dir build/headless-sanitize -R '^core_determinism_lint$' \
    --fixture-exclude-any '.*'
58 - core_determinism_lint ...***Failed
core_determinism_lint: mutable_global:l___unnamed_1,l___unnamed_1,...
```
The plain tree passes; only the sanitizer archive fails.
**Fix:** Run the lint against a dedicated non-instrumented archive (preferred),
or filter compiler/sanitizer-generated symbols before the check (names matching
`l___unnamed_`, `__asan_`, `__ubsan_`, `__odr_asan`, `__llvm_`, `__profc_`,
`__profd_`, `__sanitizer`). Add a sanitizer-tree run to the acceptance evidence
so this cannot regress silently.

## Warnings

### WR-01: Device faults record `pc_valid = 1` with `pc = 0` in the fault ring

**File:** `src/core.c:612` (`record_fault`), `src/core.c:1421-1425`
(`graphics_fault`), `src/core.c:2180` (`fault_pc_valid` override)
**Issue:** `record_fault` derives the ring event's `pc_valid` from
`kind != VS_GUEST_FAULT_NONE`, but the advance result explicitly clears
`fault_pc_valid` when `instance->fault_device` is set. `graphics_fault` records
`pc = 0` and sets `fault_device = 1` *after* the record call, so every graphics
fault (`GRAPHICS_COMMAND`, `GRAPHICS_RANGE`, `GRAPHICS_LIMIT`,
`GRAPHICS_CONFIGURATION`, `GRAPHICS_TRANSITION`) is stored as `pc = 0,
pc_valid = 1` while the same fault's `vs_advance_result` reports `pc` invalid.
**Failure scenario:** On a profile-4/7 instance, trigger a VDP1 tile range fault
and call `vs_instance_fault_history_get`. The `fault` object in the evidence
record prints `"pc": null`, but `fault_history[0]` prints `"pc": 0` with
`pc_valid = 1`; a consumer trusting the history attributes the fault to address
zero. The new public API therefore publishes contradictory metadata.
**Fix:** Give `record_fault` an explicit `pc_valid` argument (or set
`fault_device` before the record call and derive from it), and add a
device-fault case to `fault_history_contract.c` asserting `pc_valid == 0`.

### WR-02: Fault-history getter copies uninitialized stack bytes into caller storage

**File:** `src/core.c:1023-1037` (`vs_instance_fault_history_get`)
**Issue:** The local `vs_fault_history history;` is not initialized. Only
`history.count` and the first `count` events are written; the whole struct,
including the unused event tail, is then assigned to `*out_history`. The public
struct comment promises "numeric machine state only", but the tail is
indeterminate stack data.
**Failure scenario (observed):** Create an instance, fill a caller
`vs_fault_history` with `0xA5`, call the getter with an empty ring, then inspect
`events[0]`; the first bytes are stack garbage (`60629bf701000000`), not zero.
A caller that hashes, compares, or serializes the whole struct gets
nondeterministic bytes and can leak library stack contents into an evidence
record.
**Fix:** Zero the local before the loop:
```c
vs_fault_history history = {0};
```
and add a test asserting the tail is zero after a successful copy.

### WR-03: Mutable-data lint misses common and weak writable symbols

**File:** `tests/core_determinism_lint.py:26,46-58`
**Issue:** `DATA_TYPES` is only `bBdD`. A file-scope tentative definition built
with `-fcommon` (or a weak object) is reported by `nm` as `C` (or `V`/`v`) and
is silently accepted. The lint's stated contract is "no writable file-scope data
symbol".
**Failure scenario (observed):**
```text
$ nm -S --defined-only libt.a
0000000000000004 0000000000000000 C _common_var
$ python3 .../core_determinism_lint.py --archive libt.a --source-dir ...
core_determinism_lint: PASS
```
A writable global passes the lint.
**Fix:** Treat `C`, `G`/`g`, `S`/`s`, `V`/`v` as writable (or allowlist only
known read-only types), and add a common-symbol archive as a negative control.

### WR-04: Host-symbol lint scans only six `.c` files and misses header/token routes

**File:** `tests/core_determinism_lint.py:20-25,61-67,81-84`
**Issue:** The scan reads only `src/core.c`, `scsp.c`, `scu.c`, `vdp2.c`,
`sh2.c`, `sh2_decode.c`. Those sources include their headers; a host facility
introduced in `src/*.h` or `include/virtuasaturn/core.h` is not scanned. The
token list also misses common clock/entropy APIs such as `random(`,
`arc4random(`, `getentropy(`, `localtime(`, `mktime(`, and `strftime(`.
**Failure scenario:** Add `#include <time.h>` or `#include <math.h>` to
`src/vdp2.h` (included by `src/vdp2.c`). The lint reads only the `.c` files and
passes, while the core translation unit now sees a host clock/float header. The
archive's data-symbol check does not detect an undefined host call.
**Fix:** Scan the transitive local headers too (or the preprocessed TU), and
extend `HOST_TOKENS` with the missing entropy/clock APIs. Add a header-token
negative control.

### WR-05: New public fault-history API is absent from the API contract

**File:** `include/virtuasaturn/core.h:172-202,492-496`; `docs/api-contract.md:16-30`
**Issue:** The phase adds `vs_instance_fault_history_get`, `vs_fault_event`,
`vs_fault_history`, `vs_fault_stage`, and `VS_FAULT_EVENT_RING_CAPACITY` to the
public header, but the declaration table in `docs/api-contract.md` has no row
for any of them. The phase goal includes closing contract drift; this adds new
drift. The docs only mention the fault history in `docs/qualification.md`.
**Failure scenario:** A consumer reading the contract of record cannot discover
the API, its refusal behavior, the `count` semantics, the oldest-overwrite
order, or the unused-tail behavior; the API can change without a documented
contract.
**Fix:** Add the declaration row and the struct/enum semantics to
`docs/api-contract.md` (including `pc_valid`/`address_valid`, chronological
order, oldest-overwrite, tail zeroing, and refusal preservation).

### WR-06: `commit_sha` can misattribute evidence from a dirty tree (and depends on cwd)

**File:** `scripts/check.py:375-379`
**Issue:** The gate records `git rev-parse HEAD` as the "exact source commit",
but it does not check whether the working tree is clean and does not pass
`cwd=ROOT` to the git call. A gate run with an uncommitted modification builds
the modified source and records the committed HEAD, so the evidence is
attributed to a commit that was not built. Invoking `check.py` from outside the
repository fails the `commit_sha` stage even though every other stage uses the
absolute `ROOT`.
**Failure scenario:** Modify `src/core.c` without committing, run
`./scripts/check.sh --headless`; the build uses the modified file but
`headless-evidence.json` names the unmodified HEAD. A later auditor cannot
reproduce the build from the recorded commit.
**Fix:** Run `git -C ROOT status --porcelain` and either refuse on a dirty tree
or record a `dirty` flag plus a source digest; pass `cwd=ROOT` to the git call.

### WR-07: Record validators do not validate the new `fault_history` field

**File:** `tests/headless_record.py:90-134`; `tests/tracer_record.py:38-41,65`
**Issue:** `src/headless.c` now prints `fault_history` in both the diagnostic
and tracer records. The diagnostic validator (`validate_raw_record`) never
requires or checks the field, and the tracer validator only adds the key to
`RAW_KEYS` without checking its type or contents. The diagnostic path's
printing is therefore unguarded.
**Failure scenario:** Delete `print_fault_history(instance)` from
`print_record` (the diagnostic path). `headless_diagnostic_record` still passes,
and the tracer's exact-key set does not notice the diagnostic loss. Conversely,
a producer that emits `"fault_history": 42` passes the tracer validator.
**Fix:** Require `fault_history` to be a list in both validators, assert its
shape (and the empty state for the successful tracer run), and add a mutation
control that removes or malforms it.

## Info

### IN-01: Registry contract test now derives the headless selection instead of exercising the real filtered listing

**File:** `tests/qualification_evidence_contract.py:1043-1054`
**Issue:** The test previously decoded the real filtered `ctest -R
'^(...)$' --fixture-exclude-any '.*' --show-only=json-v1` output and validated
it with `check_headless_selection`. It now filters the unfiltered registry by
`name in HEADLESS`, so the contract test can no longer detect a regression in
the real `-R` selection itself. The gate still runs and validates the real
filtered selection (`scripts/check.py:385-390`), and the regex construction is
covered by `test_mode_selection_and_load`, so this is a test-strength trade-off,
not a product defect.
**Fix:** Keep the unfiltered listing for the size bound but restore a
filtered-listing assertion (or split the size-bound test from the selection
test) so the independent negative control is not weakened.

### IN-02: `VS_FAULT_STAGE_EXCEPTION` and `VS_FAULT_STAGE_INTERRUPT` are never produced

**File:** `include/virtuasaturn/core.h:174-184`; `src/core.c:544-578`
**Issue:** `fault_stage_for_kind` maps every `vs_guest_fault_kind` to `NONE`,
`FETCH`, `DATA`, `GRAPHICS`, `AUDIO`, `SCU`, or `CRAM`; no kind maps to
`EXCEPTION` or `INTERRUPT`. The public enum therefore advertises two stages the
ring can never contain.
**Fix:** Remove the unused enumerators or document them as reserved for a future
fault kind.

### IN-03: `verification_fingerprint.py` and `bookkeeping_ratio.py` self-tests rely on bare `assert`

**File:** `scripts/verification_fingerprint.py:93-130`;
`scripts/bookkeeping_ratio.py:53-67`
**Issue:** Under `python -O`, `assert` statements are stripped, so
`--self-test` prints `self-test: pass` and exits 0 without checking anything.
`tests/process_brakes_contract.py` invokes them without `-O`, so the gate is
currently safe, but the self-tests are weaker than their contract claims.
**Fix:** Use explicit `if not condition: raise SystemExit(...)` (or run the
self-tests with `-O` in the contract test to prove they still fail).

### IN-04: The determinism replay's digest comparison is redundant and has no independent expectation

**File:** `tests/determinism_replay.py:111-129`
**Issue:** The test first requires the two runs' stdout to be byte-identical
(`first[name] == second[name]`), then compares digests computed from that same
stdout; the digest equality can never fail independently. The mutation twin
only proves the comparator rejects a changed value. A producer that emitted a
constant digest would pass this test (the tile contract's literal-row and shift
checks catch a broken render separately).
**Fix:** Compare at least one digest to a pinned expected value or an
independent oracle, or document the test as a determinism-only check.

### IN-05: `ORIGINAL_TILE_GAME_RECIPE["inspection"]` is validated but not used to build the objdump argv

**File:** `scripts/build_sh2_kernels.py:357-374,2403-2430`
**Issue:** The assembler, linker, and objcopy argv are derived from the recipe,
but the actual `objdump -f/-h/-t` invocations remain hardcoded. A change to the
inspection commands would not be caught by the manifest recipe validation or
the `reject_changed_recipe` control, so the comment/claim that the manifest
"cannot drift from the commands" holds only for the three build steps.
**Fix:** Derive the inspection argv from the recipe too, or narrow the comment
and summary claim.

### IN-06: The 64 KiB registry content bound now applies to the unfiltered registry, leaving little native-tree headroom

**File:** `tests/qualification_evidence_contract.py:778-785`
**Issue:** The normalized unfiltered registry measures 63,098 B on
`build/headless` and 63,274 B on `build/headless-sanitize`; the bound is 65,536
B. A native/AppKit tree adds the two AppKit tests (with their commands and
properties), which could push the normalized registry over 65,536 B. Native
behavior is unobserved in this phase, so this is a latent risk rather than a
proven failure.
**Fix:** Measure a native/AppKit registry (when native authority exists) or
scope the content bound to the headless registry so the sanitizer-regex check
cannot fail merely because the tree has more tests.

### IN-07: The determinism replay's interrupt workload never accepts an interrupt

**File:** `tests/determinism_replay.py:27,104-107`
**Issue:** The two-byte `0xaffe` image is a self-branch whose zero delay-slot
word (`MOV.B @R0,R0` with R0 = 0) faults `DATA_RANGE` at tick 2. The observed
record has `total_ticks = 2`, `raised = [0,1,0,0]`, `accepted = [0,0,0,0]`,
`sleep_ticks = 0`; it exercises a short deterministic fault path, not interrupt
acceptance or sleep determinism. The summary acknowledges this, but the test
name and docstring ("interrupt public contract") overstate the coverage.
**Fix:** Use a guest image that accepts an interrupt and/or sleeps, or rename
the case and state the short-fault coverage explicitly.

## Verification

- `ctest --test-dir build/headless -R '^(determinism_replay|core_determinism_lint|fault_history_contract|launch_guard_self_test|process_brakes_contract)$' --fixture-exclude-any '.*'` -> 5/5 pass.
- `ctest --test-dir build/headless-sanitize -R '^core_determinism_lint$' --fixture-exclude-any '.*'` -> **fails** (`mutable_global:l___unnamed_*`), reproducing CR-01.
- The other four new tests and the modified `execution_overflow`, `profile_contract`, `scu_raster_contract`, `tile_plane_contract`, `original_tile_game_contract`, `headless_diagnostic_record`, `headless_tracer_record`, and `qualification_evidence_contract` pass on `build/headless-sanitize` (9/9 in the focused selection).
- `python3 -B scripts/verification_fingerprint.py --self-test` and `python3 -B scripts/bookkeeping_ratio.py --self-test` pass. `bookkeeping_ratio.py --since 3d67d1c --limit 45` at HEAD reports 10/19 = 52.63% (the record's 9/18 = 50.00% was measured at `a6119e2`; the later docs commits are bookkeeping and are excluded from that record by design).
- The uninitialized-tail behavior was reproduced with a small linked program: an empty getter overwrites a sentinel-filled `vs_fault_history` tail with stack bytes.
- The common-symbol gap was reproduced: `nm` reports `C _common_var` for a `-fcommon` file-scope definition, and `data_symbols` returns `[]`.
- `qualification_evidence_contract` ran 65 tests; one first run reported a transient `copy_changed` error in `installed_consumer.read_regular`, then the same selection passed on rerun. That flake is pre-existing and not attributed to this phase.
- Registry sizes measured: unfiltered `--show-only=json-v1` is 71,424 B (`build/headless`) / 73,058 B (`build/headless-sanitize`); normalized 63,098 B / 63,274 B, both under the 65,536 B assertion.

---

_Reviewed: 2026-12-09_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_

## Re-review (iteration 2)

**Re-reviewed:** 2026-12-10
**Scope:** fix commits `a3abacd`, `9677f7b`, `9294d34`, `984288f`, `7767a74`,
`0ba17cb`, `a63642d`, `bec6758`, `c118d48`, `48555cc`, `257855c`, `0d8fd57`,
`05d9d21` (base `dcb0a8c`)
**Verdict:** PASS — CR-01 and WR-01..WR-07 are closed; no new Critical or
Warning finding was introduced. Two non-blocking residual Info items are listed
below.

### Closure verification

- **CR-01 closed.** `python3 -B tests/core_determinism_lint.py --archive
  build/headless/libvirtuasaturn.a --source-dir .` and the same invocation
  against `build/headless-sanitize/libvirtuasaturn.a` both print PASS (exit 0).
  The sanitizer archive's writable symbols are `l___unnamed_*` (`d`) and
  `____asan_globals_registered` (`C`); every one matches the narrow
  `GENERATED_SYMBOL_RE`. The only remaining writable-typed symbols are `s`
  (Mach-O read-only `__const`). `self_test()` still classifies `_source_global`,
  `_common_var` and `_weak_object` as mutable, so the filter does not hide a
  normal source global.
- **WR-01 closed.** `record_fault` now takes an explicit `pc_valid`:
  `graphics_fault` passes 0, `vs_core_record_fault` passes `kind != NONE` (so
  CPU-initiated faults keep 1), and `tests/scu_raster_contract.c:1660` passes 1.
  The advance result (`copy_fault_to_result` plus the `fault_device` override)
  and the ring now agree: device composition faults are `pc=0, pc_valid=0`; CPU
  and data faults are `pc_valid=1`. `tests/fault_history_contract.c` adds a real
  device-fault case asserting `fault_pc_valid == 0`, `events[0].pc_valid == 0`,
  `pc == 0`, `stage == GRAPHICS` and `count == 1`.
- **WR-02 closed.** `vs_instance_fault_history_get` uses
  `vs_fault_history history = {0};` (`src/core.c:1027`), and the contract test
  asserts the whole copy, including events at and beyond `count`, equals zero.
- **WR-03 closed.** `MUTABLE_TYPES` adds `C`, `G`/`g`, `V`/`v` (and `S`/`s` off
  Darwin). The self-test classifies a common symbol and a weak object as
  mutable. The Darwin `S`/`s` exclusion is justified: Mach-O reports read-only
  `__const` arrays as `s`, and the plain archive's only `s` symbols are exactly
  those `static const` tables; including `s` on Darwin would false-positive.
- **WR-04 closed.** The lint scans all five `src/*.h` headers plus
  `include/virtuasaturn/core.h` (`CORE_HEADERS` matches `ls src/*.h` exactly),
  and `HOST_TOKENS` adds `random(`, `arc4random(`, `getentropy(`, `localtime(`,
  `mktime(`, `strftime(`.
- **WR-05 closed.** `docs/api-contract.md` gains a declaration row for
  `vs_instance_fault_history_get` and a "Typed fault history (Phase 32)" section
  covering capacity, chronological order, oldest-overwrite, validity flags, tail
  zeroing, refusal preservation, and the reserved `EXCEPTION`/`INTERRUPT`
  stages. The row matches the header struct/enum and the `8` capacity.
- **WR-06 closed.** `scripts/check.py` resolves git with `git -C ROOT` and
  records `source_dirty` plus `source_status_sha256`; `hashlib` is imported. The
  canonical headless evidence record (`0d8fd57`) carries `source_dirty: false`
  and the empty-status digest.
- **WR-07 closed.** Both validators require `fault_history`: the diagnostic
  `validate_raw_record` requires a list equal to `[]`, the tracer
  `validate_record` requires `[]`, and `validate_failure_record` requires a
  list. Removed/malformed mutation controls are added in both test modules, and
  the tracer guest-fault control pins the exact history entry.

### Regression checks

- Focused plain selection (`fault_history_contract`, `core_determinism_lint`,
  `headless_diagnostic_record`, `headless_tracer_record`,
  `process_brakes_contract`, `scu_raster_contract`) -> 6/6 pass.
- Focused sanitizer selection (the same plus `graphics_profile_contract`) ->
  7/7 pass.
- Profile/determinism regression (`graphics_profile_contract`,
  `profile_contract`, `execution_overflow`, `direct_load_contract`,
  `profile6_contract`, `tile_plane_contract`, `original_tile_game_contract`,
  `determinism_replay`) -> 8/8 pass.
- Diff scope is metadata/docs/test only: no `CMakeLists.txt`, no native/AppKit,
  no product bound, no new dependency (only stdlib `re`/`hashlib`), and no
  change to `copy_fault_to_result` or profile dispatch, so profiles 1-7
  behavior is unchanged.

### Residual findings (non-blocking)

#### IN-R1: Generated-symbol patterns do not match the real Mach-O names they describe

**File:** `tests/core_determinism_lint.py:63`
**Issue:** The `_\.str...`, `_\.src` and `___const\..*` alternatives are written
for `_.str`/`___const` names, but this toolchain emits `l_.str.*` and
`l___const.*` (leading `l`). They are harmless today because Mach-O reports
those read-only `__const` symbols as type `s`, which `MUTABLE_TYPES` excludes on
Darwin, and ELF string literals are `r`. But the `self_test()` sample
(`s _.str.1`) does not reflect real `nm` output, so it gives false confidence
that those alternatives are exercised.
**Fix:** Drop the dead alternatives or add `l_`-prefixed variants, and derive the
self-test sample from a real `nm` line.

#### IN-R2: `source_status_sha256` digests the status listing, not the built source content

**File:** `scripts/check.py:384-387`
**Issue:** The digest is over `git status --porcelain` output, which names the
dirty paths and status codes but not their contents. `source_dirty` fully
addresses the original misattribution risk (a consumer can no longer read
`commit_sha` as the exact built source), but a dirty build still cannot be
reproduced from the record.
**Fix:** Optionally hash `git diff` (or the working-tree content) into a second
field when `source_dirty` is true; not required for a clean-tree canonical gate.

---
