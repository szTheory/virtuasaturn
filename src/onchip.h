#ifndef VIRTUASATURN_ONCHIP_H
#define VIRTUASATURN_ONCHIP_H

/*
 * Internal SH-2 on-chip register seam (Phase 70, BOOT-04).
 *
 * INTERNAL: this header is not installed and is not part of include/virtuasaturn/core.h.
 * Symbols are prefixed vs_onchip_ and are non-static only so src/core.c can call
 * them. Every function takes state the caller owns (a vs_onchip block or an
 * instance that consumers cannot construct), and none is a supported interface.
 *
 * The block is retail-instance state only. Profiles 1-12 never touch it, so their
 * behavior stays byte-identical.
 */

#include <stddef.h>
#include <stdint.h>

#define VS_ONCHIP_WINDOW_BASE UINT32_C(0xFFFFFE00)
#define VS_ONCHIP_WINDOW_END UINT32_C(0xFFFFFFFF)
#define VS_ONCHIP_LOW_HALF_END UINT32_C(0xFFFFFF00)

/* Offsets from VS_ONCHIP_WINDOW_BASE. */

/* BSC (Table 7.2): a 16-bit register at the 32-bit base address. A 16-bit read
 * at base + 2 returns the same value; a 16-bit write is refused. */
#define VS_ONCHIP_BCR1_OFFSET UINT32_C(0x1E0)      /* 0xFFFFFFE0 */
#define VS_ONCHIP_BCR1_HIGH_OFFSET UINT32_C(0x1E2) /* 0xFFFFFFE2 */
#define VS_ONCHIP_BCR2_OFFSET UINT32_C(0x1E4)      /* 0xFFFFFFE4 */
#define VS_ONCHIP_BCR2_HIGH_OFFSET UINT32_C(0x1E6) /* 0xFFFFFFE6 */
#define VS_ONCHIP_WCR_OFFSET UINT32_C(0x1E8)       /* 0xFFFFFFE8 */
#define VS_ONCHIP_WCR_HIGH_OFFSET UINT32_C(0x1EA)  /* 0xFFFFFFEA */
#define VS_ONCHIP_MCR_OFFSET UINT32_C(0x1EC)       /* 0xFFFFFFEC */
#define VS_ONCHIP_MCR_HIGH_OFFSET UINT32_C(0x1EE)  /* 0xFFFFFFEE */
#define VS_ONCHIP_RTCSR_OFFSET UINT32_C(0x1F0)     /* 0xFFFFFFF0 */
#define VS_ONCHIP_RTCSR_HIGH_OFFSET UINT32_C(0x1F2)/* 0xFFFFFFF2 */
#define VS_ONCHIP_RTCNT_OFFSET UINT32_C(0x1F4)     /* 0xFFFFFFF4 */
#define VS_ONCHIP_RTCNT_HIGH_OFFSET UINT32_C(0x1F6)/* 0xFFFFFFF6 */
#define VS_ONCHIP_RTCOR_OFFSET UINT32_C(0x1F8)     /* 0xFFFFFFF8 */
#define VS_ONCHIP_RTCOR_HIGH_OFFSET UINT32_C(0x1FA)/* 0xFFFFFFFA */

/* Low half: byte/word registers. */
#define VS_ONCHIP_TIER_OFFSET UINT32_C(0x010)  /* 0xFFFFFE10 */
#define VS_ONCHIP_FTCSR_OFFSET UINT32_C(0x011) /* 0xFFFFFE11 */
#define VS_ONCHIP_FRC_OFFSET UINT32_C(0x012)   /* 0xFFFFFE12/13 */
#define VS_ONCHIP_OCR_OFFSET UINT32_C(0x014)   /* 0xFFFFFE14/15, OCRA or OCRB */
#define VS_ONCHIP_TCR_OFFSET UINT32_C(0x016)   /* 0xFFFFFE16 */
#define VS_ONCHIP_TOCR_OFFSET UINT32_C(0x017)  /* 0xFFFFFE17 */
#define VS_ONCHIP_FICR_OFFSET UINT32_C(0x018)  /* 0xFFFFFE18/19, read-only */
#define VS_ONCHIP_SBYCR_OFFSET UINT32_C(0x091) /* 0xFFFFFE91, byte only */
#define VS_ONCHIP_CCR_OFFSET UINT32_C(0x092)   /* 0xFFFFFE92, byte only */

/*
 * Reset values are source facts from the Hitachi SH7095 manual: Table 7.2
 * (BSC), Table 8.1 (CCR), Table 11.2 (FRT) and Table 14.2 (SBYCR). The INTC
 * and DMAC fields are reserved for Task 2 and stay zero until it models them.
 *
 * Model policy, stated so it is never mistaken for a device value:
 *   - SBYCR uses the Table 14.2 value 0x60; §14.2.1 prints 0x00 (and marks bit 5
 *     reserved). The conflict is recorded, not silently resolved.
 *   - FRT TOCR.OCRS is bit 4 (Table 11.2 / §11.2.7). The plan text's "bit 0"
 *     was a shorthand error; the manual bit position is used.
 *   - The FRT input capture register is ICR in Table 11.2; the plan and research
 *     call it FICR. The field keeps the plan's name and the manual name is noted.
 *
 * Plain-state policy: FRC does not count and no compare or overflow interrupt
 * is delivered. A read of a modelled static register (FRC, FTCSR, FICR) still
 * advances the guest one instruction per access; `--trace-on-chip` (Plan 03)
 * logs the access, so a later poll is named in the record rather than stalling
 * anonymously.
 */
typedef struct {
    uint16_t bcr1, bcr2, wcr, mcr, rtcsr, rtcnt, rtcor;
    uint8_t sbycr; /* Table 14.2 says 0x60; §14.2.1 says 0x00 (documented conflict). */
    uint8_t ccr;   /* Table 8.1; CP (bit 5) always reads 0. */

    uint8_t frt_tier, frt_ftcsr, frt_tcr, frt_tocr;
    uint16_t frt_frc, frt_ocra, frt_ocrb, frt_ficr;
    uint16_t intc_ipra, intc_iprb, intc_vcra, intc_vcrb, intc_vcrc, intc_vcrd;
    uint16_t intc_icr, intc_vcrwdt;
    uint32_t intc_vcrdiv, intc_vcr_dma0, intc_vcr_dma1;
    uint32_t dmac_sar[2], dmac_dar[2], dmac_tcr[2], dmac_chcr[2], dmac_dmaor;
    uint8_t dmac_drcr[2];

    uint32_t discovery_count;
} vs_onchip;

/* Restores the manual's reset values. */
void vs_onchip_reset(vs_onchip *s);

/* Returns 1 for an address inside 0xFFFFFE00-0xFFFFFFFF. */
int vs_onchip_in_window(uint32_t address);

/* A guest data read of width 1, 2 or 4. Returns 1 and stores the value, or
 * returns 0 on a refusal; a refusal never writes *value. pc and tick are
 * reserved for the discovery log (Plan 03). */
int vs_onchip_read(vs_onchip *s, uint32_t address, size_t size, uint32_t *value,
                   uint32_t pc, uint64_t tick);

/* A guest data write of width 1, 2 or 4. Returns 1 when the write was
 * performed, or 0 on a refusal; a refusal mutates nothing. pc and tick are
 * reserved for the discovery log (Plan 03). */
int vs_onchip_write(vs_onchip *s, uint32_t address, size_t size, uint32_t value,
                    uint32_t pc, uint64_t tick);

#endif
