#include "onchip.h"

/* Clear one discovery list. The four access lists (on-chip, SCU, VDP2, SMPC)
 * share the entry shape and bound; each keeps its own count and array. */
static void discovery_clear(vs_onchip_discovery_entry *entries, uint32_t *count)
{
    uint32_t index;

    *count = UINT32_C(0);
    for (index = 0U; index < VS_ONCHIP_DISCOVERY_MAX; ++index) {
        entries[index].tick = UINT64_C(0);
        entries[index].pc = UINT32_C(0);
        entries[index].address = UINT32_C(0);
        entries[index].width = UINT8_C(0);
        entries[index].write = UINT8_C(0);
    }
}

/* The shared dedup/store body: append the first occurrence of a distinct
 * (address, width, write) tuple and return 1 for a known or newly stored
 * tuple. Return 0 only when the list is full and the tuple is new. */
static int discovery_record_into(vs_onchip_discovery_entry *entries, uint32_t *count,
                                 uint32_t address, size_t width, int write,
                                 uint32_t pc, uint64_t tick)
{
    const uint8_t stored_width = (uint8_t)width;
    const uint8_t stored_write = write != 0 ? UINT8_C(1) : UINT8_C(0);
    uint32_t index;

    if (entries == NULL || count == NULL) return 0;
    for (index = 0U; index < *count; ++index) {
        const vs_onchip_discovery_entry *entry = &entries[index];
        if (entry->address == address && entry->width == stored_width &&
            entry->write == stored_write)
            return 1;
    }
    if (*count >= VS_ONCHIP_DISCOVERY_MAX) return 0;
    entries[*count].tick = tick;
    entries[*count].pc = pc;
    entries[*count].address = address;
    entries[*count].width = stored_width;
    entries[*count].write = stored_write;
    ++*count;
    return 1;
}

/* Clear the SMPC command log; it has its own entry type and count. */
static void smpc_command_clear(vs_onchip_smpc_command_entry *entries, uint32_t *count)
{
    uint32_t index;
    size_t byte_index;

    *count = UINT32_C(0);
    for (index = 0U; index < VS_ONCHIP_DISCOVERY_MAX; ++index) {
        entries[index].tick = UINT64_C(0);
        entries[index].pc = UINT32_C(0);
        entries[index].command = UINT8_C(0);
        for (byte_index = 0U; byte_index < sizeof entries[index].ireg; ++byte_index)
            entries[index].ireg[byte_index] = UINT8_C(0);
    }
}

/* Dedup/store for the command log: the tuple is the command byte plus the seven
 * IREG bytes. Return 1 for a known or newly stored tuple and 0 only when the
 * list is full and the tuple is new. */
static int smpc_command_record_into(vs_onchip_smpc_command_entry *entries,
                                    uint32_t *count, uint8_t command,
                                    const uint8_t ireg[7], uint32_t pc,
                                    uint64_t tick)
{
    uint32_t index;
    size_t byte_index;

    if (entries == NULL || count == NULL || ireg == NULL) return 0;
    for (index = 0U; index < *count; ++index) {
        int same = entries[index].command == command;

        for (byte_index = 0U; same && byte_index < sizeof entries[index].ireg;
             ++byte_index)
            same = entries[index].ireg[byte_index] == ireg[byte_index];
        if (same) return 1;
    }
    if (*count >= VS_ONCHIP_DISCOVERY_MAX) return 0;
    entries[*count].tick = tick;
    entries[*count].pc = pc;
    entries[*count].command = command;
    for (byte_index = 0U; byte_index < sizeof entries[*count].ireg; ++byte_index)
        entries[*count].ireg[byte_index] = ireg[byte_index];
    ++*count;
    return 1;
}

/* Clear the CD command log; it has its own entry type and count. */
static void cd_command_clear(vs_onchip_cd_command_entry *entries, uint32_t *count)
{
    uint32_t index;

    *count = UINT32_C(0);
    for (index = 0U; index < VS_ONCHIP_DISCOVERY_MAX; ++index) {
        entries[index].tick = UINT64_C(0);
        entries[index].pc = UINT32_C(0);
        entries[index].command = UINT8_C(0);
        entries[index].cr[0] = UINT16_C(0);
        entries[index].cr[1] = UINT16_C(0);
        entries[index].cr[2] = UINT16_C(0);
        entries[index].cr[3] = UINT16_C(0);
        entries[index].status = UINT16_C(0);
        entries[index].refusal = UINT8_C(0);
    }
}

/* Whether a CD command tuple is known or the log has room. This mirrors the
 * store contract without storing, so a full log can refuse a new tuple before
 * the CR4 write latches or triggers anything. */
static int cd_command_known(const vs_onchip_cd_command_entry *entries,
                            uint32_t count, uint8_t command, const uint16_t cr[4])
{
    uint32_t index;

    for (index = 0U; index < count; ++index) {
        const vs_onchip_cd_command_entry *entry = &entries[index];
        if (entry->command == command && entry->cr[0] == cr[0] &&
            entry->cr[1] == cr[1] && entry->cr[2] == cr[2] &&
            entry->cr[3] == cr[3])
            return 1;
    }
    return 0;
}

/* Dedup/store for the CD command log: the tuple is the command byte plus the
 * four CR values. Return 1 for a known or newly stored tuple and 0 only when
 * the list is full and the tuple is new. */
static int cd_command_record_into(vs_onchip_cd_command_entry *entries,
                                  uint32_t *count, uint8_t command,
                                  const uint16_t cr[4], uint16_t status,
                                  uint8_t refusal, uint32_t pc, uint64_t tick)
{
    if (entries == NULL || count == NULL || cr == NULL) return 0;
    if (cd_command_known(entries, *count, command, cr)) return 1;
    if (*count >= VS_ONCHIP_DISCOVERY_MAX) return 0;
    entries[*count].tick = tick;
    entries[*count].pc = pc;
    entries[*count].command = command;
    entries[*count].cr[0] = cr[0];
    entries[*count].cr[1] = cr[1];
    entries[*count].cr[2] = cr[2];
    entries[*count].cr[3] = cr[3];
    entries[*count].status = status;
    entries[*count].refusal = refusal;
    ++*count;
    return 1;
}

