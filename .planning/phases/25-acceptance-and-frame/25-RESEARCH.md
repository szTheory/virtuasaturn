# Phase 25: Acceptance and frame — Research

**Researched:** 2026-12-09
**Domain:** Profile-6 SH-2 interrupt acceptance, vector/level selection, stacked frame, inhibit/slot rules, RTE resume and IST-clear accounting
**Confidence:** HIGH for repo integration and source facts already re-read; MEDIUM-HIGH for the production-wrapper shape and the test rows; LOW/U for the IST-clear-on-acceptance rule, which remains model policy

**Labels:** `[S]` source fact (manual section/page); `[O]` repo observation (`file:line`, with discrete values quoted verbatim); `[I]` inference/recommendation; `[U]` unknown. Every in-repo value quoted below was read this session. No build, test, app or hardware was run; no source file was edited.

<user_constraints>

## User Constraints (from CONTEXT.md)

### Locked Decisions

#### Acceptance point and source selection
- Acceptance is checked once per tick, after `vs_scu_tick` and before the CPU step; an eligible pending source consumes the tick and the CPU step is skipped that tick. — **Reversibility:** reversible — one tick-loop branch.
- Select the highest-level pending unmasked source; the SCU table gives VBlank-IN 15, VBlank-OUT 14, HBlank-IN 13, Timer 0 12, so the highest level wins and the fixed tie order is VBlank-IN, VBlank-OUT, HBlank-IN, Timer 0. — **Reversibility:** reversible — one selection function.
- Use the existing `vs_sh2_enter_interrupt` entry primitive and add a production wrapper that selects, enters, and calls `vs_scu_accept` only on success; the existing test seam stays. — **Reversibility:** reversible — additive internal function.
- Master CPU only; a waiting (SLEEP) CPU does not accept in this phase; terminal-waiting behavior stays until Phase 26. — **Reversibility:** reversible — one predicate.

#### Frame and vector
- Reuse `vs_core_exception_frame`: preflight SR write, PC write and vector read; commit SR then PC; `SP -= 8`; PC at SP, SR at SP+4; handler = `VBR + 4n`; entry is not delayed. — **Reversibility:** reversible — existing primitive.
- The accepted level is written to SR I3-I0 through the existing writable mask; the rest of SR is preserved. — **Reversibility:** reversible — existing SR update.
- The vector number comes from the source table; VBR is the profile-6 CPU register. RTE already reads PC then SR and latches a delay slot; no RTE change. — **Reversibility:** reversible — existing RTE.

#### Inhibit and slot rules
- Acceptance is suppressed while `interrupt_inhibit_next` is set: the delay slot of a delayed branch and the instruction after LDC/LDC.L/STC/STC.L/LDS/LDS.L/STS/STS.L. — **Reversibility:** reversible — existing flag.
- Not-taken BT/S and BF/S have no delay slot in this model but still inhibit the following instruction; the existing `sh2_latch_delayed_branch` behavior is kept. — **Reversibility:** reversible — existing model policy.
- Acceptance is checked before the CPU step, so the previous instruction's inhibit flag is visible; the next eligible instruction accepts. — **Reversibility:** reversible — one ordering.

#### Accounting, IST clear and work query
- Acceptance costs one tick and zero instructions: the entry tick increments `diagnostic_ticks` but not `instructions`/`consumed_instructions`. — **Reversibility:** reversible — one accounting branch.
- On success, `vs_scu_accept` clears exactly the taken IST bit and increments `accepted[source]`; a simultaneously pending source remains pending. — **Reversibility:** reversible — existing internal function.
- `vs_instance_interrupt_work_get` now reports `accepted[]`; `sleep_ticks` stays zero until Phase 26. No metadata change: `interrupts_available=1`, `hardware_timing_qualified=0`, name unchanged. — **Reversibility:** reversible — query population.

#### Verification
- Extend `tests/scu_raster_contract.c` with acceptance cases: level/mask matrix, frame words, vector/handler, RTE resume, inhibit/slot cases, not-taken BT/S/BF/S, one-tick/zero-instruction accounting, IST clear-one and simultaneous pending. — **Reversibility:** reversible — test extension.
- Add negative controls for wrong vector, inverted mask, accept in slot, missing inhibit and clear-all-IST-bits. — **Reversibility:** reversible — test mutations.
- Keep the full-frame drive and profiles 1-5 preservation; no new fixture builder, compiler run, dependency or bound raise. — **Reversibility:** reversible — existing gate.

#### Decided autonomously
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

### Deferred Ideas (OUT OF SCOPE)
- SLEEP wake predicate, `terminal_waiting`, accounting and partition invariance — Phase 26.
- Original and compiled-C guests, installed qualification, throughput parity and W4 binding — Phase 27.
- Hardware acceptance timing, latency and interrupt priority beyond the chosen order remain unobservable.

</user_constraints>

<phase_requirements>

## Phase Requirements

