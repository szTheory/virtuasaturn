# Phase 36: Original guest and independent oracle - Context

**Gathered:** 2026-12-10
**Status:** Ready for planning
**Mode:** Autonomous smart discuss

<domain>
## Phase Boundary

An original assembly guest reaches literal indexed and priority frames through the public C contract, and an independent Python oracle recomputes them with its own address arithmetic and a mutating self-check. This phase covers QUAL-01 and QUAL-02. Proof and closure is Phase 37.

</domain>

<decisions>
## Implementation Decisions

### Guest
- Original GNU-assembled SH-2 program, built by the existing fixture builder path (no new tool). It writes colour RAM, 4bpp character data, the PNT, the profile-8 register tuple (`SPCTL=0x0000`, `PRISA=2`, `PRINA` values), one or more indexed sprites, and a priority scene; it triggers FBCR 1->2->3 and reaches literal frames through the public C contract in <=4096-tick chunks.
- The guest exercises the indexed draw and the per-pixel priority comparator (e.g. a sprite over an opaque tile and a transparent tile at the same coordinates), and may include a clipped coordinate. It is original, rights-clean and committed with a provenance manifest.
- The guest writes constants only; it does not compute expected pixels. Expected pixels live in the test/manifest with the manual/rule that implies each one.

### Oracle
- Independent Python oracle (stdlib only) that recomputes the indexed/priority frame from the same register/VRAM/CRAM data with its own address arithmetic. It shares no helper with the core or the C test.
- A mutating self-check flips one table row and requires disagreement, so a stale or copied expectation fails.
- The oracle is registered as a headless test; the headless count moves deliberately if a new test name is added. No product bound is raised.

### Claude's Discretion
Fixture layout, instruction selection, scene coordinates, the oracle's internal structure and the exact literal table are at Claude's discretion. Reuse the existing original-guest and oracle patterns (tile/audio) rather than inventing a framework.

</decisions>

<code_context>
## Existing Code Insights

### Reusable Assets
- `tests/fixtures/original-tile-game/` (assembly guest, manifest, oracle.py, runner), `scripts/build_sh2_kernels.py` fixture builder, `tests/original_tile_game_contract.c`, `tests/tile_oracle_self_check.py`, `tests/sprite_profile_contract.c`, `src/core.c` profile-8 draw/composition, `src/vdp2.c/.h`.

### Established Patterns
- Original assembly guest + public C contract in <=4096-tick chunks; independent Python oracle with a mutating self-check; copy-tree mutant ladder (Phase 37); headless-only; no product bound raise; provenance manifest.

### Integration Points
- New fixture under `tests/fixtures/`; `CMakeLists.txt` and `scripts/check.py` for registration; `tests/qualification_evidence_contract.py` for the count; `docs/qualification.md` for the Phase 36 delta; the phase record.

</code_context>

<specifics>
## Specific Ideas

See `34-GATE.md` for the pinned indexed/priority rules and `34-RESEARCH.md` for the literal oracle design. The guest/oracle should make the indexed lookup, transparency/opaque black and priority tie independently falsifiable, not re-prove them from the same code.

</specifics>

<deferred>
## Deferred Ideas

The mutant ladder and final proof are Phase 37. Command-list control, 8bpp, per-sprite priority registers, user clipping, NBG1/rotation, native/AppKit and any new dependency remain deferred.

</deferred>
