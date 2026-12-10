---
phase: 33-visible-frame-artifact
plan: 02
subsystem: headless-observability
tags: [wav, typed-controls, frame-artifact, headless-cli, ctest-registration, presentation]

# Dependency graph
requires:
  - phase: 33-visible-frame-artifact
    provides: Plan 33-01 build-tree `--frame` PPM path, sidecar and independent comparator
provides:
  - optional profile-5 WAV path in `--frame` (S16 stereo 44,100 Hz, bounded data)
  - typed wrong-pixel, truncated-frame and missing-frame controls
  - registered `headless_frame_artifact` CTest (57-test headless selection)
  - presentation-not-correctness record and the Phase 33 qualification delta
affects: [37 (final PPM artifact)]

# Actuals (#2632) — same estimateTokens scale (chars/4 over the realized diff)
actuals:
  tokens: 13368
  tasks: 3
  commits: 3
  plan_head_before: e9042e001adfd51ed397ac64f0e87be8c66b4e26
  plan_head_after: 42a1d1be8c3122188e7ea14ffb0a848696ff5abf

tech-stack:
  added: []
  patterns:
    - "Bounded WAV writer: 44-byte canonical RIFF/WAVE header + little-endian S16 PCM from a drained FIFO"
    - "Typed comparator controls: inject one fault, require the exact public API status, print a typed detail"
    - "Build-local artifact harness: temp dir under --work-dir, git-ignored/untracked assertions, 20 s child deadline"

key-files:
  created:
    - tests/headless_frame_record.py
    - .planning/phases/33-visible-frame-artifact/33-PRESENTATION.md
  modified:
    - src/headless.c
    - tests/frame_artifact_contract.c
    - CMakeLists.txt
    - scripts/check.py
    - tests/qualification_evidence_contract.py
    - README.md
    - docs/qualification.md

key-decisions:
  - "Drain the profile-5 audio FIFO after every 4096-tick advance so the FIFO preflight never refuses the next advance; cap the WAV data at 65,536 bytes."
  - "Keep the zero tick budget fail-closed at frame_unavailable with no PPM or sidecar; a WAV run with zero ticks is an empty bounded header, never a frame claim."
  - "Register the harness with build-dir relative runner/contract/fixture paths so the filtered json-v1 selection stays under the existing 64 KiB collector guard; the guard is unchanged."
  - "State plainly that the artifact is presentation, not correctness, is build-local, is not installed or committed, and makes no release claim."

patterns-established:
  - "WAV path: profile-5 advance + drain loop, 44-byte RIFF/WAVE, S16 stereo 44,100 Hz, data == frames*4."
  - "Control detail format: status/detail/control plus api_status (4 for VS_LIMIT_EXCEEDED, 6 for VS_NOT_READY)."

requirements-completed: [OBS-02]

coverage:
  - id: D1
    description: "Optional profile-5 WAV on the literal schedule is a bounded 44-byte-header RIFF/WAVE, S16 stereo 44,100 Hz, data == frames*4, with nonzero samples."
    requirement: OBS-01
    verification:
      - kind: integration
        ref: "build/headless/virtuasaturn-headless --frame build/headless/fixtures/audio-four-cell-game/program.bin --profile 5 --ticks 5242880 --wav build/headless/evidence/frame-artifact/audio.wav --input-start 1048576 --input-step 262144 --buttons 32,4,32,0,32,8,0,40,0,8,32,0,32,16,4,32"
        status: pass
    human_judgment: false
  - id: D2
    description: "Wrong-pixel, truncated-frame and missing-frame controls fail closed with typed details and the exact API statuses 4 and 6; the registered harness proves the PPM, sidecar, controls, WAV and zero-budget cases."
    requirement: OBS-02
    verification:
      - kind: integration
        ref: "ctest --test-dir build/headless -R '^headless_frame_artifact$' --output-on-failure"
        status: pass
    human_judgment: false

duration: 10min
completed: 2026-12-10
status: complete
---

