#include "virtuasaturn/core.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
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

static void put_instruction(uint8_t *image, size_t word_index, uint16_t instruction)
{
    image[word_index * 2U] = (uint8_t)(instruction >> 8U);
    image[word_index * 2U + 1U] = (uint8_t)instruction;
}

static int check_successful_load_clears_guest_state(void)
{
    enum { DIRTY_WORDS = 28, RESET_WORDS = 42, SAVED_REGISTER_BYTES = 15 * 4 };
    uint8_t dirty_program[DIRTY_WORDS * 2U];
    uint8_t reset_program[RESET_WORDS * 2U];
    uint8_t observed[4] = {0};
    uint8_t saved_registers[SAVED_REGISTER_BYTES];
    const uint32_t dirty_base = VS_DIRECT_LOAD_DEFAULT_ADDRESS;
    const uint32_t reset_base = VS_DIRECT_LOAD_DEFAULT_ADDRESS + UINT32_C(0x2000);
    const uint32_t reset_entry = reset_base + UINT32_C(2);
    const uint32_t saved_register_base = VS_DIRECT_LOAD_STACK_TOP - SAVED_REGISTER_BYTES;
    vs_instance *instance = NULL;
    vs_advance_result result = {0};

    for (size_t i = 0; i < DIRTY_WORDS; ++i) put_instruction(dirty_program, i, UINT16_C(0x0009));
    for (size_t reg = 0; reg < 15U; ++reg) {
        put_instruction(dirty_program, reg,
                        (uint16_t)(UINT16_C(0xe000) | (uint16_t)(reg << 8U) |
                                   (uint16_t)(reg + 1U)));
    }
    put_instruction(dirty_program, 15U, UINT16_C(0xef7f)); /* Dirty R15. */
    put_instruction(dirty_program, 16U, UINT16_C(0xde04)); /* MOV.L literal,R14. */
    put_instruction(dirty_program, 17U, UINT16_C(0x2e02)); /* MOV.L R0,@R14. */
    put_instruction(dirty_program, 18U, UINT16_C(0x3103)); /* CMP/GE R0,R1 sets T. */
    put_instruction(dirty_program, 19U, UINT16_C(0xb002)); /* BSR to the RTS below. */
    put_instruction(dirty_program, 20U, UINT16_C(0x0009));
    put_instruction(dirty_program, 21U, UINT16_C(0x001b)); /* Return to SLEEP. */
    put_instruction(dirty_program, 23U, UINT16_C(0x000b)); /* RTS leaves nonzero PR. */
    put_instruction(dirty_program, 24U, UINT16_C(0x0009));
    put_instruction(dirty_program, 26U, UINT16_C(0x0602)); /* Literal: 0x06020000. */
    put_instruction(dirty_program, 27U, UINT16_C(0x0000));

    for (size_t i = 0; i < RESET_WORDS; ++i) put_instruction(reset_program, i, UINT16_C(0x0009));
    put_instruction(reset_program, 0U, UINT16_C(0xffff)); /* Wrong PC must fault here. */
    put_instruction(reset_program, 1U, UINT16_C(0x8901)); /* BT fail if T was not cleared. */
    put_instruction(reset_program, 2U, UINT16_C(0xa001)); /* Skip the T failure opcode. */
    put_instruction(reset_program, 3U, UINT16_C(0x0009));
    put_instruction(reset_program, 4U, UINT16_C(0xffff));
    for (size_t reg = 0; reg < 15U; ++reg) {
        const size_t instruction = 5U + reg * 2U;
        put_instruction(reset_program, instruction, UINT16_C(0x7ffc)); /* ADD #-4,R15. */
        put_instruction(reset_program, instruction + 1U,
                        (uint16_t)(UINT16_C(0x2f02) | (uint16_t)(reg << 4U)));
    }
    put_instruction(reset_program, 35U, UINT16_C(0xd002)); /* Literal: R15 observation address. */
    put_instruction(reset_program, 36U, UINT16_C(0x20f2)); /* MOV.L R15,@R0. */
    put_instruction(reset_program, 37U, UINT16_C(0x000b)); /* RTS must target cleared PR=0. */
    put_instruction(reset_program, 38U, UINT16_C(0x0009));
    put_instruction(reset_program, 40U, UINT16_C(0x0602)); /* 0x06020004. */
    put_instruction(reset_program, 41U, UINT16_C(0x0004));

    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD, &instance) == VS_OK);
    CHECK(vs_instance_load_direct(instance, dirty_program, sizeof(dirty_program),
                                  dirty_base, dirty_base) == VS_OK);
    CHECK(vs_instance_advance(instance, UINT64_C(32), &result) == VS_OK);
    CHECK(result_is(&result, UINT64_C(32), UINT64_C(24), UINT64_C(24),
                    UINT64_C(24), UINT64_C(24), VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT));
    CHECK(vs_instance_read_memory(instance, UINT32_C(0x06020000), observed, sizeof(observed)) == VS_OK);
    CHECK(observed[0] == 0U && observed[1] == 0U && observed[2] == 0U && observed[3] == 1U);

    CHECK(vs_instance_load_direct(instance, reset_program, sizeof(reset_program),
                                  reset_base, reset_entry) == VS_OK);
    (void)memset(observed, UINT8_C(0xff), sizeof(observed));
    CHECK(vs_instance_read_memory(instance, UINT32_C(0x06020000), observed, sizeof(observed)) == VS_OK);
    CHECK(observed[0] == 0U && observed[1] == 0U && observed[2] == 0U && observed[3] == 0U);

    CHECK(vs_instance_advance(instance, UINT64_C(64), &result) == VS_OK);
    CHECK(result_is(&result, UINT64_C(64), UINT64_C(38), UINT64_C(38),
                    UINT64_C(38), UINT64_C(38), VS_ADVANCE_STOP_GUEST_FAULT));
    CHECK(result.fault_kind == VS_GUEST_FAULT_FETCH_RANGE && result.fault_pc_valid == 1U &&
          result.fault_pc == 0U);
    CHECK(vs_instance_read_memory(instance, saved_register_base, saved_registers,
                                  sizeof(saved_registers)) == VS_OK);
    for (size_t i = 0; i < sizeof(saved_registers); ++i) CHECK(saved_registers[i] == 0U);
    CHECK(vs_instance_read_memory(instance, UINT32_C(0x06020004), observed,
                                  sizeof(observed)) == VS_OK);
    CHECK(observed[0] == UINT8_C(0x06) && observed[1] == UINT8_C(0x0f) &&
          observed[2] == UINT8_C(0xff) && observed[3] == UINT8_C(0xc4));
    CHECK(vs_instance_destroy(&instance) == VS_OK);
    return 1;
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
    CHECK(video.available == 1U && video.format == VS_VIDEO_FORMAT_RGB555_BE &&
          video.width == 320U && video.height == 224U);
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

