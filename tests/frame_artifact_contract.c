/* Independent equality comparator for the Phase 33 visible frame artifact
 * (plan 33-01).
 *
 * Re-runs the original profile-7 tile guest through the public API, converts the
 * actual bytes returned by vs_instance_copy_video_frame with its own
 * implementation of the pinned RGB555-to-8-bit bit-replication rule, and
 * compares the CLI PPM payload byte for byte. It never trusts the CLI's own
 * sidecar and never re-renders the guest. Emits exactly one JSON line.
 * This is a software-model observation, not Saturn hardware evidence.
 */
#define _POSIX_C_SOURCE 200809L
#if defined(__APPLE__)
#define _DARWIN_C_SOURCE
#endif
#include "virtuasaturn/core.h"

#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#define FRAME_WIDTH UINT32_C(320)
#define FRAME_HEIGHT UINT32_C(224)
#define FRAME_ROW_BYTES ((size_t)640)
#define FRAME_BYTES (FRAME_ROW_BYTES * (size_t)FRAME_HEIGHT)
#define PIXEL_PAYLOAD_BYTES ((size_t)FRAME_WIDTH * (size_t)FRAME_HEIGHT * 3U)
#define PPM_HEADER "P6\n320 224\n255\n"
#define PPM_HEADER_BYTES ((size_t)15)
#define PPM_TOTAL_BYTES (PPM_HEADER_BYTES + PIXEL_PAYLOAD_BYTES)
#define PPM_READ_CAPACITY ((size_t)215060)
#define CHUNK_TICKS UINT64_C(4096)
#define DEFAULT_TICKS UINT64_C(1048576)
#define MAX_TICKS UINT64_C(2097152)

static void json_string(const char *value)
{
    const unsigned char *cursor = (const unsigned char *)value;

    (void)putchar('"');
    while (*cursor != 0) {
        switch (*cursor) {
        case '"':
            (void)fputs("\\\"", stdout);
            break;
        case '\\':
            (void)fputs("\\\\", stdout);
            break;
        case '\n':
            (void)fputs("\\n", stdout);
            break;
        case '\r':
            (void)fputs("\\r", stdout);
            break;
        case '\t':
            (void)fputs("\\t", stdout);
            break;
        default:
            if (*cursor < 0x20) {
                (void)printf("\\u%04x", (unsigned int)*cursor);
            } else {
                (void)putchar((int)*cursor);
            }
            break;
        }
        ++cursor;
    }
    (void)putchar('"');
}

static int fail_record(const char *detail, const char *control)
{
    (void)fputs("{\"status\":\"fail\",\"detail\":", stdout);
    json_string(detail);
    (void)fputs(",\"control\":", stdout);
    json_string(control);
    (void)fputs("}\n", stdout);
    return 1;
}

/* A typed control detail that also names the public API status it required. */
static int typed_fail_record(const char *detail, const char *control, int api_status)
{
    (void)fputs("{\"status\":\"fail\",\"detail\":", stdout);
    json_string(detail);
    (void)fputs(",\"control\":", stdout);
    json_string(control);
    (void)printf(",\"api_status\":%d}\n", api_status);
    return 1;
}

static int parse_unsigned(const char *text, uint64_t maximum, uint64_t *out_value)
{
    char *end = NULL;
    unsigned long long value;

    if (text == NULL || text[0] == '\0' || text[0] == '-' || text[0] == '+') {
        return 0;
    }
    errno = 0;
    value = strtoull(text, &end, 0);
    if (errno != 0 || end == text || end == NULL || *end != '\0' ||
        value > (unsigned long long)maximum) {
        return 0;
    }
    *out_value = (uint64_t)value;
    return 1;
}

/* Bounded regular-file read. Rejects non-regular files and files larger than the
 * caller's capacity, and requires at least one byte. */
static int read_regular_bounded(const char *path, uint8_t *buffer, size_t capacity,
                                size_t *out_size)
{
    struct stat info;
    size_t amount = 0;
    int descriptor = open(path, O_RDONLY | O_NONBLOCK);

    if (descriptor < 0) {
        return 0;
    }
    if (fstat(descriptor, &info) != 0 || !S_ISREG(info.st_mode) ||
        info.st_size <= 0 || (uintmax_t)info.st_size > (uintmax_t)capacity) {
        (void)close(descriptor);
        return 0;
    }
    while (amount < capacity) {
        const ssize_t count = read(descriptor, buffer + amount, capacity - amount);
        if (count < 0) {
            if (errno == EINTR) {
                continue;
            }
            (void)close(descriptor);
            return 0;
        }
        if (count == 0) {
            break;
        }
        amount += (size_t)count;
    }
    if (close(descriptor) != 0 || amount == 0) {
        return 0;
    }
    *out_size = amount;
    return 1;
}

