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

/*
 * Documented no-op spaces the BIOS uses before it reaches the register block.
 * No cache, wait-state or timing model is in scope, so each space is admitted
 * at its documented width with a read of 0 and an ignored write. This is a
 * named, deliberate no-op, not a silent zero: any other width is a typed
 * refusal, and the stage mapping labels these spaces on_chip.
 */
#define VS_ONCHIP_CACHE_ADDRESS_BASE UINT32_C(0x60000000) /* longword */
#define VS_ONCHIP_CACHE_ADDRESS_END UINT32_C(0x600003FF)
#define VS_ONCHIP_CACHE_DATA_BASE UINT32_C(0xC0000000)    /* longword */
#define VS_ONCHIP_CACHE_DATA_END UINT32_C(0xC0000FFF)
#define VS_ONCHIP_CACHE_PURGE_BASE UINT32_C(0x40000000)   /* longword */
#define VS_ONCHIP_CACHE_PURGE_END UINT32_C(0x47FFFFFF)
#define VS_ONCHIP_SDRAM_MODE_BASE UINT32_C(0xFFFF8000)    /* word */
#define VS_ONCHIP_SDRAM_MODE_END UINT32_C(0xFFFFBFFF)

/* Opt-in discovery log bound (--trace-on-chip). The list is a fixed array: the
 * 257th distinct (address, width, write) tuple is a typed refusal, so a
 * discovery run can never grow without limit. */
#define VS_ONCHIP_DISCOVERY_MAX 256U

typedef struct {
    uint64_t tick;
    uint32_t pc;
    uint32_t address;
    uint8_t width;
    uint8_t write;
} vs_onchip_discovery_entry;

/* One distinct COMREG write observed under --trace-on-chip. The command byte
 * and the seven IREG bytes are the dedup tuple; the first occurrence is kept.
 * The command log is a distinct list with its own entry shape and 256-entry
 * bound, separate from the access lists. */
typedef struct {
    uint64_t tick;
    uint32_t pc;
    uint8_t command;
    uint8_t ireg[7];
} vs_onchip_smpc_command_entry;

/* One distinct CR4-triggered CD command observed under --trace-on-chip. The
 * dedup tuple is the command byte plus the four CR1-CR4 values; the first
 * occurrence is kept. status and refusal record the trigger's outcome (an
 * accepted issue or a typed trigger refusal); a completion refusal then
 * rewrites them with the completion's status and refusal code so a refused
 * command is never logged as accepted. The command log has its own 256-entry
 * bound, separate from the access lists. */
typedef struct {
    uint64_t tick;
    uint32_t pc;
    uint8_t command;
    uint16_t cr[4];
    uint16_t status;
    uint8_t refusal;
} vs_onchip_cd_command_entry;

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
#define VS_ONCHIP_IPRB_OFFSET UINT32_C(0x060)  /* 0xFFFFFE60 */
#define VS_ONCHIP_VCRA_OFFSET UINT32_C(0x062)  /* 0xFFFFFE62 */
#define VS_ONCHIP_VCRB_OFFSET UINT32_C(0x064)  /* 0xFFFFFE64 */
#define VS_ONCHIP_VCRC_OFFSET UINT32_C(0x066)  /* 0xFFFFFE66 */
#define VS_ONCHIP_VCRD_OFFSET UINT32_C(0x068)  /* 0xFFFFFE68 */
#define VS_ONCHIP_DRCR0_OFFSET UINT32_C(0x071) /* 0xFFFFFE71, byte only */
#define VS_ONCHIP_DRCR1_OFFSET UINT32_C(0x072) /* 0xFFFFFE72, byte only */
#define VS_ONCHIP_SBYCR_OFFSET UINT32_C(0x091) /* 0xFFFFFE91, byte only */
#define VS_ONCHIP_CCR_OFFSET UINT32_C(0x092)   /* 0xFFFFFE92, byte only */
#define VS_ONCHIP_ICR_OFFSET UINT32_C(0x0E0)   /* 0xFFFFFEE0 */
#define VS_ONCHIP_IPRA_OFFSET UINT32_C(0x0E2)  /* 0xFFFFFEE2 */
#define VS_ONCHIP_VCRWDT_OFFSET UINT32_C(0x0E4)/* 0xFFFFFEE4 */

