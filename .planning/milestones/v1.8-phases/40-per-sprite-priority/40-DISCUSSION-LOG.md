# Phase 40: Per-sprite priority - Discussion Log

> **Audit trail only.** Do not use as input to planning, research, or execution agents.
> Decisions are captured in CONTEXT.md — this log preserves the alternatives considered.

**Date:** 2026-12-10
**Phase:** 40-per-sprite-priority
**Areas discussed:** Six reversible technical choices decided autonomously; no hard-to-reverse or preference question.

---

## Claude's Discretion

Exact helper names, the PR-extraction structure, the literal scene arrangement and the test case layout were delegated to Claude.

## Decided autonomously

[auto] [SPTYPE admission] — Q: "Which types are admitted?" → Selected: "SPCTL SPTYPE 0 and 1 only; types 2-F fault; profiles 1-8 keep SPCTL=0x0000" (reversible technical — decided autonomously: profile-gated internal check)
[auto] [PR extraction] — Q: "Where are the priority bits?" → Selected: "Type 0 = bits 15-14; Type 1 = bits 15-13; missing bits read 0" (reversible technical — decided autonomously: pinned by gate rows 1-3)
[auto] [Register selection] — Q: "How is PR mapped?" → Selected: "PR index 0-7 to the PRISA-PRISD fields per gate row 5" (reversible technical — decided autonomously: pinned by gate row 5)
[auto] [Composition] — Q: "How is priority compared?" → Selected: "Selected field vs NBG0 PRINA per pixel; larger wins; tie to sprite; 0 transparent" (reversible technical — decided autonomously: pinned by gate row 16)
[auto] [Sampling] — Q: "Live or latched field?" → Selected: "Read the selected field live per pixel, matching profile 8; latch SPTYPE at the trigger" (reversible technical — decided autonomously: internal model policy)
[auto] [Preservation/tests] — Q: "How are profiles 1-8 and frames covered?" → Selected: "Profiles 1-8 frozen; literal above/below/tie/zero frames; extend command_profile_contract" (reversible technical — decided autonomously: test layout)

## Deferred Ideas

8bpp/256-colour sprites, call/return and skip-call/skip-return, sprite-vs-sprite priority, NBG1, the timing model, boot Tier 0, the LibFuturo adapter, host breadth, native/AppKit, audio in profile 9, any new dependency, and any bound raise.
