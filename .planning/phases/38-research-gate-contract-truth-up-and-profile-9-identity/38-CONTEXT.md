# Phase 38: Research gate, contract truth-up and profile 9 identity - Context

**Gathered:** 2026-12-10
**Status:** Ready for planning

<domain>
## Phase Boundary

This phase freezes the command-record and priority facts before any oracle or requirement hardens around them; lands the owed no-behavior-change contract truth-up; measures and isolates (or exactly records) the sanitizer load sensitivity on `original_graphics_game_contract`; records the same-cycle ordering contract and open timing questions as documentation only; and adds profile 9 as an append-only public identity built on profile 8. Command-list behavior is Phase 39; per-sprite priority behavior is Phase 40; the original guest/oracle is Phase 41; proof and closure is Phase 42. This phase covers BND-01..04 and CMD-01.

</domain>

<decisions>
## Implementation Decisions

### Research gate record
- The gate record is `${phase_dir}/38-GATE.md` with a fact table: each BND-01 fact gets a value, a label (`[S]` explicit in a cited source, `[O]` repo observation, `[I]` inference/model policy, `[U]` unknown), and an exact page/table reference. Bounds that are project policy are labelled "model policy" explicitly. — **Reversibility:** reversible — planning artifact.
- Re-read the cited manual pages for the five key facts (`SPTYPE` types 0/1 and PR positions, `PRISA`-`PRISD` 3-bit fields, JP bits 14-12, `CMDLINK` address/8 target rule, priority tie order); reuse the 2026-12-10 scope memo for supporting detail. Dated research is rechecked before it becomes a requirement or support claim (AGENTS.md). — **Reversibility:** reversible — planning record.
- Gate exit condition: every BND-01 fact is cited or labelled model policy; 8bpp and call/return are recorded out with their blockers named; every remaining `[U]` is labelled before any oracle freezes. — **Reversibility:** reversible — planning record.

### Contract truth-up (no behavior change)
- Correct every public header comment that omits or misstates profiles 7 and 8; no struct, enum or signature change beyond appending profile 9. — **Reversibility:** reversible — comments only.
- README test count moves from 57 to the actual headless count once Phase 38 tests register; update the literal once, deliberately. — **Reversibility:** reversible — doc literal.
- Qualification `--frame` profile list changes from `6|7` to match the CLI (`5|6|7`), and records that profile 8 is not admitted. — **Reversibility:** reversible — doc.
- `docs/api-contract.md` gains profile-9 rows when the enum and query land; no retroactive change to the profile-8 contract. — **Reversibility:** reversible — doc.

### Sanitizer load sensitivity
- Measure `original_graphics_game_contract` per-test elapsed under the existing sanitizer gate and identify whether the overrun is parallel CTest load. — **Reversibility:** reversible — observation only.
- If a reproducible trigger exists, apply the minimum CTest isolation (serial or resource-lock) without raising the 58 s canonical deadline; otherwise record the exact trigger and leave scheduling unchanged. — **Reversibility:** reversible — local config.
- No time, size or tick bound is raised: 300 s headless and 58 s canonical stay fixed; a timeout is a failure, not a bound change. — **Reversibility:** reversible — constraint.

### Docs-only same-cycle ordering contract
- Add the fixed loop order (input → SCU transfer → raster → delivery → CPU → audio) as model policy and list the open cross-device same-cycle ordering questions as `[U]` in a docs-only section of `docs/qualification.md`. No behavior change. — **Reversibility:** reversible — doc.

### Profile 9 public identity
- Name: `direct-load-sh2-command-priority-provisional`; enum `VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY = 9`; built on profile 8. — **Reversibility:** one-way — the enum value and name string are a published identity; changing them later breaks consumers and preservation records.
- Query: new additive `vs_vdp1_command_profile_info` + `vs_vdp1_command_profile_get(vs_profile_id, vs_vdp1_command_profile_info *)`, profile 9 only; `vs_vdp1_sprite_profile_get` stays profile-8-only. — **Reversibility:** one-way — a public API addition and its profile gate become a contract.
- Inheritance: profile 9 satisfies `is_sh2_profile`, `is_tile_profile` and `is_indexed_profile`; a new command-profile predicate gates the Phase 39/40 behavior. The profile-6 unknown-id literal moves 9 → 10; the profiles 1-7 preservation digest stays `0x13d34bad`. — **Reversibility:** reversible — internal predicates and test literals.

