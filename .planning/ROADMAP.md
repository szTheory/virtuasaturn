# Roadmap: VirtuaSaturn

## Completed local engineering milestones

- **v1.3 Guest-driven SCSP audio** — Phases 15–18, complete 2026-11-25 (closed with recorded tech debt). [Archive](milestones/v1.3-ROADMAP.md) · [Audit](milestones/v1.3-MILESTONE-AUDIT.md)
- **v1.2 Guest-driven VDP1 graphics and play** — Phases 11–14, complete 2026-11-11. [Archive](milestones/v1.2-ROADMAP.md) · [Audit](milestones/v1.2-MILESTONE-AUDIT.md)
- **v1.1 Rights-cleared playable Saturn route** — Phases 6–10, complete 2026-11-10. [Archive](milestones/v1.1-ROADMAP.md)
- **v1.0 Diagnostic Proof** — Phases 1–5, complete 2026-11-10. [Archive](milestones/v1.0-ROADMAP.md)

Broader goals remain in [PROJECT.md](PROJECT.md); existing authority and qualification stops remain in [AUTONOMY.md](AUTONOMY.md). Local completion is not a software release or publication.

## v1.4 — SH-2 instruction set

Active milestone, started 2026-12-01. The owner approved the scope ([synthesis](research/v1.4-scope/SUMMARY.md)) and, the same day, this roadmap ([wording](AUTONOMY.md)). Run every SH-2 integer instruction form, delayed branch and instruction exception in a new profile 6, checked against independent decode, manual-derived and compiled-C oracles. Profiles 1–5 stay unchanged. Interrupts, timing, new graphics or audio behavior, anything new in the app, and retail or firmware boot are excluded. v1.4 is a local engineering identifier, not a software release.

The 30 [requirements](REQUIREMENTS.md) map to Phases 19–23. A safe verification floor comes first, then comparison kernels and their native results before the instructions they exercise, and the compiled-C and coverage oracles close only once all forms exist.

## Phases

- [x] **Phase 19: Safe verification floor** - Headless-by-default checks, failing sanitizer reports, restored size headroom, the missing security audits and a headless installed-consumer path. (completed 2026-12-01)
- [x] **Phase 20: CPU seam and oracles** - Provisional profile 6, a separate CPU translation unit with a swept decoder, and compiled-C kernels with recorded first failures. (completed 2026-12-04)
- [x] **Phase 21: Non-control instructions** - Data transfer, arithmetic, logic, shift, system register, multiply, divide and read-modify-write forms. (completed 2026-12-05)
- [x] **Phase 22: Branches and exceptions** - Delayed branches, instruction exceptions, return, the internal interrupt seam, and closure of the semantic and compiled-C oracles. (completed 2026-12-05)
- [x] **Phase 23: Proof and qualification** - Headless runner, CPU-state query, guest and installed-consumer proof, and a bounded qualification record. (completed 2026-12-09)

## Phase Details

### Phase 19: Safe verification floor

**Goal**: A developer can verify the project without launching native targets by accident, and a passing check can no longer hide a sanitizer report, an unclassified test or an unaudited threat.
**Depends on**: Nothing
**Requirements**: VER-01, VER-02, VER-03, VER-04, VER-05, VER-06, VER-07, VER-08
**Success Criteria** (what must be TRUE):
  1. A developer runs one headless check, with a sanitizer variant, that runs only an explicit allowlist, fails on an unclassified test or an unexpected selection, lists native tests as not run, writes a record rejected as canonical evidence and runs serially under high load. On macOS a command with neither the headless nor the `--native` flag exits non-zero before configuring anything, and README, AGENTS.md and the automatic workflow test command describe and use the same boundary.
  2. Any address or undefined-behavior sanitizer report fails its run, including output-matched tests (a must-fail control shows it); the audio host record fails under input-touch and configuration-change mutations; the runner self-test runs as a headless test.
  3. Installed-copy and builder-script headroom is restored by splitting helpers with no bound raised, and the installed, relocated consumer runs without launching any native target, with its evidence marked non-canonical.
  4. Each of Phases 15–18 has an independent security audit with file-and-line evidence and no open high-severity threat remains; the record states the result and limits of the VDP2 cycle-pattern recheck, with profiles 3–5 behavior unchanged.
