---
gsd_state_version: "1.0"
milestone: v1.2
milestone_name: Guest-driven VDP1 graphics and play
current_phase: 14
current_phase_name: Installed and background host qualification
current_plan: 2
status: executing
stopped_at: Completed 14-01-PLAN.md; 14-02 next; native gate remains closed
last_updated: "2026-11-11T05:59:33.416Z"
last_activity: 2026-11-11
last_activity_desc: Phase 14 plan 01 compiled; plan 02 next; native gate remains closed
state_head: fedc74ae7ec81118196ff2104f1a9e78e4e23e3e
progress:
  total_phases: 4
  completed_phases: 3
  total_plans: 9
  completed_plans: 7
  percent: 75
---

# Project State

## Project Reference

See: .planning/PROJECT.md (updated 2026-11-10)

**Core value:** Run Saturn software faithfully through one deterministic machine whose behavior and host integration can be independently verified.
**Current focus:** Phase 14 — Installed and background host qualification; compiled background prerequisite, installed integration next

## Current Position

Phase: 14 (Installed and background host qualification); fourth of 4 milestone phases
Current Plan: 2
Total Plans in Phase: 3
Status: Ready to execute
Last activity: 2026-11-11 — Phase 14 plan 01 compiled; plan 02 next; native gate remains closed

Progress: [████████░░] 75%

## Performance Metrics

- Current milestone: 4 phases; 3 verified complete; Phase 14 has one of three plans executed.
- Prior milestone metrics remain in the archived records.

**Per-Plan Metrics:**

| Plan | Duration | Tasks | Files |
|------|----------|-------|-------|
| Phase 11 P01 | 7min | 2 tasks | 9 files |
| Phase 11 P02 | 13min | 2 tasks | 10 files |
| Phase 12 P01 | 11min | 3 tasks | 6 files |
| Phase 12 P02 | 11min | 2 tasks | 8 files |
| Phase 13 P01 | 16min | 3 tasks | 12 files |
| Phase 13 P02 | 16min | 3 tasks | 8 files |
| Phase 14 P01 | 7min | 2 tasks | 7 files |

## Accumulated Context

### Decisions

- Owner approved v1.2 and Phases 11–14; all 18 requirements map once in [ROADMAP.md](ROADMAP.md). Phase 11 has two plans; 11-01 baseline and preservation observations pass.
- [Approved synthesis](research/v1.2-scope/SUMMARY.md) supersedes preliminary conflicts: source-backed buffer lifecycle, bounded CPU/device work, preserved v1.1 semantics, separate diagnostic/play fixtures and one canonical implementation. Use a durable graphics profile if prior observable semantics change.
- Phase 11 delivers actual public discovery, executable compatibility and diagnostic build/provenance seams; exact admission, controls, quotas and ordering are resolved there. Drawing assertions complete in Phase 12.
- Background launch applies immediately. Use focused headless checks until AppKit automation is background-safe; adapt activation before any focus-taking native/canonical test. Phase 14 is final acceptance, not deferred permission. Timeouts do not authorize foreground activation or renew old diagnostic allowances.
- [Phase 11]: Profile 4 exposes baseline-only execution with typed finite quotas; device/composition remain unavailable until their scheduled phases.
- [Phase 11]: GPROF-03 source-build/public-baseline and independent retained vectors pass; drawing/composition execution remains pending Phases 12/13.
- [Phase 12]: Profile 4 now exposes drawing and raw current-owner memory; change retains counters and swaps ownership without composition or completed video.
- [Phase 12]: Source-built diagnostic drawing is active; named real public assertions establish vectors, while composition and completed video remain pending Phase 13.
- [Phase 13]: Validate/latch composition controls before accepted change effects; sample unread NBG0 after CPU and publish only after final charged pixel.
- [Phase 13]: Separate original graphics guest uses fixed absolute input and instruction-derived erase/composition waits; actual public frame/work observations and copied captures are retained for review.
- [Phase 14]: Plan 01 is compile-only preparation; native execution remains stopped until current-source and invocation review followed by 14-03 background smoke.

### Pending Todos

None captured outside the approved roadmap.

### Blockers/Concerns

No blocker to headless execution. Native verification awaits background-safe automation; headless work can proceed within scope. Historical repair allowances remain closed. All rights, owner-files/hardware, paid-service, hosted-CI and license/visibility/publication/release stops remain in [AUTONOMY.md](AUTONOMY.md). No routine human UAT is planned for automatable software behavior.

## Previous Milestone Outcome

v1.1 is complete and archived: five phases, nine plans and all 24 requirements verified locally. See [milestone records](MILESTONES.md) for qualification limits and retained evidence. Hardware timing, physical input/scanout, normal boot, audio and broader compatibility remain unqualified.

## Next Action

Continue 14-02 installed integration, then parent current-source/invocation
review before 14-03 bounded background smoke. Plan 01 compiled without launching
an app; detached production-view capture remains unproven. Keep native/installed
execution stopped until the review. Historical allowances stay closed.
No user action is needed.

## Session Continuity

Last session: 2026-11-11T05:59:17.481Z
Stopped at: Completed 14-01-PLAN.md; 14-02 next; native gate remains closed
Resume file: None
