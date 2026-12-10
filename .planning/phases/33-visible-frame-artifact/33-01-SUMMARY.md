---
phase: 33-visible-frame-artifact
plan: 01
subsystem: headless-observability
tags: [ppm, rgb555, frame-artifact, headless-cli, comparator, profile-7]

# Dependency graph
requires:
  - phase: 32-boundary-process-brakes-and-determinism-floor
    provides: preserved profiles 1-7 behavior, determinism floor and headless gate
  - phase: 30-original-guest-and-literal-oracles
    provides: original profile-7 tile guest fixture (program.bin) and the public-API tile contract pattern
provides:
  - build-tree `virtuasaturn-headless --frame IMAGE --profile 6|7 --ticks N --out PPM` mode
  - 215,055-byte PPM P6 writer with a bounded JSON sidecar (profile, tick, frame_id, geometry, stride, pinned rule)
  - independent `frame_artifact_contract` comparator that re-runs the guest and compares every payload byte
affects: [33-02 (WAV + typed controls + 57-test registration), 37 (final PPM artifact)]

# Actuals (#2632) — same estimateTokens scale (chars/4 over the realized diff)
actuals:
  tokens: 6145
  tasks: 2
  commits: 2
  plan_head_before: 9ac68d25e3efe36560fe05e204b3a876eae23ae9
  plan_head_after: 0be615d827df0d3852be0b164bd152ffc482c3b3

tech-stack:
  added: []
  patterns:
    - "Build-tree frame mode: bounded regular-file read, 4096-tick advance chunks, public vs_instance_copy_video_frame copy"
    - "Fail-closed artifact writer: typed JSON failure detail + partial PPM/sidecar removal"
    - "Independent comparator: re-run the guest and convert the actual copied bytes rather than trusting the CLI sidecar"

key-files:
  created:
    - tests/frame_artifact_contract.c
  modified:
    - src/headless.c
    - CMakeLists.txt

key-decisions:
  - "Record the advance result's total_ticks at the first VS_OK copy so the CLI and comparator report the same observed tick (475136 for the fixture)."
  - "Treat a zero tick budget as frame_unavailable rather than writing an empty artifact; no complete artifact exists without a published frame."
  - "Keep the artifact build-local and presentation-only: no install, no commit, no correctness or release claim; sidecar carries presentation_only=true and release_claim=false."

patterns-established:
  - "Frame artifact: exact 15-byte P6 header + 215,040 payload; sidecar separately bounded under 4,096 bytes."
  - "Pinned RGB555-to-8-bit rule: r8=(r5<<3)|(r5>>2); g8=(g5<<3)|(g5>>2); b8=(b5<<3)|(b5>>2), big-endian B[14:10]/G[9:5]/R[4:0]."

requirements-completed: [OBS-01]

coverage:
  - id: D1
    description: "Build-tree `--frame` mode runs the original profile-7 guest and writes a 215,055-byte PPM with a complete sidecar (profile, tick, frame_id, geometry, stride, pinned rule)."
    requirement: OBS-01
    verification:
      - kind: integration
        ref: "build/headless/virtuasaturn-headless --frame build/headless/fixtures/original-tile-game/program.bin --profile 7 --ticks 1048576 --out build/headless/evidence/frame-artifact/frame.ppm"
        status: pass
    human_judgment: false
  - id: D2
    description: "PPM pixels equal the actual vs_instance_copy_video_frame bytes under the pinned bit-replication rule; the comparator independently converts the copied frame."
    requirement: OBS-02
    verification:
      - kind: integration
        ref: "build/headless/frame_artifact_contract --fixture build/headless/fixtures/original-tile-game/program.bin --ppm build/headless/evidence/frame-artifact/frame.ppm --control none"
        status: pass
    human_judgment: false

duration: 3min
completed: 2026-12-10
status: complete
---

# Phase 33 Plan 01: Visible Frame Artifact Summary

**Build-tree `--frame` mode writes a 215,055-byte PPM P6 from the actual published profile-7 frame, with a bounded sidecar, and an independent comparator proves every payload byte under the pinned RGB555-to-8-bit rule.**

## Performance

- **Duration:** 3 min
- **Started:** 2026-12-10T06:19:23Z
- **Completed:** 2026-12-10T06:21:41Z
- **Tasks:** 2
- **Files modified:** 3 (2 changed, 1 created)

## Accomplishments