#define EXPECT_ILLEGAL_DELAY_SLOT VS_GUEST_FAULT_ILLEGAL_DELAY_SLOT
#define EXPECT_UNSUPPORTED_INSTRUCTION VS_GUEST_FAULT_UNSUPPORTED_INSTRUCTION

static int read_fixture(const char *path, uint8_t *bytes, size_t capacity, size_t *out_size)
{
    FILE *file = fopen(path, "rb");
    size_t size;
    int read_error;
    int close_status;

    if (file == NULL || bytes == NULL || out_size == NULL) return 0;
    size = fread(bytes, 1U, capacity, file);
    read_error = ferror(file);
    close_status = fclose(file);
    if (read_error || close_status != 0 || size == capacity) return 0;
    *out_size = size;
    return 1;
}

typedef struct {
    uint32_t address;
    uint32_t value;
} fixture_result_word;

static int check_fixture_words(vs_instance *instance, uint8_t *out_words)
{
    static const fixture_result_word expected[] = {
        {UINT32_C(0x06020000), UINT32_C(0x00000080)},
        {UINT32_C(0x06020008), UINT32_C(0xffffffff)},
        {UINT32_C(0x06020010), UINT32_C(0xffffff80)},
        {UINT32_C(0x06020018), UINT32_C(0x12345678)},
        {UINT32_C(0x0602001c), UINT32_C(0x12345678)},
        {UINT32_C(0x06020020), UINT32_C(0x0000002a)},
        {UINT32_C(0x06020024), UINT32_C(0x00000002)},
        {UINT32_C(0x06020028), UINT32_C(0x00000005)},
        {UINT32_C(0x0602002c), UINT32_C(0x0000002a)},
        {UINT32_C(0x06020030), UINT32_C(0x00000007)},
        {UINT32_C(0x06020034), UINT32_C(0x00000009)},
        {UINT32_C(0x06020038), UINT32_C(0x00000017)},
        {UINT32_C(0x0602003c), UINT32_C(0x0000000b)},
        {UINT32_C(0x06020040), UINT32_C(0xffffff80)}
    };

    for (size_t i = 0; i < sizeof(expected) / sizeof(expected[0]); ++i) {
        uint8_t bytes[4] = {0};
        uint32_t value;
        if (vs_instance_read_memory(instance, expected[i].address, bytes, sizeof(bytes)) != VS_OK)
            return 0;
        value = ((uint32_t)bytes[0] << 24) | ((uint32_t)bytes[1] << 16) |
                ((uint32_t)bytes[2] << 8) | (uint32_t)bytes[3];
        if (value != expected[i].value) return 0;
    }
    return vs_instance_read_memory(instance, UINT32_C(0x06020000), out_words,
                                   (size_t)UINT32_C(0x44)) == VS_OK;
}

