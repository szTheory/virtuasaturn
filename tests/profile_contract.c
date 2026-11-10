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
    return 0;
}

int main(int argc, char **argv)
{
    if (argc != 2) {
        (void)fprintf(stderr, "usage: profile_contract_tests [profile|outputs]\n");
        return 2;
    }
    if (strcmp(argv[1], "profile") == 0) {
        return check_profile_contract();
    }
    if (strcmp(argv[1], "outputs") == 0) {
        return check_output_capabilities();
    }
    (void)fprintf(stderr, "profile_contract_tests: unknown case '%s'\n", argv[1]);
    return 2;
}