### Decided autonomously
- [Gate record] Q: "Where does the gate record live?" → Selected: "`38-GATE.md` in the phase dir with a decision table" — planning artifact, edit in place.
- [Gate record] Q: "Which evidence labels?" → Selected: "`[S]/[O]/[I]/[U]` plus explicit model policy, matching the scope memos" — internal convention.
- [Gate record] Q: "Re-read or reuse the research?" → Selected: "Re-read the cited pages for the five key facts; reuse today's memo for the rest" — planning record only.
- [Gate record] Q: "What is the gate exit condition?" → Selected: "Every BND-01 fact cited or labelled; 8bpp and call/return out with named blockers; remaining `[U]` labelled" — planning record only.
- [Truth-up] Q: "How far do the header comment edits go?" → Selected: "Correct every public comment that omits/misstates profiles 7/8; append-only otherwise" — comments only.
- [Truth-up] Q: "README test count?" → Selected: "Update 57 to the actual headless count once new tests register" — doc literal.
- [Truth-up] Q: "Qualification `--frame` profile list?" → Selected: "Match the CLI (`5|6|7`); record profile 8 not admitted" — doc.
- [Truth-up] Q: "API contract update timing?" → Selected: "Add profile-9 rows with the new query; no retroactive profile-8 change" — doc.
- [Sanitizer] Q: "How is the load sensitivity measured?" → Selected: "Record per-test elapsed under the existing sanitizer gate; identify the load trigger" — observation only.
- [Sanitizer] Q: "How is it isolated?" → Selected: "If reproducible, minimum CTest isolation without raising 58 s; else record the exact trigger" — local config.
- [Timing docs] Q: "Where do the ordering contract and timing questions go?" → Selected: "Docs-only section in `docs/qualification.md`: fixed loop order as model policy plus `[U]` cross-device questions" — doc.
- [Identity mechanics] Q: "How does profile 9 inherit?" → Selected: "Profile 9 inherits profile 8; extend the predicates and add one gate for new behavior" — internal naming.
- [Preservation] Q: "What happens to the digest and literals?" → Selected: "Keep `0x13d34bad` for profiles 1-7; profile-6 unknown-id 9→10; update the count literal" — test literals.

### Claude's Discretion
Exact gate-record field order, helper names, test file layout, the literal vector arrangement, and the precise CTest isolation mechanism are at Claude's discretion. Reuse the existing `src/core.c` predicates, `tests/profile6_contract.c` preservation pattern and `tests/qualification_evidence_contract.py` count check; do not invent a framework.

</decisions>

<code_context>
## Existing Code Insights

### Reusable Assets
- `src/core.c` profile predicates (`is_sh2_profile`, `is_tile_profile`, `is_indexed_profile`), profile name switch (`:708`), VDP1 fetch/admission/draw/composition (`:1560-1750`), `vdp2_register_word` priority read.
- `include/virtuasaturn/core.h` profile enum (`:216-233`) and the existing profile-8 sprite query (`:484-489`).
- `tests/profile6_contract.c` unknown-id literal (`p6_unknown_ids`, id 9); `tests/sprite_profile_contract.c` preservation digest (`0x13d34bad`); `tests/qualification_evidence_contract.py` HEADLESS count 61; `scripts/check.py` headless/sanitizer stage selection.

### Established Patterns
- Profile-gated additive changes; append-only enum; preservation digests; typed faults before publication; headless-only gate; no product bound raise; research gate before oracle freeze.

### Integration Points
- `src/core.c` predicates and profile name; `include/virtuasaturn/core.h` enum and query declarations; `src/headless.c` `--frame` profile usage (`:1163`, `:1957`); `docs/api-contract.md`, `docs/qualification.md`, `docs/graphics-profile.md`, `README.md`; `CMakeLists.txt` test registration and timeouts; `tests/qualification_evidence_contract.py` count.

</code_context>

<specifics>
## Specific Ideas

The gate record must pin the exact facts the v1.8 scope synthesis already cites — `SPTYPE` Type 0 = PR1-PR0 at bits 15-14, Type 1 = PR2-PR0 at bits 15-13; `PRISA` `1800F0H` / `PRISB` `F2` / `PRISC` `F4` / `PRISD` `F6`, two 3-bit fields at bits 2-0 and 10-8; JP bits 14-12; `CMDLINK` = VRAM address/8, 32-byte aligned, at most `0x7FFE0`; priority 0 transparent, larger wins, tie to the sprite. The profile-8 `CMDCOLR` mask stays unchanged. The 4,096-fetched-word cap is the sole enforced list bound and is model policy.

</specifics>

<deferred>
## Deferred Ideas

8bpp/256-colour sprites (sprite-to-CRAM mapping unknown), call/return and skip-call/skip-return (return-target storage unknown), sprite-vs-sprite priority (not a hardware field), NBG1, the timing model, boot Tier 0, the LibFuturo adapter, host breadth, native/AppKit, audio in profile 9, any new dependency, and any bound raise.

</deferred>