/* Reset values are source facts from the Hitachi SH7095 manual: Table 5.2
 * (INTC), Table 7.2 (BSC), Table 8.1 (CCR), Table 9.2 (DMAC), Table 11.2 (FRT)
 * and Table 14.2 (SBYCR). SBYCR §14.2.1 prints 0x00 while Table 14.2 prints
 * 0x60; the table value is used and the conflict is recorded rather than
 * silently resolved. Undefined reset values (SAR/DAR/TCR, VCRDIV, VCRDMA0/1)
 * use 0 as documented model policy, never a fabricated device value. */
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

    s->frt_tier = UINT8_C(0x01);   /* bit 0 is reserved and reads 1 */
    s->frt_ftcsr = UINT8_C(0x00);
    s->frt_tcr = UINT8_C(0x00);
    s->frt_tocr = UINT8_C(0xE0);   /* bits 7-5 reserved and read 1 */
    s->frt_frc = UINT16_C(0x0000);
    s->frt_ocra = UINT16_C(0xFFFF);
    s->frt_ocrb = UINT16_C(0xFFFF);
    s->frt_ficr = UINT16_C(0x0000); /* input capture register ICR, read-only */
    s->intc_ipra = UINT16_C(0x0000);
    s->intc_iprb = UINT16_C(0x0000);
    s->intc_vcra = UINT16_C(0x0000);
    s->intc_vcrb = UINT16_C(0x0000);
    s->intc_vcrc = UINT16_C(0x0000);
    s->intc_vcrd = UINT16_C(0x0000);
    s->intc_icr = UINT16_C(0x8000); /* NMIL fixed high (policy); NMIE/VECMD 0 */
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

    s->discovery = 0;
    discovery_clear(s->discovery_entries, &s->discovery_count);
    discovery_clear(s->scu_discovery_entries, &s->scu_discovery_count);
    discovery_clear(s->vdp2_discovery_entries, &s->vdp2_discovery_count);
    discovery_clear(s->smpc_discovery_entries, &s->smpc_discovery_count);
    smpc_command_clear(s->smpc_command_entries, &s->smpc_command_count);
    discovery_clear(s->cd_discovery_entries, &s->cd_discovery_count);
    cd_command_clear(s->cd_command_entries, &s->cd_command_count);
}

int vs_onchip_in_window(uint32_t address)
{
    /* The top of the window is the inclusive 32-bit maximum, so the distance
     * from the base is the only comparison that can fail. */
    return (uint64_t)address - (uint64_t)VS_ONCHIP_WINDOW_BASE <=
           (uint64_t)VS_ONCHIP_WINDOW_END - (uint64_t)VS_ONCHIP_WINDOW_BASE;
}

static int address_in_range(uint32_t address, uint32_t base, uint32_t end)
{
    return (uint64_t)address - (uint64_t)base <=
           (uint64_t)end - (uint64_t)base;
}

int vs_onchip_in_cache_window(uint32_t address)
{
    return address_in_range(address, VS_ONCHIP_CACHE_ADDRESS_BASE,
                            VS_ONCHIP_CACHE_ADDRESS_END) ||
           address_in_range(address, VS_ONCHIP_CACHE_DATA_BASE,
                            VS_ONCHIP_CACHE_DATA_END) ||
           address_in_range(address, VS_ONCHIP_CACHE_PURGE_BASE,
                            VS_ONCHIP_CACHE_PURGE_END) ||
           address_in_range(address, VS_ONCHIP_SDRAM_MODE_BASE,
                            VS_ONCHIP_SDRAM_MODE_END);
}

/* The documented widths are longword for the three cache spaces and word for
 * the SDRAM-mode window. There is no state to mutate: the no-op is the point. */
int vs_onchip_cache_read(uint32_t address, size_t size, uint32_t *value)
{
    if (value == NULL) return 0;
    if (address_in_range(address, VS_ONCHIP_CACHE_ADDRESS_BASE,
                         VS_ONCHIP_CACHE_ADDRESS_END) ||
        address_in_range(address, VS_ONCHIP_CACHE_DATA_BASE,
                         VS_ONCHIP_CACHE_DATA_END) ||
        address_in_range(address, VS_ONCHIP_CACHE_PURGE_BASE,
                         VS_ONCHIP_CACHE_PURGE_END)) {
        if (size != 4U) return 0;
        *value = UINT32_C(0);
        return 1;
    }
    if (address_in_range(address, VS_ONCHIP_SDRAM_MODE_BASE,
                         VS_ONCHIP_SDRAM_MODE_END)) {
        if (size != 2U) return 0;
        *value = UINT32_C(0);
        return 1;
    }
    return 0;
}

int vs_onchip_cache_write(uint32_t address, size_t size)
{
    if (address_in_range(address, VS_ONCHIP_CACHE_ADDRESS_BASE,
                         VS_ONCHIP_CACHE_ADDRESS_END) ||
        address_in_range(address, VS_ONCHIP_CACHE_DATA_BASE,
                         VS_ONCHIP_CACHE_DATA_END) ||
        address_in_range(address, VS_ONCHIP_CACHE_PURGE_BASE,
                         VS_ONCHIP_CACHE_PURGE_END)) {
        return size == 4U;
    }
    if (address_in_range(address, VS_ONCHIP_SDRAM_MODE_BASE,
                         VS_ONCHIP_SDRAM_MODE_END)) {
        return size == 2U;
    }
    return 0;
}

void vs_onchip_discovery_enable(vs_onchip *s)
{
    if (s == NULL) return;
    s->discovery = 1;
    discovery_clear(s->discovery_entries, &s->discovery_count);
    discovery_clear(s->scu_discovery_entries, &s->scu_discovery_count);
    discovery_clear(s->vdp2_discovery_entries, &s->vdp2_discovery_count);
    discovery_clear(s->smpc_discovery_entries, &s->smpc_discovery_count);
    smpc_command_clear(s->smpc_command_entries, &s->smpc_command_count);
    discovery_clear(s->cd_discovery_entries, &s->cd_discovery_count);
    cd_command_clear(s->cd_command_entries, &s->cd_command_count);
}

int vs_onchip_discovery_record(vs_onchip *s, uint32_t address, size_t width,
                               int write, uint32_t pc, uint64_t tick)
{
    if (s == NULL) return 0;
    return discovery_record_into(s->discovery_entries, &s->discovery_count,
                                 address, width, write, pc, tick);
}

int vs_onchip_discovery_record_scu(vs_onchip *s, uint32_t address, size_t width,
                                   int write, uint32_t pc, uint64_t tick)
{
    if (s == NULL) return 0;
    return discovery_record_into(s->scu_discovery_entries, &s->scu_discovery_count,
                                 address, width, write, pc, tick);
}

int vs_onchip_discovery_record_vdp2(vs_onchip *s, uint32_t address, size_t width,
                                    int write, uint32_t pc, uint64_t tick)
{
    if (s == NULL) return 0;
    return discovery_record_into(s->vdp2_discovery_entries, &s->vdp2_discovery_count,
                                 address, width, write, pc, tick);
}

