---
phase: 37-proof-and-closure
plan: 02
subsystem: verification
tags: [qualification, ppm, headless, sanitizer, preservation-digest, installed-de-scope, bookkeeping]
dependency-graph:
  requires: [phase-34, phase-35, phase-36, phase-37-01]
  provides: [final-indexed-frame-ppm, qual-04, phase-37-qualification-record]
  affects: [milestone-audit, milestone-close]
tech-stack:
  added: []
  patterns: [bounded-presentation-converter, measured-fit-or-de-scope, live-bookkeeping-ratio]
key-files:
  created:
    - scripts/indexed_frame_ppm.py
  modified:
    - docs/qualification.md
key-decisions:
  - "The final PPM is converted from the original guest fixture's frame1.rgb555 through the pinned bit-replication rule; it is build-local, git-ignored and presentation-only."
  - "Installed evidence records an exact measured de-scope (projected 222,649 B, free 39,495 B, 505 B shortfall) rather than adding a branch or raising the cap/guard."
  - "The sanitizer gate's one known pre-existing load-sensitive original_graphics_game_contract timeout was recorded and retried once, as authorized; all Phase 37 tests passed in both runs."
metrics:
  duration: "~6 min"
  completed: "2026-12-10"
  tasks: 3
  commits: 2
  plan_head_before: fc3a365
  plan_head_after: 665dc0d
actuals:
  tokens: 2173
  tasks: 3
  commits: 2
requirements-completed: [QUAL-04]
coverage:
  - id: D1
    description: "Bounded RGB555-capture to P6-PPM converter and the 215,055-byte final indexed-frame PPM artifact"
    requirement: QUAL-04
    verification:
      - kind: integration
        ref: "scripts/indexed_frame_ppm.py --capture build/headless/evidence/indexed-frame-capture/frame1.rgb555 --out build/headless/evidence/indexed-frame.ppm"
        status: pass
    human_judgment: false
  - id: D2
    description: "Final 61-test headless and sanitizer gates on the frozen source, with no raised bound"
    requirement: QUAL-04
    verification:
      - kind: integration
        ref: "./scripts/check.sh --headless"
        status: pass
      - kind: integration
        ref: "./scripts/check.sh --headless --sanitize"
        status: pass
    human_judgment: false
  - id: D3
    description: "Profiles 1-7 preservation digest 0x13d34bad unchanged; profile-8 behavior unchanged"
    requirement: QUAL-04
    verification:
      - kind: unit
        ref: "sprite_profile_contract#preservation_digest"
        status: pass
    human_judgment: false
  - id: D4
    description: "Installed fit-or-de-scope measured (actual 221,037, projected 222,649, free 39,495, 505 B shortfall)"
    requirement: QUAL-04
    verification:
      - kind: integration
        ref: "python3 -B tests/installed_consumer.py --build-dir build/headless --no-native --inventory-only"
        status: pass
    human_judgment: false
  - id: D5
    description: "Phase 37 qualification record with mutant ladder, gates, de-scope, final PPM, bookkeeping ratio and unobserved boundary"
    requirement: QUAL-04
    verification:
      - kind: other
        ref: "docs/qualification.md#phase-37-proof-and-closure-delta (acceptance greps)"
        status: pass
    human_judgment: false
status: complete
---

# Phase 37 Plan 02: Proof and Closure Summary

**Final indexed-frame PPM from the original guest capture plus the frozen-source 61-test headless/sanitizer gates, the 0x13d34bad preservation digest, an exact installed de-scope, the live 41.41% bookkeeping ratio and the Phase 37 qualification record.**

## Performance

- **Duration:** ~6 min
- **Started:** 2026-12-10T13:31:30Z
- **Completed:** 2026-12-10T13:37:56Z
- **Tasks:** 3
- **Files modified:** 2 tracked (`scripts/indexed_frame_ppm.py`, `docs/qualification.md`) plus build-local evidence

## Accomplishments

- Produced `build/headless/evidence/indexed-frame.ppm` from the original guest fixture's `frame1.rgb555` through the pinned `c8=(c5<<3)|(c5>>2)` rule: 215,055 bytes, header `P6\n320 224\n255\n`, SHA-256 `66bc543f54776eb4df610850ab66f9828b621338b090e25b7f0e9057dfb272b8`; build-local, git-ignored, untracked, presentation-only.
- Added `scripts/indexed_frame_ppm.py`, a standard-library converter that confines output to the build tree, rejects symlinks and outside paths, bounds the capture to 143,360 bytes, validates bit-15-clear words, and writes atomically with partial-file cleanup.
- Passed the final gates on the frozen source at HEAD `eba2cf7`: `./scripts/check.sh --headless` 61/61 (build 1.29 s, CTest 31.31 s) and `./scripts/check.sh --headless --sanitize` 61/61 (build 1.04 s, CTest 52.96 s), with no time, size or tick bound raised.
- Recorded the profiles 1-7 preservation digest `0x13d34bad` (unchanged; profile-8 behavior unchanged, no separate digest claimed).
- Measured the installed fit-or-de-scope on both trees: actual 221,037 B of the 262,144 B cap, free 41,107 B, guard slack 1,107 B; the 1,612 B fixture projects 222,649 B total, 39,495 B free and a 505 B shortfall against the 40,000 B guard — disposition de-scope, cap and guard unchanged.
- Measured the live milestone-wide bookkeeping ratio from `3d67d1c`: total 128, bookkeeping 53, ratio 41.41%, limit 45%, status pass.
- Added the `## Phase 37 proof and closure delta` to `docs/qualification.md` with the mutant ladder, final gates, digests, de-scope, PPM, bookkeeping ratio and the unobserved boundary (native/AppKit, Saturn hardware timing, retail/firmware/disc boot, other hosts).

