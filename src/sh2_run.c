#if defined(__APPLE__)
#define _DARWIN_C_SOURCE
#else
#define _GNU_SOURCE
#endif
#define _POSIX_C_SOURCE 200809L

#include "virtuasaturn/core.h"

#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#ifndef O_CLOEXEC
#error "virtuaSaturn-sh2-run requires POSIX close-on-exec open support"
#endif
#ifndef O_NOFOLLOW
#error "virtuaSaturn-sh2-run requires POSIX no-follow open support"
#endif
#ifndef O_NONBLOCK
#error "virtuaSaturn-sh2-run requires POSIX nonblocking open support"
#endif

#if defined(__APPLE__)
#define VS_STAT_MTIME(value) ((value).st_mtimespec)
#define VS_STAT_CTIME(value) ((value).st_ctimespec)
#else
#define VS_STAT_MTIME(value) ((value).st_mtim)
#define VS_STAT_CTIME(value) ((value).st_ctim)
#endif

#define VS_RUN_TICK_LIMIT UINT64_C(200000)
#define VS_RUN_MEMORY_LIMIT ((size_t)4096)
#define VS_WORKRAM_H_BASE UINT32_C(0x06000000)

typedef struct {
    const char *image_path;
    uint64_t ticks;
    uint32_t memory_address;
    size_t memory_length;
    uint32_t profile_id;
    int has_image;
    int has_ticks;
    int has_memory;
    int has_profile;
} run_options;

static int refuse(const char *identifier)
{
    (void)fprintf(stderr, "refused:%s\n", identifier);
    return 2;
}

static int parse_decimal(const char *text, uint64_t *out_value)
{
    uint64_t value = 0U;

    if (text == NULL || *text == '\0' || out_value == NULL) return 0;
    for (const unsigned char *cursor = (const unsigned char *)text; *cursor != '\0'; ++cursor) {
        uint64_t digit;
        if (*cursor < (unsigned char)'0' || *cursor > (unsigned char)'9') return 0;
        digit = (uint64_t)(*cursor - (unsigned char)'0');
        if (value > (UINT64_MAX - digit) / UINT64_C(10)) return 0;
        value = value * UINT64_C(10) + digit;
    }
    *out_value = value;
    return 1;
}

static int parse_hex_span(const char *begin, const char *end, uint64_t *out_value)
{
    uint64_t value = 0U;

    if (begin == NULL || end == NULL || begin == end || out_value == NULL) return 0;
    for (const unsigned char *cursor = (const unsigned char *)begin;
         cursor < (const unsigned char *)end; ++cursor) {
        uint64_t digit;
        if (*cursor >= (unsigned char)'0' && *cursor <= (unsigned char)'9') {
            digit = (uint64_t)(*cursor - (unsigned char)'0');
        } else if (*cursor >= (unsigned char)'a' && *cursor <= (unsigned char)'f') {
            digit = (uint64_t)(*cursor - (unsigned char)'a') + UINT64_C(10);
        } else if (*cursor >= (unsigned char)'A' && *cursor <= (unsigned char)'F') {
            digit = (uint64_t)(*cursor - (unsigned char)'A') + UINT64_C(10);
        } else {
            return 0;
        }
        if (value > (UINT64_MAX - digit) / UINT64_C(16)) return 0;
        value = value * UINT64_C(16) + digit;
    }
    *out_value = value;
    return 1;
}

static int parse_memory(const char *text, uint32_t *out_address, size_t *out_length)
{
    const char *colon;
    uint64_t address;
    uint64_t length;

    if (text == NULL || out_address == NULL || out_length == NULL ||
        text[0] != '0' || text[1] != 'x') return 0;
    colon = strchr(text + 2, ':');
    if (colon == NULL || strchr(colon + 1, ':') != NULL ||
        !parse_hex_span(text + 2, colon, &address) ||
        !parse_decimal(colon + 1, &length) || address > UINT32_MAX ||
        length == 0U || length > (uint64_t)VS_RUN_MEMORY_LIMIT) return 0;
    *out_address = (uint32_t)address;
    *out_length = (size_t)length;
    return 1;
}