| ID | Description (from `REQUIREMENTS.md`) | Research support |
|----|--------------------------------------|------------------|
| INT-01 | An interrupt is accepted only if its level exceeds SR I3-I0; the frame pushes SR then PC (PC at SP, SR at SP+4, SP -= 8), sets I3-I0 to the accepted level, and jumps to `VBR + 4n` without a delay slot; RTE resumes the exact saved PC. | Production wrapper in the tick loop; reuse `vs_sh2_enter_interrupt` / `vs_core_exception_frame`; literal frame/vector rows and RTE-resume rows. |
| INT-02 | No interrupt is accepted in the delay slot of a delayed branch, nor immediately after LDC/LDC.L/STC/STC.L/LDS/LDS.L/STS/STS.L; a not-taken BT/S or BF/S has no delay slot in this model but still inhibits the following instruction; the next eligible instruction accepts. | The existing `interrupt_inhibit_next` flag and `vs_core_interrupt_request_eligible` already implement this; add production-path rows that show suppression on the slot/post-form tick and acceptance on the next tick. |
| INT-04 | Acceptance costs one tick and zero instructions, wake adds zero ticks, and clearing the accepted IST bit prevents handler re-entry on RTE. | Skip the CPU step on an accepted tick; `vs_scu_accept` clears one bit and counts it; rows assert `consumed_ticks`/`consumed_instructions`, `accepted[]`, and no re-entry after RTE. |

</phase_requirements>

## Summary

Phase 25 is the **delivery** half of the interrupt milestone. Phase 24 already has a synthetic raster, four SCU sources, an IMS/IST window, Timer 0 and `vs_scu_accept`; the v1.4 CPU already has the entry primitive (`vs_sh2_enter_interrupt`), the shared exception frame (`vs_core_exception_frame`), the eligibility gate, the inhibit flag and RTE. Phase 25 connects them: once per tick, after `vs_scu_tick` and before the CPU step, select the highest-level pending **unmasked** source whose level exceeds SR I3-I0, call `vs_sh2_enter_interrupt`, and on success call `vs_scu_accept` and skip the CPU step. The entry consumes one tick and zero instructions. `vs_sh2_enter_interrupt`, `terminal_waiting` and RTE stay unchanged; the existing test-injected seam remains for the Phase 24 and Phase 22 contracts.

The only non-obvious rule is the one the milestone already labels policy: the SCU clears the taken IST bit when the CPU accepts the interrupt. No primary source states it; the v1.5 source recheck records it as model policy. The model still needs it, or a handler re-enters forever on RTE. Phase 25 must keep it visible and falsifiable through a clear-one-bit test and a simultaneous-pending test.

The mechanical risk is small but concentrated: the tick-loop insertion must not double-count the accepted tick, must not clear IST on a failed entry, must not run the CPU step after an entry fault, and must not change profiles 1-5. The test vehicle is the existing white-box `tests/scu_raster_contract.c`; no new CTest, fixture builder, compiler run, dependency or bound is needed, and the headless count stays 44.

**Primary recommendation:** add `vs_scu_select_source` to `src/scu.c`, add a static `deliver_profile6_interrupt` helper in `src/core.c` that calls `vs_sh2_enter_interrupt` and then `vs_scu_accept` only on `VS_SH2_INTERRUPT_ENTERED`, call it after `vs_scu_tick` and before the CPU step, skip the CPU step on success or entry fault, and extend `tests/scu_raster_contract.c` with the frame/vector, inhibit/slot, accounting and IST-clear rows.

## Architectural Responsibility Map

| Capability | Primary Tier | Secondary Tier | Rationale |
|------------|-------------|----------------|-----------|
| Pending-source selection | SCU device (`src/scu.c`) | Tick loop (`src/core.c`) | The device owns IST/IMS and the source table; the loop asks once per tick. |
| Acceptance decision | Core tick loop (`src/core.c`) | CPU seam (`src/sh2.c`) | The loop owns ordering and accounting; the CPU owns eligibility and the frame. |
| Frame and vector entry | CPU seam (`src/sh2.c`) | Core bus (`src/core.c`) | `vs_sh2_enter_interrupt` + `vs_core_exception_frame`; no new frame code. |
| Inhibit/slot state | CPU (`src/sh2.c`) | — | `interrupt_inhibit_next` is CPU state set at the end of each step. |
| Tick/instruction accounting | Core tick loop (`src/core.c`) | — | `diagnostic_ticks` and `instructions` live in the instance. |
| IST clear and accepted count | SCU device (`src/scu.c`) | Tick loop | `vs_scu_accept` is called by the loop only on a successful entry. |
| Observability | Public query (`src/core.c`) | — | `vs_instance_interrupt_work_get` already reports `accepted[]`. |
| Verification | `tests/scu_raster_contract.c` | `tests/sh2_noncontrol_contract.c` | Extend the white-box contract; the existing seam/gate rows already prove the CPU rules. |

## Standard Stack

### Core
| Library | Version | Purpose | Why Standard |
|---------|---------|---------|--------------|
| C17 (project compiler) | AppleClang 21.0.0.21000101 (documented) | Core and tests | Existing project language; libc only. `[O] docs/qualification.md:70-79` (not re-probed). |
| CMake / CTest | 4.4.3 (documented) | Build and test registration | Existing gate. `[O] docs/qualification.md:70-79`. |
| Python 3 | 3.14.4 (documented) | `scripts/check.py`, qualification contract | Host orchestration only. `[O] docs/qualification.md:70-79`. |

### Supporting
| Library | Version | Purpose | When to Use |
|---------|---------|---------|-------------|
| Existing `src/core.c` bus/fault helpers | current | `data_pointer`, `prepare_passive_guest_write`, `commit_passive_guest_write`, `set_data_fault` | Reuse for the frame; do not duplicate. |
| Existing `src/sh2.c` entry seam | current | `vs_sh2_enter_interrupt`, `sh2_enter_exception`, `sh2_latch_delayed_branch` | Reuse; do not rebuild the frame or inhibit logic. |
| Existing `src/scu.c` device | current | `vs_scu_tick`, `vs_scu_accept`, IST/IMS state | Add the selection helper beside them. |

