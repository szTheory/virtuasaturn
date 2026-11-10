---
gsd_state_version: "1.0"
milestone: v1.1
milestone_name: Rights-cleared playable Saturn route
current_phase: 08
current_phase_name: Guest-visible SMPC Pad
current_plan: 1
status: verifying
stopped_at: Completed 08-01-PLAN.md; independent phase reviews and goal verification follow
last_updated: "2026-11-10T21:19:53.045Z"
last_activity: 2026-11-10
last_activity_desc: Phase 7 complete, transitioned to Phase 08
state_head: 29e9634dbc9b2acb517c14e955f665956124d3c2
progress:
  total_phases: 5
  completed_phases: 2
  total_plans: 8
  completed_plans: 6
  percent: 40
---

# Project State

## Project Reference

See: .planning/PROJECT.md (updated 2026-11-10)

**Core value:** Run Saturn software faithfully through one deterministic machine whose behavior and host integration can be independently verified.
**Current focus:** Phase 8 — Guest-visible SMPC Pad

## Current Position

Phase: 08 — Guest-visible SMPC Pad
Current Plan: 1
Total Plans in Phase: 1
Status: Phase complete — ready for verification
Last activity: 2026-11-10 — Phase 7 complete, transitioned to Phase 08

Progress: [████░░░░░░] 40%

## Performance Metrics

**Active milestone:** 2 completed phases, 5 completed plans; Phase 7 raw-frame evidence and closed review dispositions are linked from its verification report. Phase 8 has one checked plan ready to execute.
**Prior milestone:** 8 completed plans across Phases 1–5 (2/2/2/1/1); aggregate duration not measured. Retained recent plan observations: 02-01 24 min/3 tasks/10 files; 03-01 11 min/3/10; 03-02 24 min/3/14; 04-01 10 min/3/10; 05-01 18 min/3/10. These are historical observations, not v1.1 estimates.
**Per-Plan Metrics:**

| Plan | Duration | Tasks | Files |
|------|----------|-------|-------|
| Phase 06 P01 | 37 min | 2 tasks | 9 files |
| Phase 06 P02 | 40m | 1 tasks | 8 files |
| Phase 06 P03 | 42min | 3 tasks | 9 files |
| Phase 07 P01 | 43min | 3 tasks | 14 files |
| Phase 07 P02 | 7min | 2 tasks | 6 files |
| Phase 08 P01 | 13min | 3 tasks | 16 files |

## Accumulated Context

### Decisions

Full decisions and verified v1.0 contracts remain in [PROJECT.md](PROJECT.md), [archived roadmap](milestones/v1.0-ROADMAP.md), [phase artifacts](milestones/v1.0-phases/) and [qualification](../docs/qualification.md).

