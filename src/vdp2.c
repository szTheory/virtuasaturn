#include "vdp2.h"

#include <string.h>

/* Every file-scope static here carries the vdp2_ prefix: eight white-box tests
 * include this file textually beside core.c. External functions carry vs_vdp2_
 * because they land in the installed archive. Integer-only; no allocation; no
 * registers or timing. */

/* Base-relative offset for a full-span access over the two CRAM aliases. An
 * address is admitted only when it lies at or above a base and the whole span
 * fits inside that window. */
static int vdp2_cram_offset(uint32_t address, size_t size, uint32_t *out_offset)
{
    static const uint32_t bases[] = {VS_VDP2_CRAM_BASE0, VS_VDP2_CRAM_BASE1};

    for (size_t index = 0U; index < sizeof(bases) / sizeof(bases[0]); ++index) {
        const uint32_t base = bases[index];
        uint32_t offset;
        if (address < base) continue;
        offset = address - base;
        if (offset >= VS_VDP2_CRAM_BYTES) continue;
        if (size > (size_t)(VS_VDP2_CRAM_BYTES - offset)) continue;
        *out_offset = offset;
        return 1;
    }
    return 0;
}

static vs_guest_fault_kind vdp2_refuse(uint32_t *fault_address, uint32_t address,
                                       vs_guest_fault_kind kind)
{
    *fault_address = address;
    return kind;
}

void vs_vdp2_reset(vs_vdp2 *s)
{
    (void)memset(s, 0, sizeof(*s));
}

int vs_vdp2_cram_in_window(uint32_t address, size_t size)
{
    uint32_t offset;
    return vdp2_cram_offset(address, size, &offset);
}

/* One committed half-word: a first-half write is mirrored into the second half
 * at write time (mode 0), so the mirror is visible on read-back. */
static void vdp2_cram_store_word(vs_vdp2 *s, uint32_t index, uint16_t word)
{
    if (index < VS_VDP2_CRAM_WORDS / 2U) s->cram[index + VS_VDP2_CRAM_WORDS / 2U] = word;
    s->cram[index] = word;
}

vs_guest_fault_kind vs_vdp2_cram_write(vs_vdp2 *s, uint32_t address, size_t size, uint32_t value,
                                       uint32_t cram_mode, uint32_t *fault_address)
{
    uint32_t offset, index;

    if (size != 2U && size != 4U)
        return vdp2_refuse(fault_address, address, VS_GUEST_FAULT_CRAM_ACCESS_WIDTH);
    if ((address & (uint32_t)(size - 1U)) != 0U)
        return vdp2_refuse(fault_address, address, VS_GUEST_FAULT_CRAM_ACCESS_WIDTH);
    if (cram_mode != 0U)
        return vdp2_refuse(fault_address, address, VS_GUEST_FAULT_CRAM_UNSUPPORTED);
    if (!vdp2_cram_offset(address, size, &offset))
        return vdp2_refuse(fault_address, address, VS_GUEST_FAULT_CRAM_ACCESS_WIDTH);

    index = offset / 2U;
    if (size == 2U) {
        vdp2_cram_store_word(s, index, (uint16_t)value);
    } else {
        /* Highest half first, matching the read-back reconstruction. */
        vdp2_cram_store_word(s, index, (uint16_t)(value >> 16U));
        vdp2_cram_store_word(s, index + 1U, (uint16_t)value);
    }
    return VS_GUEST_FAULT_NONE;
}

vs_guest_fault_kind vs_vdp2_cram_read(const vs_vdp2 *s, uint32_t address, size_t size,
                                      uint32_t cram_mode, uint32_t *value,
                                      uint32_t *fault_address)
{
    uint32_t offset, index;

    if (size != 2U && size != 4U)
        return vdp2_refuse(fault_address, address, VS_GUEST_FAULT_CRAM_ACCESS_WIDTH);
    if ((address & (uint32_t)(size - 1U)) != 0U)
        return vdp2_refuse(fault_address, address, VS_GUEST_FAULT_CRAM_ACCESS_WIDTH);
    if (cram_mode != 0U)
        return vdp2_refuse(fault_address, address, VS_GUEST_FAULT_CRAM_UNSUPPORTED);
    if (!vdp2_cram_offset(address, size, &offset))
        return vdp2_refuse(fault_address, address, VS_GUEST_FAULT_CRAM_ACCESS_WIDTH);

    index = offset / 2U;
    if (size == 2U) {
        *value = (uint32_t)s->cram[index];
    } else {
        *value = ((uint32_t)s->cram[index] << 16U) | (uint32_t)s->cram[index + 1U];
    }
    return VS_GUEST_FAULT_NONE;
}

