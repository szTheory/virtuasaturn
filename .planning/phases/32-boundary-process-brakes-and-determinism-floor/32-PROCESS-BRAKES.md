# Phase 32 process brakes

Recorded 2026-12-09 for BOUND-05. Measurements are headless and local; no product
bound is changed by any brake.

## STATE digest

- `STATE.md` is 74 lines (the contract requires fewer than 80).
- The prior body is archived at
  [`milestones/state-archive-2026-12.md`](../milestones/state-archive-2026-12.md);
  `STATE.md` links it under "Project Reference". Do not rewrite the archived evidence.

## Evidence scope

`scripts/verification_fingerprint.py` emits `covered_digest` for covered non-planning
files and a separate `plan_digest` for the phase's `*-PLAN.md` and `*-SUMMARY.md`
files. A planning path passed explicitly is refused; a `.planning/` directory reached
while walking a covered directory is skipped. The `--self-test` proves that a covered
change moves only `covered_digest`, a plan change moves only `plan_digest`, and a
`.planning/` path is rejected.

## Bookkeeping counting rule

A commit is bookkeeping only when every changed path is under `.planning/`. The ratio
is bookkeeping commits divided by all non-merge commits in the measured window.
`scripts/bookkeeping_ratio.py` applies the rule and exits nonzero above the limit.

## Measured bookkeeping ratio

- Milestone window: `3d67d1c..HEAD` (the v1.7 start commit, exclusive). Measured at
  HEAD `c7732da`: 8 of 14 non-merge commits are bookkeeping, **57.14%**.
- Phase window: `5e0ae49..HEAD` (the Phase 32 context commit, exclusive). Measured at
  HEAD `c7732da`: 4 of 10 non-merge commits are bookkeeping, **40.00%**.

The milestone-wide 57.14% currently exceeds 45%. It is recorded as measured, not
rounded or excused. The **45% gate is evaluated at milestone close**, not per phase:
BOUND-05 and the ROADMAP are milestone-wide, so the milestone-start window is the
recorded ratio and later phases must bring the milestone-wide figure to 45% or below
before close. The phase-window figure is noted separately for visibility only.

## Build-tree prune

Recorded in Task 2 of this plan; see the before/after measurement below.

## Retries and gate identity

- A retry is authorized only after a diagnosis names the failure cause; the numeric
  repair budget is a hard ceiling, never the stop rule (see
  [`AUTONOMY.md`](../AUTONOMY.md) "Process brakes").
- Gate records carry an opaque run UUID (`invocation_id`), the commit SHA the gate ran
  against, and measured elapsed time. The headless `ctest` children receive the same
  opaque ID as `VS_CHECK_RUN_ID`.
