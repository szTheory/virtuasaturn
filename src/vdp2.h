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

#endif
