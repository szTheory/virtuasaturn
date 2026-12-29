/*
 * Retail CD block self-tests of the boot probe (--cd-self-test).
 */

#include "retail_probe.h"

/* ---- Retail CD block self-test ---- */
#define PROBE_CD_CHECKS 192U

static int cd_read_word(vs_instance *instance, uint32_t address, uint32_t *out_value)
{
    uint32_t value = PROBE_SCU_SENTINEL;

    if (!vs_core_read(instance, address, 2U, &value)) return 0;
    *out_value = value;
    return 1;
}

static int cd_write_word(vs_instance *instance, uint32_t address, uint32_t value)
{
    return vs_core_write(instance, address, 2U, value);
}

/* A refused write must report the typed kind at the accessed address. */
static int cd_write_refused(vs_instance *instance, uint32_t address, size_t width,
                            uint32_t value, vs_guest_fault_kind expected)
{
    uint32_t fault_address = 0;

    if (vs_core_write(instance, address, width, value)) return 0;
    return vs_core_data_fault(instance, &fault_address) == expected &&
           fault_address == address;
}

/* A refused read must leave the caller's destination untouched. */
static int cd_read_refused(vs_instance *instance, uint32_t address, size_t width,
                           vs_guest_fault_kind expected)
{
    uint32_t value = PROBE_SCU_SENTINEL;
    uint32_t fault_address = 0;

    if (vs_core_read(instance, address, width, &value)) return 0;
    if (value != PROBE_SCU_SENTINEL) return 0;
    return vs_core_data_fault(instance, &fault_address) == expected &&
           fault_address == address;
}

static int cd_advance(vs_instance *instance, uint64_t ticks)
{
    vs_advance_result result;

    return vs_instance_advance(instance, ticks, &result) == VS_OK &&
           result.fault_kind == VS_GUEST_FAULT_NONE;
}

/* Latches CR1-CR4 through the guest path; the CR4 write triggers. */
static int cd_issue(vs_instance *instance, uint32_t cr1, uint32_t cr2,
                    uint32_t cr3, uint32_t cr4)
{
    return cd_write_word(instance, VS_CD_REG_BASE + VS_CD_CR1, cr1) &&
           cd_write_word(instance, VS_CD_REG_BASE + VS_CD_CR2, cr2) &&
           cd_write_word(instance, VS_CD_REG_BASE + VS_CD_CR3, cr3) &&
           cd_write_word(instance, VS_CD_REG_BASE + VS_CD_CR4, cr4);
}

/* Loads the interrupt image: LDC R0,SR at 0x100 (clears SR I and inhibits the
 * next instruction), NOP at 0x102, a BRA -2 loop at 0x104 with its NOP delay
 * slot, a BRA -2 handler at 0x200, and the vector 0x50 slot at 0x140 holding
 * 0x00000200. */
static int cd_load_interrupt_image(vs_instance *instance)
{
    uint8_t *image = calloc(1U, VS_RETAIL_BIOS_CAPACITY);
    int ok;

    if (image == NULL) return 0;
    image[2] = UINT8_C(0x01); /* PC 0x00000100 */
    image[4] = UINT8_C(0x06); /* SP 0x06002000 */
    image[6] = UINT8_C(0x20);
    image[0x100U] = UINT8_C(0x40);
    image[0x101U] = UINT8_C(0x0e);
    image[0x102U] = UINT8_C(0x00);
    image[0x103U] = UINT8_C(0x09);
    image[0x104U] = UINT8_C(0xaf);
    image[0x105U] = UINT8_C(0xfe);
    image[0x106U] = UINT8_C(0x00);
    image[0x107U] = UINT8_C(0x09);
    image[0x142U] = UINT8_C(0x02); /* vector 0x50 (0x140) = 0x00000200 */
    image[0x200U] = UINT8_C(0xaf);
    image[0x201U] = UINT8_C(0xfe);
    image[0x202U] = UINT8_C(0x00);
    image[0x203U] = UINT8_C(0x09);
    ok = vs_retail_load_bios(instance, image, VS_RETAIL_BIOS_CAPACITY) == VS_OK &&
         vs_retail_reset(instance) == VS_OK;
    free(image);
    return ok;
}

/* Issues a command from a clean reset and asserts its four response registers
 * and the command's HIRQ bits after the next-tick completion. */
static int cd_command_response(vs_instance *instance, uint32_t cr1, uint32_t cr2,
                               uint32_t cr3, uint32_t cr4, uint16_t expected_hirq,
                               uint32_t expected_cr1, uint32_t expected_cr2,
                               uint32_t expected_cr3, uint32_t expected_cr4)
{
    uint32_t value = 0U;

    if (vs_retail_reset(instance) != VS_OK) return 0;
    /* The reset HIRQ already has some command bits set; clear it so the
     * command has to raise its own. */
    if (!cd_write_word(instance, VS_CD_REG_BASE + VS_CD_HIRQ, UINT32_C(0))) return 0;
    if (!cd_issue(instance, cr1, cr2, cr3, cr4)) return 0;
    if (!cd_advance(instance, 2U)) return 0;
    return cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR1, &value) &&
           value == expected_cr1 &&
           cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR2, &value) &&
           value == expected_cr2 &&
           cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR3, &value) &&
           value == expected_cr3 &&
           cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR4, &value) &&
           value == expected_cr4 &&
           cd_read_word(instance, VS_CD_REG_BASE + VS_CD_HIRQ, &value) &&
           (value & expected_hirq) == expected_hirq;
}

/* Issues a command from a clean reset and asserts a refused completion raises
 * the typed data-range fault at the CR4 register (the guest boundary is never
 * shown a refused command as accepted). The model-side contract (CR1-CR4
 * latched, CMOK restored, pending cleared) is checked by cd_model_refusal. */
static int cd_command_refused(vs_instance *instance, uint32_t cr1, uint32_t cr2,
                              uint32_t cr3, uint32_t cr4)
{
    vs_advance_result result;

    if (vs_retail_reset(instance) != VS_OK) return 0;
    if (!cd_issue(instance, cr1, cr2, cr3, cr4)) return 0;
    if (vs_instance_advance(instance, 2U, &result) != VS_OK) return 0;
    return result.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT &&
           result.fault_kind == VS_GUEST_FAULT_DATA_RANGE &&
           result.fault_address == VS_CD_REG_BASE + VS_CD_CR4;
}

/* Drives a stack model to the completion tick and returns its refusal code. */
static int cd_model_refusal(uint32_t cr1, uint32_t cr2, uint32_t cr3, uint32_t cr4,
                            uint8_t expected)
{
    vs_cd model = {0};
    uint32_t fault = 0;

    vs_cd_reset(&model);
    if (vs_cd_write(&model, VS_CD_REG_BASE + VS_CD_CR1, 2U, cr1, 0U, &fault) !=
            VS_GUEST_FAULT_NONE ||
        vs_cd_write(&model, VS_CD_REG_BASE + VS_CD_CR2, 2U, cr2, 0U, &fault) !=
            VS_GUEST_FAULT_NONE ||
        vs_cd_write(&model, VS_CD_REG_BASE + VS_CD_CR3, 2U, cr3, 0U, &fault) !=
            VS_GUEST_FAULT_NONE ||
        vs_cd_write(&model, VS_CD_REG_BASE + VS_CD_CR4, 2U, cr4, 0U, &fault) !=
            VS_GUEST_FAULT_NONE)
        return 0;
    if (vs_cd_tick(&model, 1U) != 2) return 0;
    return model.last_refusal == expected &&
           (model.hirq & VS_CD_HIRQ_CMOK) != 0U && model.pending == 0U &&
           model.fad == VS_CD_MODEL_FAD && model.status == VS_CD_STATUS_PAUSE &&
           model.cr[0] == (uint16_t)cr1 && model.cr[1] == (uint16_t)cr2 &&
           model.cr[2] == (uint16_t)cr3 && model.cr[3] == (uint16_t)cr4;
}

