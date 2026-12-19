/* White-box contract for the profile-6 synthetic raster, Timer 0 and TVSTAT.
 * The production translation units are included once so every checked tick
 * drives the real core path; the executable links no library. */
#include "../src/core.c"
#include "../src/onchip.c"
#include "../src/vdp2.c"
#include "../src/scu.c"
#include "../src/scsp.c"
#include "../src/sh2_decode.c"
#include "../src/sh2.c"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(c) do { if (!(c)) { fprintf(stderr, "scu_raster_contract:%d: %s\n", __LINE__, #c); return 0; } } while (0)

#define SCU_TEST_BASE UINT32_C(0x06004000)

/* Inhibit rows: a form at INH, its NOP successor at INH+2, a handler reachable
 * from HBlank-IN vector 0x42, and a worked WorkRAM slot for the memory forms. */
#define SCU_INH UINT32_C(0x06006000)
#define SCU_INH_HANDLER UINT32_C(0x06005000)
#define SCU_INH_MEMORY UINT32_C(0x06000200)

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

/* Public raster query: every literal constant, the five-source not-modelled
 * mask and hardware_timing_qualified 0; non-profile-6 and NULL are refused with
 * the output unchanged. */
static int scu_raster_query_case(void)
{
    vs_raster_profile_info info;
    vs_raster_profile_info sentinel;
    vs_raster_profile_info untouched;

    (void)memset(&sentinel, 0xA5, sizeof sentinel);
    (void)memset(&untouched, 0xA5, sizeof untouched);

    CHECK(vs_raster_profile_get(VS_PROFILE_DIRECT_LOAD_SH2, &info) == VS_OK);
    CHECK(info.lines == UINT32_C(263));
    CHECK(info.effective_lines == UINT32_C(224));
    CHECK(info.ticks_per_line == UINT32_C(1024));
    CHECK(info.hblank_tick == UINT32_C(768));
    CHECK(info.vblank_in_line == UINT32_C(224));
    CHECK(info.vblank_out_line == UINT32_C(262));
    CHECK(info.ticks_per_frame == UINT64_C(269312));
    CHECK(info.time_policy == VS_RASTER_TIME_SYNTHETIC);
    CHECK(info.source_policy == VS_INTERRUPT_SOURCE_POLICY_HIGHEST_LEVEL_FIXED_ORDER);
    CHECK(info.not_modelled_mask == UINT32_C(0x1f));
    CHECK(info.hardware_timing_qualified == UINT32_C(0));

    info = sentinel;
    CHECK(vs_raster_profile_get(VS_PROFILE_DIRECT_LOAD_GRAPHICS, &info) == VS_UNSUPPORTED);
    CHECK(memcmp(&info, &untouched, sizeof info) == 0);
    CHECK(vs_raster_profile_get(VS_PROFILE_DIRECT_LOAD_SH2, NULL) == VS_INVALID_ARGUMENT);
    return 1;
}

/* Public interrupt-work query: reset defaults, refusal leaves output unchanged,
 * and a full-frame drive makes TIM-02 observable (263 H-Blank-IN, one each of
 * V-Blank-IN and V-Blank-OUT). */
static int scu_work_query_case(void)
{
    vs_instance *instance = NULL;
    vs_instance *profile4 = NULL;
    vs_interrupt_work_info info;
    vs_interrupt_work_info sentinel;
    vs_interrupt_work_info untouched;
    vs_advance_result result;

    (void)memset(&sentinel, 0xA5, sizeof sentinel);
    (void)memset(&untouched, 0xA5, sizeof untouched);

    CHECK(scu_make_profile6(&instance));
    CHECK(vs_instance_interrupt_work_get(instance, &info) == VS_OK);
    for (uint32_t i = 0U; i < 4U; ++i) {
        CHECK(info.raised[i] == UINT64_C(0));
        CHECK(info.accepted[i] == UINT64_C(0));
    }
    CHECK(info.sleep_ticks == UINT64_C(0));
    CHECK(info.last_line == UINT32_C(0));
    CHECK(info.last_tick_in_line == UINT32_C(0));
    CHECK(info.ims == UINT32_C(0x0000bfff));
    CHECK(info.ist == UINT32_C(0));

    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_GRAPHICS, &profile4) == VS_OK);
    info = sentinel;
    CHECK(vs_instance_interrupt_work_get(profile4, &info) == VS_UNSUPPORTED);
    CHECK(memcmp(&info, &untouched, sizeof info) == 0);
    CHECK(vs_instance_interrupt_work_get(NULL, &info) == VS_INVALID_ARGUMENT);
    CHECK(vs_instance_interrupt_work_get(instance, NULL) == VS_INVALID_ARGUMENT);

    /* Tick 0 through the real advance path, then the rest of the frame. */
    CHECK(vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK);
    CHECK(result.fault_kind == VS_GUEST_FAULT_NONE);
    for (uint64_t tick = UINT64_C(1); tick < VS_SCU_TICKS_PER_FRAME; ++tick) {
        (void)vs_scu_tick(&instance->scu, tick, UINT32_C(1));
    }
    CHECK(vs_instance_interrupt_work_get(instance, &info) == VS_OK);
    CHECK(info.raised[VS_SCU_SOURCE_VBLANK_IN] == UINT64_C(1));
    CHECK(info.raised[VS_SCU_SOURCE_VBLANK_OUT] == UINT64_C(1));
    CHECK(info.raised[VS_SCU_SOURCE_HBLANK_IN] == UINT64_C(263));

    CHECK(vs_instance_destroy(&profile4) == VS_OK);
    CHECK(vs_instance_destroy(&instance) == VS_OK);
    return 1;
}

/* SCU-01: the guest window is longword-only, 4-byte aligned, admits only the
 * four registers, and every refusal is typed with no partial commit. */
static int scu_admission_case(void)
{
    vs_instance *instance = NULL;
    uint32_t value = 0;
    uint32_t fault_address = 0;
    uint32_t ist_before, t0c_before, t1md_before, ims_before, pending_before, flags_before;

    CHECK(scu_make_profile6(&instance));
    instance->scu.ist = UINT32_C(0x00000005);
    instance->scu.t0c = UINT32_C(0x123);
    instance->scu.t1md = UINT32_C(0x00000001);

    /* IST is longword-readable. */
    CHECK(vs_core_read(instance, UINT32_C(0x25fe00a4), 4U, &value) == 1);
    CHECK(value == UINT32_C(0x00000005));

    /* Wrong width and misalignment are ACCESS_WIDTH. */
    CHECK(vs_core_read(instance, UINT32_C(0x25fe00a4), 2U, &value) == 0);
    CHECK(vs_core_data_fault(instance, &fault_address) == VS_GUEST_FAULT_SCU_ACCESS_WIDTH);
    CHECK(fault_address == UINT32_C(0x25fe00a4));
    CHECK(vs_core_read(instance, UINT32_C(0x25fe00a6), 4U, &value) == 0);
    CHECK(vs_core_data_fault(instance, &fault_address) == VS_GUEST_FAULT_SCU_ACCESS_WIDTH);
    CHECK(fault_address == UINT32_C(0x25fe00a6));

    /* IMS is write-only; an unadmitted offset is UNADMITTED. */
    CHECK(vs_core_read(instance, UINT32_C(0x25fe00a0), 4U, &value) == 0);
    CHECK(vs_core_data_fault(instance, &fault_address) == VS_GUEST_FAULT_SCU_UNADMITTED);
    CHECK(fault_address == UINT32_C(0x25fe00a0));
    CHECK(vs_core_read(instance, UINT32_C(0x25fe0000), 4U, &value) == 0);
    CHECK(vs_core_data_fault(instance, &fault_address) == VS_GUEST_FAULT_SCU_UNADMITTED);
    CHECK(fault_address == UINT32_C(0x25fe0000));

    /* IST is read-only: the write is refused and nothing changes. */
    ist_before = instance->scu.ist;
    t0c_before = instance->scu.t0c;
    t1md_before = instance->scu.t1md;
    CHECK(vs_core_write(instance, UINT32_C(0x25fe00a4), 4U, UINT32_C(0)) == 0);
    CHECK(vs_core_data_fault(instance, &fault_address) == VS_GUEST_FAULT_SCU_WRITE_PROTECTED);
    CHECK(fault_address == UINT32_C(0x25fe00a4));
    CHECK(instance->scu.ist == ist_before);
    CHECK(instance->scu.t0c == t0c_before);
    CHECK(instance->scu.t1md == t1md_before);

    /* An IMS write with bit 4 cleared is UNIMPLEMENTED with no partial commit. */
    ims_before = instance->scu.ims;
    pending_before = instance->scu.pending_ims;
    flags_before = instance->scu.ims_pending;
    CHECK(vs_core_write(instance, UINT32_C(0x25fe00a0), 4U, UINT32_C(0x0000bfef)) == 0);
    CHECK(vs_core_data_fault(instance, &fault_address) == VS_GUEST_FAULT_SCU_UNIMPLEMENTED);
    CHECK(fault_address == UINT32_C(0x25fe00a0));
    CHECK(instance->scu.ims == ims_before);
    CHECK(instance->scu.pending_ims == pending_before);
    CHECK(instance->scu.ims_pending == flags_before);

    /* Upper unimplemented bits are rejected, not silently stored. */
    ims_before = instance->scu.ims;
    pending_before = instance->scu.pending_ims;
    flags_before = instance->scu.ims_pending;
    CHECK(vs_core_write(instance, UINT32_C(0x25fe00a0), 4U, UINT32_C(0x0001bfff)) == 0);
    CHECK(vs_core_data_fault(instance, &fault_address) == VS_GUEST_FAULT_SCU_UNIMPLEMENTED);
    CHECK(fault_address == UINT32_C(0x25fe00a0));
    CHECK(instance->scu.ims == ims_before);
    CHECK(instance->scu.pending_ims == pending_before);
    CHECK(instance->scu.ims_pending == flags_before);

    /* A wrong-width IMS write is ACCESS_WIDTH with no partial commit. */
    CHECK(vs_core_write(instance, UINT32_C(0x25fe00a0), 2U, UINT32_C(0x0000bfff)) == 0);
    CHECK(vs_core_data_fault(instance, &fault_address) == VS_GUEST_FAULT_SCU_ACCESS_WIDTH);
    CHECK(fault_address == UINT32_C(0x25fe00a0));

    /* The documented 0x05fe.... alias is not admitted and changes nothing. */
    ims_before = instance->scu.ims;
    pending_before = instance->scu.pending_ims;
    flags_before = instance->scu.ims_pending;
    CHECK(vs_core_write(instance, UINT32_C(0x05fe00a0), 4U, UINT32_C(0x0000bfff)) == 0);
    CHECK(instance->scu.ims == ims_before);
    CHECK(instance->scu.pending_ims == pending_before);
    CHECK(instance->scu.ims_pending == flags_before);

    /* A fully implemented mask (bit 4 set) stages and is accepted. */
    CHECK(vs_core_write(instance, UINT32_C(0x25fe00a0), 4U, UINT32_C(0x0000bfff)) == 1);
    CHECK(instance->scu.pending_ims == UINT32_C(0x0000bfff));
    CHECK(instance->scu.ims_pending == UINT32_C(1));

    /* T0C keeps 10 bits; T1MD stores the longword. */
    CHECK(vs_core_write(instance, UINT32_C(0x25fe0090), 4U, UINT32_C(0xffffffff)) == 1);
    CHECK(instance->scu.t0c == UINT32_C(0x3ff));
    CHECK(vs_core_write(instance, UINT32_C(0x25fe0098), 4U, UINT32_C(0x00000101)) == 1);
    CHECK(instance->scu.t1md == UINT32_C(0x00000101));

    /* An unadmitted write offset is UNADMITTED and changes nothing. */
    t0c_before = instance->scu.t0c;
    CHECK(vs_core_write(instance, UINT32_C(0x25fe0000), 4U, UINT32_C(0xffffffff)) == 0);
    CHECK(vs_core_data_fault(instance, &fault_address) == VS_GUEST_FAULT_SCU_UNADMITTED);
    CHECK(instance->scu.t0c == t0c_before);

    CHECK(vs_instance_destroy(&instance) == VS_OK);
    return 1;
}

