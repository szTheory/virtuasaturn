/*
 * Stage-mapping, address-map and on-chip self-tests of the boot probe
 * (--stage-self-test, --map-self-test, --on-chip-self-test).
 */

#include "retail_probe.h"

int stage_self_test(void)
{
    static const struct {
        const char *name;
        uint32_t address;
        uint32_t address_valid;
        vs_guest_fault_kind kind;
        uint64_t tick;
        int image_loaded;
        vs_retail_stage expected;
    } cases[] = {
        {"reset_no_image", UINT32_C(0), 0U, VS_GUEST_FAULT_NONE, UINT64_C(0), 0,
         VS_RETAIL_STAGE_RESET},
        {"reset_fetch_tick0", UINT32_C(0), 0U, VS_GUEST_FAULT_FETCH_RANGE, UINT64_C(0), 1,
         VS_RETAIL_STAGE_RESET},
        {"fetch_after_tick0", UINT32_C(0), 0U, VS_GUEST_FAULT_FETCH_RANGE, UINT64_C(1), 1,
         VS_RETAIL_STAGE_FETCH},
        {"on_chip", UINT32_C(0xFFFFFFE0), 1U, VS_GUEST_FAULT_DATA_RANGE, UINT64_C(1), 1,
         VS_RETAIL_STAGE_ON_CHIP},
        {"on_chip_cache_address", UINT32_C(0x60000000), 1U, VS_GUEST_FAULT_DATA_RANGE,
         UINT64_C(1), 1, VS_RETAIL_STAGE_ON_CHIP},
        {"on_chip_cache_data", UINT32_C(0xC0000000), 1U, VS_GUEST_FAULT_DATA_RANGE,
         UINT64_C(1), 1, VS_RETAIL_STAGE_ON_CHIP},
        {"on_chip_cache_purge", UINT32_C(0x40000000), 1U, VS_GUEST_FAULT_DATA_RANGE,
         UINT64_C(1), 1, VS_RETAIL_STAGE_ON_CHIP},
        {"on_chip_sdram_mode", UINT32_C(0xFFFF8888), 1U, VS_GUEST_FAULT_DATA_RANGE,
         UINT64_C(1), 1, VS_RETAIL_STAGE_ON_CHIP},
        {"icr_byte", UINT32_C(0xFFFFFEE0), 1U, VS_GUEST_FAULT_DATA_RANGE, UINT64_C(1), 1,
         VS_RETAIL_STAGE_ON_CHIP},
        {"scu", UINT32_C(0x25FE00C4), 1U, VS_GUEST_FAULT_DATA_RANGE, UINT64_C(1), 1,
         VS_RETAIL_STAGE_SCU},
        {"smpc", UINT32_C(0x20100000), 1U, VS_GUEST_FAULT_DATA_RANGE, UINT64_C(1), 1,
         VS_RETAIL_STAGE_SMPC},
        {"smpc_alias", UINT32_C(0x0010001F), 1U, VS_GUEST_FAULT_DATA_RANGE, UINT64_C(1), 1,
         VS_RETAIL_STAGE_SMPC},
        {"vdp2", UINT32_C(0x05F80000), 1U, VS_GUEST_FAULT_DATA_RANGE, UINT64_C(1), 1,
         VS_RETAIL_STAGE_VDP2},
        {"cd", UINT32_C(0x05800000), 1U, VS_GUEST_FAULT_DATA_RANGE, UINT64_C(1), 1,
         VS_RETAIL_STAGE_CD},
        {"unmodeled", UINT32_C(0x00100080), 1U, VS_GUEST_FAULT_DATA_RANGE, UINT64_C(1), 1,
         VS_RETAIL_STAGE_UNMODELED}
    };
    const size_t case_count = sizeof cases / sizeof cases[0];
    vs_retail_stage actual[sizeof cases / sizeof cases[0]];
    size_t index;
    int passed = 1;

    for (index = 0U; index < case_count; ++index) {
        actual[index] = vs_retail_stage_for_fault(
            cases[index].address, cases[index].address_valid, cases[index].kind,
            cases[index].tick, cases[index].image_loaded);
        if (actual[index] != cases[index].expected) passed = 0;
    }

    /* The printed vdp2 case covers the register block, the boot-likely access.
     * Keep the case set stable while proving both CRAM bounds and both aliases. */
    if (vs_retail_stage_for_fault(UINT32_C(0x05F00000), 1U,
                                  VS_GUEST_FAULT_DATA_RANGE, UINT64_C(1), 1) !=
            VS_RETAIL_STAGE_VDP2 ||
        vs_retail_stage_for_fault(UINT32_C(0x05F00FFF), 1U,
                                  VS_GUEST_FAULT_DATA_RANGE, UINT64_C(1), 1) !=
            VS_RETAIL_STAGE_VDP2 ||
        vs_retail_stage_for_fault(UINT32_C(0x25F00000), 1U,
                                  VS_GUEST_FAULT_DATA_RANGE, UINT64_C(1), 1) !=
            VS_RETAIL_STAGE_VDP2 ||
        vs_retail_stage_for_fault(UINT32_C(0x25F80000), 1U,
                                  VS_GUEST_FAULT_DATA_RANGE, UINT64_C(1), 1) !=
            VS_RETAIL_STAGE_VDP2) {
        passed = 0;
    }

    /* The cache-through CD aliases (control window, data port and info port)
     * map to the same stage as the physical window; the printed case set stays
     * stable. */
    if (vs_retail_stage_for_fault(UINT32_C(0x25890000), 1U,
                                  VS_GUEST_FAULT_DATA_RANGE, UINT64_C(1), 1) !=
            VS_RETAIL_STAGE_CD ||
        vs_retail_stage_for_fault(UINT32_C(0x2589002F), 1U,
                                  VS_GUEST_FAULT_DATA_RANGE, UINT64_C(1), 1) !=
            VS_RETAIL_STAGE_CD ||
        vs_retail_stage_for_fault(UINT32_C(0x25818000), 1U,
                                  VS_GUEST_FAULT_DATA_RANGE, UINT64_C(1), 1) !=
            VS_RETAIL_STAGE_CD ||
        vs_retail_stage_for_fault(UINT32_C(0x25818003), 1U,
                                  VS_GUEST_FAULT_DATA_RANGE, UINT64_C(1), 1) !=
            VS_RETAIL_STAGE_CD ||
        vs_retail_stage_for_fault(UINT32_C(0x25898000), 1U,
                                  VS_GUEST_FAULT_DATA_RANGE, UINT64_C(1), 1) !=
            VS_RETAIL_STAGE_CD ||
        vs_retail_stage_for_fault(UINT32_C(0x25898001), 1U,
                                  VS_GUEST_FAULT_DATA_RANGE, UINT64_C(1), 1) !=
            VS_RETAIL_STAGE_CD) {
        passed = 0;
    }

    (void)printf("{\"status\":\"%s\",\"cases\":[", passed ? "pass" : "fail");
    for (index = 0U; index < case_count; ++index) {
        if (index != 0U) (void)putchar(',');
        (void)printf("{\"name\":\"%s\",\"stage\":\"%s\"}", cases[index].name,
                     retail_stage_name(actual[index]));
    }
    (void)printf("]}\n");
    return passed && fflush(stdout) == 0 && ferror(stdout) == 0 ? 0 : 1;
}

#define PROBE_MAP_CHECKS 10U

/* Writes a distinct byte, word and long at one physical region, reads each back
 * through its cache-through alias, then writes through the alias and reads the
 * physical address. Equality proves the pair resolves to one backing buffer. */
static int check_region(vs_instance *instance, uint32_t physical, uint32_t alias)
{
    uint32_t value = 0;

    if (!vs_core_write(instance, physical + UINT32_C(0x10), 1U, UINT32_C(0x11))) return 0;
    if (!vs_core_read(instance, alias + UINT32_C(0x10), 1U, &value) || value != UINT32_C(0x11))
        return 0;
    if (!vs_core_write(instance, physical + UINT32_C(0x20), 2U, UINT32_C(0x2233))) return 0;
    if (!vs_core_read(instance, alias + UINT32_C(0x20), 2U, &value) ||
        value != UINT32_C(0x2233)) return 0;
    if (!vs_core_write(instance, physical + UINT32_C(0x30), 4U, UINT32_C(0x44556677))) return 0;
    if (!vs_core_read(instance, alias + UINT32_C(0x30), 4U, &value) ||
        value != UINT32_C(0x44556677)) return 0;
    if (!vs_core_write(instance, alias + UINT32_C(0x40), 4U, UINT32_C(0xAABBCCDD))) return 0;
    if (!vs_core_read(instance, physical + UINT32_C(0x40), 4U, &value) ||
        value != UINT32_C(0xAABBCCDD)) return 0;
    return 1;
}