- Added `--frame IMAGE [--profile 6|7] [--ticks N] --out PPM` to `virtuasaturn-headless`, leaving the existing lifecycle, `--diagnostic`, `--interaction` and `--tracer` modes unchanged.
- The PPM is exactly 215,055 bytes: the 15-byte `P6\n320 224\n255\n` header plus a 215,040-byte RGB24 payload converted from the copied big-endian RGB555 frame under the pinned bit-replication rule.
- The sidecar carries exactly `schema_version`, `profile`, `tick`, `frame_id`, `width`, `height`, `stride`, `format`, `pixel_payload_bytes`, `total_bytes`, `rgb555_to_8bit`, `rgb555_to_8bit_rule`, `presentation_only` and `release_claim`, and stays under 4,096 bytes.
- Fail-closed behavior: `--ticks 0` exits 1 with `frame_unavailable` and leaves no PPM or sidecar; guest faults, no-progress advances, copy refusals, oversized/invalid arguments and write failures all return typed nonzero details.
- Added `tests/frame_artifact_contract.c`, which re-runs the original guest, independently converts the actual `vs_instance_copy_video_frame` bytes and compares the CLI header, payload and total byte for byte.

## Task Commits

Each task was committed atomically:

1. **Task 1: End-to-end profile-7 `--frame` PPM path with sidecar metadata** — `43d7334` (feat)
2. **Task 2: Independent equality comparator against the actual copied frame** — `0be615d` (test)

## Files Created/Modified

- `src/headless.c` — new `--frame` dispatch, `frame_main`, PPM/sidecar writers, RGB555-to-RGB24 conversion and bounded argument parsing.
- `tests/frame_artifact_contract.c` — independent comparator against the actual copied frame.
- `CMakeLists.txt` — `frame_artifact_contract` build target linked to `virtuasaturn` and dependent on `original_tile_game_fixture` (no CTest registration in this plan).

## Verification Evidence

- Task 1 `<automated>`: PASS — CLI record `status=pass`, `pixel_payload_bytes=215040`, PPM length 215,055 with exact header; sidecar agrees on `frame_id=1`, `tick=475136`, `stride=640`, `rgb555_to_8bit=bit_replication`.
- Task 2 `<automated>`: PASS — comparator record `{"status":"pass","frame_id":1,"tick":475136,"payload_bytes":215040,"total_bytes":215055}`, matching the CLI tick and frame_id.
- Comparator negative paths exercised: one mutated payload byte → `wrong_pixel`; 100-byte PPM → `ppm_size`; wrong first header byte → `ppm_header`; missing fixture → `image`; each exits 1.
- `--ticks 0` → `{"status":"fail","detail":"frame_unavailable"}` exit 1 with no PPM or sidecar left behind.
- Argument refusals exit 2: profile 5, ticks 2,097,153, missing `--out`, duplicate `--out`, unknown flag.
- `./scripts/check.sh --headless`: PASS, exit 0, 56-test selection, 0 failed, 0 skipped, `frame_artifact_contract` not registered (reserved for Plan 33-02).

## Decisions Made

- Recorded `last_result.total_ticks` at the first `VS_OK` copy, so the CLI and comparator both report the first published frame at tick 475136.
- A zero tick budget is `frame_unavailable`, not an empty artifact: the loop never runs and no complete artifact is written.
- Kept `--frame` build-tree-only and additive: no install surface, no dependency, no `appkit_host.m` change and no product tick/size bound raised.

## Deviations from Plan

None - plan executed exactly as written.

## Issues Encountered

None.

## Known Stubs

None.

## Threat Flags

None beyond the plan's threat model: T-33-01 (conversion/sidecar tampering) is mitigated by the independent byte-for-byte comparator and exact size/rule checks; T-33-02 (bounded path/write DoS) is mitigated by the existing bounded regular-file reader, the 2,097,152 tick cap, exact-size writes, checked `fwrite`/`fclose` and partial-artifact removal. No package install and no new dependency.

## Next Phase Readiness

- Plan 33-02 can add the optional profile-5 WAV, the typed wrong-pixel/truncated/missing controls and the 57-test CTest registration on top of this comparator and CLI.
- OBS-02's equality half is demonstrated here; its wrong-pixel/truncated control half remains for 33-02.

---
*Phase: 33-visible-frame-artifact*
*Completed: 2026-12-10*

## Self-Check: PASSED

- `tests/frame_artifact_contract.c` exists.
- Task commits `43d7334` and `0be615d` are ancestors of HEAD.
