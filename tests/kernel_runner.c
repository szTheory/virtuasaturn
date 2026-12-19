/* Runs one SH-2 kernel image on one profile and prints exactly one JSON line.
 *
 * Usage: kernel_runner --profile N --image PATH [--trace-forms]
 *
 * Exit status (part of the contract, stored by the first-failing-run record):
 *   0  the line was printed, for every guest outcome including a fault and a
 *      refused load (the outcome is in the JSON keys, not in the status)
 *   1  image I/O or size error before the machine exists (nothing on stdout)
 *   2  usage error (nothing on stdout)
 *
 * JSON keys: profile, load_status, stop_reason, fault_kind, fault_pc,
 * fault_opcode, fault_address (integers, null when the matching valid flag is
 * clear), fault_pc_valid, fault_opcode_valid, fault_address_valid (0 or 1),
 * ticks, instructions, results (17 eight-digit hex strings, or null when the
 * read is refused). load_status is the vs_status of instance create or load.
 * stop_reason is the vs_advance_stop_reason value, -1 when no advance ran and
 * -2 when an advance was refused as an API error. With --trace-forms only, the
 * JSON line adds traced_forms: sorted unique canonical decoder form IDs.
 */
#define _POSIX_C_SOURCE 200809L

/* The optional trace is test-only white-box instrumentation. Keep the same
 * textual production-source inclusion pattern as sh2_noncontrol_contract so
 * it can observe the pre-dispatch CPU state without changing the public API. */
#include "../src/core.c"
#include "../src/onchip.c"
#include "../src/vdp2.c"
#include "../src/scu.c"
#include "../src/scsp.c"
#include "../src/sh2_decode.c"
#include "../src/sh2.c"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#define KR_IMAGE_BASE UINT32_C(0x06004000)
#define KR_IMAGE_LIMIT ((size_t)65536U)
#define KR_RESULT_BASE UINT32_C(0x06020000)
#define KR_RESULT_WORDS 17U
#define KR_RESULT_BYTES (KR_RESULT_WORDS * 4U)
#define KR_ADVANCE_BUDGET UINT64_C(4096)
#define KR_TOTAL_TICK_CAP UINT64_C(200000)

static int kr_parse_profile(const char *text, unsigned long *out)
{
    char *end = NULL;
    unsigned long value;

    if (text[0] < '0' || text[0] > '9') {
        return 0;
    }
    value = strtoul(text, &end, 10);
    if (end == text || *end != '\0' || value > 255UL) {
        return 0;
    }
    *out = value;
    return 1;
}

/* Reads the image into a malloc block; returns NULL after printing a diagnostic. */
static uint8_t *kr_read_image(const char *path, size_t *out_size)
{
    struct stat info;
    FILE *file;
    uint8_t *bytes;
    size_t size;

    if (stat(path, &info) != 0 || !S_ISREG(info.st_mode)) {
        (void)fprintf(stderr, "kernel_runner: image is not a regular file\n");
        return NULL;
    }
    if (info.st_size < 0 || (unsigned long long)info.st_size > (unsigned long long)KR_IMAGE_LIMIT ||
        (info.st_size % 2) != 0) {
        (void)fprintf(stderr, "kernel_runner: image size must be even and at most 65536 bytes\n");
        return NULL;
    }
    size = (size_t)info.st_size;
    bytes = (uint8_t *)malloc(size > 0U ? size : 1U);
    file = fopen(path, "rb");
    if (bytes == NULL || file == NULL) {
        (void)fprintf(stderr, "kernel_runner: image could not be opened\n");
        free(bytes);
        if (file != NULL) {
            (void)fclose(file);
        }
        return NULL;
    }
    if (fread(bytes, 1U, size, file) != size) {
        (void)fprintf(stderr, "kernel_runner: image read failed\n");
        free(bytes);
        (void)fclose(file);
        return NULL;
    }
    (void)fclose(file);
    *out_size = size;
    return bytes;
}

static void kr_print_optional(const char *key, uint32_t value, uint32_t valid)
{
    if (valid != 0U) {
        (void)printf("\"%s\":%lu,", key, (unsigned long)value);
    } else {
        (void)printf("\"%s\":null,", key);
    }
}

