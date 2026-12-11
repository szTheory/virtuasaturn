---
phase: 45-input-and-audio
verified: 2026-12-11T05:40:41Z
status: passed
score: 13/13 must-haves verified
covered_files:
  - ".planning/phases/45-input-and-audio/45-01-PLAN.md"
  - ".planning/phases/45-input-and-audio/45-01-SUMMARY.md"
  - ".planning/phases/45-input-and-audio/45-02-PLAN.md"
  - ".planning/phases/45-input-and-audio/45-02-SUMMARY.md"
  - ".planning/phases/45-input-and-audio/45-03-PLAN.md"
  - ".planning/phases/45-input-and-audio/45-03-SUMMARY.md"
  - "CMakeLists.txt"
  - "Dockerfile.libretro"
  - "docs/libretro-core.md"
  - "src/libretro.c"
  - "tests/fixtures/audio-four-cell-game/REFERENCE-WAV-PROVENANCE.md"
  - "tests/fixtures/audio-four-cell-game/demo.vsimg"
  - "tests/fixtures/audio-four-cell-game/program.s"
  - "tests/fixtures/audio-four-cell-game/reference-16-frame.wav"
  - "tests/libretro_determinism_scan.py"
  - "tests/libretro_smoke.c"
  - "virtuasaturn_libretro.info"
covered_digest: "v4:sha256:de657511949257540a2ebca4ab89691886b1526f61a8754a872c9f6c08805630"
behavior_unverified: 0
overrides_applied: 0
---

# Phase 45: Input and audio Verification Report

**Phase Goal:** The 13 Saturn pad bits map to RetroPad and are scheduled at the current tick, the audio FIFO is drained after every advance and 526 S16 stereo frames are submitted per run at the derived `526 * fps` rate, and unsupported capabilities are declared honestly.
**Verified:** 2026-12-11T05:40:41Z
**Status:** passed
**Re-verification:** No — initial verification (no prior `45-VERIFICATION.md` existed)

## Goal Achievement

### Observable Truths