static int check_assembled_fixture(const char *path)
{
    static uint8_t image[VS_DIRECT_LOAD_IMAGE_CAPACITY];
    uint8_t whole_words[68] = {0};
    uint8_t split_words[68] = {0};
    uint8_t alias_word[4] = {0};
    size_t image_size = 0;
    vs_instance *whole = NULL;
    vs_instance *split = NULL;
    vs_advance_result result = {0};
    int passed = 0;

    if (!read_fixture(path, image, sizeof(image), &image_size) || image_size != 296U) goto done;
    if (vs_instance_create(VS_PROFILE_DIRECT_LOAD, &whole) != VS_OK ||
        vs_instance_load_direct(whole, image, image_size, VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                VS_DIRECT_LOAD_DEFAULT_ADDRESS) != VS_OK ||
        vs_instance_advance(whole, VS_DIRECT_LOAD_TICKS_PER_CALL, &result) != VS_OK) goto done;
    if (!result_is(&result, VS_DIRECT_LOAD_TICKS_PER_CALL, UINT64_C(94), UINT64_C(94),
                   UINT64_C(94), UINT64_C(94), VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT)) {
        uint8_t words[68] = {0};
        (void)fprintf(stderr,
                      "assembled guest actual stop=%u ticks=%" PRIu64 "/%" PRIu64
                      " instructions=%" PRIu64 "/%" PRIu64 " fault=%u pc=0x%08" PRIx32
                      " opcode=0x%04" PRIx32 "; expected wait after 94 attempts\n",
                      (unsigned int)result.stop_reason, result.consumed_ticks, result.total_ticks,
                      result.consumed_instructions, result.total_instructions,
                      (unsigned int)result.fault_kind, result.fault_pc, result.fault_opcode);
        if (vs_instance_read_memory(whole, UINT32_C(0x06020000), words, sizeof(words)) == VS_OK) {
            for (size_t i = 0; i < sizeof(words); i += 4U) {
                const uint32_t value = ((uint32_t)words[i] << 24) |
                                       ((uint32_t)words[i + 1U] << 16) |
                                       ((uint32_t)words[i + 2U] << 8) |
                                       (uint32_t)words[i + 3U];
                (void)fprintf(stderr, "  result+0x%02zx = 0x%08" PRIx32 "\n", i, value);
            }
        }
        goto done;
    }
    if (!check_fixture_words(whole, whole_words) ||
        vs_instance_read_memory(whole, UINT32_C(0x2602001c), alias_word,
                                sizeof(alias_word)) != VS_OK ||
        memcmp(alias_word, whole_words + 28U, sizeof(alias_word)) != 0) goto done;

    if (vs_instance_create(VS_PROFILE_DIRECT_LOAD, &split) != VS_OK ||
        vs_instance_load_direct(split, image, image_size, VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                VS_DIRECT_LOAD_DEFAULT_ADDRESS) != VS_OK ||
        vs_instance_advance(split, UINT64_C(52), &result) != VS_OK ||
        !result_is(&result, UINT64_C(52), UINT64_C(52), UINT64_C(52), UINT64_C(52),
                   UINT64_C(52), VS_ADVANCE_STOP_BUDGET_EXHAUSTED) ||
        vs_instance_advance(split, UINT64_C(42), &result) != VS_OK ||
        !result_is(&result, UINT64_C(42), UINT64_C(42), UINT64_C(94), UINT64_C(42),
                   UINT64_C(94), VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT) ||
        !check_fixture_words(split, split_words) ||
        memcmp(whole_words, split_words, sizeof(whole_words)) != 0) goto done;

    passed = 1;
done:
    if (split != NULL) (void)vs_instance_destroy(&split);
    if (whole != NULL) (void)vs_instance_destroy(&whole);
    return passed;
}