### Alternatives Considered
| Instead of | Could Use | Tradeoff |
|------------|-----------|----------|
| Production wrapper calling `vs_sh2_enter_interrupt` | A new wake-capable entry primitive | That is Phase 26 work; Phase 25 must not add wake. |
| Selection in `src/scu.c` | Selection inline in the tick loop | Inline keeps one file but mixes device and loop policy; the context's "one selection function" favors the device module. |
| Extending `scu_raster_contract.c` | A new CTest | A new CTest raises the headless count above 44 and needs gate-literal edits; the context forbids it. |

**Installation:** none. No external package is added.

## Package Legitimacy Audit

Not applicable: this phase installs no external package and adds no dependency. It edits existing C translation units and one existing C contract.

## Architecture Patterns

### System Architecture Diagram

```
tick loop (src/core.c:1783..1842), one consumed tick
  |
  +--> input / SMPC completion (existing)
  |
  +--> vs_scu_tick(scu, diagnostic_ticks, DISP)        [src/core.c:1806-1811]
  |      +--> commit staged IMS (ist &= ims)
  |      +--> VBlank-OUT / VBlank-IN / HBlank-IN / Timer 0
  |      +--> IST bits + raised[] + last_line + TVSTAT
  |
  +--> deliver_profile6_interrupt(instance)            [NEW, after 1811]
  |      |
  |      +--> vs_scu_select_source(scu, SR.I3-I0, &i)  [NEW, src/scu.c]
  |      |      highest pending unmasked source with level > SR
  |      |
  |      +--> vs_sh2_enter_interrupt(instance, cpus[0],
  |      |                            15 - i, 0x40 + i) [existing, src/sh2.c:439]
  |      |      +--> vs_core_interrupt_request_eligible [existing, src/core.c:1716]
  |      |      |      profile 6, master, loaded, no fault, no inhibit, level > SR
  |      |      +--> sh2_enter_exception                 [existing, src/sh2.c:416]
  |      |             +--> vs_core_exception_frame      [existing, src/core.c:1635]
  |      |                    preflight SR, PC, vector; commit SR then PC
  |      |
  |      +--> ENTERED?  vs_scu_accept(scu, i)            [existing, src/scu.c:143]
  |      +--> FAULT?    no accept; fault stops the loop
  |
  +--> if not accepted and no fault: CPU step           [src/core.c:1812-1823]
  |      one instruction, ++instructions/consumed_instructions
  |
  +--> ++diagnostic_ticks, ++consumed_ticks              [src/core.c:1826-1829]
  +--> fault stop / terminal_waiting stop               [src/core.c:1834-1841]
```

### Recommended Project Structure

```
src/
├── core.c      # tick-loop wrapper, accounting, public query (existing)
├── scu.c       # + vs_scu_select_source; existing tick/accept/window
├── scu.h       # + selection declaration; source table constants
├── sh2.c       # unchanged: entry primitive, frame call, RTE, inhibit
└── sh2.h       # unchanged: vs_cpu, SR masks, result enum
tests/
├── scu_raster_contract.c      # EXTEND: acceptance/frame/inhibit/accounting rows
└── sh2_noncontrol_contract.c  # unchanged: existing seam/gate rows still pass
docs/
├── api-contract.md            # update production-delivery claims; add acceptance subsection
└── qualification.md           # Phase 25 delta; move acceptance out of "Unobserved"
```

### Pattern 1: Once-per-tick device step, then a loop-owned delivery decision
**What:** `vs_scu_tick` is already called once per consumed tick before the CPU step. Add the delivery decision immediately after it, in the same tick.
**When to use:** profile 6 only.
**Example:** see "Code Examples" below.

### Pattern 2: Select in the device, decide in the loop
**What:** `vs_scu_select_source` is a pure read of `ist`/`ims` and the SR level; it returns the source index. The loop owns the call to the CPU entry and the accept.
**When to use:** every profile-6 tick.
**Why:** keeps the SCU table and mask semantics in `scu.c`, and keeps the ordering/accounting in `core.c`.

### Pattern 3: Existing seam, additive wrapper
**What:** Do not change `vs_sh2_enter_interrupt` or `vs_core_interrupt_request_eligible`; call them. The Phase 22/24 contracts keep proving them directly.
**When to use:** always in this phase.

### Anti-Patterns to Avoid
- **Clearing IST before a successful entry:** a failed entry would lose the event; call `vs_scu_accept` only on `VS_SH2_INTERRUPT_ENTERED`.
- **Accepting a masked source:** `ims` bit = 1 means masked; selection must use `(ist & ~ims) & 0x0F`.
- **Accepting in the slot:** the check runs before the CPU step, so `interrupt_inhibit_next` from the previous step must be honored by the eligibility gate.
- **Running the CPU step after an entry fault:** the entry already recorded a terminal fault; skip the step and let the post-tick fault check stop the loop.
- **Double-counting the accepted tick:** do not increment `instructions`/`consumed_instructions` on an accepted tick.
- **Changing `terminal_waiting` or adding wake:** that is Phase 26.
- **Adding a new CTest or fixture builder:** keep the headless count at 44.

## Don't Hand-Roll

