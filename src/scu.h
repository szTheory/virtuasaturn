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
 * four-register admission above is pinned by tests/scu_raster_contract.c.
 *
 * Retail register offsets from SCU ST-097 Table 3.1 p.40 and §3.2-§3.7. All are
 * 4-byte areas; the longword-only rule is model policy. */
#define VS_SCU_D0R UINT32_C(0x000)
#define VS_SCU_D0W UINT32_C(0x004)
#define VS_SCU_D0C UINT32_C(0x008)
#define VS_SCU_D0AD UINT32_C(0x00c)
#define VS_SCU_D0EN UINT32_C(0x010)
#define VS_SCU_D0MD UINT32_C(0x014)
#define VS_SCU_D1R UINT32_C(0x020)
#define VS_SCU_D1W UINT32_C(0x024)
#define VS_SCU_D1C UINT32_C(0x028)
#define VS_SCU_D1AD UINT32_C(0x02c)
#define VS_SCU_D1EN UINT32_C(0x030)
#define VS_SCU_D1MD UINT32_C(0x034)
#define VS_SCU_D2R UINT32_C(0x040)
#define VS_SCU_D2W UINT32_C(0x044)
#define VS_SCU_D2C UINT32_C(0x048)
#define VS_SCU_D2AD UINT32_C(0x04c)
#define VS_SCU_D2EN UINT32_C(0x050)
#define VS_SCU_D2MD UINT32_C(0x054)
#define VS_SCU_DSTP UINT32_C(0x060)
#define VS_SCU_DSTA UINT32_C(0x07c)
#define VS_SCU_PPAF UINT32_C(0x080)
#define VS_SCU_PPD UINT32_C(0x084)
#define VS_SCU_PDA UINT32_C(0x088)
#define VS_SCU_PDD UINT32_C(0x08c)
#define VS_SCU_T1S UINT32_C(0x094)
#define VS_SCU_AIACK UINT32_C(0x0a8)
#define VS_SCU_ASR0 UINT32_C(0x0b0)
#define VS_SCU_ASR1 UINT32_C(0x0b4)
#define VS_SCU_AREF UINT32_C(0x0b8)
#define VS_SCU_RSEL UINT32_C(0x0c4)
#define VS_SCU_VER UINT32_C(0x0c8)

/* Synthetic raster geometry: 263 lines of 1024 ticks, 224 effective lines.
 * These are the defaults for profiles 1-12. Retail overrides the per-instance
 * geometry fields (see vs_scu_reset_pal) to the PAL 313-line model: 313 lines
 * of 1024 ticks, 49.92 Hz. PAL timing is model policy, not a hardware-timing
 * claim; the geometry is a pure function of the deterministic tick. */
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
/* Source-table index 4 is the SMPC (System Manager, SCU ST-097 Table 2.1
 * p.27): vector 0x47, level 8, masked by IMS bit 7 and reported in IST bit 7.
 * It is raised by an INTBACK command completion, never by a raster event.
 * Index 5 is the external A-Bus input 16 (External Interrupt 00, vector 0x50,
 * level 7, masked by IMS bit 15). The table order is the fixed tie order
 * because the levels descend. */
#define VS_SCU_SOURCE_SMPC 4U
#define VS_SCU_SOURCE_EXTERNAL0 5U
/* IST/IMS bit 7 is the SMPC source's pending/mask bit (table index 4). */
#define VS_SCU_SMPC_BIT 7U

/* Raster and SCU interrupt-source state. Phase is a pure function of the tick
 * since load/reset; raised/accepted count the six modeled sources (four
 * internal, the SMPC and external input 16) and sleep_ticks counts ticks spent
 * waiting. ims is 1 = masked, ist is 1 = pending.
 *
 * Staged IMS model policy: vs_scu_tick applies a pending IMS write at the next
 * tick boundary, before delivery. An enabled (0) source's pending IST bit is
 * cleared by that write, keeping the profiles 1-6 Phase-72 rule. The SMPC
 * source (IST bit 7) is the exception: its pending bit is raised by an INTBACK
 * completion and the IMS application keeps it, so a completion that lands
 * while IMS bit 7 is masked is still pending after the guest's later unmask.
 * It is cleared by a successful delivery (vs_scu_accept) or by a guest IST
 * write of 0 (retail only). External status bits 16-31 are never cleared by an
 * internal-mask update; selection still gates them on IMS bit 15. */
