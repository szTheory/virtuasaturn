---
gsd_state_version: "1.0"
milestone: v1.7
milestone_name: Indexed-colour sprites, priority, and a visible frame (In Progress)
current_phase: 36
current_phase_name: Original guest and independent oracle
status: planning
stopped_at: Phase 35 complete, ready to plan Phase 36
last_updated: "2026-12-10T11:01:57.042Z"
last_activity: 2026-12-10
last_activity_desc: Phase 35 complete, transitioned to Phase 36
state_head: f1186b466bbe1b097bdd234134b57f487a4e915d
progress:
  total_phases: 6
  completed_phases: 4
  total_plans: 11
  completed_plans: 11
  percent: 67
---

# Project State

## Project Reference

See [PROJECT.md](PROJECT.md) (updated 2026-12-09), [ROADMAP.md](ROADMAP.md), [REQUIREMENTS.md](REQUIREMENTS.md), [MILESTONES.md](MILESTONES.md) and the [prior-state archive](milestones/state-archive-2026-12.md).

**Core value:** Run Saturn software faithfully through one deterministic machine whose behavior and host integration can be independently verified.
**Current focus:** Planning v1.7 Phases 32-37 (indexed-colour sprites, priority, and a visible frame).

## Current Position

Phase: 36 of 6 (Original guest and independent oracle)
Plan: Not started
Status: Ready to plan
Last activity: 2026-12-10 — Phase 35 complete, transitioned to Phase 36

Progress: [██████░░░░] 67%

## Boundaries

Headless-only. Native/AppKit authority was declined 2026-12-09; `appkit_host.m` stays untouched. No protected firmware, discs, saves or SDK assets; no physical hardware; no PII or private paths. No tag, release, publication, license, visibility or paid-service change. The docs-only archive commit `34ae71f` was pushed to `origin/main` with owner approval on 2026-12-09. Existing stops remain in [AUTONOMY.md](AUTONOMY.md).

## Accumulated Context

