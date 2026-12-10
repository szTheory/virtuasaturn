---
phase: 33-visible-frame-artifact
reviewed: 2026-12-10T06:47:18Z
depth: standard
files_reviewed: 11
files_reviewed_list:
  - src/headless.c
  - tests/frame_artifact_contract.c
  - tests/headless_frame_record.py
  - CMakeLists.txt
  - scripts/check.py
  - tests/qualification_evidence_contract.py
  - README.md
  - docs/qualification.md
  - .planning/phases/33-visible-frame-artifact/33-PRESENTATION.md
  - .planning/phases/33-visible-frame-artifact/33-01-SUMMARY.md
  - .planning/phases/33-visible-frame-artifact/33-02-SUMMARY.md
findings:
  critical: 2
  warning: 2
  info: 4
  total: 8
  necessity: 1
status: issues_found
---

# Phase 33: Code Review Report

**Reviewed:** 2026-12-10T06:47:18Z
**Depth:** standard
**Files Reviewed:** 11
**Status:** issues_found (findings present)

## Summary

The `--frame` mode, its PPM/sidecar/WAV writers, the independent comparator and
the registered harness are structurally sound: the PPM is an exact 215,055-byte
P6, the comparator re-runs the guest and converts the actual
`vs_instance_copy_video_frame` bytes rather than trusting the sidecar, the three
controls are non-vacuous, the WAV header/payload checks are strict, and the
CMake registration sits above the sanitizer block with `RESOURCE_LOCK
vs_build_tree` and no bound raised. No profile 1-7 behavior, native/AppKit code,
installed target or dependency changed.

Two real defects remain. The new `frame_main` gives the shared regular-file
reader a buffer that is one byte smaller than the reader's contract (the tracer
path allocates `capacity + 1`), so a growing or size-misreporting regular file
can write one byte past a stack array. Separately, the failure cleanup removes
`--out`, `--wav` and the sidecar path unconditionally, so a failed run deletes
files it never wrote; if `--out` names the input image, the run deletes its own
input. Two quality warnings and four info items follow.

## Narrative Findings (AI reviewer)

### Critical Issues

#### CR-01: `frame_main` image buffer is one byte smaller than the reader contract (stack overflow)

**File:** `src/headless.c:1350` (allocation), `src/headless.c:1513` (call), `src/headless.c:317-319` (reader loop); contrast `src/headless.c:1009`
**Issue:** `read_bounded_regular_image` reads `image_capacity + 1U - amount`
bytes into `image + amount` so it can detect an oversize file. The tracer caller
correctly allocates `uint8_t image[VS_DIRECT_LOAD_IMAGE_CAPACITY + 1U]`
(`src/headless.c:1009`), but `frame_main` allocates exactly
`uint8_t image[VS_DIRECT_LOAD_IMAGE_CAPACITY]` (`src/headless.c:1350`) and
passes `VS_DIRECT_LOAD_IMAGE_CAPACITY` as the capacity (`src/headless.c:1513`).
The reader's first `read` therefore requests 65,537 bytes into a 65,536-byte
array. The `fstat` size check is a TOCTOU: a regular file that grows between
`fstat` and `read` (e.g. a build product still being written), or a regular file
whose reported `st_size` understates its content, makes the kernel write the
65,537th byte one past the array.
**Failure scenario:** run
`virtuasaturn-headless --frame <file-being-written> --out frame.ppm`; the
one-byte overwrite corrupts the adjacent stack slot (sanitizer abort, or silent
corruption in a non-sanitized build). This is exactly the case the tracer's
`+1U` allocation was written to survive.
**Fix:**
```c
/* frame_main, matching tracer_main */
uint8_t image[VS_DIRECT_LOAD_IMAGE_CAPACITY + 1U];
```

#### CR-02: Failure cleanup deletes pre-existing files the run never wrote (data loss)

