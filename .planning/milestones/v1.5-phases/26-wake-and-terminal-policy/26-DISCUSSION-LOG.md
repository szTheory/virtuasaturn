# Phase 26: Wake and terminal policy - Discussion Log

> **Audit trail only.** Do not use as input to planning, research, or execution agents.
> Decisions are captured in CONTEXT.md — this log preserves the alternatives considered.

**Date:** 2026-12-09
**Phase:** 26-wake-and-terminal-policy
**Areas discussed:** Wake predicate, Wake delivery, Terminal policy and cross-profile, Accounting and query, Partition invariance

---

## Wake predicate

No user question was asked. All choices were reversible technical decisions.

## Wake delivery

No user question was asked. All choices were reversible technical decisions.

## Terminal policy and cross-profile

No user question was asked. All choices were reversible technical decisions.

## Accounting and query

No user question was asked. All choices were reversible technical decisions.

## Partition invariance

No user question was asked. All choices were reversible technical decisions.

## Decided autonomously

[auto] [Wake] — Q: "Where is the predicate?" → Selected: "`vs_scu_wakeable_level` in `src/scu.c`; pending-now or able-later-this-frame above the mask." (reversible technical — one function)
[auto] [Wake] — Q: "How does a sleeping CPU accept?" → Selected: "An internal wake-capable delivery variant; the existing seam keeps its waiting refusal." (reversible technical — additive internal function)
[auto] [Wake] — Q: "What is the saved PC?" → Selected: "The instruction after SLEEP." (reversible technical — existing PC advance)
[auto] [Terminal] — Q: "Does `terminal_waiting` change signature?" → Selected: "No; profile 6 passes the wakeable level, profiles 1-5 keep 0." (reversible technical — one call-site argument)
[auto] [Terminal] — Q: "Mid-phase gate?" → Selected: "Profiles 1-5 digests and existing profile-6 sleep tests pass before wake is enabled." (reversible technical — gate step)
[auto] [Accounting] — Q: "What is counted?" → Selected: "`sleep_ticks` in the work query; wake adds zero ticks." (reversible technical — query population)
[auto] [Partition] — Q: "New test file?" → Selected: "No; extend `tests/scu_raster_contract.c` and keep the headless count at 44." (reversible technical — test extension)

## Claude's Discretion

None — every question was technical and reversible.

## Deferred Ideas

- Original and compiled-C guests, installed qualification, throughput parity and W4 binding — Phase 27.
