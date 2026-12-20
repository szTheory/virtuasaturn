#ifndef VIRTUASATURN_SCU_H
#define VIRTUASATURN_SCU_H

/* Private SCU seam for profile 6; this header is not installed. The functions
 * still have external linkage in the installed archive, so they carry the
 * project's vs_scu_ prefix; they are not public API. */
#include <stddef.h>
#include <stdint.h>

#include "virtuasaturn/core.h"

/* Cache-through SCU interrupt-source window. Only the four modeled registers
 * (T0C, T1MD, IMS, IST) are admitted; the 0x05fe.... alias is never admitted. */
#define VS_SCU_REG_BASE UINT32_C(0x25fe0000)
#define VS_SCU_REG_BYTES UINT32_C(0x100)
#define VS_SCU_T0C UINT32_C(0x090)
#define VS_SCU_T1MD UINT32_C(0x098)
#define VS_SCU_IMS UINT32_C(0x0a0)
#define VS_SCU_IST UINT32_C(0x0a4)
/* Retail-only admission. SCU ST-097 §3.7 p.73: SDRAM Select, 32-bit, reset 0,
 * bit 0 R/W and bits 31-1 read 0. The retail path exists because the profile-6
 * four-register admission above is pinned by tests/scu_raster_contract.c. */
#define VS_SCU_RSEL UINT32_C(0x0c4)

/* Synthetic raster geometry: 263 lines of 1024 ticks, 224 effective lines. */
#define VS_SCU_TICKS_PER_LINE UINT32_C(1024)
#define VS_SCU_FRAME_LINES UINT32_C(263)
#define VS_SCU_EFFECTIVE_LINES UINT32_C(224)
#define VS_SCU_HBLANK_TICK UINT32_C(768)
#define VS_SCU_VBLANK_IN_LINE UINT32_C(224)
#define VS_SCU_VBLANK_OUT_LINE UINT32_C(262)
#define VS_SCU_TICKS_PER_FRAME UINT64_C(269312)

/* IST/IMS source bits 0-3: V-Blank-IN, V-Blank-OUT, H-Blank-IN, Timer 0. */
#define VS_SCU_SOURCE_VBLANK_IN 0U
#define VS_SCU_SOURCE_VBLANK_OUT 1U
#define VS_SCU_SOURCE_HBLANK_IN 2U
#define VS_SCU_SOURCE_TIMER0 3U

/* Raster and SCU interrupt-source state. Phase is a pure function of the tick
 * since load/reset; raised/accepted count the four modeled sources and
 * sleep_ticks counts ticks spent waiting. ims is 1 = masked, ist is 1 = pending. */
typedef struct {
    uint32_t ims, ist, pending_ims, ims_pending;
    uint32_t t0c, t1md, timer0_counter;
    uint32_t rsel;
    uint64_t raised[4], accepted[4], sleep_ticks;
    uint32_t last_line, last_tick_in_line;
} vs_scu;

void vs_scu_reset(vs_scu *s);
/* One call per consumed tick, before the CPU step. Returns the TVSTAT shadow
 * word (VBLANK bit 3, HBLANK bit 2, ODD bit 1, PAL bit 0). */
uint16_t vs_scu_tick(vs_scu *s, uint64_t tick, uint32_t disp);

/* Guest window admission: longword-only, 4-byte aligned, typed faults with no
 * partial commit. IMS is write-only, IST is read-only. */
int vs_scu_in_window(uint32_t address);
vs_guest_fault_kind vs_scu_read(const vs_scu *s, uint32_t address, size_t size,
                                uint32_t *value, uint32_t *fault_address);
vs_guest_fault_kind vs_scu_write(vs_scu *s, uint32_t address, size_t size,
                                 uint32_t value, uint32_t *fault_address);

/* Retail-only admission (exact is_retail_profile gate). The same window,
 * longword-only and 4-byte aligned, but the manual's block instead of the four
 * pinned profile-6 registers. A refused access reports a typed fault and
 * commits nothing; vs_scu_retail_modelled_offset distinguishes a modelled
 * register's access-class refusal from an unmodelled offset. */
vs_guest_fault_kind vs_scu_retail_read(const vs_scu *s, uint32_t address, size_t size,
                                       uint32_t *value, uint32_t *fault_address);
vs_guest_fault_kind vs_scu_retail_write(vs_scu *s, uint32_t address, size_t size,
                                        uint32_t value, uint32_t *fault_address);
int vs_scu_retail_modelled_offset(uint32_t offset);
/* Clears only the taken source bit and counts it; called by the production
 * delivery path on a successful entry. */
void vs_scu_accept(vs_scu *s, uint32_t source_index);

/* Highest-level pending unmasked source whose level exceeds sr_level (SR I3-I0).
 * Fixed tie order: VBlank-IN, VBlank-OUT, HBlank-IN, Timer 0. Returns 1 and
 * stores the source index, or returns 0 when no source is eligible. */
int vs_scu_select_source(const vs_scu *s, uint32_t sr_level, uint32_t *out_source_index);

/* Frame-scoped wake predicate: the highest level (12-15) of a source pending
 * now or able to occur later this frame, unmasked and above sr_level; 0 means
 * terminal. Pure read of device state; called only for profile 6. */
uint32_t vs_scu_wakeable_level(const vs_scu *s, uint32_t sr_level);

#endif
