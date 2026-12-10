#include "virtuasaturn/core.h"

#include <inttypes.h>
#include <stdio.h>
#include <string.h>

#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            (void)fprintf(stderr, "profile_contract:%d: check failed: %s\n", __LINE__, #condition); \
            return 1; \
        } \
    } while (0)

static int same_text(const char *actual, const char *expected)
{
    return actual != NULL && strcmp(actual, expected) == 0;
}

static int check_generation(const vs_instance *instance, uint64_t expected)
{
    vs_instance_state state = {UINT64_MAX};

    if (vs_instance_get_state(instance, &state) != VS_OK || state.reset_generation != expected) {
        (void)fprintf(stderr,
                      "profile_contract: expected reset generation %" PRIu64 ", got %" PRIu64 "\n",
                      expected,
                      state.reset_generation);
        return 1;
    }
    return 0;
}

static int check_preserved_ordinals_and_metadata(void)
{
    CHECK(VS_PROFILE_DIRECT_DIAGNOSTIC==1 && VS_PROFILE_SHARED_DIAGNOSTIC==2 && VS_PROFILE_DIRECT_LOAD==3);
    CHECK(VS_PROFILE_DIRECT_LOAD_GRAPHICS==4 && VS_PROFILE_DIRECT_LOAD_AUDIO==5 &&
          VS_PROFILE_DIRECT_LOAD_SH2==6);
    CHECK(VS_OK==0 && VS_INVALID_ARGUMENT==1 && VS_UNSUPPORTED==2 && VS_OUT_OF_MEMORY==3 &&
          VS_LIMIT_EXCEEDED==4 && VS_OVERFLOW==5 && VS_NOT_READY==6);
    CHECK(VS_ADVANCE_STOP_BUDGET_EXHAUSTED==0 && VS_ADVANCE_STOP_NO_IMAGE==1 &&
          VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT==2 && VS_ADVANCE_STOP_GUEST_FAULT==3);
    CHECK(VS_GUEST_FAULT_NONE==0 && VS_GUEST_FAULT_FETCH_ALIGNMENT==1 && VS_GUEST_FAULT_FETCH_RANGE==2 &&
          VS_GUEST_FAULT_DATA_ALIGNMENT==3 && VS_GUEST_FAULT_DATA_RANGE==4 && VS_GUEST_FAULT_UNKNOWN_OPCODE==5 &&
          VS_GUEST_FAULT_ILLEGAL_DELAY_SLOT==6 && VS_GUEST_FAULT_UNSUPPORTED_INSTRUCTION==7);
    CHECK(VS_VIDEO_FORMAT_NONE==0 && VS_VIDEO_FORMAT_RGB555_BE==1 && VS_AUDIO_FORMAT_NONE==0 &&
          VS_AUDIO_FORMAT_S16==1);
    const char *const names[]={"direct-diagnostic","shared-machine-diagnostic","direct-load-sh2-tracer"};
    const char *const machines[]={
        "Sega Saturn target; bounded SH-2 diagnostic subset only; hardware unqualified",
        "Sega Saturn target; bounded dual SH-2 and SCU diagnostic subset; hardware unqualified",
        "Sega Saturn target; master SH-2 instruction subset; hardware unqualified"};
    const char *const peripherals[]={"unqualified","diagnostic logical pad latch; physical peripherals unqualified",
        "one logical digital pad through byte SMPC INTBACK; synthetic polling timing; no IRQ or physical peripherals"};
    const char *const media[]={"no media support implemented",
        "bounded copied authored blocks through native API; no guest CD device or disc boot",
        "no CD device or disc boot implemented"};
    for(int id=1;id<=3;++id) {
        vs_instance *m=NULL; vs_profile_info info; vs_graphics_profile_info graphics, sentinel;
        vs_graphics_work_info work, work_sentinel; vs_audio_capability_info audio;
        CHECK(vs_profile_get((vs_profile_id)id,&info)==VS_OK);
        CHECK(same_text(info.name,names[id-1]) && same_text(info.machine,machines[id-1]) &&
              same_text(info.peripherals,peripherals[id-1]) && same_text(info.media,media[id-1]));
        CHECK(same_text(info.revision,id==3?"board revision unqualified":"unqualified") &&
              same_text(info.area,id==3?"area code unqualified":"unqualified") &&
              same_text(info.video_timing,id==3?"NTSC/PAL timing unqualified":"unqualified"));
        CHECK(same_text(info.boot_route,id==3?
              "direct WorkRAM-H image injection; retail IPL and firmware boot unavailable":
              "direct diagnostic injection (copied images and bounded SH-2 subset; retail IPL/firmware/disc boot unavailable)"));
        CHECK(!info.retail_ipl_available && !info.firmware_boot_available && !info.disc_boot_available);
        CHECK(vs_audio_capability((vs_profile_id)id,&audio)==VS_OK && !audio.available &&
              audio.format==VS_AUDIO_FORMAT_NONE && !audio.channels && !audio.cadence_numerator && !audio.cadence_denominator);
        memset(&graphics,0xa5,sizeof graphics); memcpy(&sentinel,&graphics,sizeof graphics);
        memset(&work,0x5a,sizeof work); memcpy(&work_sentinel,&work,sizeof work);
        CHECK(vs_graphics_profile_get((vs_profile_id)id,&graphics)==VS_UNSUPPORTED &&
              memcmp(&graphics,&sentinel,sizeof graphics)==0);
        CHECK(vs_instance_create((vs_profile_id)id,&m)==VS_OK);
        CHECK(vs_instance_graphics_work_get(m,&work)==VS_UNSUPPORTED && memcmp(&work,&work_sentinel,sizeof work)==0);
        CHECK(vs_graphics_profile_get((vs_profile_id)id,NULL)==VS_INVALID_ARGUMENT);
        CHECK(vs_instance_graphics_work_get(m,NULL)==VS_INVALID_ARGUMENT);
        CHECK(vs_instance_destroy(&m)==VS_OK);
    }
    return 0;
}