## Task Commits

Each task was committed atomically:

1. **Task 1: Final indexed-frame PPM end-to-end from the original guest capture** - `eba2cf7` (feat)
2. **Task 2: Final headless and sanitizer gates, preservation digests and installed fit-or-de-scope** - no commit (the only output, `build/headless/evidence/phase37-gates.json`, is build-local and git-ignored; force-adding it is forbidden)
3. **Task 3: Live bookkeeping ratio and the Phase 37 qualification record** - `665dc0d` (docs)

**Plan metadata:** SUMMARY commit (docs: complete plan) — orchestrator-owned metadata commit.

_Note: Task 2 is measurement-only; its artifact is intentionally untracked. All measured numbers live in `build/headless/evidence/phase37-gates.json` and `build/headless/evidence/bookkeeping-ratio.json`._

## Files Created/Modified

- `scripts/indexed_frame_ppm.py` - Bounded RGB555-capture to P6-PPM presentation converter (new).
- `docs/qualification.md` - Added the Phase 37 proof and closure delta (81 lines).
- `build/headless/evidence/indexed-frame.ppm` - Final PPM artifact (build-local, git-ignored, 215,055 B).
- `build/headless/evidence/indexed-frame-capture/frame0.rgb555`, `frame1.rgb555` - Guest captures (build-local, git-ignored).
- `build/headless/evidence/phase37-gates.json` - Measured gate and inventory evidence (build-local, git-ignored).
- `build/headless/evidence/bookkeeping-ratio.json` - Measured milestone bookkeeping ratio (build-local, git-ignored).

## Decisions Made

- The final PPM is generated from the original indexed guest fixture (not a synthetic frame) so the milestone's visible artifact derives from the same guest that proves the indexed/priority behavior.
- The installed evidence is recorded as an exact measured de-scope (505 B shortfall) rather than attempting a compaction or raising the 262,144 B cap / 40,000 B guard.
- The sanitizer gate's first run failed only in the known pre-existing load-sensitive `original_graphics_game_contract` 10 s child; per the plan, it was recorded and retried once, and the retry passed all 61 tests. The final measured times in the evidence are from the passing retry.

## Deviations from Plan

None functional. One operational note: Task 2 produced no tracked commit because its sole output is the git-ignored build-local evidence JSON; force-adding ignored artifacts is prohibited. The measured evidence is present on disk and referenced by the qualification record.

## Issues Encountered

- The first combined-verify sanitizer run failed with `required_tests_not_passed`, caused solely by the known pre-existing load-sensitive `original_graphics_game_contract` child timing out at 10.12 s against its 10 s CTest timeout. All Phase 37 tests (`indexed_mutant_contract`, `sprite_profile_contract`, `original_indexed_game_contract`, `indexed_oracle_self_check`) passed. One authorized retry passed all 61 tests in 52.96 s.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- QUAL-04 evidence is complete and recorded; QUAL-03 was delivered by plan 37-01.
- v1.7 is ready for the milestone audit/close: frozen source gates green, preservation digests unchanged, installed evidence de-scoped with exact numbers, and the unobserved boundary stated.
- Push, tag and release remain owner-gated.

## Self-Check: PASSED

- `scripts/indexed_frame_ppm.py` exists and contains `def convert`, `P6`, `143360`, `sha256`.
- `build/headless/evidence/indexed-frame.ppm` exists at 215,055 bytes with the `P6\n320 224\n255\n` header and SHA-256 `66bc543f54776eb4df610850ab66f9828b621338b090e25b7f0e9057dfb272b8`; `git check-ignore` succeeds and the file is untracked.
- `git diff --stat -- src include` is empty; no product bound was raised.
- Both gate evidence records report 61 tests, all `run`, none failed.
- Acceptance greps on `docs/qualification.md`: `Phase 37 proof and closure delta` 1, `Headless count: 61` 1, `0x13d34bad` 2, `222,649` 1, `39,495` 1, `505 B shortfall` 1, `indexed-frame.ppm` 1, `live milestone-wide bookkeeping ratio` 1, `unobserved boundary is` 1.
- Commits `eba2cf7` and `665dc0d` exist on `main`.

---
*Phase: 37-proof-and-closure*
*Completed: 2026-12-10*