/* IST bit 14 is reset-unmasked but never fires: it stays clear over a frame. */
static int scu_bit14_case(void)
{
    vs_scu s;

    vs_scu_reset(&s);
    CHECK((s.ist & UINT32_C(0x00004000)) == 0);
    for (uint64_t tick = 0; tick < VS_SCU_TICKS_PER_FRAME; ++tick) {
        (void)vs_scu_tick(&s, tick, UINT32_C(1));
        CHECK((s.ist & UINT32_C(0x00004000)) == 0);
    }
    return 1;
}

/* TVSTAT is a word-only guest read at VDP2 offset 0x004 for profile 6: the
 * one-tick DISP=0 shadow reads 0x000A, the staged word is bus-readable, and a
 * longword read is still refused. */
static int scu_tvstat_read_case(void)
{
    vs_instance *instance = NULL;
    vs_advance_result result;
    uint32_t value = 0;
    const uint16_t known = UINT16_C(0x000e);

    CHECK(scu_make_profile6(&instance));
    CHECK(vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK);
    CHECK(result.fault_kind == VS_GUEST_FAULT_NONE);
    /* TVMD defaults to 0 (DISP=0), so VBLANK reads 1 at line 0: 0x8 | 0x2. */
    CHECK(read_u16_be(instance->vdp2_registers + 0x004U) == UINT16_C(0x000a));

    write_u16_be(instance->vdp2_registers + 0x004U, known);
    CHECK(vs_core_read(instance, UINT32_C(0x25f80004), 2U, &value) == 1);
    CHECK(value == (uint32_t)known);
    CHECK(vs_core_read(instance, UINT32_C(0x25f80004), 4U, &value) == 0);

    /* A guest word write stays refused and leaves the shadow unchanged. */
    CHECK(vs_core_write(instance, UINT32_C(0x25f80004), 2U, UINT32_C(0xffff)) == 0);
    CHECK(read_u16_be(instance->vdp2_registers + 0x004U) == known);

    CHECK(vs_instance_destroy(&instance) == VS_OK);
    return 1;
}

/* SCU-02: an enabled IMS write clears a pending IST bit at the next tick while
 * a masked one maintains it; acceptance clears exactly the taken bit and counts
 * it, leaving a simultaneously pending source pending. */
static int scu_accept_case(void)
{
    vs_instance *instance = NULL;
    const uint64_t vblank_in_tick = (uint64_t)UINT32_C(224) * (uint64_t)VS_SCU_TICKS_PER_LINE;

    CHECK(scu_make_profile6(&instance));

    /* Raise V-Blank-IN (IST bit 0) by reaching the line-224 boundary. */
    for (uint64_t tick = 0; tick <= vblank_in_tick; ++tick) {
        (void)vs_scu_tick(&instance->scu, tick, UINT32_C(1));
    }
    CHECK((instance->scu.ist & (UINT32_C(1) << VS_SCU_SOURCE_VBLANK_IN)) != 0U);

    /* An enabled-source IMS write (bit 0 = 0) clears the pending bit next tick. */
    CHECK(vs_core_write(instance, UINT32_C(0x25fe00a0), 4U, UINT32_C(0x0000bffe)) == 1);
    (void)vs_scu_tick(&instance->scu, vblank_in_tick + 1U, UINT32_C(1));
    CHECK(instance->scu.ims == UINT32_C(0x0000bffe));
    CHECK((instance->scu.ist & (UINT32_C(1) << VS_SCU_SOURCE_VBLANK_IN)) == 0U);

    /* Re-raise the source, then write a masked bit (bit 0 = 1): it is maintained. */
    for (uint64_t tick = vblank_in_tick + 2U; tick <= vblank_in_tick + VS_SCU_TICKS_PER_FRAME;
         ++tick) {
        (void)vs_scu_tick(&instance->scu, tick, UINT32_C(1));
    }
    CHECK((instance->scu.ist & (UINT32_C(1) << VS_SCU_SOURCE_VBLANK_IN)) != 0U);
    CHECK(vs_core_write(instance, UINT32_C(0x25fe00a0), 4U, UINT32_C(0x0000bfff)) == 1);
    (void)vs_scu_tick(&instance->scu, vblank_in_tick + VS_SCU_TICKS_PER_FRAME + 1U, UINT32_C(1));
    CHECK(instance->scu.ims == UINT32_C(0x0000bfff));
    CHECK((instance->scu.ist & (UINT32_C(1) << VS_SCU_SOURCE_VBLANK_IN)) != 0U);

    /* Acceptance clears exactly the taken bit and counts it; a simultaneously
     * pending source survives. */
    instance->scu.ist = (UINT32_C(1) << VS_SCU_SOURCE_VBLANK_IN) |
                        (UINT32_C(1) << VS_SCU_SOURCE_HBLANK_IN);
    vs_scu_accept(&instance->scu, VS_SCU_SOURCE_HBLANK_IN);
    CHECK((instance->scu.ist & (UINT32_C(1) << VS_SCU_SOURCE_HBLANK_IN)) == 0U);
    CHECK((instance->scu.ist & (UINT32_C(1) << VS_SCU_SOURCE_VBLANK_IN)) != 0U);
    CHECK(instance->scu.accepted[VS_SCU_SOURCE_HBLANK_IN] == UINT64_C(1));
    CHECK(instance->scu.accepted[VS_SCU_SOURCE_VBLANK_IN] == UINT64_C(0));

    /* A seam-injected entry after lowering SR is accepted, and accepting the
     * injected source clears only that IST bit. */
    {
        vs_cpu *cpu = &instance->cpus[0];
        const uint32_t vector = UINT32_C(0x42);
        const uint32_t handler = UINT32_C(0x06005000);

        cpu->registers[15] = UINT32_C(0x06003000);
        cpu->sr = UINT32_C(0);
        cpu->vbr = UINT32_C(0x06002000);
        write_u32_be(instance->direct_load_ram +
                         (cpu->vbr + vector * UINT32_C(4) - UINT32_C(0x06000000)),
                     handler);
        CHECK(vs_sh2_enter_interrupt(instance, cpu, UINT32_C(1), vector) ==
              VS_SH2_INTERRUPT_ENTERED);
        instance->scu.ist = (UINT32_C(1) << VS_SCU_SOURCE_HBLANK_IN) |
                            (UINT32_C(1) << VS_SCU_SOURCE_TIMER0);
        vs_scu_accept(&instance->scu, VS_SCU_SOURCE_HBLANK_IN);
        CHECK((instance->scu.ist & (UINT32_C(1) << VS_SCU_SOURCE_HBLANK_IN)) == 0U);
        CHECK((instance->scu.ist & (UINT32_C(1) << VS_SCU_SOURCE_TIMER0)) != 0U);
        CHECK(instance->scu.accepted[VS_SCU_SOURCE_HBLANK_IN] == UINT64_C(2));
    }

    CHECK(vs_instance_destroy(&instance) == VS_OK);
    return 1;
}

/* SCU-03: within one tick H-Blank-IN is processed before the Timer 0 compare,
 * and an IMS write is applied only at the next tick boundary. */
static int scu_ordering_case(void)
{
    vs_instance *instance = NULL;

    CHECK(scu_make_profile6(&instance));
    CHECK(vs_scu_write(&instance->scu, UINT32_C(0x25fe0090), 4U, UINT32_C(1), NULL) ==
          VS_GUEST_FAULT_NONE);
    CHECK(vs_scu_write(&instance->scu, UINT32_C(0x25fe0098), 4U, UINT32_C(1), NULL) ==
          VS_GUEST_FAULT_NONE);

    for (uint64_t tick = 0; tick < UINT64_C(768); ++tick) {
        (void)vs_scu_tick(&instance->scu, tick, UINT32_C(1));
    }
    CHECK((instance->scu.ist & (UINT32_C(1) << VS_SCU_SOURCE_HBLANK_IN)) == 0U);
    CHECK((instance->scu.ist & (UINT32_C(1) << VS_SCU_SOURCE_TIMER0)) == 0U);
    CHECK(instance->scu.timer0_counter == 0);

    (void)vs_scu_tick(&instance->scu, UINT64_C(768), UINT32_C(1));
    CHECK((instance->scu.ist & (UINT32_C(1) << VS_SCU_SOURCE_HBLANK_IN)) != 0U);
    CHECK((instance->scu.ist & (UINT32_C(1) << VS_SCU_SOURCE_TIMER0)) != 0U);
    CHECK(instance->scu.timer0_counter == 1);

    /* An IMS guest write stages; only the next tick boundary commits it. */
    CHECK(vs_instance_reset(instance) == VS_OK);
    CHECK(instance->scu.ims == UINT32_C(0x0000bfff));
    CHECK(vs_core_write(instance, UINT32_C(0x25fe00a0), 4U, UINT32_C(0x0000bffe)) == 1);
    CHECK(instance->scu.ims == UINT32_C(0x0000bfff));
    CHECK(instance->scu.ims_pending == 1);
    (void)vs_scu_tick(&instance->scu, UINT64_C(0), UINT32_C(1));
    CHECK(instance->scu.ims == UINT32_C(0x0000bffe));
    CHECK(instance->scu.ims_pending == 0);

    CHECK(vs_instance_destroy(&instance) == VS_OK);
    return 1;
}