static int check_profile_contract(void)
{
    const char *const marker_name = "sentinel-name";
    const char *const marker_machine = "sentinel-machine";
    const char *const marker_revision = "sentinel-revision";
    const char *const marker_area = "sentinel-area";
    const char *const marker_timing = "sentinel-timing";
    const char *const marker_boot = "sentinel-boot";
    const char *const marker_media = "sentinel-media";
    const char *const marker_peripherals = "sentinel-peripherals";
    vs_profile_info info = {
        marker_name,
        marker_machine,
        marker_revision,
        marker_area,
        marker_timing,
        marker_boot,
        marker_media,
        marker_peripherals,
        UINT32_C(0x11),
        UINT32_C(0x22),
        UINT32_C(0x33)
    };
    vs_instance *instance = NULL;

    CHECK(vs_instance_create(VS_PROFILE_DIRECT_DIAGNOSTIC, &instance) == VS_OK);
    CHECK(check_generation(instance, UINT64_C(0)) == 0);
    CHECK(vs_profile_get(VS_PROFILE_DIRECT_DIAGNOSTIC, &info) == VS_OK);
    CHECK(same_text(info.name, "direct-diagnostic"));
    CHECK(same_text(info.machine,
                    "Sega Saturn target; bounded SH-2 diagnostic subset only; hardware unqualified"));
    CHECK(same_text(info.revision, "unqualified"));
    CHECK(same_text(info.area, "unqualified"));
    CHECK(same_text(info.video_timing, "unqualified"));
    CHECK(same_text(info.boot_route,
                    "direct diagnostic injection (copied images and bounded SH-2 subset; retail IPL/firmware/disc boot unavailable)"));
    CHECK(same_text(info.media, "no media support implemented"));
    CHECK(same_text(info.peripherals, "unqualified"));
    CHECK(info.retail_ipl_available == UINT32_C(0));
    CHECK(info.firmware_boot_available == UINT32_C(0));
    CHECK(info.disc_boot_available == UINT32_C(0));
    CHECK(check_generation(instance, UINT64_C(0)) == 0);

    info = (vs_profile_info){
        marker_name,
        marker_machine,
        marker_revision,
        marker_area,
        marker_timing,
        marker_boot,
        marker_media,
        marker_peripherals,
        UINT32_C(0x11),
        UINT32_C(0x22),
        UINT32_C(0x33)
    };
    CHECK(vs_profile_get((vs_profile_id)99, &info) == VS_UNSUPPORTED);
    CHECK(info.name == marker_name);
    CHECK(info.machine == marker_machine);
    CHECK(info.revision == marker_revision);
    CHECK(info.area == marker_area);
    CHECK(info.video_timing == marker_timing);
    CHECK(info.boot_route == marker_boot);
    CHECK(info.media == marker_media);
    CHECK(info.peripherals == marker_peripherals);
    CHECK(info.retail_ipl_available == UINT32_C(0x11));
    CHECK(info.firmware_boot_available == UINT32_C(0x22));
    CHECK(info.disc_boot_available == UINT32_C(0x33));
    CHECK(vs_profile_get(VS_PROFILE_DIRECT_DIAGNOSTIC, NULL) == VS_INVALID_ARGUMENT);
    CHECK(check_generation(instance, UINT64_C(0)) == 0);
    CHECK(vs_instance_destroy(&instance) == VS_OK);
    return 0;
}

