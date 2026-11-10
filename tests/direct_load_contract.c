#include "virtuasaturn/core.h"

#include <inttypes.h>
#include <stdio.h>
#include <string.h>

#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            (void)fprintf(stderr, "direct_load_contract:%d: check failed: %s\n", \
                          __LINE__, #condition); \
            return 0; \
        } \
    } while (0)

static const uint8_t literal_program[] = {
    UINT8_C(0xe0), UINT8_C(0x40), /* MOV #64,R0 */
    UINT8_C(0x70), UINT8_C(0x40), /* ADD #64,R0 */
    UINT8_C(0xd1), UINT8_C(0x03), /* MOV.L @(3,PC),R1 -> 0x06020000 */
    UINT8_C(0x21), UINT8_C(0x02), /* MOV.L R0,@R1 */
    UINT8_C(0x00), UINT8_C(0x1b), /* SLEEP */
    UINT8_C(0x00), UINT8_C(0x09), /* NOP padding */
    UINT8_C(0x00), UINT8_C(0x09),
    UINT8_C(0x00), UINT8_C(0x09),
    UINT8_C(0x00), UINT8_C(0x09),
    UINT8_C(0x00), UINT8_C(0x09),
    UINT8_C(0x06), UINT8_C(0x02), UINT8_C(0x00), UINT8_C(0x00)
};

static int result_is(const vs_advance_result *result,
                     uint64_t requested,
                     uint64_t consumed,
                     uint64_t total_ticks,
                     uint64_t consumed_instructions,
                     uint64_t total_instructions,
                     vs_advance_stop_reason reason)
{
    return result->requested_ticks == requested && result->consumed_ticks == consumed &&
           result->total_ticks == total_ticks &&
           result->consumed_instructions == consumed_instructions &&
           result->total_instructions == total_instructions && result->stop_reason == reason;
}

static int check_profile_metadata(void)
{
    vs_profile_info info = {0};
    vs_video_capability_info video = {UINT32_MAX, (vs_video_format)1, UINT32_MAX, UINT32_MAX};
    vs_audio_capability_info audio = {
        UINT32_MAX, (vs_audio_format)1, UINT32_MAX, UINT32_MAX, UINT32_MAX
    };

    CHECK(vs_profile_get(VS_PROFILE_DIRECT_LOAD, &info) == VS_OK);
    CHECK(strcmp(info.name, "direct-load-sh2-tracer") == 0);
    CHECK(strstr(info.machine, "master SH-2 instruction subset") != NULL);
    CHECK(strcmp(info.revision, "board revision unqualified") == 0);
    CHECK(strcmp(info.area, "area code unqualified") == 0);
    CHECK(strcmp(info.video_timing, "NTSC/PAL timing unqualified") == 0);
    CHECK(strstr(info.boot_route, "direct WorkRAM-H image injection") != NULL);
    CHECK(strstr(info.boot_route, "IPL and firmware boot unavailable") != NULL);
    CHECK(strcmp(info.media, "no CD device or disc boot implemented") == 0);
    CHECK(strcmp(info.peripherals, "no peripherals implemented") == 0);
    CHECK(info.retail_ipl_available == 0U && info.firmware_boot_available == 0U &&
          info.disc_boot_available == 0U);
    CHECK(vs_video_capability(VS_PROFILE_DIRECT_LOAD, &video) == VS_OK);
    CHECK(video.available == 0U && video.format == VS_VIDEO_FORMAT_NONE &&
          video.width == 0U && video.height == 0U);
    CHECK(vs_audio_capability(VS_PROFILE_DIRECT_LOAD, &audio) == VS_OK);
    CHECK(audio.available == 0U && audio.format == VS_AUDIO_FORMAT_NONE && audio.channels == 0U &&
          audio.cadence_numerator == 0U && audio.cadence_denominator == 0U);
    return 1;
}

static int check_no_image(vs_instance *instance)
{
    vs_advance_result result = {0};

    CHECK(vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK);
    CHECK(result_is(&result, UINT64_C(1), UINT64_C(0), UINT64_C(0),
                    UINT64_C(0), UINT64_C(0), VS_ADVANCE_STOP_NO_IMAGE));
    return 1;
}

static int check_guest_result(vs_instance *instance, uint32_t address)
{
    uint8_t observed[4] = {0};

    CHECK(vs_instance_read_memory(instance, address, observed, sizeof(observed)) == VS_OK);
    CHECK(observed[0] == UINT8_C(0) && observed[1] == UINT8_C(0) &&
          observed[2] == UINT8_C(0) && observed[3] == UINT8_C(0x80));
    return 1;
}

