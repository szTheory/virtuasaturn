# Direct-load tile profile (provisional)

Profile 7 (`VS_PROFILE_DIRECT_LOAD_SH2_TILE`), named
`direct-load-sh2-tile-provisional`, is a synthetic, firmware-free model built on
profile 6. It inherits every profile-6 path — the master SH-2 subset, modeled
synthetic interrupts, the raster model and the graphics bitmap path — and adds
the colour-RAM window and the 16-colour cell-plane render. The tile register
tuple is admitted by CHCTLA `0x0000`; the 4bpp cell and one-word PNT decode and
the 320x224 tile composition beneath sprites render headlessly. Hardware timing
remains unqualified.

`vs_vdp2_tile_profile_get` copies the typed tile capability and geometry below.
Profiles 1-6 and unknown ids are refused with the output unchanged, while
profile 8 inherits the same capability through `is_tile_profile`; the required
pointer precedes the profile check. No existing struct, enum or function
signature changed to add profile 7: the profile enum appends `7`, and the fault
enum appends `VS_GUEST_FAULT_CRAM_ACCESS_WIDTH` (21) and
`VS_GUEST_FAULT_CRAM_UNSUPPORTED` (22) after the SCU kinds (17-20).

## Capability fields

| Field | Value | Meaning |
|-------|-------|---------|
| `tile_plane_available` | 1 | the tile plane renders headlessly |
| `color_ram_available` | 1 | the CRAM window is admitted |
| `cell_width` / `cell_height` | 8 / 8 | dots per cell |
| `bits_per_dot` / `colors` | 4 / 16 | 16-colour cells |
| `cram_entries` | 2048 | 2048 x 16-bit entries |
| `palette_bits` / `dot_bits` | 7 / 4 | palette index is 11 bits |
| `plane_width_cells` / `plane_height_cells` | 64 / 64 | 512 x 512 dots |
| `integer_scroll_available` | 1 | integer scroll |
| `priority_under_sprites` | 1 | PRINA=1 / PRISA=2 tuple |
| `unavailable_features` | `HARDWARE_TIMING` | hardware timing only (the render bit is cleared) |
| `hardware_timing_qualified` | 0 | unqualified |

## Research gate: pinned contract

Label key: **[S]** = explicit in the primary scan (printed page/section cited);
**[I]** = inference or project model policy; **[U]** = unknown / not observed.
The scan is machine-extracted; figure-derived facts are marked MEDIUM-HIGH. The
primary text is the Sega VDP2 User's Manual ST-058-R2-060194; only printed
page/section references are reproduced here.

### Cycle tuple (16-colour cell, 1x1)

| Fact | Value | Label | Citation |
|------|-------|-------|----------|
| Required PN reads, 16-colour screen at 1x | 1 per cycle | [S] | Table 3.2, printed p.33 |
| Required CG reads, 16 colours at 1x | 1 per cycle | [S] | Table 3.3, printed p.34 |
| Access command codes | `0000` NBG0 PN, `0100` NBG0 CG, `1110` CPU, `1111` no access | [S] | Table 3.5, printed pp.39-40 |
| PN at T0 permits CG at T1 | T0 -> CG selectable T0-T2 | [S] | Table 3.4, printed p.34 |
| **Profile-7 tile tuple** | **CYCA0L `04EF`, CYCA0U `FFFF`, CYCB0L/U `FFFF`** | [S] counts/commands; [I] T0/T1 placement | Tables 3.2/3.3/3.4/3.5 |
| 44EF for tile | **Wrong**: two CG reads, no PN read | [S]/[I] | Table 3.5 |
| Hardware behavior of the tuple / bank-B effect | Unknown | [U] | — |

`44EF` is never a tile-mode fallback. Profile 7 admits the tile tuple above by
CHCTLA `0x0000` and still admits the inherited profile-6 bitmap tuple (CYCA0L
`4444`) by CHCTLA `0x0032`; the tile tuple is the recorded Phase 29 contract and
is now admitted.

### PNT form and register values

| Register | Offset | Admitted value | Label | Citation |
|----------|--------|----------------|-------|----------|
| TVMD | `0x000` | `0x8000` (display on) or `0x0000` (black) | [S] | §4.1 |
| RAMCTL | `0x00E` | `0x0000` (CRMD=00 mode 0, undivided) | [S] | §3.4 pp.43/45 |
| CYCA0L/U | `0x010`/`0x012` | `0x04EF` / `0xFFFF` | [S]/[I] | tables above |
| CYCB0L/U | `0x018`/`0x01A` | `0xFFFF` / `0xFFFF` | [S]/[I] | p.32/p.45 rule |
| BGON | `0x020` | `0x0001` (N0ON=1, N0TPON=0) or `0x0000` | [S] | §4.1 p.48 |
| CHCTLA | `0x028` | `0x0000` (cell, 16 colours, 1x1) | [S] | §4.5 p.62 |
| PNCN0 | `0x030` | `0x8000` (bit15=1 **one word**, bit14=0 aux mode 0, supplements 0) | [S] | pp.76-78 |
| PLSZ | `0x03A` | `0x0000` (1x1 page) | [S] | §4.7; p.271 summary conflicts on `10`, `00` is unambiguous |
| MPOFN | `0x03C` | `0x0000` (map offset 0) | [S] | §4.8 p.82 |
| MPABN0 | `0x040` | `0x0000` (plane A map 0) | [S] | §4.8 p.82 |
| MPCDN0 | `0x042` | `0x0000` (planes C/D) | [I] | minimal policy |
| CRAOFA | `0x0E4` | `0x0000` (offset 0) | [S] | §10.1 p.216 |
| PRINA | `0x0F8` | `0x0001` | [S] | §11.1 |

