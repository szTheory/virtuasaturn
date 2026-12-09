# Requirements: VirtuaSaturn v1.4 SH-2 instruction set

**Defined:** 2026-12-01
**Core Value:** Run Saturn software faithfully through one deterministic machine whose behavior and host integration can be independently verified.
**Scope source:** Owner approved the CPU route, a test-only SH-2 compiler and a headless-by-default check on 2026-12-01 ([approved synthesis](research/v1.4-scope/SUMMARY.md), wording in [AUTONOMY.md](AUTONOMY.md)). The [compiler trial](research/v1.4-scope/COMPILER-TRIAL.md) passed. Research files are dated inputs: re-read primary sources at phase research.

## v1.4 Requirements

IDs are distinct from completed milestones. Each maps to one phase. A passing compiled kernel or a matching digest establishes only what that check observes; none of these is hardware evidence.

### Safe verification floor

- [x] **VER-01**: A developer runs one headless check, with a sanitizer variant, that executes an explicit allowlist, proves allowlist and native set are disjoint and together equal the required set (so a new test must be classified), verifies the selection before running, reports native tests as not run, produces a record that is rejected as canonical evidence, and runs serially under high load.
- [x] **VER-02**: On macOS the full native check runs only with an explicit `--native` flag; a command with neither flag exits non-zero before configuring or running anything and never downgrades silently; README, AGENTS.md and the automatic workflow test command describe and use the same boundary.
- [x] **VER-03**: Any address or undefined-behavior sanitizer report fails its run, including tests that pass on output matching, shown by a control that must fail.
- [x] **VER-04**: Installed-copy and builder-script size headroom is restored by splitting helpers, with no bound raised.
- [x] **VER-05**: The audio host record asserts its input-touch and configuration-change counters with failing mutations, and the runner self-test is registered as a headless test.
- [x] **VER-06**: Phases 15–18 each have a retroactive security audit by an independent auditor with file-and-line evidence; any open high-severity threat is fixed before CPU work starts.
- [x] **VER-07**: The disputed VDP2 cycle-pattern claim is rechecked against the best primary source reachable and the record states the result and its limits; profiles 3–5 behavior is unchanged.
- [x] **VER-08**: The installed and relocated consumer can be exercised without launching any native target, with evidence marked non-canonical; the new path is reviewed for native launches before its first execution.

### Profile and CPU seam

- [x] **CPU-01**: A public consumer identifies profile 6 as provisional, built on profile 4 (graphics, no audio), with interrupts and timing reported unavailable; profiles 1–5 results and fault kinds are unchanged, including an every-instruction-word classification equal to the pre-change table. If VER-07 confirms the finding, profile 6 admits only a compliant cycle tuple.
- [x] **CPU-02**: CPU execution has its own translation unit and a pure decoder; for every 16-bit word, profile-6 validity and operand fields agree with the pinned `objdump -m sh2`, and an altered decoder entry fails the check.

### Independent oracles

- [x] **ORC-01**: A developer builds original freestanding C kernels reproducibly with the pinned local `sh-elf` compiler, whose provenance is recorded and which is neither committed nor shipped; without the compiler the check reports incomplete, never pass.
- [x] **ORC-02**: Comparison kernels and their native (sanitized) expected results exist before the instructions they exercise, and each kernel's first failing run on profile 6 is recorded.
- [x] **ORC-03**: Forms the compiler does not emit are checked by vectors derived from the manual's operation descriptions, using host arithmetic identities where one applies; a report lists which forms each oracle covers and names any form with no semantic check.
- [x] **ORC-04**: Every comparison kernel gives identical results natively and on profile 6, and wrong-expectation and withheld-kernel controls fail.

### Instruction forms

- [x] **ISA-01**: Data-transfer forms produce documented results, including sign extension, displacement scaling, register-indirect, GBR-relative, auto-increment and decrement and same-register operand cases.
- [x] **ISA-02**: Arithmetic, logic, shift and rotate forms produce documented results and flag bits without relying on undefined host behavior.
- [x] **ISA-03**: System and control register forms handle SR (documented writable bits), GBR, VBR, MACH, MACL and PR, with defined values after load and reset.
- [x] **ISA-04**: Multiply, multiply-accumulate (including saturation) and divide-step forms produce documented results; division sequences equal host quotients over a stated set.
- [x] **ISA-05**: Read-modify-write forms work, and any refused access, including in two-access and auto-increment forms, commits no register, memory or flag change.
- [x] **ISA-06**: All delayed and conditional branch forms latch their target, apply the documented slot rules including PC-relative operands, and give identical results across advance partitions; the not-taken slot choice is labeled model policy.

