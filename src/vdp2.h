#ifndef VIRTUASATURN_VDP2_H
#define VIRTUASATURN_VDP2_H

/* Private VDP2 colour-RAM seam for profile 7; this header is not installed. The
 * functions still have external linkage in the installed archive, so they carry
 * the project's vs_vdp2_ prefix; they are not public API. Integer-only; no
 * allocation; no registers or timing. */
#include <stddef.h>
#include <stdint.h>

#include "virtuasaturn/core.h"

/* Guest CRAM windows: two 0x1000-byte aliases of 2048 16-bit entries. Word and
 * longword accesses only; byte or misaligned access is a typed fault. */
#define VS_VDP2_CRAM_BASE0 UINT32_C(0x05f00000)
#define VS_VDP2_CRAM_BASE1 UINT32_C(0x25f00000)
#define VS_VDP2_CRAM_BYTES UINT32_C(0x1000)
#define VS_VDP2_CRAM_WORDS UINT32_C(2048)

/* The pinned one-word PNCN0 value the tile admission requires and the supplement
 * the render feeds to vs_vdp2_pnt_decode. The decode reads only the low 8 bits
 * (P[6:4] at bits 7-5 and C[14:10] at bits 4-0), so the compile-time assertion
 * ties admission to render and a future relaxation cannot silently diverge. */
#define VS_VDP2_ADMITTED_PNCN0 UINT16_C(0x8000)
#define VS_VDP2_ADMITTED_PNT_SUPPLEMENT UINT16_C(0x0000)
_Static_assert((VS_VDP2_ADMITTED_PNCN0 & UINT16_C(0x00ff)) ==
                   VS_VDP2_ADMITTED_PNT_SUPPLEMENT,
               "admitted PNCN0 low bits must equal the render supplement");

/* Colour RAM: 2048 x 16-bit entries. In mode 0 (CRMD 00) a write to the first
 * 1024 entries is mirrored into the second half at write time, so the mirror is
 * visible on read-back. */
typedef struct {
    uint16_t cram[VS_VDP2_CRAM_WORDS];
} vs_vdp2;

void vs_vdp2_reset(vs_vdp2 *s);

/* Nonzero only when the whole span lies inside one CRAM base: the address is at
 * or above a base and size <= 0x1000 - (address - base), so a 4-byte access at
 * base + 0xFFE is not admitted. */
int vs_vdp2_cram_in_window(uint32_t address, size_t size);

/* Guest store inside the window, after the core's alignment check. Gate order:
 * size not 2 or 4 -> CRAM_ACCESS_WIDTH; a word or long with cram_mode != 0 ->
 * CRAM_UNSUPPORTED; base-relative offset + size > 0x1000 -> CRAM_ACCESS_WIDTH.
 * Misalignment is NOT re-checked here: sh2.c's alignment pre-check reports
 * DATA_ALIGNMENT first for a misaligned MOV.W/MOV.L. Returns VS_GUEST_FAULT_NONE
 * on commit; a refusal sets *fault_address and changes no state. In mode 0 a
 * first-half half-word is mirrored into the second half. */
vs_guest_fault_kind vs_vdp2_cram_write(vs_vdp2 *s, uint32_t address, size_t size, uint32_t value,
                                       uint32_t cram_mode, uint32_t *fault_address);

/* Guest load inside the window with the same gate order. A word returns
 * cram[index]; a longword returns (cram[index] << 16) | cram[index + 1], the
 * high half at index and the low half at index + 1. A refusal sets
 * *fault_address, leaves *value untouched and changes no state. */
vs_guest_fault_kind vs_vdp2_cram_read(const vs_vdp2 *s, uint32_t address, size_t size,
                                      uint32_t cram_mode, uint32_t *value,
                                      uint32_t *fault_address);

/* Pure entry decode: CC (bit 15), B (bits 14-10), G (bits 9-5), R (bits 4-0). */
void vs_vdp2_cram_decode(uint16_t entry, uint32_t *out_cc, uint32_t *out_b, uint32_t *out_g,
                         uint32_t *out_r);

/* Pure palette index: palette * 16 + dot, with a 7-bit palette and 4-bit dot. */
uint32_t vs_vdp2_palette_index(uint32_t palette, uint32_t dot);

/* Pure per-pixel sprite-vs-NBG0 priority comparator. The opacity flags are the
 * raw source opacity; a zero 3-bit priority on either side is transparent even
 * when the raw flag is set. A larger priority wins and an equal priority gives
 * the sprite the tie (VDP2 Table 11.1: Sprite > RBG0 > NBG0). Returns nonzero
 * only when the sprite wins the pixel; otherwise NBG0 or transparency wins.
 * No instance state, allocation or timing. */
int vs_vdp2_priority_sprite_wins(uint32_t sprite_priority, int sprite_opaque,
                                 uint32_t nbg0_priority, int nbg0_opaque);