int vs_onchip_discovery_record_smpc(vs_onchip *s, uint32_t address, size_t width,
                                    int write, uint32_t pc, uint64_t tick)
{
    if (s == NULL) return 0;
    return discovery_record_into(s->smpc_discovery_entries, &s->smpc_discovery_count,
                                 address, width, write, pc, tick);
}

int vs_onchip_discovery_record_smpc_command(vs_onchip *s, uint8_t command,
                                            const uint8_t ireg[7], uint32_t pc,
                                            uint64_t tick)
{
    if (s == NULL) return 0;
    return smpc_command_record_into(s->smpc_command_entries, &s->smpc_command_count,
                                    command, ireg, pc, tick);
}

int vs_onchip_discovery_record_cd(vs_onchip *s, uint32_t address, size_t width,
                                  int write, uint32_t pc, uint64_t tick)
{
    if (s == NULL) return 0;
    return discovery_record_into(s->cd_discovery_entries, &s->cd_discovery_count,
                                 address, width, write, pc, tick);
}

int vs_onchip_discovery_cd_command_fits(const vs_onchip *s, uint8_t command,
                                        const uint16_t cr[4])
{
    if (s == NULL || cr == NULL) return 0;
    return cd_command_known(s->cd_command_entries, s->cd_command_count, command, cr) ||
           s->cd_command_count < VS_ONCHIP_DISCOVERY_MAX;
}

int vs_onchip_discovery_record_cd_command(vs_onchip *s, uint8_t command,
                                          const uint16_t cr[4], uint16_t status,
                                          uint8_t refusal, uint32_t pc,
                                          uint64_t tick)
{
    if (s == NULL) return 0;
    return cd_command_record_into(s->cd_command_entries, &s->cd_command_count,
                                  command, cr, status, refusal, pc, tick);
}

int vs_onchip_discovery_update_cd_command(vs_onchip *s, uint8_t command,
                                          const uint16_t cr[4], uint16_t status,
                                          uint8_t refusal)
{
    uint32_t index;

    if (s == NULL || cr == NULL) return 0;
    for (index = 0U; index < s->cd_command_count; ++index) {
        vs_onchip_cd_command_entry *entry = &s->cd_command_entries[index];
        if (entry->command == command && entry->cr[0] == cr[0] &&
            entry->cr[1] == cr[1] && entry->cr[2] == cr[2] &&
            entry->cr[3] == cr[3]) {
            entry->status = status;
            entry->refusal = refusal;
            return 1;
        }
    }
    return 0;
}

/* SH7095 Table 4.6: the low half admits byte and word accesses only, and the
 * high half admits word and longword accesses only. A wrong width is a typed
 * refusal with no partial commit. An unmodelled offset is refused rather than
 * returning a synthesized zero. */

/* BSC registers share one access rule (Table 7.2): 32-bit read at the base,
 * 16-bit read at base + 2, and a 32-bit write accepted only with the 0xA55A
 * top word. The mask holds the manual's R/W bits; reserved bits read 0. */
typedef struct {
    uint16_t *reg;
    uint16_t mask;
} onchip_bsc_register;

static int onchip_bsc_lookup(vs_onchip *s, uint32_t address, onchip_bsc_register *out)
{
    switch (address) {
    case VS_ONCHIP_WINDOW_BASE + VS_ONCHIP_BCR1_OFFSET:
        out->reg = &s->bcr1;
        out->mask = UINT16_C(0x1FF7); /* MASTER (15) and bits 14/13/3 read 0 */
        return 1;
    case VS_ONCHIP_WINDOW_BASE + VS_ONCHIP_BCR2_OFFSET:
        out->reg = &s->bcr2;
        out->mask = UINT16_C(0x00FC); /* bits 15-8 and 1-0 reserved */
        return 1;
    case VS_ONCHIP_WINDOW_BASE + VS_ONCHIP_WCR_OFFSET:
        out->reg = &s->wcr;
        out->mask = UINT16_C(0xFFFF);
        return 1;
    case VS_ONCHIP_WINDOW_BASE + VS_ONCHIP_MCR_OFFSET:
        out->reg = &s->mcr;
        out->mask = UINT16_C(0xFEFC); /* bits 8 and 1-0 reserved */
        return 1;
    case VS_ONCHIP_WINDOW_BASE + VS_ONCHIP_RTCSR_OFFSET:
        out->reg = &s->rtcsr;
        out->mask = UINT16_C(0x00F8); /* bits 15-8 and 2-0 reserved */
        return 1;
    case VS_ONCHIP_WINDOW_BASE + VS_ONCHIP_RTCNT_OFFSET:
        out->reg = &s->rtcnt;
        out->mask = UINT16_C(0x00FF); /* bits 15-8 reserved */
        return 1;
    case VS_ONCHIP_WINDOW_BASE + VS_ONCHIP_RTCOR_OFFSET:
        out->reg = &s->rtcor;
        out->mask = UINT16_C(0x00FF); /* bits 15-8 reserved */
        return 1;
    default:
        return 0;
    }
}

/* TOCR.OCRS (bit 4) selects which of the two output compare registers shares
 * the 0xFFFFFE14 address (Table 11.2 note 2, §11.2.7). */
static uint16_t onchip_ocr(const vs_onchip *s)
{
    return (s->frt_tocr & UINT8_C(0x10)) != 0U ? s->frt_ocrb : s->frt_ocra;
}

static void onchip_ocr_write(vs_onchip *s, uint16_t value)
{
    if ((s->frt_tocr & UINT8_C(0x10)) != 0U)
        s->frt_ocrb = value;
    else
        s->frt_ocra = value;
}

