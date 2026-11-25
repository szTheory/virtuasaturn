# Phase 16: SCSP PCM slot engine - Discussion Log

> **Audit trail only.** Decisions are in CONTEXT.md.

**Date:** 2026-11-24
**Areas discussed:** access path and faults, slot semantics, gain/mix/API, tests and layout

No question was put to the owner: all costly items are experimental-API decisions within the milestone delegation (AUTONOMY.md), recorded as recommended defaults. One research agent drafted 16-DISCUSS-design.md (21 decisions, adversarial pass, unknowns) from docs/audio-profile.md and the Phase 15 code.

Alternatives considered (details in 16-DISCUSS-design.md): one fault kind per feature vs four coarse kinds (chose four); validate every word at its store vs at KYONEX (chose KYONEX, all-or-nothing) vs at render (rejected: partial frame); live decode vs latch (chose latch); always-retrigger KYONEX (rejected: breaks overlapping cues); Q16 gains for all TL/pan steps vs bits 4-7 only (chose narrow, fault the rest); per-add vs final clamp (chose one final clamp); new API field vs mask bit clear for counted-zero (chose mask bit clear).

## Decided autonomously
See CONTEXT.md "Decided autonomously" (state location, host readability, register read-back, mutation mechanism, guest program authoring, layout, budget, fresh source read).

## Claude's Discretion
Names, layouts, script-player format.

## Deferred Ideas
Q16 gains, fractional pitch, live decode, per-feature fault kinds, active-slot count.
