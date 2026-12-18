/* Public-consumer contract for provisional profile 6 (direct-load-sh2-provisional).
 * Profile 6 is profile 4 minus nothing for graphics and no audio; its VDP2 cycle
 * tuple is the one recorded in docs/qualification.md "Profile 6 cycle tuple
 * decision" (CYCA0L 4444, CYCA0U FFFF, CYCB0L/U FFFF). Public API only. */
#include "virtuasaturn/core.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(c) do { if (!(c)) { fprintf(stderr, "profile6_contract:%d: %s\n", __LINE__, #c); return 0; } } while (0)
#define CHECK_VOID(c) do { if (!(c)) { fprintf(stderr, "profile6_contract:%d: %s\n", __LINE__, #c); abort(); } } while (0)
#define P6_BASE UINT32_C(0x06004000)
#define P6_FRAME_BYTES (320U * 224U * 2U)

typedef struct {
    int stop;
    int fault;
    vs_status frame;
} p6_outcome;

static int p6_same(const char *actual, const char *expected)
{
    return actual != NULL && strcmp(actual, expected) == 0;
}

static int p6_metadata(void)
{
    vs_profile_info p6, p4;
    vs_graphics_profile_info g6, g4;
    vs_video_capability_info v6, v4;
    vs_audio_capability_info a6, a4;
    vs_raster_profile_info ri;

    CHECK(VS_PROFILE_DIRECT_LOAD_SH2 == 6);
    CHECK(vs_profile_get(VS_PROFILE_DIRECT_LOAD_SH2, &p6) == VS_OK);
    CHECK(vs_profile_get(VS_PROFILE_DIRECT_LOAD_GRAPHICS, &p4) == VS_OK);
    CHECK(p6_same(p6.name, "direct-load-sh2-provisional"));
    CHECK(p6_same(p6.machine,
                  "Sega Saturn target; provisional master SH-2 profile built on profile 4; graphics, "
                  "no audio; interrupts available; hardware timing unavailable; hardware unqualified"));
    CHECK(p6_same(p6.revision, p4.revision) && p6_same(p6.area, p4.area) &&
          p6_same(p6.video_timing, p4.video_timing) && p6_same(p6.boot_route, p4.boot_route) &&
          p6_same(p6.media, p4.media) && p6_same(p6.peripherals, p4.peripherals));
    CHECK(!p6.retail_ipl_available && !p6.firmware_boot_available && !p6.disc_boot_available);

    CHECK(vs_graphics_profile_get(VS_PROFILE_DIRECT_LOAD_SH2, &g6) == VS_OK);
    CHECK(vs_graphics_profile_get(VS_PROFILE_DIRECT_LOAD_GRAPHICS, &g4) == VS_OK);
    CHECK(g6.audio_available == 0 && g6.interrupts_available == 1 && g6.hardware_timing_qualified == 0);
    CHECK(g6.retail_ipl_available == 0 && g6.firmware_boot_available == 0 && g6.disc_boot_available == 0);
    CHECK(g6.stage == g4.stage && g6.time_policy == g4.time_policy && g6.order_policy == g4.order_policy &&
          g6.memory_policy == g4.memory_policy && g6.register_policy == g4.register_policy);
    CHECK(g6.drawing_implemented == g4.drawing_implemented &&
          g6.composition_implemented == g4.composition_implemented &&
          g6.eventual_video_format == g4.eventual_video_format);
    CHECK(g6.surface_width == g4.surface_width && g6.surface_height == g4.surface_height &&
          g6.visible_width == g4.visible_width && g6.visible_height == g4.visible_height);
    CHECK(g6.ticks_per_call == g4.ticks_per_call && g6.cpu_attempts_per_tick == g4.cpu_attempts_per_tick &&
          g6.device_units_per_tick == g4.device_units_per_tick &&
          g6.device_units_per_call == g4.device_units_per_call &&
          g6.units_per_transaction == g4.units_per_transaction);

    CHECK(vs_video_capability(VS_PROFILE_DIRECT_LOAD_SH2, &v6) == VS_OK);
    CHECK(vs_video_capability(VS_PROFILE_DIRECT_LOAD_GRAPHICS, &v4) == VS_OK);
    CHECK(v6.available == v4.available && v6.format == v4.format && v6.width == v4.width &&
          v6.height == v4.height && v6.available == 1);
    CHECK(vs_audio_capability(VS_PROFILE_DIRECT_LOAD_SH2, &a6) == VS_OK);
    CHECK(vs_audio_capability(VS_PROFILE_DIRECT_LOAD_GRAPHICS, &a4) == VS_OK);
    CHECK(a6.available == 0 && a6.format == VS_AUDIO_FORMAT_NONE && a6.channels == a4.channels &&
          a6.cadence_numerator == a4.cadence_numerator && a6.cadence_denominator == a4.cadence_denominator);

    /* The named raster/source policy is observable through the public header. */
    CHECK(vs_raster_profile_get(VS_PROFILE_DIRECT_LOAD_SH2, &ri) == VS_OK);
    CHECK(ri.time_policy == VS_RASTER_TIME_SYNTHETIC);
    CHECK(ri.source_policy == VS_INTERRUPT_SOURCE_POLICY_HIGHEST_LEVEL_FIXED_ORDER);
    CHECK(ri.not_modelled_mask == UINT32_C(0x1f));
    CHECK(ri.hardware_timing_qualified == UINT32_C(0));
    return 1;
}

