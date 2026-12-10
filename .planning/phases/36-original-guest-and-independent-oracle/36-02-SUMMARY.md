---
phase: 36-original-guest-and-independent-oracle
plan: 02
subsystem: qualification
tags: [profile-8, indexed-sprite, priority, independent-oracle, python-stdlib, headless]
requires:
  - phase: 36-01
    provides: original profile-8 guest, two literal frames through the public C contract, 59-test headless selection
  - phase: 34
    provides: frozen indexed/priority gate rules
provides:
  - standard-library-only independent indexed/priority oracle with its own address arithmetic
  - mutating self-check for one PNT row word and one sprite source row word
  - guest capture cross-check and stale-vector control
  - 60-test headless selection
affects:
  - docs/qualification.md
  - Phase 37 mutant ladder and proof
tech-stack:
  added: []
  patterns:
    - independent Python oracle linted before execution, run as a bounded child and loaded from a fresh module
    - byte-for-byte regenerated expected vectors plus a stale-vector control
key-files:
  created:
    - tests/fixtures/original-indexed-game/oracle.py
    - tests/fixtures/original-indexed-game/expected-vectors.json
    - tests/indexed_oracle_self_check.py
  modified:
    - CMakeLists.txt
    - scripts/check.py
    - tests/qualification_evidence_contract.py
    - docs/qualification.md
decisions:
  - The oracle treats a transparent tile as not competing, so the sprite falls through at frame-1 x=2 even though PRISA=2 < PRINA=3; this matches the guest's literal frame and the frozen gate's priority-0 transparency rule.
  - The oracle stores the sprite source at cmdsrca*8 and reads one byte per pixel, high nibble on even x, matching the core's 4bpp source decode.
  - The registered test pins the contract schema and priority [1,3] but not the measured ticks, so the oracle test observes frames rather than duplicating the guest runner's tick pin.
  - The first sanitizer run's known pre-existing original_graphics_game_contract child timeout is recorded and retried once, not reported as a Phase 36 failure.
metrics:
  duration: 00:05:00
  completed: 2026-12-10
status: complete
actuals:
  tokens: 12333
  tasks: 2
  commits: 2
  plan_head_before: 5559ec946f1d4060495069df2e41945dfadeb01b
  plan_head_after: b9d11fbfb125f57d96a207147e5fa6f9e783e1b2
requirements-completed: [QUAL-02]
coverage:
  - id: D1
    description: "Independent standard-library-only Python oracle recomputes both profile-8 indexed/priority frames with its own address arithmetic and a mutating self-check."
    requirement: QUAL-02
    verification:
      - kind: integration
        ref: "ctest --test-dir build/headless -R '^indexed_oracle_self_check$'"
        status: pass
      - kind: unit
        ref: "python3 -I tests/fixtures/original-indexed-game/oracle.py --self-check"
        status: pass
    human_judgment: false
  - id: D2
    description: "The oracle is registered in the 60-test headless selection with no product bound raised and profiles 1-7 preserved."
    requirement: QUAL-02
    verification:
      - kind: integration
        ref: "./scripts/check.sh --headless"
        status: pass
      - kind: integration
        ref: "./scripts/check.sh --headless --sanitize"
        status: pass
    human_judgment: false
---

# Phase 36 Plan 02: Independent indexed/priority oracle Summary

A standard-library-only Python oracle recomputes both profile-8 indexed/priority
frames with its own PNT, cell, CRAM, sprite and priority address arithmetic,
matches the guest's 143360-byte captures byte for byte, and fails closed when
one PNT row word, one sprite source row word or one committed literal is
mutated. The deliberate headless count moves 59 -> 60.

## Performance

- **Duration:** 00:05:00
- **Started:** 2026-12-10T11:49:15Z
- **Completed:** 2026-12-10T11:54:11Z
- **Tasks:** 2
- **Files modified:** 7 (3 created, 4 modified)

## Accomplishments

- `tests/fixtures/original-indexed-game/oracle.py` is an independent reference
  that imports only `argparse`, `hashlib`, `json`, `pathlib` and `sys`, shares
  no helper with the core, the C contract or the runner, and reads only the
  files named on its command line. It recomputes the one-word PNT cell, the
  4bpp cell byte offset, the `palette*16+dot` CRAM lookup, the 8x1 indexed
  source nibbles, the in-surface test and the per-pixel priority comparator.
- Frame 0 (`PRINA=1`) and frame 1 (`PRINA=3`) are byte-identical to the guest
  captures. The oracle and the captures agree that the frames differ only at
  row 0 x=0 and x=3; the transparent tile at x=2 falls through to the sprite in
  both.
- The `--self-check` TAP mutates PNT cell 16 (`0x0100` -> `0x0101`) and sprite
  source word 0 (`0x1011` -> `0x1111`) and requires each recomputed frame to
  disagree, asserting the exact x=1 pixel change (`0x001F` -> `0x0000` and
  `0x001F` -> `0x7C00`). The registered test repeats both controls and adds a
  stale-vector control.
- `expected-vectors.json` is byte-for-byte reproducible from the oracle's
  deterministic `vectors_text`; it carries the pinned input, both frame
  digests and literal rows, the frame relation and both mutation controls.
- `indexed_oracle_self_check` is registered with `TIMEOUT 30`, added to
  `REQUIRED` and `HEADLESS`, and the deliberate count moves 59 -> 60. No
  product time, size or tick bound is raised; profiles 1-7 are untouched.

## Task Commits

Each task was committed atomically:

1. **Task 1: Independent oracle frame 0 and the mutating self-check** - `4274486` (feat)
2. **Task 2: Second frame, cross-check, vectors, registration and the count update** - `b9d11fb` (feat)

