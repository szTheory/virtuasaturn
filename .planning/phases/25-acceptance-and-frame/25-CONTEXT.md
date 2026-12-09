# Phase 25: Acceptance and frame - Context

**Gathered:** 2026-12-09
**Status:** Ready for planning

<domain>
## Phase Boundary

A guest interrupt is accepted under the SH-2 rules (level vs SR, vector/level, inhibit and slot), entered through a stacked, non-delayed frame, resumes cleanly through RTE, and is accounted one tick with the accepted IST bit cleared so handler re-entry is prevented on RTE. No SLEEP wake (Phase 26), no guests or installed qualification (Phase 27). Profile 6 only; profiles 1-5 unchanged.

</domain>

<decisions>
## Implementation Decisions

### Acceptance point and source selection
- Acceptance is checked once per tick, after `vs_scu_tick` and before the CPU step; an eligible pending source consumes the tick and the CPU step is skipped that tick. — **Reversibility:** reversible — one tick-loop branch.
- Select the highest-level pending unmasked source; the SCU table gives VBlank-IN 15, VBlank-OUT 14, HBlank-IN 13, Timer 0 12, so the highest level wins and the fixed tie order is VBlank-IN, VBlank-OUT, HBlank-IN, Timer 0. — **Reversibility:** reversible — one selection function.
- Use the existing `vs_sh2_enter_interrupt` entry primitive and add a production wrapper that selects, enters, and calls `vs_scu_accept` only on success; the existing test seam stays. — **Reversibility:** reversible — additive internal function.
- Master CPU only; a waiting (SLEEP) CPU does not accept in this phase; terminal-waiting behavior stays until Phase 26. — **Reversibility:** reversible — one predicate.

### Frame and vector
- Reuse `vs_core_exception_frame`: preflight SR write, PC write and vector read; commit SR then PC; `SP -= 8`; PC at SP, SR at SP+4; handler = `VBR + 4n`; entry is not delayed. — **Reversibility:** reversible — existing primitive.
- The accepted level is written to SR I3-I0 through the existing writable mask; the rest of SR is preserved. — **Reversibility:** reversible — existing SR update.
- The vector number comes from the source table; VBR is the profile-6 CPU register. RTE already reads PC then SR and latches a delay slot; no RTE change. — **Reversibility:** reversible — existing RTE.

### Inhibit and slot rules
- Acceptance is suppressed while `interrupt_inhibit_next` is set: the delay slot of a delayed branch and the instruction after LDC/LDC.L/STC/STC.L/LDS/LDS.L/STS/STS.L. — **Reversibility:** reversible — existing flag.
- Not-taken BT/S and BF/S have no delay slot in this model but still inhibit the following instruction; the existing `sh2_latch_delayed_branch` behavior is kept. — **Reversibility:** reversible — existing model policy.
- Acceptance is checked before the CPU step, so the previous instruction's inhibit flag is visible; the next eligible instruction accepts. — **Reversibility:** reversible — one ordering.

### Accounting, IST clear and work query
- Acceptance costs one tick and zero instructions: the entry tick increments `diagnostic_ticks` but not `instructions`/`consumed_instructions`. — **Reversibility:** reversible — one accounting branch.
- On success, `vs_scu_accept` clears exactly the taken IST bit and increments `accepted[source]`; a simultaneously pending source remains pending. — **Reversibility:** reversible — existing internal function.
- `vs_instance_interrupt_work_get` now reports `accepted[]`; `sleep_ticks` stays zero until Phase 26. No metadata change: `interrupts_available=1`, `hardware_timing_qualified=0`, name unchanged. — **Reversibility:** reversible — query population.

### Verification
- Extend `tests/scu_raster_contract.c` with acceptance cases: level/mask matrix, frame words, vector/handler, RTE resume, inhibit/slot cases, not-taken BT/S/BF/S, one-tick/zero-instruction accounting, IST clear-one and simultaneous pending. — **Reversibility:** reversible — test extension.
- Add negative controls for wrong vector, inverted mask, accept in slot, missing inhibit and clear-all-IST-bits. — **Reversibility:** reversible — test mutations.
- Keep the full-frame drive and profiles 1-5 preservation; no new fixture builder, compiler run, dependency or bound raise. — **Reversibility:** reversible — existing gate.

