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

/* Timer 0 fires IST bit 3 exactly at the literal T0C ticks and never for
 * 264/1023 or TENB=0; the counter clears at V-Blank-OUT. */
static int scu_timer0_case(void)
{
    static const struct {
        uint32_t t0c;
        uint64_t first_tick;
    } table[] = {
        {UINT32_C(0), UINT64_C(0)},
        {UINT32_C(1), UINT64_C(768)},
        {UINT32_C(2), UINT64_C(1792)},
        {UINT32_C(224), UINT64_C(229120)},
        {UINT32_C(225), UINT64_C(230144)},
        {UINT32_C(263), UINT64_C(269056)}
    };

    for (size_t row = 0; row < sizeof table / sizeof table[0]; ++row) {
        vs_scu s;
        uint64_t first = UINT64_MAX;

        vs_scu_reset(&s);
        s.t0c = table[row].t0c;
        s.t1md = UINT32_C(1);
        for (uint64_t tick = 0; tick < VS_SCU_TICKS_PER_FRAME; ++tick) {
            (void)vs_scu_tick(&s, tick, UINT32_C(1));
            if (first == UINT64_MAX && (s.ist & (UINT32_C(1) << VS_SCU_SOURCE_TIMER0)) != 0U) {
                first = tick;
            }
        }
        CHECK(first == table[row].first_tick);
    }

    /* 264 and 1023 never fire over a full frame. */
    {
        static const uint32_t never[] = {UINT32_C(264), UINT32_C(1023)};
        for (size_t i = 0; i < sizeof never / sizeof never[0]; ++i) {
            vs_scu s;
            vs_scu_reset(&s);
            s.t0c = never[i];
            s.t1md = UINT32_C(1);
            for (uint64_t tick = 0; tick < VS_SCU_TICKS_PER_FRAME; ++tick) {
                (void)vs_scu_tick(&s, tick, UINT32_C(1));
            }
            CHECK(s.raised[VS_SCU_SOURCE_TIMER0] == UINT64_C(0));
        }
    }

    /* TENB=0 suppresses Timer 0 for every T0C. */
    for (size_t row = 0; row < sizeof table / sizeof table[0]; ++row) {
        vs_scu s;
        vs_scu_reset(&s);
        s.t0c = table[row].t0c;
        s.t1md = 0;
        for (uint64_t tick = 0; tick < VS_SCU_TICKS_PER_FRAME; ++tick) {
            (void)vs_scu_tick(&s, tick, UINT32_C(1));
        }
        CHECK(s.raised[VS_SCU_SOURCE_TIMER0] == UINT64_C(0));
    }

    /* The counter clears at the next V-Blank-OUT boundary. */
    {
        vs_scu s;
        vs_scu_reset(&s);
        s.t0c = UINT32_C(5);
        s.t1md = UINT32_C(1);
        for (uint64_t tick = 0; tick <= UINT64_C(768); ++tick) {
            (void)vs_scu_tick(&s, tick, UINT32_C(1));
        }
        CHECK(s.timer0_counter == UINT32_C(1));
        (void)vs_scu_tick(&s, VS_SCU_TICKS_PER_FRAME, UINT32_C(1));
        CHECK(s.timer0_counter == 0);
    }
    return 1;
}

/* TVSTAT word at the literal ticks: VBLANK bit 3, HBLANK bit 2, ODD bit 1,
 * PAL bit 0; DISP=0 forces VBLANK=1. */
static int scu_tvstat_case(void)
{
    vs_scu s;

    vs_scu_reset(&s);
    CHECK(vs_scu_tick(&s, UINT64_C(0), UINT32_C(1)) == UINT16_C(0x0002));
    CHECK(vs_scu_tick(&s, UINT64_C(768), UINT32_C(1)) == UINT16_C(0x0006));
    CHECK(vs_scu_tick(&s, UINT64_C(229376), UINT32_C(1)) == UINT16_C(0x000a));
    CHECK(vs_scu_tick(&s, UINT64_C(230144), UINT32_C(1)) == UINT16_C(0x000e));
    CHECK(vs_scu_tick(&s, UINT64_C(0), UINT32_C(0)) == UINT16_C(0x000a));
    return 1;
}

