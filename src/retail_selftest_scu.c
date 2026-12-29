/*
 * SCU and VDP2 self-tests of the boot probe (--scu-self-test,
 * --vdp2-self-test), with the authored instance the device self-tests
 * share.
 */

#include "retail_probe.h"

#define PROBE_SCU_CHECKS 128U

/* A refused read must leave the caller's destination untouched and report the
 * expected typed kind at the accessed address. */
static int scu_read_refused(vs_instance *instance, uint32_t address, size_t width,
                            vs_guest_fault_kind expected)
{
    uint32_t value = PROBE_SCU_SENTINEL;
    uint32_t fault_address = 0;

    if (vs_core_read(instance, address, width, &value)) return 0;
    if (value != PROBE_SCU_SENTINEL) return 0;
    return vs_core_data_fault(instance, &fault_address) == expected &&
           fault_address == address;
}

static int scu_write_refused(vs_instance *instance, uint32_t address, size_t width,
                             uint32_t written, vs_guest_fault_kind expected)
{
    uint32_t fault_address = 0;

    if (vs_core_write(instance, address, width, written)) return 0;
    return vs_core_data_fault(instance, &fault_address) == expected &&
           fault_address == address;
}

/* Longword reset-then-round-trip case. The reset read comes first, so each
 * register is used once per self-test. */
static int scu_long_case(vs_instance *instance, uint32_t address, uint32_t reset,
                         uint32_t written, uint32_t expected)
{
    uint32_t value = PROBE_SCU_SENTINEL;

    if (!vs_core_read(instance, address, 4U, &value) || value != reset) return 0;
    if (!vs_core_write(instance, address, 4U, written)) return 0;
    if (!vs_core_read(instance, address, 4U, &value) || value != expected) return 0;
    return 1;
}

/* Proves the retail-only SCU admission through the guest read/write path: every
 * modelled register answers with the manual's reset value, width or access
 * class, every refusal is typed and commits nothing, and the reserved ranges
 * are unadmitted. DMA and DSP are plain state; no transfer or DSP program runs.
 * No guest program runs. */