static int onchip_read_modelled(vs_onchip *s, uint32_t address, size_t size,
                                uint32_t *value)
{
    uint32_t offset;

    if (address < VS_ONCHIP_LOW_HALF_END) {
        if (size != 1U && size != 2U) return 0;
        offset = address - VS_ONCHIP_WINDOW_BASE;
        switch (offset) {
        case VS_ONCHIP_CCR_OFFSET:
            if (size != 1U) return 0;
            /* CP (bit 5) is always read as 0. */
            *value = (uint32_t)(s->ccr & UINT8_C(0xDF));
            return 1;
        case VS_ONCHIP_SBYCR_OFFSET:
            if (size != 1U) return 0;
            *value = (uint32_t)s->sbycr;
            return 1;
        case VS_ONCHIP_TIER_OFFSET:
            if (size != 1U) return 0;
            *value = (uint32_t)s->frt_tier;
            return 1;
        case VS_ONCHIP_FTCSR_OFFSET:
            if (size != 1U) return 0;
            *value = (uint32_t)s->frt_ftcsr;
            return 1;
        case VS_ONCHIP_FRC_OFFSET:
            /* Word access at the base, or the high byte alone. */
            *value = size == 2U ? (uint32_t)s->frt_frc
                                : (uint32_t)((s->frt_frc >> 8U) & UINT16_C(0x00FF));
            return 1;
        case VS_ONCHIP_FRC_OFFSET + 1U:
            if (size != 1U) return 0;
            *value = (uint32_t)(s->frt_frc & UINT16_C(0x00FF));
            return 1;
        case VS_ONCHIP_OCR_OFFSET:
            *value = size == 2U ? (uint32_t)onchip_ocr(s)
                                : (uint32_t)((onchip_ocr(s) >> 8U) & UINT16_C(0x00FF));
            return 1;
        case VS_ONCHIP_OCR_OFFSET + 1U:
            if (size != 1U) return 0;
            *value = (uint32_t)(onchip_ocr(s) & UINT16_C(0x00FF));
            return 1;
        case VS_ONCHIP_TCR_OFFSET:
            if (size != 1U) return 0;
            *value = (uint32_t)s->frt_tcr;
            return 1;
        case VS_ONCHIP_TOCR_OFFSET:
            if (size != 1U) return 0;
            *value = (uint32_t)s->frt_tocr;
            return 1;
        case VS_ONCHIP_FICR_OFFSET:
            /* Input capture register ICR (FICR in the plan text): read-only. */
            *value = size == 2U ? (uint32_t)s->frt_ficr
                                : (uint32_t)((s->frt_ficr >> 8U) & UINT16_C(0x00FF));
            return 1;
        case VS_ONCHIP_FICR_OFFSET + 1U:
            if (size != 1U) return 0;
            *value = (uint32_t)(s->frt_ficr & UINT16_C(0x00FF));
            return 1;
        case VS_ONCHIP_IPRB_OFFSET:
            /* The manual admits 8- or 16-bit access: the word read returns the
             * whole register, the even byte the high half (IPRB bits 15-8). */
            if (size == 2U) {
                *value = (uint32_t)s->intc_iprb;
            } else if (size == 1U) {
                *value = (uint32_t)((s->intc_iprb >> 8U) & UINT16_C(0x00FF));
            } else {
                return 0;
            }
            return 1;
        case VS_ONCHIP_IPRB_OFFSET + 1U:
            if (size != 1U) return 0;
            /* Byte read of the odd address: IPRB bits 7-0 (reserved, read 0). */
            *value = (uint32_t)(s->intc_iprb & UINT16_C(0x00FF));
            return 1;
        case VS_ONCHIP_VCRA_OFFSET:
            /* The manual admits 8- or 16-bit access: the word read returns the
             * whole register, the even byte the high half (VCRA bits 15-8). */
            if (size == 2U) {
                *value = (uint32_t)s->intc_vcra;
            } else if (size == 1U) {
                *value = (uint32_t)((s->intc_vcra >> 8U) & UINT16_C(0x00FF));
            } else {
                return 0;
            }
            return 1;
        case VS_ONCHIP_VCRA_OFFSET + 1U:
            if (size != 1U) return 0;
            /* Byte read of the odd address: VCRA bits 7-0 (bit 7 reserved, 0). */
            *value = (uint32_t)(s->intc_vcra & UINT16_C(0x00FF));
            return 1;
        case VS_ONCHIP_VCRB_OFFSET:
            /* The manual admits 8- or 16-bit access: the word read returns the
             * whole register, the even byte the high half (VCRB bits 15-8). */
            if (size == 2U) {
                *value = (uint32_t)s->intc_vcrb;
            } else if (size == 1U) {
                *value = (uint32_t)((s->intc_vcrb >> 8U) & UINT16_C(0x00FF));
            } else {
                return 0;
            }
            return 1;
        case VS_ONCHIP_VCRB_OFFSET + 1U:
            if (size != 1U) return 0;
            /* Byte read of the odd address: VCRB bits 7-0 (bit 7 reserved, 0). */
            *value = (uint32_t)(s->intc_vcrb & UINT16_C(0x00FF));
            return 1;
        case VS_ONCHIP_VCRC_OFFSET:
            /* The manual admits 8- or 16-bit access: the word read returns the
             * whole register, the even byte the high half (VCRC bits 15-8). */
            if (size == 2U) {
                *value = (uint32_t)s->intc_vcrc;
            } else if (size == 1U) {
                *value = (uint32_t)((s->intc_vcrc >> 8U) & UINT16_C(0x00FF));
            } else {
                return 0;
            }
            return 1;
        case VS_ONCHIP_VCRC_OFFSET + 1U:
            if (size != 1U) return 0;
            /* Byte read of the odd address: VCRC bits 7-0 (bit 7 reserved, 0). */
            *value = (uint32_t)(s->intc_vcrc & UINT16_C(0x00FF));
            return 1;
        case VS_ONCHIP_VCRD_OFFSET:
            /* The manual admits 8- or 16-bit access: the word read returns the
             * whole register, the even byte the high half (VCRD bits 15-8). */
            if (size == 2U) {
                *value = (uint32_t)s->intc_vcrd;
            } else if (size == 1U) {
                *value = (uint32_t)((s->intc_vcrd >> 8U) & UINT16_C(0x00FF));
            } else {
                return 0;
            }
            return 1;
        case VS_ONCHIP_VCRD_OFFSET + 1U:
            if (size != 1U) return 0;
            /* Byte read of the odd address: VCRD bits 7-0 (reserved, read 0). */
            *value = (uint32_t)(s->intc_vcrd & UINT16_C(0x00FF));
            return 1;
        case VS_ONCHIP_DRCR0_OFFSET:
            if (size != 1U) return 0;
            *value = (uint32_t)s->dmac_drcr[0];
            return 1;
        case VS_ONCHIP_DRCR1_OFFSET:
            if (size != 1U) return 0;
            *value = (uint32_t)s->dmac_drcr[1];
            return 1;
        case VS_ONCHIP_ICR_OFFSET:
            /* The manual admits 8- or 16-bit access: the word read returns the
             * whole register, the byte read the high half (NMIL plus NMIE). */
            if (size == 2U) {
                *value = (uint32_t)s->intc_icr;
            } else if (size == 1U) {
                *value = (uint32_t)((s->intc_icr >> 8U) & UINT16_C(0x00FF));
            } else {
                return 0;
            }
            return 1;
        case VS_ONCHIP_ICR_OFFSET + 1U:
            if (size != 1U) return 0;
            /* Byte read of the low half: VECMD (bit 0), reserved bits read 0. */
            *value = (uint32_t)(s->intc_icr & UINT16_C(0x00FF));
            return 1;
        case VS_ONCHIP_IPRA_OFFSET:
            /* The manual admits 8- or 16-bit access: the word read returns the
             * whole register, the even byte the high half (IPRA bits 15-8). */
            if (size == 2U) {
                *value = (uint32_t)s->intc_ipra;
            } else if (size == 1U) {
                *value = (uint32_t)((s->intc_ipra >> 8U) & UINT16_C(0x00FF));
            } else {
                return 0;
            }
            return 1;
        case VS_ONCHIP_IPRA_OFFSET + 1U:
            if (size != 1U) return 0;
            /* Byte read of the odd address: IPRA bits 7-0. */
            *value = (uint32_t)(s->intc_ipra & UINT16_C(0x00FF));
            return 1;
        case VS_ONCHIP_VCRWDT_OFFSET:
            /* The manual admits 8- or 16-bit access: the word read returns the
             * whole register, the even byte the high half (VCRWDT bits 15-8). */
            if (size == 2U) {
                *value = (uint32_t)s->intc_vcrwdt;
            } else if (size == 1U) {
                *value = (uint32_t)((s->intc_vcrwdt >> 8U) & UINT16_C(0x00FF));
            } else {
                return 0;
            }
            return 1;
        case VS_ONCHIP_VCRWDT_OFFSET + 1U:
            if (size != 1U) return 0;
            /* Byte read of the odd address: VCRWDT bits 7-0. */
            *value = (uint32_t)(s->intc_vcrwdt & UINT16_C(0x00FF));
            return 1;
        default:
            return 0;
        }
    }

    if (size != 2U && size != 4U) return 0;
    {
        onchip_bsc_register bsc;
        if (size == 4U && onchip_bsc_lookup(s, address, &bsc)) {
            /* The 32-bit read returns the 16-bit register with a zero top word. */
            *value = (uint32_t)*bsc.reg;
            return 1;
        }
        /* The low-half branch above proves address >= VS_ONCHIP_LOW_HALF_END,
         * so address - 2U cannot underflow. */
        if (size == 2U && onchip_bsc_lookup(s, address - 2U, &bsc)) {
            /* The +2 word read is the read-only half of the BSC register. */
            *value = (uint32_t)*bsc.reg;
            return 1;
        }
    }

    switch (address - VS_ONCHIP_WINDOW_BASE) {
    case VS_ONCHIP_VCRDIV_OFFSET:
        if (size != 4U) return 0;
        *value = s->intc_vcrdiv;
        return 1;
    case VS_ONCHIP_SAR0_OFFSET:
        if (size != 4U) return 0;
        *value = s->dmac_sar[0];
        return 1;
    case VS_ONCHIP_DAR0_OFFSET:
        if (size != 4U) return 0;
        *value = s->dmac_dar[0];
        return 1;
    case VS_ONCHIP_TCR0_OFFSET:
        if (size != 4U) return 0;
        *value = s->dmac_tcr[0];
        return 1;
    case VS_ONCHIP_CHCR0_OFFSET:
        if (size != 4U) return 0;
        *value = s->dmac_chcr[0];
        return 1;
    case VS_ONCHIP_SAR1_OFFSET:
        if (size != 4U) return 0;
        *value = s->dmac_sar[1];
        return 1;
    case VS_ONCHIP_DAR1_OFFSET:
        if (size != 4U) return 0;
        *value = s->dmac_dar[1];
        return 1;
    case VS_ONCHIP_TCR1_OFFSET:
        if (size != 4U) return 0;
        *value = s->dmac_tcr[1];
        return 1;
    case VS_ONCHIP_CHCR1_OFFSET:
        if (size != 4U) return 0;
        *value = s->dmac_chcr[1];
        return 1;
    case VS_ONCHIP_VCRDMA0_OFFSET:
        if (size != 4U) return 0;
        *value = s->intc_vcr_dma0;
        return 1;
    case VS_ONCHIP_VCRDMA1_OFFSET:
        if (size != 4U) return 0;
        *value = s->intc_vcr_dma1;
        return 1;
    case VS_ONCHIP_DMAOR_OFFSET:
        if (size != 4U) return 0;
        *value = s->dmac_dmaor;
        return 1;
    default:
        return 0;
    }
}

