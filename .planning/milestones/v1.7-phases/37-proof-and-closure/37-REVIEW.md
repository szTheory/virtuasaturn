---
phase: 37-proof-and-closure
reviewed: 2026-12-10T13:58:27Z
depth: standard
files_reviewed: 6
files_reviewed_list:
  - CMakeLists.txt
  - docs/qualification.md
  - scripts/check.py
  - scripts/indexed_frame_ppm.py
  - tests/indexed_mutant_contract.py
  - tests/qualification_evidence_contract.py
findings:
  critical: 0
  warning: 2
  info: 8
  total: 10
  necessity: 0
status: issues_found
---

# Phase 37: Code Review Report

**Reviewed:** 2026-12-10T13:58:27Z
**Depth:** standard
**Files Reviewed:** 6
**Status:** issues_found

## Summary

Reviewed the six changed source/docs files from `f6e8f4f` to `720cf3c` at
standard depth. The headless work is sound:

- The mutant ladder passes. I ran it directly (`python3 -B
  tests/indexed_mutant_contract.py --work-dir build/headless --compiler
  /usr/bin/cc`: PASS, 10.85 s) and through the registered CTest (1/1 passed,
  10.86 s). All 16 anchors exist in `src/` with the declared occurrence counts
  (the three-site PRINA anchor occurs exactly 3 times); all owning TAP cases
  exist and each is genuinely killed. Compile failures and child timeouts raise
  hard ladder failures, and the compile-failure control is non-vacuous (`return
  (` cannot compile).
- The PPM converter reproduces the committed artifact exactly: 215,055 bytes,
  header `P6\n320 224\n255\n`, SHA-256 `66bc543f...b272b8`. I exercised the
  refusals: an output outside `build/`, a `..` escape, a symlinked capture, a
  short capture and a bit-15-set word all exit nonzero and leave no partial
  temp file. It uses only the standard library.
- Registration is consistent: `HEADLESS` is 61 (the qualification contract
  passes), the `vs_build_tree` lock group and required subset are updated, the
  launch-guard scan passes with the new file, the identity list includes it,
  and `git diff --stat -- src include` is empty.
- The qualification record's measured numbers match the on-disk evidence
  (`phase37-gates.json`, `bookkeeping-ratio.json`, the inventory, the fixture
  size and the PPM). The 128/53/41.41% bookkeeping measurement is correct for
  the stated gate HEAD `eba2cf7`.

Two WARNINGs are latent canonical-run failures: the harness is registered in
`REQUIRED` but refuses the canonical build cache, and its ~20 s addition pushes
the canonical sanitizer path over the unchanged 58 s deadline. Neither affects
the current headless gates (native authority is absent), but both will fail the
next authorized `--native`/`--sanitize` run. The remaining Info items are
truthfulness, coverage and clarity notes. The necessity rubric was applied; no
necessity findings were identified.

## Narrative Findings (AI reviewer)

### Warnings

#### WR-01: Mutant harness refuses the canonical build cache while being in `REQUIRED`

**File:** `tests/indexed_mutant_contract.py:215-222`, `scripts/check.py:40`, `scripts/check.py:270`
**Issue:** `check_headless_cache` requires `VS_ENABLE_APPKIT:BOOL=OFF` and
`VS_ENABLE_NATIVE_TESTS:BOOL=OFF` and raises `cache_not_headless` otherwise. The
canonical modes configure the opposite: `appkit_configure_arguments` returns
`-DVS_ENABLE_APPKIT=ON -DVS_ENABLE_NATIVE_TESTS=ON` for `native`/`sanitize`
(`scripts/check.py:270`). The test is in `REQUIRED` (`scripts/check.py:40`), and
the canonical ctest runs every registered test without a name filter
(`scripts/check.py:423-425`), so the canonical selection includes it.
**Failure scenario:** A future authorized `./scripts/check.sh --native` or
`--sanitize` configures `VS_ENABLE_APPKIT=ON`/`VS_ENABLE_NATIVE_TESTS=ON`; the
harness reads that cache, raises `cache_not_headless`, exits 1, and the canonical
check fails at `validate_required_tests` before observing any native behavior.
The same latent failure already exists for `tests/tile_mutant_contract.py:182-189`,
which is also in `REQUIRED`; this phase adds a second instance rather than
introducing the pattern.
**Fix:** Make the cache guard mode-aware: pass a `--canonical`/`--native` flag
from the CMake registration (or detect the mode) and require `OFF/OFF` only for
headless builds, accepting `ON/ON` for the canonical tree; apply the same fix to
the tile harness. If the harnesses must stay headless-only, exclude them from
the canonical selection and record the `REQUIRED`/`HEADLESS` invariant decision
rather than leaving the canonical run to fail.

