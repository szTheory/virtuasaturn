# ROUTE D — deterministic timing and machine-fidelity model

**Prepared:** 2026-12-10 | **Status:** read-only scoping; no build, test, source edit, hardware or protected fetch. **Basis:** repo HEAD `48c2191`, clean tree, v1.7 archived.
**Labels:** `[S]` primary-source fact, `[I]` inference/project model policy, `[U]` unknown. Read scope: ST-097 §2.1 read directly via the infochunk transcription (pp. 2-10/2-11); Renesas and SH7604 facts come from search summaries of the manuals, not re-read page images — treat as `[S]`-pending-recheck.

## 1. Capability delta

Today one attempted instruction (including a delay slot) costs exactly one tick, and an accepted interrupt costs one tick with zero instructions (`src/core.c:2330-2394`; `VS_GRAPHICS_CPU_ATTEMPTS_PER_TICK` 1, `VS_GRAPHICS_DEVICE_UNITS_PER_TICK` 1). A timing model makes the following expressible for the first time:

- **Instruction cost.** "This form takes 2-4 cycles" replaces "this attempt took a tick"; time becomes a sum of costs, not a count of attempts.
- **Device duration.** SCU transfer is a 4-byte `memcpy` at a scheduled timestamp (`core.c:2348-2353`); VDP1 drawing completes at the command trigger. A model gives both a duration, so CPU/device overlap becomes observable.
- **Cache.** `0x06000000` and `0x26000000` alias by construction (`core.c:1295-1296,1791-1792`). A cache makes them differ under self-modifying code and makes CCR (`0xFFFFFE92`) guest-visible.
- **Address errors.** Misaligned/range accesses are terminal typed faults (`src/sh2.c:1306-1317`). A model routes them to the architectural address-error vector so a guest handler can recover.
- **Same-cycle ordering.** The loop already has a fixed order (input → SCU transfer → raster → delivery → CPU → audio) but only as per-profile prose; a model publishes one order keyed by `(time, level, sequence)` and tests ties.
- **Bus arbitration** between the two SH-2s, the SCU and the VDPs — not modeled at all today.

## 2. Primary-source contract

| Timing fact | What is documented | Label |
|---|---|---|
| SH-2 base instruction cycles | Full per-form table, but explicitly **minimums**; actual cycles rise with fetch/data contention and load-use | `[S]` |
| Load-use stall, MA/IF contention | Described qualitatively (§7.2, §7.5); no closed-form rule | `[S]` |
| Cache structure | 4 KB, 4-way, 16-byte lines, pseudo-LRU, CCR bits, cache/cache-through/purge/array partitions | `[S]` |
| Cache hit cost | 1 cycle, no wait on consecutive hits | `[S]` |
| Cache **miss penalty** | Line fill is 16 bytes; the cycle cost depends on region wait states | `[U]` |
| Region wait states | BSC WCR mechanism exists; SCU documents A-Bus CS0 burst/normal waits 0-15 | `[S]` mechanism, `[U]` Saturn board values |
| SCU DMA arbitration | CPU A/B-bus writes take priority over a DMA start; CPU waits while DMA runs; A-Bus↔B-Bus DMA blocks CPU access; two channels concurrent with guaranteed priority, a third loses it; level 2 > 1 > 0 | `[S]` ST-097 §2.1 |
| SCU DMA transfer duration | A transfer-time table exists later in the DMA chapter; Sega bulletins amend it; not read in this pass | `[U]` |
| Address-error vectors | CPU address error = vector 9 (`VBR+0x24`); DMA/DTC address error = vector 10 (`VBR+0x28`) | `[S]` |
| Interrupt acceptance | Not in a delay slot, not after `LDC/STC/LDS/STS`; response time 8-12+ cycles with a component table | `[S]` |
| Same-cycle cross-device order | SCU levels F>E>D>C resolve simultaneous SCU sources; ordering between a VDP2 write, a raster event and a DMA start at the same cycle is undocumented | `[S]` SCU only, `[U]` cross-device |
| Raster geometry | Real line ≈455 dots / ≈1,820 SH-2 cycles; the current 1,024 ticks/line and 269,312 ticks/frame is ≈9.4 ms at 28.6 MHz, so it is provably not a cycle timeline | `[I]` secondary notes + arithmetic |

## 3. Payoff

- **Audio.** A 68K/SCSP sample lattice needs a cycle-relative clock; the current 512-tick frame is another arbitrary unit.
- **Boot.** Delay loops, SMPC/CD waits and cache-through DMA buffers are exactly what a boot path exercises; a cache model is a prerequisite, not a nicety.
- **Graphics.** VDP1 draw duration enables "CPU races the draw" and mid-frame register writes, which are the standard raster-effect mechanisms.
- **What it does NOT prove.** `hardware_timing_qualified` stays 0. It proves no boot, no compatibility, no audio accuracy, and no hardware timing. `PROJECT.md` already rules that comparison with another emulator is not hardware truth, so no external oracle closes the gap.