**Plans**: 7/7 plans complete
Plans:
**Wave 1**
- [x] 19-01-PLAN.md — Headless gate, literal allowlist, bare macOS refusal and installed-route --native requirement (VER-01, VER-02, VER-08)

**Wave 2** *(blocked on Wave 1 completion)*
- [x] 19-02-PLAN.md — Independent launch review, first headless runs, automatic test command and documents (VER-01, VER-02)

**Wave 3** *(blocked on Wave 2 completion)*
- [x] 19-03-PLAN.md — Installed-copy and builder-script headroom by splitting helpers (VER-04)

**Wave 4** *(blocked on Wave 3 completion)*
- [x] 19-04-PLAN.md — Sanitizer reports fail existing headless paths, halting builds and comparisons that can fail (VER-03, VER-05)

**Wave 5** *(blocked on Wave 4 completion)*
- [x] 19-05-PLAN.md — Must-fail control, environment scrub, host-record counters and headless self-test behind one independent review (VER-03, VER-05)

**Wave 6** *(blocked on Wave 5 completion)*
- [x] 19-06-PLAN.md — No-native installed consumer, independent review, first measured runs (VER-08)

**Wave 7** *(blocked on Wave 6 completion)*
- [x] 19-07-PLAN.md — Independent audits of Phases 15–18, phase-end headless evidence and the VDP2 recheck record; Phase 19's own audit at the verify step (VER-06, VER-07)

**UI hint**: no

Notes:
- This phase changes safety-relevant check scripts. No new check or consumer path is first executed until it has been reviewed for native launches.
- No plan, here or later, runs `scripts/check.sh` without its headless mode, or `ctest` on an AppKit-ON build tree.
- Land the allowlist gate and `--native` refusal first: until then the automatic test command is a name-based exclusion list, so a new native test could slip in. Restore headroom before copied files or images grow.
- Audits use an independent auditor even if the threat register shows nothing open. Any open high-severity threat is fixed before Phase 20.
- Item detail and folded debt: [DEBT-VERIFICATION.md](research/v1.4-scope/DEBT-VERIFICATION.md).
- Includes this phase's own security audit step.

### Phase 20: CPU seam and oracles

**Goal**: Profile 6 exists as a provisional public profile on a separated CPU, and independent decode and compiled-C expectations are in place before new instruction behavior.
**Depends on**: Phase 19
**Requirements**: CPU-01, CPU-02, ORC-01, ORC-02
**Success Criteria** (what must be TRUE):
  1. A public consumer identifies profile 6 as provisional, built on profile 4 (graphics, no audio), with interrupts and timing unavailable; if the VDP2 recheck confirmed the finding, profile 6 admits only a compliant cycle tuple.
  2. Profiles 1–5 give the same results and fault kinds as before, including an every-instruction-word classification equal to the pre-change table.
  3. With the CPU in its own translation unit, the pure decoder agrees with the pinned `objdump -m sh2` on validity and operand fields for all 65,536 words, and an altered decoder entry fails the check.
  4. A developer rebuilds original freestanding C kernels reproducibly with the pinned local `sh-elf` compiler (provenance recorded, compiler neither committed nor shipped); without the compiler the check reports incomplete, never pass.
  5. Every comparison kernel has native sanitized expected results and a recorded first failing run on profile 6, made before the instructions it exercises exist.
**Plans**: 10/10 plans complete
Plans:
**Wave 1**
- [x] 20-01-PLAN.md — WR-01 per-argv native-name rule and native-test cache assertion (VER-01 carry; review batched in 20-07)
- [x] 20-02-PLAN.md — Pre-change classification table (profiles 1-5), QUAL-01 baseline captured before the CPU moves, and the static no-launch guard for the new tools (CPU-01)

