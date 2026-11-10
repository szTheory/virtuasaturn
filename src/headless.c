#include "virtuasaturn/core.h"

#include <inttypes.h>
#include <stdio.h>
#include <string.h>

static int fail(const char *operation, vs_status status)
{
    (void)fprintf(stderr, "lifecycle_headless: %s failed with status %d\n", operation, (int)status);
    return 1;
}

int main(void)
{
    vs_instance *instance_a = NULL;
    vs_instance *instance_b = NULL;
    vs_instance_state state_a;
    vs_instance_state state_b;
    vs_profile_info profile;
    vs_video_capability_info video;
    vs_audio_capability_info audio;
    vs_status status;

    status = vs_profile_get(VS_PROFILE_DIRECT_DIAGNOSTIC, &profile);
    if (status != VS_OK || profile.name == NULL ||
        strcmp(profile.name, "direct-diagnostic") != 0 ||
        profile.machine == NULL ||
        strcmp(profile.machine,
               "Sega Saturn target; bounded SH-2 diagnostic subset only; hardware unqualified") != 0 ||
        profile.revision == NULL || strcmp(profile.revision, "unqualified") != 0 ||
        profile.area == NULL || strcmp(profile.area, "unqualified") != 0 ||
        profile.video_timing == NULL || strcmp(profile.video_timing, "unqualified") != 0 ||
        profile.boot_route == NULL ||
        strcmp(profile.boot_route,
               "direct diagnostic injection (copied images and bounded SH-2 subset; retail IPL/firmware/disc boot unavailable)") != 0 ||
        profile.media == NULL || strcmp(profile.media, "no media support implemented") != 0 ||
        profile.peripherals == NULL || strcmp(profile.peripherals, "unqualified") != 0 ||
        profile.retail_ipl_available != UINT32_C(0) ||
        profile.firmware_boot_available != UINT32_C(0) ||
        profile.disc_boot_available != UINT32_C(0)) {
        return fail("direct-diagnostic profile query", status);
    }

    status = vs_video_capability(VS_PROFILE_DIRECT_DIAGNOSTIC, &video);
    if (status != VS_OK || video.available != UINT32_C(0) ||
        video.format != VS_VIDEO_FORMAT_NONE || video.width != UINT32_C(0) ||
        video.height != UINT32_C(0)) {
        return fail("unavailable video capability query", status);
    }
    status = vs_audio_capability(VS_PROFILE_DIRECT_DIAGNOSTIC, &audio);
    if (status != VS_OK || audio.available != UINT32_C(0) ||
        audio.format != VS_AUDIO_FORMAT_NONE || audio.channels != UINT32_C(0) ||
        audio.cadence_numerator != UINT32_C(0) ||
        audio.cadence_denominator != UINT32_C(0)) {
        return fail("unavailable audio capability query", status);
    }

    status = vs_instance_create(VS_PROFILE_DIRECT_DIAGNOSTIC, &instance_a);
    if (status != VS_OK || instance_a == NULL) {
        return fail("create instance A", status);
    }

    status = vs_instance_create(VS_PROFILE_DIRECT_DIAGNOSTIC, &instance_b);
    if (status != VS_OK || instance_b == NULL || instance_a == instance_b) {
        (void)vs_instance_destroy(&instance_a);
        return fail("create independent instance B", status);
    }

    status = vs_instance_get_state(instance_a, &state_a);
    if (status != VS_OK || state_a.reset_generation != UINT64_C(0)) {
        goto failed;
    }
    status = vs_instance_get_state(instance_b, &state_b);
    if (status != VS_OK || state_b.reset_generation != UINT64_C(0)) {
        goto failed;
    }

    status = vs_instance_reset(instance_a);
    if (status != VS_OK) {
        goto failed;
    }
    status = vs_instance_get_state(instance_a, &state_a);
    if (status != VS_OK || state_a.reset_generation != UINT64_C(1)) {
        goto failed;
    }
    status = vs_instance_get_state(instance_b, &state_b);
    if (status != VS_OK || state_b.reset_generation != UINT64_C(0)) {
        goto failed;
    }

    status = vs_instance_destroy(&instance_a);
    if (status != VS_OK || instance_a != NULL) {
        goto failed;
    }
    status = vs_instance_reset(instance_b);
    if (status != VS_OK) {
        goto failed;
    }
    status = vs_instance_get_state(instance_b, &state_b);
    if (status != VS_OK || state_b.reset_generation != UINT64_C(1)) {
        goto failed;
    }
    status = vs_instance_destroy(&instance_b);
    if (status != VS_OK || instance_b != NULL) {
        goto failed;
    }

    (void)printf("VirtuaSaturn profile=%s\n", profile.name);
    (void)printf("Machine: %s\n", profile.machine);
    (void)printf("Revision: %s\n", profile.revision);
    (void)printf("Area: %s\n", profile.area);
    (void)printf("Video timing: %s\n", profile.video_timing);
    (void)printf("Boot route: %s\n", profile.boot_route);
    (void)printf("Media: %s\n", profile.media);
    (void)printf("Peripherals: %s\n", profile.peripherals);
    (void)puts("Boot availability: retail IPL=unavailable firmware=unavailable disc=unavailable");
    (void)printf("Video capability: available=no format=none width=%" PRIu32 " height=%" PRIu32 "\n",
                  video.width,
                  video.height);
    (void)printf("Audio capability: available=no format=none channels=%" PRIu32 " cadence=%" PRIu32 "/%" PRIu32 "\n",
                  audio.channels,
                  audio.cadence_numerator,
                  audio.cadence_denominator);
    (void)puts("Evidence: lifecycle only; this runner does not execute guest instructions. Separate tests cover the bounded diagnostic API; Saturn hardware behavior remains unqualified.");
    return 0;

failed:
    (void)fail("two-instance lifecycle check", status);
    if (instance_a != NULL) {
        (void)vs_instance_destroy(&instance_a);
    }
    if (instance_b != NULL) {
        (void)vs_instance_destroy(&instance_b);
    }
    return 1;
}
