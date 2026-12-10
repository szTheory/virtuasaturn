---
gsd_state_version: "1.0"
milestone: v1.8
milestone_name: VDP1 command record and per-sprite priority
current_phase: 38
current_phase_name: Research gate, contract truth-up and profile 9 identity
status: verifying
stopped_at: Completed 38-04-PLAN.md
last_updated: "2026-12-10T18:12:46.796Z"
last_activity: 2026-12-10
last_activity_desc: Phase 38 execution started
state_head: 7ed70539c32e51e17f0e757fd32223f57dfdc8c1
progress:
  total_phases: 5
  completed_phases: 0
  total_plans: 4
  completed_plans: 4
  percent: 0
---

# Project State

## Project Reference

See [PROJECT.md](PROJECT.md), [ROADMAP.md](ROADMAP.md), [REQUIREMENTS.md](REQUIREMENTS.md), [MILESTONES.md](MILESTONES.md) and the [prior-state archive](milestones/state-archive-2026-12.md).

**Core value:** Run Saturn software faithfully through one deterministic machine whose behavior and host integration can be independently verified. **Current focus:** Phase 38 — Research gate, contract truth-up and profile 9 identity.

## Current Position

Phase: 38 (Research gate, contract truth-up and profile 9 identity) — EXECUTING
Plan: 4 of 4
Status: Phase complete — ready for verification
Last activity: 2026-12-10 — Phase 38 execution started

Progress: [░░░░░░░░░░] 0%

## Boundaries

Headless-only. Native/AppKit authority was declined 2026-12-09; `appkit_host.m` stays untouched. No protected firmware, discs, saves or SDK assets; no physical hardware; no PII or private paths. No tag, release, publication, license, visibility or paid-service change. The 142 local commits ahead of `origin/main` stay local by owner decision on 2026-12-10. Existing stops remain in [AUTONOMY.md](AUTONOMY.md).

## Accumulated Context

- **v1.8 scope approved 2026-12-10:** VDP1 command record (JP next/assign/skip-next/skip-assign, validated `CMDLINK`) plus per-sprite priority (SPTYPE 0/1, PR bits, PRISA-PRISD), profile 9 on profile 8; 16 requirements across BND/CMD/PRS/QUAL, phases 38-42. See [synthesis](research/v1.8-scope/SUMMARY.md) and [adversarial](research/v1.8-scope/ADVERSARIAL.md).
- **Primary-source correction:** `CMDCOLR` has no priority field; priority is in sprite data selecting one of eight VDP2 registers at `1800F0H`-`1800F6H` (VDP1 `p06_40`; VDP2 `p09_10`, `p09_20`, `p09_21`, `p11_10`).
- **Research gate (Phase 38):** pin SPTYPE/PR, PRISA-PRISD, JP/link and the target rule before any oracle freezes; 8bpp and call/return are out with named blockers.
- **Budget baseline:** headless gate 62 tests, 300 s deadline; installed copy 221,037 of 262,144 B; tracer builder 51,459 of 65,536 B; `build/` ~2.2 GB. No product bound is raised in v1.8.
- **Residuals and brakes:** the sanitizer gate is load-sensitive on `original_graphics_game_contract` (50.9-53.0 s of 58 s); WARNING-1, WR-01 and P18/P15/P17 stay accepted with triggers; STATE is a short digest, retries are diagnosis-bounded, gate records carry an opaque run ID.

## Session Continuity

**Last session:** 2026-12-10T18:12:46.779Z
**Stopped at:** Completed 38-04-PLAN.md
**Resume file:** None

## Deferred Items

| Category | Item | Status | Deferred At | Milestone |
|----------|------|--------|-------------|-----------|
| deferred_items | Unknown `preferences` key in `.planning/config.json` (preserved unchanged) | acknowledged | 2026-12-09 | v1.4 |

## Blockers

None.

## Performance Metrics

| Plan | Duration | Tasks | Files |
|------|----------|-------|-------|
| Phase 38 P01 | 22 | 2 tasks | 2 files |
| Phase 38 P02 | 27 | 2 tasks | 3 files |
| Phase 38 P03 | 24 | 2 tasks | 10 files |
| Phase 38 P04 | 7 | 2 tasks | 6 files |

## Decisions

- [Phase 38]: BND-01 gate frozen in 38-GATE.md after re-reading all seven cited pages; skip-assign is [S] at p06_10; 0x7FFE0 and the 4096-word cap are model policy; 8bpp and call/return are out with named [U] blockers.
- [Phase 38]: Gate record guarded by HeadlessGate.test_gate_record_facts token assertion; no new CTest and no headless-count change.
- [Phase 38]: P02: original_graphics_game_contract measured 11.39 s isolated and 11.69 s loaded (ctest 51.66 s of 58 s); contention did not reproduce so RUN_SERIAL was not applied; the sanitizer gate was restored with an archived-phase path fallback and a 75-line STATE; the same-cycle ordering contract is model policy with [U] cross-device questions.
- [Phase 38]: P03: profile 9 appended as a one-way identity built on profile 8 (VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY = 9, direct-load-sh2-command-priority-provisional); the sprite query stays exact-equality 8 and the new vs_vdp1_command_profile_get gates on exact equality to 9; profiles 1-7 keep 0x13d34bad, the command query reports the pinned Phase 39-40 target contract, the profile-6 unknown-id moves 9->10, and the headless count cascade moves 61->62 with README at 62.
- [Phase 38]: P04: contract truth-up is comments/docs only; header comments name profiles 6-9/7-9/2-9/3-9, the sprite comment stays profile 8 only, the --frame list is 5|6|7 with profile-8 non-admission, the profile-9 vs_vdp1_command_profile_get row and graphics section are additive, and casefolded stale-phrase tests guard the truth-up; headless gate 62 tests green.
