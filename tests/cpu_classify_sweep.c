/* White-box every-word classification: a gated proxy for the public sweep.
 *
 * Usage: cpu_classify_sweep --profile N --first W --count C --out PATH
 *
 * One instance is created and loaded once. For each word the entry word is poked, one advance of
 * 4 ticks runs, and the mutable state is restored from a pristine copy without clearing the
 * multi-megabyte RAM arrays: every byte outside the large arrays is restored, and inside them only
 * the image word and the top of the direct RAM stack (the only places one budget of 4 ticks from
 * the loaded registers can write). A full comparison of the whole instance against the pristine copy
 * runs every 4096 words and after the last word; a leak aborts the run, so the proxy cannot silently
 * drift. Its text must equal the public sweep byte for byte; the capture script proves that. */
#include "../src/core.c"
#include "../src/onchip.c"
#include "../src/vdp2.c"
#include "../src/scu.c"
#include "../src/scsp.c"
#include "../src/sh2_decode.c"
#include "../src/sh2.c"

#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <stdio.h>
#include <unistd.h>

#define CS_BUDGET UINT64_C(4)
#define CS_SHARED_IMAGE_BYTES ((size_t)128)
#define CS_SLAVE_ENTRY UINT32_C(64)
#define CS_IMAGE_OFFSET ((size_t)0x4000)
#define CS_STACK_WINDOW_OFFSET ((size_t)0xff000)
#define CS_STACK_WINDOW_BYTES ((size_t)0x1000)
#define CS_CHECK_INTERVAL UINT64_C(4096)
#define CS_BIG_COUNT 9U

typedef struct {
    size_t offset;
    size_t size;
} cs_span;

static cs_span cs_big[CS_BIG_COUNT];

static void cs_init_big(void)
{
    const cs_span list[CS_BIG_COUNT] = {
        {offsetof(vs_instance, direct_load_ram), sizeof(((vs_instance *)0)->direct_load_ram)},
        {offsetof(vs_instance, vdp2_vram), sizeof(((vs_instance *)0)->vdp2_vram)},
        {offsetof(vs_instance, video_frame), sizeof(((vs_instance *)0)->video_frame)},
        {offsetof(vs_instance, graphics_frames), sizeof(((vs_instance *)0)->graphics_frames)},
        {offsetof(vs_instance, graphics_nbg1_plane),
         sizeof(((vs_instance *)0)->graphics_nbg1_plane)},
        {offsetof(vs_instance, vdp1_vram), sizeof(((vs_instance *)0)->vdp1_vram)},
        {offsetof(vs_instance, vdp1_surfaces), sizeof(((vs_instance *)0)->vdp1_surfaces)},
        {offsetof(vs_instance, media_bytes), sizeof(((vs_instance *)0)->media_bytes)},
        {offsetof(vs_instance, scsp) + offsetof(vs_scsp, ram),
         sizeof(((vs_instance *)0)->scsp.ram)}};
    unsigned i, j;

    for (i = 0; i < CS_BIG_COUNT; ++i) cs_big[i] = list[i];
    for (i = 1; i < CS_BIG_COUNT; ++i) {
        cs_span held = cs_big[i];
        for (j = i; j > 0 && cs_big[j - 1].offset > held.offset; --j) cs_big[j] = cs_big[j - 1];
        cs_big[j] = held;
    }
}

static void cs_restore_window(vs_instance *instance, const vs_instance *pristine, size_t offset,
                              size_t size)
{
    (void)memcpy((uint8_t *)instance + offset, (const uint8_t *)pristine + offset, size);
}

static void cs_restore(vs_instance *instance, const vs_instance *pristine)
{
    size_t cursor = 0;
    unsigned i;

    for (i = 0; i < CS_BIG_COUNT; ++i) {
        cs_restore_window(instance, pristine, cursor, cs_big[i].offset - cursor);
        cursor = cs_big[i].offset + cs_big[i].size;
    }
    cs_restore_window(instance, pristine, cursor, sizeof(*instance) - cursor);
    cs_restore_window(instance, pristine,
                      offsetof(vs_instance, direct_load_ram) + CS_IMAGE_OFFSET, 8U);
    cs_restore_window(instance, pristine,
                      offsetof(vs_instance, direct_load_ram) + CS_STACK_WINDOW_OFFSET,
                      CS_STACK_WINDOW_BYTES);
}

static int cs_number(const char *text, uint64_t maximum, uint64_t *out)
{
    char *end = NULL;
    unsigned long long value;

    if (text[0] == '\0' || text[0] == '-') return 0;
    errno = 0;
    value = strtoull(text, &end, 10);
    if (errno != 0 || *end != '\0' || value > maximum) return 0;
    *out = (uint64_t)value;
    return 1;
}