/* E0 followed by E1 on a stack model: satauth = 4 and CR2 = 4. */
static int cd_model_auth_sequence(void)
{
    vs_cd model = {0};
    uint32_t fault = 0;

    vs_cd_reset(&model);
    if (vs_cd_write(&model, VS_CD_REG_BASE + VS_CD_CR1, 2U, UINT32_C(0xe000), 0U, &fault) !=
            VS_GUEST_FAULT_NONE ||
        vs_cd_write(&model, VS_CD_REG_BASE + VS_CD_CR2, 2U, 0U, 0U, &fault) !=
            VS_GUEST_FAULT_NONE ||
        vs_cd_write(&model, VS_CD_REG_BASE + VS_CD_CR3, 2U, 0U, 0U, &fault) !=
            VS_GUEST_FAULT_NONE ||
        vs_cd_write(&model, VS_CD_REG_BASE + VS_CD_CR4, 2U, 0U, 0U, &fault) !=
            VS_GUEST_FAULT_NONE)
        return 0;
    if (vs_cd_tick(&model, 1U) != 1 || model.satauth != UINT8_C(4)) return 0;
    if (vs_cd_write(&model, VS_CD_REG_BASE + VS_CD_CR1, 2U, UINT32_C(0xe100), 0U, &fault) !=
            VS_GUEST_FAULT_NONE ||
        vs_cd_write(&model, VS_CD_REG_BASE + VS_CD_CR2, 2U, 0U, 0U, &fault) !=
            VS_GUEST_FAULT_NONE ||
        vs_cd_write(&model, VS_CD_REG_BASE + VS_CD_CR3, 2U, 0U, 0U, &fault) !=
            VS_GUEST_FAULT_NONE ||
        vs_cd_write(&model, VS_CD_REG_BASE + VS_CD_CR4, 2U, 0U, 0U, &fault) !=
            VS_GUEST_FAULT_NONE)
        return 0;
    if (vs_cd_tick(&model, 3U) != 1) return 0;
    return model.satauth == UINT8_C(4) && model.cr[1] == UINT16_C(0x0004);
}

/* ---- Host-supplied sector provider cases ---- */

/* A fake MODE1/2352 reader for the provider cases. FAD 150-165 returns a
 * synthetic sector with the 12-byte sync, mode byte 1 and 0x53 user bytes (the
 * optional first four user bytes prove big-endian assembly); FAD 200 is an
 * audio track; any other FAD is out of range. A null context is unavailable. */
typedef struct {
    const uint8_t *first_user;
    int non_mode1;
    unsigned calls;
} cd_fake_context;

static vs_cd_sector_status cd_fake_reader(void *context, uint32_t fad,
                                          uint8_t out[VS_CD_SECTOR_BYTES])
{
    cd_fake_context *fake = context;
    size_t index;

    if (fake == NULL) return VS_CD_SECTOR_UNAVAILABLE;
    ++fake->calls;
    if (fad == UINT32_C(200)) return VS_CD_SECTOR_AUDIO;
    if (fad < UINT32_C(150) || fad > UINT32_C(165)) return VS_CD_SECTOR_OUT_OF_RANGE;
    (void)memset(out, 0, VS_CD_SECTOR_BYTES);
    out[0] = UINT8_C(0x00);
    for (index = 1U; index <= 10U; ++index) out[index] = UINT8_C(0xff);
    out[11] = UINT8_C(0x00);
    out[15] = fake->non_mode1 ? UINT8_C(0x02) : UINT8_C(0x01);
    for (index = VS_CD_USER_OFFSET; index < VS_CD_USER_OFFSET + VS_CD_USER_BYTES; ++index)
        out[index] = UINT8_C(0x53);
    if (fake->first_user != NULL)
        (void)memcpy(out + VS_CD_USER_OFFSET, fake->first_user, 4U);
    return VS_CD_SECTOR_OK;
}

/* Latches CR1-CR4 on a stack model (no reset), then completes at tick 1. */
static int cd_model_issue(vs_cd *model, uint32_t cr1, uint32_t cr2,
                          uint32_t cr3, uint32_t cr4)
{
    uint32_t fault = 0U;

    return vs_cd_write(model, VS_CD_REG_BASE + VS_CD_CR1, 2U, cr1, 0U, &fault) ==
               VS_GUEST_FAULT_NONE &&
           vs_cd_write(model, VS_CD_REG_BASE + VS_CD_CR2, 2U, cr2, 0U, &fault) ==
               VS_GUEST_FAULT_NONE &&
           vs_cd_write(model, VS_CD_REG_BASE + VS_CD_CR3, 2U, cr3, 0U, &fault) ==
               VS_GUEST_FAULT_NONE &&
           vs_cd_write(model, VS_CD_REG_BASE + VS_CD_CR4, 2U, cr4, 0U, &fault) ==
               VS_GUEST_FAULT_NONE;
}

/* 0x06 End Data Transfer ends the staged transfer even when the guest passes a
 * non-zero CR4; it must not re-arm the count. */
static int cd_end_transfer_clears(void)
{
    vs_cd model = {0};

    vs_cd_reset(&model);
    model.data_remaining = UINT32_C(5);
    if (!cd_model_issue(&model, UINT32_C(0x0600), UINT32_C(0), UINT32_C(0),
                        UINT32_C(5)))
        return 0;
    if (vs_cd_tick(&model, 1U) != 1) return 0;
    return model.data_remaining == UINT32_C(0);
}

/* A 0x63 transfer staged at `fad` on a stack model with the fake source, then
 * a data-port longword read that must be a typed refusal leaving the FIFO and
 * the transfer counters unchanged. */
static int cd_provider_refusal(uint32_t fad, int non_mode1)
{
    vs_cd model = {0};
    cd_fake_context fake = {0};
    uint32_t value = PROBE_SCU_SENTINEL;
    uint32_t fault = 0U;

    vs_cd_reset(&model);
    model.source.read = cd_fake_reader;
    model.source.context = &fake;
    model.fad = fad;
    fake.non_mode1 = non_mode1;
    if (!cd_model_issue(&model, UINT32_C(0x6300), 0U, 0U, 1U)) return 0;
    if (vs_cd_tick(&model, 1U) != 1) return 0;
    if (model.data_fad != fad || model.data_remaining != 1U) return 0;
    if (vs_cd_read(&model, VS_CD_DATA_PORT_BASE, 4U, &value, &fault) !=
        VS_GUEST_FAULT_DATA_RANGE)
        return 0;
    return fault == VS_CD_DATA_PORT_BASE && value == PROBE_SCU_SENTINEL &&
           model.data_fad == fad && model.data_remaining == 1U &&
           model.fifo_offset == 0U && model.fifo_length == 0U &&
           fake.calls == 1U;
}

/* A missing source with a staged transfer is a typed refusal, and a null
 * reader context reports UNAVAILABLE. */
static int cd_provider_unavailable(void)
{
    vs_cd model = {0};
    uint8_t raw[VS_CD_SECTOR_BYTES];
    uint32_t value = PROBE_SCU_SENTINEL;
    uint32_t fault = 0U;

    vs_cd_reset(&model);
    model.fad = UINT32_C(150);
    model.data_fad = UINT32_C(150);
    model.data_remaining = 1U;
    if (vs_cd_read(&model, VS_CD_DATA_PORT_BASE, 4U, &value, &fault) !=
        VS_GUEST_FAULT_DATA_RANGE)
        return 0;
    return fault == VS_CD_DATA_PORT_BASE && value == PROBE_SCU_SENTINEL &&
           model.data_fad == UINT32_C(150) && model.data_remaining == 1U &&
           model.source_calls == 0U &&
           cd_fake_reader(NULL, UINT32_C(150), raw) == VS_CD_SECTOR_UNAVAILABLE;
}

/* A 0x63 transfer of one sector at FAD 150: the 2048 user bytes are served
 * across 512 longwords from the data port and the DTR, both aliases, in
 * big-endian order. */