static int check_output_capabilities(void)
{
    vs_video_capability_info video = {UINT32_C(0x11), (vs_video_format)0x22, UINT32_C(0x33), UINT32_C(0x44)};
    vs_audio_capability_info audio = {
        UINT32_C(0x55),
        (vs_audio_format)0x66,
        UINT32_C(0x77),
        UINT32_C(0x88),
        UINT32_C(0x99)
    };
    vs_instance *instance = NULL;

    CHECK(vs_instance_create(VS_PROFILE_DIRECT_DIAGNOSTIC, &instance) == VS_OK);
    CHECK(check_generation(instance, UINT64_C(0)) == 0);
    CHECK(vs_video_capability(VS_PROFILE_DIRECT_DIAGNOSTIC, &video) == VS_OK);
    CHECK(video.available == UINT32_C(0));
    CHECK(video.format == VS_VIDEO_FORMAT_NONE);
    CHECK(video.width == UINT32_C(0));
    CHECK(video.height == UINT32_C(0));
    CHECK(check_generation(instance, UINT64_C(0)) == 0);
    CHECK(vs_audio_capability(VS_PROFILE_DIRECT_DIAGNOSTIC, &audio) == VS_OK);
    CHECK(audio.available == UINT32_C(0));
    CHECK(audio.format == VS_AUDIO_FORMAT_NONE);
    CHECK(audio.channels == UINT32_C(0));
    CHECK(audio.cadence_numerator == UINT32_C(0));
    CHECK(audio.cadence_denominator == UINT32_C(0));
    CHECK(check_generation(instance, UINT64_C(0)) == 0);

    video = (vs_video_capability_info){UINT32_C(0x11), (vs_video_format)0x22, UINT32_C(0x33), UINT32_C(0x44)};
    audio = (vs_audio_capability_info){
        UINT32_C(0x55),
        (vs_audio_format)0x66,
        UINT32_C(0x77),
        UINT32_C(0x88),
        UINT32_C(0x99)
    };
    CHECK(vs_video_capability((vs_profile_id)99, &video) == VS_UNSUPPORTED);
    CHECK(video.available == UINT32_C(0x11));
    CHECK(video.format == (vs_video_format)0x22);
    CHECK(video.width == UINT32_C(0x33));
    CHECK(video.height == UINT32_C(0x44));
    CHECK(vs_audio_capability((vs_profile_id)99, &audio) == VS_UNSUPPORTED);
    CHECK(audio.available == UINT32_C(0x55));
    CHECK(audio.format == (vs_audio_format)0x66);
    CHECK(audio.channels == UINT32_C(0x77));
    CHECK(audio.cadence_numerator == UINT32_C(0x88));
    CHECK(audio.cadence_denominator == UINT32_C(0x99));
    CHECK(vs_video_capability(VS_PROFILE_DIRECT_DIAGNOSTIC, NULL) == VS_INVALID_ARGUMENT);
    CHECK(vs_audio_capability(VS_PROFILE_DIRECT_DIAGNOSTIC, NULL) == VS_INVALID_ARGUMENT);
    CHECK(check_generation(instance, UINT64_C(0)) == 0);
    CHECK(vs_instance_destroy(&instance) == VS_OK);
    CHECK(vs_video_capability(VS_PROFILE_SHARED_DIAGNOSTIC, &video) == VS_OK);
    CHECK(video.available == 0 && video.format == VS_VIDEO_FORMAT_NONE && video.width == 0 && video.height == 0);
    CHECK(vs_audio_capability(VS_PROFILE_SHARED_DIAGNOSTIC, &audio) == VS_OK);
    CHECK(audio.available == 0 && audio.format == VS_AUDIO_FORMAT_NONE && audio.channels == 0 &&
          audio.cadence_numerator == 0 && audio.cadence_denominator == 0);
    CHECK(vs_video_capability(VS_PROFILE_DIRECT_LOAD, &video) == VS_OK);
    CHECK(video.available == 1U && video.format == VS_VIDEO_FORMAT_RGB555_BE &&
          video.width == 320U && video.height == 224U);
    return 0;
}