int scu_self_test(void)
{
    static const uint32_t dma_bases[3] = {
        UINT32_C(0x00), UINT32_C(0x20), UINT32_C(0x40)
    };
    static const char *const dma_names[3][6] = {
        {"d0r_mask", "d0w_mask", "d0c_mask", "d0ad_roundtrip", "d0en_roundtrip",
         "d0md_roundtrip"},
        {"d1r_mask", "d1w_mask", "d1c_mask", "d1ad_roundtrip", "d1en_roundtrip",
         "d1md_roundtrip"},
        {"d2r_mask", "d2w_mask", "d2c_mask", "d2ad_roundtrip", "d2en_roundtrip",
         "d2md_roundtrip"}
    };
    vs_instance *instance = NULL;
    const char *checks[PROBE_SCU_CHECKS];
    size_t check_count = 0U;
    uint32_t value = 0;
    uint32_t channel;
    int passed = 1;
    size_t index;

    if (vs_retail_create(&instance) != VS_OK) {
        (void)fprintf(stderr, "virtuasaturn-probe: could not create retail instance\n");
        return 1;
    }
    if (vs_retail_reset(instance) != VS_OK) {
        (void)fprintf(stderr, "virtuasaturn-probe: could not reset retail instance\n");
        (void)vs_instance_destroy(&instance);
        return 1;
    }

    /* DMA (Table 3.1): DnAD reset 0x101, DnEN reset 0, DnMD reset 7, DnR/DnW
     * masked to 27 bits, D0C to 20 bits and D1C/D2C to 12 bits. Plain state:
     * no transfer runs. */
    for (channel = 0U; channel < 3U; ++channel) {
        const uint32_t base = VS_SCU_REG_BASE + dma_bases[channel];
        if (scu_long_case(instance, base + UINT32_C(0x00), UINT32_C(0),
                          UINT32_C(0xFFFFFFFF), UINT32_C(0x07FFFFFF)))
            checks[check_count++] = dma_names[channel][0];
        else
            passed = 0;
        if (scu_long_case(instance, base + UINT32_C(0x04), UINT32_C(0),
                          UINT32_C(0xFFFFFFFF), UINT32_C(0x07FFFFFF)))
            checks[check_count++] = dma_names[channel][1];
        else
            passed = 0;
        if (scu_long_case(instance, base + UINT32_C(0x08), UINT32_C(0),
                          UINT32_C(0xFFFFFFFF),
                          channel == 0U ? UINT32_C(0x000FFFFF) : UINT32_C(0x00000FFF)))
            checks[check_count++] = dma_names[channel][2];
        else
            passed = 0;
        if (scu_long_case(instance, base + UINT32_C(0x0C), UINT32_C(0x101),
                          UINT32_C(0x12345678), UINT32_C(0x12345678)))
            checks[check_count++] = dma_names[channel][3];
        else
            passed = 0;
        if (scu_long_case(instance, base + UINT32_C(0x10), UINT32_C(0),
                          UINT32_C(0xFFFFFFFF), UINT32_C(0xFFFFFFFF)))
            checks[check_count++] = dma_names[channel][4];
        else
            passed = 0;
        if (scu_long_case(instance, base + UINT32_C(0x14), UINT32_C(7),
                          UINT32_C(0xFFFFFFFF), UINT32_C(0xFFFFFFFF)))
            checks[check_count++] = dma_names[channel][5];
        else
            passed = 0;
    }

    /* DSTP is write-only bit 0; DSTA is read-only 0. */
    if (scu_read_refused(instance, VS_SCU_REG_BASE + VS_SCU_DSTP, 4U,
                         VS_GUEST_FAULT_SCU_UNADMITTED))
        checks[check_count++] = "dstp_read_refused";
    else
        passed = 0;
    if (vs_core_write(instance, VS_SCU_REG_BASE + VS_SCU_DSTP, 4U, UINT32_C(0xFFFFFFFF)))
        checks[check_count++] = "dstp_write_bit0";
    else
        passed = 0;
    value = PROBE_SCU_SENTINEL;
    if (vs_core_read(instance, VS_SCU_REG_BASE + VS_SCU_DSTA, 4U, &value) &&
        value == UINT32_C(0))
        checks[check_count++] = "dsta_read_zero";
    else
        passed = 0;
    if (scu_write_refused(instance, VS_SCU_REG_BASE + VS_SCU_DSTA, 4U,
                          UINT32_C(0xFFFFFFFF), VS_GUEST_FAULT_SCU_WRITE_PROTECTED))
        checks[check_count++] = "dsta_write_refused";
    else
        passed = 0;

    /* DSP ports are plain state; no DSP program executes. */
    if (scu_long_case(instance, VS_SCU_REG_BASE + VS_SCU_PPAF, UINT32_C(0),
                      UINT32_C(0x12345678), UINT32_C(0x12345678)))
        checks[check_count++] = "ppaf_roundtrip";
    else
        passed = 0;
    if (scu_long_case(instance, VS_SCU_REG_BASE + VS_SCU_PPD, UINT32_C(0),
                      UINT32_C(0x9ABCDEF0), UINT32_C(0x9ABCDEF0)))
        checks[check_count++] = "ppd_roundtrip";
    else
        passed = 0;
    if (scu_long_case(instance, VS_SCU_REG_BASE + VS_SCU_PDA, UINT32_C(0),
                      UINT32_C(0x0F0F0F0F), UINT32_C(0x0F0F0F0F)))
        checks[check_count++] = "pda_roundtrip";
    else
        passed = 0;
    if (scu_long_case(instance, VS_SCU_REG_BASE + VS_SCU_PDD, UINT32_C(0),
                      UINT32_C(0xF0F0F0F0), UINT32_C(0xF0F0F0F0)))
        checks[check_count++] = "pdd_roundtrip";
    else
        passed = 0;

    /* Timers are write-only; their reads are typed refusals. */
    if (scu_read_refused(instance, VS_SCU_REG_BASE + VS_SCU_T0C, 4U,
                         VS_GUEST_FAULT_SCU_UNADMITTED))
        checks[check_count++] = "t0c_read_refused";
    else
        passed = 0;
    if (vs_core_write(instance, VS_SCU_REG_BASE + VS_SCU_T0C, 4U, UINT32_C(0xFFFFFFFF)))
        checks[check_count++] = "t0c_write_accepted";
    else
        passed = 0;
    if (scu_read_refused(instance, VS_SCU_REG_BASE + VS_SCU_T1S, 4U,
                         VS_GUEST_FAULT_SCU_UNADMITTED))
        checks[check_count++] = "t1s_read_refused";
    else
        passed = 0;
    if (vs_core_write(instance, VS_SCU_REG_BASE + VS_SCU_T1S, 4U, UINT32_C(0xFFFFFFFF)))
        checks[check_count++] = "t1s_write_accepted";
    else
        passed = 0;
    if (scu_read_refused(instance, VS_SCU_REG_BASE + VS_SCU_T1MD, 4U,
                         VS_GUEST_FAULT_SCU_UNADMITTED))
        checks[check_count++] = "t1md_read_refused";
    else
        passed = 0;
    if (vs_core_write(instance, VS_SCU_REG_BASE + VS_SCU_T1MD, 4U, UINT32_C(0xFFFFFFFF)))
        checks[check_count++] = "t1md_write_accepted";
    else
        passed = 0;

    /* IMS is write-only. Bits 0-13 and 15 are masks (ST-097 Figure 3.21), so
     * any combination of them is accepted. Bit 14 and bits 31-16 are undefined
     * there; the ones listed by the owner ruling are accepted and discarded,
     * effect unknown. */
    if (scu_read_refused(instance, VS_SCU_REG_BASE + VS_SCU_IMS, 4U,
                         VS_GUEST_FAULT_SCU_UNADMITTED))
        checks[check_count++] = "ims_read_refused";
    else
        passed = 0;
    if (vs_core_write(instance, VS_SCU_REG_BASE + VS_SCU_IMS, 4U, UINT32_C(0x00003FE0)))
        checks[check_count++] = "ims_documented_mask_accepted";
    else
        passed = 0;
    if (vs_core_write(instance, VS_SCU_REG_BASE + VS_SCU_IMS, 4U, UINT32_C(0x00003FFF)))
        checks[check_count++] = "ims_bit15_clear_accepted";
    else
        passed = 0;

    /* Source-table index 4 is the SMPC: level 8 / vector 0x47, distinct from
     * external input 16 at index 5 (level 7 / vector 0x50). */
    if (vs_scu_source_level(VS_SCU_SOURCE_SMPC) == UINT32_C(8) &&
        vs_scu_source_vector(VS_SCU_SOURCE_SMPC) == UINT32_C(0x47) &&
        vs_scu_source_level(VS_SCU_SOURCE_EXTERNAL0) == UINT32_C(7) &&
        vs_scu_source_vector(VS_SCU_SOURCE_EXTERNAL0) == UINT32_C(0x50))
        checks[check_count++] = "smpc_source_level_vector";
    else
        passed = 0;

    /* Bit 7 (SMPC) set and clear. */
    if (vs_core_write(instance, VS_SCU_REG_BASE + VS_SCU_IMS, 4U, UINT32_C(0x0000BF7F)))
        checks[check_count++] = "ims_bit7_clear_accepted";
    else
        passed = 0;
    if (vs_core_write(instance, VS_SCU_REG_BASE + VS_SCU_IMS, 4U, UINT32_C(0x0000BFFF)))
        checks[check_count++] = "ims_bit7_set_accepted";
    else
        passed = 0;
    /* A standalone device, so the staged mask can be read back. */
    {
        vs_scu standalone;
        uint32_t fault_address = 0;

        vs_scu_reset(&standalone);
        if (vs_scu_retail_write(&standalone, VS_SCU_REG_BASE + VS_SCU_IMS, 4U,
                                UINT32_C(0xffff4000) | UINT32_C(0x00003FFF),
                                &fault_address) == VS_GUEST_FAULT_NONE &&
            standalone.ims_pending &&
            standalone.pending_ims == UINT32_C(0x00003FFF))
            checks[check_count++] = "ims_unknown_bits_discarded";
        else
            passed = 0;
    }

    value = PROBE_SCU_SENTINEL;
    if (vs_core_read(instance, VS_SCU_REG_BASE + VS_SCU_IST, 4U, &value) &&
        value == UINT32_C(0))
        checks[check_count++] = "ist_reset_zero";
    else
        passed = 0;
    /* IST (ST-097 Table 3.8): writing 1 keeps a pending bit and writing 0
     * resets it. External input 16 is raised first (the reset mask holds it
     * pending), so each case starts from a set bit. */
    value = 0;
    if (vs_scu_raise_external(instance, 16U) == 1 &&
        vs_core_write(instance, VS_SCU_REG_BASE + VS_SCU_IST, 4U, UINT32_C(0xFFFFFFFF)) &&
        vs_core_read(instance, VS_SCU_REG_BASE + VS_SCU_IST, 4U, &value) &&
        value == (UINT32_C(1) << 16U))
        checks[check_count++] = "ist_write_one_keeps";
    else
        passed = 0;
    value = 0;
    if (vs_core_read(instance, VS_SCU_REG_BASE + VS_SCU_IST, 4U, &value) &&
        value == (UINT32_C(1) << 16U) &&
        vs_core_write(instance, VS_SCU_REG_BASE + VS_SCU_IST, 4U, UINT32_C(0xFFFEFFFF)) &&
        vs_core_read(instance, VS_SCU_REG_BASE + VS_SCU_IST, 4U, &value) &&
        value == UINT32_C(0))
        checks[check_count++] = "ist_write_zero_resets";
    else
        passed = 0;
    /* The same rule for an internal source: the SMPC bit (7) is reset and the
     * external bit written with 1 stays. */
    value = 0;
    if (vs_scu_raise_smpc(instance) == 1 &&
        vs_scu_raise_external(instance, 16U) == 1 &&
        vs_core_write(instance, VS_SCU_REG_BASE + VS_SCU_IST, 4U,
                      ~(UINT32_C(1) << VS_SCU_SMPC_BIT)) &&
        vs_core_read(instance, VS_SCU_REG_BASE + VS_SCU_IST, 4U, &value) &&
        value == (UINT32_C(1) << 16U))
        checks[check_count++] = "ist_write_zero_resets_internal";
    else
        passed = 0;

    if (scu_long_case(instance, VS_SCU_REG_BASE + VS_SCU_AIACK, UINT32_C(0),
                      UINT32_C(0xFFFFFFFF), UINT32_C(1)))
        checks[check_count++] = "aiack_roundtrip";
    else
        passed = 0;

    /* A-Bus and SCU control registers are write-only plain state. */
    if (scu_read_refused(instance, VS_SCU_REG_BASE + VS_SCU_ASR0, 4U,
                         VS_GUEST_FAULT_SCU_UNADMITTED))
        checks[check_count++] = "asr0_read_refused";
    else
        passed = 0;
    if (vs_core_write(instance, VS_SCU_REG_BASE + VS_SCU_ASR0, 4U, UINT32_C(0xFFFFFFFF)))
        checks[check_count++] = "asr0_write_accepted";
    else
        passed = 0;
    if (scu_read_refused(instance, VS_SCU_REG_BASE + VS_SCU_ASR1, 4U,
                         VS_GUEST_FAULT_SCU_UNADMITTED))
        checks[check_count++] = "asr1_read_refused";
    else
        passed = 0;
    if (vs_core_write(instance, VS_SCU_REG_BASE + VS_SCU_ASR1, 4U, UINT32_C(0xFFFFFFFF)))
        checks[check_count++] = "asr1_write_accepted";
    else
        passed = 0;
    if (scu_read_refused(instance, VS_SCU_REG_BASE + VS_SCU_AREF, 4U,
                         VS_GUEST_FAULT_SCU_UNADMITTED))
        checks[check_count++] = "aref_read_refused";
    else
        passed = 0;
    if (vs_core_write(instance, VS_SCU_REG_BASE + VS_SCU_AREF, 4U, UINT32_C(0xFFFFFFFF)))
        checks[check_count++] = "aref_write_accepted";
    else
        passed = 0;

    /* RSEL: 32-bit plain state, only bit 0 writable. */
    value = PROBE_SCU_SENTINEL;
    if (vs_core_read(instance, VS_SCU_REG_BASE + VS_SCU_RSEL, 4U, &value) &&
        value == UINT32_C(0))
        checks[check_count++] = "rsel_reset_zero";
    else
        passed = 0;

    value = 0;
    if (vs_core_write(instance, VS_SCU_REG_BASE + VS_SCU_RSEL, 4U, UINT32_C(1)) &&
        vs_core_read(instance, VS_SCU_REG_BASE + VS_SCU_RSEL, 4U, &value) &&
        value == UINT32_C(1))
        checks[check_count++] = "rsel_write_one";
    else
        passed = 0;

    value = 0;
    if (vs_core_write(instance, VS_SCU_REG_BASE + VS_SCU_RSEL, 4U, UINT32_C(0xFFFFFFFE)) &&
        vs_core_read(instance, VS_SCU_REG_BASE + VS_SCU_RSEL, 4U, &value) &&
        value == UINT32_C(0))
        checks[check_count++] = "rsel_bit0_only";
    else
        passed = 0;

    if (scu_read_refused(instance, VS_SCU_REG_BASE + VS_SCU_RSEL, 2U,
                         VS_GUEST_FAULT_SCU_ACCESS_WIDTH))
        checks[check_count++] = "rsel_word_read_refused";
    else
        passed = 0;

    if (scu_read_refused(instance, VS_SCU_REG_BASE + VS_SCU_RSEL + 2U, 4U,
                         VS_GUEST_FAULT_SCU_ACCESS_WIDTH))
        checks[check_count++] = "rsel_misaligned_read_refused";
    else
        passed = 0;

    value = 0;
    if (vs_core_write(instance, VS_SCU_REG_BASE + VS_SCU_RSEL, 4U, UINT32_C(1)) &&
        scu_write_refused(instance, VS_SCU_REG_BASE + VS_SCU_RSEL, 2U, UINT32_C(0),
                          VS_GUEST_FAULT_SCU_ACCESS_WIDTH) &&
        vs_core_read(instance, VS_SCU_REG_BASE + VS_SCU_RSEL, 4U, &value) &&
        value == UINT32_C(1))
        checks[check_count++] = "rsel_word_write_refused_preserves";
    else
        passed = 0;

    /* VER is read-only 0. */
    value = PROBE_SCU_SENTINEL;
    if (vs_core_read(instance, VS_SCU_REG_BASE + VS_SCU_VER, 4U, &value) &&
        value == UINT32_C(0))
        checks[check_count++] = "ver_read_zero";
    else
        passed = 0;
    if (scu_write_refused(instance, VS_SCU_REG_BASE + VS_SCU_VER, 4U, UINT32_C(0),
                          VS_GUEST_FAULT_SCU_WRITE_PROTECTED))
        checks[check_count++] = "ver_write_refused";
    else
        passed = 0;

    /* Reserved and undocumented offsets are typed refusals with the caller's
     * destination unchanged, and a reserved write commits nothing. */
    if (scu_read_refused(instance, VS_SCU_REG_BASE + UINT32_C(0x018), 4U,
                         VS_GUEST_FAULT_SCU_UNADMITTED))
        checks[check_count++] = "reserved_long_refused";
    else
        passed = 0;
    if (scu_read_refused(instance, VS_SCU_REG_BASE + UINT32_C(0x0D0), 4U,
                         VS_GUEST_FAULT_SCU_UNADMITTED))
        checks[check_count++] = "unmodelled_long_refused";
    else
        passed = 0;
    if (scu_write_refused(instance, VS_SCU_REG_BASE + UINT32_C(0x018), 4U,
                          UINT32_C(0xFFFFFFFF), VS_GUEST_FAULT_SCU_UNADMITTED))
        checks[check_count++] = "reserved_write_refused";
    else
        passed = 0;

    /* The discovery predicate names modelled registers (including read-only
     * and write-only ones) and rejects the reserved ranges. */
    if (vs_scu_retail_modelled_offset(VS_SCU_D0R) &&
        vs_scu_retail_modelled_offset(VS_SCU_IST) &&
        vs_scu_retail_modelled_offset(VS_SCU_VER) &&
        !vs_scu_retail_modelled_offset(UINT32_C(0x018)) &&
        !vs_scu_retail_modelled_offset(UINT32_C(0x0CC)))
        checks[check_count++] = "modelled_offset_predicate";
    else
        passed = 0;

    /* Raster geometry: the default reset is the profiles 1-12 263-line model
     * with PAL=0; the retail reset installs the labelled PAL 313-line model;
     * and a zero-initialized vs_scu resolves to the default geometry with no
     * divide by zero, matching the default wakeable level. */
    {
        vs_scu geometry;
        vs_scu zero;
        vs_scu defaults;
        int geometry_ok;

        vs_scu_reset(&geometry);
        geometry_ok = geometry.frame_lines == UINT32_C(263) &&
                      geometry.ticks_per_frame == UINT64_C(269312) &&
                      geometry.pal == UINT32_C(0);
        vs_scu_reset_pal(&geometry, VS_RETAIL_TICKS_PER_FRAME);
        geometry_ok = geometry_ok &&
                      geometry.frame_lines == UINT32_C(313) &&
                      geometry.vblank_out_line == UINT32_C(312) &&
                      geometry.ticks_per_frame == UINT64_C(320512) &&
                      geometry.pal == UINT32_C(1);
        /* A zero or sub-line frame length is refused: the 263-line defaults stay
         * installed, so the tick modulo cannot divide by zero and the wake
         * predicate cannot underflow frame_lines. */
        vs_scu_reset_pal(&geometry, UINT64_C(0));
        geometry_ok = geometry_ok &&
                      geometry.frame_lines == UINT32_C(263) &&
                      geometry.ticks_per_frame == UINT64_C(269312) &&
                      geometry.pal == UINT32_C(0);
        vs_scu_reset_pal(&geometry, (uint64_t)VS_SCU_TICKS_PER_LINE + UINT64_C(1));
        geometry_ok = geometry_ok &&
                      geometry.frame_lines == UINT32_C(263) &&
                      geometry.ticks_per_frame == UINT64_C(269312) &&
                      geometry.pal == UINT32_C(0) &&
                      vs_scu_tick(&geometry, UINT64_C(0), UINT32_C(1)) ==
                          UINT16_C(0x0002);
        (void)memset(&zero, 0, sizeof zero);
        vs_scu_reset(&defaults);
        defaults.ims = 0;
        geometry_ok = geometry_ok &&
                      vs_scu_wakeable_level(&zero, UINT32_C(0)) ==
                          vs_scu_wakeable_level(&defaults, UINT32_C(0));
        if (geometry_ok)
            checks[check_count++] = "raster_geometry";
        else
            passed = 0;
    }

    /* External input 16 delivery through the production advance loop. The
     * authored image clears SR I with LDC R0,SR (reset SR is 0xF0, so the first
     * tick cannot accept level 7) and then loops; the vector 0x50 slot points at
     * a BRA -2 handler. LDC Rm,SR inhibits the next instruction, so the entry
     * comes on the third tick with the NOP's successor (0x104) stacked. */
    {
        uint8_t *image = calloc(1U, VS_RETAIL_BIOS_CAPACITY);
        vs_instance *profile6 = NULL;
        vs_advance_result advance = {0};
        vs_cpu_state state = {0};
        vs_interrupt_work_info work = {0};
        int delivery_ok;

        if (image == NULL) {
            (void)fprintf(stderr, "virtuasaturn-probe: out of memory\n");
            passed = 0;
        } else {
            /* Reset vector: PC 0x00000100, SP 0x06002000 (big-endian). */
            image[2] = UINT8_C(0x01);
            image[4] = UINT8_C(0x06);
            image[6] = UINT8_C(0x20);
            /* 0x100: LDC R0,SR (0x400E), NOP (0x0009), BRA -2 (0xAFFE), NOP. */
            image[0x100U] = UINT8_C(0x40);
            image[0x101U] = UINT8_C(0x0E);
            image[0x102U] = UINT8_C(0x00);
            image[0x103U] = UINT8_C(0x09);
            image[0x104U] = UINT8_C(0xAF);
            image[0x105U] = UINT8_C(0xFE);
            image[0x106U] = UINT8_C(0x00);
            image[0x107U] = UINT8_C(0x09);
            /* Vector 0x50 (0x140) holds the handler address 0x00000200. */
            image[0x142U] = UINT8_C(0x02);
            /* Vector 0x47 (0x11C) points the SMPC source at the same handler. */
            image[0x11EU] = UINT8_C(0x02);
            /* 0x200: BRA -2 plus its NOP delay slot. */
            image[0x200U] = UINT8_C(0xAF);
            image[0x201U] = UINT8_C(0xFE);
            image[0x202U] = UINT8_C(0x00);
            image[0x203U] = UINT8_C(0x09);
            if (vs_retail_load_bios(instance, image, VS_RETAIL_BIOS_CAPACITY) != VS_OK ||
                vs_retail_reset(instance) != VS_OK) {
                (void)fprintf(stderr, "virtuasaturn-probe: could not load delivery image\n");
                passed = 0;
            } else {
                /* Unmasked: IMS bit 15 clear (0x3FFF masks every internal
                 * source). The raise precedes the staging tick, so this case
                 * also proves the external IST bit survives the IMS
                 * application. */
                delivery_ok =
                    vs_core_write(instance, VS_SCU_REG_BASE + VS_SCU_IMS, 4U,
                                  UINT32_C(0x00003FFF)) &&
                    vs_scu_raise_external(instance, 16U) == 1 &&
                    vs_instance_advance(instance, 3U, &advance) == VS_OK &&
                    advance.consumed_ticks == 3U &&
                    vs_retail_cpu_state_get(instance, &state) == VS_OK &&
                    state.pc == UINT32_C(0x200) &&
                    (state.sr & UINT32_C(0xF0)) == UINT32_C(0x70) &&
                    vs_core_read(instance, VS_SCU_REG_BASE + VS_SCU_IST, 4U, &value) &&
                    (value & (UINT32_C(1) << 16U)) == 0U &&
                    vs_core_read(instance, UINT32_C(0x06001FF8), 4U, &value) &&
                    value == UINT32_C(0x104) &&
                    vs_core_read(instance, UINT32_C(0x06001FFC), 4U, &value) &&
                    value == UINT32_C(0);
                if (delivery_ok)
                    checks[check_count++] = "external16_unmasked_entry";
                else
                    passed = 0;

                /* Masked: IMS bit 15 set. The same two executed instructions
                 * leave PC at 0x104 with IST bit 16 still pending. */
                delivery_ok =
                    vs_retail_reset(instance) == VS_OK &&
                    vs_core_write(instance, VS_SCU_REG_BASE + VS_SCU_IMS, 4U,
                                  UINT32_C(0x0000BFFF)) &&
                    vs_scu_raise_external(instance, 16U) == 1 &&
                    vs_instance_advance(instance, 2U, &advance) == VS_OK &&
                    advance.consumed_ticks == 2U &&
                    vs_retail_cpu_state_get(instance, &state) == VS_OK &&
                    state.pc == UINT32_C(0x104) &&
                    (state.sr & UINT32_C(0xF0)) == 0U &&
                    vs_core_read(instance, VS_SCU_REG_BASE + VS_SCU_IST, 4U, &value) &&
                    (value & (UINT32_C(1) << 16U)) != 0U;
                if (delivery_ok)
                    checks[check_count++] = "external16_masked_pending";
                else
                    passed = 0;

                /* Direct raise of SCU source 7 (SMPC) proves the source-table
                 * delivery independently of the SMPC engine. The IMS write is
                 * applied on its own tick first, so the staged application
                 * cannot clear a later raise of the masked bit. */
                delivery_ok =
                    vs_retail_reset(instance) == VS_OK &&
                    vs_core_write(instance, VS_SCU_REG_BASE + VS_SCU_IMS, 4U,
                                  UINT32_C(0x0000BF7F)) &&
                    vs_instance_advance(instance, 1U, &advance) == VS_OK;
                if (delivery_ok) {
                    delivery_ok =
                        vs_scu_raise_smpc(instance) == 1 &&
                        vs_instance_advance(instance, 2U, &advance) == VS_OK &&
                        advance.consumed_ticks == 2U &&
                        vs_retail_cpu_state_get(instance, &state) == VS_OK &&
                        state.pc == UINT32_C(0x200) &&
                        (state.sr & UINT32_C(0xF0)) == UINT32_C(0x80) &&
                        vs_core_read(instance, VS_SCU_REG_BASE + VS_SCU_IST, 4U, &value) &&
                        (value & (UINT32_C(1) << 7U)) == 0U &&
                        vs_core_read(instance, UINT32_C(0x06001FF8), 4U, &value) &&
                        value == UINT32_C(0x104);
                }
                if (delivery_ok)
                    checks[check_count++] = "smpc_raise_unmasked_entry";
                else
                    passed = 0;

                delivery_ok =
                    vs_retail_reset(instance) == VS_OK &&
                    vs_core_write(instance, VS_SCU_REG_BASE + VS_SCU_IMS, 4U,
                                  UINT32_C(0x0000BFFF)) &&
                    vs_instance_advance(instance, 1U, &advance) == VS_OK;
                if (delivery_ok) {
                    delivery_ok =
                        vs_scu_raise_smpc(instance) == 1 &&
                        vs_instance_advance(instance, 2U, &advance) == VS_OK &&
                        advance.consumed_ticks == 2U &&
                        vs_retail_cpu_state_get(instance, &state) == VS_OK &&
                        /* The third tick executes the loop BRA at 0x104, so
                         * PC rests on its delay slot 0x106, not the handler. */
                        state.pc == UINT32_C(0x106) &&
                        (state.sr & UINT32_C(0xF0)) == 0U &&
                        vs_core_read(instance, VS_SCU_REG_BASE + VS_SCU_IST, 4U, &value) &&
                        (value & (UINT32_C(1) << 7U)) != 0U;
                }
                if (delivery_ok)
                    checks[check_count++] = "smpc_raise_masked_pending";
                else
                    passed = 0;

                /* Only input 16 is modelled; a refused raise changes nothing. */
                value = 0U;
                if (vs_core_read(instance, VS_SCU_REG_BASE + VS_SCU_IST, 4U, &value) &&
                    vs_scu_raise_external(instance, 17U) == 0) {
                    uint32_t after = 0U;
                    if (vs_core_read(instance, VS_SCU_REG_BASE + VS_SCU_IST, 4U, &after) &&
                        after == value)
                        checks[check_count++] = "external16_wrong_input_refused";
                    else
                        passed = 0;
                } else {
                    passed = 0;
                }

                /* A non-retail instance is refused with no state change. */
                if (vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2, &profile6) == VS_OK &&
                    vs_scu_raise_external(profile6, 16U) == 0 &&
                    vs_instance_interrupt_work_get(profile6, &work) == VS_OK &&
                    work.ist == UINT32_C(0))
                    checks[check_count++] = "external16_non_retail_refused";
                else
                    passed = 0;
            }
            free(image);
        }
        if (profile6 != NULL) (void)vs_instance_destroy(&profile6);
    }

    /* Discovery: an unmodelled SCU offset is stubbed (read 0) and recorded,
     * while a modelled refusal (write-only IMS read, wrong-width RSEL read)
     * stays typed and is still recorded. A local list proves the 256-entry
     * bound and dedup through the record function. */
    {
        vs_retail_discovery_entry scu_entries[VS_RETAIL_DISCOVERY_MAX];
        vs_onchip local;
        size_t scu_count = 0U;
        uint32_t cap_index;
        int filled = 1;
        int discovery_ok;

        vs_retail_discovery_enable(instance);
        value = PROBE_SCU_SENTINEL;
        discovery_ok =
            vs_core_read(instance, VS_SCU_REG_BASE + UINT32_C(0xD0), 4U, &value) &&
            value == UINT32_C(0) &&
            vs_retail_discovery_get_scu(instance, scu_entries,
                                        VS_RETAIL_DISCOVERY_MAX, &scu_count) &&
            scu_count == 1U &&
            scu_entries[0].address == VS_SCU_REG_BASE + UINT32_C(0xD0) &&
            scu_entries[0].width == 4U && scu_entries[0].write == 0U;
        if (discovery_ok)
            checks[check_count++] = "discovery_unmodelled_scu_stubbed";
        else
            passed = 0;

        discovery_ok =
            scu_read_refused(instance, VS_SCU_REG_BASE + VS_SCU_IMS, 4U,
                             VS_GUEST_FAULT_SCU_UNADMITTED) &&
            vs_retail_discovery_get_scu(instance, scu_entries,
                                        VS_RETAIL_DISCOVERY_MAX, &scu_count) &&
            scu_count == 2U;
        if (discovery_ok)
            checks[check_count++] = "discovery_modelled_refusal_recorded";
        else
            passed = 0;

        discovery_ok =
            scu_read_refused(instance, VS_SCU_REG_BASE + VS_SCU_RSEL, 2U,
                             VS_GUEST_FAULT_SCU_ACCESS_WIDTH) &&
            vs_retail_discovery_get_scu(instance, scu_entries,
                                        VS_RETAIL_DISCOVERY_MAX, &scu_count) &&
            scu_count == 3U;
        if (discovery_ok)
            checks[check_count++] = "discovery_wrong_width_refused";
        else
            passed = 0;

        (void)memset(&local, 0, sizeof local);
        for (cap_index = 0U; cap_index < VS_ONCHIP_DISCOVERY_MAX; ++cap_index) {
            if (!vs_onchip_discovery_record_scu(&local, cap_index, 4U, 0,
                                                UINT32_C(0), UINT64_C(0))) {
                filled = 0;
                break;
            }
        }
        discovery_ok =
            filled &&
            vs_onchip_discovery_record_scu(&local, 0U, 4U, 0, UINT32_C(0),
                                           UINT64_C(0)) == 1 &&
            vs_onchip_discovery_record_scu(&local, VS_ONCHIP_DISCOVERY_MAX, 4U, 0,
                                           UINT32_C(0), UINT64_C(0)) == 0;
        if (discovery_ok)
            checks[check_count++] = "discovery_cap_256";
        else
            passed = 0;
    }

    (void)printf("{\"status\":\"%s\",\"cases\":[", passed ? "pass" : "fail");
    for (index = 0U; index < check_count; ++index) {
        if (index != 0U) (void)putchar(',');
        (void)printf("\"%s\"", checks[index]);
    }
    (void)printf("]}\n");

    (void)vs_instance_destroy(&instance);
    return passed && fflush(stdout) == 0 && ferror(stdout) == 0 ? 0 : 1;
}