static int p6_unknown_ids(void)
{
    const vs_profile_id ids[] = {(vs_profile_id)13, (vs_profile_id)99};
    for (size_t i = 0; i < sizeof ids / sizeof ids[0]; ++i) {
        vs_profile_info info, info_sentinel;
        vs_graphics_profile_info graphics, graphics_sentinel;
        vs_video_capability_info video, video_sentinel;
        vs_audio_capability_info audio, audio_sentinel;
        vs_instance *slot = NULL;
        memset(&info, 0xa5, sizeof info); memcpy(&info_sentinel, &info, sizeof info);
        memset(&graphics, 0xa5, sizeof graphics); memcpy(&graphics_sentinel, &graphics, sizeof graphics);
        memset(&video, 0xa5, sizeof video); memcpy(&video_sentinel, &video, sizeof video);
        memset(&audio, 0xa5, sizeof audio); memcpy(&audio_sentinel, &audio, sizeof audio);
        CHECK(vs_profile_get(ids[i], &info) == VS_UNSUPPORTED && memcmp(&info, &info_sentinel, sizeof info) == 0);
        CHECK(vs_graphics_profile_get(ids[i], &graphics) == VS_UNSUPPORTED &&
              memcmp(&graphics, &graphics_sentinel, sizeof graphics) == 0);
        CHECK(vs_video_capability(ids[i], &video) == VS_UNSUPPORTED &&
              memcmp(&video, &video_sentinel, sizeof video) == 0);
        CHECK(vs_audio_capability(ids[i], &audio) == VS_UNSUPPORTED &&
              memcmp(&audio, &audio_sentinel, sizeof audio) == 0);
        CHECK(vs_instance_create(ids[i], &slot) == VS_UNSUPPORTED && slot == NULL);
    }
    return 1;
}

/* Run one word followed by SLEEP and capture the observable result. */
static int p6_run_word(vs_profile_id profile, uint16_t word, vs_advance_result *out)
{
    const uint8_t image[] = {(uint8_t)(word >> 8), (uint8_t)word, 0x00, 0x1b};
    vs_instance *m = NULL;
    CHECK(vs_instance_create(profile, &m) == VS_OK);
    CHECK(vs_instance_load_direct(m, image, sizeof image, P6_BASE, P6_BASE) == VS_OK);
    CHECK(vs_instance_advance(m, 256, out) == VS_OK);
    CHECK(vs_instance_destroy(&m) == VS_OK);
    return 1;
}