/* Fresh instance, reset defaults, frame-edge line/in-line values and exactly
 * one V-Blank-OUT per frame. */
static int scu_reset_case(void)
{
    vs_instance *instance = NULL;

    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2, &instance) == VS_OK);
    CHECK(instance->scu.ist == 0);
    for (uint32_t i = 0; i < 4U; ++i) CHECK(instance->scu.raised[i] == UINT64_C(0));

    CHECK(vs_instance_reset(instance) == VS_OK);
    CHECK(instance->scu.ims == UINT32_C(0x0000bfff));
    CHECK(instance->scu.ist == 0);
    CHECK(instance->scu.t0c == 0 && instance->scu.t1md == 0 && instance->scu.timer0_counter == 0);
    for (uint32_t i = 0; i < 4U; ++i) {
        CHECK(instance->scu.raised[i] == UINT64_C(0));
        CHECK(instance->scu.accepted[i] == UINT64_C(0));
    }

    (void)vs_scu_tick(&instance->scu, UINT64_C(0), UINT32_C(1));
    CHECK(instance->scu.last_line == 0 && instance->scu.last_tick_in_line == 0);
    CHECK(instance->scu.raised[VS_SCU_SOURCE_VBLANK_OUT] == UINT64_C(1));
    for (uint64_t tick = UINT64_C(1); tick < VS_SCU_TICKS_PER_FRAME; ++tick) {
        (void)vs_scu_tick(&instance->scu, tick, UINT32_C(1));
    }
    CHECK(instance->scu.last_line == UINT32_C(262));
    CHECK(instance->scu.last_tick_in_line == UINT32_C(1023));
    CHECK(instance->scu.raised[VS_SCU_SOURCE_VBLANK_OUT] == UINT64_C(1));

    CHECK(vs_instance_destroy(&instance) == VS_OK);
    return 1;
}

/* Profile 4 stays byte-behavior identical: one tick returns the same observable
 * result and never resets or ticks the SCU state. */
static int scu_preservation_case(void)
{
    vs_instance *profile4 = NULL;
    vs_instance *profile6 = NULL;
    vs_advance_result r4, r6;

    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_GRAPHICS, &profile4) == VS_OK);
    CHECK(vs_instance_load_direct(profile4, scu_test_image, sizeof scu_test_image,
                                  SCU_TEST_BASE, SCU_TEST_BASE) == VS_OK);
    CHECK(vs_instance_advance(profile4, UINT64_C(1), &r4) == VS_OK);
    CHECK(profile4->scu.ims == 0 && profile4->scu.ist == 0);
    for (uint32_t i = 0; i < 4U; ++i) CHECK(profile4->scu.raised[i] == UINT64_C(0));

    CHECK(scu_make_profile6(&profile6));
    CHECK(vs_instance_advance(profile6, UINT64_C(1), &r6) == VS_OK);

    CHECK(r4.stop_reason == r6.stop_reason);
    CHECK(r4.consumed_ticks == r6.consumed_ticks);
    CHECK(r4.fault_kind == r6.fault_kind);

    CHECK(vs_instance_destroy(&profile4) == VS_OK);
    CHECK(vs_instance_destroy(&profile6) == VS_OK);
    return 1;
}

int main(void)
{
    if (!scu_raster_case()) return EXIT_FAILURE;
    if (!scu_timer0_case()) return EXIT_FAILURE;
    if (!scu_tvstat_case()) return EXIT_FAILURE;
    if (!scu_reset_case()) return EXIT_FAILURE;
    if (!scu_preservation_case()) return EXIT_FAILURE;
    printf("scu_raster_contract: ok\n");
    return EXIT_SUCCESS;
}