/* Compare the PPM bytes (of ppm_size bytes) against the actual copied frame
 * under the pinned bit-replication rule. Returns NULL on equality, otherwise
 * a typed detail. `expected` is caller-owned scratch of PIXEL_PAYLOAD_BYTES. */
static const char *compare_frame(const uint8_t *copied, const uint8_t *ppm,
                                 size_t ppm_size, uint8_t *expected)
{
    size_t pixel;

    if (ppm_size != PPM_TOTAL_BYTES) {
        return "ppm_size";
    }
    if (memcmp(ppm, PPM_HEADER, PPM_HEADER_BYTES) != 0) {
        return "ppm_header";
    }
    for (pixel = 0; pixel < (size_t)FRAME_WIDTH * (size_t)FRAME_HEIGHT; ++pixel) {
        const unsigned word = ((unsigned)copied[pixel * 2U] << 8U) |
                              (unsigned)copied[pixel * 2U + 1U];
        unsigned r = word & 0x1fU;
        unsigned g = (word >> 5U) & 0x1fU;
        unsigned b = (word >> 10U) & 0x1fU;
        r = (r << 3U) | (r >> 2U);
        g = (g << 3U) | (g >> 2U);
        b = (b << 3U) | (b >> 2U);
        expected[pixel * 3U] = (uint8_t)r;
        expected[pixel * 3U + 1U] = (uint8_t)g;
        expected[pixel * 3U + 2U] = (uint8_t)b;
    }
    if (memcmp(ppm + PPM_HEADER_BYTES, expected, PIXEL_PAYLOAD_BYTES) != 0) {
        return "wrong_pixel";
    }
    return NULL;
}