static int p6_lifecycle(void)
{
    /* Literal MOV.L destination; MOV #42; MOV.B; SLEEP; destination literal. */
    const uint8_t image[] = {0xd1, 1, 0xe0, 0x2a, 0x21, 0, 0, 0x1b, 6, 2, 0, 0};
    /* New profile-6-only CLRT, SETT and STS MACH forms are tested separately. */
    const uint16_t words[] = {0x0009, 0x6013, 0xe105, 0x7101};
    vs_instance *m = NULL;
    vs_advance_result r;
    vs_graphics_work_info work;
    vs_audio_read_info audio_info, audio_sentinel;
    int16_t samples[8];
    uint8_t marker = 0;

    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2, &m) == VS_OK);
    CHECK(vs_instance_load_direct(m, image, sizeof image, P6_BASE, P6_BASE) == VS_OK);
    CHECK(vs_instance_advance(m, 4096, &r) == VS_OK && r.stop_reason == VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT);
    CHECK(vs_instance_read_memory(m, UINT32_C(0x06020000), &marker, 1) == VS_OK && marker == 42);
    CHECK(vs_instance_graphics_work_get(m, &work) == VS_OK && work.job == VS_GRAPHICS_JOB_IDLE);
    CHECK(vs_instance_graphics_work_get(m, NULL) == VS_INVALID_ARGUMENT);

    memset(&audio_info, 0xa5, sizeof audio_info); memcpy(&audio_sentinel, &audio_info, sizeof audio_info);
    memset(samples, 0x5a, sizeof samples);
    CHECK(vs_instance_audio_read(m, samples, 2, &audio_info) == VS_UNSUPPORTED &&
          memcmp(&audio_info, &audio_sentinel, sizeof audio_info) == 0 && samples[0] == 0x5a5a);
    CHECK(vs_instance_destroy(&m) == VS_OK);

    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_GRAPHICS, &m) == VS_OK);
    memset(&audio_info, 0xa5, sizeof audio_info);
    CHECK(vs_instance_audio_read(m, samples, 2, &audio_info) == VS_UNSUPPORTED &&
          memcmp(&audio_info, &audio_sentinel, sizeof audio_info) == 0);
    CHECK(vs_instance_destroy(&m) == VS_OK);
    CHECK(vs_audio_profile_get(VS_PROFILE_DIRECT_LOAD_SH2, NULL) == VS_INVALID_ARGUMENT);
    {
        vs_audio_profile_info ai;
        memset(&ai, 0xa5, sizeof ai);
        CHECK(vs_audio_profile_get(VS_PROFILE_DIRECT_LOAD_SH2, &ai) == VS_UNSUPPORTED);
        CHECK(vs_audio_profile_get(VS_PROFILE_DIRECT_LOAD_GRAPHICS, &ai) == VS_UNSUPPORTED);
    }

    /* Admitted non-control instructions remain equivalent on profiles 4 and 6.
     * INVALID words intentionally diverge now that profile 6 vectors them. */
    for (size_t i = 0; i < sizeof words / sizeof words[0]; ++i) {
        vs_advance_result a, b;
        CHECK(p6_run_word(VS_PROFILE_DIRECT_LOAD_GRAPHICS, words[i], &a));
        CHECK(p6_run_word(VS_PROFILE_DIRECT_LOAD_SH2, words[i], &b));
        CHECK(a.stop_reason == b.stop_reason && a.fault_kind == b.fault_kind &&
              a.consumed_instructions == b.consumed_instructions && a.total_instructions == b.total_instructions &&
              a.total_ticks == b.total_ticks && a.consumed_ticks == b.consumed_ticks);
    }
    return 1;
}

