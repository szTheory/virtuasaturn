---
phase: 31-proof-and-closure
plan: 02
subsystem: docs
tags: [qualification, de-scope, installed-consumer, final-gates, preservation-digests, closure]

# Dependency graph
requires:
  - phase: 31-proof-and-closure
    provides: tests/tile_mutant_contract.py (12 mutants + baseline + compile-failure control) and the 51st headless registration
  - phase: 30-cell-plane-oracle-and-guest
    provides: build/headless/fixtures/original-tile-game/program.bin (8,472 B owned generated tile image)
provides:
  - docs/qualification.md Phase 31 delta with the measured installed tile branch de-scope, final gate results, preservation digests, unobserved boundaries and the 51 count
  - .planning/ROADMAP.md Phase 31 plan completion and the 46 -> 47 -> 48 -> 50 -> 51 execution-constraints sentence
affects: [milestone-audit, v1.6-closure]

actuals:
  tokens: 2281
  tasks: 2
  commits: 3
plan_head_before: 801cb370d811975881cf98b96d8a3c987d5bcebb
plan_head_after: 32995a192823bc36948daa82bf4087065ec9ee36

tech-stack:
  added: []
  patterns:
    - "Measure-then-record: the installed copy payload is measured on both build trees before the de-scope is written, never asserted"
    - "Frozen-source digest record: the gate HEAD and per-file `git ls-tree` blob hashes are recorded before the docs-only commit"

key-files:
  created: []
  modified:
    - docs/qualification.md
    - .planning/ROADMAP.md

key-decisions:
  - "De-scoped the installed tile branch: 221,037 B baseline plus the 8,472 B tile image projects 229,509 B, leaving 32,635 B free below the unchanged 40,000 B headroom guard (222,144 B)."
  - "Recorded the docs-only delta commit hash in a follow-up commit so the digest line names the actual commit that adds the delta."
  - "Kept every bound unchanged; the tile evidence remains the headless tile_plane_contract, tile_mutant_contract and original tile guest checks."

patterns-established:
  - "A conditional installed branch resolves to an explicit measured de-scope rather than a cap raise."

requirements-completed: [QUAL-03, QUAL-04]

coverage:
  - id: D1
    description: "Measured installed payload on build/headless and build/headless-sanitize (221,037 of 262,144 B, 41,107 free) and the projected 229,509 B / 32,635 B free, recorded as the QUAL-03 de-scope against the unchanged 40,000 B guard."
    requirement: QUAL-03
    verification:
      - kind: integration
        ref: "python3 -B tests/installed_consumer.py --build-dir build/headless --inventory-only"
        status: pass
      - kind: integration
        ref: "python3 -B tests/installed_consumer.py --build-dir build/headless-sanitize --inventory-only"
        status: pass
    human_judgment: false
  - id: D2
    description: "Final headless and focused sanitizer gates pass on the frozen source, with Frozen HEAD, per-file blob digests, the mutant ladder result, the unobserved boundaries and the 46 -> 47 -> 48 -> 50 -> 51 count recorded."
    requirement: QUAL-04
    verification:
      - kind: integration
        ref: "./scripts/check.sh --headless"
        status: pass
      - kind: integration
        ref: "./scripts/check.sh --headless --sanitize"
        status: pass
    human_judgment: false

duration: 7min
completed: 2026-12-09
status: complete
---

# Phase 31 Plan 02: Proof and Closure Summary

**The installed tile branch is de-scoped on measured payload, and the final headless and sanitizer gates pass on a recorded frozen source with the Phase 31 qualification delta, preservation digests and the 51-test count.**

## Performance

- **Duration:** 7 min
- **Started:** 2026-12-10T01:28:00Z
- **Completed:** 2026-12-10T01:35:04Z
- **Tasks:** 2
- **Files modified:** 2

## Accomplishments

