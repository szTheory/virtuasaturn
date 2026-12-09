# Phase 26: Wake and terminal policy — Research

**Researched:** 2026-12-09
**Domain:** Profile-6 SLEEP wake predicate, terminal-waiting policy, tick/instruction accounting and chunked-schedule invariance
**Confidence:** HIGH for repo integration and the existing source facts; MEDIUM-HIGH for the frame-scoped wake predicate and the `sleep_ticks` boundary rule, which are model policy and need the contract to pin them

**Provenance labels:** `[S]` source fact (manual section/page, or the 2026-12-08 PDF recheck in `.planning/research/v1.5-scope/SOURCE-RECHECK.md`); `[O]` repo observation (`file:line`, with discrete values quoted verbatim); `[I]` inference/recommendation; `[U]` unknown. Every in-repo value quoted below was read this session. No build, test, app or hardware was run, and no source file was edited. The primary manual PDFs were not re-downloaded this session; source facts come from the dated recheck, whose fact table and corrections are the authoritative record. External search providers are disabled in `.planning/config.json` (`brave_search`, `exa_search`, `tavily_search`, `firecrawl` all false), so no external fetch was used.

<user_constraints>

## User Constraints (from CONTEXT.md)

### Locked Decisions

#### Wake predicate
- Add `vs_scu_wakeable_level(const vs_scu *s, uint32_t sr_level)` in `src/scu.c`: the highest level of a source pending now **or able to occur later this frame above the mask**. With SR mask 15 it returns 0; with mask 0 it returns the highest level that can still occur this frame. — **Reversibility:** reversible — one selection function.
- The predicate accounts for the raster phase: VBlank-IN is possible before line 224, VBlank-OUT at the frame boundary, HBlank-IN before line tick 768, Timer 0 while TENB and T0C are still reachable. — **Reversibility:** reversible — one phase calculation.
- A source that is masked does not wake; a source whose level is at or below SR I3-I0 does not wake. — **Reversibility:** reversible — one predicate.

#### Wake delivery
- Add an internal wake-capable delivery variant (or clear `waiting_for_interrupt` only on a successful entry) so a sleeping CPU can accept the next eligible source; keep `vs_sh2_enter_interrupt` and its waiting refusal unchanged for the existing seam/tests. — **Reversibility:** reversible — additive internal function.
- Wake adds zero ticks; the entry tick is the tick the source becomes eligible and costs one tick/zero instructions as in Phase 25. The saved PC is the instruction after SLEEP. — **Reversibility:** reversible — one accounting branch.
- The tick loop skips a waiting CPU until a source is eligible; on wake it delivers before the CPU step and does not dispatch the SLEEP-resumed instruction on that tick. — **Reversibility:** reversible — one tick-loop branch.

#### Terminal policy and cross-profile
- `terminal_waiting` keeps its signature; profile 6 passes `vs_scu_wakeable_level`, profiles 1-5 keep 0. The function is shared, so the change is gated on `is_sh2_profile`. — **Reversibility:** reversible — one call-site argument.
- Mid-phase gate: before enabling any wake path, rerun profiles 1-5 digests and the existing profile-6 sleep tests; they must pass byte-identically. — **Reversibility:** reversible — gate step.
- A sleeping CPU with mask 15 is terminal; a sleeping CPU with mask 0 advances the raster and wakes at the next source. — **Reversibility:** reversible — predicate behavior.

#### Accounting and query
- `sleep_ticks` counts ticks spent waiting and is reported by `vs_instance_interrupt_work_get`; `accepted[]` continues to count accepted sources. — **Reversibility:** reversible — query population.
- The `terminal_waiting` early return and the existing stop reason are unchanged; a wakeable sleep returns budget-exhausted when the budget ends before the next source. — **Reversibility:** reversible — existing stop reason.

#### Partition invariance
- Extend `tests/scu_raster_contract.c` with a partition case: schedules 1/17/211/997/4096 with cuts at event ticks, branch/slot, post-LDC, entry, sleep and RTE produce identical CPU, RAM, IST, IMS, T0C, counter, count and stop state. — **Reversibility:** reversible — test extension.
- Keep the headless count at 44; no new fixture builder, compiler run, dependency or bound raise. — **Reversibility:** reversible — existing gate.

#### Decided autonomously
- [Wake] Q: "Where is the predicate?" → Selected: "`vs_scu_wakeable_level` in `src/scu.c`; pending-now or able-later-this-frame above the mask." — one function.
- [Wake] Q: "How does a sleeping CPU accept?" → Selected: "An internal wake-capable delivery variant; the existing seam keeps its waiting refusal." — additive internal function.
- [Wake] Q: "What is the saved PC?" → Selected: "The instruction after SLEEP." — existing PC advance.
- [Terminal] Q: "Does `terminal_waiting` change signature?" → Selected: "No; profile 6 passes the wakeable level, profiles 1-5 keep 0." — one call-site argument.
- [Terminal] Q: "Mid-phase gate?" → Selected: "Profiles 1-5 digests and existing profile-6 sleep tests pass before wake is enabled." — gate step.
- [Accounting] Q: "What is counted?" → Selected: "`sleep_ticks` in the work query; wake adds zero ticks." — query population.
- [Partition] Q: "New test file?" → Selected: "No; extend `tests/scu_raster_contract.c` and keep the headless count at 44." — test extension.

### Claude's Discretion

None — every question was technical and reversible.

### Deferred Ideas (OUT OF SCOPE)

- Original and compiled-C guests, installed qualification, throughput parity and W4 binding — Phase 27.
- Hardware wake latency and hardware SLEEP behavior remain unobservable.

</user_constraints>

## Project Constraints (from CLAUDE.md)

- Read the root `AGENTS.md` and `.planning/AUTONOMY.md` before phase work; project-owned GSD decisions and state are authoritative once created.
- Preserve the headless verification boundary: `./scripts/check.sh --headless` (with `--sanitize` for the focused sanitizer). No native/AppKit run, no `ctest` on an AppKit-ON tree, no `--native`, and no installed-validator launch. Native authority is not granted.
- Do not raise any time, size or tick-cap bound. The 4096-tick per-call cap, the three 200,000-tick caps, the 300 s headless deadline, the 58 s canonical deadline and the 10 s per-test CTest timeout all stay unchanged. The headless test-count literal is updated deliberately only when a test is added; this phase keeps it at 44.
- Dated research must be rechecked before it becomes a requirement or support claim. The 2026-12-08 `SOURCE-RECHECK.md` is that recheck; no fact below is presented as a fresh hardware observation.
- Keep source facts, project observations, inference, recommendations and unknowns separate; a passing test proves only what that check observes. All Phase 26 evidence is headless and non-canonical.

<phase_requirements>

## Phase Requirements

| ID | Description (from `REQUIREMENTS.md`) | Research support |
|----|--------------------------------------|------------------|
| INT-03 | The wake predicate returns the highest level of a source pending now or able to occur later this frame above the mask; with mask 15 it returns 0 and sleep is terminal; with mask 0 the raster advances and the CPU wakes at the next source; the saved PC is the instruction after SLEEP; a masked source does not wake. | `vs_scu_wakeable_level` in `src/scu.c` (phase/counter formula below); additive `vs_sh2_wake_interrupt`; `terminal_waiting` call-site argument; contract rows for mask 15, mask 0, masked source, Timer 0 unreachable, saved PC and `sleep_ticks`. |
| PART-01 | Schedules of 1, 17, 211, 997 and 4096 ticks with cuts at event ticks, branch/slot, post-LDC, entry, sleep and RTE produce identical CPU, RAM, IST, IMS, T0C, counter, count and stop state. | One `scu_partition_case` in `tests/scu_raster_contract.c`: hand-encoded sleep/wake guest, forced chunk boundaries at the known ticks, field/RAM comparison. No new CTest; count stays 44. |

</phase_requirements>

## Summary

Phase 26 closes the SLEEP half of the profile-6 interrupt model. Phase 25 already delivers pending sources through the tick loop, but `deliver_profile6_interrupt` returns immediately for a waiting CPU and `terminal_waiting(instance, 0)` treats every profile-6 sleep as terminal. Phase 26 adds one predicate (`vs_scu_wakeable_level`), one additive CPU entry variant (`vs_sh2_wake_interrupt`), two call-site arguments to the shared `terminal_waiting`, and `sleep_ticks` accounting. No new public struct, no new stop reason, no new test file, and no bound change.

