/* Public-API profile-6 interrupt contract (Phase 27, plan 27-01).
 *
 * Loads the original assembled guest image at 0x06004000 and drives it only
 * through the public header: vs_instance_advance in chunks of at most 4096
 * ticks, then vs_instance_read_memory, vs_instance_interrupt_work_get and
 * vs_instance_get_cpu_state. Prints exactly one JSON line on stdout. Exit 0
 * reports every guest outcome in the JSON; nonzero means image or API error.
 *
 * Usage: profile6_interrupt_contract IMAGE
 */
#define _POSIX_C_SOURCE 200809L

#include "virtuasaturn/core.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#define PIC_IMAGE_BASE UINT32_C(0x06004000)
#define PIC_IMAGE_LIMIT ((size_t)65536U)
#define PIC_RESULT_BASE UINT32_C(0x06020000)
#define PIC_RESULT_WORDS 17U
#define PIC_RESULT_BYTES (PIC_RESULT_WORDS * 4U)
#define PIC_ADVANCE_BUDGET UINT64_C(4096)
/* Harness run length for the non-terminating tracer slice: three synthetic
 * frames. This is not an API cap and it is never raised. */
#define PIC_TOTAL_TICKS UINT64_C(807936)

static int pic_read_image(const char *path, uint8_t **out_bytes, size_t *out_size)
{
    struct stat info;
    FILE *file;
    uint8_t *bytes;
    size_t size;

    if (stat(path, &info) != 0 || !S_ISREG(info.st_mode)) {
        (void)fprintf(stderr, "profile6_interrupt_contract: image is not a regular file\n");
        return 0;
    }
    if (info.st_size <= 0 || (unsigned long long)info.st_size > (unsigned long long)PIC_IMAGE_LIMIT ||
        (info.st_size % 2) != 0) {
        (void)fprintf(stderr, "profile6_interrupt_contract: image size must be nonzero, even and at most 65536 bytes\n");
        return 0;
    }
    size = (size_t)info.st_size;
    bytes = (uint8_t *)malloc(size);
    file = fopen(path, "rb");
    if (bytes == NULL || file == NULL) {
        (void)fprintf(stderr, "profile6_interrupt_contract: image could not be opened\n");
        free(bytes);
        if (file != NULL) {
            (void)fclose(file);
        }
        return 0;
    }
    if (fread(bytes, 1U, size, file) != size) {
        (void)fprintf(stderr, "profile6_interrupt_contract: image read failed\n");
        free(bytes);
        (void)fclose(file);
        return 0;
    }
    (void)fclose(file);
    *out_bytes = bytes;
    *out_size = size;
    return 1;
}