/* Task 1 tracer: one pending profile-6 VBlank-IN source is selected, framed,
 * vectored and entered end-to-end through vs_instance_advance. Proves the
 * stacked frame (SR at SP+4, PC at SP), SR I=level, VBR+4n handler, no delay
 * slot, the IST clear-on-acceptance, and one-tick/zero-instruction accounting. */
static int scu_accept_delivery_case(void)
{
    vs_instance *instance = NULL;
    vs_cpu *cpu;
    vs_advance_result result;
    uint32_t value = 0;
    uint32_t saved_pc;

    CHECK(scu_make_profile6(&instance));
    cpu = &instance->cpus[0];

    /* Handler: MOV #0x11,R0 (word 0xE011 proves non-delayed entry); RTE (0x002B);
     * then NOP (RTE delay slot) and a spare NOP. */
    write_u32_be(instance->direct_load_ram + (UINT32_C(0x06005000) - UINT32_C(0x06000000)),
                 UINT32_C(0xE011002B));
    write_u32_be(instance->direct_load_ram + (UINT32_C(0x06005004) - UINT32_C(0x06000000)),
                 UINT32_C(0x00090009));

    cpu->vbr = UINT32_C(0x06002000);
    write_u32_be(instance->direct_load_ram +
                     (cpu->vbr + UINT32_C(4) * UINT32_C(0x40) - UINT32_C(0x06000000)),
                 UINT32_C(0x06005000));

    cpu->registers[15] = UINT32_C(0x06003000);
    cpu->sr = UINT32_C(0);
    instance->scu.ims = UINT32_C(0x0000BFFE); /* VBlank-IN (bit 0) enabled */
    instance->scu.ist = UINT32_C(0x00000001); /* VBlank-IN pending */
    saved_pc = cpu->pc;
    CHECK(saved_pc == UINT32_C(0x06004000));

    CHECK(vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK);
    CHECK(result.fault_kind == VS_GUEST_FAULT_NONE);
    CHECK(result.consumed_ticks == UINT64_C(1));
    CHECK(result.consumed_instructions == UINT64_C(0));
    CHECK(instance->instructions == UINT64_C(0));

    CHECK(cpu->pc == UINT32_C(0x06005000));   /* VBR + 4*0x40 */
    CHECK(cpu->delay_pending == UINT32_C(0)); /* non-delayed entry */
    CHECK(cpu->registers[15] == UINT32_C(0x06002FF8));
    CHECK(vs_core_read(instance, UINT32_C(0x06002FFC), 4U, &value) == 1);
    CHECK(value == UINT32_C(0)); /* saved SR at SP+4 */
    CHECK(vs_core_read(instance, UINT32_C(0x06002FF8), 4U, &value) == 1);
    CHECK(value == saved_pc); /* saved PC at SP */
    CHECK(((cpu->sr & VS_SH2_SR_I) >> 4U) == UINT32_C(15));
    CHECK((instance->scu.ist & (UINT32_C(1) << VS_SCU_SOURCE_VBLANK_IN)) == 0U);
    CHECK(instance->scu.accepted[VS_SCU_SOURCE_VBLANK_IN] == UINT64_C(1));

    CHECK(vs_instance_destroy(&instance) == VS_OK);
    return 1;
}

/* Per-row level/vector setup: fresh profile-6 instance, VBR at 0x06002000 and
 * four DISTINCT handlers at VBR + 4*(0x40..0x43), SP 0x06003000, SR 0. */
static const uint32_t scu_level_vector_handlers[4] = {
    UINT32_C(0x06005000), UINT32_C(0x06005040),
    UINT32_C(0x06005080), UINT32_C(0x060050C0)
};

static int scu_make_level_vector_instance(vs_instance **out)
{
    vs_cpu *cpu;

    if (!scu_make_profile6(out)) return 0;
    cpu = &(*out)->cpus[0];
    cpu->vbr = UINT32_C(0x06002000);
    for (uint32_t i = 0; i < 4U; ++i) {
        write_u32_be((*out)->direct_load_ram +
                         (cpu->vbr + UINT32_C(4) * (UINT32_C(0x40) + i) -
                          UINT32_C(0x06000000)),
                     scu_level_vector_handlers[i]);
    }
    cpu->registers[15] = UINT32_C(0x06003000);
    cpu->sr = UINT32_C(0);
    return 1;
}

/* Level-vs-SR gate and the source-to-vector map: a source is accepted only when
 * its level exceeds SR I3-I0; each source enters its own VBR + 4n handler and
 * the highest level wins. */
static int scu_level_vector_case(void)
{
    for (uint32_t s = 0U; s < 4U; ++s) {
        const uint32_t level = UINT32_C(15) - s;
        vs_instance *instance = NULL;
        vs_advance_result result;
        uint32_t value = 0;

        /* Gate refuses at level == I: the loaded NOP steps and PC advances. */
        CHECK(scu_make_level_vector_instance(&instance));
        instance->cpus[0].sr = level << 4U;
        instance->scu.ims = UINT32_C(0x0000BFFF) & ~(UINT32_C(1) << s);
        instance->scu.ist = UINT32_C(1) << s;
        CHECK(vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK);
        CHECK(result.fault_kind == VS_GUEST_FAULT_NONE);
        CHECK(instance->cpus[0].pc == UINT32_C(0x06004002));
        CHECK(instance->scu.accepted[s] == UINT64_C(0));
        CHECK((instance->scu.ist & (UINT32_C(1) << s)) != 0U);
        CHECK(vs_instance_destroy(&instance) == VS_OK);

        /* One level lower accepts into this source's distinct handler. */
        CHECK(scu_make_level_vector_instance(&instance));
        instance->cpus[0].sr = (level - UINT32_C(1)) << 4U;
        instance->scu.ims = UINT32_C(0x0000BFFF) & ~(UINT32_C(1) << s);
        instance->scu.ist = UINT32_C(1) << s;
        CHECK(vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK);
        CHECK(result.fault_kind == VS_GUEST_FAULT_NONE);
        CHECK(instance->cpus[0].pc == scu_level_vector_handlers[s]);
        CHECK(instance->scu.accepted[s] == UINT64_C(1));
        CHECK(vs_core_read(instance, UINT32_C(0x06002FF8), 4U, &value) == 1);
        CHECK(value == UINT32_C(0x06004000)); /* saved PC at SP */
        if (s == VS_SCU_SOURCE_HBLANK_IN) {  /* representative SR spot check */
            CHECK(vs_core_read(instance, UINT32_C(0x06002FFC), 4U, &value) == 1);
            CHECK(value == ((level - UINT32_C(1)) << 4U)); /* saved SR at SP+4 */
        }
        CHECK(vs_instance_destroy(&instance) == VS_OK);
    }

    /* All four pending and unmasked at I=0: only VBlank-IN (vector 0x40) enters. */
    {
        vs_instance *instance = NULL;
        vs_advance_result result;

        CHECK(scu_make_level_vector_instance(&instance));
        instance->cpus[0].sr = UINT32_C(0);
        instance->scu.ims = UINT32_C(0x0000BFF0);
        instance->scu.ist = UINT32_C(0x0000000F);
        CHECK(vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK);
        CHECK(result.fault_kind == VS_GUEST_FAULT_NONE);
        CHECK(instance->cpus[0].pc == scu_level_vector_handlers[VS_SCU_SOURCE_VBLANK_IN]);
        CHECK(instance->scu.accepted[VS_SCU_SOURCE_VBLANK_IN] == UINT64_C(1));
        CHECK(instance->scu.accepted[VS_SCU_SOURCE_VBLANK_OUT] == UINT64_C(0));
        CHECK(instance->scu.accepted[VS_SCU_SOURCE_HBLANK_IN] == UINT64_C(0));
        CHECK(instance->scu.accepted[VS_SCU_SOURCE_TIMER0] == UINT64_C(0));
        CHECK(vs_instance_destroy(&instance) == VS_OK);
    }
    return 1;
}

/* RTE reads PC then SR, restores SP and SR, latches the saved PC as a delay
 * target and resumes the exact saved PC after the slot completes. */
static int scu_rte_resume_case(void)
{
    vs_instance *instance = NULL;
    vs_cpu *cpu;
    vs_advance_result result;
    uint32_t saved_pc;

    CHECK(scu_make_profile6(&instance));
    cpu = &instance->cpus[0];
    write_u32_be(instance->direct_load_ram + (UINT32_C(0x06005000) - UINT32_C(0x06000000)),
                 UINT32_C(0xE011002B)); /* MOV #0x11,R0; RTE */
    write_u32_be(instance->direct_load_ram + (UINT32_C(0x06005004) - UINT32_C(0x06000000)),
                 UINT32_C(0x00090009)); /* RTE delay-slot NOP and a spare NOP */
    cpu->vbr = UINT32_C(0x06002000);
    write_u32_be(instance->direct_load_ram +
                     (cpu->vbr + UINT32_C(4) * UINT32_C(0x40) - UINT32_C(0x06000000)),
                 UINT32_C(0x06005000));
    cpu->registers[15] = UINT32_C(0x06003000);
    cpu->sr = UINT32_C(0);
    instance->scu.ims = UINT32_C(0x0000BFFE);
    instance->scu.ist = UINT32_C(0x00000001);
    saved_pc = cpu->pc;
    CHECK(saved_pc == UINT32_C(0x06004000));

    /* Accepted tick: the handler has not stepped yet. */
    CHECK(vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK);
    CHECK(result.fault_kind == VS_GUEST_FAULT_NONE);
    CHECK(cpu->registers[0] != UINT32_C(0x11));
    CHECK(cpu->pc == UINT32_C(0x06005000));

    /* Mask every source so the handler ticks do not re-deliver. */
    instance->scu.ims = UINT32_C(0x0000BFFF);

    /* Handler MOV #0x11,R0 executes. */
    CHECK(vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK);
    CHECK(result.fault_kind == VS_GUEST_FAULT_NONE);
    CHECK(cpu->registers[0] == UINT32_C(0x11));
    CHECK(cpu->pc == UINT32_C(0x06005002));

    /* RTE restores SP/SR and latches the saved PC as the delay target. */
    CHECK(vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK);
    CHECK(result.fault_kind == VS_GUEST_FAULT_NONE);
    CHECK(cpu->delay_pending == UINT32_C(1));
    CHECK(cpu->delay_target == saved_pc);
    CHECK(cpu->registers[15] == UINT32_C(0x06003000));
    CHECK(cpu->sr == UINT32_C(0));

    /* The RTE delay-slot NOP completes to the exact saved PC. */
    CHECK(vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK);
    CHECK(result.fault_kind == VS_GUEST_FAULT_NONE);
    CHECK(cpu->pc == saved_pc);
    CHECK(cpu->delay_pending == UINT32_C(0));

    CHECK(vs_instance_destroy(&instance) == VS_OK);
    return 1;
}