**Wave 2** *(blocked on Wave 1 completion)*
- [x] 20-03-PLAN.md — Pure decoder, objdump 65,536-word oracle and generated mutant control (CPU-02)
- [x] 20-04-PLAN.md — Kernel build skeleton: pinned-compiler build, host sanitized expectation, exit-77 incomplete path, profile runner (ORC-01, ORC-02)

**Wave 3** *(blocked on Wave 2 completion)*
- [x] 20-05-PLAN.md — CPU seam move to src/sh2.c behind src/sh2.h, verbatim, profiles 1-5 unchanged (CPU-01)
- [x] 20-10-PLAN.md — Six more original kernels, UB probe, parallel host builds and complete provenance (ORC-01, ORC-02)

**Wave 4** *(blocked on Wave 3 completion)*
- [x] 20-09-PLAN.md — Decode-and-switch execution, source-list sites, full public evidence and mutation control (CPU-01, CPU-02)

**Wave 5** *(blocked on Wave 4 completion)*
- [x] 20-06-PLAN.md — VDP2 tuple re-read decision (owner checkpoint on Result B), provisional profile 6 and its public contract (CPU-01)

**Wave 6** *(blocked on Wave 5 completion)*
- [x] 20-07-PLAN.md — First-failing-run record machinery (one phase-directory record), batched registrations, independent launch review with retroactive review of pre-review tool runs (ORC-02, VER-01)

**Wave 7** *(blocked on Wave 6 completion)*
- [x] 20-08-PLAN.md — First failing runs on profile 6, first gated runs, measured go/no-go, independent security audit (CPU-01, CPU-02, ORC-01, ORC-02)
**UI hint**: no

Notes:
- Capture the pre-change classification table and the QUAL-01 "before" throughput and output digests before the CPU moves.
- Write comparison kernels fresh; the [compiler trial](research/v1.4-scope/COMPILER-TRIAL.md) kernels were only a toolchain probe. Review the libgcc license terms before any guest binary containing it is committed.
- Exit gate: a measured check-time and size-budget go/no-go against unchanged bounds. No-go stops before Phase 21.
- CPU-02 is proven at decoder level (65,536 words against the pinned objdump); execution through the decoder stays gated to the 23 existing forms and is shown by classification equality.
- Includes a security audit step.

### Phase 21: Non-control instructions

**Goal**: Guest code on profile 6 gets documented results from every non-control instruction form, and a refused access changes nothing.
**Depends on**: Phase 20
**Requirements**: ISA-01, ISA-02, ISA-03, ISA-04, ISA-05
**Success Criteria** (what must be TRUE):
  1. Data-transfer forms produce documented results, including sign extension, displacement scaling, register-indirect, GBR-relative, auto-increment and decrement and same-register operand cases.
  2. Arithmetic, logic, shift and rotate forms produce documented results and flag bits, with no sanitizer report.
  3. SR (documented writable bits), GBR, VBR, MACH, MACL and PR behave as documented and have defined values after load and reset.
  4. Multiply and multiply-accumulate forms, including saturation, produce documented results, and divide-step sequences equal host quotients over a stated set.
  5. Read-modify-write forms work, and any refused access, including in two-access and auto-increment forms, commits no register, memory or flag change.
**Plans**: 7/7 plans complete
**UI hint**: no

Plans:
**Wave 1**
- [x] 21-01-PLAN.md — Canonical SR, first profile 6 instruction, and headless contract harness

**Wave 2** *(blocked on Wave 1 completion)*
- [x] 21-02-PLAN.md — System and control register transfers

**Wave 3** *(blocked on Wave 2 completion)*
- [x] 21-03-PLAN.md — Data transfers, addressing modes, and alias cases

**Wave 4** *(blocked on Wave 3 completion)*
- [x] 21-04-PLAN.md — Arithmetic, logic, shifts, and rotations

**Wave 5** *(blocked on Wave 4 completion)*
- [x] 21-05-PLAN.md — Multiply, MAC saturation, and divide-step sequences