static int onchip_write_modelled(vs_onchip *s, uint32_t address, size_t size,
                                 uint32_t value)
{
    uint32_t offset;

    if (address < VS_ONCHIP_LOW_HALF_END) {
        if (size != 1U && size != 2U) return 0;
        offset = address - VS_ONCHIP_WINDOW_BASE;
        switch (offset) {
        case VS_ONCHIP_CCR_OFFSET:
            if (size != 1U) return 0;
            /* Store bits 7,6,4,3,2,1,0; CP (bit 5) is ignored. */
            s->ccr = (uint8_t)(value & UINT32_C(0xDF));
            return 1;
        case VS_ONCHIP_SBYCR_OFFSET:
            if (size != 1U) return 0;
            /* Persist only the §14.2.1 writable bits (mask 0x5F). The reset
             * value stays the Table 14.2 form 0x60, so the table-versus-text
             * conflict remains recorded in onchip.h; a guest store cannot set
             * the reserved bit 5 or the unmodelled SSBY bit 7, and both read 0
             * after any write. */
            s->sbycr = (uint8_t)(value & UINT32_C(0x5F));
            return 1;
        case VS_ONCHIP_TIER_OFFSET:
            if (size != 1U) return 0;
            /* Bits 7 and 3-1 are R/W, bits 6-4 read 0, bit 0 reads 1. */
            s->frt_tier = (uint8_t)((value & UINT32_C(0x8E)) | UINT32_C(0x01));
            return 1;
        case VS_ONCHIP_FTCSR_OFFSET:
            if (size != 1U) return 0;
            /* Bits 7 and 3-1 are hardware-set flags: writing 0 clears and
             * writing 1 leaves them. No hardware event sets them in Phase 70,
             * so they stay 0. Bit 0 (CCLRA) is plain state. */
            s->frt_ftcsr = (uint8_t)((s->frt_ftcsr & (value & UINT32_C(0x8E))) |
                                     (value & UINT32_C(0x01)));
            return 1;
        case VS_ONCHIP_FRC_OFFSET:
            if (size == 2U) {
                s->frt_frc = (uint16_t)value;
            } else {
                s->frt_frc = (uint16_t)((s->frt_frc & UINT16_C(0x00FF)) |
                                        ((uint16_t)(value & UINT32_C(0xFF)) << 8U));
            }
            return 1;
        case VS_ONCHIP_FRC_OFFSET + 1U:
            if (size != 1U) return 0;
            s->frt_frc = (uint16_t)((s->frt_frc & UINT16_C(0xFF00)) |
                                    (uint16_t)(value & UINT32_C(0xFF)));
            return 1;
        case VS_ONCHIP_OCR_OFFSET:
            if (size == 2U) {
                onchip_ocr_write(s, (uint16_t)value);
            } else {
                const uint16_t current = onchip_ocr(s);
                onchip_ocr_write(s, (uint16_t)((current & UINT16_C(0x00FF)) |
                                               ((uint16_t)(value & UINT32_C(0xFF)) << 8U)));
            }
            return 1;
        case VS_ONCHIP_OCR_OFFSET + 1U:
            if (size != 1U) return 0;
            onchip_ocr_write(s, (uint16_t)((onchip_ocr(s) & UINT16_C(0xFF00)) |
                                           (uint16_t)(value & UINT32_C(0xFF))));
            return 1;
        case VS_ONCHIP_TCR_OFFSET:
            if (size != 1U) return 0;
            /* Bit 7 (IEDG) and bits 1-0 (CKS) are R/W; bits 6-2 read 0. */
            s->frt_tcr = (uint8_t)(value & UINT32_C(0x83));
            return 1;
        case VS_ONCHIP_TOCR_OFFSET:
            if (size != 1U) return 0;
            /* Bits 7-5 reserved and read 1; bit 4 OCRS and bits 1-0 R/W;
             * bits 3-2 reserved and read 0. */
            s->frt_tocr = (uint8_t)(UINT32_C(0xE0) | (value & UINT32_C(0x13)));
            return 1;
        case VS_ONCHIP_FICR_OFFSET:
        case VS_ONCHIP_FICR_OFFSET + 1U:
            /* Input capture register ICR (FICR in the plan text) is read-only. */
            return 0;
        case VS_ONCHIP_IPRB_OFFSET:
            if (size == 2U) {
                s->intc_iprb = (uint16_t)(value & UINT32_C(0xFF00));
            } else if (size == 1U) {
                /* Byte write of the even address stores IPRB bits 15-8; the low
                 * byte is preserved, then the reserved-bit mask re-applies so
                 * bits 7-0 read 0. */
                s->intc_iprb = (uint16_t)(((uint32_t)(s->intc_iprb & UINT16_C(0x00FF)) |
                                           ((value & UINT32_C(0xFF)) << 8U)) &
                                          UINT32_C(0xFF00));
            } else {
                return 0;
            }
            return 1;
        case VS_ONCHIP_IPRB_OFFSET + 1U:
            if (size != 1U) return 0;
            /* Byte write of the odd address names the reserved bits 7-0: the
             * pinned core accepts it and stores nothing, so re-apply the mask. */
            s->intc_iprb = (uint16_t)(s->intc_iprb & UINT16_C(0xFF00));
            return 1;
        case VS_ONCHIP_VCRA_OFFSET:
            if (size == 2U) {
                s->intc_vcra = (uint16_t)(value & UINT32_C(0x7F7F));
            } else if (size == 1U) {
                /* Byte write of the even address stores VCRA bits 15-8; the low
                 * byte is preserved, then the reserved-bit mask re-applies so
                 * bits 15 and 7 read 0. */
                s->intc_vcra = (uint16_t)(((uint32_t)(s->intc_vcra & UINT16_C(0x00FF)) |
                                           ((value & UINT32_C(0xFF)) << 8U)) &
                                          UINT32_C(0x7F7F));
            } else {
                return 0;
            }
            return 1;
        case VS_ONCHIP_VCRA_OFFSET + 1U:
            if (size != 1U) return 0;
            /* Byte write of the odd address stores bits 6-0; bit 7 is reserved
             * and stays 0. */
            s->intc_vcra = (uint16_t)(((uint32_t)(s->intc_vcra & UINT16_C(0xFF00)) |
                                       (value & UINT32_C(0x7F))) &
                                      UINT32_C(0x7F7F));
            return 1;
        case VS_ONCHIP_VCRB_OFFSET:
            if (size == 2U) {
                s->intc_vcrb = (uint16_t)(value & UINT32_C(0x7F7F));
            } else if (size == 1U) {
                /* Byte write of the even address stores VCRB bits 15-8; the low
                 * byte is preserved, then the reserved-bit mask re-applies so
                 * bits 15 and 7 read 0. */
                s->intc_vcrb = (uint16_t)(((uint32_t)(s->intc_vcrb & UINT16_C(0x00FF)) |
                                           ((value & UINT32_C(0xFF)) << 8U)) &
                                          UINT32_C(0x7F7F));
            } else {
                return 0;
            }
            return 1;
        case VS_ONCHIP_VCRB_OFFSET + 1U:
            if (size != 1U) return 0;
            /* Byte write of the odd address stores bits 6-0; bit 7 is reserved
             * and stays 0. */
            s->intc_vcrb = (uint16_t)(((uint32_t)(s->intc_vcrb & UINT16_C(0xFF00)) |
                                       (value & UINT32_C(0x7F))) &
                                      UINT32_C(0x7F7F));
            return 1;
        case VS_ONCHIP_VCRC_OFFSET:
            if (size == 2U) {
                s->intc_vcrc = (uint16_t)(value & UINT32_C(0x7F7F));
            } else if (size == 1U) {
                /* Byte write of the even address stores VCRC bits 15-8; the low
                 * byte is preserved, then the reserved-bit mask re-applies so
                 * bits 15 and 7 read 0. */
                s->intc_vcrc = (uint16_t)(((uint32_t)(s->intc_vcrc & UINT16_C(0x00FF)) |
                                           ((value & UINT32_C(0xFF)) << 8U)) &
                                          UINT32_C(0x7F7F));
            } else {
                return 0;
            }
            return 1;
        case VS_ONCHIP_VCRC_OFFSET + 1U:
            if (size != 1U) return 0;
            /* Byte write of the odd address stores bits 6-0; bit 7 is reserved
             * and stays 0. */
            s->intc_vcrc = (uint16_t)(((uint32_t)(s->intc_vcrc & UINT16_C(0xFF00)) |
                                       (value & UINT32_C(0x7F))) &
                                      UINT32_C(0x7F7F));
            return 1;
        case VS_ONCHIP_VCRD_OFFSET:
            if (size == 2U) {
                s->intc_vcrd = (uint16_t)(value & UINT32_C(0x7F00));
            } else if (size == 1U) {
                /* Byte write of the even address stores VCRD bits 14-8; the low
                 * byte is entirely reserved, then the 0x7F00 mask keeps bit 15
                 * and bits 7-0 clear. */
                s->intc_vcrd = (uint16_t)(((uint32_t)(s->intc_vcrd & UINT16_C(0x00FF)) |
                                           ((value & UINT32_C(0xFF)) << 8U)) &
                                          UINT32_C(0x7F00));
            } else {
                return 0;
            }
            return 1;
        case VS_ONCHIP_VCRD_OFFSET + 1U:
            if (size != 1U) return 0;
            /* The odd byte is entirely reserved: the pinned core accepts the
             * write and stores nothing, so re-apply the 0x7F00 mask. */
            s->intc_vcrd = (uint16_t)(s->intc_vcrd & UINT16_C(0x7F00));
            return 1;
        case VS_ONCHIP_DRCR0_OFFSET:
            if (size != 1U) return 0;
            s->dmac_drcr[0] = (uint8_t)(value & UINT32_C(0x03));
            return 1;
        case VS_ONCHIP_DRCR1_OFFSET:
            if (size != 1U) return 0;
            s->dmac_drcr[1] = (uint8_t)(value & UINT32_C(0x03));
            return 1;
        case VS_ONCHIP_ICR_OFFSET:
            if (size == 2U) {
                /* NMIL (bit 15) is read-only and fixed high; NMIE (bit 8) and
                 * VECMD (bit 0) are R/W; the rest read 0. */
                s->intc_icr = (uint16_t)(UINT32_C(0x8000) |
                                         (value & UINT32_C(0x0101)));
            } else if (size == 1U) {
                /* Byte write of the high half: NMIL stays fixed high and NMIE
                 * stores only bit 0; VECMD is untouched. */
                s->intc_icr = (uint16_t)((uint32_t)(s->intc_icr & UINT16_C(0x00FF)) |
                                         UINT32_C(0x8000) |
                                         ((value & UINT32_C(0x01)) << 8U));
            } else {
                return 0;
            }
            return 1;
        case VS_ONCHIP_ICR_OFFSET + 1U:
            if (size != 1U) return 0;
            /* Byte write of the low half: VECMD stores only bit 0; NMIL and
             * NMIE are untouched. */
            s->intc_icr = (uint16_t)((uint32_t)(s->intc_icr & UINT16_C(0xFF00)) |
                                     (value & UINT32_C(0x01)));
            return 1;
        case VS_ONCHIP_IPRA_OFFSET:
            if (size == 2U) {
                s->intc_ipra = (uint16_t)(value & UINT32_C(0xFFF0));
            } else if (size == 1U) {
                /* Byte write of the even address stores IPRA bits 15-8; the low
                 * byte is preserved, then the reserved-bit mask re-applies so
                 * bits 3-0 read 0. */
                s->intc_ipra = (uint16_t)(((uint32_t)(s->intc_ipra & UINT16_C(0x00FF)) |
                                           ((value & UINT32_C(0xFF)) << 8U)) &
                                          UINT32_C(0xFFF0));
            } else {
                return 0;
            }
            return 1;
        case VS_ONCHIP_IPRA_OFFSET + 1U:
            if (size != 1U) return 0;
            /* Byte write of the odd address stores bits 7-4; bits 3-0 are
             * reserved and stay 0. */
            s->intc_ipra = (uint16_t)((uint32_t)(s->intc_ipra & UINT16_C(0xFF00)) |
                                      (value & UINT32_C(0x00F0)));
            return 1;
        case VS_ONCHIP_VCRWDT_OFFSET:
            if (size == 2U) {
                s->intc_vcrwdt = (uint16_t)(value & UINT32_C(0x7F7F));
            } else if (size == 1U) {
                /* Byte write of the even address stores VCRWDT bits 14-8; the
                 * low byte is preserved, then the mask keeps bit 15 clear. */
                s->intc_vcrwdt = (uint16_t)(((uint32_t)(s->intc_vcrwdt & UINT16_C(0x00FF)) |
                                             ((value & UINT32_C(0x7F)) << 8U)) &
                                            UINT32_C(0x7F7F));
            } else {
                return 0;
            }
            return 1;
        case VS_ONCHIP_VCRWDT_OFFSET + 1U:
            if (size != 1U) return 0;
            /* Byte write of the odd address stores bits 6-0; bit 7 is reserved
             * and stays 0. */
            s->intc_vcrwdt = (uint16_t)(((uint32_t)(s->intc_vcrwdt & UINT16_C(0xFF00)) |
                                         (value & UINT32_C(0x7F))) &
                                        UINT32_C(0x7F7F));
            return 1;
        default:
            return 0;
        }
    }

    if (size != 4U) return 0;
    {
        onchip_bsc_register bsc;
        if (onchip_bsc_lookup(s, address, &bsc)) {
            /* A 32-bit BSC write is accepted only with the 0xA55A unlock word;
             * a refused write commits nothing. */
            if ((value >> 16U) != UINT32_C(0xA55A)) return 0;
            *bsc.reg = (uint16_t)(value & bsc.mask);
            return 1;
        }
    }

    switch (address - VS_ONCHIP_WINDOW_BASE) {
    case VS_ONCHIP_VCRDIV_OFFSET:
        /* Only bits 6-0 are valid; bits 31-7 read 0. Undefined reset uses 0. */
        s->intc_vcrdiv = value & UINT32_C(0x7F);
        return 1;
    case VS_ONCHIP_SAR0_OFFSET:
        s->dmac_sar[0] = value;
        return 1;
    case VS_ONCHIP_DAR0_OFFSET:
        s->dmac_dar[0] = value;
        return 1;
    case VS_ONCHIP_TCR0_OFFSET:
        s->dmac_tcr[0] = value;
        return 1;
    case VS_ONCHIP_CHCR0_OFFSET:
        /* Only bits 15-0 are effective; bits 31-16 read 0. No transfer engine
         * runs, so the TE flag is plain state and write-0-to-clear is a no-op. */
        s->dmac_chcr[0] = value & UINT32_C(0xFFFF);
        return 1;
    case VS_ONCHIP_SAR1_OFFSET:
        s->dmac_sar[1] = value;
        return 1;
    case VS_ONCHIP_DAR1_OFFSET:
        s->dmac_dar[1] = value;
        return 1;
    case VS_ONCHIP_TCR1_OFFSET:
        s->dmac_tcr[1] = value;
        return 1;
    case VS_ONCHIP_CHCR1_OFFSET:
        s->dmac_chcr[1] = value & UINT32_C(0xFFFF);
        return 1;
    case VS_ONCHIP_VCRDMA0_OFFSET:
        /* Only bits 7-0 are valid; bits 31-8 read 0. Undefined reset uses 0. */
        s->intc_vcr_dma0 = value & UINT32_C(0xFF);
        return 1;
    case VS_ONCHIP_VCRDMA1_OFFSET:
        s->intc_vcr_dma1 = value & UINT32_C(0xFF);
        return 1;
    case VS_ONCHIP_DMAOR_OFFSET:
        /* Only bits 3-0 are effective; bits 31-4 read 0. No transfer engine
         * runs, so the AE/NMIF flags are plain state and write-0-to-clear is a
         * no-op. */
        s->dmac_dmaor = value & UINT32_C(0x0F);
        return 1;
    default:
        return 0;
    }
}