### Instruction exceptions

- [x] **EXC-01**: TRAPA, general illegal and slot-illegal instructions enter the guest vector with documented vector number, stack order, saved PC and status register, at a defined tick cost; in profile 6 every valid integer instruction word executes and every invalid word raises the documented exception.
- [x] **EXC-02**: Return from exception restores PC and status register, with the restored status visible in its delay slot.
- [x] **EXC-03**: A failed stack push or vector fetch ends in one typed terminal fault with defined state; address errors remain typed faults and are listed as not modeled.
- [x] **EXC-04**: The interrupt seam is present and tested internally: one entry primitive with acceptance refusal, the documented no-accept points, and a pending-source input to the waiting check. No interrupt source exists and interrupts stay reported unavailable.

### Developer use and qualification

- [x] **RUN-01**: A developer runs their own image headlessly on profile 6 with a tick budget and gets stop reason, typed fault, CPU state and requested memory; oversized, malformed or missing input is refused.
- [x] **RUN-02**: The public API gains an additive copied CPU-state query whose refusals leave caller storage and machine state unchanged.
- [x] **PRF-01**: An original assembly guest exercising exceptions and a compiled C guest reach independently authored results; wrong vector, wrong saved PC and altered-result controls fail.
- [x] **PRF-02**: An installed, relocated consumer exercises profile 6 through public headers only.
- [x] **QUAL-01**: Instruction throughput on the existing original guests is recorded before and after with identical output digests, as a measurement with no speed claim.
- [x] **QUAL-02**: Qualification states what was observed and unobserved (hardware, timing, interrupts, native) and measured check time and size against unchanged bounds; native evidence appears only if the owner grants it in the final phase, otherwise claims are headless-only.

## Future Requirements (not in this milestone)

- Interrupt sources, SCU interrupt controller, raster timeline and SLEEP wake (planned next, approved separately).
- Tile background plane, then indexed-color sprites.
- Address-error exception delivery, on-chip peripherals, cache, cycle timing.

## Out of Scope

| Item | Reason |
|---|---|
| Interrupts, timing or hardware-accuracy claims | Separate milestone; no hardware evidence |
| New graphics or audio behavior, anything new in the AppKit app | CPU-only slice |
| Shipping or committing the compiler, C library or C++ support | Test-only tool; dependency policy |
| Third-party test programs, including J-core tests | Not admitted; licence lineage unresolved |
| Retail or firmware boot, protected content, owner hardware | Explicit owner stops in AUTONOMY.md |
| License, publication, hosted CI, release | Owner-gated |

## Traceability

| Requirement | Phase | Status |
|-------------|-------|--------|
| VER-01 | Phase 19 | Complete |
| VER-02 | Phase 19 | Complete |
| VER-03 | Phase 19 | Complete |
| VER-04 | Phase 19 | Complete |
| VER-05 | Phase 19 | Complete |
| VER-06 | Phase 19 | Complete |
| VER-07 | Phase 19 | Complete |
| VER-08 | Phase 19 | Complete |
| CPU-01 | Phase 20 | Complete |
| CPU-02 | Phase 20 | Complete |
| ORC-01 | Phase 20 | Complete |
| ORC-02 | Phase 20 | Complete |
| ORC-03 | Phase 22 | Complete |
| ORC-04 | Phase 22 | Complete |
| ISA-01 | Phase 21 | Complete |
| ISA-02 | Phase 21 | Complete |
| ISA-03 | Phase 21 | Complete |
| ISA-04 | Phase 21 | Complete |
| ISA-05 | Phase 21 | Complete |
| ISA-06 | Phase 22 | Complete |
| EXC-01 | Phase 22 | Complete |
| EXC-02 | Phase 22 | Complete |
| EXC-03 | Phase 22 | Complete |
| EXC-04 | Phase 22 | Complete |
| RUN-01 | Phase 23 | Complete |
| RUN-02 | Phase 23 | Complete |
| PRF-01 | Phase 23 | Complete |
| PRF-02 | Phase 23 | Complete |
| QUAL-01 | Phase 23 | Complete |
| QUAL-02 | Phase 23 | Complete |

**Coverage:**
- v1.4 requirements: 30 total
- Mapped to phases: 30
- Unmapped: 0

---
*Requirements defined: 2026-12-01; traceability added with the v1.4 roadmap 2026-12-01*