#define PROBE_VDP2_CHECKS 24U

static int vdp2_read_word(vs_instance *instance, uint32_t address, uint32_t *out_value)
{
    uint32_t value = PROBE_SCU_SENTINEL;

    if (!vs_core_read(instance, address, 2U, &value)) return 0;
    *out_value = value;
    return 1;
}

static int vdp2_read_refused(vs_instance *instance, uint32_t address, size_t width,
                             vs_guest_fault_kind expected)
{
    uint32_t value = PROBE_SCU_SENTINEL;
    uint32_t fault_address = 0;

    if (vs_core_read(instance, address, width, &value)) return 0;
    if (value != PROBE_SCU_SENTINEL) return 0;
    return vs_core_data_fault(instance, &fault_address) == expected &&
           fault_address == address;
}

static int vdp2_write_refused(vs_instance *instance, uint32_t address, size_t width,
                              uint32_t value, vs_guest_fault_kind expected)
{
    uint32_t fault_address = 0;

    if (vs_core_write(instance, address, width, value)) return 0;
    return vs_core_data_fault(instance, &fault_address) == expected &&
           fault_address == address;
}

/* Advances through target_tick inclusive, in chunks no larger than one call
 * budget. vs_instance_advance writes the counters for the tick it is processing
 * before incrementing, so the registers hold target_tick's values after this
 * returns (tick T requires processing through T, not T - 1). */