# Phase 33 Plan 02: Visible Frame Artifact Completion Summary

**The optional profile-5 WAV, three typed fail-closed controls, the registered `headless_frame_artifact` test (57-test headless gate) and the presentation-not-correctness record are complete.**

## Performance

- **Duration:** 10 min
- **Completed:** 2026-12-10
- **Tasks:** 3
- **Commits:** 3
- **Files modified:** 9 (2 created, 7 modified)

## Accomplishments

- Extended `--frame` with `--wav PATH`, `--input-start N`, `--input-step N` and `--buttons a,b,c` (up to 16 values). `--wav` is admitted only with `--profile 5`; at least one of `--out` and `--wav` is required; profiles 6/7 keep their existing PPM output unchanged.
- The profile-5 path advances in 4096-tick chunks up to 8,388,608 ticks, drains the audio FIFO after every advance into a 256-frame buffer, and writes a 44-byte canonical RIFF/WAVE header with PCM `fmt `, 2 channels, 44,100 Hz, byte rate 176,400, block align 4, 16 bits, and `data == frames*4`. The data is capped at 65,536 bytes; a WAV overrun fails with `wav_limit`.
- Extended `tests/frame_artifact_contract.c` with `--control wrong-pixel|truncated-frame|missing-frame` alongside `none`. `missing-frame` requires `VS_NOT_READY` (6) before any advance; `truncated-frame` requires `VS_LIMIT_EXCEEDED` (4) for a one-byte-short capacity and rejects a 215,039-byte payload; `wrong-pixel` flips exactly one payload byte and requires the comparator to reject it.
- Added `tests/headless_frame_record.py`, which runs the CLI profile-7 PPM and sidecar, the comparator `none` and the three controls, the profile-5 WAV on the literal schedule, the `--ticks 0` failure, and asserts every produced artifact is under `--work-dir`, git-ignored and untracked. Every `bounded_process.collect` call uses `deadline=20`.
- Registered `headless_frame_artifact` with `TIMEOUT 30` and `RESOURCE_LOCK vs_build_tree` above the last-statement sanitizer block; updated `REQUIRED`/`HEADLESS`, the `len(HEADLESS) == 57` invariant, `LOCK_GROUPS["vs_build_tree"]` and the README prose to 57.
- Added the Phase 33 qualification delta and `33-PRESENTATION.md` with the exact bounds, the pinned bit-replication rule, the three controls, the presentation-not-correctness statement, the no-release claim and the unobserved boundary.

## Task Commits

Each task was committed atomically:

1. **Task 1: Optional profile-5 WAV path** — `b4e5e1c` (feat)
2. **Task 2: Typed controls and the registered harness** — `4e5d8a3` (test)
3. **Task 3: Registration, count literals and presentation record** — `42a1d1b` (test)

## Files Created/Modified

- `src/headless.c` — `--wav`/input flags, profile-5 advance+drain loop, WAV writer, typed failures.
- `tests/frame_artifact_contract.c` — `compare_frame` helper and the three typed controls.
- `tests/headless_frame_record.py` — registered end-to-end harness (created).
- `CMakeLists.txt` — `headless_frame_artifact` registration, `RESOURCE_LOCK`, `TIMEOUT 30`, audio fixture dependency.
- `scripts/check.py` — `headless_frame_artifact` in `REQUIRED` and `HEADLESS`.
- `tests/qualification_evidence_contract.py` — `len(HEADLESS) == 57` and the `vs_build_tree` lock membership.
- `README.md` — headless prose count 51 → 57.
- `docs/qualification.md` — Phase 33 delta.
- `.planning/phases/33-visible-frame-artifact/33-PRESENTATION.md` — presentation record (created).

## Verification Evidence

