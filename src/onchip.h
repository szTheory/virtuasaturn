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
#define VS_ONCHIP_CCR_OFFSET UINT32_C(0x092)      /* 0xFFFFFE92 */
#define VS_ONCHIP_BCR1_OFFSET UINT32_C(0x1E0)     /* 0xFFFFFFE0 */
#define VS_ONCHIP_BCR1_HIGH_OFFSET UINT32_C(0x1E2) /* 0xFFFFFFE2 */

/* Reset values are source facts from the Hitachi SH7095 manual: Table 7.2
 * (BSC), Table 8.1 (CCR), Table 14.1 (SBYCR) and Appendix B. The FRT, INTC and
 * DMAC fields are reserved for Plan 02; the discovery count is reserved for
 * Plan 03. They stay zero until those plans model them. */
typedef struct {
    uint16_t bcr1, bcr2, wcr, mcr, rtcsr, rtcnt, rtcor;
    uint8_t sbycr; /* Table 14.1 says 0x60; §14.2.1 says 0x00 (documented conflict). */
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
