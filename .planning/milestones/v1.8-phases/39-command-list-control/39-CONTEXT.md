# Phase 39: Command-list control - Context

**Gathered:** 2026-12-10
**Status:** Ready for planning

<domain>
## Phase Boundary

Profile 9 executes the VDP1 command record's JP control flow: jump next, jump assign, skip-next and skip-assign from `CMDCTRL` bits 14-12. `CMDLINK` is a VRAM address divided by 8 on a 32-byte boundary; every jump target is validated before any fetch; the next command address is computed at record decode, not at pixel finish; a bad target and list exhaustion are distinct typed faults; the 4,096-fetched-word cap is the sole enforced list bound and is model policy. Profiles 1-8 keep the flat single-list END behavior and their preservation digests. This phase covers CMD-02, CMD-03 and CMD-04. Per-sprite priority is Phase 40; the guest/oracle is Phase 41; proof is Phase 42.

</domain>

<decisions>
## Implementation Decisions

### Command-record semantics (from 38-GATE.md rows 6-13; do not re-open)
- Jump next (000): process the current record, then advance to current + 0x20; `CMDLINK` ignored.
- Jump assign (001): process the current record, then jump to `CMDLINK`; `CMDLINK` supplies the next record address.
- Skip-next (100): do not process the current record; end this table read and advance to current + 0x20; `CMDLINK` ignored.
- Skip-assign (101): do not process the current record; jump to `CMDLINK`.
- `CMDLINK` is the 16-bit field at record + 0x02; its value is a VRAM address / 8; the target is 0x20-aligned (low 2 bits zero) and at most `0x7FFE0`.
- The record is 32 bytes; `CMDCTRL` is +0x00, `CMDLINK` +0x02, `CMDCOLR` +0x06.

### Advance and validation
- The next command address is computed at record decode into a `next_command_address` field; `finish_sprite_pixel` uses it for profile 9. Profiles 1-8 keep the unconditional `command_address += 32` flat advance. — **Reversibility:** reversible — internal field, profile-gated.
- Before any fetch, a profile-9 jump target is validated: `CMDLINK * 8` is 32-byte aligned and at most `0x7FFE0`, and the 16-word record fetch fits inside the `vdp1_vram` array. A failure raises the link-target fault without reading VRAM. — **Reversibility:** reversible — local check, profile-gated.
- The 4,096-fetched-word cap remains the sole enforced list bound and is documented as model policy; `command_records` stays reported work info, never an independent bound. — **Reversibility:** reversible — reporting only.

### Fault taxonomy
- Append two public `vs_guest_fault_kind` values, `VS_GUEST_FAULT_GRAPHICS_LINK_TARGET` (bad or out-of-range jump target) and `VS_GUEST_FAULT_GRAPHICS_LIST_EXHAUSTED` (4,096-word cap reached), at the **end** of the enum after `VS_GUEST_FAULT_CRAM_UNSUPPORTED`, so every existing numeric value stays unchanged; the two are named in the graphics family. — **Reversibility:** one-way — the public fault enum is a published contract; appending at the end preserves existing values and is the owner-approved route.

### Gating and tests
- A new internal `is_command_profile` predicate (profile 9 only) gates the JP decode, target validation and decode-time advance; profiles 1-8 keep their exact behavior. — **Reversibility:** reversible — internal predicate.
- The new cases live in `tests/command_profile_contract.c` or a new `command_list_contract` test, registered and counted; the planner chooses the layout. Profiles 1-7 keep `0x13d34bad`; the profile-6 unknown-id literal and the headless count cascade are updated only if a new test registers. — **Reversibility:** reversible — test layout.

### Decided autonomously
- [JP semantics] Q: "Re-open the gate?" → Selected: "No — use 38-GATE.md rows 6-13 verbatim" — frozen record; edit only with new evidence.
- [Advance rule] Q: "Where is the next address computed?" → Selected: "At record decode into a next_command_address field; finish_sprite_pixel uses it for profile 9, profiles 1-8 keep +=32" — internal field, profile-gated.
- [Target validation] Q: "What is checked before fetch?" → Selected: "CMDLINK*8 32-byte aligned and <= 0x7FFE0; the 16-word fetch fits vdp1_vram" — local check, profile-gated.
- [Bound] Q: "Is the record counter a bound?" → Selected: "No — the 4,096-word cap is the sole enforced bound; the counter stays reported work info" — reporting only.
- [Predicate] Q: "How is the behavior gated?" → Selected: "A new is_command_profile predicate (profile 9 only); profiles 1-8 unchanged" — internal predicate.
- [Tests] Q: "Where do the cases live?" → Selected: "Extend command_profile_contract or add command_list_contract; planner's discretion" — test layout.

### Claude's Discretion
Exact field/helper names, the JP decode structure, the test file layout, and the literal vector arrangement are at Claude's discretion. Reuse the existing `src/core.c` graphics state machine and `tests/command_profile_contract.c` patterns; do not invent a framework.

</decisions>

<code_context>
## Existing Code Insights

### Reusable Assets
- `src/core.c` graphics state machine: `graphics_step` fetch/admit branch (`:1680-1770`), `finish_sprite_pixel` advance (`:1560-1570`), `graphics_fault` (`:1588`), `is_indexed_profile`/`is_tile_profile` predicates (`:119-144`).
- `include/virtuasaturn/core.h` `vs_guest_fault_kind` enum (`:140-166`), `vs_graphics_work_info` (`:275-290`), profile-9 query.
- `tests/command_profile_contract.c` (identity/query/preservation patterns); `tests/profile6_contract.c` unknown-id literal; `tests/qualification_evidence_contract.py` count.

### Established Patterns
- Profile-gated additive changes; append-only public enums; preservation digests; typed faults before publication; headless-only gate; no product bound raise.

### Integration Points
- `src/core.c` fetch/admit branch, `finish_sprite_pixel`, `graphics_fault`, predicates; `include/virtuasaturn/core.h` fault enum and work-info struct; `docs/graphics-profile.md`, `docs/api-contract.md`; `CMakeLists.txt`/`scripts/check.py` if a new test registers.

</code_context>

<specifics>
## Specific Ideas

Use the frozen `38-GATE.md` rows 6-13 as the only source for JP semantics. The four admitted modes are next/assign/skip-next/skip-assign; call/return/skip-call/skip-return stay out with their `[U]` blockers. A jump target is validated before the fetch, so an invalid link can never read outside `vdp1_vram`. The next address is computed at decode, so a jump mid-list is not advanced by the flat 32-byte rule.

</specifics>

<deferred>
## Deferred Ideas

Call/return and skip-call/skip-return (return-target storage unknown), 8bpp sprites, per-sprite priority (Phase 40), the guest/oracle (Phase 41), proof/closure (Phase 42), the timing model, NBG1, boot Tier 0, the LibFuturo adapter, host breadth, native/AppKit, and any new dependency or bound raise.

</deferred>
