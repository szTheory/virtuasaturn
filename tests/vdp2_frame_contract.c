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

static int frame_word_is(const uint8_t *pixels, size_t x, size_t y, uint16_t expected);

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
    {VRAM_BASE, UINT32_C(0x801f), 2U} /* red with bit 15 set; N0TPON ignores it */
};

static void put_word(uint16_t *words, size_t index, uint16_t value)
{
    words[index] = value;
}

static int encode_pc_relative_load(uint16_t *words, size_t instruction_index,
                                   uint32_t register_index, size_t literal_index)
{
    const uint32_t instruction_address = GUEST_BASE + (uint32_t)(2U * instruction_index);
    const uint32_t pc_base = (instruction_address + UINT32_C(4)) & ~UINT32_C(3);
    const uint32_t literal_address = GUEST_BASE + (uint32_t)(2U * literal_index);

    if (literal_address < pc_base || ((literal_address - pc_base) & UINT32_C(3)) != 0U ||
        (literal_address - pc_base) / UINT32_C(4) > UINT32_C(255)) return 0;
    put_word(words, instruction_index,
             (uint16_t)(UINT16_C(0xd000) | (uint16_t)(register_index << 8U) |
                        (uint16_t)((literal_address - pc_base) / UINT32_C(4))));
    return 1;
}

static void put_long_literal(uint16_t *words, size_t index, uint32_t value)
{
    put_word(words, index, (uint16_t)(value >> 16U));
    put_word(words, index + 1U, (uint16_t)value);
}

static int encode_branch_to(uint16_t *words, size_t instruction_index, size_t target_index)
{
    const int64_t displacement = (int64_t)target_index - (int64_t)instruction_index - INT64_C(2);
    if (displacement < -INT64_C(2048) || displacement > INT64_C(2047)) return 0;
    put_word(words, instruction_index,
             (uint16_t)(UINT16_C(0xa000) | (uint16_t)((uint64_t)displacement & UINT64_C(0x0fff))));
    return 1;
}

static int build_guest_from_stores(uint8_t *image, size_t capacity, size_t *out_size,
                                   const guest_store *stores, size_t store_count)
{
    enum { MAX_WORDS = 8192, MAX_STORES = 32 };
    uint16_t words[MAX_WORDS] = {0};
    size_t address_loads[MAX_STORES];
    size_t value_loads[MAX_STORES];
    size_t instruction_words = 0U;

    if (stores == NULL || store_count == 0U || store_count > MAX_STORES) return 0;
    for (size_t index = 0U; index < store_count; ++index) {
        address_loads[index] = instruction_words;
        put_word(words, instruction_words++, UINT16_C(0xd100)); /* MOV.L literal,R1 */
        value_loads[index] = instruction_words;
        put_word(words, instruction_words++, UINT16_C(0xd000)); /* MOV.L literal,R0 */
        put_word(words, instruction_words++, stores[index].width == 1U ? UINT16_C(0x2100) :
                 (stores[index].width == 2U ? UINT16_C(0x2101) : UINT16_C(0x2102)));
    }
    put_word(words, instruction_words++, UINT16_C(0xaffe)); /* BRA to itself */
    put_word(words, instruction_words++, UINT16_C(0x0009)); /* delayed branch slot */
    if ((instruction_words & 1U) != 0U) put_word(words, instruction_words++, UINT16_C(0x0009));

    const size_t literal_start = instruction_words;
    for (size_t index = 0U; index < store_count; ++index) {
        const size_t literal_indices[] = {literal_start + index * 4U,
                                          literal_start + index * 4U + 2U};
        const uint32_t literals[] = {stores[index].address, stores[index].value};
        for (size_t item = 0U; item < 2U; ++item) {
            if (!encode_pc_relative_load(words,
                                         item == 0U ? address_loads[index] : value_loads[index],
                                         item == 0U ? UINT32_C(1) : UINT32_C(0),
                                         literal_indices[item])) return 0;
            put_long_literal(words, literal_indices[item], literals[item]);
        }
    }
    instruction_words = literal_start + store_count * 4U;
    if (instruction_words * 2U > capacity) return 0;
    for (size_t index = 0U; index < instruction_words; ++index) {
        image[index * 2U] = (uint8_t)(words[index] >> 8U);
        image[index * 2U + 1U] = (uint8_t)words[index];
    }
    *out_size = instruction_words * 2U;
    return 1;
}