/* Winning layer of the three-layer Sprite > NBG0 > NBG1 pick. */
typedef enum {
    VS_VDP2_LAYER_NONE = 0,
    VS_VDP2_LAYER_SPRITE,
    VS_VDP2_LAYER_NBG0,
    VS_VDP2_LAYER_NBG1
} vs_vdp2_layer;

/* Pure three-layer comparator. A layer is visible only when its raw opacity flag
 * is set and its 3-bit priority is nonzero; the largest priority wins and ties
 * resolve Sprite > NBG0 > NBG1 (the sprite comparison is >= against both planes
 * and NBG0 vs NBG1 is >=). With NBG1 invisible it reduces exactly to
 * vs_vdp2_priority_sprite_wins, so the profile-11 single-plane path and the
 * profiles 8/9 two-layer path stay byte-identical. No instance state, allocation
 * or timing. */
vs_vdp2_layer vs_vdp2_priority_pick_three(uint32_t sprite_priority, int sprite_opaque,
                                          uint32_t nbg0_priority, int nbg0_opaque,
                                          uint32_t nbg1_priority, int nbg1_opaque);

/* Pure 4bpp cell dot: a 16-colour cell is 32 bytes / 16 words on a 20H boundary,
 * row-major with the high nibble leftmost. x and y are 0..7; dot (0,0) is bits
 * 15-12 of the word at +00H, dot (3,0) is bits 3-0, and row 1 starts at +04H.
 * Word index is y*2 + (x>>2); the nibble shift is (3-(x&3))*4. */
uint32_t vs_vdp2_cell_nibble(const uint8_t *cell, uint32_t x, uint32_t y);

/* Pure one-word pattern-name decode. The word supplies palette P[3:0] (bits
 * 15-12), V flip (bit 11), H flip (bit 10) and character C[9:0] (bits 9-0); the
 * pinned PNCN0 one-word supplement (bit 15 = 1) adds P[6:4] (bits 7-5) and
 * C[14:10] (bits 4-0). Any out pointer may be NULL. */
void vs_vdp2_pnt_decode(uint16_t pnt, uint16_t pncn0, uint32_t *out_palette,
                        uint32_t *out_hflip, uint32_t *out_vflip, uint32_t *out_character);

/* Pure 16-colour cell-plane render into a caller-owned 320x224x2-byte big-endian
 * RGB555 buffer. Integer scroll over the 1x1 512x512 plane (64x64 cells) wraps
 * modulo 512; the PNT map base is 0 (MPOFN/MPABN0/CRAOFA pinned 0) and reads at
 * (cy*64+cx)*2, one word per cell. Flips are applied per cell, the character
 * address is character*0x20, and a clear bgon N0ON bit (bit 0) or a dot-0
 * transparent code writes 0x0000. Every PNT word and character fetch is bounded
 * by vram_capacity. It writes only as far as it succeeds and returns
 * VS_GUEST_FAULT_NONE on a complete render or VS_GUEST_FAULT_GRAPHICS_RANGE the
 * moment a fetch would cross vram_capacity. Never allocates; timing-independent
 * (single-shot, no tick state). */
vs_guest_fault_kind vs_vdp2_tile_render(const vs_vdp2 *cram_state, const uint8_t *vram,
                                        size_t vram_capacity, uint16_t scx, uint16_t scy,
                                        uint16_t bgon, uint8_t *out_frame);

/* Identical to vs_vdp2_tile_render except an opaque pixel also sets the
 * internal bit-15 opacity marker (so an opaque-black CRAM entry is
 * distinguishable from a transparent cell) and a transparent pixel stays
 * 0x0000. Profile 8's pre-render uses this form; the compositor masks the
 * marker before publication and the unmarked render keeps profile-7 output
 * byte-identical. Same bounds, fault and allocation rules. */
vs_guest_fault_kind vs_vdp2_tile_render_marked(const vs_vdp2 *cram_state, const uint8_t *vram,
                                               size_t vram_capacity, uint16_t scx, uint16_t scy,
                                               uint16_t bgon, uint8_t *out_frame);

/* NBG1 instantiation of the same shared 16-colour cell-plane decode. The PNT
 * base is the caller's map number x 0x2000 (map 1 = 0x2000) plus the MPOFN
 * offset; the plane's own enable is BGON bit 1 (N1ON), so a clear bit makes the
 * plane transparent. The marked form sets the same internal bit-15 opacity
 * marker. Same one-word PNT decode, shared character base, per-cell flips,
 * dot-0 rule, bounds and fault rules as the NBG0 render; scroll wraps modulo
 * 512. Never allocates; timing-independent. */
vs_guest_fault_kind vs_vdp2_nbg1_render_marked(const vs_vdp2 *cram_state, const uint8_t *vram,
                                               size_t vram_capacity, uint32_t pnt_base,
                                               uint16_t scx, uint16_t scy, uint16_t bgon,
                                               uint8_t *out_frame);


#endif