- Task 1 `<automated>`: PASS. WAV run printed `{"status":"pass","profile":5,"ticks":5242880,"frames":10240,"wav_bytes":40960,"rate":44100,"channels":2,"bits":16,"presentation_only":true}`; the file is 41,004 bytes with a 44-byte RIFF/WAVE header, `data == frames*4`, and nonzero S16 samples. The profile-7 PPM path is unchanged: `tick=475136`, `frame_id=1`, 215,055 bytes.
- Task 2 `<automated>`: PASS. `headless_frame_artifact: PASS`; controls printed `wrong_pixel`, `truncated_frame` (`api_status=4`) and `missing_frame` (`api_status=6`), each exit 1; the `--ticks 0` case exits 1 with `frame_unavailable` and leaves no PPM or sidecar.
- Task 3 `<automated>`: PASS. `./scripts/check.sh --headless` reports `pass` (non-canonical), 57 tests, 0 failed, 0 skipped; `headless_frame_artifact` ran and passed in 0.45 s. The filtered json-v1 selection is 65,434 bytes, under the unchanged 65,536-byte collector guard.
- Acceptance greps: `CMakeLists.txt` 2, `scripts/check.py` 2, `len(HEADLESS),57` 1, qualification contract 1, `the 57 tests` 1, Phase 33 delta 1; `33-PRESENTATION.md` contains `presentation, not correctness`, `215,040`, `not installed` and `no release claim`.

## Decisions Made

- Drained after every profile-5 advance so the FIFO preflight never refuses the next advance; the FIFO capacity (256 frames) comfortably exceeds the 8-frame worst case per 4096-tick advance.
- Kept `--ticks 0` fail-closed at `frame_unavailable` with no artifact; a zero-tick WAV run is an empty bounded header, never a frame claim.
- The plan's phrase "16 events ending at 5,242,880" conflates the literal schedule end (5,242,880) with the last event tick (4,980,736). The implementation uses the oracle's 16-event schedule (`start=1,048,576`, `step=262,144`) and the 5,242,880 run budget, so the run reaches the schedule end as intended.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] Registered the harness with build-dir relative paths**
- **Found during:** Task 3
- **Issue:** With the 57th test, the filtered `ctest --show-only=json-v1` selection reached 65,668 bytes, over `check.py`'s 65,536-byte collector guard. The plan forbids changing any guard, so the gate failed with `selection_collection`.
- **Fix:** Registered the test with `./$<TARGET_FILE_NAME:...>` for the runner/contract and build-dir relative `fixtures/...` paths and `--work-dir .`. The test working directory is the build dir, so the paths resolve; the selection is now 65,434 bytes. The 64 KiB guard and every deadline/tick/size cap are unchanged.
- **Files modified:** `CMakeLists.txt`
- **Commit:** `42a1d1b`

No other deviations. No product time, size or tick bound was raised; profiles 1-7 behavior and digests are preserved (`determinism_replay` passed); no dependency was added.

## Issues Encountered

- The first registration used bare target names, which `subprocess.Popen` searches on `PATH` rather than the build directory; the harness reported `FAIL process`. Fixed by prefixing `./` in the registration.

## Known Stubs

None.

## Threat Flags

None beyond the plan's threat model. T-33-03 is mitigated by the typed controls and the exact `VS_LIMIT_EXCEEDED`/`VS_NOT_READY` statuses; T-33-04 is mitigated by the sidecar non-claim flags, the presentation record, the qualification delta and the harness's git-ignored/untracked assertions. T-33-SC: no package install and no new dependency.

## Next Phase Readiness

- OBS-02 is complete: the PPM equality, the wrong-pixel control and the truncated-frame control are registered in the headless gate.
- OBS-01's optional profile-5 WAV half is available and bounded.
- The artifact remains build-local, git-ignored and untracked; Phase 37 can reuse the PPM path for the final artifact.

## Self-Check: PASSED

- `tests/headless_frame_record.py`, `tests/frame_artifact_contract.c` and `33-PRESENTATION.md` exist.
- Task commits `b4e5e1c`, `4e5d8a3` and `42a1d1b` are ancestors of HEAD.
- `./scripts/check.sh --headless` passes 57 tests.