static int build_literal_guest(uint8_t *image, size_t capacity, size_t *out_size)
{
    return build_guest_from_stores(image, capacity, out_size, guest_setup,
                                   sizeof(guest_setup) / sizeof(guest_setup[0]));
}

static int build_literal_guest_override(uint8_t *image, size_t capacity, size_t *out_size,
                                        uint32_t address, uint32_t value, size_t width)
{
    guest_store stores[sizeof(guest_setup) / sizeof(guest_setup[0])];
    int found = 0;

    (void)memcpy(stores, guest_setup, sizeof(guest_setup));
    for (size_t index = 0U; index < sizeof(stores) / sizeof(stores[0]); ++index) {
        if (stores[index].address == address) {
            stores[index].value = value;
            stores[index].width = width;
            found = 1;
            break;
        }
    }
    return found && build_guest_from_stores(image, capacity, out_size, stores,
                                            sizeof(stores) / sizeof(stores[0]));
}

static int build_guest_with_extra_stores(uint8_t *image, size_t capacity, size_t *out_size,
                                         const guest_store *extra, size_t extra_count)
{
    guest_store stores[32];
    const size_t base_count = sizeof(guest_setup) / sizeof(guest_setup[0]);

    if (extra == NULL || extra_count == 0U || base_count + extra_count > 32U) return 0;
    (void)memcpy(stores, guest_setup, sizeof(guest_setup));
    (void)memcpy(stores + base_count, extra, extra_count * sizeof(*extra));
    return build_guest_from_stores(image, capacity, out_size, stores, base_count + extra_count);
}