static int parse_arguments(int argc, char **argv, run_options *out_options,
                           const char **out_error)
{
    run_options options = {0};

    options.profile_id = 6U;
    for (int index = 1; index < argc; ++index) {
        const char *flag = argv[index];
        const char *value;
        if (strcmp(flag, "--image") == 0) {
            if (options.has_image || index + 1 >= argc) {
                *out_error = "arguments";
                return 0;
            }
            value = argv[++index];
            options.image_path = value;
            options.has_image = 1;
        } else if (strcmp(flag, "--ticks") == 0) {
            uint64_t ticks;
            if (options.has_ticks || index + 1 >= argc ||
                !parse_decimal(argv[index + 1], &ticks) || ticks == 0U ||
                ticks > VS_RUN_TICK_LIMIT) {
                *out_error = "ticks";
                return 0;
            }
            options.ticks = ticks;
            options.has_ticks = 1;
            ++index;
        } else if (strcmp(flag, "--memory") == 0) {
            if (options.has_memory || index + 1 >= argc ||
                !parse_memory(argv[index + 1], &options.memory_address,
                              &options.memory_length)) {
                *out_error = "memory";
                return 0;
            }
            options.has_memory = 1;
            ++index;
        } else if (strcmp(flag, "--profile") == 0) {
            uint64_t profile;
            if (options.has_profile || index + 1 >= argc ||
                !parse_decimal(argv[index + 1], &profile) ||
                !(profile == 6U || profile == 7U || profile == 8U ||
                  profile == 9U || profile == 10U)) {
                *out_error = "profile";
                return 0;
            }
            options.profile_id = (uint32_t)profile;
            options.has_profile = 1;
            ++index;
        } else {
            *out_error = "arguments";
            return 0;
        }
    }

    if (!options.has_image) {
        *out_error = "missing_image";
        return 0;
    }
    if (!options.has_ticks) {
        *out_error = "missing_ticks";
        return 0;
    }
    *out_options = options;
    return 1;
}

static int memory_range_valid(uint32_t address, size_t length)
{
    size_t offset;

    if (address < VS_WORKRAM_H_BASE) return 0;
    offset = (size_t)(address - VS_WORKRAM_H_BASE);
    return offset <= VS_DIRECT_LOAD_RAM_CAPACITY &&
           length <= VS_DIRECT_LOAD_RAM_CAPACITY - offset;
}

static int timespec_equal(struct timespec left, struct timespec right)
{
    return left.tv_sec == right.tv_sec && left.tv_nsec == right.tv_nsec;
}