The only genuinely new semantics is **frame-scoped wakeability**. The predicate answers "is there a source that is pending now, or can still occur before this frame closes, whose level is above SR I3-I0 and whose IMS bit is enabled?" It uses the phase of the last processed tick (`s->last_line`, `s->last_tick_in_line`) plus the Timer 0 counter/T0C state. VBlank-OUT is always considered reachable because the frame's closing boundary is the next VBlank-OUT; that inclusion is what makes mask 0 advance to the next source even when a sleep starts late in the frame. A guest that masks VBlank-OUT and sleeps after line 224 with only VBlank-IN enabled is terminal by policy — the next frame's VBlank-IN is outside "this frame" — and that consequence must be stated in the docs and avoided by the Phase 27 guest.

The mechanical risks are small but concentrated. `vs_sh2_enter_interrupt` is pinned by `tests/sh2_noncontrol_contract.c:3182-3184` ("waiting CPU cannot accept"), so it must not change; the wake path is a separate additive function that clears `waiting_for_interrupt` only on `VS_SH2_INTERRUPT_ENTERED`. The `terminal_waiting` call sites are shared by profiles 1-5, so the wakeable argument is gated on `is_sh2_profile`. The mid-phase gate runs profiles 1-5 digests and the existing profile-6 sleep tests after the predicate/terminal change and before the wake path is wired. The test vehicle stays the single white-box `tests/scu_raster_contract.c`, so the headless count stays 44.

**Primary recommendation:** implement `vs_scu_wakeable_level` as a pure read of `ims`/`ist`/`t0c`/`t1md`/`timer0_counter`/`last_line`/`last_tick_in_line`; add `vs_sh2_wake_interrupt` as a thin wrapper over a shared internal entry helper; pass the wakeable level to the two `terminal_waiting` calls; count `sleep_ticks` only on ticks where the CPU was already waiting and no entry was accepted; and pin the predicate, wake/saved-PC, terminal, accounting and partition cases in the existing contract.

## Architectural Responsibility Map

| Capability | Primary Tier | Secondary Tier | Rationale |
|------------|-------------|----------------|-----------|
| Wake predicate (`vs_scu_wakeable_level`) | SCU device (`src/scu.c`) | Tick loop (`src/core.c`) | The device owns IMS/IST/Timer state and the raster phase; the loop only asks. |
| Wake-capable entry (`vs_sh2_wake_interrupt`) | CPU seam (`src/sh2.c`) | — | The CPU owns the waiting flag, the eligibility gate and the stacked frame. |
| Terminal decision (`terminal_waiting`) | Core tick loop (`src/core.c`) | SCU predicate | The loop owns the stop policy; the predicate supplies the level. |
| `sleep_ticks` accounting | Core tick loop (`src/core.c`) | SCU state (`vs_scu.sleep_ticks`) | The loop knows whether the tick was spent waiting; the SCU owns the counter. |
| Observability | Public query (`src/core.c`) | — | `vs_instance_interrupt_work_get` already reports `sleep_ticks`. |
| Verification | `tests/scu_raster_contract.c` | CTest / `scripts/check.py` | One white-box contract; no new CTest or fixture builder. |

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
| Existing `src/core.c` tick loop and helpers | current | `vs_instance_advance`, `terminal_waiting`, `deliver_profile6_interrupt`, `vs_core_interrupt_request_eligible` | Reuse; do not duplicate. |
| Existing `src/sh2.c` entry seam | current | `vs_sh2_enter_interrupt`, `sh2_enter_exception`, `vs_core_exception_frame` | Add the wake variant beside them; do not rebuild the frame. |
| Existing `src/scu.c` device | current | `vs_scu_tick`, `vs_scu_select_source`, `vs_scu_accept`, IMS/IST/Timer state | Add the predicate beside them. |

### Alternatives Considered
| Instead of | Could Use | Tradeoff |
|------------|-----------|----------|
| Additive `vs_sh2_wake_interrupt` | Edit `vs_sh2_enter_interrupt` to allow a waiting CPU | Breaks the pinned Phase 24-25 "waiting CPU cannot accept" row; rejected by the locked decision. |
| Device-owned predicate | Inline phase math in `core.c` | Mixes device state into the loop and duplicates the T0C reachability rule; the locked decision puts it in `scu.c`. |
| Extend `scu_raster_contract.c` | A new CTest | Raises the headless count above 44 and needs gate-literal edits; the locked decision forbids it. |
| Analytic phase formula | Scan forward tick by tick | O(frame) per call, O(frame²) while sleeping; the analytic form is exact and bounded. |

**Installation:** none. No external package is added.

## Package Legitimacy Audit

Not applicable: this phase installs no external package and adds no dependency. It edits existing C translation units and one existing C contract. The package-legitimacy gate is not run.

## Architecture Patterns

### System Architecture Diagram

```
vs_instance_advance tick loop (src/core.c:1778-1891), one consumed tick
  |
  +--> input / SMPC completion (existing)
  |
  +--> vs_scu_tick(scu, diagnostic_ticks, DISP)          [src/core.c:1834-1838]
  |      +--> commit staged IMS (ist &= ims)
  |      +--> VBlank-OUT / VBlank-IN / HBlank-IN / Timer 0
  |      +--> IST bits, raised[], timer0_counter, last_line/last_tick_in_line
  |
  +--> wakeable = vs_scu_wakeable_level(scu, SR.I3-I0)   [NEW, src/scu.c]
  |      pending now OR able later this frame, unmasked, level > SR
  |
  +--> deliver_profile6_interrupt(instance)               [src/core.c:1756-1776]
  |      +--> vs_scu_select_source (pending only)         [src/scu.c:155-168]
  |      +--> waiting CPU? vs_sh2_wake_interrupt          [NEW, src/sh2.c]
  |      |                   else vs_sh2_enter_interrupt  [unchanged, src/sh2.c:439-458]
  |      +--> ENTERED? vs_scu_accept + clear waiting      [src/scu.c:143-148]
  |      +--> FAULT?   no accept; fault stops the loop
  |
  +--> if !accepted and no fault: CPU step                [src/core.c:1843-1856]
  |
  +--> ++diagnostic_ticks; if was_waiting && !accepted:
  |      ++scu.sleep_ticks                                [NEW accounting]
  |
  +--> terminal_waiting(instance, wakeable)               [src/core.c:1732-1749]
         profiles 1-5 pass 0; profile 6 passes wakeable
```

### Recommended Project Structure

```
src/
├── core.c      # tick-loop wakeable argument, wake wiring, sleep_ticks accounting
├── scu.c       # + vs_scu_wakeable_level
├── scu.h       # + predicate declaration
├── sh2.c       # + vs_sh2_wake_interrupt (existing entry primitive unchanged)
└── sh2.h       # + wake variant declaration
tests/
├── scu_raster_contract.c   # EXTEND: predicate, wake, terminal, accounting, partition
├── sh2_noncontrol_contract.c # unchanged: waiting refusal still pinned
└── profile6_contract.c     # unchanged: sleep tests stay terminal (reset SR 0xF0)
docs/
├── api-contract.md         # + Profile 6 SLEEP wake and terminal policy (Phase 26)
└── qualification.md        # + Phase 26 delta; narrow Unobserved
```

### Pattern 1: Pure device predicate, loop-owned decision
**What:** `vs_scu_wakeable_level` reads only SCU state and the phase of the last processed tick; the tick loop uses the returned level for the terminal decision. Delivery still uses `vs_scu_select_source` (pending only), so a future source never causes a spurious entry.
**When to use:** every profile-6 tick while a CPU is waiting.

### Pattern 2: Additive CPU entry variant over a shared helper
**What:** factor the body of `vs_sh2_enter_interrupt` into a static helper with an `allow_waiting` flag; the existing function calls it with 0, the new `vs_sh2_wake_interrupt` with 1 and clears `waiting_for_interrupt` only on `ENTERED`.
**When to use:** the wake path; never change the existing function's refusal.

### Pattern 3: Mid-phase preservation gate
**What:** land the predicate and the `terminal_waiting` call-site change first, run the full headless suite (profiles 1-5 digests and profile-6 sleep tests), then wire the wake path.
**When to use:** the plan boundary between the policy change and the delivery change.

### Anti-Patterns to Avoid
- **Editing `vs_sh2_enter_interrupt` to skip the waiting check:** breaks `tests/sh2_noncontrol_contract.c:3182-3184`.
- **Clearing `waiting_for_interrupt` before a successful entry:** a faulted or refused entry loses the sleep state; clear only on `ENTERED`.
- **Returning the highest source level without comparing to SR:** mask 15 would not be terminal.
- **Counting the SLEEP tick or the wake entry tick as `sleep_ticks`:** double-counts the tick categories; capture `was_waiting` before the step.
- **Using `diagnostic_ticks` instead of `last_line`/`last_tick_in_line`:** the end-of-tick check runs after the increment; the phase would be one tick ahead.
- **Adding a new CTest or fixture builder:** raises the count above 44 and needs gate-literal edits.