| # | Truth | Status | Evidence |
|---|-------|--------|----------|
| 1 | A RetroPad Right press schedules one event at tick 0 and the lockstep reference demo's record at `0x06020400` shows cell 2; the core's first non-black frame matches the reference's converted frame. | ✓ VERIFIED | `g_pad_map` maps Right to Saturn bit 3; `schedule_input` uses `g_total_ticks` (0 on the first run) before `advance_frame`. `tests/libretro_smoke.c:1328-1372` drives Right and requires the cell-2 record; the first non-black frame is compared pixel-for-pixel against `vs_instance_copy_video_frame` + `reference_rgb555be_to_rgb565`. Documented deviation: the demo publishes in its second 269,312-tick run, so the test holds Right until the cell-2 record appears (bounded to 6 runs) instead of asserting it after exactly one run (45-01-SUMMARY.md, Deviation 1). The intended behavior (Right moves the player) is observed. |
| 2 | Every healthy run polls once, queries exactly 13 buttons with shape `(0, RETRO_DEVICE_JOYPAD, 0, id)`, and schedules at most one event at the current tick only when the tick advanced (no duplicate/past timestamp). | ✓ VERIFIED | `src/libretro.c:144-184` (13-entry map, one loop of 13 `g_input_state` calls, `g_have_scheduled && g_total_ticks <= g_last_scheduled_tick` guard). `run_lockstep_once` and every measured block assert `g_input_polls == 1`, `g_input_state_calls == 13`, `g_input_shape_errors == 0`; a refused schedule would emit a message and the sequence asserts the message count is unchanged. |
| 3 | Saturn A is RetroPad B (id 0) and collects tokens; RetroPad A (id 8, Saturn B) is a negative control that leaves the record unchanged. | ✓ VERIFIED | `src/libretro.c:105` (`RETRO_DEVICE_ID_JOYPAD_B, 5` = Saturn A); `drive_sequence` uses mask 32 (Saturn A) to collect tokens 8/12/13 and set the win flag; the alias block (`tests/libretro_smoke.c:1634-1660`) holds each of the nine non-observed bits, including RetroPad A, at cell 2 (where token 4 is available) and requires cell/tokens/count/win unchanged. `program.s:222-295` confirms A-at-cell-2 would collect token 4 if mis-mapped. |
| 4 | Start restarts the demo (cell 1, tokens 0, count 0, win 0). | ✓ VERIFIED | `drive_sequence` mask 16 (`tests/libretro_smoke.c:1166`) requires the reset state; `program.s:200-212` decodes Start (bit 4). |
| 5 | A full 269,312-tick run drains the FIFO after every at-most-4,096-tick chunk and submits exactly 526 S16 stereo frames per run through `retro_audio_sample_batch`; an early stop submits zero frames and no batch call. | ✓ VERIFIED | `advance_frame` calls `drain_audio_fifo()` after every chunk (`src/libretro.c:327`); `submit_audio` runs once per `retro_run`. `269312 / 512 = 526` exactly (checked). Every healthy-run block asserts one batch call, 526 frames, 526 `g_audio_batch_frames`; the SLEEP control asserts 0 frames/0 batch calls and 1 tick per run; the zero-image fault control asserts 0 frames/0 batch calls. The 66-chunk pacing control ends at 526 with a final zero-frame read. Note: after the WR-01 fix a frontend that accepts fewer than offered can produce up to 4 batch calls; the normal accept path remains one call. |
| 6 | The audio fallback is batch, then per-sample, then discard; no path fabricates samples or blocks the machine. | ✓ VERIFIED | `submit_audio` (`src/libretro.c:259-293`) prefers batch, then per-sample, then discards; a zero-frame run never calls a callback. `check_audio_fallback` asserts 526 per-sample calls with no batch call, value-checks the per-sample PCM against the WAV data chunk (`memcmp`, 2,104 bytes), asserts no callback and no message with both callbacks NULL, and asserts the restored batch run submits 526 with no residual. `check_audio_short_accept` asserts the 200+200+126 short-accept resubmission delivers all 526 frames byte-identically. |
| 7 | The 16-frame logical sequence `0,0,8,0,32,0,8,0,32,0,4,0,4,0,4,32` produces a 33,664-byte PCM stream byte-identical to the committed WAV's data chunk. | ✓ VERIFIED | `tests/libretro_smoke.c:1380-1418` drives the 16 masks, one event per run at the reference's current tick, accumulates the batch PCM into `g_audio_total`, and `memcmp`s 33,664 bytes against the parsed data chunk. |
| 8 | The committed WAV is 33,708 bytes with a pinned SHA-256, and its provenance records the demo image, headless recipe and toolchain. | ✓ VERIFIED | Actual file: 33,708 bytes, SHA-256 `fc8a67f54fa09d3faa5597c9d516bbed2bc54ed290fe9af4aae374d0c680f4a5`; header parsed as PCM 1, 2 channels, 16 bits, rate 44,100, data chunk 33,664. `CMakeLists.txt:1082-1093` pins the same digest with `file(SHA256 ...)` + `FATAL_ERROR`. `REFERENCE-WAV-PROVENANCE.md` records the source `demo.vsimg` digest (`0fad450b…`), the exact headless recipe/tick count, the writer/toolchain, the "machine's own samples" statement, the Apache-2.0 redistribution note and the rate-label note. |
| 9 | The WAV's 44,100 Hz header is documented as a playback label over the synthetic cadence; the comparison is bit-exact and performs no resampling. | ✓ VERIFIED | `docs/libretro-core.md:169-173` and `REFERENCE-WAV-PROVENANCE.md:47-53` state the label; `load_wav` requires rate 44,100 and the smoke compares bytes directly with no resampling. |
| 10 | A 60-second soak of 3,590 runs submits 1,888,340 frames in 3,590 batch calls with 3,590 video callbacks and no underrun/desync message, inside a 300 s CTest timeout. | ✓ VERIFIED | `check_soak` (`tests/libretro_smoke.c:1060-1083`) loops exactly 3,590 runs and asserts `g_audio_frames == 3590 * 526 = 1,888,340`, 3,590 batch calls, 3,590 video callbacks, 3,590 polls, 46,670 queries, zero shape errors and no message. `CMakeLists.txt:1111` sets `TIMEOUT 300`. The "no underrun/desync" claim is a count-based proxy (exact 526 frames per run and no message), not a real audio-device observation. |
| 11 | Runtime capability refusals: `retro_serialize_size` 0; serialize/unserialize false; a 64-byte pattern buffer unchanged; memory data/size NULL/0 for ids 0..4, sentinel 5 and `0xFFFFFFFF`; cheat calls no-ops; the next healthy run still submits 526 frames. | ✓ VERIFIED | `src/libretro.c:585-625`; `check_capability_refusals` (`tests/libretro_smoke.c:1090-1139`) asserts each, then the post-capability block (`:1695-1705`) asserts one batch call and 526 frames. |
| 12 | The `.info` declares `savestate`, `cheats`, `memory_descriptors`, `libretro_saves`, `supports_no_game` false, `input_descriptors` and `is_experimental` true; the runtime matches; rewind/run-ahead/netplay are documented as unavailable rather than faked. | ✓ VERIFIED | `virtuasaturn_libretro.info:14-24`; `info_has_line` asserts the exact whole lines; `docs/libretro-core.md:183-208` states the save-state/rewind/run-ahead/netplay consequence. |
| 13 | A source scan finds no sleep, `nanosleep`, `clock_gettime`, `gettimeofday`, `time(` or clock-header use in `src/libretro.c`, and the scan is registered as a CTest the pinned Docker build runs; the docs and `.info` describe Phase 45 behavior and honest limits with no stale deferred-wiring or sample-discard text. | ✓ VERIFIED | `tests/libretro_determinism_scan.py` (fixed token tuple including `timespec_get(`, `clock(`, `clock_t`, `CLOCK_`, `<unistd.h>`, `<time.h>`; self-test on every invocation). I ran the self-test and the source scan locally: both PASS. `CMakeLists.txt:1117-1120` registers `libretro_determinism_scan` (15 s); `Dockerfile.libretro:33-34` runs it as a separate CTest selection with an explicit PASS echo. The plan's docs grep chain passes (title, `## Input and audio (Phase 45)`, `## Honest Phase 45 limits`, `RETRO_DEVICE_ID_JOYPAD_B`, `no wall-clock`, zero stale sentences, Phase 45 `.info` description). |