static int p6_movt_contract(void)
{
    /* Load R4 with the result address, compare equal and unequal values, and
     * store each MOVT result to consecutive WorkRAM-H bytes. */
    const uint8_t image[] = {
        0xd4, 0x06, 0xe0, 0x05, 0xe1, 0x05, 0x30, 0x10,
        0x02, 0x29, 0x24, 0x20, 0xe0, 0x06, 0x30, 0x10,
        0x03, 0x29, 0x74, 0x01, 0x24, 0x30, 0x00, 0x1b,
        0x00, 0x09, 0x00, 0x09, 0x06, 0x02, 0x00, 0x00
    };
    vs_instance *m = NULL;
    vs_advance_result result;
    uint8_t observed[2] = {UINT8_C(0xff), UINT8_C(0xff)};

    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2, &m) == VS_OK);
    CHECK(vs_instance_load_direct(m, image, sizeof image, P6_BASE, P6_BASE) == VS_OK);
    CHECK(vs_instance_advance(m, 256, &result) == VS_OK);
    CHECK(result.stop_reason == VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT &&
          result.fault_kind == VS_GUEST_FAULT_NONE);
    CHECK(vs_instance_read_memory(m, UINT32_C(0x06020000), observed, sizeof observed) == VS_OK);
    CHECK(observed[0] == UINT8_C(1) && observed[1] == UINT8_C(0));
    CHECK(vs_instance_destroy(&m) == VS_OK);

    /* The same guest reaches its first MOVT at P6_BASE+8, which profile 4
     * continues to refuse as an unknown opcode. */
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_GRAPHICS, &m) == VS_OK);
    CHECK(vs_instance_load_direct(m, image, sizeof image, P6_BASE, P6_BASE) == VS_OK);
    CHECK(vs_instance_advance(m, 256, &result) == VS_OK);
    CHECK(result.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT &&
          result.fault_kind == VS_GUEST_FAULT_UNKNOWN_OPCODE &&
          result.fault_pc_valid != 0U && result.fault_pc == P6_BASE + UINT32_C(8) &&
          result.fault_opcode_valid != 0U && result.fault_opcode == UINT32_C(0x0229));
    CHECK(vs_instance_destroy(&m) == VS_OK);
    return 1;
}

static int p6_clrt_profile_gate(void)
{
    static const uint8_t image[] = {UINT8_C(0x00), UINT8_C(0x08)};
    vs_instance *m = NULL;
    vs_advance_result result;

    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_GRAPHICS, &m) == VS_OK);
    CHECK(vs_instance_load_direct(m, image, sizeof image, P6_BASE, P6_BASE) == VS_OK);
    CHECK(vs_instance_advance(m, 1U, &result) == VS_OK);
    CHECK(result.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT &&
          result.fault_kind == VS_GUEST_FAULT_UNKNOWN_OPCODE &&
          result.fault_pc_valid != 0U && result.fault_pc == P6_BASE &&
          result.fault_opcode_valid != 0U && result.fault_opcode == UINT32_C(0x0008));
    CHECK(vs_instance_destroy(&m) == VS_OK);
    return 1;
}

/* Guest builder (own copy of the helper in graphics_profile_contract.c). */
static uint8_t p6_guest[65536];
static size_t p6_gp;
static void p6_op(uint16_t value)
{
    CHECK_VOID(p6_gp + 2U <= sizeof p6_guest);
    p6_guest[p6_gp++] = (uint8_t)(value >> 8);
    p6_guest[p6_gp++] = (uint8_t)value;
}
static void p6_imm(unsigned reg, uint32_t value)
{
    if (p6_gp & 3U) p6_op(9);
    p6_op((uint16_t)(0xd000U | (reg << 8) | 1));
    p6_op(0xa003); p6_op(9); p6_op(9);
    p6_op((uint16_t)(value >> 16)); p6_op((uint16_t)value);
}
static void p6_put(uint32_t address, uint32_t value, unsigned width)
{
    p6_imm(1, address); p6_imm(0, value); p6_op((uint16_t)(0x2100U | width));
}
static void p6_delay(unsigned ticks) { for (unsigned i = 0; i < ticks; ++i) p6_op(9); }

