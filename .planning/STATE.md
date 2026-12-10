---
gsd_state_version: "1.0"
milestone: v1.8
milestone_name: VDP1 command record and per-sprite priority
current_phase: 38
current_phase_name: Research gate, contract truth-up and profile 9 identity
status: executing
stopped_at: Completed 38-01-PLAN.md
last_updated: "2026-12-10T17:48:46.104Z"
last_activity: 2026-12-10
last_activity_desc: Phase 38 execution started
state_head: 6d97dcb09c43a158c5f9c95581514f4762a17bea
progress:
  total_phases: 5
  completed_phases: 0
  total_plans: 4
  completed_plans: 1
  percent: 0
---

# Project State

## Project Reference

See [PROJECT.md](PROJECT.md) (updated 2026-12-10), [ROADMAP.md](ROADMAP.md), [REQUIREMENTS.md](REQUIREMENTS.md), [MILESTONES.md](MILESTONES.md) and the [prior-state archive](milestones/state-archive-2026-12.md).

**Core value:** Run Saturn software faithfully through one deterministic machine whose behavior and host integration can be independently verified.
**Current focus:** Phase 38 — Research gate, contract truth-up and profile 9 identity

## Current Position

Phase: 38 (Research gate, contract truth-up and profile 9 identity) — EXECUTING
Plan: 2 of 4
Status: Ready to execute
Last activity: 2026-12-10 — Phase 38 execution started

Progress: [░░░░░░░░░░] 0%

## Boundaries

Headless-only. Native/AppKit authority was declined 2026-12-09; `appkit_host.m` stays untouched. No protected firmware, discs, saves or SDK assets; no physical hardware; no PII or private paths. No tag, release, publication, license, visibility or paid-service change. The 142 local commits ahead of `origin/main` stay local by owner decision on 2026-12-10. Existing stops remain in [AUTONOMY.md](AUTONOMY.md).

## Accumulated Context

- **v1.8 scope approved 2026-12-10:** the VDP1 command record — JP next/assign/skip-next/skip-assign with validated `CMDLINK` targets, plus per-sprite priority (`SPTYPE` types 0/1, PR bits in the sprite data, `PRISA`-`PRISD`), profile 9 built on profile 8. 16 requirements across BND/CMD/PRS/QUAL; five phases 38-42. See [scope synthesis](research/v1.8-scope/SUMMARY.md) and [adversarial review](research/v1.8-scope/ADVERSARIAL.md).
- **Primary-source correction:** `CMDCOLR` carries no priority field (it is the colour bank); priority is in the sprite data and selects one of eight VDP2 sprite priority registers at `1800F0H`-`1800F6H`. The profile-8 `CMDCOLR` mask is correct as written. Sources: VDP1 `p06_40`; VDP2 `p09_10`, `p09_20`, `p09_21`, `p11_10`.
- **Research gate (Phase 38):** pin `SPTYPE` types/PR positions, `PRISA`-`PRISD` fields, JP/link semantics and the target rule before any oracle freezes. 8bpp is out (sprite-to-CRAM mapping unobservable); call/return is out (return-target storage unknown).
- **Budget baseline:** headless gate 61 tests, 300 s deadline; installed copy 221,037 of 262,144 B (1,107 B slack against the 40,000 B guard); tracer builder 51,459 of 65,536 B; `build/` ~2.2 GB. No product bound is raised in v1.8.
- **Carried residuals:** the full sanitizer gate is load-sensitive on `original_graphics_game_contract` (50.9-53.0 s of 58 s); a contract truth-up is owed (`core.h` profiles 7/8, README 57 vs 61, qualification `--profile` list, `--frame` excludes profile 8); WARNING-1, WR-01 and the P18/P15/P17 residuals stay accepted with triggers.
- **Process brakes:** this STATE is a short digest; planning prose leaves `covered_digest`; retries use a diagnosis-bounded stop; gate records carry an opaque run ID.

## Next Action

Run `/gsd-discuss-phase 38` or `/gsd-plan-phase 38`.

## Session Continuity

**Last session:** 2026-12-10T17:48:46.089Z
**Stopped at:** Completed 38-01-PLAN.md
**Resume file:** None

## Deferred Items

| Category | Item | Status | Deferred At | Milestone |
|----------|------|--------|-------------|-----------|
| deferred_items | Unknown `preferences` key in the owner-modified `.planning/config.json` (file preserved unchanged) | acknowledged | 2026-12-09 | v1.4 |

## Blockers

None.

## Performance Metrics

| Plan | Duration | Tasks | Files |
|------|----------|-------|-------|
| Phase 38 P01 | 22 | 2 tasks | 2 files |

## Decisions

- [Phase 38]: BND-01 gate frozen in 38-GATE.md after re-reading all seven cited pages; skip-assign is [S] at p06_10; 0x7FFE0 and the 4096-word cap are model policy; 8bpp and call/return are out with named [U] blockers.
- [Phase 38]: Gate record guarded by HeadlessGate.test_gate_record_facts token assertion; no new CTest and no headless-count change.