/* Whether an in-window address names a modelled register at some valid width.
 * The discovery path uses this to keep a wrong-width or read-only access a real
 * refusal instead of stubbing it: only an unmodelled offset is stubbed. */
static int onchip_offset_is_modelled(vs_onchip *s, uint32_t address)
{
    onchip_bsc_register bsc;

    if (!vs_onchip_in_window(address)) return 0;
    if (address < VS_ONCHIP_LOW_HALF_END) {
        switch (address - VS_ONCHIP_WINDOW_BASE) {
        case VS_ONCHIP_CCR_OFFSET:
        case VS_ONCHIP_SBYCR_OFFSET:
        case VS_ONCHIP_TIER_OFFSET:
        case VS_ONCHIP_FTCSR_OFFSET:
        case VS_ONCHIP_FRC_OFFSET:
        case VS_ONCHIP_FRC_OFFSET + 1U:
        case VS_ONCHIP_OCR_OFFSET:
        case VS_ONCHIP_OCR_OFFSET + 1U:
        case VS_ONCHIP_TCR_OFFSET:
        case VS_ONCHIP_TOCR_OFFSET:
        case VS_ONCHIP_FICR_OFFSET:
        case VS_ONCHIP_FICR_OFFSET + 1U:
        case VS_ONCHIP_IPRB_OFFSET:
        case VS_ONCHIP_IPRB_OFFSET + 1U:
        case VS_ONCHIP_VCRA_OFFSET:
        case VS_ONCHIP_VCRA_OFFSET + 1U:
        case VS_ONCHIP_VCRB_OFFSET:
        case VS_ONCHIP_VCRB_OFFSET + 1U:
        case VS_ONCHIP_VCRC_OFFSET:
        case VS_ONCHIP_VCRC_OFFSET + 1U:
        case VS_ONCHIP_VCRD_OFFSET:
        case VS_ONCHIP_VCRD_OFFSET + 1U:
        case VS_ONCHIP_DRCR0_OFFSET:
        case VS_ONCHIP_DRCR1_OFFSET:
        case VS_ONCHIP_ICR_OFFSET:
        case VS_ONCHIP_ICR_OFFSET + 1U:
        case VS_ONCHIP_IPRA_OFFSET:
        case VS_ONCHIP_IPRA_OFFSET + 1U:
        case VS_ONCHIP_VCRWDT_OFFSET:
        case VS_ONCHIP_VCRWDT_OFFSET + 1U:
            return 1;
        default:
            return 0;
        }
    }
    if (onchip_bsc_lookup(s, address, &bsc)) return 1;
    /* The low-half branch above proves address >= VS_ONCHIP_LOW_HALF_END, so
     * address - 2U cannot underflow. */
    if (onchip_bsc_lookup(s, address - 2U, &bsc)) return 1;
    switch (address - VS_ONCHIP_WINDOW_BASE) {
    case VS_ONCHIP_VCRDIV_OFFSET:
    case VS_ONCHIP_SAR0_OFFSET:
    case VS_ONCHIP_DAR0_OFFSET:
    case VS_ONCHIP_TCR0_OFFSET:
    case VS_ONCHIP_CHCR0_OFFSET:
    case VS_ONCHIP_SAR1_OFFSET:
    case VS_ONCHIP_DAR1_OFFSET:
    case VS_ONCHIP_TCR1_OFFSET:
    case VS_ONCHIP_CHCR1_OFFSET:
    case VS_ONCHIP_VCRDMA0_OFFSET:
    case VS_ONCHIP_VCRDMA1_OFFSET:
    case VS_ONCHIP_DMAOR_OFFSET:
        return 1;
    default:
        return 0;
    }
}