**Score:** 13/13 truths verified (0 present, behavior-unverified)

### Required Artifacts

| Artifact | Expected | Status | Details |
|----------|----------|--------|---------|
| `src/libretro.c` | 13-entry pad map, one-poll mask read, current-tick scheduling with reset bookkeeping, per-chunk drain into a 526-frame buffer, one submit with fallback | ✓ VERIFIED | 625 lines; all pieces present and called from `retro_run`/`advance_frame`; syntax-checked with `cc -std=c11 -Wall -Wextra -Werror -fsyntax-only`. |
| `tests/libretro_smoke.c` | Independent pad table, record oracle, poll/query counters, audio capture, exact per-run assertions, WAV comparison, soak, capability checks | ✓ VERIFIED | 1,722 lines, 294 `CHECK` assertions; syntax-checked. |
| `tests/fixtures/audio-four-cell-game/reference-16-frame.wav` | Committed 16-frame S16 stereo PCM reference, SHA-256 pinned | ✓ VERIFIED | 33,708 bytes; digest matches the CMake pin; data chunk 33,664 bytes with real non-zero PCM (1,536 non-zero bytes). |
| `tests/fixtures/audio-four-cell-game/REFERENCE-WAV-PROVENANCE.md` | Source, recipe, toolchain, digest and redistribution record | ✓ VERIFIED | Complete identity table, recipe, rate-label and redistribution sections. |
| `CMakeLists.txt` | WAV digest pin, WAV and `.info` smoke arguments, `TIMEOUT 300`, scan registration | ✓ VERIFIED | Lines 1082-1120; all inside the Linux-only libretro block, so the macOS headless tree is unaffected. |
| `tests/libretro_determinism_scan.py` | No-wall-clock source scan with a self-test | ✓ VERIFIED | 118 lines; self-test and clean-source scan both PASS locally. |
| `Dockerfile.libretro` | CTest selection that runs the smoke and the scan | ✓ VERIFIED | Separate `ctest -R` selections with explicit PASS echoes. |
| `docs/libretro-core.md` | Phase 45 input/audio behavior and honest limits | ✓ VERIFIED | 208 lines; required headings, mapping table, audio path and limits present; stale text removed. |
| `virtuasaturn_libretro.info` | Phase 45 description with unchanged capability flags | ✓ VERIFIED | 27 lines; flags false/true as declared; Phase 45 description. |