/* INT-04: an accepted tick costs exactly one tick and zero instructions; the
 * next (non-accepted) tick dispatches the handler's first instruction. Accepting
 * one of two pending sources clears only that source's bit, so the simultaneous
 * source survives and the work query reports the production accepted count.
 * With the accepted source left unmasked, the cleared IST bit prevents a second
 * acceptance once RTE restores SR to 0: a no-IST-clear mutant re-enters here. */
static int scu_accounting_ist_case(void)
{
    /* Accounting: acceptance costs one tick and zero instructions; only the
     * non-accepted handler tick increments the instruction counter. */
    {
        vs_instance *instance = NULL;
        vs_cpu *cpu;
        vs_advance_result result;
        uint32_t saved_pc;

        CHECK(scu_make_profile6(&instance));
        cpu = &instance->cpus[0];
        write_u32_be(instance->direct_load_ram + (UINT32_C(0x06005000) - UINT32_C(0x06000000)),
                     UINT32_C(0xE011002B)); /* MOV #0x11,R0; RTE */
        write_u32_be(instance->direct_load_ram + (UINT32_C(0x06005004) - UINT32_C(0x06000000)),
                     UINT32_C(0x00090009)); /* RTE slot NOP and a spare NOP */
        cpu->vbr = UINT32_C(0x06002000);
        write_u32_be(instance->direct_load_ram +
                         (cpu->vbr + UINT32_C(4) * UINT32_C(0x40) - UINT32_C(0x06000000)),
                     UINT32_C(0x06005000));
        cpu->registers[15] = UINT32_C(0x06003000);
        cpu->sr = UINT32_C(0);
        instance->scu.ims = UINT32_C(0x0000BFFE); /* VBlank-IN (bit 0) enabled */
        instance->scu.ist = UINT32_C(0x00000001); /* VBlank-IN pending */
        saved_pc = cpu->pc;
        CHECK(saved_pc == UINT32_C(0x06004000));

        /* Accepted tick: one tick, zero instructions, handler entered. */
        CHECK(vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK);
        CHECK(result.fault_kind == VS_GUEST_FAULT_NONE);
        CHECK(result.consumed_ticks == UINT64_C(1));
        CHECK(result.consumed_instructions == UINT64_C(0));
        CHECK(instance->instructions == UINT64_C(0));
        CHECK(cpu->pc == UINT32_C(0x06005000));

        /* Mask every source, then the handler's first instruction dispatches:
         * the per-call consumed_ticks is still 1 while total_ticks is 2. */
        instance->scu.ims = UINT32_C(0x0000BFFF);
        CHECK(vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK);
        CHECK(result.fault_kind == VS_GUEST_FAULT_NONE);
        CHECK(result.consumed_instructions == UINT64_C(1));
        CHECK(result.consumed_ticks == UINT64_C(1));
        CHECK(result.total_ticks == UINT64_C(2));
        CHECK(instance->instructions == UINT64_C(1));
        CHECK(cpu->registers[0] == UINT32_C(0x11));

        CHECK(vs_instance_destroy(&instance) == VS_OK);
    }

    /* IST clear-one and simultaneous survival: two pending sources, HBlank-IN
     * (level 13) wins over Timer 0 (level 12); only HBlank's bit clears. */
    {
        vs_instance *instance = NULL;
        vs_cpu *cpu;
        vs_advance_result result;
        vs_interrupt_work_info info;

        CHECK(scu_make_profile6(&instance));
        cpu = &instance->cpus[0];
        cpu->vbr = UINT32_C(0x06002000);
        write_u32_be(instance->direct_load_ram +
                         (cpu->vbr + UINT32_C(4) * UINT32_C(0x42) - UINT32_C(0x06000000)),
                     UINT32_C(0x06005000));
        cpu->registers[15] = UINT32_C(0x06003000);
        cpu->sr = UINT32_C(0);
        /* HBlank-IN (bit 2) and Timer 0 (bit 3) enabled; VBlank-IN/OUT masked. */
        instance->scu.ims = UINT32_C(0x0000BFF3);
        instance->scu.ist = (UINT32_C(1) << VS_SCU_SOURCE_HBLANK_IN) |
                            (UINT32_C(1) << VS_SCU_SOURCE_TIMER0);

        CHECK(vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK);
        CHECK(result.fault_kind == VS_GUEST_FAULT_NONE);
        CHECK(instance->scu.accepted[VS_SCU_SOURCE_HBLANK_IN] == UINT64_C(1));
        CHECK(instance->scu.accepted[VS_SCU_SOURCE_TIMER0] == UINT64_C(0));
        CHECK((instance->scu.ist & (UINT32_C(1) << VS_SCU_SOURCE_HBLANK_IN)) == 0U);
        CHECK((instance->scu.ist & (UINT32_C(1) << VS_SCU_SOURCE_TIMER0)) != 0U);
        CHECK(cpu->pc == UINT32_C(0x06005000));

        /* The work query reflects the production accepted count and IST. */
        CHECK(vs_instance_interrupt_work_get(instance, &info) == VS_OK);
        CHECK(info.accepted[VS_SCU_SOURCE_HBLANK_IN] == UINT64_C(1));
        CHECK((info.ist & (UINT32_C(1) << VS_SCU_SOURCE_HBLANK_IN)) == 0U);
        CHECK((info.ist & (UINT32_C(1) << VS_SCU_SOURCE_TIMER0)) != 0U);

        CHECK(vs_instance_destroy(&instance) == VS_OK);
    }

    /* Re-entry prevention on RTE: the accepted HBlank source stays unmasked.
     * MOV then RTE restore SR to 0; the cleared IST bit means no second
     * acceptance, while a no-IST-clear mutant would re-enter after RTE. */
    {
        vs_instance *instance = NULL;
        vs_cpu *cpu;
        vs_advance_result result;
        uint32_t saved_pc;

        CHECK(scu_make_profile6(&instance));
        cpu = &instance->cpus[0];
        write_u32_be(instance->direct_load_ram + (UINT32_C(0x06005000) - UINT32_C(0x06000000)),
                     UINT32_C(0xE011002B)); /* MOV #0x11,R0; RTE */
        write_u32_be(instance->direct_load_ram + (UINT32_C(0x06005004) - UINT32_C(0x06000000)),
                     UINT32_C(0x00090009)); /* RTE slot NOP and a spare NOP */
        cpu->vbr = UINT32_C(0x06002000);
        write_u32_be(instance->direct_load_ram +
                         (cpu->vbr + UINT32_C(4) * UINT32_C(0x42) - UINT32_C(0x06000000)),
                     UINT32_C(0x06005000));
        cpu->registers[15] = UINT32_C(0x06003000);
        cpu->sr = UINT32_C(0);
        instance->scu.ims = UINT32_C(0x0000BFFB); /* HBlank-IN enabled, unmasked */
        instance->scu.ist = UINT32_C(1) << VS_SCU_SOURCE_HBLANK_IN;
        saved_pc = cpu->pc;
        CHECK(saved_pc == UINT32_C(0x06004000));

        /* Accepted tick: HBlank accepted and its IST bit cleared. */
        CHECK(vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK);
        CHECK(result.fault_kind == VS_GUEST_FAULT_NONE);
        CHECK(instance->scu.accepted[VS_SCU_SOURCE_HBLANK_IN] == UINT64_C(1));
        CHECK((instance->scu.ist & (UINT32_C(1) << VS_SCU_SOURCE_HBLANK_IN)) == 0U);
        CHECK(cpu->pc == UINT32_C(0x06005000));

        /* Handler MOV executes (SR still I=13 blocks the level-13 source). */
        CHECK(vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK);
        CHECK(result.fault_kind == VS_GUEST_FAULT_NONE);
        CHECK(cpu->registers[0] == UINT32_C(0x11));
        CHECK(cpu->pc == UINT32_C(0x06005002));
        CHECK(instance->scu.accepted[VS_SCU_SOURCE_HBLANK_IN] == UINT64_C(1));

        /* RTE restores SR=0 and latches the saved PC as the delay target. */
        CHECK(vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK);
        CHECK(result.fault_kind == VS_GUEST_FAULT_NONE);
        CHECK(cpu->delay_pending == UINT32_C(1));
        CHECK(cpu->delay_target == saved_pc);
        CHECK(cpu->sr == UINT32_C(0));

        /* The RTE delay-slot NOP completes to the exact saved PC. */
        CHECK(vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK);
        CHECK(result.fault_kind == VS_GUEST_FAULT_NONE);
        CHECK(cpu->pc == saved_pc);
        CHECK(cpu->delay_pending == UINT32_C(0));

        /* One more tick with SR=0 and the source still unmasked: no re-entry,
         * so the accepted count stays 1 (a no-IST-clear mutant doubles it). */
        CHECK(vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK);
        CHECK(result.fault_kind == VS_GUEST_FAULT_NONE);
        CHECK(instance->scu.accepted[VS_SCU_SOURCE_HBLANK_IN] == UINT64_C(1));
        CHECK(cpu->pc == saved_pc + UINT32_C(2));

        CHECK(vs_instance_destroy(&instance) == VS_OK);
    }
    return 1;
}

/* Shared inhibit-row setup: profile-6 guest with the inhibit form at INH and a
 * NOP at INH+2, HBlank-IN (level 13, vector 0x42) pending and unmasked, a
 * handler at VBR + 4*0x42, SP 0x06003000 and the given SR. The inhibit flag is
 * pre-set so the pending source is not accepted on the form-execution tick. */