## Files Created/Modified

- `tests/fixtures/original-indexed-game/oracle.py` - independent oracle, vectors and TAP self-check.
- `tests/fixtures/original-indexed-game/expected-vectors.json` - pinned input, both frame digests and literal rows, relation and mutation controls.
- `tests/indexed_oracle_self_check.py` - bounded self-check runner, guest capture cross-check, mutation and stale-vector controls.
- `CMakeLists.txt` - `indexed_oracle_self_check` registration with `TIMEOUT 30`.
- `scripts/check.py` - the new test in `REQUIRED` and `HEADLESS`.
- `tests/qualification_evidence_contract.py` - deliberate count 59 -> 60.
- `docs/qualification.md` - Phase 36 oracle delta and measured gates.

## Decisions Made

- The comparator treats a transparent tile as not competing, so the sprite
  falls through at frame-1 x=2 despite `PRISA=2 < PRINA=3`. This is the only
  reading consistent with the guest's literal frame and the frozen gate's
  "priority 0 is transparent" rule.
- The oracle stores the sprite source at `cmdsrca*8` and reads one byte per
  pixel (high nibble on even x, low on odd), matching the core's 4bpp decode.
- The oracle test validates the contract schema and `priority` [1,3] but does
  not pin the measured ticks; the guest runner already owns that measurement.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] `INPUT` was listed in the callable interface**
- **Found during:** Task 2 targeted `ctest`.
- **Issue:** `load_oracle` required every `INTERFACE` name to be callable; the
  module's `INPUT` is a dict, so the test failed with `oracle_interface:INPUT`.
- **Fix:** Removed `INPUT` from the callable tuple and checked it separately as
  a dict.
- **Files modified:** `tests/indexed_oracle_self_check.py`.
- **Verification:** Both targeted tests pass.
- **Committed in:** `b9d11fb` (Task 2 commit).

**2. [Rule 1 - Bug] Transparent-tile fall-through in the priority rule**
- **Found during:** Task 2 frame-1 literal work.
- **Issue:** The plan's priority sentence omits the case where the tile is
  transparent but `PRISA < PRINA`; a literal reading would publish `0x0000` at
  frame-1 x=2, but the guest and the gate's transparency rule publish the
  sprite blue `0x7C00`.
- **Fix:** Implemented the core-compatible comparator: a transparent tile does
  not compete, so the sprite wins when it is visible. The expected frame-1
  literals and the relation confirm the fix.
- **Files modified:** `tests/fixtures/original-indexed-game/oracle.py`.
- **Verification:** `indexed_oracle_self_check` and
  `original_indexed_game_contract` pass.
- **Committed in:** `b9d11fb` (Task 2 commit).

### Known Pre-existing Condition

- The first `./scripts/check.sh --headless --sanitize` run failed only in the
  pre-existing load-sensitive `original_graphics_game_contract` 10 s child
  (10.09 s). Both Phase 36 tests passed in that run. The authorized retry
  passed all 60 tests (build 1.08 s, CTest 33.22 s). This is recorded, not
  reported as a Phase 36 failure.

**Total deviations:** 2 auto-fixed (1 blocking, 1 bug) plus 1 known
pre-existing sanitizer condition.
**Impact on plan:** No scope creep; the fixes are test-harness correctness and
the frozen priority semantics.

## Issues Encountered

None beyond the deviations above.

## User Setup Required

None - no external service configuration required.

## Verification Evidence

- `python3 -I tests/fixtures/original-indexed-game/oracle.py --self-check`
  prints `TAP version 13`, six `ok` points and
  `# indexed oracle self-check: PASS`.
- `ctest --test-dir build/headless -R
  '^(original_indexed_game_contract|indexed_oracle_self_check)$'` passed both
  tests (0.39 s and 0.65 s).
- `./scripts/check.sh --headless` passed the 60-test selection (build 1.09 s,
  CTest 14.04 s), including `original_indexed_game_contract` (0.41 s) and
  `indexed_oracle_self_check` (0.67 s).
- `./scripts/check.sh --headless --sanitize` passed all 60 tests on the
  authorized retry (build 1.08 s, CTest 33.22 s), including
  `original_indexed_game_contract` (0.75 s) and `indexed_oracle_self_check`
  (0.88 s).
- `grep` acceptance checks: `compute_frame` 12, `mutation_control` 1,
  `indexed_oracle_self_check` in CMakeLists 3 and check.py 2,
  `check_oracle_source` 3, `len(HEADLESS),60` 1, `Headless count: 60` 1.

## Known Stubs

None.

## Threat Flags

None beyond the plan's threat model. The oracle reads only the files named on
its command line with bounded reads, the test lints the source before
executing it, and the guest captures are compared to an independent
recomputation rather than accepted as truth.

## Residual Risk

- The oracle and the guest share the same authored scene literals. Independence
  is at the address-arithmetic and helper level, not a second source of truth
  for the scene; a wrong scene literal would be reproduced by both.
- The oracle models the same software policy as the core (trigger-latched tile,
  live sprite CRAM decode). It is not Saturn hardware evidence.
- The mutant ladder and final proof remain Phase 37.
- The known load-sensitive `original_graphics_game_contract` sanitizer child
  can recur on a busy host; the phase records the retry outcome rather than
  hiding it.

## Self-Check: PASSED

- `tests/fixtures/original-indexed-game/oracle.py` exists.
- `tests/fixtures/original-indexed-game/expected-vectors.json` exists.
- `tests/indexed_oracle_self_check.py` exists.
- Both task commits (`4274486`, `b9d11fb`) are ancestors of HEAD.
- The headless and sanitizer gates passed with the 60-test selection.
