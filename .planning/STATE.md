---
gsd_state_version: "1.0"
milestone: v1.1
milestone_name: Rights-cleared playable Saturn route
current_phase: 09
current_phase_name: Original Game and AppKit Play
current_plan: 2
status: verifying
stopped_at: Completed 09-02-PLAN.md; independent phase reviews remain
last_updated: "2026-11-10T22:31:27.507Z"
last_activity: 2026-11-10
last_activity_desc: Both Phase 9 plans complete; native play and sanitizer checks passed; independent reviews remain
state_head: 9f99e87c90569a75afe19951c32985a70fdceebf
progress:
  total_phases: 5
  completed_phases: 3
  total_plans: 8
  completed_plans: 8
  percent: 60
---

# Project State

## Project Reference

See: .planning/PROJECT.md (updated 2026-11-10)

**Core value:** Run Saturn software faithfully through one deterministic machine whose behavior and host integration can be independently verified.
**Current focus:** Phase 9 — Original Game and AppKit Play

## Current Position

Phase: 09 — Original Game and AppKit Play
Current Plan: 2
Total Plans in Phase: 2
Status: Phase complete — ready for verification
Last activity: 2026-11-10 — Both Phase 9 plans complete; independent reviews remain

Progress: [██████░░░░] 60%

## Performance Metrics

**Active milestone:** 3 verified phases, 8 completed plans. Phase 9 supplies the final original-game manifest, public game and actual AppKit responder/view evidence, with passing canonical native/sanitizer checks. Independent phase reviews remain before phase acceptance.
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
| Phase 09 P01 | 18min | 3 tasks | 11 files |
| Phase 09 P02 | 32min | 3 tasks | 8 files |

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

- [Phase 08]: Poll only the documented byte-wide 0x201000xx SMPC view; input→completion→CPU ordering and issue snapshot/one-tick completion are profile policy.
- [Phase 08]: Refuse terminal-time command issue before mutation when no reachable completion dispatch remains; independent whole/split and guest-fault probes close the review finding.
- [Phase 09]: Keep every game rule, input edge, semantic word and raster rectangle in the guest.
- [Phase 09]: Admit only exact profile-3 TST immediate; earlier profiles retain refusal behavior.
- [Phase 09]: Reduce redundant guest stores to fit bounded verification; preserve observations and existing deadlines.
- [Phase 09]: Keep native timing, key mapping, frame conversion and presentation outside the canonical machine.
- [Phase 09]: Group compatible real native negative controls in one child to remove repeated AppKit startup while retaining every failure mechanism.

### Pending Todos

None yet.

### Blockers/Concerns

- LibFuturo current-contract evidence is unavailable; record unknown fields without claiming fit or blocking native work.
- Phase 9's final original-game provenance/public observations and actual native responder/view route passed canonical native/sanitizer checks. Independent phase reviews and Phase 10 installed playable qualification remain. Normal IPL/firmware/CD boot remains deferred.
- Phases 7–8 device source gates, implementation and independent code/coverage/security/goal reviews are complete. Both Phase 9 plans are executed; the orchestrator owns independent code/security/UI/coverage/goal review and any resulting scoped fixes. No hardware timing, IRQ, undocumented alias or physical input/scanout evidence is inferred.
- Phase 6 independent code, coverage, security and goal reviews are complete; the code review findings were fixed. Continue independent reviews for later phase changes. Automated AppKit responder/view capture can qualify software behavior, not physical keyboard delivery, scanout or hardware timing.
- Protected firmware/media/saves/cartridge/SDK/test content, owner files/hardware, private information, paid services, license, visibility, first publication, hosted/public CI and release remain explicit owner stops under AUTONOMY.md. No missing right, authority or risk is accepted; these stops do not block local original-program work.

## Deferred Items

Items acknowledged and deferred at milestone close, most recent first:

| Category | Item | Status | Deferred At | Milestone |
|----------|------|--------|-------------|-----------|
| *(none)* | | | | |

## Session Continuity

Last session: 2026-11-10T22:31:27.372Z
Stopped at: Completed 09-02-PLAN.md; independent phase reviews remain
Resume file: None

## Operator Next Steps

- Orchestrator continues independent Phase 9 reviews, then final installed qualification and authorized local audit/closeout. No owner-input blocker or user action is needed; preserve explicit rights, hardware and publication stops.