static int scu_make_inhibit_instance(vs_instance **out, uint16_t opcode, uint32_t sr)
{
    vs_cpu *cpu;

    if (!scu_make_profile6(out)) return 0;
    cpu = &(*out)->cpus[0];
    cpu->vbr = UINT32_C(0x06002000);
    write_u32_be((*out)->direct_load_ram +
                     (cpu->vbr + UINT32_C(4) * UINT32_C(0x42) - UINT32_C(0x06000000)),
                 SCU_INH_HANDLER);
    cpu->registers[15] = UINT32_C(0x06003000);
    cpu->sr = sr;
    /* The inhibit form at INH, then a NOP successor at INH+2. */
    write_u32_be((*out)->direct_load_ram + (SCU_INH - UINT32_C(0x06000000)),
                 ((uint32_t)opcode << 16U) | UINT32_C(0x0009));
    cpu->pc = SCU_INH;
    (*out)->scu.ims = UINT32_C(0x0000BFFB); /* HBlank-IN (bit 2) enabled */
    (*out)->scu.ist = UINT32_C(1) << VS_SCU_SOURCE_HBLANK_IN;
    /* Establish the inhibit state before the first tick so the pending HBlank
     * source cannot be accepted on tick 0, before the form executes. */
    cpu->interrupt_inhibit_next = UINT32_C(1);
    return 1;
}

/* INT-02: a delayed-branch delay slot and the eight LDC/STC/LDS/STS families
 * suppress production acceptance on the form/slot tick, then the next eligible
 * instruction accepts the still-pending source. */
static int scu_inhibit_slot_case(void)
{
    /* Delayed branch: BRA 0xA001 targets INH+6 with the slot NOP at INH+2. */
    {
        vs_instance *instance = NULL;
        vs_cpu *cpu;
        vs_advance_result result;
        uint32_t value = 0;

        CHECK(scu_make_inhibit_instance(&instance, UINT16_C(0xA001), UINT32_C(0)));
        cpu = &instance->cpus[0];

        /* Tick 1: BRA executes, latches the slot and holds the inhibit; the
         * pending source is not accepted in the branch tick. */
        CHECK(vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK);
        CHECK(result.fault_kind == VS_GUEST_FAULT_NONE);
        CHECK(cpu->pc == SCU_INH + UINT32_C(2));
        CHECK(instance->scu.accepted[VS_SCU_SOURCE_HBLANK_IN] == UINT64_C(0));
        CHECK(cpu->interrupt_inhibit_next == UINT32_C(1));
        CHECK(cpu->delay_pending == UINT32_C(1));

        /* Tick 2: the delay-slot NOP executes; no accept in the slot, and the
         * flag clears as the slot completes. */
        CHECK(vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK);
        CHECK(result.fault_kind == VS_GUEST_FAULT_NONE);
        CHECK(cpu->pc == SCU_INH + UINT32_C(6));
        CHECK(cpu->interrupt_inhibit_next == UINT32_C(0));
        CHECK(cpu->delay_pending == UINT32_C(0));
        CHECK(instance->scu.accepted[VS_SCU_SOURCE_HBLANK_IN] == UINT64_C(0));

        /* Tick 3: the next eligible instruction accepts; saved PC is INH+6. */
        CHECK(vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK);
        CHECK(result.fault_kind == VS_GUEST_FAULT_NONE);
        CHECK(cpu->pc == SCU_INH_HANDLER);
        CHECK(instance->scu.accepted[VS_SCU_SOURCE_HBLANK_IN] == UINT64_C(1));
        CHECK(vs_core_read(instance, UINT32_C(0x06002FF8), 4U, &value) == 1);
        CHECK(value == SCU_INH + UINT32_C(6));

        CHECK(vs_instance_destroy(&instance) == VS_OK);
    }

    /* The eight special-register form families: no delay slot, but the form
     * inhibits the following instruction. Loads read the worked WorkRAM slot;
     * stores pre-decrement into it; register forms use R1 = 0. */
    {
        static const struct {
            uint16_t opcode;
            uint32_t r1;
            int reads_memory;
        } table[] = {
            {UINT16_C(0x410E), UINT32_C(0), 0},           /* LDC R1,SR */
            {UINT16_C(0x4107), SCU_INH_MEMORY, 1},        /* LDC.L @R1+,SR */
            {UINT16_C(0x0102), UINT32_C(0), 0},           /* STC SR,R1 */
            {UINT16_C(0x4103), SCU_INH_MEMORY + UINT32_C(4), 0}, /* STC.L SR,@-R1 */
            {UINT16_C(0x410A), UINT32_C(0), 0},           /* LDS R1,MACH */
            {UINT16_C(0x4106), SCU_INH_MEMORY, 1},        /* LDS.L @R1+,MACH */
            {UINT16_C(0x010A), UINT32_C(0), 0},           /* STS MACH,R1 */
            {UINT16_C(0x4102), SCU_INH_MEMORY + UINT32_C(4), 0} /* STS.L MACH,@-R1 */
        };

        for (size_t row = 0; row < sizeof table / sizeof table[0]; ++row) {
            vs_instance *instance = NULL;
            vs_cpu *cpu;
            vs_advance_result result;

            CHECK(scu_make_inhibit_instance(&instance, table[row].opcode, UINT32_C(0)));
            cpu = &instance->cpus[0];
            cpu->registers[1] = table[row].r1;
            if (table[row].reads_memory) {
                write_u32_be(instance->direct_load_ram +
                                 (SCU_INH_MEMORY - UINT32_C(0x06000000)),
                             UINT32_C(0x00000032));
            }

            /* Tick 1: the form executes with no delay slot; inhibit held; no
             * acceptance on the form tick. */
            CHECK(vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK);
            CHECK(result.fault_kind == VS_GUEST_FAULT_NONE);
            CHECK(cpu->interrupt_inhibit_next == UINT32_C(1));
            CHECK(cpu->delay_pending == UINT32_C(0));
            CHECK(cpu->pc == SCU_INH + UINT32_C(2));
            CHECK(instance->scu.accepted[VS_SCU_SOURCE_HBLANK_IN] == UINT64_C(0));

            /* Tick 2: the NOP successor clears the inhibit; still no accept. */
            CHECK(vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK);
            CHECK(result.fault_kind == VS_GUEST_FAULT_NONE);
            CHECK(cpu->interrupt_inhibit_next == UINT32_C(0));
            CHECK(cpu->pc == SCU_INH + UINT32_C(4));
            CHECK(instance->scu.accepted[VS_SCU_SOURCE_HBLANK_IN] == UINT64_C(0));

            /* Tick 3: the next eligible instruction accepts. */
            CHECK(vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK);
            CHECK(result.fault_kind == VS_GUEST_FAULT_NONE);
            CHECK(cpu->pc == SCU_INH_HANDLER);
            CHECK(instance->scu.accepted[VS_SCU_SOURCE_HBLANK_IN] == UINT64_C(1));

            CHECK(vs_instance_destroy(&instance) == VS_OK);
        }
    }
    return 1;
}

/* INT-02: a not-taken BT/S or BF/S latches no architectural delay slot but
 * still inhibits the following instruction; the NOP successor clears the flag
 * and the next eligible instruction accepts the pending source. */
static int scu_notaken_conditional_case(void)
{
    static const struct {
        uint16_t opcode;
        uint32_t sr;
    } table[] = {
        {UINT16_C(0x8D1E), UINT32_C(0x00000032)}, /* BT/S, T=0: not taken */
        {UINT16_C(0x8F1E), UINT32_C(0x00000033)}  /* BF/S, T=1: not taken */
    };

    for (size_t row = 0; row < sizeof table / sizeof table[0]; ++row) {
        vs_instance *instance = NULL;
        vs_cpu *cpu;
        vs_advance_result result;
        uint32_t value = 0;

        CHECK(scu_make_inhibit_instance(&instance, table[row].opcode, table[row].sr));
        cpu = &instance->cpus[0];

        /* Tick 1: the branch is not taken, so no slot is latched, but the
         * following instruction is still inhibited and nothing is accepted. */
        CHECK(vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK);
        CHECK(result.fault_kind == VS_GUEST_FAULT_NONE);
        CHECK(cpu->delay_pending == UINT32_C(0));
        CHECK(cpu->interrupt_inhibit_next == UINT32_C(1));
        CHECK(cpu->pc == SCU_INH + UINT32_C(2));
        CHECK(instance->scu.accepted[VS_SCU_SOURCE_HBLANK_IN] == UINT64_C(0));

        /* Tick 2: the NOP at INH+2 clears the inhibit; still no accept. */
        CHECK(vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK);
        CHECK(result.fault_kind == VS_GUEST_FAULT_NONE);
        CHECK(cpu->interrupt_inhibit_next == UINT32_C(0));
        CHECK(cpu->pc == SCU_INH + UINT32_C(4));
        CHECK(instance->scu.accepted[VS_SCU_SOURCE_HBLANK_IN] == UINT64_C(0));

        /* Tick 3: the next eligible instruction accepts; saved PC is INH+4. */
        CHECK(vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK);
        CHECK(result.fault_kind == VS_GUEST_FAULT_NONE);
        CHECK(cpu->pc == SCU_INH_HANDLER);
        CHECK(instance->scu.accepted[VS_SCU_SOURCE_HBLANK_IN] == UINT64_C(1));
        CHECK(vs_core_read(instance, UINT32_C(0x06002FF8), 4U, &value) == 1);
        CHECK(value == SCU_INH + UINT32_C(4));

        CHECK(vs_instance_destroy(&instance) == VS_OK);
    }
    return 1;
}

/* Frame-scoped wake predicate: mask 15 is terminal at every phase; mask 0
 * returns the highest source pending now or reachable later this frame; a
 * masked source, VBlank-IN after line 224, the last HBlank and an unreachable
 * or disabled Timer 0 all fail to wake. Uses a fresh stack vs_scu, not an
 * instance, because the predicate is a pure read. */
static void scu_wakeable_set(vs_scu *s, uint32_t phase, uint32_t ims, uint32_t ist,
                             uint32_t t0c, uint32_t t1md, uint32_t counter)
{
    (void)memset(s, 0, sizeof *s);
    s->last_line = phase / VS_SCU_TICKS_PER_LINE;
    s->last_tick_in_line = phase % VS_SCU_TICKS_PER_LINE;
    s->ims = ims;
    s->ist = ist;
    s->t0c = t0c;
    s->t1md = t1md;
    s->timer0_counter = counter;
}