/* Admitted NBG0 register set with the cycle words under test. bank_b_write: 0 none, 1 write. */
static void p6_config(int graphics, uint16_t cyca0l, uint16_t cyca0u, int bank_b_write,
                      uint16_t cycb0l, uint16_t cycb0u)
{
    /* Offsets 0xe0 and 0xf0 are sprite-control words writable on graphics profiles only. */
    const uint16_t offsets[] = {0, 0x10, 0x12, 0x20, 0x28, 0x78, 0x7c, 0xf8, 0xe0, 0xf0};
    const uint16_t values[] = {0x8000, cyca0l, cyca0u, 0x0101, 0x32, 1, 1, 1, 0x20, 2};
    for (unsigned i = 0; i < (graphics ? 10U : 8U); ++i) p6_put(UINT32_C(0x05f80000) + offsets[i], values[i], 1);
    if (bank_b_write) {
        p6_put(UINT32_C(0x05f80018), cycb0l, 1);
        p6_put(UINT32_C(0x05f8001a), cycb0u, 1);
    }
}

static int p6_compose(vs_profile_id profile, uint16_t cyca0l, uint16_t cyca0u, int bank_b_write,
                      uint16_t cycb0l, uint16_t cycb0u, p6_outcome *out)
{
    vs_instance *m = NULL;
    vs_advance_result r;
    vs_video_frame_info info;
    unsigned calls = 0;
    uint8_t copy[P6_FRAME_BYTES];

    p6_gp = 0;
    p6_config(profile != VS_PROFILE_DIRECT_LOAD, cyca0l, cyca0u, bank_b_write, cycb0l, cycb0u);
    if (profile == VS_PROFILE_DIRECT_LOAD) {
        p6_delay(1100); /* the profile 3 frame is published at a 1024-tick quantum */
    } else {
        p6_put(UINT32_C(0x05d00000), 0, 1); p6_put(UINT32_C(0x05d00006), 0x83e0, 1);
        p6_put(UINT32_C(0x05d00008), 0, 1); p6_put(UINT32_C(0x05d0000a), 0x0200, 1);
        p6_put(UINT32_C(0x05c00000), 0x8000, 1);
        p6_put(UINT32_C(0x05d00004), 1, 1); p6_delay(128);
        p6_put(UINT32_C(0x05d00002), 2, 1); p6_delay(128);
        p6_put(UINT32_C(0x05d00002), 3, 1);
    }
    p6_op(0x001b);
    CHECK(p6_gp <= sizeof p6_guest);
    CHECK(vs_instance_create(profile, &m) == VS_OK);
    CHECK(vs_instance_load_direct(m, p6_guest, p6_gp, P6_BASE, P6_BASE) == VS_OK);
    do {
        CHECK(vs_instance_advance(m, 4096, &r) == VS_OK && ++calls < 100);
    } while (r.stop_reason == VS_ADVANCE_STOP_BUDGET_EXHAUSTED);
    memset(&info, 0, sizeof info);
    out->stop = (int)r.stop_reason;
    out->fault = (int)r.fault_kind;
    out->frame = vs_instance_copy_video_frame(m, copy, sizeof copy, &info);
    CHECK(vs_instance_destroy(&m) == VS_OK);
    return 1;
}

static int p6_composed(const p6_outcome *o)
{
    return o->stop == VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT && o->fault == VS_GUEST_FAULT_NONE &&
           o->frame == VS_OK;
}

static int p6_refused_by_configuration(vs_profile_id profile, const p6_outcome *o)
{
    if (profile == VS_PROFILE_DIRECT_LOAD) {
        return o->stop == VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT && o->frame == VS_UNSUPPORTED;
    }
    return o->stop == VS_ADVANCE_STOP_GUEST_FAULT && o->fault == VS_GUEST_FAULT_GRAPHICS_CONFIGURATION;
}