static int cd_provider_mode1(vs_instance *instance, cd_fake_context *fake)
{
    static const uint8_t ordered[4] = {UINT8_C(0x01), UINT8_C(0x02),
                                       UINT8_C(0x03), UINT8_C(0x04)};
    static const uint32_t ports[4] = {
        VS_CD_DATA_PORT_BASE, VS_CD_REG_BASE,
        VS_CD_DATA_PORT_ALIAS, VS_CD_REG_ALIAS
    };
    uint32_t value = 0U;
    size_t index;

    fake->first_user = ordered;
    if (vs_retail_set_sector_source(instance, cd_fake_reader, fake) != VS_OK)
        return 0;
    if (vs_retail_reset(instance) != VS_OK) return 0;
    if (!cd_issue(instance, UINT32_C(0x6300), 0U, 0U, 1U)) return 0;
    if (!cd_advance(instance, 2U)) return 0;
    for (index = 0U; index < VS_CD_USER_BYTES / 4U; ++index) {
        const uint32_t expected = index == 0U ? UINT32_C(0x01020304) :
                                                  UINT32_C(0x53535353);
        if (!vs_core_read(instance, ports[index % 4U], 4U, &value) ||
            value != expected)
            return 0;
    }
    return fake->calls == 1U &&
           cd_read_refused(instance, VS_CD_DATA_PORT_BASE, 4U,
                           VS_GUEST_FAULT_DATA_RANGE);
}

/* 0x51 reports the staged transfer's available blocks when a source is
 * installed; the no-source case stays 0 (cd_command_0x51). */
static int cd_sector_number_available(vs_instance *instance, cd_fake_context *fake)
{
    uint32_t value = 0U;

    fake->first_user = NULL;
    fake->non_mode1 = 0;
    if (vs_retail_set_sector_source(instance, cd_fake_reader, fake) != VS_OK)
        return 0;
    if (vs_retail_reset(instance) != VS_OK) return 0;
    /* Stage a one-sector 0x63 transfer, then ask for the available blocks. */
    if (!cd_issue(instance, UINT32_C(0x6300), UINT32_C(0), UINT32_C(0),
                  UINT32_C(1)) ||
        !cd_advance(instance, 2U))
        return 0;
    if (!cd_issue(instance, UINT32_C(0x5100), UINT32_C(0), UINT32_C(0),
                  UINT32_C(0)) ||
        !cd_advance(instance, 2U))
        return 0;
    return cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR4, &value) &&
           value == UINT32_C(1);
}

/* A 0x02 with an installed 408-byte TOC serves 0x4100 first and all 204 words
 * in order; the odd, byte and longword info-port accesses refuse without
 * advancing the cursor. */
static int cd_toc_served(vs_instance *instance)
{
    uint8_t toc[VS_CD_TOC_BYTES];
    uint32_t value = 0U;
    size_t index;

    (void)memset(toc, 0xff, sizeof toc);
    toc[0] = UINT8_C(0x41);
    toc[1] = UINT8_C(0x00);
    toc[2] = UINT8_C(0x00);
    toc[3] = UINT8_C(0x96);
    if (vs_retail_set_toc(instance, toc, VS_CD_TOC_BYTES) != VS_OK) return 0;
    if (!cd_command_response(instance, UINT32_C(0x0200), 0U, 0U, 0U,
                             VS_CD_HIRQ_CMOK | VS_CD_HIRQ_DRDY,
                             UINT32_C(0x0100), UINT32_C(0x00cc),
                             UINT32_C(0x0000), UINT32_C(0x0000)))
        return 0;
    for (index = 0U; index < VS_CD_TOC_BYTES / 2U; ++index) {
        const uint32_t address =
            (index & 1U) != 0U ? VS_CD_INFO_PORT_ALIAS : VS_CD_INFO_PORT_BASE;
        const uint32_t expected =
            ((uint32_t)toc[index * 2U] << 8U) | (uint32_t)toc[index * 2U + 1U];
        if (!cd_read_word(instance, address, &value) || value != expected)
            return 0;
        if (index == 0U && value != UINT32_C(0x4100)) return 0;
    }
    if (!cd_command_response(instance, UINT32_C(0x0200), 0U, 0U, 0U,
                             VS_CD_HIRQ_CMOK | VS_CD_HIRQ_DRDY,
                             UINT32_C(0x0100), UINT32_C(0x00cc),
                             UINT32_C(0x0000), UINT32_C(0x0000)))
        return 0;
    if (!cd_read_word(instance, VS_CD_INFO_PORT_BASE, &value) ||
        value != UINT32_C(0x4100))
        return 0;
    return cd_read_refused(instance, VS_CD_INFO_PORT_BASE + 1U, 2U,
                           VS_GUEST_FAULT_DATA_RANGE) &&
           cd_read_refused(instance, VS_CD_INFO_PORT_BASE, 1U,
                           VS_GUEST_FAULT_DATA_RANGE) &&
           cd_read_refused(instance, VS_CD_INFO_PORT_BASE, 4U,
                           VS_GUEST_FAULT_DATA_RANGE) &&
           cd_read_word(instance, VS_CD_INFO_PORT_BASE, &value) &&
           value == (((uint32_t)toc[2] << 8U) | (uint32_t)toc[3]);
}

/* 0xE0 and 0xE1 fabricate the original-Saturn result without any source call. */
static int cd_auth_no_ring(vs_instance *instance, const cd_fake_context *fake)
{
    const unsigned before = fake->calls;

    if (vs_retail_reset(instance) != VS_OK) return 0;
    return cd_command_response(instance, UINT32_C(0xe000), 0U, 0U, 0U,
                               VS_CD_HIRQ_CMOK | VS_CD_HIRQ_CSCT | VS_CD_HIRQ_EFLS,
                               UINT32_C(0x0100), UINT32_C(0x4101),
                               UINT32_C(0x0100), UINT32_C(0x0096)) &&
           cd_command_response(instance, UINT32_C(0xe100), 0U, 0U, 0U,
                               VS_CD_HIRQ_CMOK, UINT32_C(0x0100),
                               UINT32_C(0x0004), UINT32_C(0x0000),
                               UINT32_C(0x0000)) &&
           fake->calls == before;
}

/* The boot measurement reads the 32-bit big-endian first-read address at IP
 * offset 0xF0, not a truncated 16-bit word. */
static int cd_boot_entry_pc(vs_instance *instance)
{
    probe_record record = {0};

    if (vs_retail_reset(instance) != VS_OK) return 0;
    /* "SEGA SEGASATURN " at 0x06002000 and a non-zero first-read address at
     * 0x060020F0, both big-endian. */
    if (!vs_core_write(instance, UINT32_C(0x06002000), 4U, UINT32_C(0x53454741)) ||
        !vs_core_write(instance, UINT32_C(0x06002004), 4U, UINT32_C(0x20534547)) ||
        !vs_core_write(instance, UINT32_C(0x06002008), 4U, UINT32_C(0x41534154)) ||
        !vs_core_write(instance, UINT32_C(0x0600200c), 4U, UINT32_C(0x55524e20)) ||
        !vs_core_write(instance, UINT32_C(0x060020f0), 4U, UINT32_C(0x06004000)))
        return 0;
    measure_cd_boot(instance, UINT32_C(0x106), &record);
    return record.cd_boot_fad == UINT32_C(150) &&
           record.cd_boot_valid == 1 &&
           record.cd_boot_load_pc == UINT32_C(0x06002000) &&
           record.cd_boot_entry_pc == UINT32_C(0x06004000);
}

/* ---- CD discovery cases ---- */

/* With discovery on, an unmodelled control offset is stubbed (read 0, write
 * ignored) and both accesses are appended to the cd list. */