void vs_vdp2_cram_decode(uint16_t entry, uint32_t *out_cc, uint32_t *out_b, uint32_t *out_g,
                         uint32_t *out_r)
{
    if (out_cc != NULL) *out_cc = (uint32_t)((entry >> 15U) & 1U);
    if (out_b != NULL) *out_b = (uint32_t)((entry >> 10U) & 0x1fU);
    if (out_g != NULL) *out_g = (uint32_t)((entry >> 5U) & 0x1fU);
    if (out_r != NULL) *out_r = (uint32_t)(entry & 0x1fU);
}

uint32_t vs_vdp2_palette_index(uint32_t palette, uint32_t dot)
{
    return (palette & 0x7fU) * 16U + (dot & 0x0fU);
}

int vs_vdp2_priority_sprite_wins(uint32_t sprite_priority, int sprite_opaque,
                                 uint32_t nbg0_priority, int nbg0_opaque)
{
    const uint32_t sprite_field = sprite_priority & 7U;
    const uint32_t nbg0_field = nbg0_priority & 7U;
    /* The opacity flags are the raw source opacity. A zero 3-bit priority is
     * transparent even when the raw flag is set, so PRINA=0 falls through. The
     * larger priority wins and an equal priority gives the sprite the tie
     * (VDP2 Table 11.1: Sprite > RBG0 > NBG0). */
    const int sprite_visible = sprite_opaque != 0 && sprite_field != 0U;
    const int nbg0_visible = nbg0_opaque != 0 && nbg0_field != 0U;

    if (!sprite_visible) return 0;
    if (!nbg0_visible) return 1;
    return sprite_field >= nbg0_field;
}

vs_vdp2_layer vs_vdp2_priority_pick_three(uint32_t sprite_priority, int sprite_opaque,
                                          uint32_t nbg0_priority, int nbg0_opaque,
                                          uint32_t nbg1_priority, int nbg1_opaque)
{
    const uint32_t sprite_pr = sprite_priority & 7U;
    const uint32_t nbg0_pr = nbg0_priority & 7U;
    const uint32_t nbg1_pr = nbg1_priority & 7U;
    const int sprite_visible = sprite_opaque != 0 && sprite_pr != 0U;
    const int nbg0_visible = nbg0_opaque != 0 && nbg0_pr != 0U;
    const int nbg1_visible = nbg1_opaque != 0 && nbg1_pr != 0U;

    /* The larger 3-bit priority wins; an equal priority follows the pinned
     * order Sprite > NBG0 > NBG1, so every comparison is >= down the order. */
    if (sprite_visible && (!nbg0_visible || sprite_pr >= nbg0_pr) &&
        (!nbg1_visible || sprite_pr >= nbg1_pr))
        return VS_VDP2_LAYER_SPRITE;
    if (nbg0_visible && (!nbg1_visible || nbg0_pr >= nbg1_pr)) return VS_VDP2_LAYER_NBG0;
    if (nbg1_visible) return VS_VDP2_LAYER_NBG1;
    return VS_VDP2_LAYER_NONE;
}

/* Big-endian 16-bit word from a byte stream (the VDP2 VRAM/PNT layout). */
static uint32_t vdp2_word_be(const uint8_t *p)
{
    return ((uint32_t)p[0] << 8U) | (uint32_t)p[1];
}

uint32_t vs_vdp2_cell_nibble(const uint8_t *cell, uint32_t x, uint32_t y)
{
    const uint32_t word = vdp2_word_be(cell + (size_t)y * 4U + (size_t)(x >> 2U) * 2U);
    const uint32_t shift = (3U - (x & 3U)) * 4U;
    return (word >> shift) & 0x0fU;
}

void vs_vdp2_pnt_decode(uint16_t pnt, uint16_t pncn0, uint32_t *out_palette,
                        uint32_t *out_hflip, uint32_t *out_vflip, uint32_t *out_character)
{
    if (out_palette != NULL)
        *out_palette = ((uint32_t)(pnt >> 12U) & 0x0fU) | ((((uint32_t)pncn0 >> 5U) & 0x07U) << 4U);
    if (out_hflip != NULL) *out_hflip = ((uint32_t)pnt >> 10U) & 1U;
    if (out_vflip != NULL) *out_vflip = ((uint32_t)pnt >> 11U) & 1U;
    if (out_character != NULL)
        *out_character = ((uint32_t)pnt & 0x3ffU) | (((uint32_t)pncn0 & 0x1fU) << 10U);
}