static int expect_direct_fault(const uint8_t *program, size_t size,
                               vs_guest_fault_kind kind, uint32_t fault_pc,
                               uint32_t opcode, uint32_t address, uint32_t address_valid,
                               uint64_t attempts)
{
    vs_instance *instance = NULL;
    vs_advance_result result = {0};
    int passed = 0;

    if (vs_instance_create(VS_PROFILE_DIRECT_LOAD, &instance) != VS_OK ||
        vs_instance_load_direct(instance, program, size, VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                VS_DIRECT_LOAD_DEFAULT_ADDRESS) != VS_OK ||
        vs_instance_advance(instance, attempts, &result) != VS_OK) goto done;
    passed = result.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT &&
             result.consumed_ticks == attempts && result.total_ticks == attempts &&
             result.consumed_instructions == attempts && result.total_instructions == attempts &&
             result.fault_kind == kind && result.fault_pc == fault_pc &&
             result.fault_opcode == opcode && result.fault_address == address &&
             result.fault_pc_valid == 1U && result.fault_opcode_valid == 1U &&
             result.fault_address_valid == address_valid;
done:
    if (instance != NULL) (void)vs_instance_destroy(&instance);
    return passed;
}

static int check_fault_classification(void)
{
    static const uint8_t branch_in_slot[] = {0xa0, 0x00, 0x89, 0x00};
    static const uint8_t delayed_branch_in_slot[] = {0xa0, 0x00, 0xb0, 0x00};
    static const uint8_t movw_pc_in_slot[] = {0xa0, 0x00, 0x91, 0x00};
    static const uint8_t movl_pc_in_slot[] = {0xa0, 0x00, 0xd1, 0x00};
    static const uint8_t sleep_in_slot[] = {0xa0, 0x00, 0x00, 0x1b};
    static const uint8_t bts[] = {0x8d, 0x00};
    static const uint8_t bfs[] = {0x8f, 0x00};
    static const uint8_t braf[] = {0x00, 0x23};
    static const uint8_t bsrf[] = {0x00, 0x03};
    static const uint8_t jmp[] = {0x40, 0x2b};
    static const uint8_t rte[] = {0x00, 0x2b};
    static const uint8_t unknown[] = {0xff, 0xff};
    static const uint8_t long_unaligned[] = {0xe0, 0x01, 0x60, 0x02};
    static const uint8_t word_unaligned[] = {0xe0, 0x01, 0x61, 0x01};
    static const uint8_t byte_range[] = {0x60, 0x00};
    static const uint8_t word_range[] = {0x60, 0x01};
    static const uint8_t long_range[] = {0x60, 0x02};
    static const uint8_t store_range[] = {0x20, 0x02};
    const uint32_t base = VS_DIRECT_LOAD_DEFAULT_ADDRESS;

    CHECK(VS_GUEST_FAULT_NONE == 0 && VS_GUEST_FAULT_FETCH_ALIGNMENT == 1 &&
          VS_GUEST_FAULT_FETCH_RANGE == 2 && VS_GUEST_FAULT_DATA_ALIGNMENT == 3 &&
          VS_GUEST_FAULT_DATA_RANGE == 4 && VS_GUEST_FAULT_UNKNOWN_OPCODE == 5 &&
          VS_GUEST_FAULT_ILLEGAL_DELAY_SLOT == 6 &&
          VS_GUEST_FAULT_UNSUPPORTED_INSTRUCTION == 7);
    CHECK(expect_direct_fault(branch_in_slot, sizeof(branch_in_slot),
                              EXPECT_ILLEGAL_DELAY_SLOT, base + 2U, UINT32_C(0x8900), 0, 0, 2));
    CHECK(expect_direct_fault(delayed_branch_in_slot, sizeof(delayed_branch_in_slot),
                              EXPECT_ILLEGAL_DELAY_SLOT, base + 2U, UINT32_C(0xb000), 0, 0, 2));
    CHECK(expect_direct_fault(movw_pc_in_slot, sizeof(movw_pc_in_slot),
                              EXPECT_UNSUPPORTED_INSTRUCTION, base + 2U, UINT32_C(0x9100), 0, 0, 2));
    CHECK(expect_direct_fault(movl_pc_in_slot, sizeof(movl_pc_in_slot),
                              EXPECT_UNSUPPORTED_INSTRUCTION, base + 2U, UINT32_C(0xd100), 0, 0, 2));
    CHECK(expect_direct_fault(sleep_in_slot, sizeof(sleep_in_slot),
                              EXPECT_UNSUPPORTED_INSTRUCTION, base + 2U, UINT32_C(0x001b), 0, 0, 2));
    CHECK(expect_direct_fault(bts, sizeof(bts), EXPECT_UNSUPPORTED_INSTRUCTION,
                              base, UINT32_C(0x8d00), 0, 0, 1));
    CHECK(expect_direct_fault(bfs, sizeof(bfs), EXPECT_UNSUPPORTED_INSTRUCTION,
                              base, UINT32_C(0x8f00), 0, 0, 1));
    CHECK(expect_direct_fault(braf, sizeof(braf), EXPECT_UNSUPPORTED_INSTRUCTION,
                              base, UINT32_C(0x0023), 0, 0, 1));
    CHECK(expect_direct_fault(bsrf, sizeof(bsrf), EXPECT_UNSUPPORTED_INSTRUCTION,
                              base, UINT32_C(0x0003), 0, 0, 1));
    CHECK(expect_direct_fault(jmp, sizeof(jmp), EXPECT_UNSUPPORTED_INSTRUCTION,
                              base, UINT32_C(0x402b), 0, 0, 1));
    CHECK(expect_direct_fault(rte, sizeof(rte), EXPECT_UNSUPPORTED_INSTRUCTION,
                              base, UINT32_C(0x002b), 0, 0, 1));
    CHECK(expect_direct_fault(long_unaligned, sizeof(long_unaligned),
                              VS_GUEST_FAULT_DATA_ALIGNMENT, base + 2U,
                              UINT32_C(0x6002), UINT32_C(1), 1, 2));
    CHECK(expect_direct_fault(word_unaligned, sizeof(word_unaligned),
                              VS_GUEST_FAULT_DATA_ALIGNMENT, base + 2U,
                              UINT32_C(0x6101), UINT32_C(1), 1, 2));
    CHECK(expect_direct_fault(byte_range, sizeof(byte_range), VS_GUEST_FAULT_DATA_RANGE,
                              base, UINT32_C(0x6000), 0, 1, 1));
    CHECK(expect_direct_fault(word_range, sizeof(word_range), VS_GUEST_FAULT_DATA_RANGE,
                              base, UINT32_C(0x6001), 0, 1, 1));
    CHECK(expect_direct_fault(long_range, sizeof(long_range), VS_GUEST_FAULT_DATA_RANGE,
                              base, UINT32_C(0x6002), 0, 1, 1));
    CHECK(expect_direct_fault(store_range, sizeof(store_range), VS_GUEST_FAULT_DATA_RANGE,
                              base, UINT32_C(0x2002), 0, 1, 1));
    CHECK(expect_direct_fault(unknown, sizeof(unknown), VS_GUEST_FAULT_UNKNOWN_OPCODE,
                              base, UINT32_C(0xffff), 0, 0, 1));
    return 1;
}