static int check_shared_profile(void)
{
    vs_instance *direct = NULL, *shared = NULL;
    vs_profile_info info;
    vs_advance_result result;
    static const uint8_t sleep[] = {0, 0x1b};
    const vs_input_event input = {0, 1};
    const vs_scu_transfer transfer = {0, 0x06000000, 0x05c00000, 4};
    CHECK(vs_profile_get(VS_PROFILE_SHARED_DIAGNOSTIC, &info) == VS_OK);
    CHECK(same_text(info.name, "shared-machine-diagnostic"));
    CHECK(same_text(info.revision, "unqualified") && same_text(info.area, "unqualified") && same_text(info.video_timing, "unqualified"));
    CHECK(!info.retail_ipl_available && !info.firmware_boot_available && !info.disc_boot_available);
    CHECK(strstr(info.machine, "hardware unqualified") != NULL);
    CHECK(strstr(info.peripherals, "diagnostic logical pad latch") != NULL);
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_DIAGNOSTIC, &direct) == VS_OK);
    CHECK(vs_instance_create(VS_PROFILE_SHARED_DIAGNOSTIC, &shared) == VS_OK);
    CHECK(vs_instance_load_shared(direct, sleep, sizeof(sleep), 0, 0) == VS_UNSUPPORTED);
    CHECK(vs_instance_schedule_input(direct, &input, 1) == VS_UNSUPPORTED);
    CHECK(vs_instance_schedule_input(direct, NULL, 0) == VS_UNSUPPORTED);
    CHECK(vs_instance_schedule_scu_transfer(direct, &transfer) == VS_UNSUPPORTED);
    CHECK(vs_instance_load(shared, sleep, sizeof(sleep), 0, 0) == VS_UNSUPPORTED);
    CHECK(vs_instance_advance(shared, 1, &result) == VS_OK && result.stop_reason == VS_ADVANCE_STOP_NO_IMAGE);
    CHECK(vs_instance_load(direct, sleep, sizeof(sleep), 0, 0) == VS_OK);
    CHECK(vs_instance_advance(direct, 1, &result) == VS_OK && result.total_ticks == 1);
    CHECK(result.consumed_instructions == 0 && result.total_instructions == 0 && result.consumed_scu_transfers == 0 && !result.fault_cpu_valid && result.fault_cpu == 0);
    /* The common decoder keeps added opcodes outside legacy admission. */
    CHECK(vs_instance_load(direct, (uint8_t[]){0xd1, 0}, 2, 0, 0) == VS_OK);
    CHECK(vs_instance_advance(direct, 1, &result) == VS_OK && result.fault_kind == VS_GUEST_FAULT_UNKNOWN_OPCODE);
    CHECK(vs_instance_load(direct, (uint8_t[]){0x62, 0x11}, 2, 0, 0) == VS_OK);
    CHECK(vs_instance_advance(direct, 1, &result) == VS_OK && result.fault_kind == VS_GUEST_FAULT_UNKNOWN_OPCODE);
    CHECK(vs_instance_destroy(&direct) == VS_OK && vs_instance_destroy(&shared) == VS_OK);
    CHECK(vs_profile_get(VS_PROFILE_DIRECT_LOAD, &info) == VS_OK);
    CHECK(strstr(info.peripherals, "byte SMPC INTBACK") != NULL && strstr(info.peripherals, "no IRQ") != NULL);
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD, &direct) == VS_OK);
    CHECK(vs_instance_schedule_input(direct, &input, 1) == VS_OK);
    CHECK(vs_instance_schedule_scu_transfer(direct, &transfer) == VS_UNSUPPORTED);
    CHECK(vs_instance_load_shared(direct, sleep, sizeof sleep, 0, 0) == VS_UNSUPPORTED);
    CHECK(vs_instance_destroy(&direct) == VS_OK);
    return 0;
}