**File:** `src/headless.c:1779-1787` (cleanup); reached from `src/headless.c:1513-1774`
**Issue:** Every `goto cleanup` path calls `remove(out_path)`,
`remove(sidecar_path)` and `remove(wav_path)` unconditionally. Those paths come
straight from the user; the run may fail before any file is opened (image read
failure, profile/video query failure, create/load failure, `--ticks 0`,
guest fault, `no_progress`). In those cases the run deletes whatever already
exists at those paths. The plan asks to remove *partial* artifacts, not files
this run never created. The worst case is `--out` naming the input image:
`--frame program.bin --out program.bin --ticks 0` reads the image, then
`frame_unavailable` triggers cleanup and `remove(out_path)` deletes
`program.bin`.
**Failure scenario:** a developer re-runs over a previous artifact
(`--out build/.../frame.ppm`) with a bad image or `--ticks 0`; the previous
artifact is destroyed even though the run wrote nothing. A typo that makes
`--out` equal the fixture path destroys the rights-cleared fixture.
**Fix:** Track what this run actually opened/created and unlink only those
paths; refuse `--out`/`--wav`/sidecar paths that alias the image (and each
other):
```c
int wrote_out = 0, wrote_sidecar = 0, wrote_wav = 0; /* set after a successful open */
...
cleanup:
    ...
    if (wrote_out) (void)remove(out_path);
    if (wrote_sidecar) (void)remove(sidecar_path);
    if (wrote_wav) (void)remove(wav_path);
```
Alternatively, write each artifact to a temp path beside the target and rename
only on success.

### Warnings

#### WR-01: Sidecar `stride` (640) contradicts the P6 payload row (960 bytes)

**File:** `src/headless.c:1715-1725` (sidecar/record), `tests/headless_frame_record.py:114-115` (asserts 640)
**Issue:** The sidecar advertises `"format":"P6"` and `"stride":640`, but a P6
PPM row of 320 RGB24 pixels is 960 bytes; 640 is the *source* RGB555 row stride
(`frame_info.row_stride_bytes`). A consumer that uses `stride` to walk the
declared P6 payload decodes a skewed image, and the harness codifies the
ambiguous value as expected. The plan specified `stride 640`, so the fix may be
a rename plus documentation rather than a value change, but the current key is
misleading next to `format`.
**Failure scenario:** a downstream preview or Phase 37 consumer reads
`width=320, height=224, stride=640, format=P6` and indexes the payload with
640-byte rows, producing garbage after the first row.
**Fix:** Record both strides explicitly and document which is which, e.g.
`"source_row_stride_bytes":640,"ppm_row_bytes":960`, or rename `stride` to
`source_stride` and add a note that the P6 payload is tightly packed at
`width*3`.

#### WR-02: Impossible-state guard — `audio_overrun` can never trigger on `VS_OK` (necessity)

**File:** `src/headless.c:1622-1625`
**Category:** necessity
**Issue:** After `vs_instance_audio_read` returns `VS_OK`, `audio_info.frames`
cannot exceed the capacity passed (256). `src/core.c:968` returns
`VS_LIMIT_EXCEEDED` when `capacity_frames < vs_scsp_pending`, and
`src/core.c:969` sets `info.frames = vs_scsp_pending`; the FIFO is 256
(`include/virtuasaturn/core.h:43`) and `FRAME_WAV_DRAIN_FRAMES` is 256
(`src/headless.c` constant block), so `frames > FRAME_WAV_DRAIN_FRAMES` is
unreachable on the success path. The branch is a runtime guard against an
invariant the API already enforces.
**Failure scenario:** none — the branch is dead code; it adds a false
impression that the drain can overrun and hides that the real bound is the
`VS_LIMIT_EXCEEDED` refusal above it.
**Fix:** Remove the branch, or turn it into a debug assertion with a comment
citing the core guarantee (`capacity_frames < pending` → `VS_LIMIT_EXCEEDED`).

### Info

#### IN-01: Hardcoded 320x224x640 conversion is not cross-checked against the queried geometry

**File:** `src/headless.c:1529-1533` (only format is checked), `src/headless.c:1710-1725` (hardcoded conversion, `frame_info` sidecar fields)
**Issue:** The CLI validates `video.available` and `video.format` but not
`video.width/height`, then converts a fixed 320x224 payload while the sidecar
and record print `frame_info.width/height/row_stride_bytes`. The core currently
pins all direct-load profiles to 320x224x640 (`src/core.c:14-17`), so this
cannot misfire today, but a future capability change would produce a PPM whose
sidecar geometry disagrees with its 215,040-byte payload.
**Fix:** Before converting, require `video.width == FRAME_WIDTH &&
video.height == FRAME_HEIGHT && frame_info.width == FRAME_WIDTH &&
frame_info.height == FRAME_HEIGHT && frame_info.row_stride_bytes ==
FRAME_ROW_BYTES`, failing with a typed `geometry` detail otherwise.

#### IN-02: Zero-tick profile-5 WAV succeeds, contradicting the blanket zero-tick claim

