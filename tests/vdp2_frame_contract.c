#include "virtuasaturn/core.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FRAME_BYTES ((size_t)320U * (size_t)224U * 2U)
#define FRAME_CANARY ((size_t)16U)
#define GUEST_BASE UINT32_C(0x06004000)
#define REG_BASE UINT32_C(0x05f80000)
#define VRAM_BASE UINT32_C(0x05e00000)

#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            (void)fprintf(stderr, "vdp2_frame_contract:%d: check failed: %s\n", \
                          __LINE__, #condition); \
            return 0; \
        } \
    } while (0)

typedef struct {
    uint32_t address;
    uint32_t value;
    size_t width;
} guest_store;

static const guest_store guest_setup[] = {
    {REG_BASE + UINT32_C(0x000), UINT32_C(0x8000), 2U}, /* TVMD */
    {REG_BASE + UINT32_C(0x00e), UINT32_C(0x0000), 2U}, /* RAMCTL */
    {REG_BASE + UINT32_C(0x010), UINT32_C(0x44ef), 2U}, /* CYCA0L */
    {REG_BASE + UINT32_C(0x012), UINT32_C(0xffff), 2U}, /* CYCA0U */
    {REG_BASE + UINT32_C(0x020), UINT32_C(0x0101), 2U}, /* BGON */
    {REG_BASE + UINT32_C(0x028), UINT32_C(0x0032), 2U}, /* CHCTLA */
    {REG_BASE + UINT32_C(0x03c), UINT32_C(0x0000), 2U}, /* MPOFN */
    {REG_BASE + UINT32_C(0x070), UINT32_C(0x0000), 2U}, /* SCXIN0 */
    {REG_BASE + UINT32_C(0x072), UINT32_C(0x0000), 2U}, /* SCXDN0 */
    {REG_BASE + UINT32_C(0x074), UINT32_C(0x0000), 2U}, /* SCYIN0 */
    {REG_BASE + UINT32_C(0x076), UINT32_C(0x0000), 2U}, /* SCYDN0 */
    {REG_BASE + UINT32_C(0x078), UINT32_C(0x00010000), 4U}, /* X increment */
    {REG_BASE + UINT32_C(0x07c), UINT32_C(0x00010000), 4U}, /* Y increment */
    {REG_BASE + UINT32_C(0x0f8), UINT32_C(0x0001), 2U}, /* PRINA */
    {VRAM_BASE, UINT32_C(0x001f), 2U} /* one red RGB555 pixel */
};

static void put_word(uint16_t *words, size_t index, uint16_t value)
{
    words[index] = value;
}