**Wave 6** *(blocked on Wave 5 completion)*
- [x] 21-06-PLAN.md — Byte read-modify-write and coverage of all non-control forms

**Wave 7** *(blocked on Wave 6 completion)*
- [x] 21-07-PLAN.md — Compiled C comparison and historical oracle preservation

Notes:
- Forms are checked here by manual-derived vectors and host identities, extending to forms the compiler does not emit (ORC-03 closes in Phase 22). Kernels may still fail on missing branches.
- Re-read primary sources at phase research.
- Includes a security audit step.

### Phase 22: Branches and exceptions

**Goal**: Every valid SH-2 integer instruction word executes on profile 6, every invalid word raises the documented exception, and the independent semantic and compiled-C oracles agree with the core.
**Depends on**: Phase 21
**Requirements**: ISA-06, EXC-01, EXC-02, EXC-03, EXC-04, ORC-03, ORC-04
**Success Criteria** (what must be TRUE):
  1. All delayed and conditional branch forms latch their target, apply the documented slot rules including PC-relative operands, and give identical results across advance partitions; the not-taken slot choice is labeled model policy.
  2. TRAPA, general illegal and slot-illegal instructions enter the guest vector with the documented vector number, stack order, saved PC and status register at a defined tick cost; return from exception restores PC and status register, visible in its delay slot; every valid word executes and every invalid word raises the documented exception.
  3. A failed stack push or vector fetch ends in one typed terminal fault with defined state; address errors remain typed faults and are listed as not modeled.
  4. Internal tests show one interrupt entry primitive with acceptance refusal, the documented no-accept points and a pending-source input to the waiting check, while no source exists and interrupts stay reported unavailable.
  5. Every comparison kernel gives identical results natively and on profile 6 and the wrong-expectation and withheld-kernel controls fail; manual-derived vectors cover forms the compiler does not emit, and a report lists each oracle's coverage and names any form with no semantic check.
**Plans:** 5/5 plans complete
**UI hint**: no

Plans:
**Wave 1**
- [x] 22-01-PLAN.md — Synchronous exception vectors, atomic frames and bounded dispatch

**Wave 2** *(blocked on Wave 1 completion)*
- [x] 22-02-PLAN.md — Delayed and conditional branches, legal slots and partition equivalence

**Wave 3** *(blocked on Wave 2 completion)*
- [x] 22-03-PLAN.md — RTE restoration and the internal interrupt acceptance seam

**Wave 4** *(blocked on Wave 3 completion)*
- [x] 22-04-PLAN.md — Full-word execution sweep and manual semantic inventory

**Wave 5** *(blocked on Wave 4 completion)*
- [x] 22-05-PLAN.md — Complete compiled-C comparisons, combined coverage and independent security audit

Notes:
- Exception tick cost touches advance accounting: fold in the carried tick-cap guard (P15 IN-01), and P17 IN-05 if advance semantics change ([DEBT-VERIFICATION.md](research/v1.4-scope/DEBT-VERIFICATION.md)).
- Includes a security audit step.

### Phase 23: Proof and qualification

**Goal**: A developer can run their own small program on profile 6, original guests and an installed consumer prove the route, and the record states exactly what was and was not observed.
**Depends on**: Phase 22
**Requirements**: RUN-01, RUN-02, PRF-01, PRF-02, QUAL-01, QUAL-02
**Success Criteria** (what must be TRUE):
  1. A developer runs their own image headlessly with a tick budget and gets stop reason, typed fault, CPU state and requested memory; oversized, malformed or missing input is refused.
  2. A public consumer reads copied CPU state through an additive query whose refusals leave caller storage and machine state unchanged.
  3. An original assembly guest exercising exceptions and a compiled C guest reach independently authored results; wrong-vector, wrong-saved-PC and altered-result controls fail.
  4. An installed, relocated consumer exercises profile 6 through public headers only.
  5. The qualification record gives before and after instruction throughput with identical output digests and no speed claim, measured check time and size against unchanged bounds, and observed and unobserved items (hardware, timing, interrupts, native); without an owner grant, claims are headless-only.
