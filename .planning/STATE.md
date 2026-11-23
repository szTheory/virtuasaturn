---
gsd_state_version: "1.0"
milestone: v1.3
milestone_name: Guest-driven SCSP audio
status: planning
last_updated: "2026-11-23T22:30:00.000Z"
last_activity: 2026-11-23
progress:
  total_phases: 4
  completed_phases: 0
  total_plans: 0
  completed_plans: 0
  percent: 0
---

# Project State

## Project Reference

See [PROJECT.md](PROJECT.md), [roadmap](ROADMAP.md), [requirements](REQUIREMENTS.md) and [milestone records](MILESTONES.md).

**Core value:** Run Saturn software faithfully through one deterministic machine whose behavior and host integration can be independently verified.
**Current focus:** v1.3 Guest-driven SCSP audio, Phases 15–18. Roadmap created; Phase 15 (audio profile, stream seam and oracle provenance) is next. v1.2 is complete and archived.

## Current Position

Phase: 15 of 15–18 (Audio profile, stream seam and oracle provenance)
Plan: Not planned
Status: Ready to discuss Phase 15
Last activity: 2026-11-23 — v1.3 roadmap created (4 phases, 15/15 requirements mapped)

Progress: [░░░░░░░░░░] 0%

## Boundaries

Normal firmware/CD/retail boot, audible/hardware-accurate audio, sound-CPU behavior, other hosts, physical input/scanout and Saturn hardware timing remain unqualified. Protected content, owner hardware/files, paid services, license/visibility/first publication/hosted CI/release and historical diagnostic stops stay in [AUTONOMY.md](AUTONOMY.md). No tag or push was created.

## Accumulated Context

- Phase order puts the stream seam, reference oracle and source/policy record (AUD-15) in Phase 15, before the engine, so wrong-expectation controls exist first.
- Phase 15 research must resolve the SH-2 access-width conflict (p03_10 vs p01_10), behavior before the 0x0200 init write, whether slots run with the 68000 held in reset, the admitted registers and the cadence value.

## Next Action

`/gsd-discuss-phase 15` (or `/gsd-autonomous` once the owner approves the roadmap). Scope: [ROADMAP.md](ROADMAP.md); candidate research in [AUDIO.md](research/v1.3-scope/AUDIO.md).

## Session Continuity

Resumed 2026-11-23: pause handoff consumed, runtime switched codex to claude (`eb560fc`), owner selected the Audio route from four researched candidates, requirements defined (`1706e83`), roadmap created (uncommitted, awaiting owner approval). See [retrospective](RETROSPECTIVE.md) for lessons.
