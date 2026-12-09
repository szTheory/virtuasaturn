# Phase 24: Raster and SCU registers - Discussion Log

> **Audit trail only.** Do not use as input to planning, research, or execution agents.
> Decisions are captured in CONTEXT.md — this log preserves the alternatives considered.

**Date:** 2026-12-08
**Phase:** 24-raster-and-scu-registers
**Areas discussed:** Raster timeline, SCU register window, Public contract, Verification

---

## Raster timeline

No user question was asked. All choices were reversible technical decisions.

## SCU register window

No user question was asked. All choices were reversible technical decisions.

## Public contract

No user question was asked. All choices were reversible technical decisions.

## Verification

No user question was asked. All choices were reversible technical decisions.

## Decided autonomously

[auto] [Raster timeline] — Q: "Where does the raster live?" → Selected: "New `src/scu.c`/`src/scu.h`, called once per tick from `core.c`; CPU entry stays in `sh2.c`." (reversible technical — internal file layout)
[auto] [Raster timeline] — Q: "How is phase derived?" → Selected: "Pure function of ticks since load/reset, with explicit device state in the instance." (reversible technical — internal representation)
[auto] [Raster timeline] — Q: "What is tick 0?" → Selected: "The VBlank-OUT edge; the event fires on the first tick after load/reset." (reversible technical — one phase anchor)
[auto] [Raster timeline] — Q: "How is TVSTAT read?" → Selected: "A shadow word updated each tick; reads are side-effect-free; DISP=0 forces VBLANK=1." (reversible technical — one shadow field)
[auto] [SCU register window] — Q: "What access is admitted?" → Selected: "Longword-only, 4-byte aligned, cache-through; IMS writable, IST read-only; wrong access is a typed fault with no partial commit." (reversible technical — admission policy)
[auto] [SCU register window] — Q: "How are faults typed?" → Selected: "Add `VS_GUEST_FAULT_SCU_*` values at the end of the public enum." (reversible technical — additive enum)
[auto] [SCU register window] — Q: "How are unimplemented IMS bits handled?" → Selected: "Preserve the 0x0000BFFF reset; bit 14 never fires; clearing an unimplemented bit is refused." (reversible technical — one mask constant)
[auto] [SCU register window] — Q: "Is the mask-change clear modeled?" → Selected: "Yes, per ST-162-R1: an IMS write also writes its value to IST." (reversible technical — model behavior)
[auto] [Public contract] — Q: "What query surface is added?" → Selected: "`vs_raster_profile_get` and `vs_instance_interrupt_work_get`; existing structs unchanged." (reversible technical — additive API)
[auto] [Public contract] — Q: "What metadata changes?" → Selected: "`interrupts_available=1`, `hardware_timing_qualified=0`, name unchanged, machine string updated." (reversible technical — capability booleans)
[auto] [Public contract] — Q: "What is in the not-modelled mask?" → Selected: "Slave CPU, NMI, SMPC, SCU DMA and sprite-end." (reversible technical — mask bits)
[auto] [Public contract] — Q: "What is the profile-6 reset SR?" → Selected: "`0xF0` (source mask 15), with the two reset assertions and API contract updated." (reversible technical — one model default)
[auto] [Verification] — Q: "What test vehicle?" → Selected: "One new `tests/scu_raster_contract.c` plus `profile6_contract.c` metadata updates; no new fixture builder." (reversible technical — test registration)
[auto] [Verification] — Q: "How are gate literals updated?" → Selected: "Update `check.py` sets and both `len(HEADLESS)==43` literals; no bound raised." (reversible technical — deliberate literal update)
[auto] [Verification] — Q: "Which debt folds here?" → Selected: "W5, W6, W7 here; W4 to Phase 27; WR-01 deferred with its existing trigger." (reversible technical — documentation)

## Claude's Discretion

None — every question was technical and reversible.

## Deferred Ideas

- Acceptance, vectors, stacked frame, inhibit/slot rules and RTE resume — Phase 25.
- SLEEP wake predicate, `terminal_waiting`, accounting and partition invariance — Phase 26.
- Original and compiled-C guests, installed qualification, throughput parity and W4 binding — Phase 27.