| Problem | Don't Build | Use Instead | Why |
|---------|-------------|-------------|-----|
| Stacked frame and vector fetch | A new frame writer | `vs_core_exception_frame` (`src/core.c:1635-1700`) | Preflights SR, PC and vector; commits atomically; already tested. |
| Interrupt entry / SR update | A new entry routine | `vs_sh2_enter_interrupt` (`src/sh2.c:439-458`) | Level gate, waiting refusal, SR I update and inhibit clear already exist. |
| Level/mask eligibility | A new predicate | `vs_core_interrupt_request_eligible` (`src/core.c:1716-1730`) | Profile, master, load, fault, level and inhibit checks already exist. |
| IST clear and accepted count | A new clear path | `vs_scu_accept` (`src/scu.c:143-148`) | Clears exactly one bit and increments one counter. |
| Inhibit/slot detection | A new form list | `sh2_is_interrupt_inhibit_form` + `sh2_latch_delayed_branch` (`src/sh2.c:366-408,1277-1278`) | The 24 special forms and all delayed branches already set the flag. |
| RTE resume | A new return path | The existing RTE case (`src/sh2.c:1030-1047`) | Reads PC then SR, restores SP and latches the restored PC as the delay target. |
| Test program encoding | A new fixture builder/compiler | Hand-encoded 16-bit words in `tests/scu_raster_contract.c` | No new builder, compiler run or dependency; follows `p6_put`/`p6_guest`. |

**Key insight:** the hard parts are the ordering, the mask filter and the accounting, not the frame. Reuse every existing primitive and spend the effort on the literal expected values and the failure atomicity.

## Runtime State Inventory

Not a rename/refactor/migration phase. Omitted.

## Common Pitfalls

### Pitfall 1: Accepting before the CPU step but still dispatching the CPU
**What goes wrong:** the accepted tick increments `instructions` and executes the interrupted instruction, so the saved PC and the accounting are wrong.
**Why it happens:** the acceptance check is added but the existing CPU-step loop still runs.
**How to avoid:** a local `accepted_tick` flag guards the CPU-step loop; on success it is 1 and the loop is skipped.
**Warning signs:** `consumed_instructions` is 1 on an entry tick; the saved PC is the instruction after the intended one.

### Pitfall 2: Clearing IST on a failed entry
**What goes wrong:** an entry fault (bad SP, unmapped VBR) clears the event and the guest loses it.
**Why it happens:** `vs_scu_accept` is called before checking the entry result.
**How to avoid:** call `vs_scu_accept` only when `vs_sh2_enter_interrupt` returns `VS_SH2_INTERRUPT_ENTERED`.
**Warning signs:** a faulted entry leaves `accepted[]` incremented or `ist` cleared.

### Pitfall 3: Running the CPU step after an entry fault
**What goes wrong:** the faulted instance executes an instruction, mutating state after a terminal fault.
**Why it happens:** the fault check is only inside the CPU-step loop, and the loop is skipped on the accepted path.
**How to avoid:** skip the CPU step when `instance->fault.kind != VS_GUEST_FAULT_NONE`, and let the existing post-tick fault check stop the loop.
**Warning signs:** a fault result with a changed PC or `instructions` count.

### Pitfall 4: Inverted mask or wrong source table
**What goes wrong:** a masked source is accepted, or the handler vector is one source off.
**Why it happens:** IMS is 1 = masked (not enabled); source index i maps to level `15 - i` and vector `0x40 + i`.
**How to avoid:** filter with `(ist & ~ims) & 0x0F`; write distinct handler words at vectors `0x40`/`0x41` in the test and assert which one was taken.
**Warning signs:** acceptance while `ims` bit i is 1; handler at `VBR + 0x104` instead of `VBR + 0x100`.

### Pitfall 5: Accepting in the delay slot or immediately after a special-register form
**What goes wrong:** the entry happens one instruction early; the saved PC/SR and the post-slot state differ.
**Why it happens:** the wrapper bypasses `vs_core_interrupt_request_eligible` or the check runs after the CPU step.
**How to avoid:** rely on the existing gate; the check is before the CPU step and sees the previous step's `interrupt_inhibit_next`.
**Warning signs:** a frame pushed on the tick after `BRA`/`LDC`; `interrupt_inhibit_next` ignored.

### Pitfall 6: Clearing all IST bits on acceptance
**What goes wrong:** a simultaneously pending source is lost.
**Why it happens:** a hand-rolled clear (`ist = 0`) instead of `vs_scu_accept`.
**How to avoid:** `vs_scu_accept` clears only `1 << source_index`; test HBlank accepted while Timer 0 remains pending.
**Warning signs:** `ist` is 0 after accepting one of two pending sources.

### Pitfall 7: Expecting wake in Phase 25
**What goes wrong:** a sleeping CPU is expected to accept a source; the loop stops instead.
**Why it happens:** `terminal_waiting(instance, 0)` still treats sleep as terminal.
**How to avoid:** keep `terminal_waiting` unchanged; a waiting CPU does not accept until Phase 26.
**Warning signs:** a test that SLEEPs and then expects a handler without changing the predicate.

### Pitfall 8: Forgetting the RTE delay slot
**What goes wrong:** the test expects the resumed instruction on the tick immediately after RTE.
**Why it happens:** RTE latches a delay slot (`src/sh2.c:1044-1045`); the slot executes first.
**How to avoid:** assert `delay_pending == 1` and `delay_target == saved_pc` after RTE, then let the slot execute, then assert the resumed instruction.
**Warning signs:** the resumed marker is absent one tick after RTE but present two ticks later.

