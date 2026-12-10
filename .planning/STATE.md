---
gsd_state_version: "1.0"
milestone: v1.8
milestone_name: VDP1 command record and per-sprite priority
current_phase: 40
current_phase_name: Per-sprite priority
status: verifying
stopped_at: Completed 40-02-PLAN.md
last_updated: "2026-12-10T21:57:47.823Z"
last_activity: 2026-12-10
last_activity_desc: Phase 40 execution started
state_head: c509ed8b9f0c1be1f7b9cbac82691ea1198cc498
progress:
  total_phases: 5
  completed_phases: 2
  total_plans: 8
  completed_plans: 8
  percent: 40
---

# Project State

## Project Reference

See [PROJECT.md](PROJECT.md), [ROADMAP.md](ROADMAP.md), [REQUIREMENTS.md](REQUIREMENTS.md), [MILESTONES.md](MILESTONES.md) and the [prior-state archive](milestones/state-archive-2026-12.md).

**Core value:** Run Saturn software faithfully through one deterministic machine whose behavior and host integration can be independently verified. **Current focus:** Phase 40 — Per-sprite priority.

## Current Position

Phase: 40 (Per-sprite priority) — EXECUTING
Plan: 2 of 2
Status: Phase complete — ready for verification
Last activity: 2026-12-10 — Phase 40 execution started

Progress: [████░░░░░░] 40%

## Boundaries

Headless-only. Native/AppKit authority was declined 2026-12-09; `appkit_host.m` stays untouched. No protected firmware, discs, saves or SDK assets; no physical hardware; no PII or private paths. No tag, release, publication, license, visibility or paid-service change. The 142 local commits ahead of `origin/main` stay local by owner decision on 2026-12-10. Existing stops remain in [AUTONOMY.md](AUTONOMY.md).

## Accumulated Context

- **v1.8 scope approved 2026-12-10:** VDP1 command record (JP next/assign/skip-next/skip-assign, validated `CMDLINK`) plus per-sprite priority (SPTYPE 0/1, PR bits, PRISA-PRISD), profile 9 on profile 8; 16 requirements across BND/CMD/PRS/QUAL, phases 38-42. See [synthesis](research/v1.8-scope/SUMMARY.md) and [adversarial](research/v1.8-scope/ADVERSARIAL.md).
- **Primary-source correction:** `CMDCOLR` has no priority field; priority is in sprite data selecting one of eight VDP2 registers at `1800F0H`-`1800F6H` (VDP1 `p06_40`; VDP2 `p09_10`, `p09_20`, `p09_21`, `p11_10`).
- **Phases 38-39 complete 2026-12-10:** gate frozen (19 rows, all seven pages re-read); profile 9 appended with `vs_vdp1_command_profile_get` and executes JP next/assign/skip-next/skip-assign with validated `CMDLINK` targets (alignment, `0x7FFE0`, sequential overflow), decode-time advance and appended faults 23/24; 4,096-word cap sole bound; sanitizer measured at 11.39/11.69 s; profiles 1-8 keep `0x13d34bad`; `command_profile_contract` 17/17; verifications passed 13/13 and 11/11. Security audit (`SECURITY.md`) remains an explicit owner step.
- **Budget baseline:** headless gate 62 tests, 300 s deadline; installed copy 221,037 of 262,144 B; tracer builder 51,459 of 65,536 B; `build/` ~2.2 GB. No product bound is raised in v1.8. **Residuals and brakes:** the sanitizer gate is load-sensitive on `original_graphics_game_contract` (50.9-53.0 s of 58 s); WARNING-1, WR-01 and P18/P15/P17 stay accepted with triggers; STATE is a short digest, retries are diagnosis-bounded, gate records carry an opaque run ID.

## Session Continuity

**Last session:** 2026-12-10T21:57:47.604Z
**Stopped at:** Completed 40-02-PLAN.md
**Resume file:** None

## Deferred Items

| Category | Item | Status | Deferred At | Milestone |
|----------|------|--------|-------------|-----------|
| deferred_items | Unknown `preferences` key in `.planning/config.json` (preserved unchanged) | acknowledged | 2026-12-09 | v1.4 |
| security | Phase 38/39 `SECURITY.md` not produced; autonomous execution does not run the explicit security audit | owner step | 2026-12-10 | v1.8 |

## Blockers

None.

## Performance Metrics

Phase 39: P01 4 min/4 files, P02 9 min/5 files. Phase 40: P01 9 min/2 files.
**Per-Plan Metrics:**

| Plan | Duration | Tasks | Files |
|------|----------|-------|-------|
| Phase 40 P02 | 2min | 2 tasks | 5 files |

## Decisions

- [Phases 38-39]: gate frozen (19 rows, all seven pages re-read); profile 9 identity plus JP next/assign/skip-next/skip-assign with decode-time advance and validated `CMDLINK` (alignment, `0x7FFE0`, sequential overflow); faults 23/24; 4,096-word cap sole bound; profiles 1-8 keep `0x13d34bad`; verifications 13/13 and 11/11.
- [Phase 40]: SPTYPE 0/1 latched at FBCR=3; the selected PRISA-PRISD field is read live per pixel; CMDCOLR `0x180F` is model policy (PR bits 15-13, CC 12-11 and low 3-0 refused); PRISA-PRISD use `0x0707`.
- [Sanitizer]: `original_graphics_game_contract` 11.39 s isolated / 11.69 s loaded (51.66 s of 58 s); no `RUN_SERIAL`; archived-phase fallback restored the gate.
- [Phase 40]: Profile-9 machine string, query comments, header and docs state per-sprite priority as implemented in Phase 40; the CMDCOLR 0x180F PR carrier is labelled model policy and profile 8 keeps 0xF80F; profiles 1-8 and 0x13d34bad unchanged.