static int build_boundary_fault_guest(uint8_t *image, size_t capacity, size_t *out_size,
                                     uint32_t address, uint32_t value, size_t width)
{
    enum { FAULT_INDEX = 1088, MAX_WORDS = 2048 };
    uint16_t words[MAX_WORDS] = {0};
    size_t address_loads[sizeof(guest_setup) / sizeof(guest_setup[0])];
    size_t value_loads[sizeof(guest_setup) / sizeof(guest_setup[0])];
    size_t cursor = 0U;

    for (size_t index = 0U; index < sizeof(guest_setup) / sizeof(guest_setup[0]); ++index) {
        address_loads[index] = cursor;
        put_word(words, cursor++, UINT16_C(0xd100));
        value_loads[index] = cursor;
        put_word(words, cursor++, UINT16_C(0xd000));
        put_word(words, cursor++, guest_setup[index].width == 1U ? UINT16_C(0x2100) :
                 (guest_setup[index].width == 2U ? UINT16_C(0x2101) : UINT16_C(0x2102)));
    }

    CHECK(cursor == 45U);
    CHECK(encode_branch_to(words, cursor++, 108U)); /* skip the setup literal pool */
    put_word(words, cursor++, UINT16_C(0x0009));
    put_word(words, cursor++, UINT16_C(0x0009));
    cursor = 48U;

    for (size_t index = 0U; index < sizeof(guest_setup) / sizeof(guest_setup[0]); ++index) {
        const size_t literal_indices[] = {48U + index * 4U, 48U + index * 4U + 2U};
        const uint32_t literals[] = {guest_setup[index].address, guest_setup[index].value};
        if (!encode_pc_relative_load(words, address_loads[index], UINT32_C(1), literal_indices[0]) ||
            !encode_pc_relative_load(words, value_loads[index], UINT32_C(0), literal_indices[1]))
            return 0;
        put_long_literal(words, literal_indices[0], literals[0]);
        put_long_literal(words, literal_indices[1], literals[1]);
    }
    put_word(words, 108U, UINT16_C(0xde01)); /* MOV.L literal,R14 */
    put_word(words, 109U, UINT16_C(0xdd02)); /* MOV.L literal,R13 */
    CHECK(encode_branch_to(words, 110U, 116U));
    put_word(words, 111U, UINT16_C(0x0009));
    put_long_literal(words, 112U, address);
    put_long_literal(words, 114U, value);
    for (size_t index = 116U; index < FAULT_INDEX; ++index)
        put_word(words, index, UINT16_C(0x0009));
    put_word(words, FAULT_INDEX,
             (uint16_t)(UINT16_C(0x2000) | (UINT16_C(14) << 8U) |
                        (UINT16_C(13) << 4U) | (uint16_t)(width == 1U ? 0U :
                        (width == 2U ? 1U : 2U))));
    if ((FAULT_INDEX + 1U) * 2U > capacity) return 0;
    for (size_t index = 0U; index <= FAULT_INDEX; ++index) {
        image[index * 2U] = (uint8_t)(words[index] >> 8U);
        image[index * 2U + 1U] = (uint8_t)words[index];
    }
    *out_size = (FAULT_INDEX + 1U) * 2U;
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

    sentinel_info = info;
    /* Refusals after publication preserve every caller byte and guest progress. */
    (void)memset(pixels, 0xa5, FRAME_BYTES + FRAME_CANARY);
    CHECK(vs_instance_copy_video_frame(instance, pixels, 0U, &info) == VS_LIMIT_EXCEEDED);
    CHECK(vs_instance_copy_video_frame(instance, pixels, FRAME_BYTES - 1U, &info) == VS_LIMIT_EXCEEDED);
    CHECK(vs_instance_copy_video_frame(instance, pixels, FRAME_BYTES, NULL) == VS_INVALID_ARGUMENT);
    CHECK(vs_instance_copy_video_frame(instance, NULL, FRAME_BYTES, &info) == VS_INVALID_ARGUMENT);
    CHECK(memcmp(&info, &sentinel_info, sizeof(info)) == 0);
    for (size_t index = 0U; index < FRAME_BYTES + FRAME_CANARY; ++index)
        CHECK(pixels[index] == 0xa5U);
    CHECK(vs_instance_advance(instance, UINT64_C(0), &result) == VS_OK &&
          result.total_ticks == UINT64_C(1024) && result.total_instructions == UINT64_C(1024));
    CHECK(vs_instance_copy_video_frame(instance, pixels, FRAME_BYTES, &info) == VS_OK);
    CHECK(memcmp(&info, &sentinel_info, sizeof(info)) == 0 && pixels[0] == 0x00U &&
          pixels[1] == 0x1fU);
    (void)memset(pixels + FRAME_BYTES - sizeof(info), 0x5a, sizeof(info));
    CHECK(vs_instance_copy_video_frame(instance, pixels, FRAME_BYTES,
                                       (vs_video_frame_info *)(void *)(pixels + FRAME_BYTES - sizeof(info))) ==
          VS_INVALID_ARGUMENT);
    for (size_t index = FRAME_BYTES - sizeof(info); index < FRAME_BYTES; ++index)
        CHECK(pixels[index] == 0x5aU);
    (void)memset(pixels, 0xa5, FRAME_BYTES + FRAME_CANARY);
    CHECK(vs_instance_load_direct(instance, guest, guest_size,
                                  VS_DIRECT_LOAD_STACK_BASE, VS_DIRECT_LOAD_STACK_BASE) ==
          VS_INVALID_ARGUMENT);
    info = sentinel_info;
    CHECK(vs_instance_copy_video_frame(instance, pixels, FRAME_BYTES, &info) == VS_OK);
    CHECK(info.frame_id == UINT64_C(1) && pixels[0] == 0x00U && pixels[1] == 0x1fU);

    CHECK(vs_instance_load_direct(instance, guest, guest_size, GUEST_BASE, GUEST_BASE) == VS_OK);
    info = sentinel_info;
    (void)memset(pixels, 0xa5, FRAME_BYTES);
    CHECK(vs_instance_copy_video_frame(instance, pixels, FRAME_BYTES, &info) == VS_NOT_READY);
    CHECK(memcmp(&info, &sentinel_info, sizeof(info)) == 0 && pixels[0] == 0xa5U);
    CHECK(vs_instance_advance(instance, UINT64_C(1024), &result) == VS_OK &&
          result.total_ticks == UINT64_C(1024));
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

static int check_guest_configuration_variants(void)
{
    static const struct {
        uint32_t address;
        uint32_t value;
        size_t width;
        vs_status expected_status;
        uint16_t expected_pixel;
    } variants[] = {
        {REG_BASE + UINT32_C(0x000), UINT32_C(0x0000), 2U, VS_OK, UINT16_C(0x0000)},
        {REG_BASE + UINT32_C(0x020), UINT32_C(0x0000), 2U, VS_OK, UINT16_C(0x0000)},
        /* BDCLMD is defined, but outside the renderer's exact admitted tuple. */
        {REG_BASE + UINT32_C(0x000), UINT32_C(0x8100), 2U, VS_UNSUPPORTED, UINT16_C(0x001f)},
        {REG_BASE + UINT32_C(0x00e), UINT32_C(0x0100), 2U, VS_UNSUPPORTED, UINT16_C(0x001f)},
        {REG_BASE + UINT32_C(0x010), UINT32_C(0x44ee), 2U, VS_UNSUPPORTED, UINT16_C(0x001f)},
        {REG_BASE + UINT32_C(0x028), UINT32_C(0x0033), 2U, VS_UNSUPPORTED, UINT16_C(0x001f)},
        {REG_BASE + UINT32_C(0x03c), UINT32_C(0x0001), 2U, VS_UNSUPPORTED, UINT16_C(0x001f)},
        {REG_BASE + UINT32_C(0x070), UINT32_C(0x0001), 2U, VS_UNSUPPORTED, UINT16_C(0x001f)},
        {REG_BASE + UINT32_C(0x078), UINT32_C(0x0002), 2U, VS_UNSUPPORTED, UINT16_C(0x001f)}
    };
    uint8_t guest[1024] = {0};
    uint8_t *pixels = malloc(FRAME_BYTES);
    size_t guest_size = 0U;
    vs_instance *instance = NULL;
    vs_video_frame_info info;
    vs_advance_result result;

    CHECK(pixels != NULL);
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD, &instance) == VS_OK);
    for (size_t variant = 0U; variant < sizeof(variants) / sizeof(variants[0]); ++variant) {
        CHECK(build_literal_guest_override(guest, sizeof(guest), &guest_size,
                                           variants[variant].address,
                                           variants[variant].value,
                                           variants[variant].width));
        CHECK(vs_instance_load_direct(instance, guest, guest_size, GUEST_BASE, GUEST_BASE) == VS_OK);
        CHECK(vs_instance_advance(instance, UINT64_C(1024), &result) == VS_OK &&
              result.consumed_ticks == UINT64_C(1024) && result.total_ticks == UINT64_C(1024) &&
              result.stop_reason == VS_ADVANCE_STOP_BUDGET_EXHAUSTED);
        (void)memset(pixels, 0xa5, FRAME_BYTES);
        info = (vs_video_frame_info){UINT32_C(0xaaaaaaaa), UINT32_C(0xbbbbbbbb),
                                     UINT32_C(0xcccccccc), UINT64_C(0xdddddddddddddddd)};
        if (variants[variant].expected_status == VS_UNSUPPORTED) {
            const vs_video_frame_info sentinel = info;
            CHECK(vs_instance_copy_video_frame(instance, pixels, FRAME_BYTES, &info) == VS_UNSUPPORTED);
            CHECK(memcmp(&info, &sentinel, sizeof(info)) == 0 && pixels[0] == 0xa5U &&
                  pixels[FRAME_BYTES - 1U] == 0xa5U);
        } else {
            CHECK(vs_instance_copy_video_frame(instance, pixels, FRAME_BYTES, &info) == VS_OK);
            CHECK(info.frame_id == UINT64_C(1) && info.row_stride_bytes == 640U);
            CHECK(frame_word_is(pixels, 0U, 0U, variants[variant].expected_pixel));
            if (variants[variant].expected_pixel == UINT16_C(0x0000))
                CHECK(frame_word_is(pixels, 319U, 223U, UINT16_C(0x0000)));
        }
    }
    CHECK(vs_instance_destroy(&instance) == VS_OK);
    free(pixels);

    {
        const guest_store extra[] = {
            {UINT32_C(0x25e00000), UINT32_C(0x001f0000), 4U},
            {UINT32_C(0x25e3fffc), UINT32_C(0x12345678), 4U}
        };
        vs_instance *alias_instance = NULL;
        uint8_t alias_guest[1024] = {0};
        size_t alias_size = 0U;
        uint8_t *alias_pixels = malloc(FRAME_BYTES);
        vs_video_frame_info alias_info = {0};
        vs_advance_result alias_result = {0};
        CHECK(alias_pixels != NULL);
        CHECK(build_guest_with_extra_stores(alias_guest, sizeof(alias_guest), &alias_size,
                                            extra, sizeof(extra) / sizeof(extra[0])));
        CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD, &alias_instance) == VS_OK);
        CHECK(vs_instance_load_direct(alias_instance, alias_guest, alias_size,
                                      GUEST_BASE, GUEST_BASE) == VS_OK);
        CHECK(vs_instance_advance(alias_instance, UINT64_C(1024), &alias_result) == VS_OK &&
              alias_result.stop_reason == VS_ADVANCE_STOP_BUDGET_EXHAUSTED);
        CHECK(vs_instance_copy_video_frame(alias_instance, alias_pixels, FRAME_BYTES,
                                           &alias_info) == VS_OK);
        CHECK(frame_word_is(alias_pixels, 0U, 0U, UINT16_C(0x001f)) &&
              frame_word_is(alias_pixels, 1U, 0U, UINT16_C(0x0000)));
        CHECK(vs_instance_destroy(&alias_instance) == VS_OK);
        free(alias_pixels);
    }
    return 1;
}