static int check_signed_comparison_extrema(void)
{
    /* Signed math establishes 0x80000000 < 0x7fffffff, so the false case's
     * BF must reach SLEEP. Reversing the operands makes the true case's BT
     * reach SLEEP. This oracle is independent of the CPU result fields. */
    static const uint8_t false_program[] = {
        0xd0, 0x04, 0xd1, 0x05, 0x31, 0x03, 0x8b, 0x01,
        0xff, 0xff, 0x00, 0x09, 0x00, 0x1b, 0x00, 0x09,
        0x00, 0x09, 0x00, 0x09, 0x7f, 0xff, 0xff, 0xff,
        0x80, 0x00, 0x00, 0x00
    };
    uint8_t true_program[sizeof(false_program)];
    const uint8_t *programs[] = {false_program, true_program};

    (void)memcpy(true_program, false_program, sizeof(true_program));
    true_program[4] = 0x30;
    true_program[5] = 0x13;
    true_program[6] = 0x89;
    for (size_t i = 0; i < sizeof(programs) / sizeof(programs[0]); ++i) {
        vs_instance *instance = NULL;
        vs_advance_result result = {0};
        int passed = 0;
        if (vs_instance_create(VS_PROFILE_DIRECT_LOAD, &instance) == VS_OK &&
            vs_instance_load_direct(instance, programs[i], sizeof(false_program),
                                    VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                    VS_DIRECT_LOAD_DEFAULT_ADDRESS) == VS_OK &&
            vs_instance_advance(instance, UINT64_C(16), &result) == VS_OK &&
            result_is(&result, UINT64_C(16), UINT64_C(5), UINT64_C(5), UINT64_C(5),
                      UINT64_C(5), VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT)) passed = 1;
        if (instance != NULL) (void)vs_instance_destroy(&instance);
        CHECK(passed);
    }
    return 1;
}