static int vdp2_advance_through(vs_instance *instance, uint64_t *tick,
                                uint64_t target_tick)
{
    while (*tick <= target_tick) {
        const uint64_t remaining = target_tick + 1U - *tick;
        const uint64_t chunk =
            remaining < VS_DIRECT_LOAD_TICKS_PER_CALL ? remaining : VS_DIRECT_LOAD_TICKS_PER_CALL;
        vs_advance_result result;

        if (vs_instance_advance(instance, chunk, &result) != VS_OK) return 0;
        if (result.fault_kind != VS_GUEST_FAULT_NONE || result.consumed_ticks == 0U)
            return 0;
        *tick = result.total_ticks;
    }
    return 1;
}

/* Authored 512 KiB image shared by the device self-tests: reset PC 0x100,
 * reset SP 0x06002000, and BRA -2 (0xAFFE) with its NOP (0x0009) delay slot at
 * 0x100. The CPU loops without touching memory, so a self-test drives device
 * state only. Returns NULL on allocation or instance-creation failure. */
vs_instance *probe_authored_instance(void)
{
    vs_instance *instance = NULL;
    uint8_t *image = calloc(1U, VS_RETAIL_BIOS_CAPACITY);

    if (image == NULL) return NULL;
    /* Reset vector: PC 0x00000100, SP 0x06002000 (big-endian). */
    image[0] = UINT8_C(0x00);
    image[1] = UINT8_C(0x00);
    image[2] = UINT8_C(0x01);
    image[3] = UINT8_C(0x00);
    image[4] = UINT8_C(0x06);
    image[5] = UINT8_C(0x00);
    image[6] = UINT8_C(0x20);
    image[7] = UINT8_C(0x00);
    image[0x100U] = UINT8_C(0xAF);
    image[0x101U] = UINT8_C(0xFE);
    image[0x102U] = UINT8_C(0x00);
    image[0x103U] = UINT8_C(0x09);
    if (vs_retail_create(&instance) != VS_OK) {
        free(image);
        return NULL;
    }
    if (vs_retail_load_bios(instance, image, VS_RETAIL_BIOS_CAPACITY) != VS_OK ||
        vs_retail_reset(instance) != VS_OK) {
        free(image);
        (void)vs_instance_destroy(&instance);
        return NULL;
    }
    free(image);
    return instance;
}