static int check_transactional_boundary_faults(void)
{
    static const struct {
        uint32_t address;
        uint32_t value;
        size_t width;
    } cases[] = {
        /* TVMD's first half is display-on; the following halfword is invalid.
           A partial long write would turn off the visible red pixel. */
        {REG_BASE + UINT32_C(0x000), UINT32_C(0x00000000), 4U},
        /* Reserved BGON bit 13 must not clear NBG0's enable bit. */
        {REG_BASE + UINT32_C(0x020), UINT32_C(0x2000), 2U},
        /* Reserved CHCTLA bit 14 must not replace the admitted bitmap mode. */
        {REG_BASE + UINT32_C(0x028), UINT32_C(0x4000), 2U},
        {VRAM_BASE + UINT32_C(0x000001), UINT32_C(0x00000000), 1U},
        {VRAM_BASE + UINT32_C(0x000000), UINT32_C(0x00000000), 1U}
    };
    uint8_t *pixels = malloc(FRAME_BYTES);
    uint8_t guest[VS_DIRECT_LOAD_IMAGE_CAPACITY];
    size_t guest_size = 0U;
    vs_video_frame_info info = {0};
    vs_advance_result result = {0};
    vs_instance *instance = NULL;

    CHECK(pixels != NULL);
    for (size_t index = 0U; index < sizeof(cases) / sizeof(cases[0]); ++index) {
        CHECK(build_boundary_fault_guest(guest, sizeof(guest), &guest_size,
                                         cases[index].address, cases[index].value,
                                         cases[index].width));
        CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD, &instance) == VS_OK);
        CHECK(vs_instance_load_direct(instance, guest, guest_size, GUEST_BASE, GUEST_BASE) == VS_OK);
        CHECK(vs_instance_advance(instance, UINT64_C(1024), &result) == VS_OK);
        if (!(result.consumed_ticks == UINT64_C(1024) && result.total_ticks == UINT64_C(1024) &&
              result.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT &&
              result.fault_kind == VS_GUEST_FAULT_DATA_RANGE)) {
            (void)fprintf(stderr, "boundary case %zu: consumed=%llu total=%llu stop=%u fault=%u address=%08x\n",
                          index, (unsigned long long)result.consumed_ticks,
                          (unsigned long long)result.total_ticks, (unsigned int)result.stop_reason,
                          (unsigned int)result.fault_kind, result.fault_address);
        }
        CHECK(result.consumed_ticks == UINT64_C(1024) && result.total_ticks == UINT64_C(1024) &&
              result.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT &&
              result.fault_kind == VS_GUEST_FAULT_DATA_RANGE);
        CHECK(vs_instance_copy_video_frame(instance, pixels, FRAME_BYTES, &info) == VS_OK);
        CHECK(info.frame_id == UINT64_C(1) && frame_word_is(pixels, 0U, 0U, UINT16_C(0x001f)));
        CHECK(vs_instance_destroy(&instance) == VS_OK);
    }
    free(pixels);
    return 1;
}

