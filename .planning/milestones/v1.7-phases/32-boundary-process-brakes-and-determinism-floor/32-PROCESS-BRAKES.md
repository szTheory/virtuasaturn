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
  HEAD `a6119e2` after the three 32-03 task commits and the sanitizer harness fix:
  9 of 18 non-merge commits are bookkeeping, **50.00%**.
- Phase window: `5e0ae49..HEAD` (the Phase 32 context commit, exclusive). Measured at
  HEAD `a6119e2`: 5 of 14 non-merge commits are bookkeeping, **35.71%**.

The milestone-wide 50.00% currently exceeds 45%. It is recorded as measured, not
rounded or excused. The **45% gate is evaluated at milestone close**, not per phase:
BOUND-05 and the ROADMAP are milestone-wide, so the milestone-start window is the
recorded ratio and later phases must bring the milestone-wide figure to 45% or below
before close. The phase-window figure is noted separately for visibility only. The
plan-completion docs commit that follows is bookkeeping and is not in this measurement.

## Build-tree prune

`build/` is gitignored; the prune removed only ignored top-level directories, after
confirming each was a direct child of `build/` and not a symlink. No tracked file,
`.git`, `.planning`, `docs`, `src` or `tests` path was touched, and `git status
--porcelain` was empty afterwards.

Keep-set (unchanged): `build/headless`, `build/headless-sanitize`,
`build/research-sh2-gcc` (the pinned SH compiler) and `build/research-sh2-toolchain`
(the SH binutils tree).

- Before: `build/` was **2.5G** (`du -sh`).
- After: `build/` is **2.2G** (`du -sh`).

Removed top-level directories (measured before removal, `du -sh`):

| Directory | Size |
|---|---|
| `scratch-mut` | 4.0K |
| `phase19-recover-control.dSYM` | 24K |
| `phase23-qualification` | 64K |
| `phase19-ctest-scratch` | 84K |
| `phase20-skip-scratch` | 88K |
| `scratch-tile` | 160K |
| `phase20-oracle-direct` | 224K |
| `phase20-direct` | 412K |
| `phase20-pre-final-security-fixes` | 440K |
| `ci-core-check` | 848K |
| `no-build-type` | 1.7M |
| `ci-core-san` | 2.2M |
| `phase20-oracle` | 3.0M |
| `phase20-baseline-tree` | 3.3M |
| `phase20-oracle-work` | 6.1M |
| `phase20-kernels` | 6.5M |
| `graphics-headless` | 8.0M |
| `background-preflight` | 10M |
| `gate-builder` | 20M |
| `audio-headless` | 22M |
| `gate-headless` | 22M |
| `gate-sanitize` | 22M |
| `native` | 31M |
| `audio-headless-san` | 35M |
| `phase20-move` | 35M |
| `sanitize` | 48M |
| `phase20-baseline` | 59M |

The removed directories total about **337 MB** by the per-directory measurements;
`du -sh build` rounds the 2.5G -> 2.2G drop. Rebuilding any removed tree costs time
but loses no tracked source, evidence or toolchain.

## Retries and gate identity

- A retry is authorized only after a diagnosis names the failure cause; the numeric
  repair budget is a hard ceiling, never the stop rule (see
  [`AUTONOMY.md`](../AUTONOMY.md) "Process brakes").
- Gate records carry an opaque run UUID (`invocation_id`), the commit SHA the gate ran
  against, and measured elapsed time. The headless `ctest` children receive the same
  opaque ID as `VS_CHECK_RUN_ID`.