- v1.0 is completed local diagnostic/package engineering, with no release, tag or publication. Preserve its direct/shared profiles, private generic decoder/registers, bounded copied operations, typed waits/faults, full-range validation and mutation-free refusal/counter-overflow behavior.
- Diagnostic timing remains synthetic: direct 4096-byte limits/dispatch ticks; shared input/SCU/master/slave ordering with guest-memory transfer and two contexts. Existing fixed semantic runner predicates and fail-closed real-process classification remain unchanged in meaning.
- Native media remains bounded/owned and outside guest CD/time/I/O; reset/load retain mounts/counters and invalidate work; backup/snapshot stay distinct pointer-first unsupported refusals. Unix Makefiles package probes and separate built/installed ranlib archive identities retain their observed limits.
- Native macOS arm64 C17/CMake/CTest and ASan/UBSan have diagnostic evidence only; other hosts, hardware timing, normal boot and playability remain unqualified. Current LibFuturo source unavailability blocks adoption only; no native dependency is required.
- v1.1 selects one original silent SH-2 game, distinct direct-RAM-load profile, source-gated VDP2 NBG0 and SMPC INTBACK, native AppKit and relocated public Release consumer. No SDK/firmware/CD/SDL runtime is required. Keep host clocks/files/physical input/presentation outside the deterministic machine.
- Phase 6 establishes a generic execution tracer and validates build-only pinned GNU SH tools/source facts first; Phase 9 completes final-game EVID-02 provenance. Useful regressions, bounded public observations, refusals and sanitizers begin early; Phase 10 owns final qualification. No preliminary tracer completes the final game requirement.
- Owner delegated this milestone through discussion/research/planning, implementation/review/verification, scoped fixes/bounded retests, local commits, audit and local closeout. Routine phase/scope bookkeeping needs no repeated acknowledgment; a new milestone remains a scope boundary. See [AUTONOMY.md](AUTONOMY.md).
- [Phase 06]: The direct-load profile uses a private 1 MiB WorkRAM-H backing, 64 KiB image cap, canonical/cache-through aliases, and a reserved 64 KiB stack without assuming 32 MiB mirroring.
- [Phase 06]: The original tracer uses offline pinned GNU Binutils 2.47.20260726 with manual-derived opcode/result expectations and explicit source/tool provenance.
- [Phase 06]: Keep new instruction, bus and delay behavior gated to the direct-load profile in the existing private decoder.
- [Phase 06]: Implement CMP/GE as signed Rn >= Rm and keep fixture expectations independent of emulator output.
- [Phase 06]: Keep --tracer in the host process and use the existing public C API; Plan 06-03 adds no exported C symbol.
- [Phase 06]: Require the independent 14-word vector, exact 94 synthetic dispatches, waiting stop and no fault for a passing tracer record.
- [Phase 06]: Local fixture development is authorized while public license and redistribution status remain undecided.
- [Phase 07]: Frames publish at 1024 cumulative attempted dispatches; this synthetic policy is independent of host call chunking and hardware timing.
- [Phase 07]: Preserve unsupported JMP; use existing JSR to observe RAM-only device fetch refusal.
- [Phase 07]: Reuse one relocated consumer/package installation with separate video and legacy diagnostic negative controls.
- [Phase 07]: Review corrected source-defined register masks; independent tests expose bit-15 masking and partial long-write effects. All current review findings are closed.
- [Phase 08]: Profile 3 adds only the documented odd-byte 201000xx INTBACK tuple; issue snapshots logical input and completes after next-tick input before CPU, without IRQ.

### Pending Todos

None yet.

### Blockers/Concerns

- LibFuturo current-contract evidence is unavailable; record unknown fields without claiming fit or blocking native work.
- Phase 6 direct-load/tracer software behavior is verified. Final game provenance and playable qualification remain required in Phases 9–10. Normal IPL/firmware/CD boot remains deferred.
- Phase 7 VDP2 source gate, implementation and independent review/coverage/security/goal checks are complete. Phase 8 source and adversarial gates resolve its narrow peripheral-only INTBACK path and explicit one-tick polling model; implementation and observations remain next. No hardware timing/IRQ or undocumented physical alias admission is inferred.
- Phase 6 independent code, coverage, security and goal reviews are complete; the code review findings were fixed. Continue independent reviews for later phase changes. Automated AppKit responder/view capture can qualify software behavior, not physical keyboard delivery, scanout or hardware timing.
- Protected firmware/media/saves/cartridge/SDK/test content, owner files/hardware, private information, paid services, license, visibility, first publication, hosted/public CI and release remain explicit owner stops under AUTONOMY.md. No missing right, authority or risk is accepted; these stops do not block local original-program work.

## Deferred Items

Items acknowledged and deferred at milestone close, most recent first:

| Category | Item | Status | Deferred At | Milestone |
|----------|------|--------|-------------|-----------|
| *(none)* | | | | |

## Session Continuity

Last session: 2026-11-10T21:19:45.300Z
Stopped at: Completed 08-01-PLAN.md; independent phase reviews and goal verification follow
Resume file: None

## Operator Next Steps

- Agent continues the checked Phase 8 plan, then the remaining authorized milestone through local audit/closeout. No owner-input blocker or user action is needed; preserve explicit rights, hardware and publication stops.