int main(int argc, char **argv)
{
    const char *fixture = NULL;
    const char *ppm_path = NULL;
    const char *control = "none";
    const char *detail = NULL;
    uint64_t ticks = DEFAULT_TICKS;
    int saw_fixture = 0;
    int saw_ppm = 0;
    int saw_control = 0;
    int saw_ticks = 0;
    uint8_t image[VS_DIRECT_LOAD_IMAGE_CAPACITY];
    uint8_t copied[FRAME_BYTES];
    uint8_t expected[PIXEL_PAYLOAD_BYTES];
    uint8_t ppm[PPM_READ_CAPACITY];
    size_t image_size = 0;
    size_t ppm_size = 0;
    vs_instance *machine = NULL;
    vs_video_frame_info info;
    vs_advance_result result;
    uint64_t consumed_ticks = 0;
    uint64_t observed_tick = 0;
    int have_frame = 0;
    int ok = 0;
    int i;

    memset(&info, 0, sizeof info);
    memset(&result, 0, sizeof result);

    for (i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--fixture") == 0) {
            if (saw_fixture != 0 || i + 1 >= argc) {
                return fail_record("arguments", control);
            }
            fixture = argv[++i];
            saw_fixture = 1;
        } else if (strcmp(argv[i], "--ppm") == 0) {
            if (saw_ppm != 0 || i + 1 >= argc) {
                return fail_record("arguments", control);
            }
            ppm_path = argv[++i];
            saw_ppm = 1;
        } else if (strcmp(argv[i], "--control") == 0) {
            if (saw_control != 0 || i + 1 >= argc) {
                return fail_record("arguments", control);
            }
            control = argv[++i];
            saw_control = 1;
        } else if (strcmp(argv[i], "--ticks") == 0) {
            uint64_t parsed;
            if (saw_ticks != 0 || i + 1 >= argc ||
                !parse_unsigned(argv[++i], MAX_TICKS, &parsed)) {
                return fail_record("arguments", control);
            }
            ticks = parsed;
            saw_ticks = 1;
        } else {
            return fail_record("arguments", control);
        }
    }
    if (saw_fixture == 0 || saw_ppm == 0 ||
        (strcmp(control, "none") != 0 && strcmp(control, "wrong-pixel") != 0 &&
         strcmp(control, "truncated-frame") != 0 && strcmp(control, "missing-frame") != 0)) {
        return fail_record("arguments", control);
    }

    if (!read_regular_bounded(fixture, image, sizeof image, &image_size)) {
        detail = "image";
        goto done;
    }
    if (vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2_TILE, &machine) != VS_OK) {
        detail = "create";
        goto done;
    }
    if (vs_instance_load_direct(machine, image, image_size,
                                VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                VS_DIRECT_LOAD_DEFAULT_ADDRESS) != VS_OK) {
        detail = "load";
        goto done;
    }

    if (strcmp(control, "missing-frame") == 0) {
        /* No advance has run, so the public copy must refuse with NOT_READY. */
        const vs_status copy_status =
            vs_instance_copy_video_frame(machine, copied, sizeof copied, &info);
        (void)vs_instance_destroy(&machine);
        if (copy_status != VS_NOT_READY) {
            return typed_fail_record("missing_frame_unexpected", control, (int)copy_status);
        }
        return typed_fail_record("missing_frame", control, (int)copy_status);
    }

    while (consumed_ticks < ticks && have_frame == 0) {
        const uint64_t remaining = ticks - consumed_ticks;
        const uint64_t request = remaining < CHUNK_TICKS ? remaining : CHUNK_TICKS;
        vs_status status = vs_instance_advance(machine, request, &result);

        if (status != VS_OK) {
            detail = "advance";
            goto done;
        }
        consumed_ticks += result.consumed_ticks;
        if (result.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT) {
            detail = "frame_unavailable";
            goto done;
        }
        {
            vs_status copy_status =
                vs_instance_copy_video_frame(machine, copied, sizeof copied, &info);
            if (copy_status == VS_OK) {
                observed_tick = result.total_ticks;
                have_frame = 1;
                break;
            }
            if (copy_status != VS_NOT_READY) {
                detail = "copy";
                goto done;
            }
        }
        if (result.consumed_ticks == 0) {
            detail = "no_progress";
            goto done;
        }
    }
    if (have_frame == 0) {
        detail = "frame_unavailable";
        goto done;
    }

    if (!read_regular_bounded(ppm_path, ppm, sizeof ppm, &ppm_size)) {
        detail = "ppm_read";
        goto done;
    }

    if (strcmp(control, "truncated-frame") == 0) {
        /* A capacity one byte short is refused by the API before any copy; a
         * 215,039-byte payload must then be rejected, never accepted. */
        const vs_status copy_status =
            vs_instance_copy_video_frame(machine, copied, FRAME_BYTES - 1U, &info);
        (void)vs_instance_destroy(&machine);
        if (copy_status != VS_LIMIT_EXCEEDED) {
            return typed_fail_record("truncated_frame_unexpected", control, (int)copy_status);
        }
        detail = compare_frame(copied, ppm,
                               PPM_HEADER_BYTES + PIXEL_PAYLOAD_BYTES - 1U, expected);
        if (detail == NULL) {
            return typed_fail_record("truncated_frame_accepted", control, (int)copy_status);
        }
        return typed_fail_record("truncated_frame", control, (int)copy_status);
    }
    if (strcmp(control, "wrong-pixel") == 0) {
        if (ppm_size != PPM_TOTAL_BYTES) {
            (void)vs_instance_destroy(&machine);
            return typed_fail_record("wrong_pixel_unexpected", control, 0);
        }
        ppm[PPM_HEADER_BYTES] = (uint8_t)(ppm[PPM_HEADER_BYTES] ^ 0xffU);
        detail = compare_frame(copied, ppm, ppm_size, expected);
        (void)vs_instance_destroy(&machine);
        if (detail == NULL) {
            return typed_fail_record("wrong_pixel_accepted", control, 0);
        }
        return fail_record("wrong_pixel", control);
    }

    detail = compare_frame(copied, ppm, ppm_size, expected);
    if (detail != NULL) {
        goto done;
    }

    (void)printf("{\"status\":\"pass\",\"frame_id\":%" PRIu64
                 ",\"tick\":%" PRIu64 ",\"payload_bytes\":%zu,\"total_bytes\":%zu}\n",
                 info.frame_id, observed_tick, PIXEL_PAYLOAD_BYTES, PPM_TOTAL_BYTES);
    ok = 1;

done:
    if (machine != NULL) {
        (void)vs_instance_destroy(&machine);
    }
    if (ok == 0) {
        return fail_record(detail != NULL ? detail : "internal", control);
    }
    return fflush(stdout) == 0 && ferror(stdout) == 0 ? 0 : 1;
}
