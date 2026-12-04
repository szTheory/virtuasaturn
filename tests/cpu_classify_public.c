/* Every-word classification through the public API only.
 *
 * Usage: cpu_classify_public --profile N --first W --count C --out PATH
 *
 * For each word in [first, first + count) a fresh machine of the profile is loaded with the
 * four-word image [word, NOP, NOP, SLEEP] and advanced by a budget of 4 ticks. One canonical
 * text line per word is written to PATH. A status other than VS_OK is recorded, not fatal. */
#include "virtuasaturn/core.h"

#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define CP_BUDGET UINT64_C(4)
#define CP_SHARED_IMAGE_BYTES ((size_t)128)
#define CP_SLAVE_ENTRY UINT32_C(64)

static FILE *cp_open_output(const char *path)
{
    int descriptor = open(path, O_WRONLY | O_CREAT | O_TRUNC | O_NOFOLLOW, 0600);
    FILE *stream;
    if (descriptor < 0) return NULL;
    stream = fdopen(descriptor, "w");
    if (stream == NULL) (void)close(descriptor);
    return stream;
}

static int cp_usage(void)
{
    (void)fputs("usage: cpu_classify_public --profile N --first W --count C --out PATH\n", stderr);
    return 2;
}

static int cp_number(const char *text, uint64_t maximum, uint64_t *out)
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

static void cp_fill_image(uint8_t *image, size_t size, unsigned word)
{
    size_t index;

    for (index = 0; index + 1U < size; index += 2U) {
        image[index] = 0x00U;
        image[index + 1U] = 0x09U;
    }
    image[0] = (uint8_t)(word >> 8);
    image[1] = (uint8_t)(word & 0xffU);
    image[6] = 0x00U;
    image[7] = 0x1bU;
}

static vs_status cp_load(vs_instance *instance, int profile, const uint8_t *image, size_t shared_size)
{
    if (profile == 1) return vs_instance_load(instance, image, 8U, 0U, 0U);
    if (profile == 2) {
        return vs_instance_load_shared(instance, image, shared_size, 0U, CP_SLAVE_ENTRY);
    }
    return vs_instance_load_direct(instance, image, 8U, VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                   VS_DIRECT_LOAD_DEFAULT_ADDRESS);
}

static void cp_write_line(FILE *out, int profile, unsigned word, vs_status load_status,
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
    uint8_t image[CP_SHARED_IMAGE_BYTES];
    FILE *out;
    int profile;

    if (argc != 9 || strcmp(argv[1], "--profile") != 0 || strcmp(argv[3], "--first") != 0 ||
        strcmp(argv[5], "--count") != 0 || strcmp(argv[7], "--out") != 0) {
        return cp_usage();
    }
    if (!cp_number(argv[2], 5U, &profile_number) || profile_number < 1U ||
        !cp_number(argv[4], 65535U, &first) || !cp_number(argv[6], 65536U, &count) ||
        first + count > 65536U || argv[8][0] == '\0') {
        return cp_usage();
    }
    profile = (int)profile_number;
    out = cp_open_output(argv[8]);
    if (out == NULL) {
        (void)fprintf(stderr, "cpu_classify_public: cannot write output\n");
        return 2;
    }
    for (word = first; word < first + count; ++word) {
        vs_instance *instance = NULL;
        vs_advance_result result;
        vs_status load_status;
        vs_status advance_status;

        (void)memset(&result, 0, sizeof(result));
        cp_fill_image(image, profile == 2 ? CP_SHARED_IMAGE_BYTES : 8U, (unsigned)word);
        if (vs_instance_create((vs_profile_id)profile, &instance) != VS_OK) {
            (void)fclose(out);
            return 1;
        }
        load_status = cp_load(instance, profile, image, CP_SHARED_IMAGE_BYTES);
        advance_status = vs_instance_advance(instance, CP_BUDGET, &result);
        cp_write_line(out, profile, (unsigned)word, load_status, advance_status, &result);
        (void)vs_instance_destroy(&instance);
    }
    if (fclose(out) != 0) return 1;
    return 0;
}
