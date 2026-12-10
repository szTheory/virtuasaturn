# Lens — process-runaway measurement

**Prepared:** 2026-12-09. Read-only measurement of `main` at `34ae71f`, 926 commits. Labels: [S] source fact, [O] repo observation, [I] inference. No build, test, check or app was run.

## Measured facts

- [O] Commit mix: 926 total; 573 touch `.planning/` (61.9%), 96 touch `docs/` (10.4%), union 641 (69.2%). Pure planning-only 524 (56.6%); bookkeeping-only (`.planning`/`docs`, no `src`/`tests`) 548 (59.2%). Last 100: `.planning` 71, `docs` 13, bookkeeping-only 73 (73%), code-touching (`src`+`tests` union) 23. Last 300: `.planning` 184 (61.3%), `docs` 27, bookkeeping-only 181 (60.3%). Method: `git rev-list` ranges plus `comm` set difference.
- [O] `STATE.md` is 308 lines. Stale content is real: line 3 says v1.6 is "in progress" though line 6 says Phase 31 complete; line 61 still says "Next Action: Run `/gsd-plan-phase 28`" while Phase 31 is current; line 42 retains Phase 28 context. Lines ~42-300 are accumulated history (Phases 19-28, lessons, metrics).
- [O] Plans per phase: max 10 (`.planning/milestones/v1.4-phases/20-cpu-seam-and-oracles`), then 8 (Phase 18), 7 (Phases 19, 21). No phase exceeds 15. Milestone totals: v1.4 5 phases/34 plans; v1.6 4/8.
- [O] Code size: `src/` 7,733 lines/17 files. `scripts/` 7,665 lines excluding `__pycache__`; the check driver alone is `scripts/check.py` 529 + `scripts/check.sh` 16 = 545 lines = 7.0% of `src/`. All scripts = 99.1% of `src/`. `tests/` 51,461 lines (6.7x `src/`); C/py/m test code 38,793 (5.0x); fixtures 14,574.
- [O] Real-host test code: native AppKit tests `appkit_audio_smoke.m` 626 + `appkit_background_smoke.m` 312 + `appkit_host_integration.m` 454 = 1,392; Python host/installed harnesses 691+187+1,267+195 = 2,340; installed consumers `tests/installed/*.c` 1,169. Total ~4,901 lines, ~16x a 300-line cap.
- [O] Verification fingerprints: 33 `*VERIFICATION.md`; 31 carry `covered_digest`; 18 list `.planning` paths in `covered_files`. `31-VERIFICATION.md:6-19` hashes `.planning/ROADMAP.md`, both 31-0x PLANs and SUMMARYs into a `v4:sha256:` digest. `STATE.md` is not covered.
- [O] Re-verify churn: 19 commit subjects mention digest/stale/re-verify/fingerprint. `b868c82` refreshed three phase digests at v1.6 close; `1acf830` refreshed one after a SUMMARY path fix. `RETROSPECTIVE.md:101` (stale digest + extra verification pass), `:102` (four phase reports stale -> four refreshes), `:47` (late prose edits forced finalization cycles).
- [O] Retry/quotas: `AUTONOMY.md:178` one bounded diagnosis per failure; `:191` second native failure stops with no further retry; `:193` once-only terms. `research/v1.4-scope/DEBT-VERIFICATION.md:71` max four counted runs. `19-05-PLAN.md:220` fix in place then one rerun. `docs/qualification.md:730` no failed/skipped attempt counts as passing.
- [O] Flaky harness: `RETROSPECTIVE.md:133` "several retries", `:144` suite-level flake; `29-02-SUMMARY.md:144` pre-existing `original_graphics_game_contract` 10 s child deadline, 8.8 s under load vs 0.6 s idle; `31-VERIFICATION.md:47` sanitizer gate accepted with caveat after 3/3 isolation passes.
- [O] CI and timeouts: `.github/workflows/core.yml` is 42 lines, 10-minute timeout, Linux core build only (`BUILD_TESTING=OFF`), no headless suite. Local gate: `scripts/check.py:68-69` CANONICAL_DEADLINE=58, HEADLESS_DEADLINE=300; v1.6 frozen headless CTest 14.23 s/15.70 wall, sanitize 30.37/31.92 (`31-02-SUMMARY.md:119-120`). Run IDs exist in v1.1 evidence JSON, but timeout records use commit SHA/frozen HEAD, not a run ID.
- [O] Prerequisite-plan spawning: 4 commit subjects mention "prereq" (`00b40ed`, `1d694bc`, `5f108a3`, `3f04d69`); Phase 19 "Safe verification floor" was inserted before v1.4 feature work and Phase 28 is a research gate. Pattern exists but is not per-failure.