### Pitfall 9: Treating the default R15 as invalid
**What goes wrong:** the test assumes `0x06100000` is outside the 1 MiB WorkRAM and faults.
**Why it happens:** `VS_DIRECT_LOAD_RAM_CAPACITY` is `1048576` (`include/virtuasaturn/core.h:10`), so `0x06100000` is the one-past-end pointer; the frame writes at `SP-8`/`SP-4`, which are `0x060FFFF8`/`0x060FFFFC` and are valid.
**How to avoid:** use a valid stack such as `0x06003000` for clarity; test a bad SP separately (`0x06000004`, `0x06003002`, `0x00000000`).
**Warning signs:** an unexpected `DATA_RANGE` on the default stack.

### Pitfall 10: VBR into the SCU window
**What goes wrong:** the vector read faults even though the SCU window is guest-visible through `vs_core_read`.
**Why it happens:** `vs_core_exception_frame` reads the vector with `data_pointer` (`src/core.c:1684`), which does not admit the SCU window; the SCU special case lives in `vs_core_read` (`src/core.c:1577-1587`).
**How to avoid:** keep the vector table in WorkRAM; treat a VBR into MMIO as a typed entry fault with no partial commit.
**Warning signs:** `DATA_RANGE` at the vector address for a VBR in `0x25FE....`.

### Pitfall 11: Profile bleed
**What goes wrong:** profiles 1-5 change behavior.
**Why it happens:** the acceptance wrapper is not gated on `is_sh2_profile`.
**How to avoid:** gate the wrapper and the selection on profile 6; profiles 1-5 keep the existing CPU-step loop.
**Warning signs:** a profile 4/5 digest change in the full headless gate.

## Code Examples

### 1. Source selection (new, `src/scu.c`)

```c
/* [S] SCU ST-097 §2.2 Table 2.1 p.27: VBlank-IN 0x40/15, VBlank-OUT 0x41/14,
 * HBlank-IN 0x42/13, Timer 0 0x43/12. [I] Source index i therefore has
 * level 15 - i and vector 0x40 + i; scanning i = 0..3 returns the highest
 * level first, which is the fixed tie order. */
int vs_scu_select_source(const vs_scu *s, uint32_t sr_level, uint32_t *out_source_index)
{
    for (uint32_t i = 0U; i < 4U; ++i) {
        const uint32_t level = UINT32_C(15) - i;
        if ((s->ist & (UINT32_C(1) << i)) != 0U &&      /* pending */
            (s->ims & (UINT32_C(1) << i)) == 0U &&      /* 0 = enabled */
            level > sr_level) {                         /* level > SR I3-I0 */
            if (out_source_index != NULL) *out_source_index = i;
            return 1;
        }
    }
    return 0;
}
```

### 2. Production wrapper and tick-loop insertion (`src/core.c`)

```c
/* [I] Additive wrapper; the existing seam stays unchanged. */
static int deliver_profile6_interrupt(vs_instance *instance)
{
    uint32_t source_index = 0U;
    const uint32_t sr_level =
        (instance->cpus[0].sr & VS_SH2_SR_I) >> 4U;

    if (instance->cpus[0].waiting_for_interrupt != 0U) return 0; /* Phase 26 */
    if (!vs_scu_select_source(&instance->scu, sr_level, &source_index)) return 0;

    switch (vs_sh2_enter_interrupt(instance, &instance->cpus[0],
                                   UINT32_C(15) - source_index,
                                   UINT32_C(0x40) + source_index)) {
    case VS_SH2_INTERRUPT_ENTERED:
        vs_scu_accept(&instance->scu, source_index);
        return 1;
    case VS_SH2_INTERRUPT_FAULT:
        return 0;   /* fault recorded; do not clear IST; do not step the CPU */
    default:
        return 0;   /* refused (e.g. inhibit); run the CPU step normally */
    }
}

/* In vs_instance_advance, after the vs_scu_tick block at core.c:1806-1811: */
int accepted_tick = 0;
if (is_sh2_profile(instance->profile_id)) {
    /* ... existing vs_scu_tick + TVSTAT write ... */
    accepted_tick = deliver_profile6_interrupt(instance);
}
if (!accepted_tick && instance->fault.kind == VS_GUEST_FAULT_NONE) {
    /* ... existing CPU-step loop at core.c:1812-1823 ... */
}
```

### 3. Frame and vector (existing, no change)

```c
/* [O] src/core.c:1641-1642,1696-1698 */
const uint32_t sr_address = stack_pointer - UINT32_C(4);
const uint32_t pc_address = stack_pointer - UINT32_C(8);
/* ... preflight SR, PC and vector ... */
commit_passive_guest_write(&sr_write, saved_sr);
commit_passive_guest_write(&pc_write, saved_pc);
*out_handler = handler;

/* [O] src/sh2.c:431-435,454-456 */
cpu->registers[15] -= UINT32_C(8);
cpu->pc = handler;
cpu->delay_pending = UINT32_C(0);
cpu->delay_target = UINT32_C(0);
cpu->interrupt_inhibit_next = UINT32_C(0);
cpu->sr = (cpu->sr & VS_SH2_SR_WRITABLE & ~VS_SH2_SR_I) |
          ((source_level << 4U) & VS_SH2_SR_I);
```

### 4. IST clear (existing, call only on success)

```c
/* [O] src/scu.c:143-148 */
void vs_scu_accept(vs_scu *s, uint32_t source_index)
{
    if (s == NULL || source_index >= 4U) return;
    s->ist &= ~(UINT32_C(1) << source_index);
    ++s->accepted[source_index];
}
```

