# Phase 38: Research gate, contract truth-up and profile 9 identity - Discussion Log

> **Audit trail only.** Do not use as input to planning, research, or execution agents.
> Decisions are captured in CONTEXT.md — this log preserves the alternatives considered.

**Date:** 2026-12-10
**Phase:** 38-research-gate-contract-truth-up-and-profile-9-identity
**Areas discussed:** Profile 9 public identity (hard-to-reverse); thirteen reversible technical choices decided autonomously.

---

## Profile 9 public identity

| Option | Description | Selected |
|--------|-------------|----------|
| Accept all | Name `direct-load-sh2-command-priority-provisional`; new additive `vs_vdp1_command_profile_get`; profile-8 sprite query unchanged | ✓ |
| Change the name | Keep the additive query; choose another name string | |
| Change the query shape | Keep the name; extend the sprite query to profile 9 or go name-only | |
| Discuss deeper | Ask about the public-identity choices one at a time | |

**User's choice:** Accept all.
**Notes:** The recommendation carried a one-way public-contract rationale for the enum value, name string and new query.

---

## Claude's Discretion

Exact gate-record field order, helper names, test file layout, literal vector arrangement and the precise CTest isolation mechanism were delegated to Claude.

## Decided autonomously

[auto] [Gate record] — Q: "Where does the gate record live?" → Selected: "`38-GATE.md` in the phase dir with a decision table" (reversible technical — decided autonomously: planning artifact, edit in place)
[auto] [Gate record] — Q: "Which evidence labels?" → Selected: "`[S]/[O]/[I]/[U]` plus explicit model policy, matching the scope memos" (reversible technical — decided autonomously: internal convention)
[auto] [Gate record] — Q: "Re-read or reuse the research?" → Selected: "Re-read the cited pages for the five key facts; reuse today's memo for the rest" (reversible technical — decided autonomously: planning record only)
[auto] [Gate record] — Q: "What is the gate exit condition?" → Selected: "Every BND-01 fact cited or labelled; 8bpp and call/return out with named blockers; remaining `[U]` labelled" (reversible technical — decided autonomously: planning record only)
[auto] [Truth-up] — Q: "How far do the header comment edits go?" → Selected: "Correct every public comment that omits/misstates profiles 7/8; append-only otherwise" (reversible technical — decided autonomously: comments only)
[auto] [Truth-up] — Q: "README test count?" → Selected: "Update 57 to the actual headless count once new tests register" (reversible technical — decided autonomously: doc literal)
[auto] [Truth-up] — Q: "Qualification `--frame` profile list?" → Selected: "Match the CLI (`5|6|7`); record profile 8 not admitted" (reversible technical — decided autonomously: doc)
[auto] [Truth-up] — Q: "API contract update timing?" → Selected: "Add profile-9 rows with the new query; no retroactive profile-8 change" (reversible technical — decided autonomously: doc)
[auto] [Sanitizer] — Q: "How is the load sensitivity measured?" → Selected: "Record per-test elapsed under the existing sanitizer gate; identify the load trigger" (reversible technical — decided autonomously: observation only)
[auto] [Sanitizer] — Q: "How is it isolated?" → Selected: "If reproducible, minimum CTest isolation without raising 58 s; else record the exact trigger" (reversible technical — decided autonomously: local config)
[auto] [Timing docs] — Q: "Where do the ordering contract and timing questions go?" → Selected: "Docs-only section in `docs/qualification.md`: fixed loop order as model policy plus `[U]` cross-device questions" (reversible technical — decided autonomously: doc)
[auto] [Identity mechanics] — Q: "How does profile 9 inherit?" → Selected: "Profile 9 inherits profile 8; extend the predicates and add one gate for new behavior" (reversible technical — decided autonomously: internal naming)
[auto] [Preservation] — Q: "What happens to the digest and literals?" → Selected: "Keep `0x13d34bad` for profiles 1-7; profile-6 unknown-id 9→10; update the count literal" (reversible technical — decided autonomously: test literals)

## Deferred Ideas

8bpp/256-colour sprites, call/return and skip-call/skip-return, sprite-vs-sprite priority, NBG1, the timing model, boot Tier 0, the LibFuturo adapter, host breadth, native/AppKit, audio in profile 9, any new dependency, and any bound raise.