## Don't Hand-Roll

| Problem | Don't Build | Use Instead | Why |
|---------|-------------|-------------|-----|
| Wake eligibility | A new level/mask predicate | `vs_scu_wakeable_level` + `vs_scu_select_source` | The source table, IMS semantics and phase live in `scu.c`. |
| Stacked frame and vector | A new frame writer | `vs_core_exception_frame` (`src/core.c:1635-1700`) | Preflights SR, PC and vector; commits atomically. |
| Interrupt entry | A new entry routine | `vs_sh2_enter_interrupt` body via a shared helper | Level gate, SR update and inhibit clear already exist. |
| Waiting refusal for the seam | Change the existing function | Additive `vs_sh2_wake_interrupt` | The Phase 24-25 contract pins the refusal. |
| IST clear and accepted count | A new clear path | `vs_scu_accept` (`src/scu.c:143-148`) | Clears exactly one bit and counts it. |
| Terminal decision | A new stop reason | `terminal_waiting` with the wakeable argument | Keeps the existing early return and stop reason. |
| Guest program encoding | A new fixture builder/compiler | Hand-encoded words in the contract | No new builder, compiler run or dependency. |

**Key insight:** the hard part is the phase-scoped "can still occur" arithmetic and the tick-category accounting, not the frame. Reuse every existing primitive and spend the effort on the literal predicate table and the partition cut list.

## Focus Question Answers

### 1. Exact `vs_scu_wakeable_level` semantics

`[S]` The four source levels and vectors are VBlank-IN `0x40`/15, VBlank-OUT `0x41`/14, HBlank-IN `0x42`/13, Timer 0 `0x43`/12 (SCU ST-097 §2.2 Table 2.1 p.27; rechecked fact 13). `[O]` The model's source bits and levels are encoded as `VS_SCU_SOURCE_VBLANK_IN 0U` … `VS_SCU_SOURCE_TIMER0 3U` (`src/scu.h:31-34`) and `level = 15 - i` (`src/scu.c:158-162`). `[O]` The phase of the last processed tick is `s->last_line` and `s->last_tick_in_line`, written at the end of `vs_scu_tick` (`src/scu.c:67-68`). `[O]` The Timer 0 counter is `s->timer0_counter`, reset at phase 0 (`src/scu.c:42-45`) and incremented on each HBlank when `s->t1md & 1` (`src/scu.c:58-63`).

`[I]` Recommended predicate (return 0 = terminal; otherwise the highest level 12-15):

```c
/* [S] source table; [I] frame-scoped phase policy. */
uint32_t vs_scu_wakeable_level(const vs_scu *s, uint32_t sr_level)
{
    uint32_t p, hblanks_done, remaining;

    if (s == NULL) return 0U;
    p = s->last_line * VS_SCU_TICKS_PER_LINE + s->last_tick_in_line;
    if (p < VS_SCU_HBLANK_TICK) {
        hblanks_done = 0U;
    } else {
        hblanks_done = (p - VS_SCU_HBLANK_TICK) / VS_SCU_TICKS_PER_LINE + 1U;
        if (hblanks_done > VS_SCU_FRAME_LINES) hblanks_done = VS_SCU_FRAME_LINES;
    }
    remaining = VS_SCU_FRAME_LINES - hblanks_done; /* HBlanks strictly after p */

    for (uint32_t i = 0U; i < 4U; ++i) {
        const uint32_t level = UINT32_C(15) - i;
        int pending, later;

        if ((s->ims & (UINT32_C(1) << i)) != 0U) continue; /* 1 = masked */
        if (level <= sr_level) continue;                    /* not above SR */
        pending = (s->ist & (UINT32_C(1) << i)) != 0U;
        switch (i) {
        case VS_SCU_SOURCE_VBLANK_IN:  /* line 224 tick 0 */
            later = p < UINT32_C(224) * VS_SCU_TICKS_PER_LINE;
            break;
        case VS_SCU_SOURCE_VBLANK_OUT: /* frame boundary; always ahead or now */
            later = 1;
            break;
        case VS_SCU_SOURCE_HBLANK_IN:  /* line tick 768 */
            later = remaining > 0U;
            break;
        case VS_SCU_SOURCE_TIMER0:     /* T0C equality; TENB gates */
            later = (s->t1md & UINT32_C(1)) != 0U &&
                    (s->t0c == 0U ||
                     (s->t0c > s->timer0_counter &&
                      s->t0c <= s->timer0_counter + remaining));
            break;
        default:
            later = 0;
            break;
        }
        if (pending || later) return level; /* i ascending = highest first */
    }
    return 0U;
}
```

`[I]` The exact cases:
- **VBlank-IN (line 224, level 15):** pending now, or the last processed phase `p < 229376` (`224 * 1024`). At `p == 229376` the event fired on this tick, so only "pending now" applies; after it, it cannot recur this frame.
- **VBlank-OUT (frame boundary, level 14):** always wakeable when unmasked and above SR. At `p == 0` it is pending now; at `p > 0` the closing boundary at the end of the frame is the next VBlank-OUT. This inclusion is required for mask-0 wake late in the frame.
- **HBlank-IN (line tick 768, level 13):** pending now, or `remaining > 0` (there is an HBlank tick strictly after `p`). The last HBlank is at phase `269056`; at or after it, `remaining == 0` and only "pending now" applies.
- **Timer 0 (T0C equality, level 12):** pending now, or `TENB` and either `T0C == 0` (fires at the next VBlank-OUT boundary) or `T0C` is strictly ahead of the counter and within the remaining HBlanks (`t0c > counter && t0c <= counter + remaining`). `T0C` 264-1023 is unreachable because `counter + remaining <= 263`; `TENB=0` disables it; a `T0C` already passed is not wakeable.
- **Mask 15 → 0:** every `level <= 15`, so the `level <= sr_level` filter rejects all four; sleep is terminal.
- **Mask 0 → highest possible:** the loop returns the first (highest) source that is pending or can still occur; early in the frame that is VBlank-IN 15, after line 224 it is VBlank-OUT 14 (until the next frame).
- **Masked source:** `ims` bit 1 skips the source regardless of pending state.
- **Timer 0 when `TENB=0` or `T0C` unreachable:** `later` is false; if not pending, Timer 0 does not wake.

`[I]` The predicate must be called with the phase of the **last processed tick**, not `diagnostic_ticks`. The end-of-tick `terminal_waiting` call runs after `++diagnostic_ticks` (`src/core.c:1859`), but `last_line`/`last_tick_in_line` still describe the tick just processed; "later" is strictly after that phase. This makes the start-of-advance and end-of-tick calls consistent and avoids a wrap off-by-one.

`[I]` `[S]` The T0C table itself is source-backed (0 = VBlank-OUT; 1,2 = first HBlanks; 224 = last active line; 225 = just after the active screen; 263 = one line before the effective screen; 264+ never; ST-210 No.30 p.9). The phase/counter arithmetic above is the project's policy mapping, not a hardware observation.

### 2. Wake delivery path: smallest correct change

`[O]` The current refusal is explicit: `src/sh2.c:445-448` reads

```c
if (instance == NULL || cpu == NULL || vector_number > UINT32_C(255) ||
    cpu->waiting_for_interrupt != 0U ||
    !vs_core_interrupt_request_eligible(instance, cpu, source_level)) {
    return VS_SH2_INTERRUPT_REFUSED;
}
```

`[O]` The refusal is pinned by `tests/sh2_noncontrol_contract.c:3182-3184`: it sets `cpu->waiting_for_interrupt = UINT32_C(1);` and expects `sh2nc_expect_interrupt_refused("waiting CPU cannot accept", ...)`.

`[O]` The production wrapper also refuses a waiting CPU: `src/core.c:1761-1762` reads

```c
/* SLEEP wake is Phase 26; a waiting CPU does not accept here. */
if (instance->cpus[0].waiting_for_interrupt != 0U) return 0;
```

`[I]` **Recommendation: an additive internal wake variant.** Factor the existing body into a static helper with an `allow_waiting` flag, keep `vs_sh2_enter_interrupt` calling it with 0, and add `vs_sh2_wake_interrupt` calling it with 1 and clearing `waiting_for_interrupt` only on `VS_SH2_INTERRUPT_ENTERED`:

```c
/* [I] Additive; the existing seam keeps its refusal. */
static vs_sh2_interrupt_result sh2_enter_interrupt_common(
    vs_instance *instance, vs_cpu *cpu, uint32_t source_level,
    uint32_t vector_number, int allow_waiting)
{
    const uint32_t vector_address = cpu == NULL ? UINT32_C(0) :
        cpu->vbr + vector_number * UINT32_C(4);

    if (instance == NULL || cpu == NULL || vector_number > UINT32_C(255) ||
        (!allow_waiting && cpu->waiting_for_interrupt != 0U) ||
        !vs_core_interrupt_request_eligible(instance, cpu, source_level)) {
        return VS_SH2_INTERRUPT_REFUSED;
    }
    if (!sh2_enter_exception(instance, cpu, cpu->pc, cpu->pc, UINT16_C(0), UINT32_C(0),
                             vector_address)) {
        return VS_SH2_INTERRUPT_FAULT;
    }
    cpu->sr = (cpu->sr & VS_SH2_SR_WRITABLE & ~VS_SH2_SR_I) |
              ((source_level << 4U) & VS_SH2_SR_I);
    cpu->interrupt_inhibit_next = UINT32_C(0);
    return VS_SH2_INTERRUPT_ENTERED;
}

vs_sh2_interrupt_result vs_sh2_enter_interrupt(/* ... */)
{
    return sh2_enter_interrupt_common(instance, cpu, source_level, vector_number, 0);
}

vs_sh2_interrupt_result vs_sh2_wake_interrupt(/* ... */)
{
    vs_sh2_interrupt_result r =
        sh2_enter_interrupt_common(instance, cpu, source_level, vector_number, 1);
    if (r == VS_SH2_INTERRUPT_ENTERED && cpu != NULL)
        cpu->waiting_for_interrupt = UINT32_C(0);
    return r;
}
```

`[I]` Then `deliver_profile6_interrupt` selects the pending source first and branches on the waiting flag:

```c
if (!vs_scu_select_source(&instance->scu, sr_level, &source_index)) return 0;
r = instance->cpus[0].waiting_for_interrupt != 0U
        ? vs_sh2_wake_interrupt(instance, &instance->cpus[0],
                                UINT32_C(15) - source_index, UINT32_C(0x40) + source_index)
        : vs_sh2_enter_interrupt(instance, &instance->cpus[0],
                                 UINT32_C(15) - source_index, UINT32_C(0x40) + source_index);
if (r == VS_SH2_INTERRUPT_ENTERED) { vs_scu_accept(&instance->scu, source_index); return 1; }
return 0; /* FAULT/REFUSED: no IST clear, no CPU step */
```

`[I]` This is the smallest correct change: the existing seam and its test are untouched; the new function shares the frame/eligibility/SR code; the waiting flag is cleared only on success, so a faulted or refused wake loses neither the sleep state nor the pending event. The alternative "clear `waiting_for_interrupt` only on success inside `vs_sh2_enter_interrupt`" would require removing the waiting refusal and would fail the pinned test, so it is not recommended.

### 3. `terminal_waiting` and the exact cross-profile risk

`[O]` `terminal_waiting` is shared (`src/core.c:1732-1749`):

```c
static int terminal_waiting(const vs_instance *instance, uint32_t injected_level)
{
    int terminal;
    if (!instance->cpus[0].waiting_for_interrupt) return 0;
    if (is_graphics_profile(instance->profile_id)) { /* ... input/SCSP/graphics ... */ }
    else if (instance->profile_id != VS_PROFILE_SHARED_DIAGNOSTIC) { terminal = 1; }
    else { /* shared diagnostic dual-CPU rule */ }
    return terminal && !vs_core_interrupt_request_eligible(instance, &instance->cpus[0],
                                                             injected_level);
}
```

`[O]` The two call sites pass `UINT32_C(0)` today: `src/core.c:1808` (start of advance) and `src/core.c:1871` (end of tick).

`[I]` Keep the signature and change only the argument:

```c
/* start of advance */
uint32_t wakeable = 0U;
if (is_sh2_profile(instance->profile_id)) {
    const uint32_t sr_level = (instance->cpus[0].sr & VS_SH2_SR_I) >> 4U;
    wakeable = vs_scu_wakeable_level(&instance->scu, sr_level);
}
...
else if (terminal_waiting(instance, wakeable)) { /* existing stop */ }
```

and inside the loop, after `vs_scu_tick`, recompute `wakeable` for the end-of-tick call.

`[I]` **Exact cross-profile risk:** `terminal_waiting` is called for profiles 1-6 and the shared diagnostic profile. If the wakeable level is computed or passed for a non-profile-6 instance, `vs_scu_wakeable_level` reads `instance->scu`, which is calloc-zeroed but never reset for profiles 1-5 (`src/core.c:474-481` resets it only under `is_sh2_profile`). In practice `vs_core_interrupt_request_eligible` returns 0 for any non-profile-6 instance (`src/core.c:1721-1727`), so the terminal result would not change; but the coupling is unnecessary and a future change to the eligibility gate could expose it. Gate the computation on `is_sh2_profile` and pass 0 for profiles 1-5. Also gate the `sleep_ticks` increment, or profiles 1-5 would accumulate an unused counter.

`[I]` **Mid-phase gate:** after adding the predicate and changing the two `terminal_waiting` arguments, but before wiring `vs_sh2_wake_interrupt`, run the full headless suite. Profiles 1-5 digests must be byte-identical, and the existing profile-6 sleep tests must still stop as before. Those tests all sleep with the reset SR `0xF0` (I=15) and the reset IMS `0x0000BFFF` (all four sources masked), so the predicate returns 0 and sleep stays terminal:
- `tests/profile6_contract.c:126` (`vs_instance_advance(m, 4096, ...)` stops `WAITING_FOR_INTERRUPT`);
- `tests/profile6_contract.c:180` (`p6_movt_contract` sleep stop);
- `tests/profile6_runner_contract.py:112-116` (sleeper stops after 2 ticks);
- `tests/installed/consumer.c:416-427` (`profile6_state` sleep stop at 5 ticks);
- `tests/sh2_noncontrol_contract.c:3270-3327` (waiting observation; note it also calls `terminal_waiting(instance, 1)` and `terminal_waiting(instance, 15)` directly, which are unchanged).

`[O]` The reset SR is `0x000000f0` (`src/core.c:477-481`) and the reset IMS is `0x0000bfff` (`src/scu.c:10`), confirming the gate expectation.

### 4. Accounting: `sleep_ticks`, work query and wake cost

`[O]` `sleep_ticks` already exists in `vs_scu` (`src/scu.h:42`), is zeroed by `vs_scu_reset` (`src/scu.c:21`), and is copied by `vs_instance_interrupt_work_get` (`src/core.c:687`). `[O]` The public field is `uint64_t sleep_ticks; /* zero until Phase 26 */` (`include/virtuasaturn/core.h:246`).

`[I]` **Where to increment:** in `vs_instance_advance`, capture `was_waiting` at the top of the loop body before the delivery/CPU step, and increment once per consumed tick where `was_waiting && !accepted_tick`:

```c
while (result.consumed_ticks < tick_budget) {
    int accepted_tick = 0;
    const int was_waiting = is_sh2_profile(instance->profile_id) &&
                            instance->cpus[0].waiting_for_interrupt != 0U;
    ...
    if (is_sh2_profile(instance->profile_id)) {
        ... vs_scu_tick ...
        wakeable = vs_scu_wakeable_level(...);
        accepted_tick = deliver_profile6_interrupt(instance);
    }
    if (!accepted_tick && instance->fault.kind == VS_GUEST_FAULT_NONE) { ... CPU step ... }
    ...
    ++instance->diagnostic_ticks;
    if (was_waiting && !accepted_tick) ++instance->scu.sleep_ticks;
    ...
}
```

`[I]` **Boundary rule:** the tick that executes SLEEP is an instruction tick (`was_waiting == 0`), so it is not counted. The tick on which the wake entry succeeds is the accepted entry tick (`accepted_tick == 1`), so it is not counted as sleep either. Every other consumed tick while waiting is a sleep tick. This gives a disjoint partition the contract can assert:

```
consumed ticks = instruction ticks + accepted entry ticks + sleep ticks
```

Example: SLEEP at tick 0, HBlank wake at tick 768 → 769 consumed ticks = 1 SLEEP instruction + 1 accepted entry + 767 sleep ticks. `[I]` This is the recommended reading of "`sleep_ticks` counts ticks spent waiting"; it also makes "wake adds zero ticks" literal (the wake tick is the entry tick, not an extra sleep tick). If the planner prefers to count the wake tick as sleep, the contract must pin the other convention explicitly; the requirement does not fix the number.