static int read_image(const char *path, uint8_t **out_bytes, size_t *out_size,
                      const char **out_error)
{
    struct stat before;
    struct stat after;
    uint8_t *bytes = NULL;
    size_t size;
    size_t offset = 0U;
    int descriptor = -1;
    const char *failure = NULL;

    descriptor = open(path, O_RDONLY | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK);
    if (descriptor < 0) {
        *out_error = "image_open";
        return 0;
    }
    if (fstat(descriptor, &before) != 0) {
        failure = "image_stat";
        goto done;
    }
    if (!S_ISREG(before.st_mode)) {
        failure = "image_not_regular";
        goto done;
    }
    if (before.st_size == 0) {
        failure = "image_empty";
        goto done;
    }
    if (before.st_size < 0 || (uintmax_t)before.st_size >
        (uintmax_t)VS_DIRECT_LOAD_IMAGE_CAPACITY) {
        failure = "image_too_large";
        goto done;
    }
    size = (size_t)before.st_size;
    if ((size & 1U) != 0U) {
        failure = "image_odd";
        goto done;
    }
    bytes = (uint8_t *)malloc(size);
    if (bytes == NULL) {
        failure = "allocation";
        goto done;
    }
    while (offset < size) {
        ssize_t received = read(descriptor, bytes + offset, size - offset);
        if (received < 0 && errno == EINTR) continue;
        if (received < 0) {
            failure = "image_read";
            goto done;
        }
        if (received == 0) {
            failure = "image_changed";
            goto done;
        }
        offset += (size_t)received;
    }
    for (;;) {
        uint8_t probe;
        ssize_t received = read(descriptor, &probe, 1U);
        if (received < 0 && errno == EINTR) continue;
        if (received < 0) {
            failure = "image_read";
            goto done;
        }
        if (received != 0) {
            failure = "image_changed";
            goto done;
        }
        break;
    }
    if (fstat(descriptor, &after) != 0) {
        failure = "image_stat";
        goto done;
    }
    if (!S_ISREG(after.st_mode) || before.st_dev != after.st_dev ||
        before.st_ino != after.st_ino || before.st_size != after.st_size ||
        before.st_mtime != after.st_mtime || before.st_ctime != after.st_ctime ||
        !timespec_equal(VS_STAT_MTIME(before), VS_STAT_MTIME(after)) ||
        !timespec_equal(VS_STAT_CTIME(before), VS_STAT_CTIME(after))) {
        failure = "image_changed";
        goto done;
    }
    if (close(descriptor) != 0) {
        descriptor = -1;
        failure = "image_read";
        goto done;
    }
    descriptor = -1;
    *out_bytes = bytes;
    *out_size = size;
    return 1;

done:
    if (descriptor >= 0) (void)close(descriptor);
    free(bytes);
    *out_error = failure != NULL ? failure : "image_read";
    return 0;
}

static const char *stop_name(vs_advance_stop_reason reason)
{
    switch (reason) {
    case VS_ADVANCE_STOP_BUDGET_EXHAUSTED: return "budget_exhausted";
    case VS_ADVANCE_STOP_NO_IMAGE: return "no_image";
    case VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT: return "waiting_for_interrupt";
    case VS_ADVANCE_STOP_GUEST_FAULT: return "guest_fault";
    default: return NULL;
    }
}

static void print_optional_u32(uint32_t value, uint32_t valid)
{
    if (valid != 0U) (void)printf("%" PRIu32, value);
    else (void)fputs("null", stdout);
}

static int print_result(uint64_t ticks_requested, uint64_t ticks_consumed,
                        const vs_advance_result *advance, const vs_cpu_state *cpu,
                        uint32_t memory_address, const uint8_t *memory_bytes,
                        size_t memory_length, int has_memory, uint32_t profile_id)
{
    const char *stop = stop_name(advance->stop_reason);

    if (stop == NULL) return 0;
    if (printf("{\"schema_version\":1,\"profile\":%" PRIu32 ",\"ticks_requested\":%" PRIu64
               ",\"ticks_consumed\":%" PRIu64 ",\"instructions\":%" PRIu64
               ",\"stop_reason\":\"%s\",\"fault\":{\"kind\":%u,\"pc\":",
               profile_id, ticks_requested, ticks_consumed, advance->total_instructions, stop,
               (unsigned int)advance->fault_kind) < 0) return 0;
    print_optional_u32(advance->fault_pc, advance->fault_pc_valid);
    if (fputs(",\"opcode\":", stdout) == EOF) return 0;
    print_optional_u32(advance->fault_opcode, advance->fault_opcode_valid);
    if (fputs(",\"address\":", stdout) == EOF) return 0;
    print_optional_u32(advance->fault_address, advance->fault_address_valid);
    if (printf("},\"cpu\":{\"registers\":[") < 0) return 0;
    for (size_t index = 0U; index < 16U; ++index) {
        if (index != 0U && fputc(',', stdout) == EOF) return 0;
        if (printf("%" PRIu32, cpu->registers[index]) < 0) return 0;
    }
    if (printf("],\"pc\":%" PRIu32 ",\"pr\":%" PRIu32 ",\"sr\":%" PRIu32
               ",\"gbr\":%" PRIu32 ",\"vbr\":%" PRIu32 ",\"mach\":%" PRIu32
               ",\"macl\":%" PRIu32 ",\"delay_pending\":%" PRIu32
               ",\"delay_target\":%" PRIu32 "},\"memory\":",
               cpu->pc, cpu->pr, cpu->sr, cpu->gbr, cpu->vbr, cpu->mach, cpu->macl,
               cpu->delay_pending, cpu->delay_target) < 0) return 0;
    if (!has_memory) {
        if (fputs("null}\n", stdout) == EOF) return 0;
    } else {
        if (printf("{\"address\":%" PRIu32 ",\"length\":%zu,\"bytes\":\"",
                   memory_address, memory_length) < 0) return 0;
        for (size_t index = 0U; index < memory_length; ++index) {
            if (printf("%02x", (unsigned int)memory_bytes[index]) < 0) return 0;
        }
        if (fputs("\"}}\n", stdout) == EOF) return 0;
    }
    return fflush(stdout) == 0;
}

