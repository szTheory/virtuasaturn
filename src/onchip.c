#include "onchip.h"

/* Reset values are source facts from the Hitachi SH7095 manual: Table 7.2
 * (BSC), Table 8.1 (CCR), Table 14.1 (SBYCR) and Appendix B. SBYCR §14.2.1
 * prints 0x00 while Table 14.1 prints 0x60; the table value is used and the
 * conflict is recorded rather than silently resolved. Plan 02 fills the FRT,
 * INTC and DMAC state; Plan 03 owns the discovery count. */
void vs_onchip_reset(vs_onchip *s)
{
    if (s == NULL) return;
    s->bcr1 = UINT16_C(0x03F0);
    s->bcr2 = UINT16_C(0x00FC);
    s->wcr = UINT16_C(0xAAFF);
    s->mcr = UINT16_C(0x0000);
    s->rtcsr = UINT16_C(0x0000);
    s->rtcnt = UINT16_C(0x0000);
    s->rtcor = UINT16_C(0x0000);
    s->sbycr = UINT8_C(0x60);
    s->ccr = UINT8_C(0x00);

    s->frt_tier = UINT8_C(0x00);
    s->frt_ftcsr = UINT8_C(0x00);
    s->frt_tcr = UINT8_C(0x00);
    s->frt_tocr = UINT8_C(0x00);
    s->frt_frc = UINT16_C(0x0000);
    s->frt_ocra = UINT16_C(0x0000);
    s->frt_ocrb = UINT16_C(0x0000);
    s->frt_ficr = UINT16_C(0x0000);
    s->intc_ipra = UINT16_C(0x0000);
    s->intc_iprb = UINT16_C(0x0000);
    s->intc_vcra = UINT16_C(0x0000);
    s->intc_vcrb = UINT16_C(0x0000);
    s->intc_vcrc = UINT16_C(0x0000);
    s->intc_vcrd = UINT16_C(0x0000);
    s->intc_icr = UINT16_C(0x0000);
    s->intc_vcrwdt = UINT16_C(0x0000);
    s->intc_vcrdiv = UINT32_C(0);
    s->intc_vcr_dma0 = UINT32_C(0);
    s->intc_vcr_dma1 = UINT32_C(0);
    s->dmac_sar[0] = s->dmac_sar[1] = UINT32_C(0);
    s->dmac_dar[0] = s->dmac_dar[1] = UINT32_C(0);
    s->dmac_tcr[0] = s->dmac_tcr[1] = UINT32_C(0);
    s->dmac_chcr[0] = s->dmac_chcr[1] = UINT32_C(0);
    s->dmac_dmaor = UINT32_C(0);
    s->dmac_drcr[0] = s->dmac_drcr[1] = UINT8_C(0);

    s->discovery_count = UINT32_C(0);
}

int vs_onchip_in_window(uint32_t address)
{
    /* The top of the window is the inclusive 32-bit maximum, so the distance
     * from the base is the only comparison that can fail. */
    return (uint64_t)address - (uint64_t)VS_ONCHIP_WINDOW_BASE <=
           (uint64_t)VS_ONCHIP_WINDOW_END - (uint64_t)VS_ONCHIP_WINDOW_BASE;
}

/* SH7095 Table 4.6: the low half admits byte and word accesses only, and the
 * high half admits word and longword accesses only. A wrong width is a typed
 * refusal with no partial commit. An unmodelled offset is refused rather than
 * returning a synthesized zero. */
int vs_onchip_read(vs_onchip *s, uint32_t address, size_t size, uint32_t *value,
                   uint32_t pc, uint64_t tick)
{
    (void)pc;
    (void)tick;
    if (s == NULL || value == NULL) return 0;
    if (!vs_onchip_in_window(address)) return 0;

    if (address < VS_ONCHIP_LOW_HALF_END) {
        if (size != 1U && size != 2U) return 0;
        if (address == VS_ONCHIP_WINDOW_BASE + VS_ONCHIP_CCR_OFFSET && size == 1U) {
            /* CP (bit 5) is always read as 0. */
            *value = (uint32_t)(s->ccr & UINT8_C(0xDF));
            return 1;
        }
        return 0;
    }

    if (size != 2U && size != 4U) return 0;
    if (address == VS_ONCHIP_WINDOW_BASE + VS_ONCHIP_BCR1_OFFSET && size == 4U) {
        /* The 32-bit read returns the 16-bit register with a zero top word. */
        *value = (uint32_t)s->bcr1;
        return 1;
    }
    if (address == VS_ONCHIP_WINDOW_BASE + VS_ONCHIP_BCR1_HIGH_OFFSET && size == 2U) {
        /* The +2 word read is the read-only half of the BSC register. */
        *value = (uint32_t)s->bcr1;
        return 1;
    }
    return 0;
}

int vs_onchip_write(vs_onchip *s, uint32_t address, size_t size, uint32_t value,
                    uint32_t pc, uint64_t tick)
{
    (void)pc;
    (void)tick;
    if (s == NULL) return 0;
    if (!vs_onchip_in_window(address)) return 0;

    if (address < VS_ONCHIP_LOW_HALF_END) {
        if (size != 1U && size != 2U) return 0;
        if (address == VS_ONCHIP_WINDOW_BASE + VS_ONCHIP_CCR_OFFSET && size == 1U) {
            /* Store bits 7,6,4,3,2,1,0; CP (bit 5) is ignored. */
            s->ccr = (uint8_t)(value & UINT32_C(0xDF));
            return 1;
        }
        return 0;
    }

    if (size != 2U && size != 4U) return 0;
    if (address == VS_ONCHIP_WINDOW_BASE + VS_ONCHIP_BCR1_OFFSET && size == 4U) {
        /* A 32-bit BSC write is accepted only with the 0xA55A unlock word.
         * MASTER (bit 15), reserved bits 14/13 and bit 3 read 0. */
        if ((value >> 16U) != UINT32_C(0xA55A)) return 0;
        s->bcr1 = (uint16_t)(value & UINT32_C(0x1FF7));
        return 1;
    }
    return 0;
}