`[I]` **Wake cost:** the wake entry is the same accepted tick as Phase 25. `accepted_tick = 1` skips the CPU step, so `consumed_ticks` advances by one and `consumed_instructions`/`instructions` do not; the SLEEP-resumed instruction is not dispatched on that tick. The next tick dispatches the handler. `[O]` The existing guard is `if (!accepted_tick && instance->fault.kind == VS_GUEST_FAULT_NONE)` (`src/core.c:1843`).

`[I]` **Budget end before the next source:** the loop keeps advancing while `terminal_waiting(instance, wakeable)` is false, so the default `VS_ADVANCE_STOP_BUDGET_EXHAUSTED` is returned (`[O]` `src/core.c:1801,1810`). A wakeable sleep therefore reports budget-exhausted, not waiting; the existing stop reason is unchanged.

`[I]` **Query:** `vs_instance_interrupt_work_get` needs no code change; it already reports `sleep_ticks` and the accepted counts. Update the `core.h` and `scu.h` comments that say "zero until Phase 26".

### 5. Saved PC after SLEEP

`[S]` SH7604 §14.3.2 p.389: SLEEP wakes only on an acceptable interrupt; the saved PC is the instruction after SLEEP (rechecked fact 9). `[S]` Table 4.11 p.76 and Fig. 5.6 note p.99 define the stacked frame: PC at SP, SR at SP+4, SP -= 8.

`[O]` SLEEP only sets the waiting flag (`src/sh2.c:1260-1262`):

```c
case VS_SH2_FORM_SLEEP:
    cpu->waiting_for_interrupt = UINT32_C(1);
    break;
```

`[O]` The end-of-step PC advance runs after the switch (`src/sh2.c:1270-1278`):

```c
if (in_delay_slot) {
    cpu->pc = latched_target;
    cpu->delay_pending = UINT32_C(0);
    cpu->delay_target = UINT32_C(0);
} else {
    cpu->pc = next_pc;
}
```

`[O]` The wake entry saves `cpu->pc` as the saved PC (`src/sh2.c:450`: `sh2_enter_exception(instance, cpu, cpu->pc, cpu->pc, ...)`) and `vs_core_exception_frame` writes it at SP (`src/core.c:1641-1642,1696-1698`).

`[I]` For a normal (non-delay-slot) SLEEP at address `A`, the saved PC is `A + 2`. The contract must assert the word at `SP` equals `A + 2` after the wake entry, and (after RTE) that the CPU resumes at `A + 2`. No production change is needed for the saved PC.

`[U]` A SLEEP executed in a delay slot is a pre-existing edge case: for profile 6 the delay-slot refusal at `src/sh2.c:511-515` excludes SLEEP (`rules != VS_SH2_RULES_PROFILE6`), so the end-of-step advance would set PC to the latched branch target, not `A + 2`. The Phase 26 contract must use a non-slot SLEEP; the slot case is out of scope and should be noted in the docs if it matters.

### 6. Partition invariance: schedules, cuts, and one contract case

`[I]` **Yes, this can be one case** (`scu_partition_case`) in `tests/scu_raster_contract.c`. The tick loop is already deterministic: `vs_scu_tick` is a pure function of `diagnostic_ticks` and device state, the CPU executes one instruction per non-accepted tick, and the terminal check is a pure function of the state at the tick boundary. Chunking changes only how many ticks a single `vs_instance_advance` call processes, not the state after a given total.

`[I]` **Guest:** hand-encode a small sleep/wake loop. White-box setup avoids address literals:
- image at `0x06004000`: `SLEEP` (`0x001B`), `LDC R0,SR` (`0x400E`), `BRA 0xAFFC` back to `0x06004000`, `NOP` (`0x0009`) as the BRA slot;
- handler at `VBR + 4*0x42` (`VBR = 0x06002000`, handler `0x06002108`): `MOV.L @R3,R2` (`0x6232`), `ADD #1,R2` (`0x7201`), `MOV.L R2,@R3` (`0x2322`), `RTE` (`0x002B`), `NOP` (`0x0009`) slot; counter at `0x06000200` in `R3`;
- `R0 = 0`, `R3 = 0x06000200`, `SP = 0x06003000`, `SR = 0`, `VBR = 0x06002000`, `PC = 0x06004000`;
- `IMS = 0x0000BFFB` (HBlank-IN bit 2 enabled; VBlank-OUT bit 1, Timer 0 bit 3 and VBlank-IN bit 0 masked), so the first source is the HBlank at tick 768 and the guest has time to SLEEP;
- `T0C = 5`, `T1MD = 1` (TENB) with Timer 0 masked, so `timer0_counter` advances and is compared across schedules without changing the guest flow.

`[I]` The loop exercises SLEEP (tick 0), wake/entry (tick 768), handler instructions, RTE (tick 772), the RTE slot, post-LDC (`LDC R0,SR` at tick 774) and the branch/slot (tick 775-776), then SLEEP again. The exact ticks follow from one instruction per non-accepted tick; the contract can hard-code the cut set `{0,1,2,3,4, 768..777, 1792..1801, 2816..2825, 3840..3849, 4864..4873}` for a 5000-tick primary run. A second sub-case can run a full frame (`total = 269312`) with schedules 997 and 4096 and cuts at `229376..229377` and `269056..269065` to include VBlank-IN and the last HBlank; the guest becomes terminal shortly after the last HBlank, so the run ends `WAITING` at the same tick under both schedules.

`[I]` **Driver:** for each schedule size, advance in chunks no larger than the schedule, but force a chunk boundary at each cut tick (advance to the cut, then continue). Stop if a call returns a non-`BUDGET_EXHAUSTED` stop; record the final state. Compare across schedules:
- CPU: `registers[16]`, `pc`, `pr`, `sr`, `gbr`, `vbr`, `mach`, `macl`, `delay_pending`, `delay_target`, `interrupt_inhibit_next`, `waiting_for_interrupt` (a `memcmp` of `vs_cpu` is safe: all fields are `uint32_t`);
- RAM: a deterministic hash (e.g. FNV-1a 64) over `instance->direct_load_ram`, or a `memcmp` of the 1 MiB backing;
- SCU: `ims`, `ist`, `pending_ims`, `ims_pending`, `t0c`, `t1md`, `timer0_counter`, `raised[4]`, `accepted[4]`, `sleep_ticks`, `last_line`, `last_tick_in_line` (compare field by field; the struct has padding);
- totals/stop: `diagnostic_ticks`, `instructions`, `result.total_ticks`, `result.total_instructions`, `result.stop_reason`, `result.fault_kind`;
- public view: `vs_instance_interrupt_work_get` output.

`[I]` The start-of-advance terminal check is the only chunk-sensitive point: if a call starts exactly at a tick where the predicate returns 0, it stops with 0 consumed, whereas a larger call that included that tick would consume it and stop at the end-of-tick check. The cumulative state and `total_ticks` are identical; the partition comparison must use cumulative state, not per-call `consumed_ticks`. This is exactly the property the test proves.

### 7. Test design and keeping the headless count at 44

`[O]` `scu_raster_contract` is already registered with `TIMEOUT 10` (`CMakeLists.txt:696-699`), is in `REQUIRED`/`HEADLESS` (`scripts/check.py:37,60`), and the count literal is `self.assertEqual(len(HEADLESS),44)` (`tests/qualification_evidence_contract.py:853`). `[O]` The contract's `main` already calls 17 case functions (`tests/scu_raster_contract.c:1091-1113`).

`[I]` Add these cases to the same file and register them from `main`; do not add a CTest:
- `scu_wakeable_predicate_case`: table over phases 0, 768, 229376, 229377, 269056, 269057, 269311 and masks 0/15, plus masked-source, TENB=0, T0C=264 and T0C=1 reachable cases. Assert the exact returned level.
- `scu_terminal_sleep_case`: mask 15 with all sources enabled → `vs_instance_advance` stops `WAITING_FOR_INTERRUPT` after the SLEEP tick, `sleep_ticks == 0`; a later call consumes 0 and stays waiting. All-masked IMS with mask 0 → same terminal result (masked source does not wake).
- `scu_sleep_wake_case`: mask 0, HBlank enabled, SLEEP at tick 0; assert `sleep_ticks == 767` after ticks 1-767; the tick-768 entry is one tick/zero instructions, `waiting_for_interrupt == 0`, `pc == handler`, `delay_pending == 0`, saved PC at SP == `SLEEP + 2`, saved SR at SP+4, `accepted[HBLANK] == 1`, the HBlank IST bit is clear, and the work query reports the same `sleep_ticks`. Assert the invariant `diagnostic_ticks == instructions + accepted_total + sleep_ticks` at that point.
- `scu_timer0_wake_case`: only Timer 0 enabled; `TENB=1`, `T0C=1`; SLEEP at tick 0; wake at the tick-768 HBlank with saved PC `SLEEP + 2`; a second row with `TENB=0` and a third with `T0C=264` must terminal.
- `scu_budget_sleep_case`: SLEEP at tick 0, HBlank at 768, advance 100 → `BUDGET_EXHAUSTED`, `sleep_ticks == 99`, `waiting_for_interrupt == 1`.
- `scu_partition_case`: the driver and comparison above.