typedef struct {
    uint32_t ims, ist, pending_ims, ims_pending;
    uint32_t t0c, t1md, timer0_counter;
    /* Retail-only SCU block state. DMA/DSP are plain state: no transfer runs
     * and no DSP program executes. Undefined manual resets use 0 as documented
     * model policy. */
    uint32_t dma_r[3], dma_w[3], dma_c[3], dma_ad[3], dma_en[3], dma_md[3];
    uint32_t dstp;
    uint32_t ppaf, ppd, pda, pdd;
    uint32_t t1s;
    uint32_t aiack;
    uint32_t asr0, asr1, aref;
    uint32_t rsel;
    uint64_t raised[6], accepted[6], sleep_ticks;
    uint32_t last_line, last_tick_in_line;
    /* Raster geometry. vs_scu_reset installs the profiles 1-12 defaults;
     * vs_scu_reset_pal installs the labelled PAL model at retail reset. A
     * zero ticks_per_line or ticks_per_frame means "uninitialized geometry" and
     * resolves to the default macro set, so a stack vs_scu that was memset but
     * never reset still behaves exactly like the 263-line defaults. */
    uint32_t frame_lines, ticks_per_line, hblank_tick;
    uint32_t vblank_in_line, vblank_out_line;
    uint64_t ticks_per_frame;
    uint32_t pal;
} vs_scu;

void vs_scu_reset(vs_scu *s);
/* Retail reset: vs_scu_reset, then the labelled PAL model geometry. 313 lines
 * of 1024 ticks (49.92 Hz) derived from ticks_per_frame; PAL bit 1. Model
 * policy, not a hardware-timing claim. A frame length that is zero or not a
 * whole number of frame lines is refused: the 263-line defaults stay installed
 * so no later tick divides by zero or underflows frame_lines. */
void vs_scu_reset_pal(vs_scu *s, uint64_t ticks_per_frame);
/* One call per consumed tick, before the CPU step. Returns the TVSTAT shadow
 * word (VBLANK bit 3, HBLANK bit 2, ODD bit 1, PAL bit 0). */
uint16_t vs_scu_tick(vs_scu *s, uint64_t tick, uint32_t disp);

/* Guest window admission: longword-only, 4-byte aligned, typed faults with no
 * partial commit. IMS is write-only. This profile-6 admission refuses IST
 * writes; the retail admission below follows ST-097 Table 3.8, where writing 0
 * to IST resets a bit and writing 1 keeps it. */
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
/* Clears only the taken source's IST bit and counts it; called by the
 * production delivery path on a successful entry. Accepting the external
 * source clears IST bit 16. */
void vs_scu_accept(vs_scu *s, uint32_t source_index);

/* Source table accessors: the interrupt level and vector for a table index
 * (0-5). An out-of-range index returns 0. */
uint32_t vs_scu_source_level(uint32_t source_index);
uint32_t vs_scu_source_vector(uint32_t source_index);

/* Raises one modelled source: sets its IST bit from the source table and
 * counts the raise. An out-of-range index changes nothing. The SMPC source is
 * raised here on an INTBACK completion; the external source is raised through
 * vs_scu_raise_external. */
void vs_scu_raise(vs_scu *s, uint32_t source_index);

/* Highest-level pending unmasked source whose level exceeds sr_level (SR I3-I0).
 * Fixed tie order: VBlank-IN, VBlank-OUT, HBlank-IN, Timer 0, SMPC, external
 * input 16. Returns 1 and stores the source index, or returns 0 when no source
 * is eligible. */
int vs_scu_select_source(const vs_scu *s, uint32_t sr_level, uint32_t *out_source_index);

/* Frame-scoped wake predicate: the highest level (12-15, 8 for a pending SMPC
 * source, or 7 for a pending external input) of a source pending now or able to
 * occur later this frame, unmasked and above sr_level; 0 means terminal. Pure
 * read of device state; called only for profile 6 and retail. */
uint32_t vs_scu_wakeable_level(const vs_scu *s, uint32_t sr_level);

/* Raises the modelled external A-Bus input: sets IST bit 16 and counts the
 * raise. Only input 16 is modelled, and only on a retail instance; any other
 * input or instance returns 0 and changes nothing. */
int vs_scu_raise_external(vs_instance *instance, uint32_t input);

/* Raises SCU internal source 7 (SMPC) on a retail instance through the one
 * source table. The INTBACK completion uses it, and --scu-self-test calls it
 * to prove the source-table delivery independently of the command engine; any
 * other instance returns 0 and changes nothing. */
int vs_scu_raise_smpc(vs_instance *instance);

#endif
