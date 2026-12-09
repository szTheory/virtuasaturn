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