`[I]` The existing Phase 25 cases must keep passing unchanged; the new cases only add calls. The headless count stays 44 because it is the same executable. No new fixture builder, compiler run or dependency is needed; the guest is hand-encoded words like the existing tests.

### 8. Pitfalls

1. **Wake predicate false positive (a source that cannot occur this frame).** VBlank-IN after line 224, HBlank after the last HBlank at 269056, Timer 0 with `TENB=0` or `T0C` 264-1023 or an already-passed `T0C`. Test each; the formula in §1 handles them.
2. **Wake predicate false negative (terminal too early).** Forgetting that VBlank-OUT is always reachable at the closing boundary makes a mask-0 sleep late in the frame terminal before the boundary. Test a mask-0 sleep at, e.g., phase 269311 with VBlank-OUT enabled; the predicate must return 14.
3. **Terminal sleep at mask 15.** The predicate must compare `level > sr_level`; returning the highest source level unconditionally would keep the loop alive. Test `vs_scu_wakeable_level(s, 15) == 0` at several phases.
4. **`terminal_waiting` cross-profile reach.** Gate the predicate and `sleep_ticks` on `is_sh2_profile`; pass 0 for profiles 1-5. Run the mid-phase gate before wiring wake.
5. **A sleeping CPU that never wakes.** If the delivery path still returns for a waiting CPU, or the wake variant does not clear `waiting_for_interrupt` on success, the loop runs to budget and the handler is never entered. Assert the tick-768 entry and saved PC.
6. **Interaction with the Phase 25 delivery path.** Keep the non-waiting branch on `vs_sh2_enter_interrupt`, call `vs_scu_accept` only on `ENTERED`, and do not clear IST on `FAULT`/`REFUSED`. The Phase 25 simultaneous-source and no-IST-clear rows must stay green.
7. **Double-counting the wake tick.** Capturing `was_waiting` after the step would count the SLEEP tick as sleep; incrementing when `accepted_tick` is set would count the entry tick. Capture `was_waiting` before the step and require `!accepted_tick`.
8. **Saved PC wrong.** Use a non-delay-slot SLEEP; a slot SLEEP advances PC to the branch target. Assert `SLEEP + 2`.
9. **Partition non-invariance from the start-of-advance check.** The check is a pure function of the state at the tick boundary; compare cumulative state and handle a `WAITING` stop that occurs at the same tick under every schedule.
10. **Forgetting the textual-include tests.** The seven tests that include `../src/core.c` also include `../src/sh2.c`/`../src/scu.c`; adding functions to existing translation units is safe. A new `.c` file would need every textual include updated; do not add one.
11. **Test count / bound raise.** Keep 44; extend the existing contract; do not raise the 10 s `TIMEOUT` if the partition run is slow — reduce the run or use the larger schedules for the full-frame sub-case.
12. **Timer 0 counter/R off-by-one.** Use the last processed phase and "strictly after"; at `p == 768`, `T0C=1` has already fired (`remaining` excludes the current HBlank) while `T0C=2` is future.
13. **Frame-scoped policy consequence.** A guest that masks VBlank-OUT and sleeps after line 224 with only VBlank-IN enabled is terminal even though the next frame's VBlank-IN would occur. This follows the locked "later this frame" wording; document it and have the Phase 27 guest enable VBlank-OUT or sleep early.
14. **Phase source.** Use `s->last_line`/`s->last_tick_in_line`, not `diagnostic_ticks`; the end-of-tick call is after the increment.

### 9. Validation Architecture

See the dedicated section below. The dimensions are: the literal predicate table (phase × mask × source), the terminal/wake behavior through the production tick loop, the saved PC and `sleep_ticks` accounting, the partition comparison across five schedules and forced cuts, and the preservation gate (profiles 1-5 digests, profile-6 sleep tests, 44 count). The commands are targeted CTest, the full headless gate, and the focused headless sanitizer. Hardware wake latency, the real hardware wake condition, IST clear-on-acceptance, mid-frame TENB/T0C changes, native/AppKit and canonical evidence remain unobservable.

## Runtime State Inventory

Not a rename/refactor/migration phase. Omitted.

## Common Pitfalls

The numbered pitfalls in Focus Question 8 are the implementation checklist. The highest-value warnings are repeated here for the planner:

- **Do not change `vs_sh2_enter_interrupt`.** The waiting refusal is pinned; add the variant.
- **Clear `waiting_for_interrupt` only on `ENTERED`.** A faulted or refused entry must keep the sleep state.
- **Gate every new path on `is_sh2_profile`.** The mid-phase gate proves the preservation.
- **Count `sleep_ticks` only for pure waiting ticks.** Capture `was_waiting` before the step.
- **Keep the headless count at 44.** Extend the existing contract; no new CTest.

## Code Examples

### 1. Predicate (new, `src/scu.c`)

See Focus Question 1 for the full function. It is a pure read: no mutation, no tick call, no allocation. Declare it in `src/scu.h`:

```c
/* Highest level (12-15) of a source pending now or able to occur later this
 * frame, above the SR mask; 0 = terminal. */
uint32_t vs_scu_wakeable_level(const vs_scu *s, uint32_t sr_level);
```

### 2. Wake variant (new, `src/sh2.c`)

See Focus Question 2. Declare it in `src/sh2.h` beside the existing entry:

```c
vs_sh2_interrupt_result vs_sh2_wake_interrupt(vs_instance *instance, vs_cpu *cpu,
                                              uint32_t source_level, uint32_t vector_number);
```

### 3. Tick-loop wiring (`src/core.c`)

```c
/* start of advance, before the loop */
uint32_t wakeable = 0U;
if (is_sh2_profile(instance->profile_id)) {
    const uint32_t sr_level = (instance->cpus[0].sr & VS_SH2_SR_I) >> 4U;
    wakeable = vs_scu_wakeable_level(&instance->scu, sr_level);
}
...
else if (terminal_waiting(instance, wakeable)) { ... existing WAITING stop ... }

/* inside the loop, after vs_scu_tick and before the CPU step */
if (is_sh2_profile(instance->profile_id)) {
    const uint32_t disp = ...;
    const uint16_t tvstat = vs_scu_tick(&instance->scu, instance->diagnostic_ticks, disp);
    write_u16_be(instance->vdp2_registers + 0x004U, tvstat);
    wakeable = vs_scu_wakeable_level(&instance->scu,
                                     (instance->cpus[0].sr & VS_SH2_SR_I) >> 4U);
    accepted_tick = deliver_profile6_interrupt(instance);
}
...
++instance->diagnostic_ticks;
if (was_waiting && !accepted_tick) ++instance->scu.sleep_ticks;
...
if (terminal_waiting(instance, wakeable)) { ... existing WAITING stop ... }
```

### 4. Test setup (hand-encoded, `tests/scu_raster_contract.c`)

```c
/* [I] Wake/partition guest; white-box setup. */
static const uint16_t scu_wake_guest[] = {
    UINT16_C(0x001B), /* SLEEP */
    UINT16_C(0x400E), /* LDC R0,SR (R0 = 0) */
    UINT16_C(0xAFFC), /* BRA back to 0x06004000 */
    UINT16_C(0x0009)  /* BRA delay slot NOP */
};
static const uint16_t scu_wake_handler[] = {
    UINT16_C(0x6232), /* MOV.L @R3,R2 */
    UINT16_C(0x7201), /* ADD #1,R2 */
    UINT16_C(0x2322), /* MOV.L R2,@R3 */
    UINT16_C(0x002B), /* RTE */
    UINT16_C(0x0009)  /* RTE delay slot NOP */
};
/* VBR 0x06002000; handler 0x06002108; R3 0x06000200; SP 0x06003000;
 * SR 0; IMS 0x0000BFFB (HBlank enabled); T0C 5; T1MD 1 (Timer 0 masked). */
```

### 5. Partition driver sketch

