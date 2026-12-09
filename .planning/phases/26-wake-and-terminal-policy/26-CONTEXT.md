# Phase 26: Wake and terminal policy - Context

**Gathered:** 2026-12-09
**Status:** Ready for planning

<domain>
## Phase Boundary

SLEEP becomes a defined terminal-or-waking wait: a guest that cannot see any future source above the mask sleeps terminally, one that can wakes at the next source with the correct saved PC, and the whole tick loop is partition-invariant across chunked schedules. No guests or installed qualification (Phase 27). Profile 6 only; profiles 1-5 unchanged.

</domain>

<decisions>
## Implementation Decisions

### Wake predicate
- Add `vs_scu_wakeable_level(const vs_scu *s, uint32_t sr_level)` in `src/scu.c`: the highest level of a source pending now **or able to occur later this frame above the mask**. With SR mask 15 it returns 0; with mask 0 it returns the highest level that can still occur this frame. — **Reversibility:** reversible — one selection function.
- The predicate accounts for the raster phase: VBlank-IN is possible before line 224, VBlank-OUT at the frame boundary, HBlank-IN before line tick 768, Timer 0 while TENB and T0C are still reachable. — **Reversibility:** reversible — one phase calculation.
- A source that is masked does not wake; a source whose level is at or below SR I3-I0 does not wake. — **Reversibility:** reversible — one predicate.

### Wake delivery
- Add an internal wake-capable delivery variant (or clear `waiting_for_interrupt` only on a successful entry) so a sleeping CPU can accept the next eligible source; keep `vs_sh2_enter_interrupt` and its waiting refusal unchanged for the existing seam/tests. — **Reversibility:** reversible — additive internal function.
- Wake adds zero ticks; the entry tick is the tick the source becomes eligible and costs one tick/zero instructions as in Phase 25. The saved PC is the instruction after SLEEP. — **Reversibility:** reversible — one accounting branch.
- The tick loop skips a waiting CPU until a source is eligible; on wake it delivers before the CPU step and does not dispatch the SLEEP-resumed instruction on that tick. — **Reversibility:** reversible — one tick-loop branch.

### Terminal policy and cross-profile
- `terminal_waiting` keeps its signature; profile 6 passes `vs_scu_wakeable_level`, profiles 1-5 keep 0. The function is shared, so the change is gated on `is_sh2_profile`. — **Reversibility:** reversible — one call-site argument.
- Mid-phase gate: before enabling any wake path, rerun profiles 1-5 digests and the existing profile-6 sleep tests; they must pass byte-identically. — **Reversibility:** reversible — gate step.
- A sleeping CPU with mask 15 is terminal; a sleeping CPU with mask 0 advances the raster and wakes at the next source. — **Reversibility:** reversible — predicate behavior.

### Accounting and query
- `sleep_ticks` counts ticks spent waiting and is reported by `vs_instance_interrupt_work_get`; `accepted[]` continues to count accepted sources. — **Reversibility:** reversible — query population.
- The `terminal_waiting` early return and the existing stop reason are unchanged; a wakeable sleep returns budget-exhausted when the budget ends before the next source. — **Reversibility:** reversible — existing stop reason.

### Partition invariance
- Extend `tests/scu_raster_contract.c` with a partition case: schedules 1/17/211/997/4096 with cuts at event ticks, branch/slot, post-LDC, entry, sleep and RTE produce identical CPU, RAM, IST, IMS, T0C, counter, count and stop state. — **Reversibility:** reversible — test extension.
- Keep the headless count at 44; no new fixture builder, compiler run, dependency or bound raise. — **Reversibility:** reversible — existing gate.

### Decided autonomously
- [Wake] Q: "Where is the predicate?" → Selected: "`vs_scu_wakeable_level` in `src/scu.c`; pending-now or able-later-this-frame above the mask." — one function.
- [Wake] Q: "How does a sleeping CPU accept?" → Selected: "An internal wake-capable delivery variant; the existing seam keeps its waiting refusal." — additive internal function.
- [Wake] Q: "What is the saved PC?" → Selected: "The instruction after SLEEP." — existing PC advance.
- [Terminal] Q: "Does `terminal_waiting` change signature?" → Selected: "No; profile 6 passes the wakeable level, profiles 1-5 keep 0." — one call-site argument.
- [Terminal] Q: "Mid-phase gate?" → Selected: "Profiles 1-5 digests and existing profile-6 sleep tests pass before wake is enabled." — gate step.
- [Accounting] Q: "What is counted?" → Selected: "`sleep_ticks` in the work query; wake adds zero ticks." — query population.
- [Partition] Q: "New test file?" → Selected: "No; extend `tests/scu_raster_contract.c` and keep the headless count at 44." — test extension.

### Claude's Discretion
None — every question was technical and reversible.

</decisions>

<code_context>
## Existing Code Insights

### Reusable Assets
- `vs_sh2_enter_interrupt`, `vs_core_interrupt_request_eligible`, `vs_core_exception_frame` and the Phase 25 `deliver_profile6_interrupt`.
- `vs_scu_select_source`, `vs_scu_accept`, `vs_scu_tick` and the raster phase.
- `terminal_waiting` in `src/core.c` and the SLEEP state in `src/sh2.c`.
- `tests/scu_raster_contract.c`: the Phase 24-25 contract to extend.

### Established Patterns
- Profile-6 gating through `is_sh2_profile`; literal tick/vector tables; headless C contracts; no bound raise.

### Integration Points
- `vs_instance_advance` tick loop; `terminal_waiting` call sites; `vs_instance_interrupt_work_get`; the SLEEP PC advance.

</code_context>

<specifics>
## Specific Ideas

- The wake predicate must distinguish "no source pending now" from "no source can occur above the mask"; mask 15 returns 0 and sleep is terminal.
- The saved PC after SLEEP is the instruction after the SLEEP instruction (SH7604 Table 4.11).
- Partition schedules: 1, 17, 211, 997, 4096 ticks with cuts at the event ticks and the sleep/RTE boundaries.

</specifics>

<deferred>
## Deferred Ideas

- Original and compiled-C guests, installed qualification, throughput parity and W4 binding — Phase 27.
- Hardware wake latency and hardware SLEEP behavior remain unobservable.

</deferred>