#### WR-02: The ladder's ~20 s addition pushes the canonical sanitizer path over its unchanged 58 s deadline

**File:** `scripts/check.py:40`, `scripts/check.py:77`, `CMakeLists.txt:938-944`, `docs/qualification.md:2633-2635`
**Issue:** The Phase 37 headless sanitizer ctest stage measured **52.96 s**
(`docs/qualification.md:2629`, `build/headless/evidence/phase37-gates.json`),
up from the 60-test Phase 36 baseline of **33.22 s**
(`docs/qualification.md:2596-2597`); the new ladder alone is 21.28 s sanitized.
The canonical sanitizer ctest selection is a superset (the same 61 headless
tests plus the native tests) at the same parallel level, so its ctest stage is
at least 52.96 s. `CANONICAL_DEADLINE=58` (`scripts/check.py:77`) covers the
whole canonical run including the build stage (`scripts/check.py:314, 336`), so
even after WR-01 is fixed the canonical sanitizer run has under 5 s left for the
build and native tests and will hit `overall_deadline`.
**Failure scenario:** A future authorized `./scripts/check.sh --native
--sanitize` passes WR-01's cache check and then exceeds the 58 s
`overall_deadline` during the ctest/build stages; the canonical check fails
without observing native behavior. The qualification record states the 58 s
deadline is "unchanged" (`docs/qualification.md:2634-2635`) but does not record
that the canonical selection can no longer meet it.
**Fix:** Record the measured/projected canonical impact as a residual risk in
the qualification record. When native authority exists, measure the canonical
run and re-baseline the deadline through the owner's decision process (do not
silently raise the bound). If the canonical path must stay under 58 s, a cheaper
canonical ladder variant (e.g., a reduced row set in the canonical selection) is
a scope decision.

### Info

#### IN-01: PPM converter reports the intended digest and byte count, not the written file's

**File:** `scripts/indexed_frame_ppm.py:87-94`
**Issue:** `digest` is computed from `HEADER + bytes(payload)` in memory and
`"bytes"` is the `TOTAL_BYTES` constant; neither is read back from
`out_resolved` after `os.replace`. A write/replace anomaly that still exits 0
would report a digest and size that do not describe the artifact on disk.
**Failure scenario:** A truncated or externally altered output still prints
`status: pass` with the intended SHA-256/bytes, and a downstream consumer trusts
the JSON instead of re-reading the file.
**Fix:** After `os.replace`, `stat()` the file and compute the SHA-256 from a
bounded `out_resolved.read_bytes()` (the artifact is 215,055 B), or at minimum
assert `out_resolved.stat().st_size == TOTAL_BYTES` before printing the record.

#### IN-02: The PPM converter has no automated coverage

**File:** `scripts/indexed_frame_ppm.py:1-113`, `scripts/check.py:493-496`
**Issue:** The converter re-implements the pinned RGB555→RGB24 rule already
implemented in `src/headless.c` and independently checked by
`tests/frame_artifact_contract.c`, but no headless test exercises it. A
regression would go unnoticed until the artifact is regenerated. The plan did
not require a test and the artifact is presentation-only, so this is a quality
note rather than a phase failure.
**Failure scenario:** A future edit changes the stride, header or bit-15 check;
the committed artifact stays valid but the tool silently produces a different
file on the next regeneration.
**Fix:** If the converter is expected to persist, add a small bounded contract
(synthetic 143,360-byte capture → 215,055-byte PPM with the pinned hash, plus
the refusal cases) to the headless selection; otherwise record it as a one-shot
tool in the qualification record.

#### IN-03: The mutant harness output cap is enforced after buffering

**File:** `tests/indexed_mutant_contract.py:225-242`
**Issue:** `child.communicate()` reads the child's entire stdout/stderr into
memory, and only afterwards the code checks
`len(stdout) + len(stderr) > 1024 * 1024`. The threat model (T-37-03) claims a
1 MiB output cap, but the cap bounds the verdict, not memory use. The child is
the repository's own copied contract, so the practical risk is low.
**Failure scenario:** A buggy or mutated contract emits unbounded output; the
harness buffers it all before rejecting it, consuming memory until the process
is killed.
**Fix:** Bound the read (e.g., a `SpooledTemporaryFile`/bounded reader) and fail
as soon as the limit is crossed, or document that the cap is post-hoc.

#### IN-04: The bookkeeping ratio record does not state the measured endpoint SHA next to the numbers