```c
static int scu_drive_schedule(vs_instance *m, uint32_t chunk,
                              const uint64_t *cuts, size_t cut_count,
                              uint64_t total, vs_advance_result *last)
{
    for (size_t i = 0; i < cut_count; ++i) {
        while (m->diagnostic_ticks < cuts[i]) {
            uint64_t step = cuts[i] - m->diagnostic_ticks;
            if (step > chunk) step = chunk;
            if (vs_instance_advance(m, step, last) != VS_OK) return 0;
            if (last->stop_reason != VS_ADVANCE_STOP_BUDGET_EXHAUSTED) return 1;
        }
    }
    while (m->diagnostic_ticks < total) {
        uint64_t step = total - m->diagnostic_ticks;
        if (step > chunk) step = chunk;
        if (vs_instance_advance(m, step, last) != VS_OK) return 0;
        if (last->stop_reason != VS_ADVANCE_STOP_BUDGET_EXHAUSTED) return 1;
    }
    return 1;
}
```

## State of the Art

| Old Approach | Current Approach | When Changed | Impact |
|--------------|------------------|--------------|--------|
| A waiting profile-6 CPU never accepts | A waiting CPU wakes on the next eligible source through an additive entry variant | Phase 26 | SLEEP becomes a defined wait instead of a terminal stop. |
| `terminal_waiting(instance, 0)` for every profile | Profile 6 passes the frame-scoped wakeable level; profiles 1-5 keep 0 | Phase 26 | Terminality depends on the source table and phase. |
| `sleep_ticks` always zero | Counted per pure waiting tick and reported by the work query | Phase 26 | Observability for the Phase 27 API. |
| No chunked-schedule proof | Partition case over 1/17/211/997/4096 with forced cuts | Phase 26 | The tick loop is proven partition-invariant. |

**Deprecated/outdated:**
- "SLEEP wake/resume remains Phase 26 work" (`docs/api-contract.md:872`, `:941`) — replace with the Phase 26 modeled-wake text; keep installed qualification deferred to Phase 27.
- `sleep_ticks` "zero until Phase 26" comments (`include/virtuasaturn/core.h:246`, `src/scu.h:38`) — update to "ticks spent waiting".
- The Phase 24 "Unobserved" bullet "SLEEP wake (Phase 26)" (`docs/qualification.md:1808`) and the Phase 25 "Unobserved" bullet "guest SLEEP wake and installed qualification (Phases 26-27)" (`docs/qualification.md:1707`) — narrow to installed qualification and hardware wake behavior.

## Assumptions Log

| # | Claim | Section | Risk if Wrong |
|---|-------|---------|---------------|
| A1 | "Later this frame" is relative to the last processed phase (`last_line`/`last_tick_in_line`), and VBlank-OUT's closing boundary is always reachable. | Focus Q1, Q3 | A mask-0 sleep near the frame end could terminal if VBlank-OUT is masked; the mask-0 test must enable VBlank-OUT or sleep early. |
| A2 | `sleep_ticks` counts ticks where the CPU was waiting at the start and no entry was accepted; the SLEEP tick and the wake entry tick are not sleep ticks. | Focus Q4 | An off-by-one in the expected `sleep_ticks`; the contract pins the invariant. |
| A3 | The wake path is an additive `vs_sh2_wake_interrupt`; `vs_sh2_enter_interrupt` is unchanged. | Focus Q2 | Editing the existing function fails `tests/sh2_noncontrol_contract.c:3182-3184`. |
| A4 | The saved PC for a non-slot SLEEP is `SLEEP + 2`. | Focus Q5 | A slot SLEEP saves the branch target; the contract uses a non-slot SLEEP. |
| A5 | The partition test fits the 10 s `TIMEOUT` with a 5000-tick all-schedule primary case and a 997/4096 full-frame sub-case. | Focus Q6, Q7 | If the schedule-1 full frame is too slow, reduce the run; do not raise the timeout. |
| A6 | No existing profile-6 test unmasks a source before sleeping; the `terminal_waiting` change is behavior-preserving for the current suite. | Focus Q3 | A hidden test would fail the mid-phase gate; the gate catches it. |
| A7 | The predicate's Timer 0 reachability uses the current `TENB`/`T0C`/counter; mid-frame changes are policy. | Focus Q1 | A guest that toggles `TENB` mid-frame may make the predicate conservative; it affects early/late stop, not delivery. |
| A8 | The frame-scoped predicate does not keep a sleeping CPU awake for a source in the next frame. | Focus Q1, Q8 | The Phase 27 guest must enable VBlank-OUT or sleep early; document the consequence. |
| A9 | No new public struct/field is needed; `sleep_ticks` already exists. | Focus Q4 | If a new query field is added, the public header and docs change; not required by INT-03/PART-01. |
| A10 | The headless count stays 44; no new CTest or fixture builder. | Focus Q7 | Adding a test breaks `len(HEADLESS)==44`; extend the existing contract. |

## Open Questions (RESOLVED)

1. **Should `sleep_ticks` include the wake entry tick?**
   - What we know: the requirement says "sleep_ticks counts ticks spent waiting" and "wake adds zero ticks"; the wake tick is the entry tick.
   - What's unclear: whether the entry tick is classified as sleep or as acceptance.
   - RESOLVED: exclude it (disjoint partition: instruction + accepted entry + sleep), and pin the invariant in the contract. If the owner prefers inclusive, change one condition and the expected value.

2. **Should the partition primary case run a full frame with schedule 1?**
   - What we know: 269,312 `vs_instance_advance` calls with a chunk of 1 is comparable to the existing direct `vs_scu_tick` loops but heavier per call; the per-test timeout is 10 s and must not be raised.
   - RESOLVED: use the 5000-tick all-schedule primary case for the sleep/wake/branch/post-LDC/RTE cuts, and a 997/4096 full-frame sub-case for the VBlank-IN/last-HBlank cuts. Measure; if the full frame is fast enough, add schedule 1.

3. **Should the predicate use a `uint32_t` return or `int`?**
   - RESOLVED: `uint32_t`, with 0 as the terminal sentinel; levels are 12-15, so 0 is unambiguous.

4. **Should the wake variant be a separate exported internal function or a parameterized helper?**
   - RESOLVED: a static common helper plus two thin wrappers; `vs_sh2_enter_interrupt` keeps its exact signature and behavior, and `vs_sh2_wake_interrupt` is the only new symbol.

## Environment Availability

| Dependency | Required By | Available | Version | Fallback |
|------------|------------|-----------|---------|----------|
| C17 compiler | Core and tests | ✓ (documented) | AppleClang 21.0.0.21000101 | Existing toolchain. |
| CMake / CTest | Build and test registration | ✓ (documented) | 4.4.3 | — |
| Python 3 | `scripts/check.py`, qualification contract | ✓ (documented) | 3.14.4 | — |
| POSIX shell | `scripts/check.sh` | ✓ (Darwin) | — | — |
| SH-2 GNU toolchain | Not required (no new fixture) | — | — | Existing kernels builder unchanged. |

**Missing dependencies with no fallback:** none identified. The phase is headless and uses the existing toolchain.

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

### Phase Requirements → Test Map
| Req ID | Behavior | Test Type | Automated Command | File Exists? |
|--------|----------|-----------|-------------------|--------------|
| INT-03 | Predicate returns the highest pending-or-future level above the mask; mask 15 → 0/terminal; mask 0 → wake at the next source; masked source no wake; saved PC = SLEEP+2; wake zero ticks; `sleep_ticks` | unit (C contract) | `ctest --test-dir build/headless -R '^scu_raster_contract$' --output-on-failure --no-tests=error` | ✅ `tests/scu_raster_contract.c` (extend) |
| PART-01 | Schedules 1/17/211/997/4096 with forced cuts produce identical CPU/RAM/IST/IMS/T0C/counter/count/stop | unit (C contract) | same | ✅ extend |
| Preservation | Profiles 1-5 digests byte-identical; profile-6 sleep tests still terminal; 44 count | regression | `./scripts/check.sh --headless` | ✅ existing tests |

### Sampling Rate
- **Per task commit:** the targeted CTest command above.
- **Per wave merge:** `./scripts/check.sh --headless`.
- **Phase gate:** full headless suite green; focused headless sanitizer reported; profiles 1-5 digests byte-match; profile-6 exception words unchanged; headless count still 44; no bound raised.