static int cd_discovery_unmodelled_stubbed(vs_instance *instance)
{
    vs_retail_discovery_entry entries[VS_RETAIL_DISCOVERY_MAX];
    size_t count = 0U;
    uint32_t value = PROBE_SCU_SENTINEL;

    if (vs_retail_reset(instance) != VS_OK) return 0;
    vs_retail_discovery_enable(instance);
    return vs_core_read(instance, VS_CD_REG_BASE + UINT32_C(0x10), 2U, &value) &&
           value == UINT32_C(0) &&
           vs_core_write(instance, VS_CD_REG_BASE + UINT32_C(0x14), 2U,
                         UINT32_C(0x1234)) &&
           vs_retail_discovery_get_cd(instance, entries, VS_RETAIL_DISCOVERY_MAX,
                                      &count) &&
           count == 2U &&
           entries[0].address == VS_CD_REG_BASE + UINT32_C(0x10) &&
           entries[0].width == 2U && entries[0].write == 0U &&
           entries[1].address == VS_CD_REG_BASE + UINT32_C(0x14) &&
           entries[1].width == 2U && entries[1].write == 1U;
}

/* A modelled wrong-width read and a modelled read-only write stay typed
 * refusals under discovery and are still recorded. */
static int cd_discovery_modelled_refusal(vs_instance *instance)
{
    vs_retail_discovery_entry entries[VS_RETAIL_DISCOVERY_MAX];
    size_t count = 0U;

    if (vs_retail_reset(instance) != VS_OK) return 0;
    vs_retail_discovery_enable(instance);
    return cd_read_refused(instance, VS_CD_REG_BASE + VS_CD_HIRQ, 4U,
                           VS_GUEST_FAULT_DATA_RANGE) &&
           cd_write_refused(instance, VS_CD_DATA_PORT_BASE, 4U, UINT32_C(0),
                            VS_GUEST_FAULT_DATA_RANGE) &&
           vs_retail_discovery_get_cd(instance, entries, VS_RETAIL_DISCOVERY_MAX,
                                      &count) &&
           count == 2U &&
           entries[0].address == VS_CD_REG_BASE + VS_CD_HIRQ &&
           entries[0].width == 4U && entries[0].write == 0U &&
           entries[1].address == VS_CD_DATA_PORT_BASE &&
           entries[1].width == 4U && entries[1].write == 1U;
}

/* A CR4-triggered command appends exactly one cd_commands entry carrying the
 * command byte, CR1-CR4, status and refusal. */
static int cd_discovery_command_logged(vs_instance *instance)
{
    vs_retail_cd_command_entry entries[VS_RETAIL_DISCOVERY_MAX];
    size_t count = 0U;

    if (vs_retail_reset(instance) != VS_OK) return 0;
    vs_retail_discovery_enable(instance);
    if (!cd_issue(instance, UINT32_C(0x0100), UINT32_C(0), UINT32_C(0),
                  UINT32_C(0)))
        return 0;
    return vs_retail_discovery_get_cd_commands(
               instance, entries, VS_RETAIL_DISCOVERY_MAX, &count) &&
           count == 1U &&
           entries[0].command == UINT8_C(0x01) &&
           entries[0].cr[0] == UINT16_C(0x0100) &&
           entries[0].cr[1] == UINT16_C(0x0000) &&
           entries[0].cr[2] == UINT16_C(0x0000) &&
           entries[0].cr[3] == UINT16_C(0x0000) &&
           entries[0].status == (uint16_t)VS_CD_STATUS_PAUSE &&
           entries[0].refusal == (uint8_t)VS_CD_REFUSAL_NONE;
}

/* A CR4 trigger refused as busy is logged under its own command byte, the CR1
 * high byte. */
static int cd_discovery_busy_logged(vs_instance *instance)
{
    vs_retail_cd_command_entry entries[VS_RETAIL_DISCOVERY_MAX];
    size_t count = 0U;

    if (vs_retail_reset(instance) != VS_OK) return 0;
    vs_retail_discovery_enable(instance);
    return cd_issue(instance, UINT32_C(0x0100), UINT32_C(0), UINT32_C(0),
                    UINT32_C(0)) &&
           cd_write_word(instance, VS_CD_REG_BASE + VS_CD_CR1, UINT32_C(0x0200)) &&
           cd_write_refused(instance, VS_CD_REG_BASE + VS_CD_CR4, 2U, UINT32_C(0),
                            VS_GUEST_FAULT_DATA_RANGE) &&
           vs_retail_discovery_get_cd_commands(
               instance, entries, VS_RETAIL_DISCOVERY_MAX, &count) &&
           count == 2U && entries[1].command == UINT8_C(0x02) &&
           entries[1].cr[0] == UINT16_C(0x0200) &&
           entries[1].refusal == (uint8_t)VS_CD_REFUSAL_BUSY;
}

/* Both refusals at the CR4 write, busy and tick limit, name the command in the
 * CR1 high byte. */
static int cd_model_refused_trigger_named(void)
{
    vs_cd model = {0};
    uint32_t fault = 0U;

    vs_cd_reset(&model);
    if (!cd_model_issue(&model, UINT32_C(0x0100), 0U, 0U, 0U) ||
        vs_cd_write(&model, VS_CD_REG_BASE + VS_CD_CR1, 2U, UINT32_C(0x0200), 0U,
                    &fault) != VS_GUEST_FAULT_NONE ||
        vs_cd_write(&model, VS_CD_REG_BASE + VS_CD_CR4, 2U, 0U, 0U, &fault) !=
            VS_GUEST_FAULT_DATA_RANGE ||
        model.last_command != UINT8_C(0x02) ||
        model.last_refusal != (uint8_t)VS_CD_REFUSAL_BUSY)
        return 0;
    vs_cd_reset(&model);
    return vs_cd_write(&model, VS_CD_REG_BASE + VS_CD_CR1, 2U, UINT32_C(0x0200), 0U,
                       &fault) == VS_GUEST_FAULT_NONE &&
           vs_cd_write(&model, VS_CD_REG_BASE + VS_CD_CR4, 2U, 0U, UINT64_MAX,
                       &fault) == VS_GUEST_FAULT_DATA_RANGE &&
           model.last_command == UINT8_C(0x02) &&
           model.last_refusal == (uint8_t)VS_CD_REFUSAL_UNMODELLED;
}

/* A command whose completion is a refusal is rewritten in the log with the
 * refusal code and raises the typed data-range fault at the CR4 register, so
 * discovery cannot show it as accepted. */
static int cd_discovery_completion_refusal(void)
{
    /* A fresh instance: an earlier case installs a TOC, and the installed TOC
     * and source survive a reset, so this needs a source-less machine. */
    vs_instance *instance = probe_authored_instance();
    vs_retail_cd_command_entry entries[VS_RETAIL_DISCOVERY_MAX];
    vs_advance_result result;
    size_t count = 0U;
    int ok;

    if (instance == NULL) return 0;
    if (vs_retail_reset(instance) != VS_OK) {
        (void)vs_instance_destroy(&instance);
        return 0;
    }
    vs_retail_discovery_enable(instance);
    /* 0x02 Get TOC with no installed TOC: accepted at issue, NO_SOURCE at
     * completion. */
    if (!cd_issue(instance, UINT32_C(0x0200), UINT32_C(0), UINT32_C(0),
                  UINT32_C(0))) {
        (void)vs_instance_destroy(&instance);
        return 0;
    }
    ok = vs_instance_advance(instance, 2U, &result) == VS_OK &&
         result.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT &&
         result.fault_kind == VS_GUEST_FAULT_DATA_RANGE &&
         result.fault_address == VS_CD_REG_BASE + VS_CD_CR4 &&
         vs_retail_discovery_get_cd_commands(
             instance, entries, VS_RETAIL_DISCOVERY_MAX, &count) &&
         count == 1U && entries[0].command == UINT8_C(0x0002) &&
         entries[0].refusal == (uint8_t)VS_CD_REFUSAL_NO_SOURCE &&
         entries[0].status == (uint16_t)VS_CD_STATUS_PAUSE;
    (void)vs_instance_destroy(&instance);
    return ok;
}

/* A local vs_onchip CD access list filled to 256 distinct tuples answers 1 for
 * an existing tuple and 0 for the 257th distinct one. */