### 5. Test program sketch (hand-encoded, `tests/scu_raster_contract.c`)

```
image base = 0x06004000, size 0x400 (NOP-filled)
  0x00: MOV #0x6d,R0        ; 0xE06D  (interrupted instruction, resumed after RTE)
  0x80: MOV #0x11,R0        ; 0xE011  (handler first instruction: proves no delay on entry)
  0x82: RTE                 ; 0x002B
  0x84: NOP                 ; 0x0009  (RTE delay slot)
  0x200: vector 0x40 -> 0x06004080
  0x204: vector 0x41 -> a distinct second handler (wrong-vector control)
stack R15 = 0x06003000
VBR = 0x06004100 (image base + 0x100)
SR = 0x00000032 (I=3, S=1) for the SR-preservation row; 0 for the level rows
IMS = 0xBFFE (VBlank-IN enabled) or 0xBFF0 (all four enabled)
IST = 1 << source (set directly, or raised by the real raster event)
```

## State of the Art

| Old Approach | Current Approach | When Changed | Impact |
|--------------|------------------|--------------|--------|
| Test-injected seam only; no production source | Production selection from pending IST, delivered once per tick | Phase 25 | Guest interrupts are actually delivered; wake stays Phase 26. |
| No acceptance accounting | One tick, zero instructions on an accepted tick | Phase 25 | `consumed_instructions` counts only CPU attempts. |
| IST clear only reachable from the seam | `vs_scu_accept` called on a successful production entry | Phase 25 | Handlers do not re-enter for the same event on RTE. |
| Docs say production delivery is unavailable | Docs say acceptance is modeled; wake remains unavailable | Phase 25 | The capability claim matches the code. |

**Deprecated/outdated:**
- "production delivery remains unavailable" in `docs/api-contract.md:870-873` and the Phase 24 qualification delta's "Unobserved" bullet: replace with "production acceptance is modeled; SLEEP wake remains Phase 26."
- "The seam remains test-injected" at `docs/qualification.md:1816-1817`: update to "the seam remains the direct test path; the tick loop now delivers pending sources."

## Assumptions Log

| # | Claim | Section | Risk if Wrong |
|---|-------|---------|---------------|
| A1 | Source index i maps to level `15 - i` and vector `0x40 + i`, so scanning i=0..3 is the highest-level/fixed-order selection. | Summary, Code Examples | Wrong handler or wrong priority; the wrong-vector/priority rows catch it. |
| A2 | Acceptance is checked on the same tick as the event, after `vs_scu_tick` and before the CPU step. | Summary, Pitfalls | Off-by-one tick in every expected value; the literal tick rows catch it. |
| A3 | `vs_sh2_enter_interrupt`, `vs_core_exception_frame` and RTE need no change. | Don't Hand-Roll | A hidden incompatibility would surface in the frame/RTE rows. |
| A4 | The five negative controls can live inside `scu_raster_contract.c` as sensitivity assertions, because a new CTest would break the 44 count. | Validation Architecture | If the owner wants a compiled mutant harness now, the count/literal policy changes; Phase 27 QUAL-02 owns it. |
| A5 | No existing test unmasks IMS, so production acceptance does not change existing behavior. | Common Pitfalls, Validation | A hidden IMS write would change an existing digest; the full gate catches it. |
| A6 | IST clear-on-acceptance is model policy, not hardware truth. | Summary, Sources | Presenting it as source-backed would overclaim; keep the [U] label. |

## Open Questions (RESOLVED)

1. **Selection helper placement.**
   - Resolution: the helper returns the source index; the tick loop maps `15 - i` / `0x40 + i`. `vs_scu_select_source` returns 1 and stores the index; `deliver_profile6_interrupt` maps it and calls `vs_sh2_enter_interrupt(..., 15 - i, 0x40 + i)`.

2. **Negative-control form.**
   - Resolution: in-contract sensitivity assertions now (wrong vector, level/mask, clear-all-IST-bits, no-IST-clear, accept-in-slot/missing-inhibit); the compiled source-mutation harness stays Phase 27 QUAL-02.

3. **Real-event vs direct-IST setup for inhibit rows.**
   - Resolution: direct-IST setup is used for BOTH the level/mask matrix and the inhibit (slot/post-form/not-taken) rows. The inhibit rows establish `interrupt_inhibit_next = 1` before the first advance rather than driving the real H-Blank event; the real-event walk (set `diagnostic_ticks = 767`, let HBlank fire at 768) was the original suggestion for the slot/post-form rows but was set aside for white-box determinism.

4. **Docs scope.**
   - Resolution: update both `docs/api-contract.md` and `docs/qualification.md` in the phase (Plan 25-03 Task 2), adding the Phase 25 acceptance subsection/delta and moving production acceptance out of the Phase 24 "Unobserved" list.

## Environment Availability

No new external dependency. The phase uses the existing C17/CMake/CTest/Python toolchain and the existing headless build tree. No SH-2 compiler run and no fixture builder are needed.

| Dependency | Required By | Available | Version | Fallback |
|------------|------------|-----------|---------|----------|
| C17 compiler | Core and tests | ✓ (documented) | AppleClang 21.0.0.21000101 | Existing toolchain. |
| CMake / CTest | Build and test registration | ✓ (documented) | 4.4.3 | — |
| Python 3 | `scripts/check.py`, qualification contract | ✓ (documented) | 3.14.4 | — |
| POSIX shell | `scripts/check.sh` | ✓ (Darwin) | — | — |
| SH-2 GNU toolchain | Not required (no new fixture) | — | — | Existing kernels builder unchanged. |