static int scu_wakeable_predicate_case(void)
{
    static const uint32_t phases[] = {
        UINT32_C(0), UINT32_C(768), UINT32_C(229376), UINT32_C(229377),
        UINT32_C(269056), UINT32_C(269057), UINT32_C(269311)
    };
    static const uint32_t mask0_expected[] = {
        UINT32_C(15), UINT32_C(15), UINT32_C(14), UINT32_C(14),
        UINT32_C(14), UINT32_C(14), UINT32_C(14)
    };
    vs_scu s;

    CHECK(vs_scu_wakeable_level(NULL, UINT32_C(0)) == UINT32_C(0));
    for (size_t i = 0; i < sizeof phases / sizeof phases[0]; ++i) {
        /* All sources enabled, nothing pending, Timer 0 disabled. */
        scu_wakeable_set(&s, phases[i], UINT32_C(0x0000BFF0), UINT32_C(0),
                         UINT32_C(0), UINT32_C(0), UINT32_C(0));
        CHECK(vs_scu_wakeable_level(&s, UINT32_C(0)) == mask0_expected[i]);
        CHECK(vs_scu_wakeable_level(&s, UINT32_C(15)) == UINT32_C(0));
    }

    /* Masked source: VBlank-IN masked at phase 0 falls through to VBlank-OUT. */
    scu_wakeable_set(&s, UINT32_C(0), UINT32_C(0x0000BFF1), UINT32_C(0),
                     UINT32_C(0), UINT32_C(0), UINT32_C(0));
    CHECK(vs_scu_wakeable_level(&s, UINT32_C(0)) == UINT32_C(14));

    /* Pending now beats future: VBlank-IN pending at its own phase. */
    scu_wakeable_set(&s, UINT32_C(229376), UINT32_C(0x0000BFF0),
                     UINT32_C(1) << VS_SCU_SOURCE_VBLANK_IN,
                     UINT32_C(0), UINT32_C(0), UINT32_C(0));
    CHECK(vs_scu_wakeable_level(&s, UINT32_C(0)) == UINT32_C(15));

    /* Only Timer 0 enabled, TENB off: never wakeable. */
    scu_wakeable_set(&s, UINT32_C(0), UINT32_C(0x0000BFF7), UINT32_C(0),
                     UINT32_C(1), UINT32_C(0), UINT32_C(0));
    CHECK(vs_scu_wakeable_level(&s, UINT32_C(0)) == UINT32_C(0));

    /* Only Timer 0 enabled, TENB on, T0C 1 reachable from counter 0. */
    scu_wakeable_set(&s, UINT32_C(0), UINT32_C(0x0000BFF7), UINT32_C(0),
                     UINT32_C(1), UINT32_C(1), UINT32_C(0));
    CHECK(vs_scu_wakeable_level(&s, UINT32_C(0)) == UINT32_C(12));

    /* T0C == 0 fires at the VBlank-OUT boundary: wakeable with TENB on. */
    scu_wakeable_set(&s, UINT32_C(0), UINT32_C(0x0000BFF7), UINT32_C(0),
                     UINT32_C(0), UINT32_C(1), UINT32_C(0));
    CHECK(vs_scu_wakeable_level(&s, UINT32_C(0)) == UINT32_C(12));

    /* The upper reachable bound T0C == counter + remaining (263 at phase 0). */
    scu_wakeable_set(&s, UINT32_C(0), UINT32_C(0x0000BFF7), UINT32_C(0),
                     UINT32_C(263), UINT32_C(1), UINT32_C(0));
    CHECK(vs_scu_wakeable_level(&s, UINT32_C(0)) == UINT32_C(12));

    /* T0C 264 is beyond counter + remaining (263) and unreachable. */
    scu_wakeable_set(&s, UINT32_C(0), UINT32_C(0x0000BFF7), UINT32_C(0),
                     UINT32_C(264), UINT32_C(1), UINT32_C(0));
    CHECK(vs_scu_wakeable_level(&s, UINT32_C(0)) == UINT32_C(0));

    /* Mask 0, late frame, only VBlank-OUT enabled: closing boundary is 14. */
    scu_wakeable_set(&s, UINT32_C(269311), UINT32_C(0x0000BFFD), UINT32_C(0),
                     UINT32_C(0), UINT32_C(0), UINT32_C(0));
    CHECK(vs_scu_wakeable_level(&s, UINT32_C(0)) == UINT32_C(14));

    /* Last HBlank phase with only HBlank enabled: no future HBlank remains. */
    scu_wakeable_set(&s, UINT32_C(269056), UINT32_C(0x0000BFFB), UINT32_C(0),
                     UINT32_C(0), UINT32_C(0), UINT32_C(0));
    CHECK(vs_scu_wakeable_level(&s, UINT32_C(0)) == UINT32_C(0));

    return 1;
}

/* Shared SLEEP/wake guest: SLEEP; LDC R0,SR; BRA back; NOP at 0x06004000, a
 * counting handler at 0x06002108 reachable through any of the four vector
 * slots, VBR 0x06000000, SP 0x06003000, R0 0, R3 0x06000200 and SR 0. The
 * handler increments the longword at 0x06000200 and returns. */
static int scu_make_sleep_instance(vs_instance **out)
{
    vs_cpu *cpu;

    if (!scu_make_profile6(out)) return 0;
    cpu = &(*out)->cpus[0];
    write_u32_be((*out)->direct_load_ram + (UINT32_C(0x06004000) - UINT32_C(0x06000000)),
                 UINT32_C(0x001B400E)); /* SLEEP; LDC R0,SR */
    write_u32_be((*out)->direct_load_ram + (UINT32_C(0x06004004) - UINT32_C(0x06000000)),
                 UINT32_C(0xAFFC0009)); /* BRA back; NOP slot */
    write_u32_be((*out)->direct_load_ram + (UINT32_C(0x06002108) - UINT32_C(0x06000000)),
                 UINT32_C(0x62327201)); /* MOV.L @R3,R2; ADD #1,R2 */
    write_u32_be((*out)->direct_load_ram + (UINT32_C(0x0600210C) - UINT32_C(0x06000000)),
                 UINT32_C(0x2322002B)); /* MOV.L R2,@R3; RTE */
    write_u32_be((*out)->direct_load_ram + (UINT32_C(0x06002110) - UINT32_C(0x06000000)),
                 UINT32_C(0x00090000)); /* RTE delay-slot NOP */
    /* VBR 0x06000000 keeps the vector slots at 0x06000100..0x0600010C, clear
     * of the handler code at 0x06002108. */
    cpu->vbr = UINT32_C(0x06000000);
    for (uint32_t i = 0; i < 4U; ++i) {
        write_u32_be((*out)->direct_load_ram +
                         (cpu->vbr + UINT32_C(4) * (UINT32_C(0x40) + i) -
                          UINT32_C(0x06000000)),
                     UINT32_C(0x06002108));
    }
    cpu->registers[0] = UINT32_C(0);
    cpu->registers[3] = UINT32_C(0x06000200);
    cpu->registers[15] = UINT32_C(0x06003000);
    cpu->sr = UINT32_C(0);
    return 1;
}

/* Task 1 tracer + Task 2 accounting: a mask-0 sleeping profile-6 CPU wakes at
 * the next eligible source through the production tick loop. The SLEEP tick
 * executes and advances PC to the instruction after SLEEP; the CPU then waits
 * through ticks 1..767 until the tick-768 HBlank-IN source enters. The entry
 * costs one tick and zero instructions, clears waiting_for_interrupt, saves
 * SLEEP+2 at SP and clears the HBlank-IN IST bit on acceptance. sleep_ticks
 * counts only the pure waiting ticks, giving the disjoint invariant. */
static int scu_sleep_wake_case(void)
{
    vs_instance *instance = NULL;
    vs_cpu *cpu;
    vs_advance_result result;

    CHECK(scu_make_sleep_instance(&instance));
    cpu = &instance->cpus[0];
    instance->scu.ims = UINT32_C(0x0000BFFB); /* only HBlank-IN (bit 2) enabled */

    /* Tick 0: SLEEP executes; no source is pending yet. */
    CHECK(vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK);
    CHECK(result.fault_kind == VS_GUEST_FAULT_NONE);
    CHECK(cpu->waiting_for_interrupt == UINT32_C(1));
    CHECK(cpu->pc == UINT32_C(0x06004002));
    CHECK(instance->scu.sleep_ticks == UINT64_C(0)); /* SLEEP tick is not sleep */

    /* Ticks 1..767: the CPU stays waiting while the raster advances. */
    CHECK(vs_instance_advance(instance, UINT64_C(767), &result) == VS_OK);
    CHECK(result.fault_kind == VS_GUEST_FAULT_NONE);
    CHECK(cpu->waiting_for_interrupt == UINT32_C(1));
    CHECK(instance->diagnostic_ticks == UINT64_C(768));
    CHECK(instance->scu.sleep_ticks == UINT64_C(767));

    /* Tick 768: HBlank-IN wakes the CPU; one tick, zero instructions, and the
     * entry tick is not a sleep tick. */
    CHECK(vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK);
    CHECK(result.fault_kind == VS_GUEST_FAULT_NONE);
    CHECK(result.consumed_ticks == UINT64_C(1));
    CHECK(result.consumed_instructions == UINT64_C(0));
    CHECK(cpu->waiting_for_interrupt == UINT32_C(0));
    CHECK(cpu->pc == UINT32_C(0x06002108));
    CHECK(cpu->delay_pending == UINT32_C(0));
    CHECK(instance->scu.accepted[VS_SCU_SOURCE_HBLANK_IN] == UINT64_C(1));
    CHECK((instance->scu.ist & (UINT32_C(1) << VS_SCU_SOURCE_HBLANK_IN)) == 0U);
    CHECK(instance->scu.sleep_ticks == UINT64_C(767));

    /* Disjoint partition: consumed ticks = instruction ticks + accepted entry
     * ticks + sleep ticks. */
    CHECK(instance->diagnostic_ticks ==
          instance->instructions +
              instance->scu.accepted[0] + instance->scu.accepted[1] +
              instance->scu.accepted[2] + instance->scu.accepted[3] +
              instance->scu.sleep_ticks);

    /* The work query reports the same sleep count. */
    {
        vs_interrupt_work_info info;
        CHECK(vs_instance_interrupt_work_get(instance, &info) == VS_OK);
        CHECK(info.sleep_ticks == instance->scu.sleep_ticks);
    }

    /* Saved frame: PC (SLEEP+2) at SP, SR at SP+4. */
    {
        uint32_t value = 0;
        CHECK(vs_core_read(instance, UINT32_C(0x06002FF8), 4U, &value) == 1);
        CHECK(value == UINT32_C(0x06004002));
        CHECK(vs_core_read(instance, UINT32_C(0x06002FFC), 4U, &value) == 1);
        CHECK(value == UINT32_C(0));
    }

    CHECK(vs_instance_destroy(&instance) == VS_OK);
    return 1;
}

/* A terminal sleep wakes nothing: mask 15 with every source enabled, and mask 0
 * with every source masked, both stop WAITING after the SLEEP tick with
 * sleep_ticks 0; a later call consumes 0 and stays waiting. */
