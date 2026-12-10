# Phase 34: Research gate, profile 8 and 4bpp indexed draw - Context

**Gathered:** 2026-12-10
**Status:** Ready for planning
**Mode:** Autonomous smart discuss after the research gate

<domain>
## Phase Boundary

The research gate settles the seven indexed-sprite facts, and profile 8 draws admitted 4bpp colour-bank sprites through a pinned CRAM lookup while profiles 1-7 keep their behavior and digests. This phase covers SPR-01..06. Per-pixel priority/clipping is Phase 35; the guest/oracle is Phase 36; proof is Phase 37.

</domain>

<decisions>
## Implementation Decisions

### Gate decisions (from 34-RESEARCH.md; no oracle freezes before this record)
1. **Surface encoding:** profile 8's drawing surface holds the raw 16-bit colour-bank word; composition decodes it through CRAM to RGB555. Profiles 1-7 keep their RGB555 surfaces. The public profile-8 surface contract is documented and exposed by the new query.
2. **Opacity/priority source:** sprite opacity is `code != 0` in the raw word. The tile plane gains an internal bit-15 opacity marker (opaque = bit15 set), masked `&0x7fff` before publication, so opaque black is distinguishable from transparent. NBG0 priority is the per-layer `PRINA` register (Phase 35). No new public buffer.
3. **Priority tie order:** Sprite > RBG0 > NBG0 > NBG1 > EXBG > NBG2 > NBG3; a sprite wins a tie with NBG0; priority 0 is transparent. Unstated ties (sprite-vs-sprite, same layer) remain model policy and are not claimed.
4. **`CMDCOLR` bank subset:** admit palette bits 10-4 (palettes 0-127); require PR bits 15-14 = 0, CC bits 13-11 = 0, low 4 bits = 0; CRAM index is `palette*16+code`. Nonzero PR/CC faults. Palettes 64-127 alias 0-63 under the mode-0 mirror.
5. **`SPCTL`/`SPCLMD`/`SPTYPE`:** `SPCTL=0x0000` (`SPCLMD=0` all-palette, `SPTYPE=0` 16-bit/dot); PR bits 15-14; require PR=0, which selects sprite register 0 (`PRISA`). `SPCLMD=1` is legal at 16-bit/dot but not chosen.
6. **CRAM write-effective point:** indexed sprite pixels decode CRAM live at each composition unit; a same-timestamp CPU store is visible to that pixel; already-composed pixels keep the old value. Tile pixels stay trigger-latched. This is labelled model policy with a before/on/after test.
7. **Raster sample point:** the tile plane is trigger-latched at `FBCR=3`; the bitmap path stays live per composition unit; profile 8 declares the tile plane latched. Correct the doc sentence, not the behavior.

### Implementation decisions
- Profile 8: append `VS_PROFILE_DIRECT_LOAD_SH2_INDEXED = 8`, name `direct-load-sh2-indexed-provisional`; extend `is_sh2_profile`/`is_tile_profile` and the tile/name query branches. The deliberate `tests/profile6_contract.c` unknown-id literal moves 8 -> 9.
- `CMDPMOD` admits `{0x0000, 0x0080}` (mode 0, ECD=0/1, SPD=0); other modes and SPD=1 fault before publication.
- 4bpp: 2 pixels/byte, high nibble left; source span `width*height/2` bytes; `CMDSRCA` 0x20-aligned; `CMDSIZE` X 13-9 / Y 8-0; one charged source read per pixel (model policy, keeps the caps).
- Transparency/end code: code 0 transparent; end code `0xF` ends a row on its second occurrence and is not drawn; ECD=1 draws it; ECD=0 with SPD=1 is refused; SPD=1 is refused in profile 8 (model policy).
- Pin `EWDR=0x0000` for profile 8 (a nonzero fill would be a raw indexed word; document it).
- New public query `vs_vdp1_sprite_profile_info`/`vs_vdp1_sprite_profile_get` (profile 8 only) reports the indexed mode, bank bits, transparent/end codes, ECD/SPD, priority range/tie, clipping, surface encoding and an `unavailable_features` mask. No existing struct/enum/signature changes except the appended enum value.

### Claude's Discretion
Exact query field order, helper names, test file layout, and the literal vector arrangement are at Claude's discretion. Reuse the existing `src/vdp2.c` seam and white-box test patterns; do not invent a framework.

</decisions>

<code_context>
## Existing Code Insights

### Reusable Assets
- `src/core.c` VDP1 command fetch/draw/compose, VDP2 admission and composition; `src/vdp2.c` CRAM/PNT/tile seam; `include/virtuasaturn/core.h` public API; `tests/graphics_profile_contract.c`, `tests/tile_plane_contract.c`, `tests/profile6_contract.c` preservation patterns.

### Established Patterns
- Profile-gated additive changes; append-only enum; preservation digests; typed faults before publication; one charged device unit per pixel; headless-only gate; no product bound raise.

### Integration Points
- Predicates `src/core.c:117-140`; CRAM reset `:541`; register masks `:1134-1169`; composition tuple `:1296-1319`; trigger latch `:1382-1387`; compositor `:1452-1466`; command admission `:1487`; read/write loop `:1507-1519`.
- `docs/graphics-profile.md` (surface contract), `docs/qualification.md` (Phase 34 delta), `CMakeLists.txt`/`scripts/check.py`/`tests/qualification_evidence_contract.py` for new tests and the headless count.

</code_context>

<specifics>
## Specific Ideas

See `34-RESEARCH.md` for the full decision table, citations, literal oracles and mutants. The required literal oracles: asymmetric CRAM bank (`CRAM[1]` vs `CRAM[17]`), source `0x1234` -> codes 1,2,3,4, code 0 transparent vs code 1 with `CRAM[1]=0x0000` opaque black, end code first/second occurrence, ECD=1, SPD=1 fault, and the raw-word surface. Phase 35 adds the PRINA priority cases; Phase 36 adds the original guest and independent oracle.

</specifics>

<deferred>
## Deferred Ideas

8bpp/256-colour, per-sprite PR registers (`PRISB`-`PRISD`), `SPCLMD=1` mixed mode, ECD=1/SPD=1, user clipping, command-list control, NBG1/rotation, native/AppKit, and any new dependency remain deferred. No protected asset.

</deferred>