static int p6_tuple_rules(void)
{
    const vs_profile_id legacy[] = {VS_PROFILE_DIRECT_LOAD, VS_PROFILE_DIRECT_LOAD_GRAPHICS,
                                    VS_PROFILE_DIRECT_LOAD_AUDIO};
    p6_outcome o;

    /* Profiles 3-5 keep 44EF/FFFF and refuse the profile 6 tuple. */
    for (size_t i = 0; i < sizeof legacy / sizeof legacy[0]; ++i) {
        CHECK(p6_compose(legacy[i], 0x44ef, 0xffff, 0, 0, 0, &o));
        CHECK(p6_composed(&o));
        CHECK(p6_compose(legacy[i], 0x4444, 0xffff, 0, 0, 0, &o));
        CHECK(p6_refused_by_configuration(legacy[i], &o));
    }
    /* Profile 6 refuses 44EF/FFFF, with and without the bank B words. */
    CHECK(p6_compose(VS_PROFILE_DIRECT_LOAD_SH2, 0x44ef, 0xffff, 0, 0, 0, &o));
    CHECK(p6_refused_by_configuration(VS_PROFILE_DIRECT_LOAD_SH2, &o));
    CHECK(p6_compose(VS_PROFILE_DIRECT_LOAD_SH2, 0x44ef, 0xffff, 1, 0xffff, 0xffff, &o));
    CHECK(p6_refused_by_configuration(VS_PROFILE_DIRECT_LOAD_SH2, &o));
    /* The recorded tuple composes on profile 6. */
    CHECK(p6_compose(VS_PROFILE_DIRECT_LOAD_SH2, 0x4444, 0xffff, 1, 0xffff, 0xffff, &o));
    CHECK(p6_composed(&o));
    /* Each recorded word is needed: bank B left at reset, a wrong bank B word, a wrong CYCA0U. */
    CHECK(p6_compose(VS_PROFILE_DIRECT_LOAD_SH2, 0x4444, 0xffff, 0, 0, 0, &o));
    CHECK(p6_refused_by_configuration(VS_PROFILE_DIRECT_LOAD_SH2, &o));
    CHECK(p6_compose(VS_PROFILE_DIRECT_LOAD_SH2, 0x4444, 0xffff, 1, 0x0000, 0xffff, &o));
    CHECK(p6_refused_by_configuration(VS_PROFILE_DIRECT_LOAD_SH2, &o));
    CHECK(p6_compose(VS_PROFILE_DIRECT_LOAD_SH2, 0x4444, 0xffff, 1, 0xffff, 0xfffe, &o));
    CHECK(p6_refused_by_configuration(VS_PROFILE_DIRECT_LOAD_SH2, &o));
    CHECK(p6_compose(VS_PROFILE_DIRECT_LOAD_SH2, 0x4444, 0x0fff, 1, 0xffff, 0xffff, &o));
    CHECK(p6_refused_by_configuration(VS_PROFILE_DIRECT_LOAD_SH2, &o));
    /* The bank B write list belongs to profile 6 only: profiles 4 and 5 fault on the write. */
    CHECK(p6_compose(VS_PROFILE_DIRECT_LOAD_GRAPHICS, 0x44ef, 0xffff, 1, 0xffff, 0xffff, &o));
    CHECK(o.stop == VS_ADVANCE_STOP_GUEST_FAULT && o.fault != VS_GUEST_FAULT_NONE);
    CHECK(p6_compose(VS_PROFILE_DIRECT_LOAD_AUDIO, 0x44ef, 0xffff, 1, 0xffff, 0xffff, &o));
    CHECK(o.stop == VS_ADVANCE_STOP_GUEST_FAULT && o.fault != VS_GUEST_FAULT_NONE);
    return 1;
}

