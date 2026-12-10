# Phase 39: Command-list control - Discussion Log

> **Audit trail only.** Do not use as input to planning, research, or execution agents.
> Decisions are captured in CONTEXT.md — this log preserves the alternatives considered.

**Date:** 2026-12-10
**Phase:** 39-command-list-control
**Areas discussed:** Fault taxonomy (hard-to-reverse); six reversible technical choices decided autonomously.

---

## Fault taxonomy

| Option | Description | Selected |
|--------|-------------|----------|
| Accept all | Append `VS_GUEST_FAULT_GRAPHICS_LINK_TARGET` and `VS_GUEST_FAULT_GRAPHICS_LIST_EXHAUSTED` at the end of the public enum | ✓ |
| Reuse existing kinds | Use `GRAPHICS_RANGE` for a bad target and `GRAPHICS_LIMIT` for exhaustion | |
| One new kind | Add only the link-target kind; reuse `GRAPHICS_LIMIT` for exhaustion | |
| Discuss deeper | Ask about the fault-model choices one at a time | |

**User's choice:** Accept all.
**Notes:** The recommendation preserves every existing enum value by appending at the end, while CMD-03's "distinct typed faults" is met.

---

## Claude's Discretion

Exact field/helper names, the JP decode structure, the test file layout and the literal vector arrangement were delegated to Claude.

## Decided autonomously

[auto] [JP semantics] — Q: "Re-open the gate?" → Selected: "No — use 38-GATE.md rows 6-13 verbatim" (reversible technical — decided autonomously: frozen record, edit only with new evidence)
[auto] [Advance rule] — Q: "Where is the next address computed?" → Selected: "At record decode into a next_command_address field; finish_sprite_pixel uses it for profile 9, profiles 1-8 keep +=32" (reversible technical — decided autonomously: internal field, profile-gated)
[auto] [Target validation] — Q: "What is checked before fetch?" → Selected: "CMDLINK*8 32-byte aligned and <= 0x7FFE0; the 16-word fetch fits vdp1_vram" (reversible technical — decided autonomously: local check, profile-gated)
[auto] [Bound] — Q: "Is the record counter a bound?" → Selected: "No — the 4,096-word cap is the sole enforced bound; the counter stays reported work info" (reversible technical — decided autonomously: reporting only)
[auto] [Predicate] — Q: "How is the behavior gated?" → Selected: "A new is_command_profile predicate (profile 9 only); profiles 1-8 unchanged" (reversible technical — decided autonomously: internal predicate)
[auto] [Tests] — Q: "Where do the cases live?" → Selected: "Extend command_profile_contract or add command_list_contract; planner's discretion" (reversible technical — decided autonomously: test layout)

## Deferred Ideas

Call/return and skip-call/skip-return, 8bpp sprites, per-sprite priority (Phase 40), the guest/oracle (Phase 41), proof/closure (Phase 42), the timing model, NBG1, boot Tier 0, the LibFuturo adapter, host breadth, native/AppKit, and any new dependency or bound raise.