static int build_literal_guest(uint8_t *image, size_t capacity, size_t *out_size)
{
    enum { MAX_WORDS = 256, STORE_COUNT = (int)(sizeof(guest_setup) / sizeof(guest_setup[0])) };
    uint16_t words[MAX_WORDS] = {0};
    size_t address_loads[STORE_COUNT];
    size_t value_loads[STORE_COUNT];
    size_t instruction_words = 0U;

    for (size_t index = 0U; index < (size_t)STORE_COUNT; ++index) {
        address_loads[index] = instruction_words;
        put_word(words, instruction_words++, UINT16_C(0xd100)); /* MOV.L literal,R1 */
        value_loads[index] = instruction_words;
        put_word(words, instruction_words++, UINT16_C(0xd000)); /* MOV.L literal,R0 */
        put_word(words, instruction_words++, guest_setup[index].width == 2U ?
                 UINT16_C(0x2101) : UINT16_C(0x2102)); /* MOV.W/L R0,@R1 */
    }
    put_word(words, instruction_words++, UINT16_C(0xaffe)); /* BRA to itself */
    put_word(words, instruction_words++, UINT16_C(0x0009)); /* delayed branch slot */
    if ((instruction_words & 1U) != 0U) put_word(words, instruction_words++, UINT16_C(0x0009));

    const size_t literal_start = instruction_words;
    for (size_t index = 0U; index < (size_t)STORE_COUNT; ++index) {
        const size_t literal_indices[] = {literal_start + index * 4U,
                                          literal_start + index * 4U + 2U};
        const uint32_t literals[] = {guest_setup[index].address, guest_setup[index].value};
        for (size_t item = 0U; item < 2U; ++item) {
            const uint32_t instruction_address = GUEST_BASE + (uint32_t)(2U *
                                               (item == 0U ? address_loads[index] : value_loads[index]));
            const uint32_t pc_base = (instruction_address + UINT32_C(4)) & ~UINT32_C(3);
            const uint32_t literal_address = GUEST_BASE + (uint32_t)(2U * literal_indices[item]);
            if (literal_address < pc_base || ((literal_address - pc_base) & UINT32_C(3)) != 0U ||
                (literal_address - pc_base) / UINT32_C(4) > UINT32_C(255)) return 0;
            const uint16_t opcode = (uint16_t)((item == 0U ? UINT16_C(0xd100) : UINT16_C(0xd000)) |
                                  (uint16_t)((literal_address - pc_base) / UINT32_C(4)));
            put_word(words, item == 0U ? address_loads[index] : value_loads[index], opcode);
            put_word(words, literal_indices[item], (uint16_t)(literals[item] >> 16U));
            put_word(words, literal_indices[item] + 1U, (uint16_t)literals[item]);
        }
    }
    instruction_words = literal_start + (size_t)STORE_COUNT * 4U;
    if (instruction_words * 2U > capacity) return 0;
    for (size_t index = 0U; index < instruction_words; ++index) {
        image[index * 2U] = (uint8_t)(words[index] >> 8U);
        image[index * 2U + 1U] = (uint8_t)words[index];
    }
    *out_size = instruction_words * 2U;
    return 1;
}

static int check_capability_and_copy_contract(void)
{
    vs_video_capability_info capability = {0};
    vs_video_frame_info info = {UINT32_C(0xaaaaaaaa), UINT32_C(0xbbbbbbbb),
                                UINT32_C(0xcccccccc), UINT64_C(0xdddddddddddddddd)};
    vs_video_frame_info sentinel_info = info;
    vs_advance_result result = {0};
    vs_instance *instance = NULL;
    vs_instance *legacy = NULL;
    uint8_t guest[1024] = {0};
    uint8_t *pixels = malloc(FRAME_BYTES + FRAME_CANARY);
    size_t guest_size = 0U;

    CHECK(pixels != NULL);
    CHECK(vs_video_capability(VS_PROFILE_DIRECT_LOAD, &capability) == VS_OK);
    CHECK(capability.available == 1U && capability.format == VS_VIDEO_FORMAT_RGB555_BE &&
          capability.width == 320U && capability.height == 224U);
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD, &instance) == VS_OK);
    (void)memset(pixels, 0xa5, FRAME_BYTES + FRAME_CANARY);
    CHECK(vs_instance_copy_video_frame(instance, pixels, FRAME_BYTES, &info) == VS_NOT_READY);
    CHECK(memcmp(&info, &sentinel_info, sizeof(info)) == 0);
    for (size_t index = 0U; index < FRAME_BYTES + FRAME_CANARY; ++index) CHECK(pixels[index] == 0xa5U);
    CHECK(vs_instance_copy_video_frame(instance, pixels, FRAME_BYTES - 1U, &info) == VS_LIMIT_EXCEEDED);
    CHECK(memcmp(&info, &sentinel_info, sizeof(info)) == 0 && pixels[0] == 0xa5U);
    CHECK(vs_instance_copy_video_frame(NULL, pixels, FRAME_BYTES, &info) == VS_INVALID_ARGUMENT);
    CHECK(vs_instance_copy_video_frame(instance, NULL, FRAME_BYTES, &info) == VS_INVALID_ARGUMENT);
    CHECK(vs_instance_copy_video_frame(instance, pixels, FRAME_BYTES, NULL) == VS_INVALID_ARGUMENT);
    CHECK(memcmp(&info, &sentinel_info, sizeof(info)) == 0 && pixels[0] == 0xa5U);

    CHECK(build_literal_guest(guest, sizeof(guest), &guest_size));
    CHECK(vs_instance_load_direct(instance, guest, guest_size, GUEST_BASE, GUEST_BASE) == VS_OK);
    CHECK(vs_instance_advance(instance, UINT64_C(1024), &result) == VS_OK);
    CHECK(result.consumed_ticks == UINT64_C(1024) && result.total_ticks == UINT64_C(1024) &&
          result.total_instructions == UINT64_C(1024) &&
          result.stop_reason == VS_ADVANCE_STOP_BUDGET_EXHAUSTED);

    CHECK(vs_instance_copy_video_frame(instance, pixels, FRAME_BYTES + FRAME_CANARY, &info) == VS_OK);
    CHECK(info.width == 320U && info.height == 224U && info.row_stride_bytes == 640U &&
          info.frame_id == UINT64_C(1));
    CHECK(pixels[0] == 0x00U && pixels[1] == 0x1fU);
    CHECK(pixels[2] == 0x00U && pixels[3] == 0x00U);
    CHECK(pixels[(size_t)319U * 2U] == 0U && pixels[(size_t)319U * 2U + 1U] == 0U);
    CHECK(pixels[640U] == 0U && pixels[641U] == 0U);
    for (size_t index = FRAME_BYTES; index < FRAME_BYTES + FRAME_CANARY; ++index)
        CHECK(pixels[index] == 0xa5U);

    CHECK(vs_instance_reset(instance) == VS_OK);
    info = sentinel_info;
    CHECK(vs_instance_copy_video_frame(instance, pixels, FRAME_BYTES, &info) == VS_NOT_READY);
    CHECK(memcmp(&info, &sentinel_info, sizeof(info)) == 0);
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_DIAGNOSTIC, &legacy) == VS_OK);
    CHECK(vs_instance_copy_video_frame(legacy, pixels, FRAME_BYTES, &info) == VS_UNSUPPORTED);
    CHECK(memcmp(&info, &sentinel_info, sizeof(info)) == 0);
    CHECK(vs_instance_destroy(&legacy) == VS_OK);
    CHECK(vs_instance_destroy(&instance) == VS_OK);
    free(pixels);
    return 1;
}

