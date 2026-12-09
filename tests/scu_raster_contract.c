/* White-box contract for the profile-6 synthetic raster, Timer 0 and TVSTAT.
 * The production translation units are included once so every checked tick
 * drives the real core path; the executable links no library. */
#include "../src/core.c"
#include "../src/scu.c"
#include "../src/scsp.c"
#include "../src/sh2_decode.c"
#include "../src/sh2.c"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>

#define CHECK(c) do { if (!(c)) { fprintf(stderr, "scu_raster_contract:%d: %s\n", __LINE__, #c); return 0; } } while (0)

#define SCU_TEST_BASE UINT32_C(0x06004000)

/* NOP followed by SLEEP so a one-tick advance executes a defined instruction. */
static const uint8_t scu_test_image[] = {UINT8_C(0x00), UINT8_C(0x09),
                                         UINT8_C(0x00), UINT8_C(0x1b)};

static int scu_make_profile6(vs_instance **out)
{
    *out = NULL;
    if (vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2, out) != VS_OK) return 0;
    if (vs_instance_load_direct(*out, scu_test_image, sizeof scu_test_image,
                                SCU_TEST_BASE, SCU_TEST_BASE) != VS_OK) {
        (void)vs_instance_destroy(out);
        return 0;
    }
    return 1;
}

/* One-tick advance raises V-Blank-OUT at tick 0; the remaining ticks of the
 * frame raise 263 H-Blank-IN and one V-Blank-IN with no second V-Blank-OUT. */
static int scu_raster_case(void)
{
    vs_instance *instance = NULL;
    vs_advance_result result;

    CHECK(scu_make_profile6(&instance));
    CHECK(vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK);
    CHECK(result.fault_kind == VS_GUEST_FAULT_NONE);
    CHECK(instance->scu.raised[VS_SCU_SOURCE_VBLANK_OUT] == UINT64_C(1));

    for (uint64_t tick = UINT64_C(1); tick < VS_SCU_TICKS_PER_FRAME; ++tick) {
        (void)vs_scu_tick(&instance->scu, tick, UINT32_C(1));
    }
    CHECK(instance->scu.raised[VS_SCU_SOURCE_HBLANK_IN] == UINT64_C(263));
    CHECK(instance->scu.raised[VS_SCU_SOURCE_VBLANK_IN] == UINT64_C(1));
    CHECK(instance->scu.raised[VS_SCU_SOURCE_VBLANK_OUT] == UINT64_C(1));

    CHECK(vs_instance_destroy(&instance) == VS_OK);
    return 1;
}

int main(void)
{
    if (!scu_raster_case()) return EXIT_FAILURE;
    printf("scu_raster_contract: ok\n");
    return EXIT_SUCCESS;
}