static int p6_cpu_state_contract(void)
{
    const uint8_t branch_guest[] = {0xe0, 0x07, 0xa0, 0x00, 0x00, 0x09, 0x00, 0x1b};
    const uint8_t control_guest[] = {
        0xe0, 0x07, 0xe1, 0x01, 0x41, 0x0e, 0xe2, 0x02, 0x42, 0x1e,
        0xe3, 0x03, 0x43, 0x2e, 0xe4, 0x04, 0x44, 0x0a, 0xe5, 0x05,
        0x45, 0x1a, 0xe6, 0x06, 0x46, 0x2a
    };
    const uint8_t fault_guest[] = {0xf0, 0x00, 0x00, 0x1b};
    const vs_profile_id profiles[] = {VS_PROFILE_DIRECT_DIAGNOSTIC, VS_PROFILE_SHARED_DIAGNOSTIC,
        VS_PROFILE_DIRECT_LOAD, VS_PROFILE_DIRECT_LOAD_GRAPHICS, VS_PROFILE_DIRECT_LOAD_AUDIO};
    vs_instance *instance = NULL;
    vs_cpu_state initial, loaded, branch, repeated, after_slot, controls, faulted, reset;
    vs_cpu_state sentinel, sentinel_copy;
    vs_advance_result result;
    uint8_t memory[sizeof branch_guest], memory_after[sizeof branch_guest];

    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2, &instance) == VS_OK);
    CHECK(vs_instance_get_cpu_state(instance, &initial) == VS_OK);
    CHECK(initial.pc == 0 && initial.delay_pending == 0 && initial.delay_target == 0);
    CHECK(vs_instance_load_direct(instance, branch_guest, sizeof branch_guest,
                                  P6_BASE, P6_BASE) == VS_OK);
    CHECK(vs_instance_get_cpu_state(instance, &loaded) == VS_OK);
    CHECK(loaded.pc == P6_BASE && loaded.registers[15] == VS_DIRECT_LOAD_STACK_TOP);
    CHECK(loaded.sr == UINT32_C(0x000000f0));
    CHECK(loaded.delay_pending == 0 && loaded.delay_target == 0);
    CHECK(vs_instance_advance(instance, 2, &result) == VS_OK);
    CHECK(result.consumed_ticks == 2 && result.stop_reason == VS_ADVANCE_STOP_BUDGET_EXHAUSTED);
    CHECK(vs_instance_get_cpu_state(instance, &branch) == VS_OK);
    CHECK(branch.registers[0] == 7 && branch.pc == P6_BASE + 4);
    CHECK(branch.delay_pending == 1 && branch.delay_target == P6_BASE + 6);
    CHECK(vs_instance_read_memory(instance, P6_BASE, memory, sizeof memory) == VS_OK);
    CHECK(memcmp(memory, branch_guest, sizeof memory) == 0);
    CHECK(vs_instance_get_cpu_state(instance, &repeated) == VS_OK);
    CHECK(memcmp(&branch, &repeated, sizeof branch) == 0);
    CHECK(vs_instance_advance(instance, 0, &result) == VS_OK && result.consumed_ticks == 0);
    CHECK(vs_instance_get_cpu_state(instance, &repeated) == VS_OK);
    CHECK(memcmp(&branch, &repeated, sizeof branch) == 0);
    CHECK(vs_instance_read_memory(instance, P6_BASE, memory_after, sizeof memory_after) == VS_OK);
    CHECK(memcmp(memory_after, branch_guest, sizeof memory_after) == 0);
    CHECK(vs_instance_advance(instance, 1, &result) == VS_OK);
    CHECK(vs_instance_get_cpu_state(instance, &after_slot) == VS_OK);
    CHECK(after_slot.pc == branch.delay_target && after_slot.delay_pending == 0);
    CHECK(memcmp(&branch, &repeated, sizeof branch) == 0);

    CHECK(vs_instance_load_direct(instance, control_guest, sizeof control_guest,
                                  P6_BASE, P6_BASE) == VS_OK);
    CHECK(vs_instance_advance(instance, 13, &result) == VS_OK && result.consumed_ticks == 13);
    CHECK(vs_instance_get_cpu_state(instance, &controls) == VS_OK);
    CHECK(controls.registers[0] == 7 && controls.registers[1] == 1 &&
          controls.registers[2] == 2 && controls.registers[3] == 3 &&
          controls.registers[4] == 4 && controls.registers[5] == 5 &&
          controls.registers[6] == 6 && controls.registers[15] == VS_DIRECT_LOAD_STACK_TOP);
    CHECK(controls.pc == P6_BASE + sizeof control_guest && controls.pr == 6 &&
          controls.sr == 1 && controls.gbr == 2 && controls.vbr == 3 &&
          controls.mach == 4 && controls.macl == 5 &&
          controls.delay_pending == 0 && controls.delay_target == 0);

    CHECK(vs_instance_load_direct(instance, fault_guest, sizeof fault_guest,
                                  P6_BASE, P6_BASE) == VS_OK);
    CHECK(vs_instance_advance(instance, 1, &result) == VS_OK);
    CHECK(result.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT);
    CHECK(result.fault_kind != VS_GUEST_FAULT_NONE && result.fault_pc_valid == 1);
    CHECK(vs_instance_get_cpu_state(instance, &faulted) == VS_OK);
    CHECK(faulted.pc == P6_BASE);
    CHECK(vs_instance_reset(instance) == VS_OK);
    CHECK(vs_instance_get_cpu_state(instance, &reset) == VS_OK);
    CHECK(reset.pc == 0 && reset.delay_pending == 0 && reset.delay_target == 0);
    CHECK(reset.sr == UINT32_C(0x000000f0));
    for (size_t index = 0; index < 16; ++index) CHECK(reset.registers[index] == 0);
    CHECK(memcmp(&branch, &repeated, sizeof branch) == 0);

    memset(&sentinel, 0xa5, sizeof sentinel);
    memcpy(&sentinel_copy, &sentinel, sizeof sentinel);
    CHECK(vs_instance_get_cpu_state(NULL, &sentinel) == VS_INVALID_ARGUMENT);
    CHECK(memcmp(&sentinel, &sentinel_copy, sizeof sentinel) == 0);
    CHECK(vs_instance_get_cpu_state(instance, NULL) == VS_INVALID_ARGUMENT);
    CHECK(vs_instance_destroy(&instance) == VS_OK);

    for (size_t index = 0; index < sizeof profiles / sizeof profiles[0]; ++index) {
        vs_instance *legacy = NULL;
        CHECK(vs_instance_create(profiles[index], &legacy) == VS_OK);
        memset(&sentinel, (int)(0x50U + index), sizeof sentinel);
        memcpy(&sentinel_copy, &sentinel, sizeof sentinel);
        CHECK(vs_instance_get_cpu_state(legacy, &sentinel) == VS_UNSUPPORTED);
        CHECK(memcmp(&sentinel, &sentinel_copy, sizeof sentinel) == 0);
        CHECK(vs_instance_get_cpu_state(legacy, NULL) == VS_INVALID_ARGUMENT);
        CHECK(vs_instance_destroy(&legacy) == VS_OK);
    }
    return 1;
}