- Measured the installed copy payload on both build trees: `actual` 221,037 B of the 262,144 B aggregate on `build/headless` and on `build/headless-sanitize`, leaving 41,107 B free on each.
- Projected the tile addition from the owned 8,472 B image to 229,509 B, leaving 32,635 B free, below the unchanged `total <= TOTAL_CAP - 40000` guard (222,144 B); recorded the QUAL-03 de-scope with the unchanged installed timings (`--graphics-public-only` 1.17 s headless, 4.14 s sanitized).
- Ran the final gates on the committed frozen HEAD `0e6efd6b40f6c1e24e6850feafa3064f45266ef0`: headless pass (51 registered tests, 7 not run, CTest 14.23 s of 300 s) and sanitize pass (CTest 30.37 s of 300 s).
- Recorded the preservation digests (frozen HEAD, empty `git status --porcelain`, per-file blob hashes for the six frozen source/test paths) and the Phase 31 delta: mutant ladder PASS, installed tile branch DE-SCOPED, unobserved boundaries, and the 46 -> 47 -> 48 -> 50 -> 51 count.
- Updated `.planning/ROADMAP.md`: both Phase 31 plan boxes checked and the execution-constraints sentence now reads `the milestone reaches 46 -> 47 -> 48 -> 50 -> 51`.

## Task Commits

Each task was committed atomically:

1. **Task 1: Measure the installed payload and record the de-scope** - `0e6efd6` (docs)
2. **Task 2: Final gates, digests and the Phase 31 qualification record** - `b95cc5f` (docs)
3. **Task 2 follow-up: record the docs-only delta commit hash** - `32995a1` (docs)

**Plan metadata:** `32995a1` is the HEAD recorded as `plan_head_after`; the plan SUMMARY is committed separately.

## Files Created/Modified

- `docs/qualification.md` - `## Phase 31 proof and closure delta` with `### Installed tile branch de-scope`, `### Final gates and preservation digests`, `### Unobserved boundaries` and `### Counts and identities`
- `.planning/ROADMAP.md` - Phase 31 plan boxes and the 51-test execution-constraints sentence

## Measurements

| Run | Result | Time |
|-----|--------|------|
| Inventory `build/headless` | pass, 221,037 of 262,144 B (41,107 free) | - |
| Inventory `build/headless-sanitize` | pass, 221,037 of 262,144 B (41,107 free) | - |
| `--graphics-public-only` headless | pass | 1.17 s wall |
| `--graphics-public-only` sanitize | pass | 4.14 s wall |
| `./scripts/check.sh --headless` | pass, 51 tests, 7 not run | CTest 14.23 s / 15.70 s wall |
| `./scripts/check.sh --headless --sanitize` | pass, 51 tests, 7 not run | CTest 30.37 s / 31.92 s wall |
| `tile_mutant_contract` in the gates | pass | 7.50 s plain / 13.65 s sanitized |

The projected tile payload is 229,509 B, which exceeds the unchanged 222,144 B guard; no cap, deadline or signature was changed.

## Decisions Made

- De-scoped rather than adding the installed tile branch: the measured headroom (32,635 B) is below the enforced 40,000 B, and raising the cap is prohibited.
- Recorded the docs-only delta commit hash in a small follow-up commit, because a commit cannot contain its own hash; the delta names the actual commit (`b95cc5f`) that adds it.
- Kept the tile evidence headless: `tile_plane_contract`, `tile_mutant_contract` and the original tile guest checks remain the tile qualification.

## Deviations from Plan

None - plan executed exactly as written. The Task 2 action called for recording the docs-only commit hash; that required a second docs-only commit because a commit cannot contain its own hash, and the digest line names the real commit.

## Issues Encountered

None.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- QUAL-03 is satisfied by the measured de-scope and QUAL-04 by the frozen-source final gates with preservation digests.
- v1.6 is ready for the milestone audit; this plan did not archive the milestone or start the audit.
- The milestone's unobserved boundary is explicit: native/AppKit, Saturn hardware timing and retail/firmware/disc boot.

---

*Phase: 31-proof-and-closure*
*Completed: 2026-12-09*

## Self-Check: PASSED

- FOUND: docs/qualification.md
- FOUND: .planning/ROADMAP.md
- FOUND: 0e6efd6
- FOUND: b95cc5f
- FOUND: 32995a1
- FOUND: .planning/phases/31-proof-and-closure/31-02-SUMMARY.md