int main(int argc, char **argv)
{
    uint8_t *image = NULL;
    size_t image_size = 0U;
    vs_instance *instance = NULL;
    vs_advance_result result;
    vs_interrupt_work_info work;
    vs_cpu_state cpu;
    uint8_t memory[PIC_RESULT_BYTES];
    uint32_t words[PIC_RESULT_WORDS];
    uint64_t total = 0U;
    int calls = 0;
    int stop_reason = -1;
    vs_status status;

    if (argc != 2) {
        (void)fprintf(stderr, "usage: profile6_interrupt_contract IMAGE\n");
        return 2;
    }
    if (!pic_read_image(argv[1], &image, &image_size)) {
        return 1;
    }

    (void)memset(&result, 0, sizeof result);
    status = vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2, &instance);
    if (status == VS_OK) {
        status = vs_instance_load_direct(instance, image, image_size,
                                         PIC_IMAGE_BASE, PIC_IMAGE_BASE);
    }
    if (status != VS_OK) {
        (void)fprintf(stderr, "profile6_interrupt_contract: load_status=%d\n", (int)status);
        (void)vs_instance_destroy(&instance);
        free(image);
        return 1;
    }

    while (total < PIC_TOTAL_TICKS) {
        const uint64_t remaining = PIC_TOTAL_TICKS - total;
        const uint64_t budget = remaining < PIC_ADVANCE_BUDGET ? remaining : PIC_ADVANCE_BUDGET;

        if (budget == 0U || budget > PIC_ADVANCE_BUDGET) {
            (void)fprintf(stderr, "profile6_interrupt_contract: budget_refused\n");
            (void)vs_instance_destroy(&instance);
            free(image);
            return 1;
        }
        status = vs_instance_advance(instance, budget, &result);
        if (status == VS_LIMIT_EXCEEDED) {
            (void)fprintf(stderr, "profile6_interrupt_contract: limit_exceeded\n");
            (void)vs_instance_destroy(&instance);
            free(image);
            return 1;
        }
        if (status != VS_OK) {
            (void)fprintf(stderr, "profile6_interrupt_contract: advance_status=%d\n", (int)status);
            (void)vs_instance_destroy(&instance);
            free(image);
            return 1;
        }
        ++calls;
        total = result.total_ticks;
        stop_reason = (int)result.stop_reason;
        if (result.stop_reason == VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT ||
            result.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT) {
            break;
        }
    }

    if (vs_instance_read_memory(instance, PIC_RESULT_BASE, memory, sizeof memory) != VS_OK) {
        (void)fprintf(stderr, "profile6_interrupt_contract: result_read_refused\n");
        (void)vs_instance_destroy(&instance);
        free(image);
        return 1;
    }
    if (vs_instance_interrupt_work_get(instance, &work) != VS_OK) {
        (void)fprintf(stderr, "profile6_interrupt_contract: work_query_refused\n");
        (void)vs_instance_destroy(&instance);
        free(image);
        return 1;
    }
    if (vs_instance_get_cpu_state(instance, &cpu) != VS_OK) {
        (void)fprintf(stderr, "profile6_interrupt_contract: cpu_query_refused\n");
        (void)vs_instance_destroy(&instance);
        free(image);
        return 1;
    }

    for (size_t word = 0U; word < PIC_RESULT_WORDS; ++word) {
        words[word] = ((uint32_t)memory[4U * word] << 24) |
                      ((uint32_t)memory[4U * word + 1U] << 16) |
                      ((uint32_t)memory[4U * word + 2U] << 8) |
                      (uint32_t)memory[4U * word + 3U];
    }

    (void)printf("{\"schema_version\":1,\"profile\":6,\"stop_reason\":%d,\"fault_kind\":%d,"
                 "\"total_ticks\":%llu,\"total_instructions\":%llu,\"calls\":%d,\"budget\":%llu,",
                 stop_reason, (int)result.fault_kind,
                 (unsigned long long)result.total_ticks,
                 (unsigned long long)result.total_instructions, calls,
                 (unsigned long long)PIC_ADVANCE_BUDGET);
    (void)printf("\"words\":[");
    for (size_t word = 0U; word < PIC_RESULT_WORDS; ++word) {
        (void)printf("%s\"%08lx\"", word == 0U ? "" : ",", (unsigned long)words[word]);
    }
    (void)printf("],\"raised\":[%llu,%llu,%llu,%llu],\"accepted\":[%llu,%llu,%llu,%llu],",
                 (unsigned long long)work.raised[0], (unsigned long long)work.raised[1],
                 (unsigned long long)work.raised[2], (unsigned long long)work.raised[3],
                 (unsigned long long)work.accepted[0], (unsigned long long)work.accepted[1],
                 (unsigned long long)work.accepted[2], (unsigned long long)work.accepted[3]);
    (void)printf("\"sleep_ticks\":%llu,\"last_line\":%lu,\"last_tick_in_line\":%lu,"
                 "\"ims\":%lu,\"ist\":%lu,",
                 (unsigned long long)work.sleep_ticks, (unsigned long)work.last_line,
                 (unsigned long)work.last_tick_in_line, (unsigned long)work.ims,
                 (unsigned long)work.ist);
    (void)printf("\"cpu\":{\"pc\":%lu,\"sr\":%lu,\"r15\":%lu,\"vbr\":%lu,"
                 "\"delay_pending\":%lu,\"delay_target\":%lu}}\n",
                 (unsigned long)cpu.pc, (unsigned long)cpu.sr,
                 (unsigned long)cpu.registers[15], (unsigned long)cpu.vbr,
                 (unsigned long)cpu.delay_pending, (unsigned long)cpu.delay_target);

    (void)vs_instance_destroy(&instance);
    free(image);
    return 0;
}