static int check_chunk_invariance_and_device_fetch(void)
{
    static const uint64_t chunks[] = {37U, 987U, 1U, 2000U, 1071U};
    uint8_t guest[1024] = {0};
    uint8_t *whole_pixels = malloc(FRAME_BYTES);
    uint8_t *split_pixels = malloc(FRAME_BYTES);
    size_t guest_size = 0U;
    vs_video_frame_info whole_info = {0};
    vs_video_frame_info split_info = {0};
    vs_advance_result result = {0};
    vs_instance *whole = NULL;
    vs_instance *split = NULL;

    CHECK(whole_pixels != NULL && split_pixels != NULL);
    CHECK(build_literal_guest(guest, sizeof(guest), &guest_size));
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD, &whole) == VS_OK);
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD, &split) == VS_OK);
    CHECK(vs_instance_load_direct(whole, guest, guest_size, GUEST_BASE, GUEST_BASE) == VS_OK);
    CHECK(vs_instance_load_direct(split, guest, guest_size, GUEST_BASE, GUEST_BASE) == VS_OK);
    CHECK(vs_instance_advance(whole, UINT64_C(4096), &result) == VS_OK &&
          result.total_ticks == UINT64_C(4096));
    for (size_t index = 0U; index < sizeof(chunks) / sizeof(chunks[0]); ++index) {
        CHECK(vs_instance_advance(split, chunks[index], &result) == VS_OK &&
              result.requested_ticks == chunks[index]);
    }
    CHECK(vs_instance_advance(split, UINT64_C(0), &result) == VS_OK &&
          result.consumed_ticks == 0U && result.total_ticks == UINT64_C(4096));
    CHECK(vs_instance_copy_video_frame(whole, whole_pixels, FRAME_BYTES, &whole_info) == VS_OK);
    CHECK(vs_instance_copy_video_frame(split, split_pixels, FRAME_BYTES, &split_info) == VS_OK);
    CHECK(whole_info.frame_id == UINT64_C(4) &&
          memcmp(&whole_info, &split_info, sizeof(whole_info)) == 0 &&
          memcmp(whole_pixels, split_pixels, FRAME_BYTES) == 0);
    CHECK(vs_instance_destroy(&whole) == VS_OK && vs_instance_destroy(&split) == VS_OK);
    free(whole_pixels);
    free(split_pixels);

    {
        uint8_t fetch_program[] = {
            UINT8_C(0xd1), UINT8_C(0x01), UINT8_C(0x41), UINT8_C(0x0b), /* JSR @R1 */
            UINT8_C(0x00), UINT8_C(0x09), UINT8_C(0x00), UINT8_C(0x09),
            UINT8_C(0x05), UINT8_C(0xe0), UINT8_C(0x00), UINT8_C(0x00)
        };
        vs_instance *fetch_instance = NULL;
        for (size_t target = 0U; target < 2U; ++target) {
        const uint32_t address = target == 0U ? VRAM_BASE : REG_BASE;
        fetch_program[9] = target == 0U ? UINT8_C(0xe0) : UINT8_C(0xf8);
        CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD, &fetch_instance) == VS_OK);
        CHECK(vs_instance_load_direct(fetch_instance, fetch_program, sizeof(fetch_program),
                                      GUEST_BASE, GUEST_BASE) == VS_OK);
        CHECK(vs_instance_advance(fetch_instance, UINT64_C(8), &result) == VS_OK &&
              result.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT &&
              result.fault_kind == VS_GUEST_FAULT_FETCH_RANGE &&
              result.consumed_ticks == UINT64_C(4) && result.total_instructions == UINT64_C(4) &&
              result.fault_address_valid && result.fault_address == address);
        CHECK(vs_instance_destroy(&fetch_instance) == VS_OK);
        }
    }
    return 1;
}

