---
gsd_state_version: "1.0"
milestone: v1.2
milestone_name: Guest-driven VDP1 graphics and play
current_phase: 14
current_phase_name: Installed and background host qualification
current_plan: 3
status: verifying
stopped_at: Completed 14-03-PLAN.md; Phase 14 independent reviews and goal verification next
last_updated: "2026-11-11T07:03:09.615Z"
last_activity: 2026-11-11
last_activity_desc: Phase 14 execution complete; current native and sanitizer qualification passes; independent reviews next
state_head: 9fad61d1f0fb89df8982e8e8461a4668b97342ce
progress:
  total_phases: 4
  completed_phases: 3
  total_plans: 9
  completed_plans: 9
  percent: 75
---

# Project State

## Project Reference

See: .planning/PROJECT.md (updated 2026-11-10)

**Core value:** Run Saturn software faithfully through one deterministic machine whose behavior and host integration can be independently verified.
**Current focus:** Phase 14 — execution complete; independent reviews and goal verification next

## Current Position

Phase: 14 (Installed and background host qualification); fourth of 4 milestone phases
Current Plan: 3
Total Plans in Phase: 3
Status: Phase complete — ready for verification
Last activity: 2026-11-11 — Current installed/background native and sanitizer qualification passes; independent reviews next

Progress: [████████░░] 75%

## Performance Metrics

- Current milestone: 4 phases; 3 verified complete; all three Phase 14 plans executed; independent verification remains.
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
| Phase 14 P02 | 18min | 2 tasks | 7 files |
| Phase 14 P03 | 37min | 3 tasks | 11 files |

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
- [Phase 14]: Diagnostic manifest/admission checks stay parent-side; unused manifest is omitted from the copied runtime payload while image/source/tool identities remain bound.
- [Phase 14]: Installed route schema 2 requires current graphics/background resources; offline validator records establish rejection behavior only, with native/installed acceptance pending plan 03.
- [Phase 14]: Actual Prohibited/windowless production bitmap and installed native/sanitizer acceptance pass; retain input/layout inheritance and physical limits.
- [Phase 14]: Preserve exact archive/source bounds with deterministic Apple indexing and bounded helper provenance; remove only measured duplicate positive coverage.

### Pending Todos

None captured outside the approved roadmap.

### Blockers/Concerns

No execution blocker remains. Current Prohibited/windowless production pixels and
the exact native/sanitizer installed routes pass within unchanged bounds.
Independent reviews and goal verification remain before phase/milestone close.
Historical repair allowances remain closed. All rights, owner-files/hardware,
paid-service, hosted-CI and license/visibility/publication/release stops remain
in [AUTONOMY.md](AUTONOMY.md). No routine human UAT is needed for observed software
behavior; physical input/scanout and other unobserved limits remain explicit.

## Previous Milestone Outcome

v1.1 is complete and archived: five phases, nine plans and all 24 requirements verified locally. See [milestone records](MILESTONES.md) for qualification limits and retained evidence. Hardware timing, physical input/scanout, normal boot, audio and broader compatibility remain unqualified.

## Next Action

Parent performs Phase 14 independent reviews and goal verification, followed by
the authorized local milestone audit/closeout. See [14-03 summary](phases/14-installed-and-background-host-qualification/14-03-SUMMARY.md)
for the settled evidence, diagnosed corrections, costs and retained limits.
Reuse current passed checks for documentation-only work. No user action is needed.

## Session Continuity

Last session: 2026-11-11T07:03:09.457Z
Stopped at: Completed 14-03-PLAN.md; Phase 14 independent reviews and goal verification next
Resume file: None