**File:** `src/headless.c:1569-1661`; `docs/qualification.md:2437`; `.planning/phases/33-visible-frame-artifact/33-PRESENTATION.md:59`
**Issue:** The docs say a zero tick budget "exits 1 with `frame_unavailable` and
leaves no PPM or sidecar". That is true for profile 7 and for any run with
`--out`, but `--profile 5 --wav X --ticks 0` skips the loop, writes a 44-byte
header-only WAV, and exits 0 with `frames=0`. The 33-02 summary calls this
intentional, but the presentation and qualification records state the blanket
fail-closed rule without the WAV exception.
**Fix:** Either reject `--ticks 0` when `--wav` is requested, or qualify the
docs: "a zero tick budget with `--out` exits 1; a `--wav`-only run writes an
empty bounded header".

#### IN-03: `wav_pcm` leaks on both success paths

**File:** `src/headless.c:1645-1661` (WAV-only early return), `src/headless.c:1736-1769` (success return)
**Issue:** `wav_pcm` is freed only in `cleanup`. Both successful profile-5
returns leave the 65,536-byte allocation to process exit.
**Fix:** `free(wav_pcm);` before each success return (or route success through a
single epilogue).

#### IN-04: Output paths are not checked for collisions or build-tree confinement

**File:** `src/headless.c:1416-1431` (path parsing), `src/headless.c:1504-1511` (sidecar path)
**Issue:** `--out` and `--wav` may be the same path, and the sidecar
`<out>.json` may equal `--wav`; the later write silently overwrites the earlier
artifact while the JSON record claims both. The docs also say the artifact
"stays under `build/`", but only the Python harness enforces that; the CLI
accepts any path. Neither is a correctness bug in the tested flow, but both are
avoidable footguns in a user-facing mode.
**Fix:** Refuse identical resolved paths (`--out == --wav`, sidecar ==
`--wav`, either == the image), and either enforce or document that confinement
is the caller's responsibility.

## Verification note

Static review of the changed files at depth `standard`; no source was modified.
The committed verification (`33-VERIFICATION.md`, `commit_sha=9d58a26`)
already records a passing 57-test headless gate, the PPM/sidecar/WAV byte
checks, the three controls and the zero-tick case, and I found no evidence that
those observations are false. CR-01 is not exercised by the small fixtures, so
the passing gate does not contradict it. CR-02 is outside the tested flow
because the harness uses a fresh temp directory. The comparator, controls and
harness logic were traced for vacuity: the comparator converts the actual copied
frame independently and the wrong-pixel control flips a payload byte, so it is
not foolable by sidecar tampering.

---

_Reviewed: 2026-12-10T06:47:18Z_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_

## Re-review (iteration 2)

**Re-reviewed:** 2026-12-10
**Fix range:** `9d58a26..1ab57d1` (8 commits: `2fffd3e`, `d0c2ff3`, `2a77d3b`, `b29cf91`, `e79eb8c`, `c482fb5`, `d9ec090`, `1ab57d1`)
**Depth:** quick (fix-commit focused)
**Verdict:** CLOSED — all 8 original findings are addressed, no new Critical, no
regression. The residual WR-03 limitation of the IN-04 alias guard was fixed in
`f14ade3`; it never reopened CR-02's failure-path guarantee.

### Closure status

