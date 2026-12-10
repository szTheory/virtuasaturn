---
gsd_state_version: "1.0"
milestone: v1.7
milestone_name: Indexed-colour sprites, priority, and a visible frame (In Progress)
current_phase: 34
current_phase_name: Research gate, profile 8 and 4bpp indexed draw
status: planning
stopped_at: Phase 33 complete, ready to plan Phase 34
last_updated: "2026-12-10T07:13:00.750Z"
last_activity: 2026-12-10
last_activity_desc: Phase 33 complete, transitioned to Phase 34
state_head: a0a5c450470e09485a9109d68ecc616721a838d3
progress:
  total_phases: 6
  completed_phases: 2
  total_plans: 5
  completed_plans: 5
  percent: 33
---

# Project State

## Project Reference

See [PROJECT.md](PROJECT.md) (updated 2026-12-09), [ROADMAP.md](ROADMAP.md), [REQUIREMENTS.md](REQUIREMENTS.md), [MILESTONES.md](MILESTONES.md) and the [prior-state archive](milestones/state-archive-2026-12.md).

**Core value:** Run Saturn software faithfully through one deterministic machine whose behavior and host integration can be independently verified.
**Current focus:** Planning v1.7 Phases 32-37 (indexed-colour sprites, priority, and a visible frame).

## Current Position

Phase: 34 of 6 (Research gate, profile 8 and 4bpp indexed draw)
Plan: Not started
Status: Ready to plan
Last activity: 2026-12-10 — Phase 33 complete, transitioned to Phase 34

Progress: [███░░░░░░░] 33%

## Boundaries

Headless-only. Native/AppKit authority was declined 2026-12-09; `appkit_host.m` stays untouched. No protected firmware, discs, saves or SDK assets; no physical hardware; no PII or private paths. No tag, release, publication, license, visibility or paid-service change. The docs-only archive commit `34ae71f` was pushed to `origin/main` with owner approval on 2026-12-09. Existing stops remain in [AUTONOMY.md](AUTONOMY.md).

## Accumulated Context

- **v1.7 scope approved 2026-12-09 (hybrid):** profile 8 (`direct-load-sh2-indexed-provisional`) built on profile 7 with 4bpp/16-colour colour-bank sprites, a real per-pixel sprite-vs-NBG0 priority comparator (`PRINA` 0-7, fixed `PRISA=2`), clipping, a bounded headless PPM/WAV visible artifact, a docs-only LibFuturo fit refresh, and process brakes. 22 requirements across BOUND/OBS/SPR/PRI/QUAL; six phases 32-37, roadmap created 2026-12-09. Command-list control, 8bpp, per-sprite priority-register selection and the full observability CLI route are deferred to v1.8. See [scope synthesis](research/v1.7-scope/SUMMARY.md).
- **Research gate:** Phase 34 must pin the profile-8 surface encoding, the per-pixel opacity/priority source (opaque black is currently indistinguishable from transparent in `src/vdp2.c`), the priority tie order, the `CMDCOLR` bank subset, the `SPCTL`/`SPCLMD`/`SPTYPE` tuple, the CRAM write-effective point and the raster sample point before any oracle freezes.
- **v1.6 debt carried:** no security audit and no Nyquist validation for Phases 28-31; the full sanitizer gate is load-sensitive on the pre-existing `original_graphics_game_contract` 10 s child deadline; the installed tile branch was de-scoped at 32,635 B free against the 40,000 B guard. WARNING-1, WR-01 and the P18/P15/P17 residuals stay accepted with their triggers. Phase 32 closes or re-dispositions the owed audits.
- **Cross-project advice verified 2026-12-09:** five read-only lenses checked the owner-supplied advice. Adopted: visible artifact, fault stage/ring, harness self-tests, process brakes, LibFuturo fit refresh, time-unit versioning, replay, build hygiene. Rejected as stale/inapplicable: unmodified-program-in-week-one, state-format freeze, real-time target, branch/worktree advice, 300-line real-host cap. See [advice takeaways](wiki/cross-project-advice-2026-12.md).
- **Phase 32 complete (2026-12-10):** BOUND-01..06 satisfied; 3/3 plans, 56-test headless gate, security 15/15 at ASVS L1, Nyquist 5/6 (BOUND-05 live bookkeeping ratio deferred to the milestone close). The v1.6 audit debt is closed per phase; the determinism replay/twin, lint, time units, fault ring, harness self-tests and process brakes are in place. The only test-internal bound change is the registry listing 60,000 -> 65,536. See [verification](phases/32-boundary-process-brakes-and-determinism-floor/32-VERIFICATION.md), [review](phases/32-boundary-process-brakes-and-determinism-floor/32-REVIEW.md) and [security](phases/32-boundary-process-brakes-and-determinism-floor/32-SECURITY.md).
- **Phase 33 complete (2026-12-10):** OBS-01/02 satisfied; 2/2 plans, 57-test headless gate, security 5/5 at ASVS L1, Nyquist OBS-01/02 covered with two documented warnings. The build-tree `--frame` path writes a 215,055-byte P6 PPM (215,040 payload + 15-byte header) plus a sidecar and optional profile-5 WAV; the independent comparator re-runs the guest and compares the actual copied bytes; wrong-pixel, truncated, missing, zero-tick, alias and collision controls fail closed. Code review closed after the CR-01/CR-02 and WR-03 fixes. See [verification](phases/33-visible-frame-artifact/33-VERIFICATION.md), [review](phases/33-visible-frame-artifact/33-REVIEW.md) and [security](phases/33-visible-frame-artifact/33-SECURITY.md).
- **Budget baseline:** headless gate 57 tests, 300 s deadline; installed copy 221,037 of 262,144 B (1,107 B slack against the 40,000 B guard); tracer builder 51,459 of 65,536 B; `build/` ~2.2 GB after the prune. No product bound is raised in v1.7.
- **Process brakes adopted:** this STATE is now a short digest; the prior body is archived in [state archive](milestones/state-archive-2026-12.md). Planning prose must leave `covered_digest`; retries use a diagnosis-bounded stop, not numeric quotas; gate records should carry an opaque run ID.

## Next Action

Run `/gsd-discuss-phase 34` or `/gsd-plan-phase 34` to start Phase 34 (research gate, profile 8 and 4bpp indexed draw). Phases 32 and 33 are complete; the v1.7 roadmap (Phases 32-37) is approved.

## Session Continuity

**Last session:** 2026-12-10
**Stopped at:** Phase 33 complete, ready to plan Phase 34
**Resume file:** None

## Deferred Items

| Category | Item | Status | Deferred At | Milestone |
|----------|------|--------|-------------|-----------|
| deferred_items | Unknown `preferences` key in the owner-modified `.planning/config.json` (file preserved unchanged) | acknowledged | 2026-12-09 | v1.4 |

## Decisions, Performance Metrics, and Phase History

Archived in [state archive](milestones/state-archive-2026-12.md). Do not rewrite archived evidence.

## Blockers

None.

## Operator Next Steps

- Start Phase 32 with `/gsd-discuss-phase 32` or `/gsd-plan-phase 32`.
