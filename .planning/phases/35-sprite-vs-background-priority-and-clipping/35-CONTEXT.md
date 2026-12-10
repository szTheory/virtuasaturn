# Phase 35: Sprite-vs-background priority and clipping - Context

**Gathered:** 2026-12-10
**Status:** Ready for planning
**Mode:** Autonomous smart discuss after the Phase 34 gate

<domain>
## Phase Boundary

Composition compares sprite and NBG0 priority per pixel, distinguishes opaque black from transparent, and clips profile-8 coordinates instead of faulting. This phase covers PRI-01..04. The guest/oracle is Phase 36; proof is Phase 37.

</domain>

<decisions>
## Implementation Decisions

### Priority (from 34-GATE.md and 34-RESEARCH.md)
- `PRINA` (NBG0 priority, `1800F8` bits 2-0) admits 0-7 for profile 8; `PRISA` (sprite register 0) stays fixed at 2; priority 0 is transparent.
- The comparator is per pixel: the larger 3-bit priority wins; at equal priority the sprite wins (VDP2 Table 11.1: Sprite > RBG0 > NBG0 > ...); transparent pixels fall through.
- Sprite opacity is `code != 0` in the raw word (profile 8); NBG0 opacity is the internal tile bit-15 marker. Opaque black (`CRAM[...] = 0x0000`) is opaque, not transparent.
- Literal frames: `PRINA=0` (NBG0 transparent), `1` (sprite above), `2` (tie; sprite wins), `3` (NBG0 above), all at fixed `PRISA=2` and the same coordinates, including an opaque-black case.
- Profiles 1-7 keep the fixed sprite-over-background order and their exact digests.

### Clipping
- Profile 8 clips sprite coordinates to the 512x256 drawing surface (0..511 x 0..255); negative or over-surface coordinates are clipped, not faulted, with no out-of-bounds writes.
- Profiles 1-7 keep the existing typed out-of-surface fault.
- Clipping is system clipping to the model-policy drawing area; user clipping (`Clip=1`/`Cmod`) and `Pclp=1` remain deferred.

### Claude's Discretion
Exact helper names, comparator structure, test file layout and the literal scene arrangement are at Claude's discretion. Reuse the existing profile-8 compositor and `sprite_profile_contract` patterns; do not invent a framework.

</decisions>

<code_context>
## Existing Code Insights

### Reusable Assets
- `src/core.c` profile-8 compositor (`CRAM[((word>>4)&0x7F)*16+(word&0xF)]`), tile marked render, admission/draw; `tests/sprite_profile_contract.c` (17 cases); `src/vdp2.c/.h`; `include/virtuasaturn/core.h` query.

### Established Patterns
- Profile-gated additive changes; literal oracles; non-vacuous controls; preservation digests; headless-only; no product bound raise.

### Integration Points
- `src/core.c` compositor and admission; `src/vdp2.c/.h` tile marker; `tests/sprite_profile_contract.c`; `docs/graphics-profile.md`, `docs/api-contract.md`, `docs/qualification.md`; `CMakeLists.txt`/`scripts/check.py` if the count changes.

</code_context>

<specifics>
## Specific Ideas

The priority/tie facts are already pinned in `34-GATE.md` (Table 11.1, `p11_10`) and `34-RESEARCH.md`. The opaque-black mechanism is the internal tile bit-15 marker. The comparator is the Phase 35 payoff; do not re-open the gate.

</specifics>

<deferred>
## Deferred Ideas

Per-sprite priority-register selection (`PRISB`-`PRISD`), sprite-vs-sprite priority, user clipping (`Clip=1`/`Cmod`), `Pclp=1`, command-list control, 8bpp, NBG1/rotation, native/AppKit, and any new dependency remain deferred.

</deferred>
