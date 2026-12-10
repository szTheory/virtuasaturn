---
gsd_state_version: "1.0"
milestone: v1.8
milestone_name: VDP1 command record and per-sprite priority
current_phase: 40
current_phase_name: Per-sprite priority
status: executing
stopped_at: Completed 40-01-PLAN.md
last_updated: "2026-12-10T21:50:40.437Z"
last_activity: 2026-12-10
last_activity_desc: Phase 40 execution started
state_head: 9a23e3315dd1a37cd3ffd5f6ef1f641d95885726
progress:
  total_phases: 5
  completed_phases: 2
  total_plans: 8
  completed_plans: 7
  percent: 40
---

# Project State

## Project Reference

See [PROJECT.md](PROJECT.md), [ROADMAP.md](ROADMAP.md), [REQUIREMENTS.md](REQUIREMENTS.md), [MILESTONES.md](MILESTONES.md) and the [prior-state archive](milestones/state-archive-2026-12.md).

**Core value:** Run Saturn software faithfully through one deterministic machine whose behavior and host integration can be independently verified. **Current focus:** Phase 40 — Per-sprite priority.

## Current Position

Phase: 40 (Per-sprite priority) — EXECUTING
Plan: 2 of 2
Status: Ready to execute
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

**Last session:** 2026-12-10T21:50:40.296Z
**Stopped at:** Completed 40-01-PLAN.md
**Resume file:** None

## Deferred Items

| Category | Item | Status | Deferred At | Milestone |
|----------|------|--------|-------------|-----------|
| deferred_items | Unknown `preferences` key in `.planning/config.json` (preserved unchanged) | acknowledged | 2026-12-09 | v1.4 |
| security | Phase 38/39 `SECURITY.md` not produced; autonomous execution does not run the explicit security audit | owner step | 2026-12-10 | v1.8 |

## Blockers

None.

## Performance Metrics

| Plan | Duration | Tasks | Files |
|------|----------|-------|-------|
| Phase 39 P01 | 4 | 2 tasks | 4 files |
| Phase 39 P02 | 9 | 2 tasks | 5 files |
| Phase 40 P01 | 9 | 3 tasks | 2 files |

## Decisions

- [Phase 38]: BND-01 gate frozen in 38-GATE.md after re-reading all seven cited pages; skip-assign is [S] at p06_10; 0x7FFE0 and the 4096-word cap are model policy; 8bpp and call/return are out with named [U] blockers; guarded by `test_gate_record_facts`.
- [Phase 38]: P02: `original_graphics_game_contract` 11.39 s isolated / 11.69 s loaded (ctest 51.66 s of 58 s); contention did not reproduce so no `RUN_SERIAL`; an archived-phase fallback restored the sanitizer gate; the same-cycle ordering contract is model policy with [U] cross-device questions.
- [Phase 38]: P03/P04: profile 9 appended on profile 8 (`direct-load-sh2-command-priority-provisional`, query exact-equality 9); profiles 1-7 keep `0x13d34bad`; profile-6 unknown-id 9->10; headless count 61->62 (README 62); truth-up is comments/docs only with header ranges 6-9/7-9/2-9/3-9 and `--frame` 5|6|7.
- [Phase 39]: Profile 9 decodes JP next/assign/skip-next/skip-assign at record decode; CMDLINK targets are validated at decode and at the fetch site; the next address is private and consumed by finish_sprite_pixel; profiles 1-8 keep the flat advance and 0x13d34bad
- [Phase 39]: Plan 39-02: the 4,096-fetched-word cap is the sole enforced list bound; a profile-9 FETCH at the cap raises VS_GUEST_FAULT_GRAPHICS_LIST_EXHAUSTED while profiles 1-8 keep GRAPHICS_LIMIT; no command_records bound; docs state implemented Phase 39 behavior with priority left to Phase 40
- [Phase 40]: P01: Profile 9 latches SPTYPE at the FBCR=3 trigger and reads the selected PRISA-PRISD field live per pixel; the CMDCOLR 0x180F carrier is model policy (PR bits 15-13, CC 12-11 and low 3-0 refused), and PRISA-PRISD use 0x0707 so reserved bits fault DATA_RANGE at the store