## 4. Cost and risk

- **Largest risk — wrong constants frozen into digests.** Every timing constant becomes a pinned artifact; later hardware evidence forces a labelled model-amendment commit and re-blessing every affected digest. The project has done exactly this once for the profile-6 cycle tuple and labelled the result provisional (`docs/qualification.md:1437-1506`); that precedent is this route's honest ceiling.
- **Second risk — profile churn or an unconsumed profile.** The one-way profile rule means a cycle model must be a new profile plus `time_model_version` 2. Then "strengthens every later device claim" is false until something uses it; if it instead applies to profiles 1-8, every frozen digest changes.
- **Third risk — raster rescale.** 1,024 ticks/line was chosen so the NTSC 263/224 T0C table stays literal. Cycle time forces ≈1,820 cycles/line and re-derives every profile-6 constant.
- **Code surface.** ≈1,200-2,000 lines on 7,909 (15-25%): per-form cycle table, cache arrays + CCR + alias/purge, region wait table, 4-channel DMA, exception routing, and a scheduler rework from "one attempt per tick" to "advance N cycles, then fire due events by `(time, priority, sequence)`".
- **Oracle design.** Manual-table transcription checks + internal invariants (monotone time, no event missed, exact budget) + mutant ladder. All prove the model matches itself.
- **Phase count and gate.** 5-6 phases. Per-cycle work in the hot loop likely costs 2-5x on timing tests against the 61-test / 300 s headless gate; the bound must be re-measured before it is claimed.

## 5. Strongest case against

This is the only candidate whose central artifact cannot be falsified by any evidence the project is permitted to obtain. The manual supplies minimums plus a contention caveat; miss penalty and board wait states are board facts the manuals do not state; same-cycle cross-device ordering is undocumented. The milestone would therefore freeze a plausible model into digests, raise the cost of being wrong later, and still report `hardware_timing_qualified` 0. It also delivers nothing visible — no pixels, no sound, no playable content — in a project that already spent v1.4-v1.6 on invisible foundations and declined the native evidence that would have made them visible. The near-term alternatives (command list, 8bpp, NBG1, observability CLI) have real oracles and visible output. If the real goal is "strengthen later device claims", the cheaper first step is to write the same-cycle order contract and the timing *questions* as documentation inside a route that has an oracle.

## 6. Ratings

| Dimension | Score | Basis |
|---|---|---|
| Value | 4 | Every device claim inherits from it; unblocks audio, boot and draw-overlap. Consistent with `rolling-priorities.md` (4/2/4). |
| Verifiability | 2 | Manual tables are transcribable; the numbers that dominate real timing are `[U]`; no hardware oracle is authorized. |
| Risk | 4 | Highest code surface of any candidate; digest churn or a dead-end profile; a wrong model is harder to find than a missing one. |

## 7. What would have to be true

- A primary source or authorized measurement pins **per-region wait states and cache-miss cost** — not just base cycles.
- The model lands as a **new profile + `time_model_version` 2** with profiles 1-8 digests untouched, and a test proves the old digests did not move.
- A **named consumer in the same or next milestone** (68K audio lattice, VDP1 draw duration, or boot waits) actually reads the new clock; otherwise it is foundation with no user.
- The owner accepts that the deliverable is a **labelled model, not accuracy**, and that `hardware_timing_qualified` stays 0.
- The headless gate can absorb the added per-cycle work without breaking 300 s, measured not assumed.

## 8. Sketch phase shape

1. **Timing research gate** — transcribe the SH-2 cycle table, cache structure, SCU DMA arbitration and address-error vectors; label every constant `[S]/[I]/[U]`; freeze the model identity and version 2. Docs only.
2. **Cycle accounting core** — per-form base cycles, load-use and MA rules, cycle budget in `vs_instance_advance`, new profile only; invariant tests (monotone time, no missed event, exact budget).
3. **Cache and bus model** — 4 KB 4-way 16-byte-line cache, CCR, cache-through partitions, region wait table; `0x06`/`0x26` alias, self-modifying-code and purge tests.
4. **SCU DMA** — 4 channels, direct/indirect, longword transfer with byte edges, the four documented arbitration rules, modeled duration, CPU-progress-during-DMA test.
5. **Address errors and same-cycle order** — route misaligned/range faults to `VBR+0x24`, publish `(time, level, sequence)` ordering, before/on/after boundary tests.
6. **Proof and closure** — independent oracle from the manual tables, mutant ladder, two-process replay, qualification record stating explicitly that timing remains hardware-unqualified.