/* Shared 16-colour cell-plane render. Every plane instantiation supplies its
 * own PNT base (NBG0 map 0 at 0, NBG1 map 1 at 0x2000) and its own BGON enable
 * mask (bit 0 N0ON, bit 1 N1ON), so there is exactly one cell/PNT/CRAM/flip/
 * dot-0 decode. The marked variant ORs an internal bit-15 opacity marker onto an
 * opaque pixel so an opaque-black CRAM entry is distinguishable from a
 * transparent one; the unmarked variant keeps the exact profile-7 output (bit 15
 * clear). */
static vs_guest_fault_kind vdp2_tile_render_internal(const vs_vdp2 *cram_state, const uint8_t *vram,
                                                     size_t vram_capacity, uint32_t pnt_base,
                                                     uint16_t scx, uint16_t scy, uint16_t bgon,
                                                     uint16_t enable_mask, int marked,
                                                     uint8_t *out_frame)
{
    for (uint32_t y = 0U; y < 224U; ++y) {
        for (uint32_t x = 0U; x < 320U; ++x) {
            const uint32_t px = ((uint32_t)scx + x) & 511U;
            const uint32_t py = ((uint32_t)scy + y) & 511U;
            const uint32_t cx = px >> 3U, cy = py >> 3U;
            uint32_t dx = px & 7U, dy = py & 7U;
            const size_t pnt_offset = (size_t)pnt_base + ((size_t)cy * 64U + (size_t)cx) * 2U;
            uint32_t palette = 0U, hflip = 0U, vflip = 0U, character = 0U, dot = 0U;
            uint16_t pnt, rgb = 0U;
            uint8_t *out;

            if (pnt_offset + 2U > vram_capacity) return VS_GUEST_FAULT_GRAPHICS_RANGE;
            pnt = (uint16_t)vdp2_word_be(vram + pnt_offset);
            /* PNCN0 supplements all zero: the pinned one-word PNT form. */
            vs_vdp2_pnt_decode(pnt, VS_VDP2_ADMITTED_PNT_SUPPLEMENT, &palette, &hflip, &vflip,
                               &character);
            if (hflip != 0U) dx = 7U - dx;
            if (vflip != 0U) dy = 7U - dy;
            if ((size_t)character * 0x20U + 32U > vram_capacity)
                return VS_GUEST_FAULT_GRAPHICS_RANGE;
            dot = vs_vdp2_cell_nibble(vram + (size_t)character * 0x20U, dx, dy);
            /* The plane's own enable bit clear makes it transparent; dot 0 is
             * the N0TPON=0/N1TPON=0 transparent code. */
            if ((bgon & enable_mask) != 0U && dot != 0U) {
                uint32_t b, g, r;
                vs_vdp2_cram_decode(cram_state->cram[vs_vdp2_palette_index(palette, dot)],
                                    NULL, &b, &g, &r);
                rgb = (uint16_t)(((b & 0x1fU) << 10U) | ((g & 0x1fU) << 5U) | (r & 0x1fU));
                if (marked) rgb |= UINT16_C(0x8000);
            }
            out = out_frame + ((size_t)y * 320U + (size_t)x) * 2U;
            out[0] = (uint8_t)(rgb >> 8U);
            out[1] = (uint8_t)rgb;
        }
    }
    return VS_GUEST_FAULT_NONE;
}

vs_guest_fault_kind vs_vdp2_tile_render(const vs_vdp2 *cram_state, const uint8_t *vram,
                                        size_t vram_capacity, uint16_t scx, uint16_t scy,
                                        uint16_t bgon, uint8_t *out_frame)
{
    return vdp2_tile_render_internal(cram_state, vram, vram_capacity, 0U, scx, scy, bgon,
                                     UINT16_C(0x0001), 0, out_frame);
}

vs_guest_fault_kind vs_vdp2_tile_render_marked(const vs_vdp2 *cram_state, const uint8_t *vram,
                                               size_t vram_capacity, uint16_t scx, uint16_t scy,
                                               uint16_t bgon, uint8_t *out_frame)
{
    return vdp2_tile_render_internal(cram_state, vram, vram_capacity, 0U, scx, scy, bgon,
                                     UINT16_C(0x0001), 1, out_frame);
}

vs_guest_fault_kind vs_vdp2_nbg1_render_marked(const vs_vdp2 *cram_state, const uint8_t *vram,
                                               size_t vram_capacity, uint32_t pnt_base,
                                               uint16_t scx, uint16_t scy, uint16_t bgon,
                                               uint8_t *out_frame)
{
    return vdp2_tile_render_internal(cram_state, vram, vram_capacity, pnt_base, scx, scy, bgon,
                                     UINT16_C(0x0002), 1, out_frame);
}

