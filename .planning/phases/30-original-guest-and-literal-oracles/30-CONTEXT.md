# Phase 30: Original guest and literal oracles - Context

**Gathered:** 2026-12-09
**Status:** Ready for planning

<domain>
## Phase Boundary

An original assembly guest and an independent Python cell-plane oracle reach the same literal tile frames through the public contract, including a VBlank-paced scroll step. The guest writes CRAM, character data, the pattern-name table and the register tuple, triggers FBCR 1->2->3, and reaches the frame in at most 4096-tick chunks; a VBlank-IN handler advances scroll once per frame; the Python oracle computes the same frame with its own address arithmetic and a mutating self-check. This phase does not run the mutant ladder or the final qualification (Phase 31).

</domain>

<decisions>
## Implementation Decisions

### Guest fixture
- An original SH-2 assembly guest under `tests/fixtures/original-tile-game/` with `program.s`, `manifest.json`, `expected-vectors.json` and `oracle.py`, following the existing `original-graphics-game` and `profile6-interrupt` fixture shapes. Built by the existing pinned local sh-elf toolchain; never committed as a binary, regenerated under `build/`.
- The guest writes the pinned tile tuple, one CRAM palette, two 4bpp character cells, the PNT words at PNT cell 16, and triggers the VDP1 composition. It reaches the literal frame through the public C contract (`vs_instance_advance` <= 4096-tick chunks, `vs_instance_copy_video_frame`).
- The VBlank-IN handler (profile 7 inherits the profile-6 interrupt path) increments SCXIN0 once per VBlank-IN; the host drives two full frames and asserts the literal scroll step between them.
- A C contract test `tests/original_tile_game_contract.c` and a Python runner `tests/original_tile_game_runner.py` mirror the existing original-graphics pair.

### Python oracle
- `oracle.py` is independent: it reads the register/VRAM/CRAM data and recomputes the 320x224 cell-plane frame with its own address arithmetic (PNT index, cell byte offset, nibble order, scroll wrap, flips, palette index), not by calling the C seam.
- The self-check mutates one PNT table row (or one cell row) and requires the oracle's output to disagree with the unmutated baseline, so a stale or copied expectation fails.
- Expected vectors are literal hand-computed pixels/rows, not values emitted by the C renderer.

### Decided autonomously
- [Fixture location] Q: "Where does the guest live?" → Selected: "tests/fixtures/original-tile-game/ mirroring the existing original fixtures" — established pattern, reversible.
- [Oracle independence] Q: "How independent is the Python oracle?" → Selected: "Own address arithmetic; no C-code import or copied expected values" — required by QUAL-01.
- [Scroll driver] Q: "How is scroll paced?" → Selected: "VBlank-IN handler increments SCXIN0 once per frame; the host asserts two consecutive frames" — required by GUEST-02.
- [Test registration] Q: "How are the guest and oracle registered?" → Selected: "A C contract test plus a Python runner, in REQUIRED/HEADLESS with no UNIX/TARGET guard; count updated in all literals" — follows the existing fixtures and WARNING-1 mitigation.

### Claude's Discretion
- Exact guest scroll delta, cell patterns and frame chunking within the 4096-tick cap.

</decisions>

<code_context>
## Existing Code Insights

### Reusable Assets
- `tests/fixtures/original-graphics-game/` (program.s, manifest.json, expected-vectors.json, oracle.py), `tests/original_graphics_game_contract.c`, `tests/original_graphics_game_runner.py`.
- `tests/fixtures/profile6-interrupt/` and `tests/profile6_interrupt_contract.c` for the VBlank-IN path.
- `scripts/build_sh2_kernels.py` / `build_sh2_tracer.py` fixture build patterns; `tests/tile_plane_contract.c` helpers.
- `src/vdp2.c` pure decode/render seam; `vs_instance_copy_video_frame`.

### Established Patterns
- Original `.s` fixture + manifest + literal expected vectors + independent Python oracle + self-check.
- Headless CTest registration without UNIX/TARGET guards; count literals updated together.

### Integration Points
- `CMakeLists.txt`, `scripts/check.py`, `tests/qualification_evidence_contract.py`, README count.
- `docs/qualification.md` Phase 30 record.

</code_context>

<specifics>
## Specific Ideas

- Keep the oracle's arithmetic visibly different from the C code (e.g. compute cell byte offsets and nibble shifts in Python from first principles).
- Assert the scroll step on two frames, not a single frame.

</specifics>

<deferred>
## Deferred Ideas

- Copy-tree mutant ladder, installed tile branch and final qualification (Phase 31).
- Per-dot priority, indexed sprites, other tile modes (v1.7+).

</deferred>