static int cd_discovery_access_cap(void)
{
    vs_onchip model;
    uint32_t index;
    int filled = 1;

    vs_onchip_reset(&model);
    vs_onchip_discovery_enable(&model);
    for (index = 0U; index < VS_ONCHIP_DISCOVERY_MAX; ++index) {
        if (!vs_onchip_discovery_record_cd(&model, VS_CD_REG_BASE + index, 2U, 0,
                                           UINT32_C(0x100), UINT64_C(1)))
            filled = 0;
    }
    return filled && model.cd_discovery_count == VS_ONCHIP_DISCOVERY_MAX &&
           vs_onchip_discovery_record_cd(&model, VS_CD_REG_BASE, 2U, 0,
                                         UINT32_C(0x100), UINT64_C(2)) == 1 &&
           vs_onchip_discovery_record_cd(&model,
                                         VS_CD_REG_BASE + UINT32_C(0x1000), 2U, 0,
                                         UINT32_C(0x100), UINT64_C(3)) == 0;
}

/* The command log dedups a known tuple and refuses a new tuple on a full log
 * before the CR4 write latches, triggers or changes any register. */
static int cd_discovery_command_cap_no_latch(vs_instance *instance)
{
    vs_retail_cd_command_entry entries[VS_RETAIL_DISCOVERY_MAX];
    size_t count = 0U;
    uint32_t cr1_before = 0U, cr2_before = 0U, cr3_before = 0U;
    uint32_t cr4_before = 0U, hirq_before = 0U, value = 0U;
    uint32_t index;

    if (vs_retail_reset(instance) != VS_OK) return 0;
    vs_retail_discovery_enable(instance);

    /* Fill 256 distinct tuples with a known command (0x00 Get CD Status, the
     * CR1 high byte) and a distinct CR1 low byte, its parameter. An unknown
     * opcode would now raise a typed completion fault and stop the run, so it
     * cannot fill the log. */
    for (index = 0U; index < VS_ONCHIP_DISCOVERY_MAX; ++index) {
        if (!cd_issue(instance, index, UINT32_C(0), UINT32_C(0),
                      UINT32_C(0)) ||
            !cd_advance(instance, 2U))
            return 0;
    }
    if (!vs_retail_discovery_get_cd_commands(
            instance, entries, VS_RETAIL_DISCOVERY_MAX, &count) ||
        count != VS_ONCHIP_DISCOVERY_MAX)
        return 0;

    /* Re-issuing a known tuple is accepted but deduplicated. Its CR1 bytes
     * differ, so the full-log check finds it only with the command byte taken
     * from the CR1 high byte. */
    if (!cd_issue(instance, UINT32_C(1), UINT32_C(0), UINT32_C(0), UINT32_C(0)) ||
        !cd_advance(instance, 2U) ||
        !vs_retail_discovery_get_cd_commands(
            instance, entries, VS_RETAIL_DISCOVERY_MAX, &count) ||
        count != VS_ONCHIP_DISCOVERY_MAX)
        return 0;

    /* A new tuple on the full log is refused before the CR4 write latches. */
    if (!cd_write_word(instance, VS_CD_REG_BASE + VS_CD_CR1, UINT32_C(0)) ||
        !cd_write_word(instance, VS_CD_REG_BASE + VS_CD_CR2, UINT32_C(1)) ||
        !cd_write_word(instance, VS_CD_REG_BASE + VS_CD_CR3, UINT32_C(0)) ||
        !cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR1, &cr1_before) ||
        !cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR2, &cr2_before) ||
        !cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR3, &cr3_before) ||
        !cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR4, &cr4_before) ||
        !cd_read_word(instance, VS_CD_REG_BASE + VS_CD_HIRQ, &hirq_before))
        return 0;
    if (!cd_write_refused(instance, VS_CD_REG_BASE + VS_CD_CR4, 2U, UINT32_C(0),
                          VS_GUEST_FAULT_DATA_RANGE))
        return 0;
    if (!cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR1, &value) ||
        value != cr1_before ||
        !cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR2, &value) ||
        value != cr2_before ||
        !cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR3, &value) ||
        value != cr3_before ||
        !cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR4, &value) ||
        value != cr4_before ||
        !cd_read_word(instance, VS_CD_REG_BASE + VS_CD_HIRQ, &value) ||
        value != hirq_before)
        return 0;
    /* No pending completion: one tick changes no response register. */
    return cd_advance(instance, 1U) &&
           cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR4, &value) &&
           value == cr4_before &&
           cd_read_word(instance, VS_CD_REG_BASE + VS_CD_HIRQ, &value) &&
           value == hirq_before;
}

/* Proves the retail CD tracer end-to-end through the guest read/write path:
 * the documented reset registers, the CR4-triggered next-tick completion, the
 * HIRQ write mask, typed wrong-width refusals, the busy gate, and the SCU
 * external input 16 raise on an unmasked HIRQ bit (including a completion that
 * landed while the source was masked at the SCU). */