/* High half: word/longword registers. */
#define VS_ONCHIP_VCRDIV_OFFSET UINT32_C(0x10C)  /* 0xFFFFFF0C */
#define VS_ONCHIP_SAR0_OFFSET UINT32_C(0x180)    /* 0xFFFFFF80 */
#define VS_ONCHIP_DAR0_OFFSET UINT32_C(0x184)    /* 0xFFFFFF84 */
#define VS_ONCHIP_TCR0_OFFSET UINT32_C(0x188)    /* 0xFFFFFF88 */
#define VS_ONCHIP_CHCR0_OFFSET UINT32_C(0x18C)   /* 0xFFFFFF8C */
#define VS_ONCHIP_SAR1_OFFSET UINT32_C(0x190)    /* 0xFFFFFF90 */
#define VS_ONCHIP_DAR1_OFFSET UINT32_C(0x194)    /* 0xFFFFFF94 */
#define VS_ONCHIP_TCR1_OFFSET UINT32_C(0x198)    /* 0xFFFFFF98 */
#define VS_ONCHIP_CHCR1_OFFSET UINT32_C(0x19C)   /* 0xFFFFFF9C */
#define VS_ONCHIP_VCRDMA0_OFFSET UINT32_C(0x1A0) /* 0xFFFFFFA0 */
#define VS_ONCHIP_VCRDMA1_OFFSET UINT32_C(0x1A8) /* 0xFFFFFFA8 */
#define VS_ONCHIP_DMAOR_OFFSET UINT32_C(0x1B0)   /* 0xFFFFFFB0 */

/*
 * Reset values are source facts from the Hitachi SH7095 manual: Table 5.2
 * (INTC), Table 7.2 (BSC), Table 8.1 (CCR), Table 9.2 (DMAC), Table 11.2 (FRT),
 * Table 14.2 (SBYCR) and Appendix B.
 *
 * Model policy, stated so it is never mistaken for a device value:
 *   - Undefined reset values (SAR0/1, DAR0/1, TCR0/1, VCRDIV, VCRDMA0/1) use 0.
 *   - SBYCR uses the Table 14.2 value 0x60; §14.2.1 prints 0x00 (and marks bit 5
 *     reserved). The conflict is recorded, not silently resolved. A write stores
 *     only the §14.2.1 writable bits (mask 0x5F), so the reserved bit 5 and the
 *     unmodelled SSBY bit 7 read 0 after any store.
 *   - The ICR NMIL bit (15) is fixed high for this instance; the NMI pin level
 *     is not modelled, so the documented H'8000 reset form is used. Table 5.2's
 *     other H'0000 form (NMI pin low) is the unmodelled alternative.
 *   - FRT TOCR.OCRS is bit 4 (Table 11.2 / §11.2.7). The plan text's "bit 0"
 *     was a shorthand error; the manual bit position is used.
 *   - The FRT input capture register is ICR in Table 11.2; the plan and research
 *     call it FICR. The field keeps the plan's name and the manual name is noted.
 *
 * Plain-state policy: FRC does not count, no compare or overflow interrupt is
 * delivered, the INTC delivers nothing and the DMAC runs no transfer. A read of
 * a modelled static register (FRC, FTCSR, FICR) still advances the guest one
 * instruction per access; `--trace-on-chip` (Plan 03) logs the access, so a
 * later poll is named in the record rather than stalling anonymously.
 */
typedef struct {
    uint16_t bcr1, bcr2, wcr, mcr, rtcsr, rtcnt, rtcor;
    uint8_t sbycr; /* Table 14.2 says 0x60; §14.2.1 says 0x00 (documented conflict); writes mask to 0x5F. */
    uint8_t ccr;   /* Table 8.1; CP (bit 5) always reads 0. */

    uint8_t frt_tier, frt_ftcsr, frt_tcr, frt_tocr;
    uint16_t frt_frc, frt_ocra, frt_ocrb, frt_ficr;
    uint16_t intc_ipra, intc_iprb, intc_vcra, intc_vcrb, intc_vcrc, intc_vcrd;
    uint16_t intc_icr, intc_vcrwdt;
    uint32_t intc_vcrdiv, intc_vcr_dma0, intc_vcr_dma1;
    uint32_t dmac_sar[2], dmac_dar[2], dmac_tcr[2], dmac_chcr[2], dmac_dmaor;
    uint8_t dmac_drcr[2];

    uint32_t discovery_count;
    int discovery;
    vs_onchip_discovery_entry discovery_entries[VS_ONCHIP_DISCOVERY_MAX];
    /* Retail-only SCU and VDP2 discovery lists (Phase 72). They share the
     * on-chip entry shape and 256-entry bound; the on-chip list above is
     * unchanged. */
    uint32_t scu_discovery_count;
    vs_onchip_discovery_entry scu_discovery_entries[VS_ONCHIP_DISCOVERY_MAX];
    uint32_t vdp2_discovery_count;
    vs_onchip_discovery_entry vdp2_discovery_entries[VS_ONCHIP_DISCOVERY_MAX];
    /* Retail-only SMPC discovery (Phase 71). The access list shares the on-chip
     * entry shape and 256-entry bound; the command log has its own entry type
     * and dedups on the command/IREG tuple. */
    uint32_t smpc_discovery_count;
    vs_onchip_discovery_entry smpc_discovery_entries[VS_ONCHIP_DISCOVERY_MAX];
    uint32_t smpc_command_count;
    vs_onchip_smpc_command_entry smpc_command_entries[VS_ONCHIP_DISCOVERY_MAX];
    /* Retail-only CD discovery (Phase 73). The access list shares the on-chip
     * entry shape and 256-entry bound; the command log has its own entry type
     * and dedups on the command/CR tuple. */
    uint32_t cd_discovery_count;
    vs_onchip_discovery_entry cd_discovery_entries[VS_ONCHIP_DISCOVERY_MAX];
    uint32_t cd_command_count;
    vs_onchip_cd_command_entry cd_command_entries[VS_ONCHIP_DISCOVERY_MAX];
} vs_onchip;