### Key Link Verification

| From | To | Via | Status | Details |
|------|----|-----|--------|---------|
| `src/libretro.c` | `vs_instance_schedule_input` | `read_pad_mask` → one `vs_input_event` at `g_total_ticks` before `advance_frame` | ✓ WIRED | `retro_run` calls `schedule_input(read_pad_mask())` before `advance_frame()`; the tick comes from `result.total_ticks`, never the frontend. |
| `src/libretro.c` | `vs_instance_audio_read` | `drain_audio_fifo` after every chunk appends to `g_audio_run`, then `submit_audio` | ✓ WIRED | `advance_frame` drains after each chunk; `retro_run` submits after the advance. |
| `tests/libretro_smoke.c` | The lockstep reference `vs_instance` | `vs_instance_read_memory` at `0x06020400` and `vs_instance_copy_video_frame` | ✓ WIRED | `read_record` parses the big-endian record; the first non-black frame is compared against the reference conversion. |
| `CMakeLists.txt` | `reference-16-frame.wav` | `file(SHA256 ...)` compare and the third smoke argument | ✓ WIRED | Digest gate fails configure on drift; the path is passed to `libretro_smoke`. |
| `tests/libretro_smoke.c` | The WAV data chunk | Bounded RIFF/WAVE/fmt/data parse and `memcmp` of captured batch PCM | ✓ WIRED | `load_wav` derives the data pointer and size from the bytes; the 16-run capture is compared. |
| `CMakeLists.txt` | `virtuasaturn_libretro.info` | The fourth `libretro_smoke` argument | ✓ WIRED | `VS_LIBRETRO_INFO` is passed; `load_info` reads it with exact-line checks. |
| `Dockerfile.libretro` | `tests/libretro_determinism_scan.py` | `ctest -R '^libretro_determinism_scan$'` | ✓ WIRED | Separate selection after the smoke; a missing registration fails the build. |

### Data-Flow Trace (Level 4)

| Artifact | Data Variable | Source | Produces Real Data | Status |
|----------|---------------|--------|--------------------|--------|
| `src/libretro.c` input | `mask` / `vs_input_event` | `g_input_state(0, RETRO_DEVICE_JOYPAD, 0, id)` over the 13-entry map; timestamp from `result.total_ticks` | Yes | ✓ FLOWING |
| `src/libretro.c` audio | `g_audio_run` / `g_audio_run_frames` | `vs_instance_audio_read` after every chunk | Yes (machine samples; WAV has real non-zero PCM) | ✓ FLOWING |
| `src/libretro.c` video | `g_frame` | `vs_instance_copy_video_frame` + RGB555→RGB565 conversion | Yes (Phase 44 path unchanged) | ✓ FLOWING |
| `tests/libretro_smoke.c` WAV | `g_wav_data` | Bounded read of the committed 33,708-byte file | Yes (real machine-derived PCM) | ✓ FLOWING |

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
|----------|---------|--------|--------|
| Scan self-test proves a clean sample passes and planted tokens fail | `python3 -B tests/libretro_determinism_scan.py --self-test` | `PASS self-test`, exit 0 | ✓ PASS |
| Wrapper source has no wall-clock/sleep token | `python3 -B tests/libretro_determinism_scan.py --source src/libretro.c` | `PASS no wall-clock or sleep facility`, exit 0 | ✓ PASS |
| Wrapper compiles cleanly | `cc -std=c11 -Wall -Wextra -Werror -fsyntax-only -Ithird_party/libretro -Iinclude src/libretro.c` | exit 0 | ✓ PASS |
| Smoke test compiles cleanly | same flags on `tests/libretro_smoke.c` | exit 0 | ✓ PASS |
| Docker smoke/WAV/soak (`libretro_smoke`) | `docker buildx build ... -f Dockerfile.libretro .` | Not re-run in this verification (see Evidence Boundaries); recorded PASS in `45-REVIEW-FIX.iter2.md` (iteration 1) after the fix pass `9a9c93a..942b56e` and in the plan summaries | Not observed here |
| macOS headless gate | `./scripts/check.sh --headless` | Not re-run in this verification; recorded PASS in the plan summaries. Unaffected: `VS_ENABLE_LIBRETRO` is OFF on macOS and every Phase 45 CMake change is inside the `VS_ENABLE_LIBRETRO AND UNIX AND NOT APPLE` block | Not observed here |