int main(int argc, char **argv)
{
    unsigned long profile_value = 0UL;
    const char *image_path = NULL;
    int have_profile = 0;
    int trace_forms = 0;
    int first_trace_form = 1;
    int index;
    uint8_t *image;
    size_t image_size = 0U;
    vs_instance *instance = NULL;
    vs_advance_result result;
    vs_status load_status;
    vs_status read_status = VS_INVALID_ARGUMENT;
    uint8_t memory[KR_RESULT_BYTES];
    int stop_reason = -1;
    uint64_t ticks = 0U;
    unsigned int word;
    uint8_t traced_forms[VS_SH2_FORM_COUNT] = {0};

    if (argc != 5 && argc != 6) {
        (void)fprintf(stderr, "usage: kernel_runner --profile N --image PATH [--trace-forms]\n");
        return 2;
    }
    if (argc == 6) {
        if (strcmp(argv[5], "--trace-forms") != 0) {
            (void)fprintf(stderr, "usage: kernel_runner --profile N --image PATH [--trace-forms]\n");
            return 2;
        }
        trace_forms = 1;
    }
    for (index = 1; index < 5; index += 2) {
        if (strcmp(argv[index], "--profile") == 0 && !have_profile &&
            kr_parse_profile(argv[index + 1], &profile_value)) {
            have_profile = 1;
        } else if (strcmp(argv[index], "--image") == 0 && image_path == NULL &&
                   argv[index + 1][0] != '\0') {
            image_path = argv[index + 1];
        } else {
            (void)fprintf(stderr, "usage: kernel_runner --profile N --image PATH\n");
            return 2;
        }
    }
    if (!have_profile || image_path == NULL) {
        (void)fprintf(stderr, "usage: kernel_runner --profile N --image PATH [--trace-forms]\n");
        return 2;
    }
    if (trace_forms && profile_value != 6UL) {
        (void)fprintf(stderr, "kernel_runner: --trace-forms requires profile 6\n");
        return 2;
    }
    image = kr_read_image(image_path, &image_size);
    if (image == NULL) {
        return 1;
    }

    (void)memset(&result, 0, sizeof(result));
    load_status = vs_instance_create((vs_profile_id)profile_value, &instance);
    if (load_status == VS_OK) {
        load_status = vs_instance_load_direct(instance, image, image_size, KR_IMAGE_BASE, KR_IMAGE_BASE);
    }
    if (load_status == VS_OK) {
        if (trace_forms) {
            while (ticks < KR_TOTAL_TICK_CAP) {
                const uint32_t pre_dispatch_pc = instance->cpus[0].pc;
                uint16_t pre_dispatch_word = 0U;
                const int fetched = vs_core_fetch16(instance, pre_dispatch_pc, &pre_dispatch_word);
                const uint64_t instructions_before = instance->instructions;
                vs_advance_result slice = {0};
                const vs_status advance_status = vs_instance_advance(instance, UINT64_C(1), &slice);

                if (advance_status != VS_OK || slice.consumed_ticks > UINT64_C(1) ||
                    slice.consumed_instructions > UINT64_C(1) ||
                    instance->instructions - instructions_before != slice.consumed_instructions) {
                    stop_reason = -2;
                    result = slice;
                    break;
                }
                result = slice;
                stop_reason = (int)result.stop_reason;
                ticks = result.total_ticks;
                if (slice.consumed_instructions == UINT64_C(1) && fetched) {
                    const vs_sh2_insn decoded = vs_sh2_decode(pre_dispatch_word);

                    traced_forms[(size_t)decoded.form] = UINT8_C(1);
                }
                if (result.stop_reason == VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT ||
                    result.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT) {
                    break;
                }
            }
        } else {
            while (ticks < KR_TOTAL_TICK_CAP) {
                uint64_t remaining = KR_TOTAL_TICK_CAP - ticks;
                uint64_t budget = remaining < KR_ADVANCE_BUDGET ? remaining : KR_ADVANCE_BUDGET;
                vs_status advance_status = vs_instance_advance(instance, budget, &result);

                if (advance_status != VS_OK) {
                    stop_reason = -2;
                    break;
                }
                stop_reason = (int)result.stop_reason;
                ticks = result.total_ticks;
                if (result.stop_reason == VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT ||
                    result.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT) {
                    break;
                }
            }
        }
        read_status = vs_instance_read_memory(instance, KR_RESULT_BASE, memory, sizeof(memory));
    }

    (void)printf("{\"profile\":%lu,\"load_status\":%d,\"stop_reason\":%d,\"fault_kind\":%d,",
                 profile_value, (int)load_status, stop_reason, (int)result.fault_kind);
    kr_print_optional("fault_pc", result.fault_pc, result.fault_pc_valid);
    kr_print_optional("fault_opcode", result.fault_opcode, result.fault_opcode_valid);
    kr_print_optional("fault_address", result.fault_address, result.fault_address_valid);
    (void)printf("\"fault_pc_valid\":%u,\"fault_opcode_valid\":%u,\"fault_address_valid\":%u,",
                 (unsigned int)(result.fault_pc_valid != 0U), (unsigned int)(result.fault_opcode_valid != 0U),
                 (unsigned int)(result.fault_address_valid != 0U));
    (void)printf("\"ticks\":%llu,\"instructions\":%llu,\"results\":",
                 (unsigned long long)result.total_ticks, (unsigned long long)result.total_instructions);
    if (load_status == VS_OK && read_status == VS_OK) {
        (void)printf("[");
        for (word = 0U; word < KR_RESULT_WORDS; word++) {
            const uint32_t value = ((uint32_t)memory[4U * word] << 24) | ((uint32_t)memory[4U * word + 1U] << 16) |
                                   ((uint32_t)memory[4U * word + 2U] << 8) | (uint32_t)memory[4U * word + 3U];

            (void)printf("%s\"%08lx\"", word == 0U ? "" : ",", (unsigned long)value);
        }
        (void)printf("]");
    } else {
        (void)printf("null");
    }
    if (trace_forms) {
        (void)printf(",\"traced_forms\":[");
        for (size_t form = 0U; form < VS_SH2_FORM_COUNT; ++form) {
            if (traced_forms[form] != 0U) {
                (void)printf("%s%zu", first_trace_form ? "" : ",", form);
                first_trace_form = 0;
            }
        }
        (void)printf("]");
    }
    (void)printf("}\n");

    (void)vs_instance_destroy(&instance);
    free(image);
    return 0;
}