static int check_boundary_transitions(void)
{
    /* One valid frame, a guest transition exactly at attempt 2048, then recovery
       exactly at 3072. Each phase is compared across different call chunking. */
    static const uint32_t offsets[] = {0x028U, 0x000U, 0x020U};
    static const uint32_t changed[] = {0x0033U, 0x0000U, 0x0000U};
    static const uint32_t restored[] = {0x0032U, 0x8000U, 0x0101U};
    uint8_t guest[VS_DIRECT_LOAD_IMAGE_CAPACITY];
    uint16_t tail[3142] = {0};
    uint8_t *pixels = malloc(FRAME_BYTES);
    uint8_t *other_pixels = malloc(FRAME_BYTES);
    CHECK(pixels != NULL && other_pixels != NULL);
    for (size_t mode = 0U; mode < 3U; ++mode) {
        size_t size = 0U;
        vs_instance *whole = NULL;
        vs_instance *split = NULL;
        vs_advance_result result = {0};
        vs_video_frame_info info = {0};
        vs_video_frame_info other_info = {0};
        CHECK(build_boundary_fault_guest(guest, sizeof(guest), &size,
                                          REG_BASE + offsets[mode], changed[mode], 2U));
        for (size_t index = 0U; index < size / 2U; ++index)
            tail[index] = (uint16_t)((uint16_t)guest[index * 2U] << 8U | guest[index * 2U + 1U]);
        const uint16_t store = tail[1088U];
        for (size_t index = 1088U; index < 3142U; ++index) tail[index] = UINT16_C(0x0009);
        tail[2112U] = store;
        CHECK(encode_pc_relative_load(tail, 3135U, 13U, 3140U));
        tail[3136U] = store;
        tail[3137U] = UINT16_C(0xaffe);
        put_long_literal(tail, 3140U, restored[mode]);
        size = sizeof(tail);
        for (size_t index = 0U; index < size / 2U; ++index) {
            guest[index * 2U] = (uint8_t)(tail[index] >> 8U);
            guest[index * 2U + 1U] = (uint8_t)tail[index];
        }
        CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD, &whole) == VS_OK);
        CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD, &split) == VS_OK);
        CHECK(vs_instance_load_direct(whole, guest, size, GUEST_BASE, GUEST_BASE) == VS_OK);
        CHECK(vs_instance_load_direct(split, guest, size, GUEST_BASE, GUEST_BASE) == VS_OK);
        for (uint64_t frame = 1U; frame <= 3U; ++frame) {
            CHECK(vs_instance_advance(whole, 1024U, &result) == VS_OK);
            CHECK(result.total_ticks == frame * 1024U && result.total_instructions == frame * 1024U);
            CHECK(vs_instance_advance(split, 1023U, &result) == VS_OK);
            if (frame == 1U)
                CHECK(vs_instance_copy_video_frame(split, other_pixels, FRAME_BYTES,
                                                   &other_info) == VS_NOT_READY);
            CHECK(vs_instance_advance(split, 1U, &result) == VS_OK &&
                  result.total_ticks == frame * 1024U && result.total_instructions == frame * 1024U);
            if (mode == 0U && frame == 2U) {
                const vs_video_frame_info sentinel = info;
                (void)memset(pixels, 0xa5, FRAME_BYTES);
                CHECK(vs_instance_copy_video_frame(whole, pixels, FRAME_BYTES, &info) == VS_UNSUPPORTED);
                CHECK(vs_instance_copy_video_frame(split, pixels, FRAME_BYTES, &info) == VS_UNSUPPORTED);
                CHECK(memcmp(&info, &sentinel, sizeof(info)) == 0);
                for (size_t index = 0U; index < FRAME_BYTES; ++index) CHECK(pixels[index] == 0xa5U);
            } else {
                CHECK(vs_instance_copy_video_frame(whole, pixels, FRAME_BYTES, &info) == VS_OK);
                CHECK(vs_instance_copy_video_frame(split, other_pixels, FRAME_BYTES, &other_info) == VS_OK);
                CHECK(info.frame_id == frame && memcmp(&info, &other_info, sizeof(info)) == 0);
                CHECK(memcmp(pixels, other_pixels, FRAME_BYTES) == 0);
                CHECK(frame_word_is(pixels, 0U, 0U, frame == 2U ? 0U : UINT16_C(0x001f)));
            }
        }
        CHECK(vs_instance_destroy(&whole) == VS_OK && vs_instance_destroy(&split) == VS_OK);
    }
    free(pixels);
    free(other_pixels);
    return 1;
}