static int scu_terminal_sleep_case(void)
{
    /* Mask 15: no level exceeds SR I3-I0. */
    {
        vs_instance *instance = NULL;
        vs_cpu *cpu;
        vs_advance_result result;

        CHECK(scu_make_sleep_instance(&instance));
        cpu = &instance->cpus[0];
        cpu->sr = UINT32_C(0x000000F0);            /* SR I = 15 */
        instance->scu.ims = UINT32_C(0x0000BFF0);  /* all sources enabled */
        CHECK(vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK);
        CHECK(result.fault_kind == VS_GUEST_FAULT_NONE);
        CHECK(result.stop_reason == VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT);
        CHECK(result.consumed_ticks == UINT64_C(1));
        CHECK(cpu->waiting_for_interrupt == UINT32_C(1));
        CHECK(instance->scu.sleep_ticks == UINT64_C(0));

        /* A later call consumes nothing and stays waiting. */
        CHECK(vs_instance_advance(instance, UINT64_C(10), &result) == VS_OK);
        CHECK(result.stop_reason == VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT);
        CHECK(result.consumed_ticks == UINT64_C(0));
        CHECK(cpu->waiting_for_interrupt == UINT32_C(1));
        CHECK(vs_instance_destroy(&instance) == VS_OK);
    }

    /* Mask 0 but every source masked: a masked source does not wake. */
    {
        vs_instance *instance = NULL;
        vs_cpu *cpu;
        vs_advance_result result;

        CHECK(scu_make_sleep_instance(&instance));
        cpu = &instance->cpus[0];
        cpu->sr = UINT32_C(0);
        instance->scu.ims = UINT32_C(0x0000BFFF); /* all sources masked */
        CHECK(vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK);
        CHECK(result.fault_kind == VS_GUEST_FAULT_NONE);
        CHECK(result.stop_reason == VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT);
        CHECK(result.consumed_ticks == UINT64_C(1));
        CHECK(cpu->waiting_for_interrupt == UINT32_C(1));
        CHECK(instance->scu.sleep_ticks == UINT64_C(0));
        CHECK(vs_instance_destroy(&instance) == VS_OK);
    }
    return 1;
}

/* Timer 0 is the only enabled source: TENB=1 and T0C=1 wake at the tick-768
 * HBlank (the counter's first increment) with saved PC SLEEP+2. TENB=0 and
 * T0C=264 are both terminal because the source can never occur. */
static int scu_timer0_wake_case(void)
{
    /* TENB=1, T0C=1: wake at the tick-768 HBlank via Timer 0. */
    {
        vs_instance *instance = NULL;
        vs_cpu *cpu;
        vs_advance_result result;

        CHECK(scu_make_sleep_instance(&instance));
        cpu = &instance->cpus[0];
        instance->scu.ims = UINT32_C(0x0000BFF7); /* only Timer 0 enabled */
        instance->scu.t0c = UINT32_C(1);
        instance->scu.t1md = UINT32_C(1);          /* TENB */

        CHECK(vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK);
        CHECK(result.fault_kind == VS_GUEST_FAULT_NONE);
        CHECK(cpu->waiting_for_interrupt == UINT32_C(1));
        CHECK(vs_instance_advance(instance, UINT64_C(767), &result) == VS_OK);
        CHECK(cpu->waiting_for_interrupt == UINT32_C(1));
        CHECK(instance->diagnostic_ticks == UINT64_C(768));

        CHECK(vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK);
        CHECK(result.fault_kind == VS_GUEST_FAULT_NONE);
        CHECK(result.consumed_instructions == UINT64_C(0));
        CHECK(cpu->waiting_for_interrupt == UINT32_C(0));
        CHECK(cpu->pc == UINT32_C(0x06002108));
        CHECK(instance->scu.accepted[VS_SCU_SOURCE_TIMER0] == UINT64_C(1));
        {
            uint32_t value = 0;
            CHECK(vs_core_read(instance, UINT32_C(0x06002FF8), 4U, &value) == 1);
            CHECK(value == UINT32_C(0x06004002)); /* saved PC = SLEEP + 2 */
        }
        CHECK(vs_instance_destroy(&instance) == VS_OK);
    }

    /* TENB=0: Timer 0 never fires, so the sleep is terminal. */
    {
        vs_instance *instance = NULL;
        vs_cpu *cpu;
        vs_advance_result result;

        CHECK(scu_make_sleep_instance(&instance));
        cpu = &instance->cpus[0];
        instance->scu.ims = UINT32_C(0x0000BFF7);
        instance->scu.t0c = UINT32_C(1);
        instance->scu.t1md = UINT32_C(0); /* TENB off */
        CHECK(vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK);
        CHECK(result.fault_kind == VS_GUEST_FAULT_NONE);
        CHECK(result.stop_reason == VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT);
        CHECK(cpu->waiting_for_interrupt == UINT32_C(1));
        CHECK(instance->scu.sleep_ticks == UINT64_C(0));
        CHECK(vs_instance_destroy(&instance) == VS_OK);
    }

    /* T0C=264 is beyond counter + remaining (263): unreachable, terminal. */
    {
        vs_instance *instance = NULL;
        vs_cpu *cpu;
        vs_advance_result result;

        CHECK(scu_make_sleep_instance(&instance));
        cpu = &instance->cpus[0];
        instance->scu.ims = UINT32_C(0x0000BFF7);
        instance->scu.t0c = UINT32_C(264);
        instance->scu.t1md = UINT32_C(1);
        CHECK(vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK);
        CHECK(result.fault_kind == VS_GUEST_FAULT_NONE);
        CHECK(result.stop_reason == VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT);
        CHECK(cpu->waiting_for_interrupt == UINT32_C(1));
        CHECK(instance->scu.sleep_ticks == UINT64_C(0));
        CHECK(vs_instance_destroy(&instance) == VS_OK);
    }
    return 1;
}

/* The budget ends before the next source: BUDGET_EXHAUSTED with 99 sleep ticks
 * (100 consumed ticks minus the SLEEP instruction tick) and the CPU still
 * waiting. */
static int scu_budget_sleep_case(void)
{
    vs_instance *instance = NULL;
    vs_cpu *cpu;
    vs_advance_result result;

    CHECK(scu_make_sleep_instance(&instance));
    cpu = &instance->cpus[0];
    instance->scu.ims = UINT32_C(0x0000BFFB); /* HBlank-IN at tick 768 */

    CHECK(vs_instance_advance(instance, UINT64_C(100), &result) == VS_OK);
    CHECK(result.fault_kind == VS_GUEST_FAULT_NONE);
    CHECK(result.stop_reason == VS_ADVANCE_STOP_BUDGET_EXHAUSTED);
    CHECK(result.consumed_ticks == UINT64_C(100));
    CHECK(instance->diagnostic_ticks == UINT64_C(100));
    CHECK(instance->scu.sleep_ticks == UINT64_C(99));
    CHECK(cpu->waiting_for_interrupt == UINT32_C(1));

    CHECK(vs_instance_destroy(&instance) == VS_OK);
    return 1;
}

/* Deterministic FNV-1a 64 over the 1 MiB WorkRAM-H backing, so the partition
 * comparison hashes guest memory without a struct memcmp. */
static uint64_t scu_partition_ram_hash(const uint8_t *bytes, size_t size)
{
    uint64_t hash = UINT64_C(14695981039346656037);
    for (size_t i = 0; i < size; ++i) {
        hash ^= (uint64_t)bytes[i];
        hash *= UINT64_C(1099511628211);
    }
    return hash;
}

/* Cumulative state vector compared across chunked schedules. The CPU is copied
 * whole (every field is uint32_t, so memcmp is defined); the SCU fields are
 * compared field by field because that struct has padding. */
typedef struct {
    vs_cpu cpu;
    uint64_t ram_hash;
    uint32_t ims, ist, pending_ims, ims_pending;
    uint32_t t0c, t1md, timer0_counter;
    uint64_t raised[4], accepted[4], sleep_ticks;
    uint32_t last_line, last_tick_in_line;
    uint64_t diagnostic_ticks, instructions;
    uint64_t total_ticks, total_instructions;
    vs_advance_stop_reason stop_reason;
    vs_guest_fault_kind fault_kind;
} scu_partition_state;

static void scu_partition_capture(const vs_instance *m, const vs_advance_result *last,
                                  scu_partition_state *out)
{
    out->cpu = m->cpus[0];
    out->ram_hash = scu_partition_ram_hash(m->direct_load_ram, sizeof m->direct_load_ram);
    out->ims = m->scu.ims;
    out->ist = m->scu.ist;
    out->pending_ims = m->scu.pending_ims;
    out->ims_pending = m->scu.ims_pending;
    out->t0c = m->scu.t0c;
    out->t1md = m->scu.t1md;
    out->timer0_counter = m->scu.timer0_counter;
    for (uint32_t i = 0; i < 4U; ++i) {
        out->raised[i] = m->scu.raised[i];
        out->accepted[i] = m->scu.accepted[i];
    }
    out->sleep_ticks = m->scu.sleep_ticks;
    out->last_line = m->scu.last_line;
    out->last_tick_in_line = m->scu.last_tick_in_line;
    out->diagnostic_ticks = m->diagnostic_ticks;
    out->instructions = m->instructions;
    out->total_ticks = last->total_ticks;
    out->total_instructions = last->total_instructions;
    out->stop_reason = last->stop_reason;
    out->fault_kind = last->fault_kind;
}

static int scu_partition_equal(const scu_partition_state *a, const scu_partition_state *b)
{
    if (memcmp(&a->cpu, &b->cpu, sizeof a->cpu) != 0) return 0;
    if (a->ram_hash != b->ram_hash) return 0;
    if (a->ims != b->ims || a->ist != b->ist || a->pending_ims != b->pending_ims ||
        a->ims_pending != b->ims_pending || a->t0c != b->t0c || a->t1md != b->t1md ||
        a->timer0_counter != b->timer0_counter || a->sleep_ticks != b->sleep_ticks ||
        a->last_line != b->last_line || a->last_tick_in_line != b->last_tick_in_line) {
        return 0;
    }
    for (uint32_t i = 0; i < 4U; ++i) {
        if (a->raised[i] != b->raised[i] || a->accepted[i] != b->accepted[i]) return 0;
    }
    return a->diagnostic_ticks == b->diagnostic_ticks &&
           a->instructions == b->instructions &&
           a->total_ticks == b->total_ticks &&
           a->total_instructions == b->total_instructions &&
           a->stop_reason == b->stop_reason && a->fault_kind == b->fault_kind;
}

/* Advance in chunks no larger than `chunk`, forcing a call boundary at every
 * cut tick. Returns 1 when the drive finished or stopped on a non-budget
 * reason, 0 on an SDK error. The caller compares cumulative state, not the
 * per-call consumed ticks, because the start-of-advance terminal check can stop
 * a call that begins exactly at a boundary with zero consumed. */