- **v1.7 scope approved 2026-12-09 (hybrid):** profile 8 (`direct-load-sh2-indexed-provisional`) built on profile 7 with 4bpp/16-colour colour-bank sprites, a real per-pixel sprite-vs-NBG0 priority comparator (`PRINA` 0-7, fixed `PRISA=2`), clipping, a bounded headless PPM/WAV visible artifact, a docs-only LibFuturo fit refresh, and process brakes. 22 requirements across BOUND/OBS/SPR/PRI/QUAL; six phases 32-37, roadmap created 2026-12-09. Command-list control, 8bpp, per-sprite priority-register selection and the full observability CLI route are deferred to v1.8. See [scope synthesis](research/v1.7-scope/SUMMARY.md).
- **Research gate:** Phase 34 must pin the profile-8 surface encoding, the per-pixel opacity/priority source (opaque black is currently indistinguishable from transparent in `src/vdp2.c`), the priority tie order, the `CMDCOLR` bank subset, the `SPCTL`/`SPCLMD`/`SPTYPE` tuple, the CRAM write-effective point and the raster sample point before any oracle freezes.
- **v1.6 debt carried:** no security audit and no Nyquist validation for Phases 28-31; the full sanitizer gate is load-sensitive on the pre-existing `original_graphics_game_contract` 10 s child deadline; the installed tile branch was de-scoped at 32,635 B free against the 40,000 B guard. WARNING-1, WR-01 and the P18/P15/P17 residuals stay accepted with their triggers. Phase 32 closes or re-dispositions the owed audits.
- **Cross-project advice verified 2026-12-09:** five read-only lenses checked the owner-supplied advice. Adopted: visible artifact, fault stage/ring, harness self-tests, process brakes, LibFuturo fit refresh, time-unit versioning, replay, build hygiene. Rejected as stale/inapplicable: unmodified-program-in-week-one, state-format freeze, real-time target, branch/worktree advice, 300-line real-host cap. See [advice takeaways](wiki/cross-project-advice-2026-12.md).
- **Phase 32 complete (2026-12-10):** BOUND-01..06 satisfied; 3/3 plans, 56-test headless gate, security 15/15 at ASVS L1, Nyquist 5/6 (BOUND-05 live bookkeeping ratio deferred to the milestone close). The v1.6 audit debt is closed per phase; the determinism replay/twin, lint, time units, fault ring, harness self-tests and process brakes are in place. The only test-internal bound change is the registry listing 60,000 -> 65,536. See [verification](phases/32-boundary-process-brakes-and-determinism-floor/32-VERIFICATION.md), [review](phases/32-boundary-process-brakes-and-determinism-floor/32-REVIEW.md) and [security](phases/32-boundary-process-brakes-and-determinism-floor/32-SECURITY.md).
- **Phase 33 complete (2026-12-10):** OBS-01/02 satisfied; 2/2 plans, 57-test headless gate, security 5/5 at ASVS L1, Nyquist OBS-01/02 covered with two documented warnings. The build-tree `--frame` path writes a 215,055-byte P6 PPM (215,040 payload + 15-byte header) plus a sidecar and optional profile-5 WAV; the independent comparator re-runs the guest and compares the actual copied bytes; wrong-pixel, truncated, missing, zero-tick, alias and collision controls fail closed. Code review closed after the CR-01/CR-02 and WR-03 fixes. See [verification](phases/33-visible-frame-artifact/33-VERIFICATION.md), [review](phases/33-visible-frame-artifact/33-REVIEW.md) and [security](phases/33-visible-frame-artifact/33-SECURITY.md).
- **Phase 34 complete (2026-12-10):** SPR-01..06 satisfied; 3/3 plans, 58-test headless gate, security 9/9 at ASVS L1, Nyquist 6/6 with 24/24 mutants killed, review closed with 0 findings. Profile 8 (`direct-load-sh2-indexed-provisional`) inherits profile 7; the seven gate facts are frozen in `34-GATE.md`; 4bpp colour-bank sprites draw raw words through a live CRAM lookup, `CMDCOLR` admits palettes 0-127, opaque black is distinguishable via the internal tile marker, and profiles 1-7 are preserved except the deliberate profile-6 8->9 and count literal. See [verification](phases/34-research-gate-profile-8-and-4bpp-indexed-draw/34-VERIFICATION.md), [security](phases/34-research-gate-profile-8-and-4bpp-indexed-draw/34-SECURITY.md) and [validation](phases/34-research-gate-profile-8-and-4bpp-indexed-draw/34-VALIDATION.md).
- **Phase 35 complete (2026-12-10):** PRI-01..04 satisfied; 3/3 plans, 58-test headless gate (headless and sanitizer), security 11/11 at ASVS L1, Nyquist 4/4 with 15/17 mutants killed (two justified survivors), review closed after the reserved-PRINA and store-guard fixes. Per-pixel comparator, `PRINA` 0-7 with `PRISA=2`, literal priority frames including opaque black, and profile-8 clipping to 0..511/0..255 with profiles 1-7 fault preservation. The public mask reports priority and clipping available. See [verification](phases/35-sprite-vs-background-priority-and-clipping/35-VERIFICATION.md), [security](phases/35-sprite-vs-background-priority-and-clipping/35-SECURITY.md) and [validation](phases/35-sprite-vs-background-priority-and-clipping/35-VALIDATION.md).
- **Budget baseline:** headless gate 58 tests, 300 s deadline; installed copy 221,037 of 262,144 B (1,107 B slack against the 40,000 B guard); tracer builder 51,459 of 65,536 B; `build/` ~2.2 GB after the prune. No product bound is raised in v1.7.
- **Process brakes adopted:** this STATE is now a short digest; the prior body is archived in [state archive](milestones/state-archive-2026-12.md). Planning prose must leave `covered_digest`; retries use a diagnosis-bounded stop, not numeric quotas; gate records should carry an opaque run ID.

## Next Action

Run `/gsd-discuss-phase 36` or `/gsd-plan-phase 36` to start Phase 36 (original guest and independent oracle). Phases 32-35 are complete; the v1.7 roadmap (Phases 32-37) is approved.

## Session Continuity

**Last session:** 2026-12-10
**Stopped at:** Phase 35 complete, ready to plan Phase 36
**Resume file:** None

## Deferred Items

| Category | Item | Status | Deferred At | Milestone |
|----------|------|--------|-------------|-----------|
| deferred_items | Unknown `preferences` key in the owner-modified `.planning/config.json` (file preserved unchanged) | acknowledged | 2026-12-09 | v1.4 |
## Decisions, Performance Metrics, and Phase History

## Blockers

None.

## Operator Next Steps

- Start Phase 36 with `/gsd-discuss-phase 36` or `/gsd-plan-phase 36`.
