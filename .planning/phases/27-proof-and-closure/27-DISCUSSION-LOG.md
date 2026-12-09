# Phase 27: Proof and closure - Discussion Log

> **Audit trail only.** Do not use as input to planning, research, or execution agents.
> Decisions are captured in CONTEXT.md — this log preserves the alternatives considered.

**Date:** 2026-12-09
**Phase:** 27-proof-and-closure
**Areas discussed:** Original assembly guest, Compiled-C guest, Installed consumer and identities, Mutants, Throughput and API closure, Verification

---

## Original assembly guest

No user question was asked. All choices were reversible technical decisions.

## Compiled-C guest

No user question was asked. All choices were reversible technical decisions.

## Installed consumer and identities

No user question was asked. All choices were reversible technical decisions.

## Mutants

No user question was asked. All choices were reversible technical decisions.

## Throughput and API closure

No user question was asked. All choices were reversible technical decisions or already owner-approved scope.

## Verification

No user question was asked. All choices were reversible technical decisions.

## Decided autonomously

[auto] [Guest] — Q: "New fixture or reuse?" → Selected: "New `tests/fixtures/profile6-interrupt/` with original `program.s` and `expected.json`." (reversible technical — new test fixture)
[auto] [Guest] — Q: "Which runner?" → Selected: "A C contract in <=4096-tick chunks; the public runner only for fragments." (reversible technical — test vehicle)
[auto] [Guest] — Q: "Which builder?" → Selected: "The kernels builder or a new bounded script; not the 55,000 B tracer builder." (reversible technical — build script choice)
[auto] [Compiled-C] — Q: "Required or additive?" → Selected: "Additive; the assembly guest is required." (reversible technical — oracle fallback)
[auto] [Installed] — Q: "Native or headless?" → Selected: "Headless `--no-native`; re-record the bound identities." (reversible technical — authority boundary)
[auto] [Mutants] — Q: "How are the twelve implemented?" → Selected: "A bounded mutation runner plus in-contract sensitivity assertions where cheaper." (reversible technical — test harness)
[auto] [Count] — Q: "Keep 44?" → Selected: "May rise; update the gate literals deliberately; no bound raised." (reversible technical — deliberate count update)
[auto] [Throughput] — Q: "Before/after source?" → Selected: "Phase 23 baseline vs the final source; identical output digests; no speed claim." (reversible technical — measurement)
[auto] [API] — Q: "Does the name change?" → Selected: "No; resolve the feature condition only." (owner-approved one-way name; feature condition is the milestone exit)

## Claude's Discretion

None — every question was technical or already owner-approved.

## Deferred Ideas

- Native/AppKit authority, hardware timing, retail/firmware boot and audio remain unobserved.
- WR-01 remains deferred with its trigger.
