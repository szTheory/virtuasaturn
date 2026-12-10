---
phase: 38-research-gate-contract-truth-up-and-profile-9-identity
plan: 01
subsystem: planning-gate-and-test-harness
tags: [vdp1, vdp2, command-record, sprite-priority, research-gate, ctest, unittest]

requires:
  - phase: 34-research-gate-profile-8-and-4bpp-indexed-draw
    provides: gate-record table shape and the profile-8 CMDCOLR contract
  - phase: 35-sprite-vs-background-priority-and-clipping
    provides: the per-pixel priority comparator the v1.8 priority work extends
provides:
  - Frozen BND-01 VDP1 command-record and VDP2 priority fact table with labels and citations
  - HeadlessGate.test_gate_record_facts token assertion over the gate record
affects: [39-command-list-control, 40-per-sprite-priority, 41-original-guest-and-oracle, 42-proof-and-closure]

actuals:
  tokens: 2815
  tasks: 2
  commits: 2

tech-stack:
  added: []
  patterns:
    - Labelled fact-table gate record (value, label, exact page/table reference, falsify entry)
    - Normalized-text token assertion for documentation contracts

key-files:
  created:
    - .planning/phases/38-research-gate-contract-truth-up-and-profile-9-identity/38-GATE.md
  modified:
    - tests/qualification_evidence_contract.py

key-decisions:
  - "Re-read all seven cited manual pages (VDP1 p06_10/p06_20/p06_40; VDP2 p09_10/p09_20/p09_21/p11_10) rather than the five minimum; all fetched, so no recheck gap is recorded."
  - "skip-assign is [S] at p06_10: the page states it migrates to the CMDLINK table without processing this table, resolving Open Question 1 without an [I] fallback."
  - "0x7FFE0 is labelled [I] model policy derived from the 0x80000 VRAM bound and 0x20 alignment; p06_20 is cited only for the /8 rule and alignment, not for the maximum."
  - "The 4096-word fetched-command cap is labelled model policy and stated as the sole enforced list bound."
  - "8bpp and call/return/skip-call/skip-return are recorded out with named [U] blockers."

patterns-established:
  - "Gate rows carry value + label + exact page/table reference + what-would-falsify; policy bounds say 'model policy'."
  - "Doc contracts are guarded by a casefold/whitespace-normalized token assertion with subTest per token."

requirements-completed: [BND-01]

coverage:
  - id: D1
    description: "38-GATE.md freezes every BND-01 command-record and priority fact with a value, label, exact page/table reference and falsify entry, and records 8bpp/call-return out with [U] blockers."
    requirement: "BND-01"
    verification:
      - kind: unit
        ref: "tests/qualification_evidence_contract.py#HeadlessGate.test_gate_record_facts"
        status: pass
    human_judgment: false
  - id: D2
    description: "An automated assertion fails with the missing token named when a required gate fact, label or citation marker disappears."
    requirement: "BND-01"
    verification:
      - kind: unit
        ref: "ctest --test-dir build/headless -R '^qualification_evidence_contract$' --output-on-failure"
        status: pass
    human_judgment: false

duration: 22min
completed: 2026-12-10
status: complete
---

# Phase 38 Plan 01: Research Gate Contract Truth-Up Summary

**Frozen BND-01 gate record pinning VDP1 JP/CMDLINK control flow, CMDCTRL encoding and VDP2 SPTYPE/PRISA-PRISD priority facts, guarded by a token-level headless assertion.**

## Performance

- **Duration:** ~22 min
- **Started:** 2026-12-10T17:25:00Z (approx.)
- **Completed:** 2026-12-10T17:47:50Z
- **Tasks:** 2
- **Files modified:** 2 (1 created, 1 modified)

## Accomplishments

- Created `38-GATE.md` as a frozen fact table with 19 rows, each carrying a frozen value, a `[S]/[O]/[I]/[U]` label, an exact page/table reference and a "what would falsify it" entry.
- Re-read all seven cited manual pages from the infochunk archive on 2026-12-10: VDP1 `p06_10`, `p06_20`, `p06_40`; VDP2 `p09_10`, `p09_20`, `p09_21`, `p11_10`. All fetched; no recheck gap.
- Pinned per-mode JP/CMDLINK semantics as their own rows: jump next advances +0x20 and ignores CMDLINK; skip next ends the read / skips the table and ignores CMDLINK; skip-assign uses CMDLINK and is `[S]`; skip return ignores CMDLINK.
- Labelled `0x7FFE0` and the 4096-word cap as model policy; recorded 8bpp and call/return/skip-call/skip-return out with named `[U]` blockers.
- Added `HeadlessGate.test_gate_record_facts` to `tests/qualification_evidence_contract.py`; it fails per token when any required gate fact, label or citation marker disappears.

## Task Commits

Each task was committed atomically:

1. **Task 1: Write the 38-GATE.md labelled fact table** - `3d6ea80` (docs)
2. **Task 2: Add the gate-record assertion to qualification_evidence_contract.py** - `6d97dcb` (test)

**Plan metadata:** committed after this SUMMARY (docs: complete plan)

## Files Created/Modified

- `.planning/phases/38-research-gate-contract-truth-up-and-profile-9-identity/38-GATE.md` - frozen BND-01 fact table with labels, citations and falsifiers.
- `tests/qualification_evidence_contract.py` - new `HeadlessGate.test_gate_record_facts` token assertion.

## Decisions Made

- Re-read all seven cited pages, exceeding the five-page minimum; every page fetched, so no label was downgraded and no recheck gap is recorded.
- `skip-assign` is `[S]` at `p06_10`: the page states "Migrate to CMDLINK table without processing this table", resolving Open Question 1 without an `[I]` fallback.
- `0x7FFE0` is `[I]` model policy derived from the `0x80000` VDP1 VRAM bound and `0x20` alignment; `p06_20` is cited only for the `/8` rule and alignment, never as the source of the maximum.
- The 4096-word fetched-command cap is `[I]` model policy and is stated as the sole enforced list bound.
- 8bpp and call/return/skip-call/skip-return are out with the blockers "sprite-to-CRAM index mapping is `[U]`" and "return-target storage and depth are `[U]`".

## Deviations from Plan

None - plan executed exactly as written.

## Issues Encountered

- The first insertion of `test_gate_record_facts` landed in `Phase21PolicyBoundaries` (the class holding the analog test at the cited line) instead of the plan-specified `HeadlessGate`. It was moved to `HeadlessGate` before the Task 2 commit; the CTest passes and a negative check confirms a missing token fails with the token named.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- BND-01 is frozen and guarded; Phase 39 command-list control and Phase 40 per-sprite priority can build on pinned values.
- The gate adds no CTest and does not change the headless test count.
- No product behavior, bound, dependency or protected asset changed.

---
*Phase: 38-research-gate-contract-truth-up-and-profile-9-identity*
*Completed: 2026-12-10*

## Self-Check: PASSED

- FOUND: `.planning/phases/38-research-gate-contract-truth-up-and-profile-9-identity/38-GATE.md`
- FOUND: `.planning/phases/38-research-gate-contract-truth-up-and-profile-9-identity/38-01-SUMMARY.md`
- FOUND: commit `3d6ea80`
- FOUND: commit `6d97dcb`