static int check_device_readback(void)
{
    /* Guest-only alias stores and canonical signed word loads, copied to RAM. */
    static const uint32_t addresses[] = {VRAM_BASE + 0x3fffeU, REG_BASE};
    for (size_t device = 0U; device < 2U; ++device) {
        uint16_t words[20] = {0};
        uint8_t guest[40] = {0};
        uint8_t observed[4] = {0};
        vs_instance *instance = NULL;
        vs_advance_result result = {0};
        CHECK(encode_pc_relative_load(words, 0U, 1U, 12U));
        CHECK(encode_pc_relative_load(words, 1U, 0U, 14U));
        words[2] = UINT16_C(0x2101); /* MOV.W R0,@R1 */
        CHECK(encode_pc_relative_load(words, 3U, 1U, 16U));
        words[4] = UINT16_C(0x6211); /* MOV.W @R1,R2 */
        CHECK(encode_pc_relative_load(words, 5U, 3U, 18U));
        words[6] = UINT16_C(0x2322); /* MOV.L R2,@R3 */
        words[7] = UINT16_C(0x001b); /* SLEEP */
        put_long_literal(words, 12U, addresses[device] + UINT32_C(0x20000000));
        put_long_literal(words, 14U, device == 0U ? UINT32_C(0x8001) : UINT32_C(0x8000));
        put_long_literal(words, 16U, addresses[device]);
        put_long_literal(words, 18U, UINT32_C(0x06020100));
        for (size_t index = 0U; index < 20U; ++index) {
            guest[index * 2U] = (uint8_t)(words[index] >> 8U);
            guest[index * 2U + 1U] = (uint8_t)words[index];
        }
        CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD, &instance) == VS_OK);
        CHECK(vs_instance_load_direct(instance, guest, sizeof(guest), GUEST_BASE, GUEST_BASE) == VS_OK);
        CHECK(vs_instance_advance(instance, 1024U, &result) == VS_OK &&
              result.stop_reason == VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT && result.consumed_ticks == 8U);
        CHECK(vs_instance_read_memory(instance, UINT32_C(0x06020100), observed, 4U) == VS_OK);
        CHECK(observed[0] == 0xffU && observed[1] == 0xffU && observed[2] == 0x80U &&
              observed[3] == (device == 0U ? 1U : 0U));
        CHECK(vs_instance_advance(instance, 1024U, &result) == VS_OK && result.consumed_ticks == 0U);
        CHECK(vs_instance_destroy(&instance) == VS_OK);
    }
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
    int extended_passed;
    int fixture_passed = 1;

    if ((!have_fixture && argc != 1) || (have_fixture && argc != 3 && !wrong_pixel)) return 2;
    literal_passed = check_capability_and_copy_contract();
    if (have_fixture) fixture_passed = check_assembled_fixture(argv[2], wrong_pixel);
    extended_passed = check_guest_configuration_variants() &&
                      check_transactional_boundary_faults() &&
                      check_chunk_invariance_and_device_fetch() &&
                      check_boundary_transitions() && check_device_readback();
    (void)puts("TAP version 13");
    (void)puts(have_fixture ? "1..3" : "1..2");
    (void)puts(literal_passed ?
               "ok 1 - literal guest configures NBG0 through the public API" :
               "not ok 1 - literal guest configures NBG0 through the public API");
    if (have_fixture) {
        (void)puts(fixture_passed ?
                   "ok 2 - assembled bitmap fixture matches independent crop literals" :
                   "not ok 2 - assembled bitmap fixture matches independent crop literals");
        (void)puts(extended_passed ?
                   "ok 3 - VDP2 lifecycle, bus, and cadence refusals preserve state" :
                   "not ok 3 - VDP2 lifecycle, bus, and cadence refusals preserve state");
    } else {
        (void)puts(extended_passed ?
                   "ok 2 - VDP2 lifecycle, bus, and cadence refusals preserve state" :
                   "not ok 2 - VDP2 lifecycle, bus, and cadence refusals preserve state");
    }
    return literal_passed && fixture_passed && extended_passed ? 0 : 1;
}
