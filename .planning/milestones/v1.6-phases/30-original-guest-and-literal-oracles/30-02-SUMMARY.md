---
phase: 30-original-guest-and-literal-oracles
plan: 02
subsystem: testing
tags: [python, oracle, vdp2, tile-plane, rgb555, cmake, test-registration]

# Dependency graph
requires:
  - phase: 30-original-guest-and-literal-oracles
    provides: the original tile guest, public-API contract CLI, runner and build fixture from Plan 30-01
  - phase: 29-cell-plane-decode-and-composition
    provides: the profile-7 tile tuple and 320x224 cell-plane composition the guest and oracle model
provides:
  - Independent Python cell-plane oracle with a mutating self-check and no emulator import
  - Literal expected vectors for SCX=0, SCX=1 and SCX=511 with the big-endian RGB555 capture layout
  - Registered original_tile_game_contract and tile_oracle_self_check tests (headless 48 -> 50)
affects: [phase 31 qualification]

# Actuals (#2632)
actuals:
  tokens: 15974
  tasks: 2
  commits: 2
plan_head_before: 4cba92dece420457028574f93f93bc6a60a75823
plan_head_after: b34d21383c4178cfdc160be604f4f5d03771b04f

# Tech tracking
tech-stack:
  added: []
  patterns:
    - Independent oracle arithmetic plus a mutation self-check and a stale-vector control
    - One contract CLI/schema shared by the builder, runner and oracle cross-check
    - Path-normalized registry content bound with a dedicated raw-stream cap

key-files:
  created:
    - tests/fixtures/original-tile-game/oracle.py
    - tests/fixtures/original-tile-game/expected-vectors.json
    - tests/tile_oracle_self_check.py
  modified:
    - CMakeLists.txt
    - scripts/check.py
    - tests/qualification_evidence_contract.py
    - tests/bounded_process.py
    - README.md
    - docs/qualification.md

key-decisions:
  - "The wrap proof uses the full 512-dot plane row: the 320-wide frame0 window cannot sample plane dot 511, so the oracle asserts frame511(x) == plane0[(511+x)&511] for every x and the windowed consequence frame511(x) == frame0(x-1) for x 1..319."
  - "The oracle reuses the existing oracle source linter (no import, no bytecode) instead of duplicating a second lint."
  - "The registered tests use the Plan 30-01 contract CLI and schema; no second consumer protocol was defined."
  - "The registry listing keeps its 60000-byte path-normalized content bound; only the raw collector cap for that one read is dedicated, and the build dir is now normalized alongside the checkout root."

patterns-established:
  - "Oracle mutation controls: one PNT word and one cell row must each change the recomputed frame, and a stale committed vector must fail the test."
  - "Cross-check through the same `<contract> --fixture <program.bin> --capture-dir <dir>` invocation the runner uses."

requirements-completed: [QUAL-01]

coverage:
  - id: D1
    description: "The independent Python oracle recomputes the literal SCX=0/1/511 frames from pinned input with its own address arithmetic; frame1(x)==frame0(x+1) for x 0..318 and the 512-dot plane wrap at SCX=511."
    requirement: QUAL-01
    verification:
      - kind: integration
        ref: "python3 -I -B tests/fixtures/original-tile-game/oracle.py --self-check"
        status: pass
      - kind: integration
        ref: "python3 -B tests/tile_oracle_self_check.py --oracle tests/fixtures/original-tile-game/oracle.py --vectors tests/fixtures/original-tile-game/expected-vectors.json --runner build/headless/original_tile_game_contract --fixture build/headless/fixtures/original-tile-game/program.bin --capture-dir build/headless/evidence/original-tile-game-oracle"
        status: pass
    human_judgment: false
  - id: D2
    description: "The headless gate runs 50 registered tests; both new tests register with no UNIX/TARGET guard and the count literals agree at 50."
    requirement: QUAL-01
    verification:
      - kind: integration
        ref: "./scripts/check.sh --headless"
        status: pass
      - kind: sanitizer
        ref: "./scripts/check.sh --headless --sanitize"
        status: pass
    human_judgment: false

# Metrics
duration: 11min
completed: 2026-12-09
status: complete
---

# Phase 30 Plan 02: Independent cell-plane oracle and 48 -> 50 registration Summary

**An independent Python cell-plane oracle recomputes the literal tile frames with its own address arithmetic, a mutation self-check falsifies stale expectations, and both Phase 30 tests register at 50 headless**

## Performance

- **Duration:** 11 min
- **Started:** 2026-12-09T23:33:42Z
- **Completed:** 2026-12-09T23:44:15Z
- **Tasks:** 2
- **Files modified:** 9 (3 created, 6 modified)

## Accomplishments