static int scu_drive_schedule(vs_instance *m, uint32_t chunk, const uint64_t *cuts,
                              size_t cut_count, uint64_t total, vs_advance_result *last)
{
    for (size_t i = 0; i < cut_count; ++i) {
        while (m->diagnostic_ticks < cuts[i]) {
            uint64_t step = cuts[i] - m->diagnostic_ticks;
            if (step > chunk) step = chunk;
            if (vs_instance_advance(m, step, last) != VS_OK) return 0;
            if (last->stop_reason != VS_ADVANCE_STOP_BUDGET_EXHAUSTED) return 1;
        }
    }
    while (m->diagnostic_ticks < total) {
        uint64_t step = total - m->diagnostic_ticks;
        if (step > chunk) step = chunk;
        if (vs_instance_advance(m, step, last) != VS_OK) return 0;
        if (last->stop_reason != VS_ADVANCE_STOP_BUDGET_EXHAUSTED) return 1;
    }
    return 1;
}

/* Partition invariance (PART-01): the same total ticks under schedules 1/17/
 * 211/997/4096, with a forced call boundary at every SLEEP, wake-entry,
 * handler, RTE, post-LDC, branch/slot and later-HBlank cut, produce identical
 * cumulative CPU, WorkRAM hash, SCU, total and stop state. The full-frame
 * sub-case at 997/4096 includes the VBlank-IN and last-HBlank cuts; the guest
 * becomes terminal after the last HBlank, so both schedules stop WAITING at the
 * same tick with identical state. */
static int scu_partition_case(void)
{
    static const uint32_t schedules[] = {
        UINT32_C(1), UINT32_C(17), UINT32_C(211), UINT32_C(997), UINT32_C(4096)
    };
    static const uint64_t primary_cuts[] = {
        UINT64_C(0), UINT64_C(1), UINT64_C(2), UINT64_C(3), UINT64_C(4),
        UINT64_C(768), UINT64_C(769), UINT64_C(770), UINT64_C(771), UINT64_C(772),
        UINT64_C(773), UINT64_C(774), UINT64_C(775), UINT64_C(776), UINT64_C(777),
        UINT64_C(1792), UINT64_C(1793), UINT64_C(1794), UINT64_C(1795), UINT64_C(1796),
        UINT64_C(1797), UINT64_C(1798), UINT64_C(1799), UINT64_C(1800), UINT64_C(1801),
        UINT64_C(2816), UINT64_C(2817), UINT64_C(2818), UINT64_C(2819), UINT64_C(2820),
        UINT64_C(2821), UINT64_C(2822), UINT64_C(2823), UINT64_C(2824), UINT64_C(2825),
        UINT64_C(3840), UINT64_C(3841), UINT64_C(3842), UINT64_C(3843), UINT64_C(3844),
        UINT64_C(3845), UINT64_C(3846), UINT64_C(3847), UINT64_C(3848), UINT64_C(3849),
        UINT64_C(4864), UINT64_C(4865), UINT64_C(4866), UINT64_C(4867), UINT64_C(4868),
        UINT64_C(4869), UINT64_C(4870), UINT64_C(4871), UINT64_C(4872), UINT64_C(4873)
    };
    static const uint64_t frame_cuts[] = {
        UINT64_C(229376), UINT64_C(229377),
        UINT64_C(269056), UINT64_C(269057), UINT64_C(269058), UINT64_C(269059),
        UINT64_C(269060), UINT64_C(269061), UINT64_C(269062), UINT64_C(269063),
        UINT64_C(269064), UINT64_C(269065)
    };
    scu_partition_state baseline;
    int have_baseline = 0;

    for (size_t s = 0; s < sizeof schedules / sizeof schedules[0]; ++s) {
        vs_instance *instance = NULL;
        vs_advance_result last = {0};
        scu_partition_state snapshot;

        CHECK(scu_make_sleep_instance(&instance));
        instance->scu.ims = UINT32_C(0x0000BFFB); /* only HBlank-IN (bit 2) enabled */
        instance->scu.t0c = UINT32_C(5);          /* Timer 0 masked but counting */
        instance->scu.t1md = UINT32_C(1);
        CHECK(scu_drive_schedule(instance, schedules[s], primary_cuts,
                                 sizeof primary_cuts / sizeof primary_cuts[0],
                                 UINT64_C(5000), &last));
        CHECK(instance->diagnostic_ticks == UINT64_C(5000));
        CHECK(last.fault_kind == VS_GUEST_FAULT_NONE);
        CHECK(last.stop_reason == VS_ADVANCE_STOP_BUDGET_EXHAUSTED);
        scu_partition_capture(instance, &last, &snapshot);
        /* The guest must have genuinely looped: five HBlank wakes at
         * 768/1792/2816/3840/4864, each incrementing the 0x06000200 counter. */
        CHECK(snapshot.accepted[VS_SCU_SOURCE_HBLANK_IN] == UINT64_C(5));
        {
            uint32_t counter = 0;
            CHECK(vs_core_read(instance, UINT32_C(0x06000200), 4U, &counter) == 1);
            CHECK(counter == UINT32_C(5));
        }
        if (!have_baseline) {
            baseline = snapshot;
            have_baseline = 1;
        } else {
            CHECK(scu_partition_equal(&baseline, &snapshot));
        }
        CHECK(vs_instance_destroy(&instance) == VS_OK);
    }

    {
        static const uint32_t frame_schedules[] = {UINT32_C(997), UINT32_C(4096)};
        scu_partition_state frame_baseline;
        int have_frame_baseline = 0;

        for (size_t s = 0; s < sizeof frame_schedules / sizeof frame_schedules[0]; ++s) {
            vs_instance *instance = NULL;
            vs_advance_result last = {0};
            scu_partition_state snapshot;

            CHECK(scu_make_sleep_instance(&instance));
            instance->scu.ims = UINT32_C(0x0000BFFB);
            instance->scu.t0c = UINT32_C(5);
            instance->scu.t1md = UINT32_C(1);
            CHECK(scu_drive_schedule(instance, frame_schedules[s], frame_cuts,
                                     sizeof frame_cuts / sizeof frame_cuts[0],
                                     VS_SCU_TICKS_PER_FRAME, &last));
            CHECK(last.stop_reason == VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT);
            CHECK(last.fault_kind == VS_GUEST_FAULT_NONE);
            CHECK(instance->diagnostic_ticks > UINT64_C(269056)); /* after last HBlank */
            CHECK(instance->diagnostic_ticks == UINT64_C(269066)); /* exact terminal tick */
            scu_partition_capture(instance, &last, &snapshot);
            /* One wake per HBlank across the frame: 263 lines. */
            CHECK(snapshot.accepted[VS_SCU_SOURCE_HBLANK_IN] == UINT64_C(263));
            {
                uint32_t counter = 0;
                CHECK(vs_core_read(instance, UINT32_C(0x06000200), 4U, &counter) == 1);
                CHECK(counter == UINT32_C(263));
            }
            if (!have_frame_baseline) {
                frame_baseline = snapshot;
                have_frame_baseline = 1;
            } else {
                CHECK(scu_partition_equal(&frame_baseline, &snapshot));
            }
            CHECK(vs_instance_destroy(&instance) == VS_OK);
        }
    }
    return 1;
}

/* The fixed fault ring keeps the last eight events in chronological order and
 * overwrites the oldest. record_fault is the production append path. */
static int scu_fault_history_ring_case(void)
{
    vs_instance *instance = NULL;
    vs_fault_history history;

    CHECK(scu_make_profile6(&instance));
    for (uint32_t i = 0U; i < 9U; ++i) {
        record_fault(instance, VS_GUEST_FAULT_DATA_RANGE,
                     UINT32_C(0x1000) + i, 0U, 0U, UINT32_C(0x2000) + i, 1U, 1U);
    }
    CHECK(vs_instance_fault_history_get(instance, &history) == VS_OK);
    CHECK(history.count == VS_FAULT_EVENT_RING_CAPACITY);
    for (uint32_t i = 0U; i < VS_FAULT_EVENT_RING_CAPACITY; ++i) {
        CHECK(history.events[i].kind == VS_GUEST_FAULT_DATA_RANGE);
        CHECK(history.events[i].stage == VS_FAULT_STAGE_DATA);
        CHECK(history.events[i].pc == UINT32_C(0x1001) + i);
        CHECK(history.events[i].address == UINT32_C(0x2001) + i);
        CHECK(history.events[i].pc_valid == 1U);
        CHECK(history.events[i].address_valid == 1U);
    }
    CHECK(vs_instance_destroy(&instance) == VS_OK);
    return 1;
}

int main(void)
{
    if (!scu_raster_case()) return EXIT_FAILURE;
    if (!scu_timer0_case()) return EXIT_FAILURE;
    if (!scu_tvstat_case()) return EXIT_FAILURE;
    if (!scu_reset_case()) return EXIT_FAILURE;
    if (!scu_preservation_case()) return EXIT_FAILURE;
    if (!scu_raster_query_case()) return EXIT_FAILURE;
    if (!scu_work_query_case()) return EXIT_FAILURE;
    if (!scu_admission_case()) return EXIT_FAILURE;
    if (!scu_bit14_case()) return EXIT_FAILURE;
    if (!scu_tvstat_read_case()) return EXIT_FAILURE;
    if (!scu_accept_case()) return EXIT_FAILURE;
    if (!scu_ordering_case()) return EXIT_FAILURE;
    if (!scu_accept_delivery_case()) return EXIT_FAILURE;
    if (!scu_level_vector_case()) return EXIT_FAILURE;
    if (!scu_rte_resume_case()) return EXIT_FAILURE;
    if (!scu_accounting_ist_case()) return EXIT_FAILURE;
    if (!scu_inhibit_slot_case()) return EXIT_FAILURE;
    if (!scu_notaken_conditional_case()) return EXIT_FAILURE;
    if (!scu_wakeable_predicate_case()) return EXIT_FAILURE;
    if (!scu_sleep_wake_case()) return EXIT_FAILURE;
    if (!scu_terminal_sleep_case()) return EXIT_FAILURE;
    if (!scu_timer0_wake_case()) return EXIT_FAILURE;
    if (!scu_budget_sleep_case()) return EXIT_FAILURE;
    if (!scu_partition_case()) return EXIT_FAILURE;
    if (!scu_fault_history_ring_case()) return EXIT_FAILURE;
    printf("scu_raster_contract: ok\n");
    return EXIT_SUCCESS;
}