/* Profile 12 is an append-only identity built on profile 11: it answers the
 * public identity, graphics and video queries, and creates an instance through
 * the shared predicates. Its capability-query values are asserted in
 * command_profile_contract.c. */
static int p6_vdp1_breadth_identity(void)
{
    vs_profile_info info;
    vs_graphics_profile_info graphics;
    vs_video_capability_info video;
    vs_instance *slot = NULL;

    CHECK(VS_PROFILE_DIRECT_LOAD_SH2_VDP1_BREADTH == 12);
    CHECK(vs_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_VDP1_BREADTH, &info) == VS_OK);
    CHECK(p6_same(info.name, "direct-load-sh2-vdp1-breadth-provisional"));
    CHECK(vs_graphics_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_VDP1_BREADTH, &graphics) == VS_OK);
    CHECK(vs_video_capability(VS_PROFILE_DIRECT_LOAD_SH2_VDP1_BREADTH, &video) == VS_OK);
    CHECK(video.available == 1);
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2_VDP1_BREADTH, &slot) == VS_OK);
    CHECK(vs_instance_destroy(&slot) == VS_OK);
    return 1;
}

int main(void)
{
    if (!p6_metadata() || !p6_unknown_ids() || !p6_lifecycle() || !p6_movt_contract() ||
        !p6_clrt_profile_gate() || !p6_cpu_state_contract() ||
        !p6_tuple_rules() || !p6_vdp1_breadth_identity()) return 1;
    puts("profile6_contract: ok");
    return 0;
}