/* A guest data read. Discovery, when enabled, names every distinct in-window
 * access (modelled or unmodelled). A modelled register answers normally even
 * when the list is full; only an unmodelled offset is stubbed, and only while
 * the list has room. The 257th distinct tuple refuses. */
int vs_onchip_read(vs_onchip *s, uint32_t address, size_t size, uint32_t *value,
                   uint32_t pc, uint64_t tick)
{
    int recorded = 1;

    if (s == NULL || value == NULL) return 0;
    if (!vs_onchip_in_window(address)) return 0;
    if (s->discovery)
        recorded = vs_onchip_discovery_record(s, address, size, 0, pc, tick);
    if (onchip_read_modelled(s, address, size, value)) return 1;
    if (!s->discovery) return 0;
    /* A wrong-width or read-only access to a modelled register is a real fault,
     * not an unmodelled offset: never stub it. */
    if (onchip_offset_is_modelled(s, address)) return 0;
    if (!recorded) return 0;
    *value = UINT32_C(0);
    return 1;
}

/* A guest data write, with the same discovery contract as the read: modelled
 * writes perform normally, unmodelled ones are ignored only while the list has
 * room, and a wrong-width or read-only write stays a typed refusal. */
int vs_onchip_write(vs_onchip *s, uint32_t address, size_t size, uint32_t value,
                    uint32_t pc, uint64_t tick)
{
    int recorded = 1;

    if (s == NULL) return 0;
    if (!vs_onchip_in_window(address)) return 0;
    if (s->discovery)
        recorded = vs_onchip_discovery_record(s, address, size, 1, pc, tick);
    if (onchip_write_modelled(s, address, size, value)) return 1;
    if (!s->discovery) return 0;
    if (onchip_offset_is_modelled(s, address)) return 0;
    if (!recorded) return 0;
    return 1;
}