### Probe Execution

| Probe | Command | Result | Status |
|-------|---------|--------|--------|
| `tests/libretro_determinism_scan.py` self-test | `python3 -B tests/libretro_determinism_scan.py --self-test` | exit 0, PASS | ✓ PASS |
| `tests/libretro_determinism_scan.py` source scan | `python3 -B tests/libretro_determinism_scan.py --source src/libretro.c` | exit 0, PASS | ✓ PASS |
| `libretro_smoke` CTest (Docker) | `ctest -R '^libretro_smoke$' --no-tests=error --output-on-failure` | Not run in this verification; recorded PASS | Not observed here |
| `libretro_determinism_scan` CTest (Docker) | `ctest -R '^libretro_determinism_scan$' --no-tests=error --output-on-failure` | Not run in this verification; recorded PASS | Not observed here |

### Test Quality Audit

| Test File | Linked Req | Active | Skipped | Circular | Assertion Level | Verdict |
|-----------|-----------|--------|---------|----------|-----------------|---------|
| `tests/libretro_smoke.c` | LIB-05, LIB-06, LIB-07 | Yes | 0 | No (the WAV is machine-derived by the independent headless driver; it is a documented parity oracle, not the wrapper's own output) | Value + Behavioral (`memcmp`, record progression, exact counts, fallback values) | ✓ PASS |
| `tests/libretro_determinism_scan.py` | LIB-05 | Yes | 0 | No | Behavioral (self-test + source scan) | ✓ PASS |

**Disabled tests on requirements:** 0 → no blocker.
**Circular patterns detected:** 0. The expected WAV is generated by the headless writer from the same deterministic machine library but a different driver; the test proves the wrapper's per-run scheduling reproduces the headless all-at-once schedule. Provenance is documented and the iteration-2 review independently regenerated the pinned digest.
**Insufficient assertions:** 0.

### Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
|-------------|-------------|-------------|--------|----------|
| LIB-05 | 45-01, 45-03 | 13 Saturn pad bits map to RetroPad; Left/Right move the demo, A collects, Start restarts; input scheduled at the current tick without wall-clock sleeps | ✓ SATISFIED | `g_pad_map`, descriptor table, `drive_sequence`, alias controls, poll/query counts, `libretro_determinism_scan` (self-test + clean source PASS). |
| LIB-06 | 45-01, 45-02, 45-03 | Audio drains the FIFO after every advance and submits 526 S16 stereo frames per run through `retro_audio_sample_batch`, declaring the derived `526 * fps` rate; a 60-second run has no underrun/desync | ✓ SATISFIED | Per-chunk drain, 526-frame buffer, one normal batch submit, fallback controls, 16-frame WAV `memcmp`, 3,590-run soak counts, `retro_get_system_av_info` sample rate `526.0 * 59.83`. |
| LIB-07 | 45-03 | `retro_reset` reloads the stored `.vsimg`; `retro_serialize_size` 0; memory NULL/0; save states, cheats, rewind and netplay declared unavailable rather than faked | ✓ SATISFIED | `retro_reset` reload path, capability block, exact `.info` flags, docs limits. |

**Orphaned requirements:** none. REQUIREMENTS.md maps only LIB-05, LIB-06 and LIB-07 to Phase 45, and all three appear in the plans' `requirements` fields.

### Decision Coverage

Skipped by the gate: `{ "skipped": true, "reason": "no trackable decisions", "total": 0, "honored": 0, "not_honored": [] }`. `45-CONTEXT.md` records its decisions as Markdown bullets rather than a trackable `<decisions>` block, so there is no count to report. The decisions D-01 through D-24 cited by the plans are nevertheless reflected in the shipped code and docs (mapping, scheduling rule, audio path, capability no-ops, Docker recipe, docs).

### Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
|------|------|---------|----------|--------|
| — | — | No `TBD`/`FIXME`/`XXX` debt markers in any phase-modified file | — | None |
| — | — | No placeholder, "not yet implemented", "not yet wired" or sample-discard text in the wrapper, smoke, docs or `.info` | — | None |

The six open Info findings in `45-REVIEW-DISPOSITION.md` are recorded and non-blocking:

- **IN-01** write-only static state (`g_loaded`, `g_last_video_data`, the batch-side `g_audio_capture` copy) — dead state, no behavior change.
- **IN-02** unused `g_pad_map[].label`; the descriptor table is a second source of the mapping — maintainability only; the smoke independently checks all 13 descriptor pairs.
- **IN-03** no static assertion tying `VS_LIBRETRO_AUDIO_FRAMES` to the tick/frame cadence — the values are correct (`269312 / 512 = 526`) and tested; defensive hardening only.
- **IN-04** a misleading "Never read result after NOT_READY" comment — comment accuracy only.
- **IN-05** machine advance refusals end a run silently — unreachable with the wrapper's current inputs; no observed frozen-core path.
- **IN-06** the WAV comparison assumes a little-endian host while the build guard checks only "Linux" — the supported and tested target is Linux x86_64, and the Docker build pins amd64; no defect on the supported target.

None of these prevents the phase goal; all are quality/robustness notes, not failed truths, missing artifacts or broken links.

### Evidence Boundaries (What This Verification Did Not Observe)

- **The pinned Docker build was not re-run.** Per the phase instructions, I did not start an unbounded Docker build. The Docker-observed truths rest on the recorded PASS in `45-REVIEW-FIX.iter2.md` (iteration 1, fixes `9a9c93a..942b56e`), the plan summaries and the iteration-2 review, together with source/recipe consistency: the CMake registrations, the Dockerfile CTest selections, the digest pins, the fixture identities and the test code all match the recorded recipe.
- **The macOS headless gate was not re-run.** It is unaffected: `VS_ENABLE_LIBRETRO` is OFF on macOS, and the only CMake changes are inside the `if(VS_ENABLE_LIBRETRO AND UNIX AND NOT APPLE)` block. `src/headless.c`, `scripts/check.py`, `scripts/check.sh` and the machine sources are unchanged across the phase (empty `git diff` from the phase base).
- **No real RetroArch/Steam Deck loading, input device or audio output was observed.** The dlopen smoke proves the ABI, callbacks, machine records and machine PCM; it is not frontend or hardware truth. That owner-hardware observation is the release qualification in Phase 46 (REL-01).
- **No retail Saturn disc, BIOS, firmware or commercial-game compatibility is claimed.** The demo is an authored `.vsimg`; the phase establishes only what the smoke/WAV/soak observes.
- **The demo observes only Left, Right, Start and A.** The other nine pad bits are mapped, labelled and negative-controlled but are not guest-observable in the shipped fixture; `docs/libretro-core.md:199-201` states this limit.

### Deferred / Known Limits

| Item | Addressed In | Evidence |
|------|--------------|----------|
| Real RetroArch/Steam Deck input and audio (frontend path, owner hardware) | Phase 46 (REL-01) | `45-VALIDATION.md` Manual-Only Verifications; the summaries defer this to Phase 46; REL-01 requires a fresh Deck install to run the bundled demo with sound and controls. |
| Packaging and release (`v0.1.0`, `.info` install, tarball) | Phase 46 (REL-01..03) | Roadmap Phase 46; `docs/libretro-core.md:18-19` says packaging and release land in Phase 46. |
| A 44.1 kHz in-core resampler, PAL, multitap/analog, profiles 6-9, save states | Later milestones / not planned for v1.9 | `45-CONTEXT.md` Deferred Ideas; `docs/libretro-core.md` Honest Phase 45 limits. |

### Gaps Summary

No gaps. All 13 must-haves are verified in the codebase: the 13-entry map and one-poll/13-query scheduling at the machine's current tick, the per-chunk FIFO drain into a bounded 526-frame buffer with the batch/per-sample/discard fallback, the bit-exact WAV comparison and the 3,590-run soak, and the runtime capability refusals matched to the committed `.info`. The six open Info findings are quality notes and none blocks the phase goal. The phase goal is achieved at the wrapper/ABI boundary; real frontend and hardware observation remains the Phase 46 release qualification.

---

_Verified: 2026-12-11T05:40:41Z_
_Verifier: Claude (gsd-verifier)_