static int check_branch_latch_and_failed_reload(void)
{
    /* The ADD delay slot must run exactly once, even when the call boundary
     * follows the BRA and a refused replacement occurs while its slot is pending. */
    static const uint8_t program[] = {
        0xa0, 0x01, 0x70, 0x01, 0x00, 0x09, 0xd1, 0x04,
        0x21, 0x02, 0x00, 0x1b, 0x00, 0x09, 0x00, 0x09,
        0x00, 0x09, 0x00, 0x09, 0x00, 0x09, 0x00, 0x09,
        0x06, 0x02, 0x00, 0x00
    };
    vs_instance *instance = NULL;
    vs_advance_result result = {0};
    uint8_t word[4] = {0};
    int passed = 0;

    if (vs_instance_create(VS_PROFILE_DIRECT_LOAD, &instance) != VS_OK ||
        vs_instance_load_direct(instance, program, sizeof(program), VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                VS_DIRECT_LOAD_DEFAULT_ADDRESS) != VS_OK ||
        vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK ||
        !result_is(&result, UINT64_C(1), UINT64_C(1), UINT64_C(1), UINT64_C(1), UINT64_C(1),
                   VS_ADVANCE_STOP_BUDGET_EXHAUSTED) ||
        vs_instance_load_direct(instance, program, sizeof(program),
                                VS_DIRECT_LOAD_STACK_BASE - UINT32_C(2),
                                VS_DIRECT_LOAD_STACK_BASE - UINT32_C(2)) != VS_INVALID_ARGUMENT ||
        vs_instance_advance(instance, UINT64_C(4), &result) != VS_OK ||
        !result_is(&result, UINT64_C(4), UINT64_C(4), UINT64_C(5), UINT64_C(4), UINT64_C(5),
                   VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT) ||
        vs_instance_read_memory(instance, UINT32_C(0x06020000), word, sizeof(word)) != VS_OK ||
        word[0] != 0 || word[1] != 0 || word[2] != 0 || word[3] != 1) goto done;
    passed = 1;
done:
    if (instance != NULL) (void)vs_instance_destroy(&instance);
    CHECK(passed);
    return 1;
}