static int cs_usage(void)
{
    (void)fputs("usage: cpu_classify_sweep --profile N --first W --count C --out PATH\n", stderr);
    return 2;
}

static void cs_fill_image(uint8_t *image, size_t size)
{
    size_t index;

    for (index = 0; index + 1U < size; index += 2U) {
        image[index] = 0x00U;
        image[index + 1U] = 0x09U;
    }
    image[6] = 0x00U;
    image[7] = 0x1bU;
}

static vs_status cs_load(vs_instance *instance, int profile, const uint8_t *image)
{
    if (profile == 1) return vs_instance_load(instance, image, 8U, 0U, 0U);
    if (profile == 2) {
        return vs_instance_load_shared(instance, image, CS_SHARED_IMAGE_BYTES, 0U, CS_SLAVE_ENTRY);
    }
    return vs_instance_load_direct(instance, image, 8U, VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                   VS_DIRECT_LOAD_DEFAULT_ADDRESS);
}

static uint8_t *cs_entry_bytes(vs_instance *instance, int profile)
{
    if (profile <= 2) return &instance->memory[0];
    return &instance->direct_load_ram[CS_IMAGE_OFFSET];
}

static void cs_write_line(FILE *out, int profile, unsigned word, vs_status load_status,
                          vs_status advance_status, const vs_advance_result *r)
{
    (void)fprintf(out,
                  "%d %04x %d %d %d %" PRIu64 " %" PRIu64 " %d %08" PRIx32 " %08" PRIx32 " %08" PRIx32
                  " %" PRIu32 " %" PRIu32 " %" PRIu32 " %" PRIu32 " %" PRIu32 "\n",
                  profile, word, (int)load_status, (int)advance_status, (int)r->stop_reason,
                  r->consumed_ticks, r->consumed_instructions, (int)r->fault_kind, r->fault_pc,
                  r->fault_opcode, r->fault_address, r->fault_pc_valid, r->fault_opcode_valid,
                  r->fault_address_valid, r->fault_cpu, r->fault_cpu_valid);
}

int main(int argc, char **argv)
{
    uint64_t profile_number, first, count, word;
    uint8_t image[CS_SHARED_IMAGE_BYTES];
    vs_instance *instance = NULL;
    vs_instance *pristine = NULL;
    vs_status load_status;
    FILE *out;
    int profile;

    if (argc != 9 || strcmp(argv[1], "--profile") != 0 || strcmp(argv[3], "--first") != 0 ||
        strcmp(argv[5], "--count") != 0 || strcmp(argv[7], "--out") != 0) {
        return cs_usage();
    }
    if (!cs_number(argv[2], 6U, &profile_number) || profile_number < 1U ||
        !cs_number(argv[4], 65535U, &first) || !cs_number(argv[6], 65536U, &count) ||
        first + count > 65536U || argv[8][0] == '\0') {
        return cs_usage();
    }
    profile = (int)profile_number;
    cs_init_big();
    cs_fill_image(image, profile == 2 ? CS_SHARED_IMAGE_BYTES : 8U);
    if (vs_instance_create((vs_profile_id)profile, &instance) != VS_OK) return 1;
    load_status = cs_load(instance, profile, image);
    pristine = malloc(sizeof(*pristine));
    if (pristine == NULL) return 1;
    (void)memcpy(pristine, instance, sizeof(*pristine));
    {
        int descriptor = open(argv[8], O_WRONLY | O_CREAT | O_TRUNC | O_NOFOLLOW, 0600);
        if (descriptor >= 0) {
            out = fdopen(descriptor, "w");
            if (out == NULL) (void)close(descriptor);
        } else {
            out = NULL;
        }
    }
    if (out == NULL) {
        (void)fprintf(stderr, "cpu_classify_sweep: cannot write output\n");
        return 2;
    }
    for (word = first; word < first + count; ++word) {
        vs_advance_result result;
        vs_status advance_status;
        uint8_t *entry = cs_entry_bytes(instance, profile);

        (void)memset(&result, 0, sizeof(result));
        entry[0] = (uint8_t)(word >> 8);
        entry[1] = (uint8_t)(word & 0xffU);
        advance_status = vs_instance_advance(instance, CS_BUDGET, &result);
        cs_write_line(out, profile, (unsigned)word, load_status, advance_status, &result);
        cs_restore(instance, pristine);
        if (word % CS_CHECK_INTERVAL == 0U || word + 1U == first + count) {
            if (memcmp(instance, pristine, sizeof(*instance)) != 0) {
                (void)fprintf(stderr, "cpu_classify_sweep: state leak after word %04x\n",
                              (unsigned)word);
                (void)fclose(out);
                return 1;
            }
        }
    }
    if (fclose(out) != 0) return 1;
    free(pristine);
    (void)vs_instance_destroy(&instance);
    return 0;
}
