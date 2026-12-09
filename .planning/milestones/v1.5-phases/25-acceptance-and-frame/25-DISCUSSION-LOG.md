# Phase 25: Acceptance and frame - Discussion Log

> **Audit trail only.** Do not use as input to planning, research, or execution agents.
> Decisions are captured in CONTEXT.md — this log preserves the alternatives considered.

**Date:** 2026-12-09
**Phase:** 25-acceptance-and-frame
**Areas discussed:** Acceptance point and source selection, Frame and vector, Inhibit and slot rules, Accounting and work query, Verification

---

## Acceptance point and source selection

No user question was asked. All choices were reversible technical decisions.

## Frame and vector

No user question was asked. All choices were reversible technical decisions.

## Inhibit and slot rules

No user question was asked. All choices were reversible technical decisions.

## Accounting and work query

No user question was asked. All choices were reversible technical decisions.

## Verification

No user question was asked. All choices were reversible technical decisions.

## Decided autonomously

[auto] [Acceptance] — Q: "Where is acceptance checked?" → Selected: "Once per tick after vs_scu_tick and before the CPU step; an accepted source skips the CPU step that tick." (reversible technical — one tick-loop branch)
[auto] [Acceptance] — Q: "Which source wins?" → Selected: "Highest level; fixed tie order VBlank-IN, VBlank-OUT, HBlank-IN, Timer 0." (reversible technical — one selection function)
[auto] [Acceptance] — Q: "Which entry primitive?" → Selected: "Existing vs_sh2_enter_interrupt plus a production wrapper; the test seam stays." (reversible technical — additive internal function)
[auto] [Acceptance] — Q: "Does a waiting CPU accept?" → Selected: "No; SLEEP wake is Phase 26." (reversible technical — one predicate)
[auto] [Frame] — Q: "Is the frame rebuilt?" → Selected: "No; reuse vs_core_exception_frame and the existing SR update." (reversible technical — existing primitive)
[auto] [Frame] — Q: "Does RTE change?" → Selected: "No; RTE already reads PC then SR and latches a slot." (reversible technical — existing code)
[auto] [Inhibit] — Q: "Which instructions inhibit?" → Selected: "The existing interrupt_inhibit_next set: delayed-branch slots and the instruction after LDC/STC/LDS/STS." (reversible technical — existing flag)
[auto] [Inhibit] — Q: "Not-taken BT/S and BF/S?" → Selected: "No slot in this model, but still inhibit the following instruction." (reversible technical — existing model policy)
[auto] [Accounting] — Q: "What does acceptance cost?" → Selected: "One tick, zero instructions; the entry tick is not an instruction dispatch." (reversible technical — one accounting branch)
[auto] [IST] — Q: "What clears on acceptance?" → Selected: "Only the taken bit; a simultaneously pending source stays pending." (reversible technical — existing internal function)
[auto] [Query] — Q: "What does the work query report?" → Selected: "accepted[] now; sleep_ticks stays zero until Phase 26." (reversible technical — query population)
[auto] [Verification] — Q: "New test file?" → Selected: "No; extend tests/scu_raster_contract.c and keep the headless count at 44." (reversible technical — test extension)

## Claude's Discretion

None — every question was technical and reversible.

## Deferred Ideas

- SLEEP wake predicate, `terminal_waiting`, accounting and partition invariance — Phase 26.
- Original and compiled-C guests, installed qualification, throughput parity and W4 binding — Phase 27.