static int check_jsr_target_latched_before_slot(void)
{
    static const uint8_t program[] = {
        0xd0, 0x05, 0x40, 0x0b, 0xe0, 0x01, 0x00, 0x09,
        0x00, 0x1b, 0x00, 0x09, 0x00, 0x09, 0x00, 0x09,
        0x00, 0x09, 0x00, 0x09, 0x00, 0x09, 0x00, 0x09,
        0x06, 0x00, 0x40, 0x20, 0x00, 0x09, 0x00, 0x09,
        0xe2, 0x2a, 0xd3, 0x02, 0x23, 0x22, 0x00, 0x0b,
        0x00, 0x09, 0x00, 0x1b, 0x06, 0x02, 0x00, 0x00
    };
    vs_instance *instance = NULL;
    vs_advance_result result = {0};
    uint8_t word[4] = {0};
    int passed = 0;

    if (vs_instance_create(VS_PROFILE_DIRECT_LOAD, &instance) != VS_OK ||
        vs_instance_load_direct(instance, program, sizeof(program), VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                VS_DIRECT_LOAD_DEFAULT_ADDRESS) != VS_OK ||
        vs_instance_advance(instance, UINT64_C(20), &result) != VS_OK ||
        !result_is(&result, UINT64_C(20), UINT64_C(10), UINT64_C(10), UINT64_C(10),
                   UINT64_C(10), VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT) ||
        vs_instance_read_memory(instance, UINT32_C(0x06020000), word, sizeof(word)) != VS_OK ||
        word[0] != 0 || word[1] != 0 || word[2] != 0 || word[3] != UINT8_C(0x2a)) goto done;
    passed = 1;
done:
    if (instance != NULL) (void)vs_instance_destroy(&instance);
    CHECK(passed);
    return 1;
}