int main(int argc, char **argv)
{
    run_options options = {0};
    const char *error = NULL;
    uint8_t *image = NULL;
    size_t image_size = 0U;
    uint8_t memory_bytes[VS_RUN_MEMORY_LIMIT];
    vs_instance *instance = NULL;
    vs_advance_result last_result = {0};
    vs_cpu_state cpu_state;
    uint64_t remaining;
    uint64_t ticks_consumed = 0U;
    int exit_code = 2;

    if (!parse_arguments(argc, argv, &options, &error)) return refuse(error);
    if (options.has_memory && !memory_range_valid(options.memory_address, options.memory_length)) {
        return refuse("memory_range");
    }
    if (!read_image(options.image_path, &image, &image_size, &error)) return refuse(error);
    if (image_size >= 4U && image[0] == UINT8_C(0x7f) && image[1] == (uint8_t)'E' &&
        image[2] == (uint8_t)'L' && image[3] == (uint8_t)'F') {
        error = "unsupported_image";
        goto done;
    }
    if (vs_instance_create((vs_profile_id)options.profile_id, &instance) != VS_OK) {
        error = "core_create";
        goto done;
    }
    if (vs_instance_load_direct(instance, image, image_size,
                                VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                VS_DIRECT_LOAD_DEFAULT_ADDRESS) != VS_OK) {
        error = "core_load";
        goto done;
    }

    remaining = options.ticks;
    while (remaining != 0U) {
        uint64_t chunk = remaining < VS_DIRECT_LOAD_TICKS_PER_CALL ?
            remaining : VS_DIRECT_LOAD_TICKS_PER_CALL;
        vs_status status = vs_instance_advance(instance, chunk, &last_result);
        if (status != VS_OK) {
            error = "core_advance";
            goto done;
        }
        if (last_result.requested_ticks != chunk || last_result.consumed_ticks == 0U ||
            last_result.consumed_ticks > chunk || last_result.stop_reason <
            VS_ADVANCE_STOP_BUDGET_EXHAUSTED ||
            last_result.stop_reason > VS_ADVANCE_STOP_GUEST_FAULT) {
            error = "core_inconsistent";
            goto done;
        }
        ticks_consumed += last_result.consumed_ticks;
        remaining -= last_result.consumed_ticks;
        if (last_result.stop_reason != VS_ADVANCE_STOP_BUDGET_EXHAUSTED || remaining == 0U) break;
    }

    if (vs_instance_get_cpu_state(instance, &cpu_state) != VS_OK) {
        error = "core_snapshot";
        goto done;
    }
    if (options.has_memory &&
        vs_instance_read_memory(instance, options.memory_address, memory_bytes,
                                options.memory_length) != VS_OK) {
        error = "core_memory";
        goto done;
    }
    if (!print_result(options.ticks, ticks_consumed, &last_result, &cpu_state,
                      options.memory_address, memory_bytes, options.memory_length,
                      options.has_memory, options.profile_id)) {
        error = "output";
        goto done;
    }
    exit_code = 0;

done:
    if (instance != NULL) (void)vs_instance_destroy(&instance);
    free(image);
    if (exit_code != 0) return refuse(error != NULL ? error : "refused");
    return exit_code;
}