### Decided autonomously
- [Acceptance] Q: "Where is acceptance checked?" → Selected: "Once per tick after vs_scu_tick and before the CPU step; an accepted source skips the CPU step that tick." — one tick-loop branch.
- [Acceptance] Q: "Which source wins?" → Selected: "Highest level; fixed tie order VBlank-IN, VBlank-OUT, HBlank-IN, Timer 0." — one selection function.
- [Acceptance] Q: "Which entry primitive?" → Selected: "Existing vs_sh2_enter_interrupt plus a production wrapper; the test seam stays." — additive internal function.
- [Acceptance] Q: "Does a waiting CPU accept?" → Selected: "No; SLEEP wake is Phase 26." — one predicate.
- [Frame] Q: "Is the frame rebuilt?" → Selected: "No; reuse vs_core_exception_frame and the existing SR update." — existing primitive.
- [Frame] Q: "Does RTE change?" → Selected: "No; RTE already reads PC then SR and latches a slot." — existing code.
- [Inhibit] Q: "Which instructions inhibit?" → Selected: "The existing interrupt_inhibit_next set: delayed-branch slots and the instruction after LDC/STC/LDS/STS." — existing flag.
- [Inhibit] Q: "Not-taken BT/S and BF/S?" → Selected: "No slot in this model, but still inhibit the following instruction." — existing model policy.
- [Accounting] Q: "What does acceptance cost?" → Selected: "One tick, zero instructions; the entry tick is not an instruction dispatch." — one accounting branch.
- [IST] Q: "What clears on acceptance?" → Selected: "Only the taken bit; a simultaneously pending source stays pending." — existing internal function.
- [Query] Q: "What does the work query report?" → Selected: "accepted[] now; sleep_ticks stays zero until Phase 26." — query population.
- [Verification] Q: "New test file?" → Selected: "No; extend tests/scu_raster_contract.c and keep the headless count at 44." — test extension.

### Claude's Discretion
None — every question was technical and reversible.

</decisions>

<code_context>
## Existing Code Insights

### Reusable Assets
- `vs_sh2_enter_interrupt` and `vs_core_interrupt_request_eligible` in `src/sh2.c`/`src/core.c`: the entry primitive, level>I gate, inhibit flag and exception frame.
- `vs_scu_accept` in `src/scu.c`: clears the taken bit and increments `accepted[]`.
- `vs_core_exception_frame`: preflight SR/PC/vector and atomic commit.
- `vs_sh2_step`'s delay/inhibit state and RTE implementation.
- `tests/scu_raster_contract.c`: the Phase 24 white-box contract to extend.

### Established Patterns
- Profile-6 gating through `is_sh2_profile`; typed faults with no partial commit; literal tick/vector tables; headless C contracts; no bound raise.

### Integration Points
- `vs_instance_advance` tick loop (acceptance before the CPU step); `vs_core_interrupt_request_eligible`; `vs_sh2_enter_interrupt`; `vs_scu_accept`; `vs_instance_interrupt_work_get`.

</code_context>

<specifics>
## Specific Ideas

- Source table: VBlank-IN `0x40`/15, VBlank-OUT `0x41`/14, HBlank-IN `0x42`/13, Timer 0 `0x43`/12.
- The frame pushes SR then PC (PC at SP, SR at SP+4, SP -= 8); entry is not delayed; handler = `VBR + 4n`.
- IST clear-on-acceptance remains model policy; the mutant set includes clear-all-IST-bits and accept-in-slot.

</specifics>

<deferred>
## Deferred Ideas

- SLEEP wake predicate, `terminal_waiting`, accounting and partition invariance — Phase 26.
- Original and compiled-C guests, installed qualification, throughput parity and W4 binding — Phase 27.
- Hardware acceptance timing, latency and interrupt priority beyond the chosen order remain unobservable.

</deferred>