### Wave 0 Gaps
- [ ] `tests/scu_raster_contract.c` — add `scu_wakeable_predicate_case`, `scu_terminal_sleep_case`, `scu_sleep_wake_case`, `scu_timer0_wake_case`, `scu_budget_sleep_case`, `scu_partition_case`; register them from `main`.
- [ ] `src/scu.h`/`src/scu.c` — declare/implement `vs_scu_wakeable_level`.
- [ ] `src/sh2.h`/`src/sh2.c` — declare/implement the additive wake variant; keep the existing entry unchanged.
- [ ] `src/core.c` — pass the wakeable level at the two `terminal_waiting` call sites; wire the wake variant; add `sleep_ticks` accounting.
- [ ] `docs/api-contract.md` — add the Phase 26 subsection and update the Phase 24/25 production-delivery text.
- [ ] `docs/qualification.md` — add the Phase 26 delta, narrow the Unobserved bullets, add a cost row.
- [ ] No CMake/`check.py` change: `scu_raster_contract` is already registered and in the sets; `len(HEADLESS)==44` stays.
- [ ] No framework install, fixture builder, compiler run or bound raise.

### What Remains Unobservable Headlessly
- Whether Saturn hardware wakes at these levels/ticks and the real wake latency.
- Whether hardware SLEEP resumes at the instruction after SLEEP in every slot case.
- Whether the SCU clears IST on acceptance (the central `[U]`; the model clears one bit by policy).
- Mid-frame `TENB`/`T0C`/IMS effects and the frame-scoped predicate (model policy).
- The not-taken `BT/S`/`BF/S` hardware rule.
- Native/AppKit behavior and canonical evidence.

## Security Domain

> `security_enforcement` is `true` and `security_asvs_level` is `1`; this section is required.

### Applicable ASVS Categories
| ASVS Category | Applies | Standard Control |
|---------------|---------|-----------------|
| V2 Authentication | no | No authentication surface. |
| V3 Session Management | no | No sessions. |
| V4 Access Control | no | No principals or roles. |
| V5 Input Validation | yes | The predicate reads only bounded SCU scalars; the wake entry reuses the `vs_core_exception_frame` preflight for guest-controlled SP/VBR/vector; `vs_scu_select_source` masks to the four modeled bits; `level <= 15` and `sr_level <= 15`. |
| V6 Cryptography | no | No cryptography. |

### Known Threat Patterns for this Stack
| Pattern | STRIDE | Standard Mitigation |
|---------|--------|---------------------|
| Guest-controlled SR/IMS/T0C makes the loop run long | DoS | Bounded by the 4096-tick per-call cap and the advance preflight; no infinite loop. |
| Wake predicate reads uninitialized/foreign device state | Tampering / Info Disclosure | Gate on `is_sh2_profile`; the predicate reads only fields initialized by `vs_scu_reset`; no pointer. |
| Wake entry with a bad SP/VBR/vector | Tampering | `vs_core_exception_frame` preflights SR, PC and vector; a failure records a typed fault and changes no memory. |
| Clearing `waiting_for_interrupt` on a failed entry | DoS / state corruption | Clear only on `VS_SH2_INTERRUPT_ENTERED`; a fault/refusal leaves the sleep state and the pending event. |
| `sleep_ticks` overflow | DoS | `uint64_t`; `diagnostic_ticks` overflow is preflighted before any mutation, so the counter cannot be reached at `UINT64_MAX`. |
| Profile bleed into 1-5 | Tampering | Every new call and counter is gated on `is_sh2_profile`; the full headless gate checks the digests. |

**Security audit step:** ASVS L1 review of the predicate's bounds, the wake entry's no-partial-commit path, the `waiting_for_interrupt` clear condition and the `terminal_waiting` cross-profile gate. No open high finding expected; the review is a phase gate, not an automated test.

## Sources

### Primary (HIGH confidence)
- Sega SH7604 Hardware Manual (ADE-602-085C): §14.3.2 p.389 (SLEEP wake only on an acceptable interrupt; saved PC = next instruction); Table 4.11 p.76 and Fig. 5.6 note p.99 (PC at SP, SR at SP+4); §4.4.3 p.73 (level > SR I3-I0); §4.1.2 p.69 (reset SR mask 15). Re-read in `.planning/research/v1.5-scope/SOURCE-RECHECK.md` facts 1, 3, 9, 10.
- Sega SCU User's Manual ST-097-R5: §2.2 Table 2.1 p.27 (VBlank-IN `0x40`/15, VBlank-OUT `0x41`/14, HBlank-IN `0x42`/13, Timer 0 `0x43`/12). Rechecked fact 13.
- Sega SCU Final Specifications: Precautions ST-210: No.30 p.9 (NTSC 263/224 T0C table; 264+ never). Rechecked fact 18.
- `.planning/research/v1.5-scope/SOURCE-RECHECK.md` — the 2026-12-08 PDF re-read; the central IST-clear-on-acceptance remains `[U]`/model policy (fact 26 and "The central acceptance-clear question").
- `.planning/research/v1.5-scope/VERIFICATION-DESIGN.md` — the INT-03/PART-01 verification design, the mutant list and the partition state vector.

### Secondary (MEDIUM confidence)
- `.planning/research/v1.5-scope/SUMMARY.md`, `INTERRUPT-INTEGRATION.md` — route, phase cut and integration inventory.
- `docs/api-contract.md:26, 872, 929-944, 946-971` — the current public claims that must be updated.
- `docs/qualification.md:1702-1712, 1803-1817, 1819-1864` — the Phase 24/25 deltas and "Unobserved" text.

### Repo (HIGH for presence)
- `src/scu.c:26-71` (`vs_scu_tick`), `:143-148` (`vs_scu_accept`), `:155-168` (`vs_scu_select_source`); `src/scu.h:30-44` (source bits, `vs_scu` struct), `:62-65` (select declaration).
- `src/sh2.c:416-437` (`sh2_enter_exception`), `:439-458` (`vs_sh2_enter_interrupt`), `:1030-1047` (RTE), `:1260-1262` (SLEEP), `:1270-1278` (end-of-step PC/inhibit); `src/sh2.h:22-35` (`vs_cpu`), `:44-48` (result enum), `:62-63` (entry declaration).
- `src/core.c:477-481` (profile-6 reset SR `0xF0`), `:678-693` (work query), `:1635-1700` (`vs_core_exception_frame`), `:1716-1730` (eligibility), `:1732-1749` (`terminal_waiting`), `:1756-1776` (`deliver_profile6_interrupt`), `:1778-1891` (`vs_instance_advance`), `:1804-1875` (tick loop), `:1834-1842` (raster/delivery), `:1843-1856` (CPU step), `:1859-1874` (tick increment/stop).
- `tests/scu_raster_contract.c:1091-1113` (`main`), `:552-601` (accept delivery), `:755-905` (accounting), `:938-1038` (inhibit/slot), `:1043-1089` (not-taken conditional).
- `tests/sh2_noncontrol_contract.c:3182-3184` (waiting CPU refusal), `:3270-3327` (waiting observation).
- `tests/profile6_contract.c:126` (4096 sleep stop), `:180` (movt sleep stop), `:340-430` (CPU state).
- `tests/profile6_runner_contract.py:112-116` (sleep stop after 2 ticks).
- `tests/installed/consumer.c:388-436` (`profile6_state` sleep stop).
- `CMakeLists.txt:696-699` (`scu_raster_contract` registration); `scripts/check.py:37,60` (`REQUIRED`/`HEADLESS`); `tests/qualification_evidence_contract.py:853` (`len(HEADLESS)==44`).
- `include/virtuasaturn/core.h:12` (`VS_DIRECT_LOAD_TICKS_PER_CALL 4096`), `:15` (`VS_DIRECT_LOAD_STACK_TOP 0x06100000`), `:243-251` (`vs_interrupt_work_info`).

### Tertiary (LOW confidence)
- None used. No emulator source was used as an oracle; the false "Bulletin #7/IACK auto-clear" claim remains excluded (`SOURCE-RECHECK.md` correction 4).

## Metadata

**Confidence breakdown:**
- Standard stack: HIGH — existing C17/CMake/CTest, no packages.
- Architecture: HIGH — the tick loop, entry primitive, frame, SLEEP advance, `terminal_waiting` and the existing tests were read this session.
- Source facts: HIGH — the SH7604/SCU facts were re-read from the PDFs in `SOURCE-RECHECK.md`; the IST clear-on-acceptance remains `[U]`/model policy.
- Predicate/accounting: MEDIUM-HIGH — the phase formula is exact for the current model, but the frame-scoped "later this frame" reading and the `sleep_ticks` boundary rule are policy choices the contract must pin.
- Test design: MEDIUM-HIGH — the guest words and cut ticks are derived from the existing encodings and the one-instruction-per-tick model; the partition runtime should be measured against the 10 s timeout.

**Research date:** 2026-12-09
**Valid until:** 30 days for the stable manual facts; recheck the repo placement if `src/core.c`, `src/sh2.c`, `src/scu.c`, the 44-test gate or the profile-6 reset defaults change before execution.