**Missing dependencies with no fallback:** none.

## Validation Architecture

> `workflow.nyquist_validation` is `true` in `.planning/config.json`; this section is required.

### Test Framework
| Property | Value |
|----------|-------|
| Framework | CTest 4.4.3 + CMake; C17 contracts; Python 3.14.4 check scripts |
| Config file | `CMakeLists.txt`; `scripts/check.py`; `tests/qualification_evidence_contract.py` |
| Quick run command | `ctest --test-dir build/headless -R '^(scu_raster_contract\|profile6_contract\|sh2_noncontrol_contract)$' --output-on-failure --no-tests=error` |
| Full suite command | `./scripts/check.sh --headless` |
| Focused sanitizer | `./scripts/check.sh --headless --sanitize` |

### Phase Requirements -> Test Map
| Req ID | Behavior | Test Type | Automated Command | File Exists? |
|--------|----------|-----------|-------------------|--------------|
| INT-01 | Level > SR; frame words; I=level; handler `VBR+4n`; no delay; RTE resumes saved PC | unit (C contract) | `ctest --test-dir build/headless -R '^scu_raster_contract$' --output-on-failure --no-tests=error` | ✅ `tests/scu_raster_contract.c` (extend) |
| INT-02 | No acceptance in a delayed-branch slot or after LDC/STC/LDS/STS; not-taken BT/S/BF/S inhibit; next eligible accepts | unit (C contract) | same | ✅ extend; existing seam/gate rows in `tests/sh2_noncontrol_contract.c` |
| INT-04 | One tick, zero instructions; IST clear-one prevents re-entry on RTE; simultaneous source survives | unit (C contract) | same | ✅ extend |
| Preservation | Profiles 1-5 digests unchanged; profile-6 exception words unchanged; installed capability unchanged | regression | `./scripts/check.sh --headless` | ✅ existing tests |

### Sampling Rate
- **Per task commit:** the targeted CTest command above.
- **Per wave merge:** `./scripts/check.sh --headless`.
- **Phase gate:** full headless suite green; focused headless sanitizer reported; profiles 1-5 digests byte-match; no bound raised; headless count still 44.

### Wave 0 Gaps
- [ ] `tests/scu_raster_contract.c` — add the acceptance/frame, inhibit/slot, accounting and IST-clear cases; register them from `main`.
- [ ] `docs/api-contract.md` — update `:26`, `:834`, `:870-873`, `:936-941`; add a "Profile 6 interrupt acceptance (Phase 25)" subsection.
- [ ] `docs/qualification.md` — add a Phase 25 delta; update the Phase 24 "Unobserved" bullet and the closing seam sentence; add a cost row.
- [ ] No CMake/check.py change: `scu_raster_contract` is already registered (`CMakeLists.txt:696-699`) and in `REQUIRED`/`HEADLESS` (`scripts/check.py:37,60`); `len(HEADLESS) == 44` stays (`tests/qualification_evidence_contract.py:853`).
- [ ] No framework install, no fixture builder, no compiler run.

### What Remains Unobservable Headlessly
- Whether Saturn hardware accepts at these levels/ticks, and the real latency/priority.
- Whether the SCU actually clears IST on acceptance (the central [U]); the model clears one bit by policy.
- Whether a still-set IST bit re-asserts immediately after RTE on hardware.
- The not-taken BT/S/BF/S hardware rule; the model protects the following instruction by policy.
- Native/AppKit behavior and canonical evidence.

## Security Domain

> `security_enforcement` is `true` and `security_asvs_level` is `1`; this section is required.

### Applicable ASVS Categories
| ASVS Category | Applies | Standard Control |
|---------------|---------|-----------------|
| V2 Authentication | no | No authentication surface. |
| V3 Session Management | no | No sessions. |
| V4 Access Control | no | No principals or roles. |
| V5 Input Validation | yes | Guest-controlled VBR/SP/vector are bounds-checked by `data_pointer`/`prepare_passive_guest_write`; the frame preflights all accesses before commit; the selection masks to the four modeled bits. |
| V6 Cryptography | no | No cryptography. |

### Known Threat Patterns for this Stack
| Pattern | STRIDE | Standard Mitigation |
|---------|--------|---------------------|
| Guest-controlled VBR/SP/vector address | Tampering | `data_pointer` and `prepare_passive_guest_write` bounds-check every access; no host pointer is formed from a guest address. |
| Vector-address 32-bit wrap | Tampering | A wrap only changes the guest address; the bus admission rejects unmapped addresses; no OOB. |
| Partial frame commit on a failed entry | Tampering | Preflight SR, PC and vector; commit SR then PC only after all pass; test the sentinel words. |
| IST not cleared → handler loop | DoS | `vs_scu_accept` clears exactly the taken bit; the tick budget bounds any guest loop. |
| Clearing all IST bits | Tampering | `vs_scu_accept` clears only `1 << source_index`; the simultaneous-source test asserts the other bit survives. |
| Profile bleed into 1-5 | Tampering | Gate every new path on `is_sh2_profile`; the full headless gate checks the digests. |
| Accepted-counter overflow | DoS | `uint64_t` counters; not reachable in the bounded tick budget. |
| Fault-address disclosure | Information Disclosure | The fault address is guest-supplied data, never dereferenced or printed as a host pointer. |

**Security audit step:** ASVS L1 review of the acceptance/vector/VBR path and the stacked-frame bounds; no open high finding expected. The review is a phase gate, not an automated test.