- `oracle.py` computes the 320x224 frame from the pinned register/CRAM/cell/PNT record with its own PNT index, cell byte offset, nibble shift, palette index and modulo scroll arithmetic; it imports only argparse, hashlib, json, pathlib and sys and shares no code with the emulator, contract or runner.
- `--self-check` mutates one PNT word and one cell row and requires the recomputed frame to disagree with the unmutated baseline; it also proves `frame1(x) == frame0(x+1)` for x 0..318 (one dot LEFT) and the 512-dot plane wrap at SCX=511 on the full plane row.
- `expected-vectors.json` pins the input record, literal rows for rows 0/3/7/8/100/223, frame digests and the 320x224 big-endian RGB555 capture layout (143360 bytes, bit 15 clear).
- `tile_oracle_self_check.py` lints the oracle, runs its `--self-check` as a bounded `python3 -I` child, verifies the committed vectors, cross-checks both captured frames and the wrap through the Plan 30-01 contract CLI, and runs three negative controls (PNT word, cell row, stale vector).
- Both new tests register in CMake with no UNIX/TARGET guard; `REQUIRED`/`HEADLESS`, `len(HEADLESS)`, README and `docs/qualification.md` agree at 50.

## Task Commits

Each task was committed atomically:

1. **Task 1: Independent cell-plane oracle, literal expected rows, and the mutating self-check** - `56c7294` (feat)
2. **Task 2: Oracle self-check test, cross-check via the one contract CLI, and the 48 -> 50 registration** - `b34d213` (test)

**Plan metadata:** `SUMMARY.md` committed separately; the orchestrator owns STATE.md and ROADMAP.md.

## Files Created/Modified

- `tests/fixtures/original-tile-game/oracle.py` - Independent cell-plane oracle, strict vector parser and TAP self-check.
- `tests/fixtures/original-tile-game/expected-vectors.json` - Pinned input, literal rows, frame digests and capture layout for SCX=0/1/511.
- `tests/tile_oracle_self_check.py` - Registered lint/self-check/vectors/cross-check/mutation test.
- `CMakeLists.txt` - `original_tile_game_contract` and `tile_oracle_self_check` test registrations above the final sanitizer block.
- `scripts/check.py` - Both names in `REQUIRED`/`HEADLESS` and both Python test files in the `files` identity list.
- `tests/qualification_evidence_contract.py` - `len(HEADLESS) == 50`; registry listing raw cap and build-dir normalization.
- `tests/bounded_process.py` - Optional `limit` parameter on `collect` (default `STREAM_LIMIT` unchanged).
- `README.md` - Headless count 48 -> 50.
- `docs/qualification.md` - Counts/identities and the Phase 30 GUEST-01/GUEST-02/QUAL-01 record.

## Decisions Made

- Proved the 512-dot wrap on the full 512-dot plane row. The 320-wide `frame0` window cannot sample plane dot 511, so `check_wrap` asserts `frame511(x) == plane0[(511+x)&511]` for every x and the visible consequence `frame511(x) == frame0(x-1)` for x 1..319.
- Reused the existing oracle source linter (`audio_profile_contract_runner.check_oracle_source`) instead of adding a second lint implementation.
- Kept one consumer protocol: the oracle cross-check invokes `original_tile_game_contract --fixture ... --capture-dir ...` and parses the same one-line JSON the builder and runner use.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] Registry listing crossed the shared collector cap and normalized only the checkout root**
- **Found during:** Task 2 (`./scripts/check.sh --headless --sanitize`)
- **Issue:** Adding two legitimate registrations grew the unfiltered `ctest --show-only=json-v1` raw output to 66161 bytes, above the shared 65536-byte collector cap, so `qualification_evidence_contract` failed with `stdout_truncated`/`cleanup_failure`. Its 60000-byte content bound also counted the longer sanitize build-dir path because only the checkout root was normalized.
- **Fix:** Added an optional `limit` parameter to `bounded_process.collect` (default `STREAM_LIMIT` unchanged) and gave the registry listing a dedicated 128 KiB raw cap; normalized both the checkout root and the build directory before applying the unchanged 60000-byte content bound.
- **Files modified:** `tests/bounded_process.py`, `tests/qualification_evidence_contract.py`
- **Verification:** `./scripts/check.sh --headless` and `./scripts/check.sh --headless --sanitize` both pass with 50 tests.
- **Committed in:** `b34d213` (Task 2 commit)
- **Bound impact:** No emulator time, frame-size, tick-cap, timeout or native-set bound was raised; only the test harness's raw stream cap for one trusted listing changed.

---

**Total deviations:** 1 auto-fixed (1 blocking)
**Impact on plan:** The fix was confined to test-harness plumbing; the registry content bound and every qualification bound are unchanged.

## Issues Encountered

- The first wrap check compared the 320-wide `frame0` window at `(511+x)&511`, which is out of range at x=0; fixed by exposing the full 512-dot `plane_row` and asserting the plane relation plus its windowed consequence.
- The sanitizer gate exposed the registry-listing cap described above; the headless gate alone had stayed under the cap.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- Phase 31 can run the mutant ladder and final qualification against a registered, independently oracle-checked tile guest and a 50-test headless selection.
- `./scripts/check.sh --headless` and `./scripts/check.sh --headless --sanitize` are green; the headless records remain non-canonical.
- No existing struct, enum, signature or profile 1-6 behavior changed.

---

*Phase: 30-original-guest-and-literal-oracles*
*Completed: 2026-12-09*

## Self-Check: PASSED

- All plan artifacts and this SUMMARY exist on disk.
- Task commits `56c7294` and `b34d213` are ancestors of HEAD.
- The measured commit count from `plan_head_before` is 2.