int cd_self_test(void)
{
    const char *checks[PROBE_CD_CHECKS];
    size_t check_count = 0U;
    vs_instance *instance = probe_authored_instance();
    vs_cpu_state state = {0};
    cd_fake_context fake = {0};
    uint32_t value = 0U;
    int passed = 1;
    size_t index;
    int ok;

    if (instance == NULL) {
        (void)fprintf(stderr, "virtuasaturn-probe: could not create the authored retail instance\n");
        return 1;
    }

    /* Reset register values; CR1-CR4 read back "CDBLOCK". */
    ok = vs_retail_reset(instance) == VS_OK &&
         cd_read_word(instance, VS_CD_REG_BASE + VS_CD_HIRQ, &value) &&
         value == UINT32_C(0x0bc1) &&
         cd_read_word(instance, VS_CD_REG_BASE + VS_CD_HIRQMASK, &value) &&
         value == UINT32_C(0x0000) &&
         cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR1, &value) &&
         value == UINT32_C(0x0043) &&
         cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR2, &value) &&
         value == UINT32_C(0x4442) &&
         cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR3, &value) &&
         value == UINT32_C(0x4c4f) &&
         cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR4, &value) &&
         value == UINT32_C(0x434b);
    if (ok)
        checks[check_count++] = "cd_register_reset";
    else
        passed = 0;

    /* A 16-bit HIRQ write stores hirq & value, so writing 0 clears a bit. */
    ok = cd_write_word(instance, VS_CD_REG_BASE + VS_CD_HIRQ, UINT32_C(0x0001)) &&
         cd_read_word(instance, VS_CD_REG_BASE + VS_CD_HIRQ, &value) &&
         value == UINT32_C(0x0001) &&
         cd_write_word(instance, VS_CD_REG_BASE + VS_CD_HIRQ, UINT32_C(0x0000)) &&
         cd_read_word(instance, VS_CD_REG_BASE + VS_CD_HIRQ, &value) &&
         value == UINT32_C(0x0000);
    if (ok)
        checks[check_count++] = "cd_hirq_write";
    else
        passed = 0;

    /* A byte or longword access to HIRQ or CR1-CR4 is a typed refusal that
     * leaves state and destination unchanged. */
    (void)vs_retail_reset(instance);
    ok = cd_read_refused(instance, VS_CD_REG_BASE + VS_CD_HIRQ, 1U,
                         VS_GUEST_FAULT_DATA_RANGE) &&
         cd_read_refused(instance, VS_CD_REG_BASE + VS_CD_HIRQ, 4U,
                         VS_GUEST_FAULT_DATA_RANGE) &&
         cd_write_refused(instance, VS_CD_REG_BASE + VS_CD_HIRQ, 1U, UINT32_C(0),
                          VS_GUEST_FAULT_DATA_RANGE) &&
         cd_write_refused(instance, VS_CD_REG_BASE + VS_CD_HIRQ, 4U, UINT32_C(0),
                          VS_GUEST_FAULT_DATA_RANGE) &&
         cd_read_refused(instance, VS_CD_REG_BASE + VS_CD_CR1, 1U,
                         VS_GUEST_FAULT_DATA_RANGE) &&
         cd_read_refused(instance, VS_CD_REG_BASE + VS_CD_CR1, 4U,
                         VS_GUEST_FAULT_DATA_RANGE) &&
         cd_write_refused(instance, VS_CD_REG_BASE + VS_CD_CR1, 1U, UINT32_C(0),
                          VS_GUEST_FAULT_DATA_RANGE) &&
         cd_write_refused(instance, VS_CD_REG_BASE + VS_CD_CR1, 4U, UINT32_C(0),
                          VS_GUEST_FAULT_DATA_RANGE) &&
         cd_read_word(instance, VS_CD_REG_BASE + VS_CD_HIRQ, &value) &&
         value == UINT32_C(0x0bc1) &&
         cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR1, &value) &&
         value == UINT32_C(0x0043);
    if (ok)
        checks[check_count++] = "cd_wrong_width_refused";
    else
        passed = 0;

    /* Only CR4 triggers: CR1-CR3 latch and do not complete a command. */
    (void)vs_retail_reset(instance);
    ok = cd_write_word(instance, VS_CD_REG_BASE + VS_CD_CR1, UINT32_C(0x0100)) &&
         cd_write_word(instance, VS_CD_REG_BASE + VS_CD_CR2, UINT32_C(0x0000)) &&
         cd_write_word(instance, VS_CD_REG_BASE + VS_CD_CR3, UINT32_C(0x0000)) &&
         cd_advance(instance, 2U) &&
         cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR2, &value) &&
         value == UINT32_C(0x0000) &&
         cd_read_word(instance, VS_CD_REG_BASE + VS_CD_HIRQ, &value) &&
         (value & VS_CD_HIRQ_CMOK) != 0U;
    if (ok)
        checks[check_count++] = "cd_cr4_trigger";
    else
        passed = 0;

    /* 0x01 completes at the top of the next tick: CR2 = 0x0201, CR4 = 0x0400,
     * HIRQ CMOK set. The issue tick alone does not complete it. */
    (void)vs_retail_reset(instance);
    ok = cd_issue(instance, UINT32_C(0x0100), UINT32_C(0), UINT32_C(0),
                  UINT32_C(0)) &&
         cd_advance(instance, 1U) &&
         cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR2, &value) &&
         value == UINT32_C(0x0000) &&
         cd_advance(instance, 1U) &&
         cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR1, &value) &&
         value == UINT32_C(0x0100) &&
         cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR2, &value) &&
         value == UINT32_C(0x0201) &&
         cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR3, &value) &&
         value == UINT32_C(0x0000) &&
         cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR4, &value) &&
         value == UINT32_C(0x0400) &&
         cd_read_word(instance, VS_CD_REG_BASE + VS_CD_HIRQ, &value) &&
         (value & VS_CD_HIRQ_CMOK) != 0U;
    if (ok)
        checks[check_count++] = "cd_command_0x01";
    else
        passed = 0;

    /* The command code is the CR1 high byte: 0x0001 is Get CD Status with a
     * parameter of 1, not Get Hardware Info. */
    ok = cd_command_response(instance, UINT32_C(0x0001), 0U, 0U, 0U,
                             VS_CD_HIRQ_CMOK, UINT32_C(0x0100), UINT32_C(0x4101),
                             UINT32_C(0x0100), UINT32_C(0x0096));
    if (ok)
        checks[check_count++] = "cd_command_byte_high";
    else
        passed = 0;

    /* The parameter is the CR1 low byte: 0x1081 is Play in FAD mode (bit 23 of
     * the position) with a start FAD of 0x10000, which the report returns in
     * CR3 and CR4 without the mode bit. */
    ok = cd_command_response(instance, UINT32_C(0x1081), UINT32_C(0x0000), 0U, 0U,
                             VS_CD_HIRQ_CMOK, UINT32_C(0x0300), UINT32_C(0x4101),
                             UINT32_C(0x0101), UINT32_C(0x0000));
    if (ok)
        checks[check_count++] = "cd_parameter_byte_low";
    else
        passed = 0;

    /* ---- The ordered 15-command subset ---- */
    ok = cd_command_response(instance, UINT32_C(0x0000), 0U, 0U, 0U,
                             VS_CD_HIRQ_CMOK, UINT32_C(0x0100), UINT32_C(0x4101),
                             UINT32_C(0x0100), UINT32_C(0x0096));
    if (ok)
        checks[check_count++] = "cd_command_0x00";
    else
        passed = 0;

    /* 0x02 Get TOC: no TOC source in this plan, so a NO_SOURCE refusal. */
    ok = cd_command_refused(instance, UINT32_C(0x0200), 0U, 0U, 0U) &&
         cd_model_refusal(UINT32_C(0x0200), 0U, 0U, 0U, VS_CD_REFUSAL_NO_SOURCE);
    if (ok)
        checks[check_count++] = "cd_command_0x02";
    else
        passed = 0;

    /* 0x03 Get Session Info: session 1 (CR1 low byte) returns LBA 150. */
    ok = cd_command_response(instance, UINT32_C(0x0301), 0U, 0U, 0U,
                             VS_CD_HIRQ_CMOK, UINT32_C(0x0100), UINT32_C(0x0000),
                             UINT32_C(0x0100), UINT32_C(0x0096));
    if (ok)
        checks[check_count++] = "cd_command_0x03";
    else
        passed = 0;

    ok = cd_command_response(instance, UINT32_C(0x0400), 0U, 0U, 0U,
                             VS_CD_HIRQ_CMOK | VS_CD_HIRQ_ESEL | VS_CD_HIRQ_EFLS |
                                 VS_CD_HIRQ_ECPY | VS_CD_HIRQ_EHST,
                             UINT32_C(0x0100), UINT32_C(0x4101),
                             UINT32_C(0x0100), UINT32_C(0x0096));
    if (ok)
        checks[check_count++] = "cd_command_0x04";
    else
        passed = 0;

    ok = cd_command_response(instance, UINT32_C(0x0600), 0U, 0U, 0U,
                             VS_CD_HIRQ_CMOK | VS_CD_HIRQ_EHST,
                             UINT32_C(0x0100), UINT32_C(0x0000),
                             UINT32_C(0x0000), UINT32_C(0x0000));
    if (ok)
        checks[check_count++] = "cd_command_0x06";
    else
        passed = 0;

    if (cd_end_transfer_clears())
        checks[check_count++] = "cd_end_transfer_clears";
    else
        passed = 0;

    /* 0x10 Play in FAD mode: the start FAD is the low 23 bits of the CR1 low
     * byte and CR2 (0x1234, not the reset FAD), status moves to PLAY, so
     * CR1 = 0x0300. */
    ok = cd_command_response(instance, UINT32_C(0x1080), UINT32_C(0x1234), 0U, 0U,
                             VS_CD_HIRQ_CMOK, UINT32_C(0x0300), UINT32_C(0x4101),
                             UINT32_C(0x0100), UINT32_C(0x1234));
    if (ok)
        checks[check_count++] = "cd_command_0x10";
    else
        passed = 0;

    /* Only the exact 0xFFFFFF keeps the position: a start that shares one half
     * with it is an ordinary FAD. */
    ok = cd_command_response(instance, UINT32_C(0x10ff), UINT32_C(0xfffe), 0U, 0U,
                             VS_CD_HIRQ_CMOK, UINT32_C(0x0300), UINT32_C(0x4101),
                             UINT32_C(0x017f), UINT32_C(0xfffe)) &&
         cd_command_response(instance, UINT32_C(0x1080), UINT32_C(0xffff), 0U, 0U,
                             VS_CD_HIRQ_CMOK, UINT32_C(0x0300), UINT32_C(0x4101),
                             UINT32_C(0x0100), UINT32_C(0xffff));
    if (ok)
        checks[check_count++] = "cd_play_fad_bounds";
    else
        passed = 0;

    /* A start with bit 23 clear is a track/index position, not a FAD: refused. */
    ok = cd_command_refused(instance, UINT32_C(0x1000), UINT32_C(0x0100), 0U, 0U) &&
         cd_model_refusal(UINT32_C(0x1000), UINT32_C(0x0100), 0U, 0U,
                          VS_CD_REFUSAL_UNMODELLED) &&
         cd_model_refusal(UINT32_C(0x107f), UINT32_C(0xffff), 0U, 0U,
                          VS_CD_REFUSAL_UNMODELLED);
    if (ok)
        checks[check_count++] = "cd_play_track_refused";
    else
        passed = 0;

    /* 0xFFFFFF keeps the current position, which is not modelled: refused. */
    ok = cd_command_refused(instance, UINT32_C(0x10ff), UINT32_C(0xffff), 0U, 0U) &&
         cd_model_refusal(UINT32_C(0x10ff), UINT32_C(0xffff), 0U, 0U,
                          VS_CD_REFUSAL_UNMODELLED);
    if (ok)
        checks[check_count++] = "cd_play_keep_refused";
    else
        passed = 0;

    ok = cd_command_response(instance, UINT32_C(0x3000), 0U, 0U, 0U,
                             VS_CD_HIRQ_CMOK | VS_CD_HIRQ_ESEL,
                             UINT32_C(0x0100), UINT32_C(0x4101),
                             UINT32_C(0x0100), UINT32_C(0x0096));
    if (ok)
        checks[check_count++] = "cd_command_0x30";
    else
        passed = 0;

    ok = cd_command_response(instance, UINT32_C(0x4800), 0U, 0U, 0U,
                             VS_CD_HIRQ_CMOK | VS_CD_HIRQ_ESEL,
                             UINT32_C(0x0100), UINT32_C(0x4101),
                             UINT32_C(0x0100), UINT32_C(0x0096));
    if (ok)
        checks[check_count++] = "cd_command_0x48";
    else
        passed = 0;

    ok = cd_command_response(instance, UINT32_C(0x5100), 0U, 0U, 0U,
                             VS_CD_HIRQ_CMOK, UINT32_C(0x0100), UINT32_C(0x0000),
                             UINT32_C(0x0000), UINT32_C(0x0000));
    if (ok)
        checks[check_count++] = "cd_command_0x51";
    else
        passed = 0;

    /* 0x63 Get/Delete Sector: no sector source in this plan, so NO_SOURCE. */
    ok = cd_command_refused(instance, UINT32_C(0x6300), 0U, 0U, 0U) &&
         cd_model_refusal(UINT32_C(0x6300), 0U, 0U, 0U, VS_CD_REFUSAL_NO_SOURCE);
    if (ok)
        checks[check_count++] = "cd_command_0x63";
    else
        passed = 0;

    ok = cd_command_response(instance, UINT32_C(0x6700), 0U, 0U, 0U,
                             VS_CD_HIRQ_CMOK, UINT32_C(0x0100), UINT32_C(0x0000),
                             UINT32_C(0x0000), UINT32_C(0x0000));
    if (ok)
        checks[check_count++] = "cd_command_0x67";
    else
        passed = 0;

    ok = cd_command_response(instance, UINT32_C(0x7500), 0U, 0U, 0U,
                             VS_CD_HIRQ_CMOK | VS_CD_HIRQ_EFLS,
                             UINT32_C(0x0100), UINT32_C(0x4101),
                             UINT32_C(0x0100), UINT32_C(0x0096));
    if (ok)
        checks[check_count++] = "cd_command_0x75";
    else
        passed = 0;

    ok = cd_command_response(instance, UINT32_C(0xe000), 0U, 0U, 0U,
                             VS_CD_HIRQ_CMOK | VS_CD_HIRQ_CSCT | VS_CD_HIRQ_EFLS,
                             UINT32_C(0x0100), UINT32_C(0x4101),
                             UINT32_C(0x0100), UINT32_C(0x0096));
    if (ok)
        checks[check_count++] = "cd_command_0xe0";
    else
        passed = 0;

    ok = cd_command_response(instance, UINT32_C(0xe100), 0U, 0U, 0U,
                             VS_CD_HIRQ_CMOK, UINT32_C(0x0100), UINT32_C(0x0004),
                             UINT32_C(0x0000), UINT32_C(0x0000));
    if (ok)
        checks[check_count++] = "cd_command_0xe1";
    else
        passed = 0;

    /* 0xE0 then 0xE1 fabricate the original-Saturn result (satauth = 4,
     * CR2 = 4) without any sector source. */
    if (cd_model_auth_sequence())
        checks[check_count++] = "cd_auth_sequence";
    else
        passed = 0;

    /* An unknown opcode leaves CR1-CR4 unchanged and restores CMOK. */
    ok = cd_command_refused(instance, UINT32_C(0x9900), UINT32_C(0x1234),
                            UINT32_C(0x5678), UINT32_C(0x9abc)) &&
         cd_model_refusal(UINT32_C(0x9900), UINT32_C(0x1234), UINT32_C(0x5678),
                          UINT32_C(0x9abc), VS_CD_REFUSAL_UNKNOWN_COMMAND);
    if (ok)
        checks[check_count++] = "cd_command_unknown";
    else
        passed = 0;

    /* A CR2 low = 1 MPEG request to E0/E1 is a typed refusal. */
    ok = cd_command_refused(instance, UINT32_C(0xe000), UINT32_C(0x0001), 0U, 0U) &&
         cd_command_refused(instance, UINT32_C(0xe100), UINT32_C(0x0001), 0U, 0U) &&
         cd_model_refusal(UINT32_C(0xe000), UINT32_C(0x0001), 0U, 0U,
                          VS_CD_REFUSAL_UNMODELLED);
    if (ok)
        checks[check_count++] = "cd_command_mpeg_refused";
    else
        passed = 0;

    /* A byte or longword access to every control register is a typed refusal
     * that leaves state unchanged. */
    {
        static const uint32_t registers[] = {
            VS_CD_HIRQ, VS_CD_HIRQMASK, VS_CD_CR1, VS_CD_CR2, VS_CD_CR3, VS_CD_CR4
        };
        int widths_ok = vs_retail_reset(instance) == VS_OK;

        for (index = 0U;
             widths_ok && index < sizeof registers / sizeof registers[0]; ++index) {
            widths_ok =
                cd_read_refused(instance, VS_CD_REG_BASE + registers[index], 1U,
                                VS_GUEST_FAULT_DATA_RANGE) &&
                cd_read_refused(instance, VS_CD_REG_BASE + registers[index], 4U,
                                VS_GUEST_FAULT_DATA_RANGE) &&
                cd_write_refused(instance, VS_CD_REG_BASE + registers[index], 1U,
                                 UINT32_C(0), VS_GUEST_FAULT_DATA_RANGE) &&
                cd_write_refused(instance, VS_CD_REG_BASE + registers[index], 4U,
                                 UINT32_C(0), VS_GUEST_FAULT_DATA_RANGE);
        }
        widths_ok = widths_ok &&
            cd_read_word(instance, VS_CD_REG_BASE + VS_CD_HIRQ, &value) &&
            value == UINT32_C(0x0bc1) &&
            cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR1, &value) &&
            value == UINT32_C(0x0043);
        if (widths_ok)
            checks[check_count++] = "cd_wrong_width_all_registers";
        else
            passed = 0;
    }

    /* A command issued while another is in flight is a typed busy refusal that
     * changes no response register; the accepted command still completes. */
    (void)vs_retail_reset(instance);
    ok = cd_write_word(instance, VS_CD_REG_BASE + VS_CD_HIRQ, UINT32_C(0x0001)) &&
         cd_issue(instance, UINT32_C(0x0100), UINT32_C(0), UINT32_C(0),
                  UINT32_C(0)) &&
         cd_write_refused(instance, VS_CD_REG_BASE + VS_CD_CR4, 2U, UINT32_C(0),
                          VS_GUEST_FAULT_DATA_RANGE) &&
         cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR2, &value) &&
         value == UINT32_C(0x0000) &&
         cd_advance(instance, 2U) &&
         cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR2, &value) &&
         value == UINT32_C(0x0201);
    if (ok)
        checks[check_count++] = "cd_busy_refused";
    else
        passed = 0;

    if (cd_model_refused_trigger_named())
        checks[check_count++] = "cd_refused_trigger_named";
    else
        passed = 0;

    /* CMOK is the guest acknowledge bit, not the busy gate: completing a
     * command, writing HIRQ 0 to clear CMOK, then issuing a second command must
     * still complete. A CMOK-keyed gate would wedge the engine after the first
     * acknowledgement. */
    (void)vs_retail_reset(instance);
    ok = cd_issue(instance, UINT32_C(0x0100), UINT32_C(0), UINT32_C(0),
                  UINT32_C(0)) &&
         cd_advance(instance, 2U) &&
         cd_read_word(instance, VS_CD_REG_BASE + VS_CD_HIRQ, &value) &&
         (value & VS_CD_HIRQ_CMOK) != 0U &&
         cd_write_word(instance, VS_CD_REG_BASE + VS_CD_HIRQ, UINT32_C(0x0000)) &&
         cd_read_word(instance, VS_CD_REG_BASE + VS_CD_HIRQ, &value) &&
         (value & VS_CD_HIRQ_CMOK) == 0U &&
         cd_issue(instance, UINT32_C(0x0100), UINT32_C(0), UINT32_C(0),
                  UINT32_C(0)) &&
         cd_advance(instance, 2U) &&
         cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR2, &value) &&
         value == UINT32_C(0x0201) &&
         cd_read_word(instance, VS_CD_REG_BASE + VS_CD_HIRQ, &value) &&
         (value & VS_CD_HIRQ_CMOK) != 0U;
    if (ok)
        checks[check_count++] = "cd_cmok_clear_reissue";
    else
        passed = 0;

    /* An unmasked HIRQ bit raises SCU external input 16 (vector 0x50, level 7)
     * and enters the handler on the completion tick with 0x104 stacked. */
    ok = cd_load_interrupt_image(instance) && cd_advance(instance, 1U) &&
         cd_write_word(instance, VS_CD_REG_BASE + VS_CD_HIRQ, UINT32_C(0x0001)) &&
         vs_core_write(instance, VS_SCU_REG_BASE + VS_SCU_IMS, 4U,
                       UINT32_C(0x00003f7f)) &&
         cd_write_word(instance, VS_CD_REG_BASE + VS_CD_HIRQMASK, UINT32_C(0x0000)) &&
         cd_issue(instance, UINT32_C(0x0100), UINT32_C(0), UINT32_C(0),
                  UINT32_C(0)) &&
         cd_write_word(instance, VS_CD_REG_BASE + VS_CD_HIRQMASK, UINT32_C(0x0001)) &&
         cd_advance(instance, 2U) &&
         vs_retail_cpu_state_get(instance, &state) == VS_OK &&
         state.pc == UINT32_C(0x200) &&
         (state.sr & UINT32_C(0xf0)) == UINT32_C(0x70) &&
         vs_core_read(instance, UINT32_C(0x06001ff8), 4U, &value) &&
         value == UINT32_C(0x104);
    if (ok)
        checks[check_count++] = "cd_interrupt_input16";
    else
        passed = 0;

    /* A completion that landed while IMS bit 15 masked the source stays
     * pending and is delivered on the first tick after the guest unmasks it. */
    ok = cd_load_interrupt_image(instance) &&
         cd_write_word(instance, VS_CD_REG_BASE + VS_CD_HIRQ, UINT32_C(0x0001)) &&
         cd_write_word(instance, VS_CD_REG_BASE + VS_CD_HIRQMASK, UINT32_C(0x0000)) &&
         vs_core_write(instance, VS_SCU_REG_BASE + VS_SCU_IMS, 4U,
                       UINT32_C(0x0000bfff)) &&
         cd_advance(instance, 2U) &&
         cd_issue(instance, UINT32_C(0x0100), UINT32_C(0), UINT32_C(0),
                  UINT32_C(0)) &&
         cd_write_word(instance, VS_CD_REG_BASE + VS_CD_HIRQMASK, UINT32_C(0x0001)) &&
         cd_advance(instance, 2U) &&
         vs_core_read(instance, VS_SCU_REG_BASE + VS_SCU_IST, 4U, &value) &&
         (value & (UINT32_C(1) << 16U)) != 0U &&
         vs_retail_cpu_state_get(instance, &state) == VS_OK &&
         state.pc == UINT32_C(0x104) &&
         vs_core_write(instance, VS_SCU_REG_BASE + VS_SCU_IMS, 4U,
                       UINT32_C(0x00003f7f)) &&
         cd_advance(instance, 1U) &&
         vs_retail_cpu_state_get(instance, &state) == VS_OK &&
         state.pc == UINT32_C(0x200) &&
         (state.sr & UINT32_C(0xf0)) == UINT32_C(0x70) &&
         vs_core_read(instance, UINT32_C(0x06001ff8), 4U, &value) &&
         value == UINT32_C(0x104) &&
         vs_core_read(instance, VS_SCU_REG_BASE + VS_SCU_IST, 4U, &value) &&
         (value & (UINT32_C(1) << 16U)) == 0U;
    if (ok)
        checks[check_count++] = "cd_interrupt_unmask_after_completion";
    else
        passed = 0;

    /* ---- Host-supplied sector provider and TOC ---- */

    /* A 0x63 transfer of one sector at FAD 150 serves the 2048 user bytes from
     * raw offset 16 in big-endian order across 512 longwords. */
    if (cd_provider_mode1(instance, &fake))
        checks[check_count++] = "cd_provider_mode1";
    else
        passed = 0;

    if (cd_sector_number_available(instance, &fake))
        checks[check_count++] = "cd_sector_number_available";
    else
        passed = 0;

    if (cd_provider_refusal(UINT32_C(200), 0))
        checks[check_count++] = "cd_provider_audio_refused";
    else
        passed = 0;

    if (cd_provider_refusal(UINT32_C(166), 0))
        checks[check_count++] = "cd_provider_out_of_range";
    else
        passed = 0;

    if (cd_provider_unavailable())
        checks[check_count++] = "cd_provider_unavailable";
    else
        passed = 0;

    if (cd_provider_refusal(UINT32_C(150), 1))
        checks[check_count++] = "cd_provider_non_mode1";
    else
        passed = 0;

    if (cd_toc_served(instance))
        checks[check_count++] = "cd_toc_served";
    else
        passed = 0;

    if (cd_auth_no_ring(instance, &fake))
        checks[check_count++] = "cd_auth_no_ring";
    else
        passed = 0;

    if (cd_boot_entry_pc(instance))
        checks[check_count++] = "cd_boot_entry_pc";
    else
        passed = 0;

    /* ---- Discovery cases ---- */

    if (cd_discovery_unmodelled_stubbed(instance))
        checks[check_count++] = "discovery_cd_unmodelled_stubbed";
    else
        passed = 0;

    if (cd_discovery_modelled_refusal(instance))
        checks[check_count++] = "discovery_cd_modelled_refusal";
    else
        passed = 0;

    if (cd_discovery_command_logged(instance))
        checks[check_count++] = "discovery_cd_command_logged";
    else
        passed = 0;

    if (cd_discovery_busy_logged(instance))
        checks[check_count++] = "discovery_cd_busy_logged";
    else
        passed = 0;

    if (cd_discovery_completion_refusal())
        checks[check_count++] = "discovery_cd_completion_refusal";
    else
        passed = 0;

    if (cd_discovery_access_cap())
        checks[check_count++] = "discovery_cd_access_cap_256";
    else
        passed = 0;

    if (cd_discovery_command_cap_no_latch(instance))
        checks[check_count++] = "discovery_cd_command_cap_no_latch";
    else
        passed = 0;

    (void)printf("{\"status\":\"%s\",\"cases\":[", passed ? "pass" : "fail");
    for (index = 0U; index < check_count; ++index) {
        if (index != 0U) (void)putchar(',');
        (void)printf("\"%s\"", checks[index]);
    }
    (void)printf("]}\n");

    (void)vs_instance_destroy(&instance);
    return passed && fflush(stdout) == 0 && ferror(stdout) == 0 ? 0 : 1;
}