| ID | Verdict | Evidence |
|----|---------|----------|
| CR-01 | CLOSED | `src/headless.c:1364` allocates `VS_DIRECT_LOAD_IMAGE_CAPACITY + 1U`; the call at `:1548` still passes `VS_DIRECT_LOAD_IMAGE_CAPACITY`; the reader loop at `:321-323` reads `image_capacity + 1U - amount` into `image + amount`. `grep` finds exactly two callers (`:1091` tracer, `:1548` frame) and both allocate `capacity + 1U`. The TOCTOU one-byte overwrite is gone. |
| CR-02 | CLOSED | Flags declared at `:1400-1404`, set only after a successful write (`wrote_wav` `:1681`, `wrote_out` `:1761`, `wrote_sidecar` `:1782`); cleanup `:1831-1839` removes only flagged paths. The writers already unlink their own partial files on failure (`:1200-1203`, `:1220-1223`, `:1345-1348`), so a failed open/write leaves nothing to sweep. Runtime: the harness `previous_preserved` and `alias_preserved` assertions pass. |
| WR-01 | CLOSED | Sidecar now records `ppm_row_bytes` (`:1764`, `:1771`; stdout record `:1806`, `:1810`); harness key set and geometry assertion updated (`tests/headless_frame_record.py:38-43,114-116,165-167`); `docs/qualification.md:2419` and `33-PRESENTATION.md:38-40` document source stride vs P6 row. |
| WR-02 | CLOSED | The unreachable `audio_overrun` branch is replaced by a comment citing `vs_instance_audio_read`'s `VS_LIMIT_EXCEEDED` refusal (`:1658-1661`); the real `wav_limit` bound at `:1663` is unchanged, so no assertion was weakened and no bound raised. |
| IN-01 | CLOSED | `:1564-1565` now rejects `video.width/height` mismatch; `:1750-1754` rejects `frame_info.width/height/row_stride_bytes` mismatch with a typed `geometry` detail before conversion. |
| IN-02 | CLOSED | `docs/qualification.md:2437-2441` and `33-PRESENTATION.md:64-66` qualify the zero-tick WAV case; the harness adds a non-vacuous zero-tick WAV test (`tests/headless_frame_record.py:210-220`) asserting `frames==0`, `wav_bytes==0`, and a 44-byte file. |
| IN-03 | CLOSED | `free(wav_pcm)` added before the WAV-only success return (`:1699`) and the PPM/WAV success return (`:1817`); cleanup still frees at `:1824`. Success returns precede cleanup, so no double free. |
| IN-04 | CLOSED | Collision guard refuses colliding outputs; alias guard now compares resolved identity (`f14ade3`), so exact, `./`-spelled, symlinked and hardlinked image aliases are refused. |

### Residual findings

#### WR-03: Alias guard is exact-string only — CLOSED in `f14ade3`

**Original file:** `src/headless.c:1354-1357` (`frame_paths_equal`), `:1533-1538` (guard); docs claim at `docs/qualification.md:2446` and `33-PRESENTATION.md:51-53`
**Issue:** `frame_paths_equal` was a bare `strcmp`, so `--frame image.bin --out
./image.bin`, a symlink, or a hardlink to the input was not refused. On a
successful run `write_frame_ppm` opens the target with `"wb"` and truncated it,
destroying the input; the failure path was safe because `wrote_out` stayed 0.
The docs claimed the CLI "refuses output paths that alias the input image",
which overstated the exact-string behavior.

**Disposition:** CLOSED. `frame_paths_equal` now compares resolved identity:
`(st_dev, st_ino)` when both names exist, and parent-directory identity plus the
final component when the output does not exist yet (a missing name cannot be the
existing input). The check still runs before any read or output open, so a
refused run opens and truncates nothing. The same helper now also refuses
differently-spelled collisions between outputs. The docs wording now states the
resolved-identity guarantee, and `tests/headless_frame_record.py` asserts that
`./`-spelled, symlinked and hardlinked names of the input are refused and the
input bytes are preserved, plus a `./`-spelled output collision.

**Verification:** `./scripts/check.sh --headless` -> `pass`, 57 tests,
`commit_sha f14ade3210be932e19a519e6121837f4c31cc74d`, `source_dirty false`;
focused `headless_frame_artifact` -> PASS. No `--native` run.

### Regression checks (executed)

- **Profiles 1-7 / other modes:** the diff is confined to `frame_main` and the
  new `frame_paths_equal` helper; no core, runner, tracer or lifecycle code
  changed. `git diff --stat 9d58a26..HEAD` is exactly `src/headless.c`,
  `tests/headless_frame_record.py`, `docs/qualification.md` and
  `33-PRESENTATION.md`.
- **57-test gate:** rebuilt `virtuasaturn-headless` and `frame_artifact_contract`
  in `build/headless`, then ran the full CTest suite: 57 of 62 pass, including
  `headless_frame_artifact` (0.55 s). The 5 failures
  (`installed_consumer`, `installed_copy_contract`,
  `installed_graphics_contract`, `installed_audio_contract`,
  `original_game_contract`) are the install-route fixture group and fail with
  `native_flag_required` because this build directory has
  `VS_ENABLE_APPKIT=OFF` / `VS_ENABLE_NATIVE_TESTS=OFF`; the fix commits touch
  no install, native, CMake or dependency file. This is a pre-existing
  environment condition, not a regression.
- **Native/AppKit, dependencies, install surface:** no changed file in those
  areas; `CMakeLists.txt` is untouched, so the registration, `RESOURCE_LOCK
  vs_build_tree`, sanitizer fail pattern and the 57-test literals are unchanged.
- **New Critical/Warning introduced:** none. WR-03 was a residual limitation of
  the alias guard, not a regression; it is now closed in `f14ade3`.

---

_Re-reviewed: 2026-12-10_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: quick (iteration 2)_
