# Phase 29: Cell plane decode and composition - Context

**Gathered:** 2026-12-09
**Status:** Ready for planning

<domain>
## Phase Boundary

Profile 7 renders a 16-colour cell-mode NBG0 plane beneath existing RGB sprites at the pinned PRINA=1/PRISA=2 tuple, with atomic publication and last-good retention. This phase admits the tile register tuple, decodes 4bpp cells and the one-word pattern-name table, applies integer scroll and 1x1 wrap, composes the plane under sprites, and refuses unsupported configuration without a partial frame. It does not add the guest/oracle (Phase 30) or the proof ladder (Phase 31).

</domain>

<decisions>
## Implementation Decisions

### Tile configuration admission
- Profile 7 admits both its inherited bitmap tuple and the tile tuple, selected by CHCTLA: bitmap `0x0032` keeps the existing path; tile `0x0000` (cell, 16 colours, 1x1) enters the new path. Every other active CHCTLA value is a `GRAPHICS_CONFIGURATION` fault before publication.
- The tile tuple pins PLSZ=0x0000 (1x1 page), MPOFN=0x0000, MPABN0=0x0000 (map 0), PNCN0=0x8000 (one word), CRAOFA=0x0000, PRINA=0x0001. An unsupported value is refused atomically.
- Register admission gains the new offsets (0x030 PNCN0, 0x03A PLSZ, 0x040/0x042 MPABN0/MPCDN0, 0x0E4 CRAOFA) for profile 7 only; profiles 1-6 keep their exact maps.

### Decode and sampling
- A 4bpp cell is 32 bytes / 16 words at `character * 0x20`, row-major, high nibble leftmost.
- The one-word PNT word is `P[3:0] | V<<11 | H<<10 | C[9:0]`; PNCN0 supplies P[6:4] and C[14:10]. Palette index is `palette * 16 + dot`; dot 0 is transparent when BGON N0TPON=0.
- Integer SCX/SCY scroll over the 1x1 plane (64x64 cells = 512x512 pixels) with modulo wrap; flips are applied per cell.
- The sampler is a pure function in `src/vdp2.c`; `core.c` owns the frame buffer and publication.

### Composition and publication
- The tile plane renders beneath the existing VDP1 sprite surface at PRINA=1/PRISA=2. TVMD=0 is black; BGON bit 0 clear makes the plane transparent.
- Publication is atomic into the existing double-buffered graphics frame; an unsupported tuple or out-of-range access retains the last good frame and reports the typed fault.
- No per-dot priority: the tile plane is strictly under sprites. Priority 0-7 and indexed sprites stay in v1.7.

### Decided autonomously
- [Seam] Q: "Where does the tile sampler live?" → Selected: "Pure helper in src/vdp2.c; core.c owns frame/publication" — internal layout, reversible.
- [Selection] Q: "How do bitmap and tile paths coexist?" → Selected: "Select by CHCTLA value" — matches the roadmap's 'bitmap path plus tile plane', reversible.
- [Publication] Q: "How is last-good retention implemented?" → Selected: "Render into a scratch/double buffer and swap only on success" — reuses the existing graphics frame buffers.
- [Scroll] Q: "Scroll units?" → Selected: "Integer pixels with 512x512 modulo wrap" — matches TILE-05.
- [Refusal] Q: "What is the fault kind for an unsupported active tuple?" → Selected: "VS_GUEST_FAULT_GRAPHICS_CONFIGURATION" — existing kind, no enum change.
- [Map unit] Q: "PNT base unit?" → Selected: "Map selection x 0x2000 (research correction); minimal 0/0 puts the PNT at VRAM 0" — cited to Table 4.8.

### Claude's Discretion
- Exact internal decomposition of the sampler and the test file organization.

</decisions>

<code_context>
## Existing Code Insights

### Reusable Assets
- `src/vdp2.c/.h` CRAM seam, `vs_vdp2_cram_decode`, `vs_vdp2_palette_index`, `vs_vdp2_cram_read`.
- `core.c` `vdp2_configuration_admitted`, `publish_vdp2_frame`, `graphics_frames[2]`/`graphics_published`, `vdp2_register_write_mask`/`readable`.
- VDP1 sprite composition path and `vs_instance_copy_video_frame`.

### Established Patterns
- Per-profile exact admission tuples; append-only enum/fault values; validate-before-mutate; output unchanged on refusal.
- Pure device seam beside `scsp`/`scu`; public-API contract tests with literal expectations.

### Integration Points
- `src/vdp2.h/.c`: tile config admission and sampler.
- `src/core.c`: CHCTLA selection, register admission, `publish_vdp2_frame` tile branch, composition under sprites.
- `CMakeLists.txt` and `scripts/check.py`: new test registration and count.
- `docs/tile-profile.md` and `docs/qualification.md`: record the admitted tile tuple.

</code_context>

<specifics>
## Specific Ideas

- Keep decode and scroll timing-independent so they survive a later timing model.
- Use the Phase 28 pinned contract verbatim; 44EF is never a tile fallback.

</specifics>

<deferred>
## Deferred Ideas

- Guest and Python oracle (Phase 30).
- Mutant ladder, installed tile branch and qualification (Phase 31).
- Per-dot priority, indexed sprites, other tile modes (v1.7+).

</deferred>