/* Every successful graphics, raster and audio profile query reports the same
 * versioned time model. */
static int check_time_model_version(void)
{
    static const vs_profile_id graphics_profiles[] = {
        VS_PROFILE_DIRECT_LOAD_GRAPHICS, VS_PROFILE_DIRECT_LOAD_AUDIO
    };
    static const vs_profile_id raster_profiles[] = {
        VS_PROFILE_DIRECT_LOAD_SH2, VS_PROFILE_DIRECT_LOAD_SH2_TILE,
        VS_PROFILE_DIRECT_LOAD_SH2_INDEXED
    };
    vs_graphics_profile_info graphics;
    vs_raster_profile_info raster;
    vs_audio_profile_info audio;

    for (size_t i = 0; i < sizeof graphics_profiles / sizeof graphics_profiles[0]; ++i) {
        CHECK(vs_graphics_profile_get(graphics_profiles[i], &graphics) == VS_OK);
        CHECK(graphics.time_model_version == VS_TIME_MODEL_VERSION);
    }
    for (size_t i = 0; i < sizeof raster_profiles / sizeof raster_profiles[0]; ++i) {
        CHECK(vs_raster_profile_get(raster_profiles[i], &raster) == VS_OK);
        CHECK(raster.time_model_version == VS_TIME_MODEL_VERSION);
    }
    CHECK(vs_audio_profile_get(VS_PROFILE_DIRECT_LOAD_AUDIO, &audio) == VS_OK);
    CHECK(audio.time_model_version == VS_TIME_MODEL_VERSION);
    return 0;
}

int main(int argc, char **argv)
{
    if (argc != 2) {
        (void)fprintf(stderr, "usage: profile_contract_tests [profile|outputs]\n");
        return 2;
    }
    if (strcmp(argv[1], "profile") == 0) {
        CHECK(check_preserved_ordinals_and_metadata()==0);
        CHECK(check_time_model_version()==0);
        int result = check_profile_contract();
        return result == 0 ? check_shared_profile() : result;
    }
    if (strcmp(argv[1], "outputs") == 0) {
        return check_output_capabilities();
    }
    (void)fprintf(stderr, "profile_contract_tests: unknown case '%s'\n", argv[1]);
    return 2;
}
