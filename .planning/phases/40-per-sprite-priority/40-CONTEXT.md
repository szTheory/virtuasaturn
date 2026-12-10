# Phase 40: Per-sprite priority - Context

**Gathered:** 2026-12-10
**Status:** Ready for planning

<domain>
## Phase Boundary

Profile 9 reads per-sprite priority from the sprite data and composes each sprite against NBG0 per pixel, so one frame can place a sprite above and another below the background. `SPTYPE` admits types 0 and 1 with their documented PR bit positions; `PRISA`-`PRISD` admit their two 3-bit fields; the sprite's PR value selects one of the eight priority fields; the selected priority is compared per pixel against NBG0's `PRINA` (larger wins, equal gives the sprite the tie, priority 0 is transparent). Literal frames pin one sprite above and one below NBG0, a tie, and a priority-0 case. Profiles 1-8 keep their frozen priority behavior and preservation digests. This phase covers PRS-01..04. The guest/oracle is Phase 41; proof is Phase 42.

</domain>

<decisions>
## Implementation Decisions

### SPTYPE and PR extraction (from 38-GATE.md rows 1-5, 16)
- `SPTYPE` is the VDP2 `SPCTL` field: types 0 and 1 are admitted; types 2-F fault before publication. Profiles 1-8 keep the existing `SPCTL=0x0000` admission. — **Reversibility:** reversible — profile-gated internal check.
- Type 0 carries `PR1-PR0` in sprite-data bits 15-14; type 1 carries `PR2-PR0` in bits 15-13; missing high-order bits read 0. — **Reversibility:** reversible — pinned by gate rows 1-3.
- `PR2-PR0` select the eight priority fields: 000 → `PRISA` bits 2-0, 001 → `PRISA` bits 10-8, 010 → `PRISB` bits 2-0, 011 → `PRISB` bits 10-8, 100 → `PRISC` bits 2-0, 101 → `PRISC` bits 10-8, 110 → `PRISD` bits 2-0, 111 → `PRISD` bits 10-8. — **Reversibility:** reversible — pinned by gate row 5.

### Composition
- The selected 3-bit priority is compared per pixel against NBG0's `PRINA`: the larger value wins, an equal priority gives the sprite the tie, and priority 0 is transparent. — **Reversibility:** reversible — pinned by gate row 16.
- The selected priority field is read live at each composition pixel, matching profile 8's live `PRISA` read; `SPTYPE` is latched at the trigger with the rest of the admitted frame state. — **Reversibility:** reversible — internal model policy.
- Profiles 1-8 keep their exact frozen priority behavior and `0x13d34bad` digest; every new branch is gated on `is_command_profile`. — **Reversibility:** reversible — profile-gated.

### Model-policy PR carrier (research refinement)
- The model's profile-9 surface word keeps the profile-8 construction `(CMDCOLR & 0xFFF0) | code`. Profile 9 widens CMDCOLR admission to admit bits 15-13 as the PR field (union mask `0x180F`), refusing CC bits 12-11 and low bits 3-0. This is **model policy**: the model does not retain a separate sprite-data word, so it repurposes the surface word's high bits as the PR carrier. It is not a claim that hardware `CMDCOLR` carries priority; gate row 17 stands, and profile 8's `CMDCOLR` mask is unchanged. The public docs must state the carrier as model policy. — **Reversibility:** reversible — profile-9 admission and docs, within the approved scope's "profile 9 changes the profile-8 surface reading".

### Tests and query
- Literal frames pin one sprite above and one below NBG0 in the same frame, a tie, and a priority-0 case; extend `tests/command_profile_contract.c` so the 62-test count does not cascade. — **Reversibility:** reversible — test layout.
- The profile-9 query's `sptype_*`/`pr_*`/`priority_*` fields are the already-declared target contract; Phase 40 implements them and updates the comment from "target" to "implemented in Phase 40". No new public struct or field. — **Reversibility:** reversible — comment-only contract update.

### Decided autonomously
- [SPTYPE admission] Q: "Which types are admitted?" → Selected: "SPCTL SPTYPE 0 and 1 only; types 2-F fault; profiles 1-8 keep SPCTL=0x0000" — profile-gated internal check.
- [PR extraction] Q: "Where are the priority bits?" → Selected: "Type 0 = bits 15-14; Type 1 = bits 15-13; missing bits read 0" — pinned by gate rows 1-3.
- [Register selection] Q: "How is PR mapped?" → Selected: "PR index 0-7 to the PRISA-PRISD fields per gate row 5" — pinned by gate row 5.
- [Composition] Q: "How is priority compared?" → Selected: "Selected field vs NBG0 PRINA per pixel; larger wins; tie to sprite; 0 transparent" — pinned by gate row 16.
- [Sampling] Q: "Live or latched field?" → Selected: "Read the selected field live per pixel, matching profile 8; latch SPTYPE at the trigger" — internal model policy.
- [Preservation/tests] Q: "How are profiles 1-8 and frames covered?" → Selected: "Profiles 1-8 frozen; literal above/below/tie/zero frames; extend command_profile_contract" — test layout.

### Claude's Discretion
Exact helper names, the PR-extraction structure, the literal scene arrangement and the test case layout are at Claude's discretion. Reuse the existing profile-8 compositor and `tests/command_profile_contract.c` patterns; do not invent a framework.

</decisions>

<code_context>
## Existing Code Insights

### Reusable Assets
- `src/core.c` profile-8 compositor (`sprite_priority = vdp2_register_word(m, 0x0f0U) & 7U`, per-pixel comparison), `graphics_prina`, the raw indexed surface word, `is_command_profile`; `src/vdp2.c` register read.
- `include/virtuasaturn/core.h` `vs_vdp1_command_profile_info` (priority fields already declared), `vs_guest_fault_kind`.
- `tests/command_profile_contract.c` (17 cases, launcher/harness).

### Established Patterns
- Profile-gated additive changes; literal frames; non-vacuous controls; preservation digests; headless-only; no bound raise.

### Integration Points
- `src/core.c` admission (`expected_spctl`), compositor, `graphics_prina`; `src/vdp2.c` register read; `include/virtuasaturn/core.h` query comment; `tests/command_profile_contract.c`; `docs/graphics-profile.md`/`docs/api-contract.md`.

</code_context>

<specifics>
## Specific Ideas

The gate rows 1-5 and 16 are the only source for the PR bit positions, register mapping, and comparison rule. `CMDCOLR` carries no priority field and stays unchanged. Priority 0 is transparent; the larger 3-bit value wins; an equal priority gives the sprite the tie. The literal frames use the same coordinates with `SPTYPE` 0 and 1 and different PR fields.

</specifics>

<deferred>
## Deferred Ideas

8bpp/256-colour sprites, call/return and skip-call/skip-return, sprite-vs-sprite priority (not a hardware field), NBG1, the timing model, boot Tier 0, the LibFuturo adapter, host breadth, native/AppKit, audio in profile 9, any new dependency, and any bound raise.

</deferred>