/* Proves the four regions and their four aliases through the pointer seam
 * without a guest program. It does not claim to record a fault: the typed
 * VS_GUEST_FAULT_DATA_RANGE is recorded only by the guest SH-2 range_fault
 * path, which the tracer's 0xFFFFFFE0 access asserts. */
int map_self_test(void)
{
    vs_instance *instance = NULL;
    const char *checks[PROBE_MAP_CHECKS];
    size_t check_count = 0U;
    uint32_t before = 0;
    uint32_t after = 0;
    uint32_t alias_before = 0;
    uint32_t value = 0;
    int bios_write_refused = 0;
    int passed = 1;
    size_t index;

    if (vs_retail_create(&instance) != VS_OK) {
        (void)fprintf(stderr, "virtuasaturn-probe: could not create retail instance\n");
        return 1;
    }

    if (vs_core_read(instance, UINT32_C(0x00000000), 4U, &before))
        checks[check_count++] = "bios_read";
    else
        passed = 0;

    if (!vs_core_write(instance, UINT32_C(0x00000000), 2U, UINT32_C(0x1234))) {
        bios_write_refused = 1;
        checks[check_count++] = "bios_write_refused";
    } else {
        passed = 0;
    }

    if (vs_core_read(instance, UINT32_C(0x00000000), 4U, &after) && after == before)
        checks[check_count++] = "bios_write_unchanged";
    else
        passed = 0;

    /* The BIOS cache-through alias is read-only too: reading it must resolve to
     * the same backing bytes, and a write through it must be refused without
     * changing the physical window. */
    if (vs_core_read(instance, UINT32_C(0x20000000), 4U, &alias_before) &&
        alias_before == before)
        checks[check_count++] = "bios_alias_read";
    else
        passed = 0;
    if (!vs_core_write(instance, UINT32_C(0x20000000), 2U, UINT32_C(0x5678)) &&
        vs_core_read(instance, UINT32_C(0x00000000), 4U, &after) && after == before)
        checks[check_count++] = "bios_alias_write_refused";
    else
        passed = 0;

    if (check_region(instance, UINT32_C(0x00200000), UINT32_C(0x20200000)))
        checks[check_count++] = "workram_low_alias";
    else
        passed = 0;
    if (check_region(instance, UINT32_C(0x06000000), UINT32_C(0x26000000)))
        checks[check_count++] = "workram_high_alias";
    else
        passed = 0;
    if (check_region(instance, UINT32_C(0x05A00000), UINT32_C(0x25A00000)))
        checks[check_count++] = "sound_ram_alias";
    else
        passed = 0;

    if (!vs_core_read(instance, UINT32_C(0xDEADBEE0), 4U, &value))
        checks[check_count++] = "out_of_map_read_refused";
    else
        passed = 0;
    if (!vs_core_write(instance, UINT32_C(0xDEADBEE0), 4U, UINT32_C(0x11223344)))
        checks[check_count++] = "out_of_map_write_refused";
    else
        passed = 0;

    (void)printf("{\"status\":\"%s\",\"regions\":4,\"aliases\":4,"
                 "\"bios_write_refused\":%s,\"checks\":[",
                 passed ? "pass" : "fail", bios_write_refused ? "true" : "false");
    for (index = 0U; index < check_count; ++index) {
        if (index != 0U) (void)putchar(',');
        (void)printf("\"%s\"", checks[index]);
    }
    (void)printf("]}\n");

    (void)vs_instance_destroy(&instance);
    return passed && fflush(stdout) == 0 && ferror(stdout) == 0 ? 0 : 1;
}

#define PROBE_ONCHIP_CHECKS 128U
#define PROBE_ONCHIP_SENTINEL UINT32_C(0xDEADBEEF)

/* BSC register case (Table 7.2): the 32-bit read and the +2 word read return
 * the reset value, a 16-bit write and a longword write without the 0xA55A top
 * word are refused with the value unchanged, and an unlocked write stores the
 * masked low half. */
static int onchip_bsc_case(vs_instance *instance, uint32_t base, uint32_t reset,
                           uint32_t mask, uint32_t probe)
{
    uint32_t value = 0;

    if (!vs_core_read(instance, base, 4U, &value) || value != reset) return 0;
    if (!vs_core_read(instance, base + 2U, 2U, &value) || value != reset) return 0;
    if (vs_core_write(instance, base, 2U, UINT32_C(0x0000))) return 0;
    if (!vs_core_read(instance, base, 4U, &value) || value != reset) return 0;
    if (vs_core_write(instance, base, 4U, UINT32_C(0x12340000) | probe)) return 0;
    if (!vs_core_read(instance, base, 4U, &value) || value != reset) return 0;
    if (!vs_core_write(instance, base, 4U, UINT32_C(0xA55A0000) | probe)) return 0;
    if (!vs_core_read(instance, base, 4U, &value) || value != (probe & mask)) return 0;
    return 1;
}

/* Byte/word/longword reset-then-round-trip cases. The reset read comes first,
 * so each register is used once per self-test. */
static int onchip_byte_case(vs_instance *instance, uint32_t address, uint32_t reset,
                            uint32_t written, uint32_t expected)
{
    uint32_t value = 0;

    if (!vs_core_read(instance, address, 1U, &value) || value != reset) return 0;
    if (!vs_core_write(instance, address, 1U, written)) return 0;
    if (!vs_core_read(instance, address, 1U, &value) || value != expected) return 0;
    return 1;
}

static int onchip_word_case(vs_instance *instance, uint32_t address, uint32_t reset,
                            uint32_t written, uint32_t expected)
{
    uint32_t value = 0;

    if (!vs_core_read(instance, address, 2U, &value) || value != reset) return 0;
    if (!vs_core_write(instance, address, 2U, written)) return 0;
    if (!vs_core_read(instance, address, 2U, &value) || value != expected) return 0;
    return 1;
}

static int onchip_long_case(vs_instance *instance, uint32_t address, uint32_t reset,
                            uint32_t written, uint32_t expected)
{
    uint32_t value = 0;

    if (!vs_core_read(instance, address, 4U, &value) || value != reset) return 0;
    if (!vs_core_write(instance, address, 4U, written)) return 0;
    if (!vs_core_read(instance, address, 4U, &value) || value != expected) return 0;
    return 1;
}

/* Proves the on-chip seam through the guest read/write path: CCR width and the
 * CP read-back rule, BCR1 reset values and the 0xA55A unlock gate, the full
 * BSC/SBYCR/FRT/INTC/DMAC reset values and width rules, and typed refusals for
 * a wrong width or an unmodelled offset. Every refusal must leave the caller's
 * destination sentinel unchanged and, for a write, leave the device value equal
 * to its pre-call value. No guest program runs. */