static int check_public_literal_and_refusals(void)
{
    uint8_t caller_image[sizeof(literal_program)];
    uint8_t observed[4] = {0};
    uint8_t sentinel[4] = {UINT8_C(0xa5), UINT8_C(0xa5), UINT8_C(0xa5), UINT8_C(0xa5)};
    const uint8_t sleep_image[2] = {UINT8_C(0x00), UINT8_C(0x1b)};
    uint8_t too_large[2] = {0};
    vs_advance_result result = {0};
    vs_advance_result result_before;
    vs_instance_state state = {UINT64_MAX};
    vs_instance *instance = NULL;
    vs_instance *peer = NULL;
    vs_instance *legacy = NULL;
    vs_instance *shared = NULL;

    (void)memcpy(caller_image, literal_program, sizeof(caller_image));
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD, &instance) == VS_OK);
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD, &peer) == VS_OK);
    CHECK(vs_instance_load(instance, literal_program, sizeof(literal_program),
                           VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                           VS_DIRECT_LOAD_DEFAULT_ADDRESS) == VS_UNSUPPORTED);
    CHECK(vs_instance_load_shared(instance, literal_program, sizeof(literal_program),
                                  0U, 0U) == VS_UNSUPPORTED);
    CHECK(vs_instance_load_direct(instance, caller_image, sizeof(caller_image),
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS) == VS_OK);
    caller_image[0] = UINT8_C(0xff);
    CHECK(vs_instance_get_state(instance, &state) == VS_OK && state.reset_generation == 0U);
    CHECK(vs_instance_read_memory(instance, VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                  observed, sizeof(observed)) == VS_OK);
    CHECK(observed[0] == UINT8_C(0xe0) && observed[1] == UINT8_C(0x40));

    CHECK(vs_instance_advance(instance, UINT64_C(2), &result) == VS_OK);
    CHECK(result_is(&result, UINT64_C(2), UINT64_C(2), UINT64_C(2),
                    UINT64_C(2), UINT64_C(2), VS_ADVANCE_STOP_BUDGET_EXHAUSTED));

    CHECK(vs_instance_load_direct(instance, NULL, sizeof(literal_program),
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS) == VS_INVALID_ARGUMENT);
    CHECK(vs_instance_load_direct(instance, literal_program, 0U,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS) == VS_INVALID_ARGUMENT);
    CHECK(vs_instance_load_direct(instance, literal_program, 1U,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS) == VS_INVALID_ARGUMENT);
    CHECK(vs_instance_load_direct(instance, literal_program, 3U,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS) == VS_INVALID_ARGUMENT);
    CHECK(vs_instance_load_direct(instance, literal_program, sizeof(literal_program),
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS + (uint32_t)sizeof(literal_program)) ==
          VS_INVALID_ARGUMENT);
    CHECK(vs_instance_load_direct(instance, literal_program, sizeof(literal_program),
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS + UINT32_C(1),
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS) == VS_INVALID_ARGUMENT);
    CHECK(vs_instance_load_direct(instance, literal_program, sizeof(literal_program),
                                  VS_DIRECT_LOAD_STACK_BASE - UINT32_C(2),
                                  VS_DIRECT_LOAD_STACK_BASE - UINT32_C(2)) == VS_INVALID_ARGUMENT);
    CHECK(vs_instance_load_direct(instance, literal_program, sizeof(literal_program),
                                  UINT32_C(0x05ffffff), UINT32_C(0x05ffffff)) == VS_INVALID_ARGUMENT);
    CHECK(vs_instance_load_direct(instance, literal_program,
                                  VS_DIRECT_LOAD_IMAGE_CAPACITY + 1U,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS) == VS_LIMIT_EXCEEDED);
    CHECK(vs_instance_load_direct(instance, too_large, SIZE_MAX,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS) == VS_LIMIT_EXCEEDED);
    CHECK(vs_instance_load_direct(NULL, NULL, 0U, 0U, 0U) == VS_INVALID_ARGUMENT);

    result = (vs_advance_result){0};
    CHECK(vs_instance_advance(instance, UINT64_C(3), &result) == VS_OK);
    CHECK(result_is(&result, UINT64_C(3), UINT64_C(3), UINT64_C(5),
                    UINT64_C(3), UINT64_C(5), VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT));
    CHECK(check_guest_result(instance, UINT32_C(0x06020000)));
    CHECK(check_guest_result(instance, UINT32_C(0x26020000)));
    CHECK(vs_instance_read_memory(instance, UINT32_C(0x060fffff),
                                  sentinel, sizeof(sentinel)) == VS_INVALID_ARGUMENT);
    CHECK(sentinel[0] == UINT8_C(0xa5) && sentinel[1] == UINT8_C(0xa5) &&
          sentinel[2] == UINT8_C(0xa5) && sentinel[3] == UINT8_C(0xa5));

    result_before = result;
    CHECK(vs_instance_advance(instance, VS_DIRECT_LOAD_TICKS_PER_CALL + UINT64_C(1),
                              &result) == VS_LIMIT_EXCEEDED);
    CHECK(memcmp(&result, &result_before, sizeof(result)) == 0);
    result = (vs_advance_result){0};
    CHECK(vs_instance_advance(instance, UINT64_C(4), &result) == VS_OK);
    CHECK(result_is(&result, UINT64_C(4), UINT64_C(0), UINT64_C(5),
                    UINT64_C(0), UINT64_C(5), VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT));
    CHECK(check_no_image(peer));

    CHECK(vs_instance_load_direct(instance, sleep_image, sizeof(sleep_image),
                                  VS_DIRECT_LOAD_STACK_BASE - UINT32_C(2),
                                  VS_DIRECT_LOAD_STACK_BASE - UINT32_C(2)) == VS_OK);
    result = (vs_advance_result){0};
    CHECK(vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK);
    CHECK(result_is(&result, UINT64_C(1), UINT64_C(1), UINT64_C(1),
                    UINT64_C(1), UINT64_C(1), VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT));
    CHECK(vs_instance_load_direct(instance, literal_program, sizeof(literal_program),
                                  VS_DIRECT_LOAD_STACK_BASE - UINT32_C(2),
                                  VS_DIRECT_LOAD_STACK_BASE - UINT32_C(2)) == VS_INVALID_ARGUMENT);
    result = (vs_advance_result){0};
    CHECK(vs_instance_advance(instance, UINT64_C(2), &result) == VS_OK);
    CHECK(result_is(&result, UINT64_C(2), UINT64_C(0), UINT64_C(1),
                    UINT64_C(0), UINT64_C(1), VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT));

    CHECK(vs_instance_reset(instance) == VS_OK);
    CHECK(vs_instance_get_state(instance, &state) == VS_OK && state.reset_generation == 1U);
    (void)memset(observed, UINT8_C(0xff), sizeof(observed));
    CHECK(vs_instance_read_memory(instance, UINT32_C(0x06020000),
                                  observed, sizeof(observed)) == VS_OK);
    CHECK(observed[0] == 0U && observed[1] == 0U && observed[2] == 0U && observed[3] == 0U);
    CHECK(check_no_image(instance));

    CHECK(vs_instance_load_direct(instance, literal_program, sizeof(literal_program),
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS) == VS_OK);
    CHECK(vs_instance_get_state(instance, &state) == VS_OK && state.reset_generation == 1U);
    result = (vs_advance_result){0};
    CHECK(vs_instance_advance(instance, UINT64_C(5), &result) == VS_OK);
    CHECK(result_is(&result, UINT64_C(5), UINT64_C(5), UINT64_C(5),
                    UINT64_C(5), UINT64_C(5), VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT));
    CHECK(check_guest_result(instance, UINT32_C(0x06020000)));

    CHECK(vs_instance_create(VS_PROFILE_DIRECT_DIAGNOSTIC, &legacy) == VS_OK);
    CHECK(vs_instance_load_direct(legacy, literal_program, sizeof(literal_program),
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS) == VS_UNSUPPORTED);
    CHECK(vs_instance_load(legacy, literal_program, sizeof(literal_program), 0U, 0U) == VS_OK);
    CHECK(vs_instance_create(VS_PROFILE_SHARED_DIAGNOSTIC, &shared) == VS_OK);
    CHECK(vs_instance_load_direct(shared, literal_program, sizeof(literal_program),
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS) == VS_UNSUPPORTED);

    CHECK(vs_instance_destroy(&shared) == VS_OK);
    CHECK(vs_instance_destroy(&legacy) == VS_OK);
    CHECK(vs_instance_destroy(&peer) == VS_OK);
    CHECK(vs_instance_destroy(&instance) == VS_OK);
    return 1;
}

int main(void)
{
    if (!check_profile_metadata()) return 1;
    if (!check_public_literal_and_refusals()) return 1;
    (void)puts("direct-load contract passed");
    return 0;
}