## Claim classification

| Claim | Verdict | Basis |
|---|---|---|
| Docs/planning commits above ~45% | ADOPT (confirmed) | `.planning` 61.9% overall, 73% of last 100 bookkeeping-only; `docs/` alone only 10.4%, so the conflation matters. |
| STATE.md past a few hundred lines, stale Phase 28/29 text | ADOPT (confirmed) | 308 lines; line 61 still points at Phase 28; line 3 says in progress. |
| Phases past ~15 plans | NOT APPLICABLE | Max 10 plans; no phase >15. |
| Single-use/no-retry rules on flaky harness | ADAPT | Rules exist (`AUTONOMY.md:178-193`, `DEBT:71`) but the known 10 s flake was re-run 3/3 in isolation (`31-VERIFICATION.md:47`). |
| Each bookkeeping failure spawns a prerequisite plan | ADAPT (weak) | 4 prereq commits and 2 gate/floor phases, not a per-failure pattern. |
| Verification fingerprints include planning files and force re-verify | ADOPT (confirmed) | 18/31 verification files hash `.planning` paths; 19 refresh-related commits. |
| Fix inside the step | ALREADY SATISFIED | `19-05-PLAN.md:220`, `AUTONOMY.md:178`. |
| Cap repo-check code ~10% of source | ADAPT | Check driver is already 7.0%; all scripts are 99% and tests 6.7x, so cap the driver, not the oracle/fixture harness. |
| Cap real-host test code ~300 lines | DISAGREE / NOT APPLICABLE | Already ~4,901 lines; native authority was declined 2026-12-09, so no new real-host code should be added. |
| Ban attempt quotas/qualification campaigns | ADAPT | Quotas exist; replace numbers with a diagnosis-bounded stop, keep the stop. |
| One squash PR + release per phase | NOT APPLICABLE | Repo commits directly to main; no PR/release/tag process. |
| Short current-state page, history archived | ADOPT | Same evidence as STATE.md above. |
| Measure CI and record run ID beside each timeout | ADAPT | CI builds only core; local gate is measured; run IDs exist in v1.1 evidence but not beside timeout records. |

## Cheapest, highest-value brakes for v1.7

1. [I] Split `STATE.md` into an <80-line current page plus an archived history file; delete the stale Phase 28 "Next Action". Cost: one bookkeeping commit. Harmful if old phase evidence must stay byte-addressable from the current page; keep archive links and never rewrite evidence.
2. [I] Exclude planning prose (`ROADMAP`, `PLAN`, `SUMMARY`) from `covered_digest`, or freeze them before verification and hash code + `docs/qualification.md` + evidence only. Cost: verifier template/config edit. Harmful if plan tampering after execution must be detected; keep a separate immutable plan hash.
3. [I] Replace numeric attempt quotas with "one bounded diagnosis, then one rerun; second failure stops" and fix only the named pre-existing 10 s child deadline using measured 0.6 s idle/8.8 s loaded. Cost: policy + one deadline edit. Harmful if the raised bound hides a real regression; require before/after measurements and no other bound changes.
4. [I] Batch bookkeeping into one squash commit per phase and run the verifier last; target bookkeeping below 45% of commits. Cost: process only. Harmful if per-plan audit granularity is required; keep code commits atomic and squash only planning updates.
5. [I] Record an opaque run UUID + commit SHA + measured elapsed beside every gate/timeout record. Cost: a few lines in `check.py`/`installed_consumer.py`. Harmful if the ID embeds host paths; use a UUID and no private paths.

## Stale or wrong advice

- [I] "Phases past ~15 plans" is wrong for this repo: max is 10.
- [I] "Cap real-host test code ~300 lines" is stale/inapplicable: native authority was declined and the repo already carries ~4.9k lines; applying it retroactively would delete coverage.
- [I] "One squash PR + release per phase" does not match a local-main, no-tag, no-release workflow.
- [I] "Each bookkeeping failure spawns a prerequisite plan" overstates a small pattern (4 prereq commits, 2 gate/floor phases).

## Provenance

Read-only at HEAD `34ae71f`: git history commands, `.planning/STATE.md`, `.planning/RETROSPECTIVE.md`, `.planning/milestones/*`, `.planning/AUTONOMY.md`, `scripts/check.py`, `scripts/check.sh`, `.github/workflows/core.yml`, `tests/`, `src/`. No build, test, check or app ran.