int onchip_self_test(void)
{
    vs_instance *instance = NULL;
    const char *checks[PROBE_ONCHIP_CHECKS];
    size_t check_count = 0U;
    uint32_t value = 0;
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

    /* Undefined reset values (SAR/DAR/TCR, VCRDIV, VCRDMA0/1) use 0 as the
     * documented model policy, never a fabricated device value. */
    {
        static const uint32_t undefined_reset[] = {
            UINT32_C(0xFFFFFF80), UINT32_C(0xFFFFFF84), UINT32_C(0xFFFFFF88),
            UINT32_C(0xFFFFFF90), UINT32_C(0xFFFFFF94), UINT32_C(0xFFFFFF98),
            UINT32_C(0xFFFFFF0C), UINT32_C(0xFFFFFFA0), UINT32_C(0xFFFFFFA8)
        };
        int all_zero = 1;
        for (index = 0U;
             index < sizeof(undefined_reset) / sizeof(undefined_reset[0]); ++index) {
            value = PROBE_ONCHIP_SENTINEL;
            if (!vs_core_read(instance, undefined_reset[index], 4U, &value) ||
                value != UINT32_C(0))
                all_zero = 0;
        }
        if (all_zero)
            checks[check_count++] = "undefined_reset_policy";
        else
            passed = 0;
    }

    if (vs_core_write(instance, UINT32_C(0xFFFFFE92), 1U, UINT32_C(0xFF)))
        checks[check_count++] = "ccr_write_ff";
    else
        passed = 0;
    value = 0;
    if (vs_core_read(instance, UINT32_C(0xFFFFFE92), 1U, &value) &&
        value == UINT32_C(0xDF))
        checks[check_count++] = "ccr_read_cp_clear";
    else
        passed = 0;
    value = 0;
    if (vs_core_write(instance, UINT32_C(0xFFFFFE92), 1U, UINT32_C(0x20)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFE92), 1U, &value) &&
        value == UINT32_C(0x00))
        checks[check_count++] = "ccr_write_cp_ignored";
    else
        passed = 0;

    /* A longword access to the byte-wide CCR is a manual address error. */
    value = PROBE_ONCHIP_SENTINEL;
    if (!vs_core_read(instance, UINT32_C(0xFFFFFE92), 4U, &value) &&
        value == PROBE_ONCHIP_SENTINEL)
        checks[check_count++] = "ccr_long_refused";
    else
        passed = 0;

    value = 0;
    if (vs_core_read(instance, UINT32_C(0xFFFFFFE0), 4U, &value) &&
        value == UINT32_C(0x000003F0))
        checks[check_count++] = "bcr1_long_read";
    else
        passed = 0;
    value = 0;
    if (vs_core_read(instance, UINT32_C(0xFFFFFFE2), 2U, &value) &&
        value == UINT32_C(0x03F0))
        checks[check_count++] = "bcr1_word_read";
    else
        passed = 0;

    /* A byte access to the word-wide BSC register is a manual address error. */
    value = PROBE_ONCHIP_SENTINEL;
    if (!vs_core_read(instance, UINT32_C(0xFFFFFFE0), 1U, &value) &&
        value == PROBE_ONCHIP_SENTINEL)
        checks[check_count++] = "bcr1_byte_refused";
    else
        passed = 0;

    if (!vs_core_write(instance, UINT32_C(0xFFFFFFE0), 2U, UINT32_C(0x0000)))
        checks[check_count++] = "bcr1_word_write_refused";
    else
        passed = 0;
    value = 0;
    if (!vs_core_write(instance, UINT32_C(0xFFFFFFE0), 4U, UINT32_C(0x00000000)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFFE0), 4U, &value) &&
        value == UINT32_C(0x000003F0))
        checks[check_count++] = "bcr1_unlock_required";
    else
        passed = 0;
    value = 0;
    if (vs_core_write(instance, UINT32_C(0xFFFFFFE0), 4U, UINT32_C(0xA55A0000)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFFE0), 4U, &value) &&
        value == UINT32_C(0x00000000))
        checks[check_count++] = "bcr1_unlock_write";
    else
        passed = 0;

    /* A refused 32-bit write stores nothing: load a known value, attempt a
     * write with the wrong top word, and read the pre-call value back. */
    value = 0;
    if (vs_core_write(instance, UINT32_C(0xFFFFFFE0), 4U, UINT32_C(0xA55A03F0)) &&
        !vs_core_write(instance, UINT32_C(0xFFFFFFE0), 4U, UINT32_C(0x12340000)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFFE0), 4U, &value) &&
        value == UINT32_C(0x000003F0))
        checks[check_count++] = "bcr1_bad_unlock_preserves";
    else
        passed = 0;

    /* A byte write is admitted; the following word read at the same offset is
     * a wrong-width refusal, not a widened value. */
    value = PROBE_ONCHIP_SENTINEL;
    if (vs_core_write(instance, UINT32_C(0xFFFFFE92), 1U, UINT32_C(0xFF)) &&
        !vs_core_read(instance, UINT32_C(0xFFFFFE92), 2U, &value) &&
        value == PROBE_ONCHIP_SENTINEL)
        checks[check_count++] = "ccr_write_then_word_read_refused";
    else
        passed = 0;

    value = PROBE_ONCHIP_SENTINEL;
    if (!vs_core_read(instance, UINT32_C(0xFFFFFFB4), 4U, &value) &&
        value == PROBE_ONCHIP_SENTINEL)
        checks[check_count++] = "unmodelled_long_refused";
    else
        passed = 0;
    value = PROBE_ONCHIP_SENTINEL;
    if (!vs_core_read(instance, UINT32_C(0xFFFFFEB2), 1U, &value) &&
        value == PROBE_ONCHIP_SENTINEL)
        checks[check_count++] = "reserved_byte_refused";
    else
        passed = 0;

    /* Documented cache/SDRAM no-ops (no cache or timing model in scope): the
     * documented width reads 0 and ignores a write; any other width is a typed
     * refusal that commits nothing. */
    value = PROBE_ONCHIP_SENTINEL;
    if (vs_core_read(instance, UINT32_C(0x60000000), 4U, &value) && value == 0U &&
        vs_core_write(instance, UINT32_C(0x60000000), 4U, UINT32_C(0xFFFFFFFF)) &&
        vs_core_read(instance, UINT32_C(0x60000000), 4U, &value) && value == 0U)
        checks[check_count++] = "cache_address_noop";
    else
        passed = 0;
    value = PROBE_ONCHIP_SENTINEL;
    if (!vs_core_read(instance, UINT32_C(0x60000000), 1U, &value) &&
        value == PROBE_ONCHIP_SENTINEL)
        checks[check_count++] = "cache_address_byte_refused";
    else
        passed = 0;
    value = PROBE_ONCHIP_SENTINEL;
    if (vs_core_read(instance, UINT32_C(0xC0000000), 4U, &value) && value == 0U &&
        vs_core_write(instance, UINT32_C(0xC0000000), 4U, UINT32_C(0x12345678)) &&
        vs_core_read(instance, UINT32_C(0xC0000000), 4U, &value) && value == 0U)
        checks[check_count++] = "cache_data_noop";
    else
        passed = 0;
    value = PROBE_ONCHIP_SENTINEL;
    if (vs_core_read(instance, UINT32_C(0x40000000), 4U, &value) && value == 0U &&
        vs_core_write(instance, UINT32_C(0x40000000), 4U, UINT32_C(0xFFFFFFFF)) &&
        vs_core_read(instance, UINT32_C(0x40000000), 4U, &value) && value == 0U)
        checks[check_count++] = "cache_purge_noop";
    else
        passed = 0;
    value = PROBE_ONCHIP_SENTINEL;
    if (vs_core_read(instance, UINT32_C(0xFFFF8888), 2U, &value) && value == 0U &&
        vs_core_write(instance, UINT32_C(0xFFFF8888), 2U, UINT32_C(0xFFFF)) &&
        vs_core_read(instance, UINT32_C(0xFFFF8888), 2U, &value) && value == 0U)
        checks[check_count++] = "sdram_mode_noop";
    else
        passed = 0;
    value = PROBE_ONCHIP_SENTINEL;
    if (!vs_core_read(instance, UINT32_C(0xFFFF8888), 4U, &value) &&
        value == PROBE_ONCHIP_SENTINEL)
        checks[check_count++] = "sdram_mode_long_refused";
    else
        passed = 0;

    /* SBYCR: byte-only, Table 14.2 reset 0x60 with the §14.2.1 conflict
     * documented in src/onchip.h; writes persist only the 0x5F R/W bits. */
    value = 0;
    if (vs_core_read(instance, UINT32_C(0xFFFFFE91), 1U, &value) &&
        value == UINT32_C(0x60))
        checks[check_count++] = "sbycr_reset_read";
    else
        passed = 0;
    value = 0;
    if (vs_core_write(instance, UINT32_C(0xFFFFFE91), 1U, UINT32_C(0x00)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFE91), 1U, &value) &&
        value == UINT32_C(0x00))
        checks[check_count++] = "sbycr_write";
    else
        passed = 0;
    /* A store persists only the §14.2.1 writable bits (0x5F): the reserved
     * bit 5 and the unmodelled SSBY bit 7 cannot be set by the guest. */
    value = 0;
    if (vs_core_write(instance, UINT32_C(0xFFFFFE91), 1U, UINT32_C(0xFF)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFE91), 1U, &value) &&
        value == UINT32_C(0x5F))
        checks[check_count++] = "sbycr_reserved_bits_masked";
    else
        passed = 0;
    value = PROBE_ONCHIP_SENTINEL;
    if (!vs_core_read(instance, UINT32_C(0xFFFFFE91), 2U, &value) &&
        value == PROBE_ONCHIP_SENTINEL)
        checks[check_count++] = "sbycr_word_refused";
    else
        passed = 0;

    /* BSC registers other than BCR1 share the same reset, width and unlock
     * rules. Each probe value differs from the reset and exercises the mask. */
    if (onchip_bsc_case(instance, UINT32_C(0xFFFFFFE4), UINT32_C(0x00FC),
                        UINT32_C(0x00FC), UINT32_C(0x00F0)))
        checks[check_count++] = "bcr2_roundtrip";
    else
        passed = 0;
    if (onchip_bsc_case(instance, UINT32_C(0xFFFFFFE8), UINT32_C(0xAAFF),
                        UINT32_C(0xFFFF), UINT32_C(0xAAF0)))
        checks[check_count++] = "wcr_roundtrip";
    else
        passed = 0;
    if (onchip_bsc_case(instance, UINT32_C(0xFFFFFFEC), UINT32_C(0x0000),
                        UINT32_C(0xFEFC), UINT32_C(0xFFFF)))
        checks[check_count++] = "mcr_roundtrip";
    else
        passed = 0;
    if (onchip_bsc_case(instance, UINT32_C(0xFFFFFFF0), UINT32_C(0x0000),
                        UINT32_C(0x00F8), UINT32_C(0xFFFF)))
        checks[check_count++] = "rtcsr_roundtrip";
    else
        passed = 0;
    if (onchip_bsc_case(instance, UINT32_C(0xFFFFFFF4), UINT32_C(0x0000),
                        UINT32_C(0x00FF), UINT32_C(0xFFFF)))
        checks[check_count++] = "rtcnt_roundtrip";
    else
        passed = 0;
    if (onchip_bsc_case(instance, UINT32_C(0xFFFFFFF8), UINT32_C(0x0000),
                        UINT32_C(0x00FF), UINT32_C(0x1234)))
        checks[check_count++] = "rtcor_roundtrip";
    else
        passed = 0;

    /* FRT (Table 11.2): plain state with the manual's masks. FRC never counts
     * and no compare or overflow interrupt is delivered. */
    if (onchip_byte_case(instance, UINT32_C(0xFFFFFE10), UINT32_C(0x01),
                         UINT32_C(0xFF), UINT32_C(0x8F)))
        checks[check_count++] = "tier_write";
    else
        passed = 0;
    value = PROBE_ONCHIP_SENTINEL;
    if (!vs_core_read(instance, UINT32_C(0xFFFFFE10), 2U, &value) &&
        value == PROBE_ONCHIP_SENTINEL)
        checks[check_count++] = "tier_word_refused";
    else
        passed = 0;
    if (onchip_byte_case(instance, UINT32_C(0xFFFFFE11), UINT32_C(0x00),
                         UINT32_C(0x0E), UINT32_C(0x00)))
        checks[check_count++] = "ftcsr_flags_never_set";
    else
        passed = 0;
    if (onchip_byte_case(instance, UINT32_C(0xFFFFFE11), UINT32_C(0x00),
                         UINT32_C(0x01), UINT32_C(0x01)))
        checks[check_count++] = "ftcsr_cclra";
    else
        passed = 0;
    if (onchip_word_case(instance, UINT32_C(0xFFFFFE12), UINT32_C(0x0000),
                         UINT32_C(0x1234), UINT32_C(0x1234)))
        checks[check_count++] = "frc_word_roundtrip";
    else
        passed = 0;
    value = 0;
    if (vs_core_write(instance, UINT32_C(0xFFFFFE12), 1U, UINT32_C(0xAB)) &&
        vs_core_write(instance, UINT32_C(0xFFFFFE13), 1U, UINT32_C(0xCD)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFE12), 2U, &value) &&
        value == UINT32_C(0xABCD))
        checks[check_count++] = "frc_byte_halves";
    else
        passed = 0;
    value = 0;
    if (vs_core_read(instance, UINT32_C(0xFFFFFE17), 1U, &value) &&
        value == UINT32_C(0xE0))
        checks[check_count++] = "tocr_reset_read";
    else
        passed = 0;
    if (onchip_word_case(instance, UINT32_C(0xFFFFFE14), UINT32_C(0xFFFF),
                         UINT32_C(0x1111), UINT32_C(0x1111)))
        checks[check_count++] = "ocr_reset_and_ocra";
    else
        passed = 0;
    /* TOCR.OCRS (bit 4) selects OCRA or OCRB at the shared address. */
    value = 0;
    if (vs_core_write(instance, UINT32_C(0xFFFFFE17), 1U, UINT32_C(0x10)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFE14), 2U, &value) &&
        value == UINT32_C(0xFFFF) &&
        vs_core_write(instance, UINT32_C(0xFFFFFE14), 2U, UINT32_C(0x2222)) &&
        vs_core_write(instance, UINT32_C(0xFFFFFE17), 1U, UINT32_C(0x00)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFE14), 2U, &value) &&
        value == UINT32_C(0x1111) &&
        vs_core_write(instance, UINT32_C(0xFFFFFE17), 1U, UINT32_C(0x10)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFE14), 2U, &value) &&
        value == UINT32_C(0x2222))
        checks[check_count++] = "ocr_shared_select";
    else
        passed = 0;
    if (onchip_byte_case(instance, UINT32_C(0xFFFFFE17), UINT32_C(0xF0),
                         UINT32_C(0xFF), UINT32_C(0xF3)))
        checks[check_count++] = "tocr_write";
    else
        passed = 0;
    if (onchip_byte_case(instance, UINT32_C(0xFFFFFE16), UINT32_C(0x00),
                         UINT32_C(0xFF), UINT32_C(0x83)))
        checks[check_count++] = "tcr_write";
    else
        passed = 0;
    value = PROBE_ONCHIP_SENTINEL;
    if (!vs_core_write(instance, UINT32_C(0xFFFFFE18), 2U, UINT32_C(0x1234)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFE18), 2U, &value) &&
        value == UINT32_C(0x0000))
        checks[check_count++] = "ficr_readonly";
    else
        passed = 0;

    /* INTC (Table 5.2): plain state; no interrupt is delivered. */
    if (onchip_word_case(instance, UINT32_C(0xFFFFFEE2), UINT32_C(0x0000),
                         UINT32_C(0xFFFF), UINT32_C(0xFFF0)))
        checks[check_count++] = "ipra_roundtrip";
    else
        passed = 0;
    /* IPRA (SH7604 §5.3.1): the manual admits 8- or 16-bit access. The even
     * address is bits 15-8 and the odd address bits 7-0; the reserved bits 3-0
     * read 0 after any write. ipra_roundtrip left the register at 0xFFF0, so
     * the case starts from a known zero. */
    value = 0;
    if (vs_core_write(instance, UINT32_C(0xFFFFFEE2), 2U, UINT32_C(0x0000)) &&
        vs_core_write(instance, UINT32_C(0xFFFFFEE2), 1U, UINT32_C(0x0F)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFEE2), 2U, &value) &&
        value == UINT32_C(0x0F00) &&            /* even byte 0x0F -> bits 15-8 */
        vs_core_write(instance, UINT32_C(0xFFFFFEE3), 1U, UINT32_C(0xA0)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFEE2), 2U, &value) &&
        value == UINT32_C(0x0FA0) &&            /* odd byte 0xA0 -> bits 7-0 */
        vs_core_read(instance, UINT32_C(0xFFFFFEE2), 1U, &value) &&
        value == UINT32_C(0x0F) &&              /* high byte alone */
        vs_core_read(instance, UINT32_C(0xFFFFFEE3), 1U, &value) &&
        value == UINT32_C(0xA0))                /* low byte alone */
        checks[check_count++] = "ipra_byte_roundtrip";
    else
        passed = 0;
    /* A longword access at IPRA is a manual address error: the read leaves the
     * destination sentinel unchanged and the write commits nothing. */
    value = PROBE_ONCHIP_SENTINEL;
    if (!vs_core_read(instance, UINT32_C(0xFFFFFEE2), 4U, &value) &&
        value == PROBE_ONCHIP_SENTINEL &&
        !vs_core_write(instance, UINT32_C(0xFFFFFEE2), 4U, UINT32_C(0xFFFFFFFF)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFEE2), 2U, &value) &&
        value == UINT32_C(0x0FA0))
        checks[check_count++] = "ipra_long_refused";
    else
        passed = 0;
    if (onchip_word_case(instance, UINT32_C(0xFFFFFE60), UINT32_C(0x0000),
                         UINT32_C(0xFFFF), UINT32_C(0xFF00)))
        checks[check_count++] = "iprb_roundtrip";
    else
        passed = 0;
    /* IPRB (SH7604 §5.3.2): the manual admits 8- or 16-bit access. The even
     * address is bits 15-8 and the odd address bits 7-0; bits 7-0 are reserved
     * and read 0, so an odd-byte write is accepted and stores nothing.
     * iprb_roundtrip left the register at 0xFF00, so start from a known zero. */
    value = 0;
    if (vs_core_write(instance, UINT32_C(0xFFFFFE60), 2U, UINT32_C(0x0000)) &&
        vs_core_write(instance, UINT32_C(0xFFFFFE60), 1U, UINT32_C(0x0F)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFE60), 2U, &value) &&
        value == UINT32_C(0x0F00) &&            /* even byte 0x0F -> bits 15-8 */
        vs_core_read(instance, UINT32_C(0xFFFFFE60), 1U, &value) &&
        value == UINT32_C(0x0F) &&              /* high byte alone */
        vs_core_read(instance, UINT32_C(0xFFFFFE61), 1U, &value) &&
        value == UINT32_C(0x00) &&              /* low byte reserved, reads 0 */
        vs_core_write(instance, UINT32_C(0xFFFFFE61), 1U, UINT32_C(0xA0)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFE60), 2U, &value) &&
        value == UINT32_C(0x0F00))              /* odd byte stores nothing */
        checks[check_count++] = "iprb_byte_roundtrip";
    else
        passed = 0;
    /* A longword access at IPRB is a manual address error: the read leaves the
     * destination sentinel unchanged and the write commits nothing. The prior
     * value is 0x0F00 from iprb_byte_roundtrip. */
    value = PROBE_ONCHIP_SENTINEL;
    if (!vs_core_read(instance, UINT32_C(0xFFFFFE60), 4U, &value) &&
        value == PROBE_ONCHIP_SENTINEL &&
        !vs_core_write(instance, UINT32_C(0xFFFFFE60), 4U, UINT32_C(0xFFFFFFFF)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFE60), 2U, &value) &&
        value == UINT32_C(0x0F00))
        checks[check_count++] = "iprb_long_refused";
    else
        passed = 0;
    if (onchip_word_case(instance, UINT32_C(0xFFFFFE62), UINT32_C(0x0000),
                         UINT32_C(0xFFFF), UINT32_C(0x7F7F)))
        checks[check_count++] = "vcra_roundtrip";
    else
        passed = 0;
    /* VCRA (SH7604 §5.3.4): the manual admits 8- or 16-bit access. The even
     * address is bits 15-8 and the odd address bits 7-0; bits 15 and 7 are
     * reserved and read 0 after any write. vcra_roundtrip left the register at
     * 0x7F7F, so the case starts from a known zero. */
    value = 0;
    if (vs_core_write(instance, UINT32_C(0xFFFFFE62), 2U, UINT32_C(0x0000)) &&
        vs_core_write(instance, UINT32_C(0xFFFFFE62), 1U, UINT32_C(0x7F)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFE62), 2U, &value) &&
        value == UINT32_C(0x7F00) &&            /* even byte 0x7F -> bits 15-8 */
        vs_core_read(instance, UINT32_C(0xFFFFFE62), 1U, &value) &&
        value == UINT32_C(0x7F) &&              /* high byte alone */
        vs_core_read(instance, UINT32_C(0xFFFFFE63), 1U, &value) &&
        value == UINT32_C(0x00) &&              /* low byte reserved, reads 0 */
        vs_core_write(instance, UINT32_C(0xFFFFFE63), 1U, UINT32_C(0xFF)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFE62), 2U, &value) &&
        value == UINT32_C(0x7F7F) &&            /* odd byte 0xFF -> bits 6-0 */
        vs_core_read(instance, UINT32_C(0xFFFFFE63), 1U, &value) &&
        value == UINT32_C(0x7F))                /* bit 7 masked */
        checks[check_count++] = "vcra_byte_roundtrip";
    else
        passed = 0;
    if (onchip_word_case(instance, UINT32_C(0xFFFFFE64), UINT32_C(0x0000),
                         UINT32_C(0xFFFF), UINT32_C(0x7F7F)))
        checks[check_count++] = "vcrb_roundtrip";
    else
        passed = 0;
    /* VCRB (SH7604 §5.3.5): the same even-high/odd-low lane rule and 0x7F7F
     * mask as VCRA. vcrb_roundtrip left the register at 0x7F7F, so start from
     * a known zero. */
    value = 0;
    if (vs_core_write(instance, UINT32_C(0xFFFFFE64), 2U, UINT32_C(0x0000)) &&
        vs_core_write(instance, UINT32_C(0xFFFFFE64), 1U, UINT32_C(0x7F)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFE64), 2U, &value) &&
        value == UINT32_C(0x7F00) &&            /* even byte 0x7F -> bits 15-8 */
        vs_core_read(instance, UINT32_C(0xFFFFFE64), 1U, &value) &&
        value == UINT32_C(0x7F) &&              /* high byte alone */
        vs_core_read(instance, UINT32_C(0xFFFFFE65), 1U, &value) &&
        value == UINT32_C(0x00) &&              /* low byte reserved, reads 0 */
        vs_core_write(instance, UINT32_C(0xFFFFFE65), 1U, UINT32_C(0xFF)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFE64), 2U, &value) &&
        value == UINT32_C(0x7F7F) &&            /* odd byte 0xFF -> bits 6-0 */
        vs_core_read(instance, UINT32_C(0xFFFFFE65), 1U, &value) &&
        value == UINT32_C(0x7F))                /* bit 7 masked */
        checks[check_count++] = "vcrb_byte_roundtrip";
    else
        passed = 0;
    if (onchip_word_case(instance, UINT32_C(0xFFFFFE66), UINT32_C(0x0000),
                         UINT32_C(0xFFFF), UINT32_C(0x7F7F)))
        checks[check_count++] = "vcrc_roundtrip";
    else
        passed = 0;
    /* VCRC (SH7604 §5.3.6): the same even-high/odd-low lane rule and 0x7F7F
     * mask as VCRA. vcrc_roundtrip left the register at 0x7F7F, so start from
     * a known zero. */
    value = 0;
    if (vs_core_write(instance, UINT32_C(0xFFFFFE66), 2U, UINT32_C(0x0000)) &&
        vs_core_write(instance, UINT32_C(0xFFFFFE66), 1U, UINT32_C(0x7F)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFE66), 2U, &value) &&
        value == UINT32_C(0x7F00) &&            /* even byte 0x7F -> bits 15-8 */
        vs_core_read(instance, UINT32_C(0xFFFFFE66), 1U, &value) &&
        value == UINT32_C(0x7F) &&              /* high byte alone */
        vs_core_read(instance, UINT32_C(0xFFFFFE67), 1U, &value) &&
        value == UINT32_C(0x00) &&              /* low byte reserved, reads 0 */
        vs_core_write(instance, UINT32_C(0xFFFFFE67), 1U, UINT32_C(0xFF)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFE66), 2U, &value) &&
        value == UINT32_C(0x7F7F) &&            /* odd byte 0xFF -> bits 6-0 */
        vs_core_read(instance, UINT32_C(0xFFFFFE67), 1U, &value) &&
        value == UINT32_C(0x7F))                /* bit 7 masked */
        checks[check_count++] = "vcrc_byte_roundtrip";
    else
        passed = 0;
    if (onchip_word_case(instance, UINT32_C(0xFFFFFE68), UINT32_C(0x0000),
                         UINT32_C(0xFFFF), UINT32_C(0x7F00)))
        checks[check_count++] = "vcrd_roundtrip";
    else
        passed = 0;
    /* VCRD (SH7604 §5.3.7): the low byte is entirely reserved, so the writable
     * mask is 0x7F00 and an odd-byte write is a legal no-op. Start from a word
     * write of 0xFFFF to prove bits 15 and 7-0 do not store. */
    value = 0;
    if (vs_core_write(instance, UINT32_C(0xFFFFFE68), 2U, UINT32_C(0xFFFF)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFE68), 2U, &value) &&
        value == UINT32_C(0x7F00) &&            /* bit 15 and bits 7-0 masked */
        vs_core_write(instance, UINT32_C(0xFFFFFE68), 1U, UINT32_C(0x7F)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFE68), 2U, &value) &&
        value == UINT32_C(0x7F00) &&            /* even byte stores bits 14-8 */
        vs_core_read(instance, UINT32_C(0xFFFFFE68), 1U, &value) &&
        value == UINT32_C(0x7F) &&              /* high byte alone */
        vs_core_read(instance, UINT32_C(0xFFFFFE69), 1U, &value) &&
        value == UINT32_C(0x00) &&              /* low byte reserved, reads 0 */
        vs_core_write(instance, UINT32_C(0xFFFFFE69), 1U, UINT32_C(0xFF)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFE68), 2U, &value) &&
        value == UINT32_C(0x7F00) &&            /* odd byte stores nothing */
        vs_core_read(instance, UINT32_C(0xFFFFFE69), 1U, &value) &&
        value == UINT32_C(0x00))
        checks[check_count++] = "vcrd_byte_roundtrip";
    else
        passed = 0;
    /* ICR (SH7604 §5.3.8): the manual admits 8- or 16-bit access. The reset
     * value is 0x8000 (NMIL high), so the high byte reads 0x80 and the low
     * byte 0x00. A byte write to the high byte stores NMIE (bit 0) only and
     * keeps NMIL high; a byte write to the low byte stores VECMD (bit 0) only.
     * A longword access stays a manual address error and commits nothing. */
    value = PROBE_ONCHIP_SENTINEL;
    if (vs_core_read(instance, UINT32_C(0xFFFFFEE0), 1U, &value) &&
        value == UINT32_C(0x80))
        checks[check_count++] = "icr_byte_high_read";
    else
        passed = 0;
    value = PROBE_ONCHIP_SENTINEL;
    if (vs_core_read(instance, UINT32_C(0xFFFFFEE1), 1U, &value) &&
        value == UINT32_C(0x00))
        checks[check_count++] = "icr_byte_low_read";
    else
        passed = 0;
    value = 0;
    if (vs_core_write(instance, UINT32_C(0xFFFFFEE0), 1U, UINT32_C(0x01)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFEE0), 1U, &value) &&
        value == UINT32_C(0x81))
        checks[check_count++] = "icr_byte_nmie_set";
    else
        passed = 0;
    value = 0;
    if (vs_core_write(instance, UINT32_C(0xFFFFFEE0), 1U, UINT32_C(0x00)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFEE0), 1U, &value) &&
        value == UINT32_C(0x80))
        checks[check_count++] = "icr_byte_nmie_clear";
    else
        passed = 0;
    value = 0;
    if (vs_core_write(instance, UINT32_C(0xFFFFFEE1), 1U, UINT32_C(0x01)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFEE1), 1U, &value) &&
        value == UINT32_C(0x01) &&
        vs_core_read(instance, UINT32_C(0xFFFFFEE0), 2U, &value) &&
        value == UINT32_C(0x8001))
        checks[check_count++] = "icr_byte_vecmd_set";
    else
        passed = 0;
    value = 0;
    if (vs_core_write(instance, UINT32_C(0xFFFFFEE1), 1U, UINT32_C(0x02)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFEE1), 1U, &value) &&
        value == UINT32_C(0x00))
        checks[check_count++] = "icr_byte_vecmd_mask";
    else
        passed = 0;
    value = PROBE_ONCHIP_SENTINEL;
    if (!vs_core_read(instance, UINT32_C(0xFFFFFEE0), 4U, &value) &&
        value == PROBE_ONCHIP_SENTINEL)
        checks[check_count++] = "icr_long_read_refused";
    else
        passed = 0;
    if (!vs_core_write(instance, UINT32_C(0xFFFFFEE0), 4U, UINT32_C(0xFFFFFFFF)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFEE0), 2U, &value) &&
        value == UINT32_C(0x8000))
        checks[check_count++] = "icr_long_write_refused";
    else
        passed = 0;
    if (onchip_word_case(instance, UINT32_C(0xFFFFFEE0), UINT32_C(0x8000),
                         UINT32_C(0x0101), UINT32_C(0x8101)))
        checks[check_count++] = "icr_roundtrip";
    else
        passed = 0;
    if (onchip_word_case(instance, UINT32_C(0xFFFFFEE4), UINT32_C(0x0000),
                         UINT32_C(0xFFFF), UINT32_C(0x7F7F)))
        checks[check_count++] = "vcrwdt_roundtrip";
    else
        passed = 0;
    /* VCRWDT (SH7604 §5.3.3): the manual admits 8- or 16-bit access. The even
     * address is bits 15-8 and the odd address bits 7-0; bit 15 and bit 7 are
     * reserved and read 0 after any write. vcrwdt_roundtrip left the register
     * at 0x7F7F. A longword access is a manual address error: the read leaves
     * the destination sentinel unchanged and the write commits nothing. */
    value = PROBE_ONCHIP_SENTINEL;
    if (!vs_core_read(instance, UINT32_C(0xFFFFFEE4), 4U, &value) &&
        value == PROBE_ONCHIP_SENTINEL &&
        !vs_core_write(instance, UINT32_C(0xFFFFFEE4), 4U, UINT32_C(0xFFFFFFFF)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFEE4), 2U, &value) &&
        value == UINT32_C(0x7F7F) &&
        vs_core_write(instance, UINT32_C(0xFFFFFEE4), 2U, UINT32_C(0x0000)) &&
        vs_core_write(instance, UINT32_C(0xFFFFFEE4), 1U, UINT32_C(0x68)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFEE4), 2U, &value) &&
        value == UINT32_C(0x6800) &&            /* even byte 0x68 -> bits 15-8 */
        vs_core_write(instance, UINT32_C(0xFFFFFEE5), 1U, UINT32_C(0x69)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFEE4), 2U, &value) &&
        value == UINT32_C(0x6869) &&            /* odd byte 0x69 -> bits 7-0 */
        vs_core_write(instance, UINT32_C(0xFFFFFEE4), 1U, UINT32_C(0x80)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFEE4), 2U, &value) &&
        value == UINT32_C(0x0069) &&            /* bit 15 masked, low byte kept */
        vs_core_write(instance, UINT32_C(0xFFFFFEE4), 2U, UINT32_C(0x0000)) &&
        vs_core_write(instance, UINT32_C(0xFFFFFEE4), 1U, UINT32_C(0x68)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFEE4), 2U, &value) &&
        value == UINT32_C(0x6800) &&
        vs_core_write(instance, UINT32_C(0xFFFFFEE5), 1U, UINT32_C(0x80)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFEE4), 2U, &value) &&
        value == UINT32_C(0x6800))              /* bit 7 masked, high byte kept */
        checks[check_count++] = "vcrwdt_byte_roundtrip";
    else
        passed = 0;
    if (onchip_long_case(instance, UINT32_C(0xFFFFFF0C), UINT32_C(0x00000000),
                         UINT32_C(0xFFFFFFFF), UINT32_C(0x0000007F)))
        checks[check_count++] = "vcrdiv_roundtrip";
    else
        passed = 0;
    if (onchip_long_case(instance, UINT32_C(0xFFFFFFA0), UINT32_C(0x00000000),
                         UINT32_C(0xFFFFFFFF), UINT32_C(0x000000FF)))
        checks[check_count++] = "vcrdma0_roundtrip";
    else
        passed = 0;
    if (onchip_long_case(instance, UINT32_C(0xFFFFFFA8), UINT32_C(0x00000000),
                         UINT32_C(0xFFFFFFFF), UINT32_C(0x000000FF)))
        checks[check_count++] = "vcrdma1_roundtrip";
    else
        passed = 0;

    /* DMAC (Table 9.2): plain state; no transfer runs. */
    if (onchip_long_case(instance, UINT32_C(0xFFFFFF80), UINT32_C(0x00000000),
                         UINT32_C(0x12345678), UINT32_C(0x12345678)))
        checks[check_count++] = "sar0_roundtrip";
    else
        passed = 0;
    value = PROBE_ONCHIP_SENTINEL;
    if (!vs_core_read(instance, UINT32_C(0xFFFFFF80), 1U, &value) &&
        value == PROBE_ONCHIP_SENTINEL)
        checks[check_count++] = "sar0_byte_refused";
    else
        passed = 0;
    if (onchip_long_case(instance, UINT32_C(0xFFFFFF84), UINT32_C(0x00000000),
                         UINT32_C(0x9ABCDEF0), UINT32_C(0x9ABCDEF0)))
        checks[check_count++] = "dar0_roundtrip";
    else
        passed = 0;
    if (onchip_long_case(instance, UINT32_C(0xFFFFFF88), UINT32_C(0x00000000),
                         UINT32_C(0x00000005), UINT32_C(0x00000005)))
        checks[check_count++] = "tcr0_roundtrip";
    else
        passed = 0;
    if (onchip_long_case(instance, UINT32_C(0xFFFFFF90), UINT32_C(0x00000000),
                         UINT32_C(0x11111111), UINT32_C(0x11111111)))
        checks[check_count++] = "sar1_roundtrip";
    else
        passed = 0;
    if (onchip_long_case(instance, UINT32_C(0xFFFFFF94), UINT32_C(0x00000000),
                         UINT32_C(0x22222222), UINT32_C(0x22222222)))
        checks[check_count++] = "dar1_roundtrip";
    else
        passed = 0;
    if (onchip_long_case(instance, UINT32_C(0xFFFFFF98), UINT32_C(0x00000000),
                         UINT32_C(0x00000007), UINT32_C(0x00000007)))
        checks[check_count++] = "tcr1_roundtrip";
    else
        passed = 0;
    if (onchip_long_case(instance, UINT32_C(0xFFFFFF8C), UINT32_C(0x00000000),
                         UINT32_C(0xFFFFFFFF), UINT32_C(0x0000FFFF)))
        checks[check_count++] = "chcr0_roundtrip";
    else
        passed = 0;
    if (onchip_long_case(instance, UINT32_C(0xFFFFFF9C), UINT32_C(0x00000000),
                         UINT32_C(0xFFFFFFFF), UINT32_C(0x0000FFFF)))
        checks[check_count++] = "chcr1_roundtrip";
    else
        passed = 0;
    if (onchip_byte_case(instance, UINT32_C(0xFFFFFE71), UINT32_C(0x00),
                         UINT32_C(0xFF), UINT32_C(0x03)))
        checks[check_count++] = "drcr0_roundtrip";
    else
        passed = 0;
    value = PROBE_ONCHIP_SENTINEL;
    if (!vs_core_read(instance, UINT32_C(0xFFFFFE71), 2U, &value) &&
        value == PROBE_ONCHIP_SENTINEL)
        checks[check_count++] = "drcr0_word_refused";
    else
        passed = 0;
    if (onchip_byte_case(instance, UINT32_C(0xFFFFFE72), UINT32_C(0x00),
                         UINT32_C(0xFF), UINT32_C(0x03)))
        checks[check_count++] = "drcr1_roundtrip";
    else
        passed = 0;
    if (onchip_long_case(instance, UINT32_C(0xFFFFFFB0), UINT32_C(0x00000000),
                         UINT32_C(0xFFFFFFFF), UINT32_C(0x0000000F)))
        checks[check_count++] = "dmaor_roundtrip";
    else
        passed = 0;

    /* Discovery cap: 256 distinct tuples fit and the 257th is refused. */
    {
        vs_onchip probe_state;
        uint32_t probe_index;
        int cap_ok = 1;

        vs_onchip_reset(&probe_state);
        vs_onchip_discovery_enable(&probe_state);
        for (probe_index = 0U; probe_index < VS_ONCHIP_DISCOVERY_MAX; ++probe_index) {
            if (!vs_onchip_discovery_record(&probe_state,
                                            UINT32_C(0xFFFFFE00) + probe_index,
                                            1U, 0, UINT32_C(0x100), UINT64_C(1)))
                cap_ok = 0;
        }
        if (cap_ok && probe_state.discovery_count == VS_ONCHIP_DISCOVERY_MAX &&
            !vs_onchip_discovery_record(&probe_state, UINT32_C(0xFFFFFF00), 1U, 0,
                                        UINT32_C(0x100), UINT64_C(2)))
            checks[check_count++] = "discovery_cap_256";
        else
            passed = 0;
    }

    /* A modelled read is named in the list and answers normally even when the
     * list is full and its tuple is absent: it is never stubbed or refused. */
    {
        vs_onchip probe_state;
        uint32_t probe_index;
        uint32_t probe_address = UINT32_C(0xFFFFFE00);
        uint32_t read_value = 0;
        int model_ok = 1;

        vs_onchip_reset(&probe_state);
        vs_onchip_discovery_enable(&probe_state);
        if (!vs_onchip_read(&probe_state, UINT32_C(0xFFFFFE92), 1U, &read_value,
                            UINT32_C(0x100), UINT64_C(5)) ||
            read_value != UINT32_C(0) || probe_state.discovery_count != 1U ||
            probe_state.discovery_entries[0].address != UINT32_C(0xFFFFFE92))
            model_ok = 0;

        vs_onchip_reset(&probe_state);
        vs_onchip_discovery_enable(&probe_state);
        for (probe_index = 0U; probe_index < VS_ONCHIP_DISCOVERY_MAX; ++probe_index) {
            if (probe_address == UINT32_C(0xFFFFFE92)) ++probe_address;
            (void)vs_onchip_discovery_record(&probe_state, probe_address, 1U, 0,
                                             UINT32_C(0x100), UINT64_C(1));
            ++probe_address;
        }
        read_value = UINT32_C(0xDEADBEEF);
        if (model_ok && vs_onchip_read(&probe_state, UINT32_C(0xFFFFFE92), 1U,
                                       &read_value, UINT32_C(0x100), UINT64_C(6)) &&
            read_value == UINT32_C(0))
            checks[check_count++] = "discovery_modelled_read";
        else
            passed = 0;
    }

    /* The ICR byte offsets are modelled, so discovery records and answers them
     * instead of stubbing; a longword access stays a typed refusal and is still
     * recorded. */
    {
        vs_retail_discovery_entry icr_entries[VS_RETAIL_DISCOVERY_MAX];
        size_t icr_count = 0U;
        uint32_t read_value = 0;
        int discovery_ok;
        int reset_ok = vs_retail_reset(instance) == VS_OK;

        vs_retail_discovery_enable(instance);

        discovery_ok = reset_ok &&
            vs_core_write(instance, UINT32_C(0xFFFFFEE0), 1U, UINT32_C(0x01)) &&
            vs_core_read(instance, UINT32_C(0xFFFFFEE1), 1U, &read_value) &&
            read_value == UINT32_C(0x00) &&
            vs_retail_discovery_get(instance, icr_entries, VS_RETAIL_DISCOVERY_MAX,
                                    &icr_count) &&
            icr_count == 2U &&
            icr_entries[0].address == UINT32_C(0xFFFFFEE0) &&
            icr_entries[0].width == 1U && icr_entries[0].write == 1U &&
            icr_entries[1].address == UINT32_C(0xFFFFFEE1) &&
            icr_entries[1].width == 1U && icr_entries[1].write == 0U;
        if (discovery_ok)
            checks[check_count++] = "discovery_icr_byte_modelled";
        else
            passed = 0;

        read_value = PROBE_ONCHIP_SENTINEL;
        discovery_ok =
            !vs_core_read(instance, UINT32_C(0xFFFFFEE0), 4U, &read_value) &&
            read_value == PROBE_ONCHIP_SENTINEL &&
            vs_retail_discovery_get(instance, icr_entries, VS_RETAIL_DISCOVERY_MAX,
                                    &icr_count) &&
            icr_count == 3U &&
            icr_entries[2].address == UINT32_C(0xFFFFFEE0) &&
            icr_entries[2].width == 4U && icr_entries[2].write == 0U;
        if (discovery_ok)
            checks[check_count++] = "discovery_icr_long_refused";
        else
            passed = 0;
    }

    /* IPRB admits 8- and 16-bit access (SH7604 §5.3.2): the even address is
     * bits 15-8 and the odd address bits 7-0. Under discovery a byte write to
     * 0xFFFFFE60 must be recorded as a modelled access with width 1 and
     * write 1, not refused. VCRA-VCRD likewise admit 8- and 16-bit access
     * (SH7604 §5.3.4-5.3.7). */
    {
        vs_retail_discovery_entry iprb_entries[VS_RETAIL_DISCOVERY_MAX];
        size_t iprb_count = 0U;
        uint32_t read_value = PROBE_ONCHIP_SENTINEL;
        int discovery_ok = vs_retail_reset(instance) == VS_OK;

        vs_retail_discovery_enable(instance);
        discovery_ok = discovery_ok &&
            vs_core_write(instance, UINT32_C(0xFFFFFE60), 1U, UINT32_C(0x0F)) &&
            vs_retail_discovery_get(instance, iprb_entries,
                                    VS_RETAIL_DISCOVERY_MAX, &iprb_count) &&
            iprb_count == 1U &&
            iprb_entries[0].address == UINT32_C(0xFFFFFE60) &&
            iprb_entries[0].width == 1U && iprb_entries[0].write == 1U &&
            vs_core_read(instance, UINT32_C(0xFFFFFE60), 2U, &read_value) &&
            read_value == UINT32_C(0x0F00);
        if (discovery_ok)
            checks[check_count++] = "discovery_iprb_byte_modelled";
        else
            passed = 0;
    }

    /* VCRA-VCRC (SH7604 §5.3.4-5.3.6): bits 15 and 7 are reserved and read 0
     * after any write, whichever byte lane wrote them. */
    {
        static const uint32_t vcr_masked_bases[] = {
            UINT32_C(0xFFFFFE62), UINT32_C(0xFFFFFE64), UINT32_C(0xFFFFFE66)
        };
        size_t vcr_index;
        int reserved_ok = 1;

        for (vcr_index = 0U;
             vcr_index < sizeof(vcr_masked_bases) / sizeof(vcr_masked_bases[0]);
             ++vcr_index) {
            const uint32_t base = vcr_masked_bases[vcr_index];

            reserved_ok = reserved_ok &&
                vs_core_write(instance, base, 2U, UINT32_C(0x0000)) &&
                vs_core_write(instance, base, 1U, UINT32_C(0xFF)) &&
                vs_core_read(instance, base, 2U, &value) &&
                value == UINT32_C(0x7F00) &&        /* bit 15 masked */
                vs_core_write(instance, base + 1U, 1U, UINT32_C(0xFF)) &&
                vs_core_read(instance, base, 2U, &value) &&
                value == UINT32_C(0x7F7F);          /* bit 7 masked, 6-0 set */
        }
        if (reserved_ok)
            checks[check_count++] = "vcr_reserved_bits";
        else
            passed = 0;
    }

    /* A longword access at any VCR base is a manual address error: the read
     * leaves the destination sentinel unchanged and the write commits nothing.
     * Each register is first set to a known value so a refused write is proven
     * not to have committed. */
    {
        static const uint32_t vcr_long_bases[] = {
            UINT32_C(0xFFFFFE62), UINT32_C(0xFFFFFE64),
            UINT32_C(0xFFFFFE66), UINT32_C(0xFFFFFE68)
        };
        static const uint32_t vcr_long_values[] = {
            UINT32_C(0x7F7F), UINT32_C(0x7F7F),
            UINT32_C(0x7F7F), UINT32_C(0x7F00)
        };
        size_t vcr_index;
        int long_ok = 1;

        for (vcr_index = 0U;
             vcr_index < sizeof(vcr_long_bases) / sizeof(vcr_long_bases[0]);
             ++vcr_index) {
            const uint32_t base = vcr_long_bases[vcr_index];
            const uint32_t prior = vcr_long_values[vcr_index];

            long_ok = long_ok &&
                vs_core_write(instance, base, 2U, prior) &&
                vs_core_read(instance, base, 2U, &value) &&
                value == prior;
            value = PROBE_ONCHIP_SENTINEL;
            long_ok = long_ok &&
                !vs_core_read(instance, base, 4U, &value) &&
                value == PROBE_ONCHIP_SENTINEL &&
                !vs_core_write(instance, base, 4U, UINT32_C(0xFFFFFFFF)) &&
                vs_core_read(instance, base, 2U, &value) &&
                value == prior;
        }
        if (long_ok)
            checks[check_count++] = "vcr_long_refused";
        else
            passed = 0;
    }

    /* VCRD's odd byte is entirely reserved: an odd-byte write is accepted and
     * stores nothing (SH7604 §5.3.7). */
    value = PROBE_ONCHIP_SENTINEL;
    if (vs_core_write(instance, UINT32_C(0xFFFFFE68), 2U, UINT32_C(0x7F00)) &&
        vs_core_write(instance, UINT32_C(0xFFFFFE69), 1U, UINT32_C(0xFF)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFE68), 2U, &value) &&
        value == UINT32_C(0x7F00) &&
        vs_core_read(instance, UINT32_C(0xFFFFFE69), 1U, &value) &&
        value == UINT32_C(0x00))
        checks[check_count++] = "vcrd_odd_byte_noop";
    else
        passed = 0;

    /* VCRA-VCRD admit 8- and 16-bit access (SH7604 §5.3.4-5.3.7): under
     * discovery every even and odd byte write across 0xFFFFFE62-0xFFFFFE69
     * must be recorded as a modelled access with width 1 and write 1, not
     * refused. The byte writes also prove the per-register mask: VCRA's odd
     * byte 0xA0 keeps bit 6-0 (0x20), while VCRD's reserved low byte stores
     * nothing. */
    {
        vs_retail_discovery_entry vcr_entries[VS_RETAIL_DISCOVERY_MAX];
        size_t vcr_count = 0U;
        uint32_t read_value = PROBE_ONCHIP_SENTINEL;
        int discovery_ok = vs_retail_reset(instance) == VS_OK;
        size_t vcr_index;

        vs_retail_discovery_enable(instance);
        discovery_ok = discovery_ok &&
            vs_core_write(instance, UINT32_C(0xFFFFFE62), 1U, UINT32_C(0x0F)) &&
            vs_core_write(instance, UINT32_C(0xFFFFFE63), 1U, UINT32_C(0xA0)) &&
            vs_core_write(instance, UINT32_C(0xFFFFFE64), 1U, UINT32_C(0x0F)) &&
            vs_core_write(instance, UINT32_C(0xFFFFFE65), 1U, UINT32_C(0xA0)) &&
            vs_core_write(instance, UINT32_C(0xFFFFFE66), 1U, UINT32_C(0x0F)) &&
            vs_core_write(instance, UINT32_C(0xFFFFFE67), 1U, UINT32_C(0xA0)) &&
            vs_core_write(instance, UINT32_C(0xFFFFFE68), 1U, UINT32_C(0x0F)) &&
            vs_core_write(instance, UINT32_C(0xFFFFFE69), 1U, UINT32_C(0xA0)) &&
            vs_retail_discovery_get(instance, vcr_entries,
                                    VS_RETAIL_DISCOVERY_MAX, &vcr_count) &&
            vcr_count == 8U;
        for (vcr_index = 0U; discovery_ok && vcr_index < 8U; ++vcr_index) {
            discovery_ok =
                vcr_entries[vcr_index].address ==
                    UINT32_C(0xFFFFFE62) + (uint32_t)vcr_index &&
                vcr_entries[vcr_index].width == 1U &&
                vcr_entries[vcr_index].write == 1U;
        }
        discovery_ok = discovery_ok &&
            vs_core_read(instance, UINT32_C(0xFFFFFE62), 2U, &read_value) &&
            read_value == UINT32_C(0x0F20) &&
            vs_core_read(instance, UINT32_C(0xFFFFFE68), 2U, &read_value) &&
            read_value == UINT32_C(0x0F00);
        if (discovery_ok)
            checks[check_count++] = "discovery_vcr_byte_modelled";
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
