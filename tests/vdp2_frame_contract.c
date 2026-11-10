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

int main(void)
{
    const int passed = check_capability_and_copy_contract();
    (void)puts("TAP version 13");
    (void)puts("1..1");
    (void)puts(passed ? "ok 1 - guest-configured NBG0 frame is copied through the public API" :
                        "not ok 1 - guest-configured NBG0 frame is copied through the public API");
    return passed ? 0 : 1;
}