/* Proves the retail VDP2 counter model through the guest read/write path: the
 * counters are derived from the deterministic tick at the PAL 313-line model,
 * DISP gates VBLANK, and every other access is a typed refusal that commits
 * nothing. The authored program is BRA -2 plus its NOP delay slot, so the CPU
 * loops without touching memory. It asserts modelled counter behavior only; it
 * does not name a next boot blocker. */
int vdp2_self_test(void)
{
    static const uint32_t tvmd_address = UINT32_C(0x25F80000);
    static const uint32_t tvstat_address = UINT32_C(0x25F80004);
    static const uint32_t hcnt_address = UINT32_C(0x25F80008);
    static const uint32_t vcnt_address = UINT32_C(0x25F8000A);
    const char *checks[PROBE_VDP2_CHECKS];
    size_t check_count = 0U;
    vs_instance *instance = NULL;
    uint64_t tick = 0U;
    uint32_t value = 0U;
    int passed = 1;
    size_t index;

    instance = probe_authored_instance();
    if (instance == NULL) {
        (void)fprintf(stderr, "virtuasaturn-probe: could not create the authored retail instance\n");
        return 1;
    }

    /* TVMD reset 0; a DISP write round-trips. */
    if (vdp2_read_word(instance, tvmd_address, &value) && value == UINT32_C(0))
        checks[check_count++] = "tvmd_reset_zero";
    else
        passed = 0;

    /* Tick 0 with DISP=0 forces VBLANK: 0x8 | ODD 0x2 | PAL 0x1 = 0x000B. */
    if (vdp2_advance_through(instance, &tick, UINT64_C(0)) &&
        vdp2_read_word(instance, tvstat_address, &value) && value == UINT32_C(0x000B))
        checks[check_count++] = "tvstat_tick0_disp_off";
    else
        passed = 0;

    if (vs_core_write(instance, tvmd_address, 2U, UINT32_C(0x8000)) &&
        vdp2_read_word(instance, tvmd_address, &value) && value == UINT32_C(0x8000))
        checks[check_count++] = "tvmd_disp_roundtrip";
    else
        passed = 0;

    /* Line 0 with DISP=1: no VBLANK or HBLANK, ODD 0x2 | PAL 0x1 = 0x0003. */
    if (vdp2_advance_through(instance, &tick, UINT64_C(1)) &&
        vdp2_read_word(instance, tvstat_address, &value) && value == UINT32_C(0x0003))
        checks[check_count++] = "tvstat_line0_disp_on";
    else
        passed = 0;

    /* A reserved TVMD value bit is a typed refusal that stores nothing. */
    if (vdp2_write_refused(instance, tvmd_address, 2U, UINT32_C(0x0008),
                           VS_GUEST_FAULT_DATA_RANGE) &&
        vdp2_read_word(instance, tvmd_address, &value) && value == UINT32_C(0x8000))
        checks[check_count++] = "tvmd_reserved_refused";
    else
        passed = 0;

    /* The counters are read-only; the refusal preserves the tick's values. */
    if (vdp2_write_refused(instance, tvstat_address, 2U, UINT32_C(0),
                           VS_GUEST_FAULT_DATA_RANGE) &&
        vdp2_write_refused(instance, hcnt_address, 2U, UINT32_C(0),
                           VS_GUEST_FAULT_DATA_RANGE) &&
        vdp2_write_refused(instance, vcnt_address, 2U, UINT32_C(0),
                           VS_GUEST_FAULT_DATA_RANGE) &&
        vdp2_read_word(instance, tvstat_address, &value) && value == UINT32_C(0x0003))
        checks[check_count++] = "counters_write_refused";
    else
        passed = 0;

    /* Word-only: byte and longword accesses are typed refusals. */
    if (vdp2_read_refused(instance, tvmd_address, 1U, VS_GUEST_FAULT_DATA_RANGE) &&
        vdp2_write_refused(instance, tvmd_address, 1U, UINT32_C(0),
                           VS_GUEST_FAULT_DATA_RANGE))
        checks[check_count++] = "byte_refused";
    else
        passed = 0;
    if (vdp2_read_refused(instance, tvmd_address, 4U, VS_GUEST_FAULT_DATA_RANGE) &&
        vdp2_write_refused(instance, tvmd_address, 4U, UINT32_C(0),
                           VS_GUEST_FAULT_DATA_RANGE))
        checks[check_count++] = "longword_refused";
    else
        passed = 0;

    /* The four modelled registers are 16-bit, so a byte read of a register's
     * upper byte is still a modelled access: a typed wrong-width refusal, never
     * a synthesized value. */
    if (vdp2_read_refused(instance, UINT32_C(0x25F80001), 1U,
                          VS_GUEST_FAULT_DATA_RANGE))
        checks[check_count++] = "upper_byte_refused";
    else
        passed = 0;

    /* An unmodelled offset is a typed refusal with the destination and stored
     * state unchanged (normal mode never stubs). */
    if (vdp2_read_refused(instance, UINT32_C(0x25F80010), 4U, VS_GUEST_FAULT_DATA_RANGE) &&
        vdp2_write_refused(instance, UINT32_C(0x25F80010), 4U, UINT32_C(0xDEADBEEF),
                           VS_GUEST_FAULT_DATA_RANGE) &&
        vdp2_read_word(instance, tvmd_address, &value) && value == UINT32_C(0x8000))
        checks[check_count++] = "unmodelled_offset_refused";
    else
        passed = 0;

    /* Tick 768: HCNT 768 and HBLANK 0x4 | ODD 0x2 | PAL 0x1 = 0x0007. */
    if (vdp2_advance_through(instance, &tick, UINT64_C(768)) &&
        vdp2_read_word(instance, hcnt_address, &value) && value == UINT32_C(768) &&
        vdp2_read_word(instance, tvstat_address, &value) && value == UINT32_C(0x0007))
        checks[check_count++] = "hblank_tick_768";
    else
        passed = 0;

    /* Tick 229376: VCNT 224 and VBLANK 0x8 | ODD 0x2 | PAL 0x1 = 0x000B. */
    if (vdp2_advance_through(instance, &tick, UINT64_C(229376)) &&
        vdp2_read_word(instance, vcnt_address, &value) && value == UINT32_C(224) &&
        vdp2_read_word(instance, tvstat_address, &value) && value == UINT32_C(0x000B))
        checks[check_count++] = "vblank_in_line_224";
    else
        passed = 0;

    /* The 320512-tick frame boundary wraps VCNT to 0. */
    if (vdp2_advance_through(instance, &tick, UINT64_C(320512)) &&
        vdp2_read_word(instance, vcnt_address, &value) && value == UINT32_C(0) &&
        vdp2_read_word(instance, hcnt_address, &value) && value == UINT32_C(0))
        checks[check_count++] = "frame_boundary_vcnt_zero";
    else
        passed = 0;

    /* Discovery: an unmodelled VDP2 offset is stubbed (read 0) and recorded,
     * while a modelled read-only refusal (TVSTAT write) and a wrong-width
     * modelled read stay typed and are still recorded. */
    {
        vs_retail_discovery_entry vdp2_entries[VS_RETAIL_DISCOVERY_MAX];
        size_t vdp2_count = 0U;
        int discovery_ok;

        vs_retail_discovery_enable(instance);
        value = PROBE_SCU_SENTINEL;
        discovery_ok =
            vs_core_read(instance, UINT32_C(0x25F80010), 4U, &value) &&
            value == UINT32_C(0) &&
            vs_retail_discovery_get_vdp2(instance, vdp2_entries,
                                         VS_RETAIL_DISCOVERY_MAX, &vdp2_count) &&
            vdp2_count == 1U &&
            vdp2_entries[0].address == UINT32_C(0x25F80010) &&
            vdp2_entries[0].width == 4U && vdp2_entries[0].write == 0U;
        if (discovery_ok)
            checks[check_count++] = "discovery_unmodelled_vdp2_stubbed";
        else
            passed = 0;

        discovery_ok =
            vdp2_write_refused(instance, tvstat_address, 2U, UINT32_C(0),
                               VS_GUEST_FAULT_DATA_RANGE) &&
            vs_retail_discovery_get_vdp2(instance, vdp2_entries,
                                         VS_RETAIL_DISCOVERY_MAX, &vdp2_count) &&
            vdp2_count == 2U;
        if (discovery_ok)
            checks[check_count++] = "discovery_modelled_refusal_recorded";
        else
            passed = 0;

        discovery_ok =
            vdp2_read_refused(instance, tvmd_address, 1U, VS_GUEST_FAULT_DATA_RANGE) &&
            vs_retail_discovery_get_vdp2(instance, vdp2_entries,
                                         VS_RETAIL_DISCOVERY_MAX, &vdp2_count) &&
            vdp2_count == 3U;
        if (discovery_ok)
            checks[check_count++] = "discovery_wrong_width_refused";
        else
            passed = 0;

        /* The upper byte of a modelled register is a modelled access, so its
         * wrong-width refusal stays typed instead of being discovery-stubbed. */
        discovery_ok =
            vdp2_read_refused(instance, UINT32_C(0x25F80001), 1U,
                              VS_GUEST_FAULT_DATA_RANGE) &&
            vs_retail_discovery_get_vdp2(instance, vdp2_entries,
                                         VS_RETAIL_DISCOVERY_MAX, &vdp2_count) &&
            vdp2_count == 4U;
        if (discovery_ok)
            checks[check_count++] = "discovery_upper_byte_refused";
        else
            passed = 0;

        /* An access that starts in the window but crosses out of it is an
         * address fault, never a stubbable unmodelled offset. */
        discovery_ok =
            vdp2_read_refused(instance, UINT32_C(0x25F800FF), 2U,
                              VS_GUEST_FAULT_DATA_RANGE) &&
            vs_retail_discovery_get_vdp2(instance, vdp2_entries,
                                         VS_RETAIL_DISCOVERY_MAX, &vdp2_count) &&
            vdp2_count == 5U;
        if (discovery_ok)
            checks[check_count++] = "discovery_crossing_window_refused";
        else
            passed = 0;
    }

    (void)printf("{\"status\":\"%s\",\"cases\":[", passed ? "pass" : "fail");
    for (index = 0U; index < check_count; ++index) {
        if (index != 0U) (void)putchar(',');
        (void)printf("\"%s\"", checks[index]);
    }
    (void)printf("]}\n");

    (void)vs_instance_destroy(&instance);
    return passed && fflush(stdout) == 0 && ferror(stdout) == 0 ? 0 : 1;
}