## Sources

### Primary (HIGH confidence)
- Sega SH7604 Hardware Manual (ADE-602-085C): §4.4.3 p.73 (level > SR I3-I0), §4.5.1 p.74 and Table 4.10 p.75-76 (inhibit list), Table 4.11 p.76 and Fig. 5.6 p.99 (SR-then-PC frame), Table 4.4 p.68 and §5.4.1 p.97 (vector `VBR+4n`, no-delay entry). Re-read in `.planning/research/v1.5-scope/SOURCE-RECHECK.md` (fact table 1-8).
- Sega SCU User's Manual ST-097-R5: §2.2 Table 2.1 p.27 (VBlank-IN `0x40`/15, VBlank-OUT `0x41`/14, HBlank-IN `0x42`/13, Timer 0 `0x43`/12). Re-read in `SOURCE-RECHECK.md` fact 13.
- `.planning/research/v1.5-scope/SOURCE-RECHECK.md` — the 2026-12-08 PDF re-read; the central IST-clear-on-acceptance rule remains `[U]`/model policy (fact 26 and "The central acceptance-clear question").
- `.planning/research/v1.5-scope/INTERRUPT-INTEGRATION.md` — the integration inventory and gap list.
- `.planning/research/v1.5-scope/VERIFICATION-DESIGN.md` — the oracle strategy and mutant list.

### Secondary (MEDIUM confidence)
- `.planning/research/v1.5-scope/SUMMARY.md`, `.planning/wiki/route-takeaways-2026-12-v1.5.md` — route and policy labels.
- `docs/api-contract.md:26,834,856-873,911-943` — the current public claims that must be updated.
- `docs/qualification.md:1717-1817` — the Phase 24 delta and "Unobserved" text.

### Repo (HIGH for presence)
- `src/sh2.h:22-42` (`vs_cpu`, `interrupt_inhibit_next`, `waiting_for_interrupt`, `VS_SH2_SR_I`, `VS_SH2_SR_WRITABLE`), `:61-65` (entry/eligibility declarations).
- `src/sh2.c:366-408` (inhibit form list and `sh2_latch_delayed_branch`), `:416-437` (`sh2_enter_exception`), `:439-458` (`vs_sh2_enter_interrupt`), `:984-1002` (BT/S, BF/S), `:1030-1047` (RTE), `:1260-1262` (SLEEP), `:1270-1278` (end-of-step inhibit update).
- `src/core.c:477-481` (profile-6 reset SR `0xF0`), `:678-693` (work query), `:1635-1700` (`vs_core_exception_frame`), `:1716-1730` (eligibility), `:1732-1749` (`terminal_waiting`), `:1751-1858` (`vs_instance_advance`), `:1804-1826` (raster tick, CPU step, tick increment), `:1834-1841` (fault/terminal stop).
- `src/scu.c:26-71` (`vs_scu_tick`), `:76-141` (window admission), `:143-148` (`vs_scu_accept`); `src/scu.h:30-34` (source bits), `:39-44` (`vs_scu` state).
- `tests/scu_raster_contract.c:437-502` (`scu_accept_case`), `:506-540` (`scu_ordering_case`), `:542-558` (`main`).
- `tests/sh2_noncontrol_contract.c:3052-3116` (entry/frame), `:3140-3218` (refusals), `:3220-3268` (transactional entry fault), `:3270-3327` (waiting), `:3371-3432` (branch inhibit), `:3460-3516` (special-form inhibit), `:3518-3571` (slot special form), `:3610-3652` (chained inhibit).
- `tests/fixtures/sh2-noncontrol/vectors.h:160-219` (literal interrupt branch and special-form fixtures).
- `CMakeLists.txt:696-699` (`scu_raster_contract` registration), `scripts/check.py:37,60` (`REQUIRED`/`HEADLESS`), `tests/qualification_evidence_contract.py:853` (`len(HEADLESS) == 44`).
- `include/virtuasaturn/core.h:10` (`VS_DIRECT_LOAD_RAM_CAPACITY 1048576`), `:190` (`interrupts_available`, `hardware_timing_qualified`), `:246` (`sleep_ticks`).
- `tests/installed/consumer.c:385` (`g.interrupts_available && !g.hardware_timing_qualified`), `tests/profile6_contract.c:49` (same metadata).

### Tertiary (LOW confidence)
- None used. No emulator source was used as an oracle; the false "Bulletin #7/IACK auto-clear" claim is explicitly excluded (`SOURCE-RECHECK.md` correction 4).

## Metadata

**Confidence breakdown:**
- Standard stack: HIGH — existing C17/CMake/CTest, no packages.
- Architecture: HIGH — the tick loop, entry primitive, frame, inhibit flag, RTE and tests were read this session.
- Source facts: HIGH — the SH7604/SCU facts were re-read from the PDFs in `SOURCE-RECHECK.md`; the IST clear-on-acceptance is `[U]`/model policy.
- Test design: MEDIUM-HIGH — the rows are inferred from the literal tables and the existing contracts; the exact opcode encodings were read from `src/sh2_decode.c`.
- Pitfalls: MEDIUM-HIGH — the ordering/accounting and mask rules are checked against the code; the negative-control form is a recommendation.

**Research date:** 2026-12-09
**Valid until:** 30 days for the stable manual facts; recheck the repo placement if `src/core.c`, `src/sh2.c`, `src/scu.c` or the 44-test gate changes before execution.