**PNT one-word layout (16 colours, 1x1, aux mode 0):** bits 15-12 = P[3:0], bit
11 = V flip, bit 10 = H flip, bits 9-0 = C[9:0]; the PNCN0 supplement bits 9-0
are bit 9 = PR, bit 8 = CC, bits 7-5 = P[6:4], bits 4-0 = C[14:10]. Palette is
7 bits (P[6:0]); character is 15 bits
(C[14:0]). [S] Figure 4.10 p.71 and pp.73-74. PNCN0 bit 15 `0` selects two words
and `1` selects one word [S] p.76, so `0x8000` is the one-word form.

**Cell decode:** 4 bpp = 32 bytes / 16 words on a 20H boundary [S] Table 4.2
p.53; row-major with the high nibble leftmost (dot 0-0 at bits 15-12 of `+00H`,
dot 0-3 at bits 3-0, row 1 at `+04H`) [S] Figure 4.5 p.54, MEDIUM-HIGH.
Character address = character number x `0x20` [I].

**Map base:** 1x1 plane + one-word PNT + 1x1 cell uses `(map selection bits
6~0) x 0x2000H` [S] Table 4.8 p.82; the unit is `0x2000`, not `0x4000`.
Minimal MPOFN=0 + MPABN0=0 puts the PNT at VRAM 0.

## Colour RAM

- **Window:** 2048 x 16-bit at relative `100000H`-`100FFFH`, SH-2
  `0x05F00000` / `0x25F00000` [S] §1.2/§3.4. Word and longword only; a byte or
  misaligned access is a typed fault that changes no state [S] p.3.
- **Admission:** the whole span must fit inside one 0x1000-byte window. The
  direct seam helper refuses a 4-byte access at `0x05F00FFE` with
  `VS_GUEST_FAULT_CRAM_ACCESS_WIDTH` before any index; a guest access whose
  span crosses the window end is not routed to the seam and faults
  `VS_GUEST_FAULT_DATA_RANGE`. A word or long access while RAMCTL[13:12] != `00` faults
  `VS_GUEST_FAULT_CRAM_UNSUPPORTED`. A misaligned MOV.W/MOV.L reports the
  existing `VS_GUEST_FAULT_DATA_ALIGNMENT` from the CPU pre-check, and the seam
  independently refuses an odd CRAM address with
  `VS_GUEST_FAULT_CRAM_ACCESS_WIDTH`.
- **Mode 0 mirror:** mode 0 is CRMD `00` (1024 colours), and a write to the first
  half is written to the second half at the same time [S] §3.4 p.45. The seam
  applies `if (index < 1024) cram[index + 1024] = value; cram[index] = value;`
  per half-word (highest half first for a longword), so the mirror is visible on
  read-back; a longword read returns `(cram[index] << 16) | cram[index + 1]`.
- **Decode:** entry bit 15 = CC, bits 14-10 = B, bits 9-5 = G, bits 4-0 = R
  [S] Figure 3.9 p.44. The palette index is `palette * 16 + dot`, 7-bit palette
  plus 4-bit dot [S] Figure 10.3 p.216; dot 0 is the transparent code and
  `N0TPON=0` validates it [S] §4.1 p.48/§4.3.
- **Zero after reset/load:** [I] project policy. `clear_execution_state` zeroes
  CRAM on reset and direct load.

## Implemented tile tuple (Phase 29)

The tile tuple is admitted by CHCTLA `0x0000` (the inherited bitmap tuple still
admits by `0x0032`): TVMD `0x8000`/`0x0000`, RAMCTL `0x0000`, CYCA0L/U
`0x04EF`/`0xFFFF`, CYCB0L/U `0xFFFF`/`0xFFFF`, BGON `0x0001` (N0ON, N0TPON
clear) or `0x0000`, PNCN0 `0x8000` (one word), PLSZ `0x0000`, MPOFN `0x0000`,
MPABN0 `0x0000`, MPCDN0 `0x0000`, CRAOFA `0x0000`, PRINA `0x0001`,
ZMXIN0 `0x0001`, ZMXDN0 `0x0000`, ZMYIN0 `0x0001`, ZMYDN0 `0x0000`; the
composition gate additionally pins PRISA `0x0002`, SPCTL `0x0020` and CCCTL
`0x0000`. Only PLSZ `0x0000` (1x1) is admitted; `0x0010` is refused, closing the
recorded register-table-vs-p.271 conflict for this phase. The four zoom
registers are part of the admitted tuple, so a guest must overwrite their
reset-zero values before the FBCR composition trigger; the original
`tests/fixtures/original-tile-game/` guest writes them together with the rest of
the tuple.

The 4bpp cell decode, the one-word PNT (palette P[6:0], V/H flip, character
C[14:0]), integer SCX/SCY over the 512x512 plane with modulo wrap, per-cell H/V
flip, TVMD=0 black and BGON bit 0 transparent composition are implemented and
exercised headlessly. The tile plane composes strictly beneath the VDP1 sprite
surface at the pinned priority tuple. Publication is atomic: an unsupported
tuple reports `VS_GUEST_FAULT_GRAPHICS_CONFIGURATION` and an out-of-range
character reports `VS_GUEST_FAULT_GRAPHICS_RANGE`; the latter is exercised at
the private seam with a reduced buffer, because the public 10-bit character
field cannot exceed the modelled 0x40000-byte VRAM. Both retain the last good
frame. Hardware timing stays unqualified (`hardware_timing_qualified = 0`).

## Deferred to later phases

- Per-dot priority, indexed sprites and other tile modes (v1.7+).
- Hardware timing qualification was not attempted in v1.6 and remains
  unobserved.