static int check_budget_and_loader_edges(void)
{
    static uint8_t max_image[VS_DIRECT_LOAD_IMAGE_CAPACITY];
    static const uint8_t loop[] = {0xaf, 0xfe, 0x00, 0x09}; /* BRA -2; NOP slot */
    uint8_t output[4] = {0xa5, 0xa5, 0xa5, 0xa5};
    uint8_t crossing[5] = {0xa5, 0xa5, 0xa5, 0xa5, 0xa5};
    vs_instance *instance = NULL;
    vs_advance_result result = {0};
    vs_advance_result sentinel;
    const uint32_t image_base = VS_DIRECT_LOAD_STACK_BASE -
                                (uint32_t)VS_DIRECT_LOAD_IMAGE_CAPACITY;

    for (size_t i = 0; i < sizeof(max_image); i += 2U) {
        max_image[i] = 0x00;
        max_image[i + 1U] = 0x09;
    }
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD, &instance) == VS_OK);
    CHECK(vs_instance_advance(instance, 0, &result) == VS_OK);
    CHECK(result_is(&result, 0, 0, 0, 0, 0, VS_ADVANCE_STOP_BUDGET_EXHAUSTED));
    CHECK(check_no_image(instance));
    CHECK(vs_instance_load_direct(instance, max_image, sizeof(max_image), image_base,
                                  VS_DIRECT_LOAD_STACK_BASE - UINT32_C(2)) == VS_OK);
    CHECK(vs_instance_read_memory(instance, VS_DIRECT_LOAD_STACK_BASE - UINT32_C(2),
                                  output, 2U) == VS_OK && output[0] == 0 && output[1] == 9);
    CHECK(vs_instance_advance(instance, 1, &result) == VS_OK);
    CHECK(result_is(&result, 1, 1, 1, 1, 1, VS_ADVANCE_STOP_BUDGET_EXHAUSTED));
    CHECK(vs_instance_load_direct(instance, max_image, sizeof(max_image), image_base,
                                  VS_DIRECT_LOAD_STACK_BASE) == VS_INVALID_ARGUMENT);
    CHECK(vs_instance_load_direct(instance, max_image, sizeof(max_image),
                                  VS_DIRECT_LOAD_STACK_BASE - UINT32_C(2),
                                  VS_DIRECT_LOAD_STACK_BASE - UINT32_C(2)) == VS_INVALID_ARGUMENT);
    CHECK(vs_instance_load_direct(instance, max_image, 4U,
                                  VS_DIRECT_LOAD_STACK_BASE - UINT32_C(2),
                                  VS_DIRECT_LOAD_STACK_BASE - UINT32_C(2)) == VS_INVALID_ARGUMENT);
    CHECK(vs_instance_load_direct(instance, max_image, 4U, UINT32_C(0x26000000),
                                  UINT32_C(0x26000000)) == VS_INVALID_ARGUMENT);
    CHECK(vs_instance_load_direct(instance, max_image, 4U, UINT32_C(0xfffffffe),
                                  UINT32_C(0xfffffffe)) == VS_INVALID_ARGUMENT);
    CHECK(vs_instance_load_direct(instance, max_image, sizeof(max_image) + 1U, image_base,
                                  VS_DIRECT_LOAD_STACK_BASE) == VS_LIMIT_EXCEEDED);
    CHECK(vs_instance_read_memory(instance, VS_DIRECT_LOAD_STACK_BASE, NULL, 0U) == VS_OK);
    CHECK(vs_instance_read_memory(instance, UINT32_C(0x26100000), NULL, 0U) == VS_OK);
    CHECK(vs_instance_read_memory(instance, UINT32_C(0x060fffff), NULL, 0U) == VS_OK);
    CHECK(vs_instance_read_memory(instance, UINT32_C(0x06100001), NULL, 0U) == VS_INVALID_ARGUMENT);
    (void)memset(output, UINT8_C(0xa5), sizeof(output));
    CHECK(vs_instance_read_memory(instance, UINT32_C(0xffffffff), output, 1U) == VS_INVALID_ARGUMENT);
    CHECK(output[0] == UINT8_C(0xa5) && output[1] == UINT8_C(0xa5) &&
          output[2] == UINT8_C(0xa5) && output[3] == UINT8_C(0xa5));
    CHECK(vs_instance_read_memory(instance, UINT32_C(0x060efffc), output, sizeof(output)) == VS_OK);
    CHECK(vs_instance_read_memory(instance, UINT32_C(0x260efffc), output, sizeof(output)) == VS_OK);
    CHECK(vs_instance_read_memory(instance, UINT32_C(0x060ffffc), crossing,
                                  sizeof(crossing)) == VS_INVALID_ARGUMENT);
    CHECK(crossing[0] == UINT8_C(0xa5) && crossing[1] == UINT8_C(0xa5) &&
          crossing[2] == UINT8_C(0xa5) && crossing[3] == UINT8_C(0xa5) &&
          crossing[4] == UINT8_C(0xa5));
    CHECK(output[0] == 0 && output[1] == 9 && output[2] == 0 && output[3] == 9);
    CHECK(vs_instance_load_direct(instance, loop, sizeof(loop), VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS) == VS_OK);
    CHECK(vs_instance_advance(instance, UINT64_C(4096), &result) == VS_OK);
    CHECK(result_is(&result, UINT64_C(4096), UINT64_C(4096), UINT64_C(4096), UINT64_C(4096),
                    UINT64_C(4096), VS_ADVANCE_STOP_BUDGET_EXHAUSTED));
    sentinel = result;
    CHECK(vs_instance_advance(instance, UINT64_C(4097), &result) == VS_LIMIT_EXCEEDED);
    CHECK(memcmp(&result, &sentinel, sizeof(result)) == 0);
    CHECK(vs_instance_destroy(&instance) == VS_OK);
    return 1;
}

int main(int argc, char **argv)
{
    if (argc == 3 && strcmp(argv[1], "--fixture") == 0) {
        const int passed = check_assembled_fixture(argv[2]);
        (void)puts("TAP version 13");
        (void)puts("1..1");
        (void)puts(passed ?
                   "ok 1 - assembled tracer writes independent results and halts after 94 attempts" :
                   "not ok 1 - assembled tracer writes independent results and halts after 94 attempts");
        return passed ? 0 : 1;
    }
    if (argc != 1) return 2;
    if (!check_profile_metadata()) return 1;
    if (!check_successful_load_clears_guest_state()) return 1;
    if (!check_public_literal_and_refusals()) return 1;
    if (!check_fault_classification()) return 1;
    if (!check_signed_comparison_extrema()) return 1;
    if (!check_branch_latch_and_failed_reload()) return 1;
    if (!check_jsr_target_latched_before_slot()) return 1;
    if (!check_budget_and_loader_edges()) return 1;
    (void)puts("direct-load contract passed");
    return 0;
}