static int read_bounded_fixture(const char *path, uint8_t *image, size_t capacity,
                                size_t *out_size)
{
    FILE *stream = fopen(path, "rb");
    size_t amount;
    int read_error;
    int close_error;

    if (stream == NULL) return 0;
    amount = fread(image, 1U, capacity + 1U, stream);
    read_error = ferror(stream);
    close_error = fclose(stream);
    if (read_error != 0 || close_error != 0 || amount == 0U || amount > capacity) return 0;
    *out_size = amount;
    return 1;
}

static uint32_t read_u32_be_test(const uint8_t bytes[4])
{
    return ((uint32_t)bytes[0] << 24U) | ((uint32_t)bytes[1] << 16U) |
           ((uint32_t)bytes[2] << 8U) | (uint32_t)bytes[3];
}

static int frame_word_is(const uint8_t *pixels, size_t x, size_t y, uint16_t expected)
{
    const size_t offset = y * 640U + x * 2U;
    return pixels[offset] == (uint8_t)(expected >> 8U) &&
           pixels[offset + 1U] == (uint8_t)expected;
}

static int check_assembled_fixture(const char *path, int wrong_pixel)
{
    static const uint64_t total_bound = UINT64_C(2000000);
    static const uint32_t completion_value = UINT32_C(0x56535031);
    uint8_t image[VS_DIRECT_LOAD_IMAGE_CAPACITY + 1U];
    uint8_t marker_bytes[4] = {0};
    uint8_t *pixels = malloc(FRAME_BYTES + FRAME_CANARY);
    size_t image_size = 0U;
    uint64_t attempted = 0U;
    uint64_t marker_tick = 0U;
    uint64_t target_frame = 0U;
    int marker_seen = 0;
    vs_instance *instance = NULL;
    vs_advance_result result = {0};
    vs_video_frame_info info = {0};
    vs_status copy_status = VS_NOT_READY;

    CHECK(pixels != NULL);
    CHECK(read_bounded_fixture(path, image, VS_DIRECT_LOAD_IMAGE_CAPACITY, &image_size));
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD, &instance) == VS_OK);
    CHECK(vs_instance_load_direct(instance, image, image_size, GUEST_BASE, GUEST_BASE) == VS_OK);
    (void)memset(pixels, 0xa5, FRAME_BYTES + FRAME_CANARY);

    while (attempted < total_bound) {
        const uint64_t remaining = total_bound - attempted;
        const uint64_t request = remaining < VS_DIRECT_LOAD_TICKS_PER_CALL ?
                                 remaining : VS_DIRECT_LOAD_TICKS_PER_CALL;
        CHECK(vs_instance_advance(instance, request, &result) == VS_OK);
        CHECK(result.consumed_ticks != 0U && result.consumed_ticks <= request &&
              result.stop_reason != VS_ADVANCE_STOP_GUEST_FAULT &&
              result.fault_kind == VS_GUEST_FAULT_NONE);
        attempted += result.consumed_ticks;
        CHECK(attempted <= total_bound && result.total_ticks == attempted &&
              result.total_instructions == attempted);
        CHECK(vs_instance_read_memory(instance, UINT32_C(0x06020100), marker_bytes,
                                      sizeof(marker_bytes)) == VS_OK);
        if (!marker_seen && read_u32_be_test(marker_bytes) == completion_value) {
            marker_seen = 1;
            marker_tick = attempted;
            target_frame = marker_tick / UINT64_C(1024) +
                           (marker_tick % UINT64_C(1024) == 0U ? UINT64_C(0) : UINT64_C(1));
        }
        if (marker_seen) {
            copy_status = vs_instance_copy_video_frame(instance, pixels,
                                                        FRAME_BYTES + FRAME_CANARY, &info);
            CHECK(copy_status == VS_OK || copy_status == VS_NOT_READY);
            if (copy_status == VS_OK && info.frame_id >= target_frame) break;
        }
        CHECK(result.stop_reason == VS_ADVANCE_STOP_BUDGET_EXHAUSTED);
    }
    CHECK(marker_seen && copy_status == VS_OK && info.frame_id >= target_frame);
    CHECK(info.width == 320U && info.height == 224U && info.row_stride_bytes == 640U);
    CHECK(frame_word_is(pixels, 0U, 0U, wrong_pixel ? UINT16_C(0x001e) : UINT16_C(0x001f)));
    CHECK(frame_word_is(pixels, 1U, 0U, UINT16_C(0x03e0)));
    CHECK(frame_word_is(pixels, 0U, 1U, UINT16_C(0x7c00)));
    CHECK(frame_word_is(pixels, 0U, 223U, UINT16_C(0x03ff)));
    CHECK(frame_word_is(pixels, 319U, 223U, UINT16_C(0x7fff)));
    CHECK(frame_word_is(pixels, 2U, 0U, UINT16_C(0x0000)));
    for (size_t index = FRAME_BYTES; index < FRAME_BYTES + FRAME_CANARY; ++index)
        CHECK(pixels[index] == 0xa5U);
    CHECK(vs_instance_destroy(&instance) == VS_OK);
    free(pixels);
    return 1;
}

int main(int argc, char **argv)
{
    const int have_fixture = argc >= 3 && strcmp(argv[1], "--fixture") == 0;
    const int wrong_pixel = argc == 4 && strcmp(argv[3], "--wrong-pixel") == 0;
    int literal_passed;
    int fixture_passed = 1;

    if ((!have_fixture && argc != 1) || (have_fixture && argc != 3 && !wrong_pixel)) return 2;
    literal_passed = check_capability_and_copy_contract();
    if (have_fixture) fixture_passed = check_assembled_fixture(argv[2], wrong_pixel);
    (void)puts("TAP version 13");
    (void)puts(have_fixture ? "1..2" : "1..1");
    (void)puts(literal_passed ?
               "ok 1 - literal guest configures NBG0 through the public API" :
               "not ok 1 - literal guest configures NBG0 through the public API");
    if (have_fixture) {
        (void)puts(fixture_passed ?
                   "ok 2 - assembled bitmap fixture matches independent crop literals" :
                   "not ok 2 - assembled bitmap fixture matches independent crop literals");
    }
    return literal_passed && fixture_passed ? 0 : 1;
}