/* Restores the manual's reset values. */
void vs_onchip_reset(vs_onchip *s);

/* Returns 1 for an address inside 0xFFFFFE00-0xFFFFFFFF. */
int vs_onchip_in_window(uint32_t address);

/* Returns 1 for an address inside one of the documented cache/SDRAM no-op
 * spaces above. Those spaces lie outside the register window. */
int vs_onchip_in_cache_window(uint32_t address);

/* A guest read/write of one of the cache/SDRAM no-op spaces. At the documented
 * width a read stores 0 and a write is ignored, both returning 1; any other
 * width returns 0 and commits nothing. These functions never mutate state. */
int vs_onchip_cache_read(uint32_t address, size_t size, uint32_t *value);
int vs_onchip_cache_write(uint32_t address, size_t size);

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

/* Opt-in discovery log (--trace-on-chip). Enabling clears the count and the
 * entries; vs_onchip_reset clears the flag as well. A record appends the first
 * occurrence of each distinct (address, width, write) tuple and returns 1 when
 * the tuple is known or was just stored. It returns 0 only when the 256-entry
 * list is full and the tuple is new, which the caller turns into a typed
 * refusal. */
void vs_onchip_discovery_enable(vs_onchip *s);
int vs_onchip_discovery_record(vs_onchip *s, uint32_t address, size_t width,
                               int write, uint32_t pc, uint64_t tick);

/* The same record contract for the retail SCU and VDP2 windows. Each keeps its
 * own first-occurrence list, entry shape and 256-entry bound; enabling or
 * resetting clears all four access lists. */
int vs_onchip_discovery_record_scu(vs_onchip *s, uint32_t address, size_t width,
                                   int write, uint32_t pc, uint64_t tick);
int vs_onchip_discovery_record_vdp2(vs_onchip *s, uint32_t address, size_t width,
                                    int write, uint32_t pc, uint64_t tick);

/* The same record contract for the retail SMPC window. The access list reuses
 * the shared entry shape and bound; the command log dedups on the command byte
 * plus the seven IREG bytes and returns 0 only when its 256-entry list is full
 * and the tuple is new. Enabling or resetting clears both new lists with the
 * other three. */
int vs_onchip_discovery_record_smpc(vs_onchip *s, uint32_t address, size_t width,
                                    int write, uint32_t pc, uint64_t tick);
int vs_onchip_discovery_record_smpc_command(vs_onchip *s, uint8_t command,
                                            const uint8_t ireg[7], uint32_t pc,
                                            uint64_t tick);

/* The same record contract for the retail CD window. The access list reuses the
 * shared entry shape and bound. The command log dedups on the command byte plus
 * the four CR1-CR4 values; vs_onchip_discovery_cd_command_fits reports whether
 * a tuple is already present or there is room, so the caller can refuse a new
 * tuple on a full log before the model latches or triggers anything. Enabling
 * or resetting clears both lists with the other five. */
int vs_onchip_discovery_record_cd(vs_onchip *s, uint32_t address, size_t width,
                                  int write, uint32_t pc, uint64_t tick);
int vs_onchip_discovery_cd_command_fits(const vs_onchip *s, uint8_t command,
                                        const uint16_t cr[4]);
int vs_onchip_discovery_record_cd_command(vs_onchip *s, uint8_t command,
                                          const uint16_t cr[4], uint16_t status,
                                          uint8_t refusal, uint32_t pc,
                                          uint64_t tick);

/* Rewrites a stored CD command tuple's status and refusal at completion, so a
 * command that completes as a refusal (unknown opcode, missing TOC/source or
 * the MPEG path) is not left logged as accepted. Returns 1 when the tuple was
 * found and updated, 0 otherwise. */
int vs_onchip_discovery_update_cd_command(vs_onchip *s, uint8_t command,
                                          const uint16_t cr[4], uint16_t status,
                                          uint8_t refusal);

#endif