**File:** `docs/qualification.md:2670-2676`
**Issue:** The record says "measured from `3d67d1c`: total 128, bookkeeping 53,
ratio 41.41%" but not the endpoint. At the final HEAD `720cf3c` the same
command reports 130/54/41.54%; the recorded 128/53/41.41% is the measurement at
`eba2cf7`, which is stated only earlier in the section. The numbers are truthful
for the gate HEAD, but a reader re-running the command gets different values.
**Failure scenario:** A reviewer re-runs `python3 scripts/bookkeeping_ratio.py
--since 3d67d1c` at HEAD and sees 130/54/41.54%, concluding the record is stale
or wrong.
**Fix:** State the endpoint explicitly in the ratio subsection (e.g., "measured
at HEAD `eba2cf7`").

#### IN-05: The PRINA admission row is a three-site replacement, not one literal at one site

**File:** `tests/indexed_mutant_contract.py:141-148`
**Issue:** `prina_admission` replaces the same literal
(`0x0f8U) > UINT16_C(7)) return 0;`) at all three PRINA admission/trigger
sites (declared `occurrences=3`). The plan documents this and `apply_mutant`
enforces the exact count, so it cannot silently drift; however, the row proves
the admission rule as a whole, not that each of the three sites is independently
necessary.
**Failure scenario:** A future edit changes only one of the three sites; the
row fails loudly at `anchor_count`, so no false pass occurs — the note is about
coverage granularity, not a defect.
**Fix:** None required. If independent site coverage is desired, add a
per-site row or a comment in the row naming the three call sites.

#### IN-06: The "raw-word surface" half of named rule 7 is asserted but not mutated

**File:** `tests/indexed_mutant_contract.py:117-124`, `tests/sprite_profile_contract.c:584,588`
**Issue:** The named rule "raw-word surface/CRAM lookup" is represented by
`cram_index_stride`, which mutates only the CRAM lookup stride. The raw-word
surface behavior is asserted by `indexed_literal_pixel` (`raw == 0x0001` and
`!frame_word(..., 0x0001)`), but no mutant row falsifies it. The qualification
record's claim that sixteen mutants cover the eleven named rules is accurate for
the CRAM half, not the raw-surface half.
**Failure scenario:** A future change publishes the raw bank word as the
composition colour; the existing assertions would catch it, but the mutant
ladder would not demonstrate that the rule is falsifiable.
**Fix:** Add a row that makes indexed composition publish the raw surface word
(e.g., mutate the `color = m->vdp2.cram[...]` assignment to `color = sprite`)
owning `indexed_literal_pixel`, or scope the coverage claim to "CRAM lookup".

#### IN-07: The converter confines its output but not its capture input; the record's wording is ambiguous

**File:** `scripts/indexed_frame_ppm.py:50-61`, `docs/qualification.md:2664`
**Issue:** The output is required to resolve under `build/`, but the capture
may be any regular non-symlink file on the host. The record says the converter
"confines its output to the build tree, refuses symlinks and outside paths",
which can be read as input confinement. The plan required only output
confinement, so this is a documentation-precision issue.
**Failure scenario:** A reader assumes an arbitrary capture path is refused and
relies on the converter to reject it; it reads any regular file up to 143,361 B.
**Fix:** Either require `capture_resolved.is_relative_to(BUILD_ROOT)` or reword
the record to "confines its output to the build tree and refuses symlinked
capture and output paths".

#### IN-08: The ladder's added CPU work increases contention on the known load-sensitive sanitizer child

**File:** `tests/indexed_mutant_contract.py:31-32`, `CMakeLists.txt:938-944`, `docs/qualification.md:2628-2631`
**Issue:** The sanitizer ctest stage grew from 33.22 s (Phase 36, 60 tests) to
52.96 s (Phase 37, 61 tests), almost entirely the 21.28 s ladder. The ladder is
serialized on `vs_build_tree`, but `original_graphics_game_contract` has no
lock (`CMakeLists.txt:485`) and can run concurrently with it. The first
sanitizer run failed at that child (10.12 s vs its 10 s runner deadline) and the
authorized retry passed. The failure is pre-existing (the Phase 36 record shows
the same 10.09 s retry pattern), but the new load makes it more likely.
**Failure scenario:** The sanitizer gate intermittently fails at
`original_graphics_game_contract` under the added ladder load, consuming the
one authorized retry.
**Fix:** Consider serializing the ladder with the load-sensitive test (add
`original_graphics_game_contract` to a shared resource lock) or lowering the
sanitizer parallel level; record the contention as a known condition if not
changed.

---

_Reviewed: 2026-12-10T13:58:27Z_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_

## Re-review (iteration 2)

**Re-reviewed:** 2026-12-10
**Depth:** quick (fix commits only)
**Fix commits:** `511ffc4`, `d5510a6`, `f07b15b`, `3c34381`, `d18b956` (base `720cf3c`)
**Status:** clean for the fix pass — no new Critical or Warning findings.

### Verification of the disposition

1. **WR-01 / WR-02 are truthfully recorded.** `docs/qualification.md` now has a
   `### Residuals` section. WR-01 names the `cache_not_headless` failure, the
   `tile_mutant_contract`/`profile6_mutant_contract` precedent, and the
   native-authority trigger; it explicitly says only the headless routes are
   claimed and the canonical route is not run. I confirmed the premise:
   `appkit_configure_arguments` returns `VS_ENABLE_APPKIT=ON`/
   `VS_ENABLE_NATIVE_TESTS=ON` for the macOS canonical modes
   (`scripts/check.py:270`), and all three harnesses carry the `OFF/OFF` guard.
   WR-02 records 52.96 s (61 tests) vs 33.22 s (60 tests), the 21.28 s ladder,
   and that `CANONICAL_DEADLINE` stays **58 s**. The headroom wording was
   corrected by `d18b956` to "about 5 s" (58 − 52.96 = 5.04 s), which is
   accurate. `CANONICAL_DEADLINE` is unchanged (`scripts/check.py:77`).
2. **IN-01 is fixed.** `scripts/indexed_frame_ppm.py:87-100` now re-opens
   `out_resolved` after `os.replace`, reads `TOTAL_BYTES + 1`, requires exactly
   `TOTAL_BYTES`, and hashes the bytes actually on disk. I ran the converter
   (`--capture .../frame1.rgb555 --out build/review-ppm/out.ppm`): reported
   215,055 bytes and `66bc543f...b272b8`, matching `shasum` of the written file
   and the committed artifact.
3. **IN-03 is fixed.** `tests/indexed_mutant_contract.py:226-255` now redirects
   child stdout/stderr to `tempfile.TemporaryFile()` and reads back at most
   `OUTPUT_LIMIT + 1` per stream, rejecting a combined total above 1 MiB before
   the harness ever buffers more. The harness still passes directly (PASS, 10.96 s).
4. **IN-02 / IN-04 / IN-07 are honestly dispositioned.** IN-02 is recorded in
   the Residuals as an uncovered one-shot presentation tool with the 61→62
   headless-count consequence stated; IN-04 states the gate HEAD `eba2cf7`
   next to the numbers; IN-07 rewords the record to output-only confinement and
   explicitly says the capture path is not confined.
5. **No regression.** `./scripts/check.sh --headless` passes the 61-test
   selection (build 1.09 s, CTest 25.05 s). The committed PPM is unchanged
   (215,055 B, `66bc543f...b272b8`). `git diff --stat 720cf3c..HEAD -- src
   include` is empty; profiles 1-7 and the native/AppKit route are untouched;
   no dependency, `check.py`, `CMakeLists.txt` or product-bound file changed.
   `HEADLESS` remains 61. The bookkeeping numbers are truthful: 128/53/41.41%
   at `eba2cf7` and 130/54/41.54% at `720cf3c` (both verified).

### New observations (Info only)

#### IN-09: "final HEAD `720cf3c`" is now stale after the fix commits

**File:** `docs/qualification.md:2672-2675`
**Issue:** The ratio paragraph says the endpoint is stated because "at the
final HEAD `720cf3c` the same command reports 130/54/41.54%". The fix commits
advanced HEAD to `d18b956`, where `scripts/bookkeeping_ratio.py --since 3d67d1c`
reports **135/55/40.74%**. The named `720cf3c` figure is still literally correct,
but calling it "the final HEAD" is no longer true. The ratio still passes
(40.74% < 45%), so this is a wording defect, not a bound failure.
**Fix:** Reword to "at `720cf3c`, the gate-record HEAD, the same command
reports 130/54/41.54%" (or state the current HEAD), so the label does not go
stale on the next commit.

#### IN-10: The bounded-output fix writes child output outside the confined build tree

**File:** `tests/indexed_mutant_contract.py:233-237`
**Issue:** IN-03's fix redirects child output to `tempfile.TemporaryFile()` in
the system temp directory, not under the `build/`-confined `work_dir` that the
plan's "harness → build tree" invariant names. On Linux hosts whose default
temp directory is tmpfs, an unbounded child write can still consume RAM through
the filesystem (and on disk-backed temp, disk) until the 30 s `RUN_TIMEOUT`.
The harness process no longer buffers the output itself, so the prior finding is
addressed; this is a residual, not a regression.
**Fix:** Create the two temporary files with
`tempfile.TemporaryFile(dir=work_dir)` so all harness output stays under the
confined build path, and/or note the tmpfs/disk caveat. Optional given the low
practical risk (the child is the repository's own compiled contract).

### Re-review conclusion

All five selected dispositions are accurately recorded or correctly fixed. The
two accepted residuals (WR-01, WR-02) remain open by design with the
native-authority trigger, no canonical run is claimed, and the deadline is
unchanged. No new Critical or Warning issue was introduced. The two new Info
notes are wording/confinement polish.

---

_Re-reviewed: 2026-12-10_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: quick_