**Plans**: 5/5 plans executed
**UI hint**: no

Plans:
**Wave 1**
- [x] 23-01-PLAN.md — Add the copied CPU-state query and bounded developer runner.
- [x] 23-04-PLAN.md — Prepare the fixed-workload throughput comparison and report.

**Wave 2** *(blocked on Wave 1 completion)*
- [x] 23-02-PLAN.md — Prove exception delivery and compiled-C results through the public runner.
- [x] 23-03-PLAN.md — Exercise the relocated CPU-state consumer through installed public headers.

Integrate 23-02 before 23-03 within Wave 2 so the shared qualification test edits are sequential.

**Wave 3** *(blocked on Wave 2 completion)*
- [x] 23-05-PLAN.md — Audit, freeze, measure and verify the headless qualification.

Notes:
- Native authority is not granted. Ask only here, on frozen sources, with full terms (see section 6 of [DEBT-VERIFICATION.md](research/v1.4-scope/DEBT-VERIFICATION.md)); a delegated or unclear answer means headless-only.
- Includes a security audit step.

## Execution and Verification Constraints

- No plan runs `scripts/check.sh` without its headless mode (added in Phase 19), or `ctest` on an AppKit-ON build tree. Inspect any new selection with `ctest -N` first.
- Ladder: targeted headless per task, headless check per wave, headless sanitizer check also at each phase end. A headless pass is never reported as canonical evidence.
- Each phase has an explicit security audit step; autonomous execution does not run one by itself.
- Preserve profiles 1–5. Profile 6 stays provisional until the planned interrupt milestone closes.
- The compiler is test-only, uncommitted and built in ignored trees. No new runtime dependency or third-party test program.
- Size and time bounds stay unchanged; installed consumer time above 36 s of its 40 s limit goes to the owner.
- Existing rights, hardware, paid-service, license/visibility/publication/release and exhausted-budget stops remain in [AUTONOMY.md](AUTONOMY.md).

## Rolling priorities

Researched recommendations, not commitments, except the active milestone; each milestone is rescoped per the [scoping protocol](wiki/milestone-scoping-protocol.md) and needs owner approval. Current ratings and change triggers: [v1.4 synthesis](research/v1.4-scope/SUMMARY.md). Earlier horizon detail, predating this scope: [wiki/rolling-priorities.md](wiki/rolling-priorities.md).

- **Now:** v1.4 SH-2 instruction set (Phases 19–23).
- **Next (intended, not approved):** interrupts — sources, SCU interrupt controller, raster timeline and SLEEP wake.
- **After:** tile background plane (colour RAM and 16-colour cell NBG0), then indexed-color sprites.
- **Mid:** 68000 sound CPU and driver-style audio; VDP2 second plane/rotation, SCU DMA, timing model; boot/media Tier 0 (authored disc, area code, open HLE boot); address-error delivery, on-chip peripherals, cache and cycle timing.
- **Long / owner-gated:** guest-visible CD block and backup memory; retail boot, compatibility, other hosts, hardware timing, LibFuturo adoption, license/publication/release.
- **Accepted debt:** items not taken into v1.4 stay open with the triggers listed in [DEBT-VERIFICATION.md](research/v1.4-scope/DEBT-VERIFICATION.md) section 3 (including the untested profile-5 reload path, which needs native observation).

## Progress

Execution order: 19 → 20 → 21 → 22 → 23.

| Phase | Plans Complete | Status | Completed |
|-------|----------------|--------|-----------|
| 19. Safe verification floor | 7/7 | Complete    | 2026-12-01 |
| 20. CPU seam and oracles | 10/10 | Complete    | 2026-12-04 |
| 21. Non-control instructions | 7/7 | Complete    | 2026-12-05 |
| 22. Branches and exceptions | 5/5 | Complete    | 2026-12-05 |
| 23. Proof and qualification | 5/5 | Complete    | 2026-12-09 |

**Coverage:** 30/30 requirements mapped exactly once; no orphaned or duplicate mappings.
