#include "virtuasaturn/core.h"

#include <errno.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
#include <fcntl.h>
#include <io.h>
#include <sys/stat.h>
#include <sys/types.h>
typedef struct _stat vs_input_stat;
typedef int vs_input_read_result;
#define VS_INPUT_OPEN(path) _open((path), _O_RDONLY | _O_BINARY)
#define VS_INPUT_FSTAT(fd, info) _fstat((fd), (info))
#define VS_PATH_STAT(path, info) _stat((path), (info))
#define VS_INPUT_READ(fd, buffer, length) \
    _read((fd), (buffer), (unsigned int)(length))
#define VS_INPUT_CLOSE(fd) _close(fd)
#define VS_INPUT_IS_REGULAR(info) \
    (((info).st_mode & _S_IFMT) == _S_IFREG)
#else
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
typedef struct stat vs_input_stat;
typedef ssize_t vs_input_read_result;
#define VS_INPUT_OPEN(path) open((path), O_RDONLY | O_NONBLOCK)
#define VS_INPUT_FSTAT(fd, info) fstat((fd), (info))
#define VS_PATH_STAT(path, info) stat((path), (info))
#define VS_INPUT_READ(fd, buffer, length) read((fd), (buffer), (length))
#define VS_INPUT_CLOSE(fd) close(fd)
#define VS_INPUT_IS_REGULAR(info) S_ISREG((info).st_mode)
#endif

#ifndef VS_BUILD_COMPILER_ID
#define VS_BUILD_COMPILER_ID "unknown"
#endif
#ifndef VS_BUILD_COMPILER_VERSION
#define VS_BUILD_COMPILER_VERSION "unknown"
#endif
#ifndef VS_BUILD_CONFIGURATION
#define VS_BUILD_CONFIGURATION "unknown"
#endif

#define RUNNER_CHUNK_TICKS UINT64_C(8)
#define RUNNER_TOTAL_TICKS UINT64_C(128)
#define RUNNER_RESULT_COUNT ((size_t)5)
#define TRACER_RESULT_COUNT ((size_t)14)
#define TRACER_DEFAULT_BUDGET UINT64_C(4096)
#define TRACER_DEFAULT_CHUNK UINT64_C(8)
#define TRACER_EXPECTED_DISPATCHES UINT64_C(94)

/* Phase 33 build-tree frame artifact. The RGB555 frame is the published
 * vs_instance_copy_video_frame payload; the PPM P6 pixel payload is exactly
 * 320*224*3 bytes and the ASCII header is separately bounded. */
#define FRAME_WIDTH UINT32_C(320)
#define FRAME_HEIGHT UINT32_C(224)
#define FRAME_ROW_BYTES ((size_t)640)
#define FRAME_BYTES (FRAME_ROW_BYTES * (size_t)FRAME_HEIGHT)
#define FRAME_PIXEL_PAYLOAD_BYTES ((size_t)FRAME_WIDTH * (size_t)FRAME_HEIGHT * 3U)
/* The P6 payload is tightly packed at width*3 bytes per row; FRAME_ROW_BYTES
 * is the source RGB555 row stride. The sidecar records both so a consumer
 * cannot walk the P6 payload with the source stride. */
#define FRAME_PPM_ROW_BYTES ((size_t)FRAME_WIDTH * 3U)
#define FRAME_PPM_HEADER "P6\n320 224\n255\n"
#define FRAME_PPM_HEADER_BYTES ((size_t)15)
#define FRAME_PPM_TOTAL_BYTES (FRAME_PPM_HEADER_BYTES + FRAME_PIXEL_PAYLOAD_BYTES)
#define FRAME_SIDECAR_CAPACITY ((size_t)4096)
#define FRAME_SIDECAR_PATH_CAPACITY ((size_t)4096)
#define FRAME_DEFAULT_TICKS UINT64_C(1048576)
#define FRAME_MAX_TICKS UINT64_C(2097152)
/* Optional profile-5 WAV path: S16 stereo at the existing host 44,100 Hz
 * label, with the data separately bounded below the PPM payload. The guest's
 * cadence is synthetic policy, not hardware timing. */
#define FRAME_WAV_MAX_TICKS UINT64_C(8388608)
#define FRAME_WAV_DATA_CAPACITY ((size_t)65536)
#define FRAME_WAV_MAX_FRAMES (FRAME_WAV_DATA_CAPACITY / 4U)
#define FRAME_WAV_DRAIN_FRAMES ((size_t)256)
#define FRAME_WAV_RATE UINT32_C(44100)
#define FRAME_WAV_CHANNELS UINT32_C(2)
#define FRAME_WAV_BITS UINT32_C(16)
#define FRAME_WAV_HEADER_BYTES ((size_t)44)
#define FRAME_INPUT_MAX_EVENTS ((size_t)16)

typedef struct {
    uint32_t address;
    const char *name;
    uint32_t value;
} expected_word;

static const expected_word expected_words[RUNNER_RESULT_COUNT] = {
    {UINT32_C(64), "incremented_127", UINT32_C(128)},
    {UINT32_C(68), "sign_extended_minus_one", UINT32_MAX},
    {UINT32_C(72), "wrapping_add", UINT32_C(0)},
    {UINT32_C(76), "register_copy", UINT32_C(127)},
    {UINT32_C(80), "memory_reload", UINT32_C(128)}
};

static int fail(const char *operation, vs_status status)
{
    (void)fprintf(stderr, "virtuasaturn-headless: %s failed with status %d\n", operation, (int)status);
    return 1;
}

static int lifecycle_main(void)
{
    vs_instance *instance_a = NULL;
    vs_instance *instance_b = NULL;
    vs_instance_state state_a;
    vs_instance_state state_b;
    vs_profile_info profile;
    vs_video_capability_info video;
    vs_audio_capability_info audio;
    vs_status status;

    status = vs_profile_get(VS_PROFILE_DIRECT_DIAGNOSTIC, &profile);
    if (status != VS_OK || profile.name == NULL ||
        strcmp(profile.name, "direct-diagnostic") != 0 ||
        profile.machine == NULL ||
        strcmp(profile.machine,
               "Sega Saturn target; bounded SH-2 diagnostic subset only; hardware unqualified") != 0 ||
        profile.revision == NULL || strcmp(profile.revision, "unqualified") != 0 ||
        profile.area == NULL || strcmp(profile.area, "unqualified") != 0 ||
        profile.video_timing == NULL || strcmp(profile.video_timing, "unqualified") != 0 ||
        profile.boot_route == NULL ||
        strcmp(profile.boot_route,
               "direct diagnostic injection (copied images and bounded SH-2 subset; retail IPL/firmware/disc boot unavailable)") != 0 ||
        profile.media == NULL || strcmp(profile.media, "no media support implemented") != 0 ||
        profile.peripherals == NULL || strcmp(profile.peripherals, "unqualified") != 0 ||
        profile.retail_ipl_available != UINT32_C(0) ||
        profile.firmware_boot_available != UINT32_C(0) ||
        profile.disc_boot_available != UINT32_C(0)) {
        return fail("direct-diagnostic profile query", status);
    }

    status = vs_video_capability(VS_PROFILE_DIRECT_DIAGNOSTIC, &video);
    if (status != VS_OK || video.available != UINT32_C(0) ||
        video.format != VS_VIDEO_FORMAT_NONE || video.width != UINT32_C(0) ||
        video.height != UINT32_C(0)) {
        return fail("unavailable video capability query", status);
    }
    status = vs_audio_capability(VS_PROFILE_DIRECT_DIAGNOSTIC, &audio);
    if (status != VS_OK || audio.available != UINT32_C(0) ||
        audio.format != VS_AUDIO_FORMAT_NONE || audio.channels != UINT32_C(0) ||
        audio.cadence_numerator != UINT32_C(0) ||
        audio.cadence_denominator != UINT32_C(0)) {
        return fail("unavailable audio capability query", status);
    }

    status = vs_instance_create(VS_PROFILE_DIRECT_DIAGNOSTIC, &instance_a);
    if (status != VS_OK || instance_a == NULL) {
        return fail("create instance A", status);
    }

    status = vs_instance_create(VS_PROFILE_DIRECT_DIAGNOSTIC, &instance_b);
    if (status != VS_OK || instance_b == NULL || instance_a == instance_b) {
        (void)vs_instance_destroy(&instance_a);
        return fail("create independent instance B", status);
    }

    status = vs_instance_get_state(instance_a, &state_a);
    if (status != VS_OK || state_a.reset_generation != UINT64_C(0)) {
        goto failed;
    }
    status = vs_instance_get_state(instance_b, &state_b);
    if (status != VS_OK || state_b.reset_generation != UINT64_C(0)) {
        goto failed;
    }

    status = vs_instance_reset(instance_a);
    if (status != VS_OK) {
        goto failed;
    }
    status = vs_instance_get_state(instance_a, &state_a);
    if (status != VS_OK || state_a.reset_generation != UINT64_C(1)) {
        goto failed;
    }
    status = vs_instance_get_state(instance_b, &state_b);
    if (status != VS_OK || state_b.reset_generation != UINT64_C(0)) {
        goto failed;
    }

    status = vs_instance_destroy(&instance_a);
    if (status != VS_OK || instance_a != NULL) {
        goto failed;
    }
    status = vs_instance_reset(instance_b);
    if (status != VS_OK) {
        goto failed;
    }
    status = vs_instance_get_state(instance_b, &state_b);
    if (status != VS_OK || state_b.reset_generation != UINT64_C(1)) {
        goto failed;
    }
    status = vs_instance_destroy(&instance_b);
    if (status != VS_OK || instance_b != NULL) {
        goto failed;
    }

    (void)printf("VirtuaSaturn profile=%s\n", profile.name);
    (void)printf("Machine: %s\n", profile.machine);
    (void)printf("Revision: %s\n", profile.revision);
    (void)printf("Area: %s\n", profile.area);
    (void)printf("Video timing: %s\n", profile.video_timing);
    (void)printf("Boot route: %s\n", profile.boot_route);
    (void)printf("Media: %s\n", profile.media);
    (void)printf("Peripherals: %s\n", profile.peripherals);
    (void)puts("Boot availability: retail IPL=unavailable firmware=unavailable disc=unavailable");
    (void)printf("Video capability: available=no format=none width=%" PRIu32 " height=%" PRIu32 "\n",
                  video.width,
                  video.height);
    (void)printf("Audio capability: available=no format=none channels=%" PRIu32 " cadence=%" PRIu32 "/%" PRIu32 "\n",
                  audio.channels,
                  audio.cadence_numerator,
                  audio.cadence_denominator);
    (void)puts("Evidence: default lifecycle mode. Use --diagnostic IMAGE to execute a bounded direct-diagnostic guest; Saturn hardware behavior remains unqualified.");
    return 0;

failed:
    (void)fail("two-instance lifecycle check", status);
    if (instance_a != NULL) {
        (void)vs_instance_destroy(&instance_a);
    }
    if (instance_b != NULL) {
        (void)vs_instance_destroy(&instance_b);
    }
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

static int read_bounded_image(const char *path,
                              uint8_t *image,
                              size_t image_capacity,
                              size_t *out_size)
{
    FILE *file;
    size_t amount;
    int close_status;

    file = fopen(path, "rb");
    if (file == NULL) {
        (void)fprintf(stderr, "virtuasaturn-headless: could not open diagnostic image\n");
        return 0;
    }

    amount = fread(image, 1, image_capacity + 1, file);
    if (ferror(file) != 0) {
        (void)fprintf(stderr, "virtuasaturn-headless: failed while reading diagnostic image\n");
        (void)fclose(file);
        return 0;
    }
    close_status = fclose(file);
    if (close_status != 0) {
        (void)fprintf(stderr, "virtuasaturn-headless: failed while closing diagnostic image\n");
        return 0;
    }
    if (amount > image_capacity) {
        (void)fprintf(stderr, "virtuasaturn-headless: diagnostic image exceeds the profile limit\n");
        return 0;
    }
    if (amount == 0) {
        (void)fprintf(stderr, "virtuasaturn-headless: diagnostic image is empty\n");
        return 0;
    }

    *out_size = amount;
    return 1;
}

static int read_bounded_regular_image(const char *path,
                                      uint8_t *image,
                                      size_t image_capacity,
                                      size_t *out_size)
{
    vs_input_stat info;
    size_t amount = 0;
    int descriptor;
    int close_status;

    /* O_NONBLOCK keeps opening a FIFO from waiting for a writer. The type and
     * size checks then apply to the descriptor actually read, including when
     * the path is a symlink or changes between lookup and open. */
    descriptor = VS_INPUT_OPEN(path);
    if (descriptor < 0) {
        (void)fprintf(stderr, "virtuasaturn-headless: could not open tracer image\n");
        return 0;
    }
    if (VS_INPUT_FSTAT(descriptor, &info) != 0 || !VS_INPUT_IS_REGULAR(info)) {
        (void)fprintf(stderr,
                      "virtuasaturn-headless: tracer image must be a regular file\n");
        (void)VS_INPUT_CLOSE(descriptor);
        return 0;
    }
    if (info.st_size < 0 || (uintmax_t)info.st_size > (uintmax_t)image_capacity) {
        (void)fprintf(stderr,
                      "virtuasaturn-headless: diagnostic image exceeds the profile limit\n");
        (void)VS_INPUT_CLOSE(descriptor);
        return 0;
    }

    while (amount <= image_capacity) {
        vs_input_read_result count = VS_INPUT_READ(
            descriptor, image + amount, image_capacity + 1U - amount);
        if (count < 0) {
            if (errno == EINTR) continue;
            (void)fprintf(stderr,
                          "virtuasaturn-headless: failed while reading tracer image\n");
            (void)VS_INPUT_CLOSE(descriptor);
            return 0;
        }
        if (count == 0) break;
        amount += (size_t)count;
    }

    close_status = VS_INPUT_CLOSE(descriptor);
    if (close_status != 0) {
        (void)fprintf(stderr,
                      "virtuasaturn-headless: failed while closing tracer image\n");
        return 0;
    }
    if (amount > image_capacity) {
        (void)fprintf(stderr,
                      "virtuasaturn-headless: diagnostic image exceeds the profile limit\n");
        return 0;
    }
    if (amount == 0) {
        (void)fprintf(stderr, "virtuasaturn-headless: diagnostic image is empty\n");
        return 0;
    }

    *out_size = amount;
    return 1;
}

static const char *stop_reason_name(vs_advance_stop_reason reason)
{
    switch (reason) {
    case VS_ADVANCE_STOP_BUDGET_EXHAUSTED:
        return "budget_exhausted";
    case VS_ADVANCE_STOP_NO_IMAGE:
        return "no_image";
    case VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT:
        return "waiting_for_interrupt";
    case VS_ADVANCE_STOP_GUEST_FAULT:
        return "guest_fault";
    }
    return "unknown";
}

static const char *fault_kind_name(vs_guest_fault_kind kind)
{
    switch (kind) {
    case VS_GUEST_FAULT_NONE:
        return "none";
    case VS_GUEST_FAULT_FETCH_ALIGNMENT:
        return "fetch_alignment";
    case VS_GUEST_FAULT_FETCH_RANGE:
        return "fetch_range";
    case VS_GUEST_FAULT_DATA_ALIGNMENT:
        return "data_alignment";
    case VS_GUEST_FAULT_DATA_RANGE:
        return "data_range";
    case VS_GUEST_FAULT_UNKNOWN_OPCODE:
        return "unknown_opcode";
    case VS_GUEST_FAULT_ILLEGAL_DELAY_SLOT:
        return "illegal_delay_slot";
    case VS_GUEST_FAULT_UNSUPPORTED_INSTRUCTION:
        return "unsupported_instruction";
    case VS_GUEST_FAULT_GRAPHICS_COMMAND:
        return "graphics_command";
    case VS_GUEST_FAULT_GRAPHICS_CONFIGURATION:
        return "graphics_configuration";
    case VS_GUEST_FAULT_GRAPHICS_RANGE:
        return "graphics_range";
    case VS_GUEST_FAULT_GRAPHICS_TRANSITION:
        return "graphics_transition";
    case VS_GUEST_FAULT_GRAPHICS_LIMIT:
        return "graphics_limit";
    case VS_GUEST_FAULT_AUDIO_ACCESS_WIDTH:
        return "audio_access_width";
    case VS_GUEST_FAULT_AUDIO_UNADMITTED:
        return "audio_unadmitted";
    case VS_GUEST_FAULT_AUDIO_UNINITIALIZED:
        return "audio_uninitialized";
    case VS_GUEST_FAULT_AUDIO_UNSUPPORTED:
        return "audio_unsupported";
    case VS_GUEST_FAULT_SCU_ACCESS_WIDTH:
        return "scu_access_width";
    case VS_GUEST_FAULT_SCU_UNADMITTED:
        return "scu_unadmitted";
    case VS_GUEST_FAULT_SCU_WRITE_PROTECTED:
        return "scu_write_protected";
    case VS_GUEST_FAULT_SCU_UNIMPLEMENTED:
        return "scu_unimplemented";
    case VS_GUEST_FAULT_CRAM_ACCESS_WIDTH:
        return "cram_access_width";
    case VS_GUEST_FAULT_CRAM_UNSUPPORTED:
        return "cram_unsupported";
    case VS_GUEST_FAULT_GRAPHICS_LINK_TARGET:
        return "graphics_link_target";
    case VS_GUEST_FAULT_GRAPHICS_LIST_EXHAUSTED:
        return "graphics_list_exhausted";
    case VS_GUEST_FAULT_GRAPHICS_NBG1_MODE:
        return "graphics_nbg1_mode";
    case VS_GUEST_FAULT_GRAPHICS_NBG1_CONFLICT:
        return "graphics_nbg1_conflict";
    case VS_GUEST_FAULT_GRAPHICS_CALL_NESTED:
        return "graphics_call_nested";
    case VS_GUEST_FAULT_GRAPHICS_RETURN_EMPTY:
        return "graphics_return_empty";
    }
    return "unknown";
}

static const char *fault_stage_name(vs_fault_stage stage)
{
    switch (stage) {
    case VS_FAULT_STAGE_NONE:
        return "none";
    case VS_FAULT_STAGE_FETCH:
        return "fetch";
    case VS_FAULT_STAGE_DATA:
        return "data";
    case VS_FAULT_STAGE_EXCEPTION:
        return "exception";
    case VS_FAULT_STAGE_GRAPHICS:
        return "graphics";
    case VS_FAULT_STAGE_AUDIO:
        return "audio";
    case VS_FAULT_STAGE_SCU:
        return "scu";
    case VS_FAULT_STAGE_CRAM:
        return "cram";
    case VS_FAULT_STAGE_INTERRUPT:
        return "interrupt";
    }
    return "unknown";
}

static void print_json_string(const char *value)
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
        case '\b':
            (void)fputs("\\b", stdout);
            break;
        case '\f':
            (void)fputs("\\f", stdout);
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

static int read_result_words(const vs_instance *instance, uint32_t values[RUNNER_RESULT_COUNT])
{
    size_t index;

    for (index = 0; index < RUNNER_RESULT_COUNT; ++index) {
        uint8_t bytes[4];
        vs_status status = vs_instance_read_memory(instance,
                                                   expected_words[index].address,
                                                   bytes,
                                                   sizeof(bytes));
        if (status != VS_OK) {
            (void)fprintf(stderr, "virtuasaturn-headless: failed to read diagnostic result %zu\n", index);
            return 0;
        }
        values[index] = ((uint32_t)bytes[0] << 24) |
                        ((uint32_t)bytes[1] << 16) |
                        ((uint32_t)bytes[2] << 8) |
                        (uint32_t)bytes[3];
    }
    return 1;
}

static void print_fault(const vs_advance_result *result)
{
    (void)fputs("\"fault\":{\"kind\":", stdout);
    print_json_string(fault_kind_name(result->fault_kind));
    (void)fputs(",\"pc\":", stdout);
    if (result->fault_pc_valid != 0) {
        (void)printf("%" PRIu32, result->fault_pc);
    } else {
        (void)fputs("null", stdout);
    }
    (void)fputs(",\"opcode\":", stdout);
    if (result->fault_opcode_valid != 0) {
        (void)printf("%" PRIu32, result->fault_opcode);
    } else {
        (void)fputs("null", stdout);
    }
    (void)fputs(",\"address\":", stdout);
    if (result->fault_address_valid != 0) {
        (void)printf("%" PRIu32, result->fault_address);
    } else {
        (void)fputs("null", stdout);
    }
    (void)putchar('}');
}

/* The bounded typed-fault ring in chronological order. It carries only numeric
 * machine state; pc and address are null when their validity flag is clear. */
static void print_fault_history(const vs_instance *instance)
{
    vs_fault_history history;
    uint32_t index;

    (void)fputs(",\"fault_history\":[", stdout);
    if (instance == NULL || vs_instance_fault_history_get(instance, &history) != VS_OK) {
        (void)putchar(']');
        return;
    }
    for (index = 0U; index < history.count; ++index) {
        const vs_fault_event *event = &history.events[index];
        if (index != 0U) (void)putchar(',');
        (void)printf("{\"tick\":%" PRIu64 ",\"kind\":", event->tick);
        print_json_string(fault_kind_name(event->kind));
        (void)fputs(",\"stage\":", stdout);
        print_json_string(fault_stage_name(event->stage));
        (void)fputs(",\"pc\":", stdout);
        if (event->pc_valid != 0U) (void)printf("%" PRIu32, event->pc);
        else (void)fputs("null", stdout);
        (void)fputs(",\"address\":", stdout);
        if (event->address_valid != 0U) (void)printf("%" PRIu32, event->address);
        else (void)fputs("null", stdout);
        (void)putchar('}');
    }
    (void)putchar(']');
}

static int print_record(const vs_instance *instance,
                         size_t image_size,
                         uint64_t requested_ticks,
                         uint64_t requested_by_core,
                         uint64_t consumed_ticks,
                         uint64_t total_ticks,
                         uint64_t total_bound,
                         const vs_advance_result *last_result,
                         const uint32_t expected[RUNNER_RESULT_COUNT],
                         const uint32_t observed[RUNNER_RESULT_COUNT],
                         int semantics_match,
                         int waiting,
                         const vs_profile_info *profile,
                         const vs_video_capability_info *video,
                         const vs_audio_capability_info *audio)
{
    size_t index;
    int passed = semantics_match && waiting &&
                 last_result->stop_reason != VS_ADVANCE_STOP_GUEST_FAULT;

    (void)fputs("{\"schema_version\":1,\"producer\":{\"component\":\"virtuasaturn-headless\",\"field_origin\":\"executable\"},\"profile\":{\"id\":\"direct-diagnostic\",\"name\":", stdout);
    print_json_string(profile->name);
    (void)fputs(",\"machine\":", stdout);
    print_json_string(profile->machine);
    (void)fputs(",\"qualification\":\"synthetic direct-diagnostic model only\"},", stdout);
    (void)fputs("\"build\":{\"compiler_id\":", stdout);
    print_json_string(VS_BUILD_COMPILER_ID);
    (void)fputs(",\"compiler_version\":", stdout);
    print_json_string(VS_BUILD_COMPILER_VERSION);
    (void)fputs(",\"configuration\":", stdout);
    print_json_string(VS_BUILD_CONFIGURATION);
    (void)fputs(",\"c_standard\":201710},", stdout);
    (void)printf("\"fixture\":{\"byte_length\":%zu,\"sha256\":null,\"sha256_origin\":\"host harness\"},", image_size);
    (void)fputs("\"input_schedule\":[],\"expectation_origin\":{\"source\":\"Renesas SH-1/SH-2/SH-DSP Software Manual, Rev. 5.00\",\"url\":\"https://www.renesas.com/en/document/mas/sh-1sh-2sh-dsp-software-manual?r=1054696\",\"sections\":[\"6.1.2 ADD\",\"6.1.33 MOV\",\"6.1.34 MOV.L\",\"6.1.44 NOP\",\"6.1.61 SLEEP\",\"3.2 big-endian memory layout\"],\"claim\":\"manual-derived instruction facts, not hardware validation\"},", stdout);
    (void)fputs("\"semantic\":{\"expected\":[", stdout);
    for (index = 0; index < RUNNER_RESULT_COUNT; ++index) {
        if (index != 0) {
            (void)putchar(',');
        }
        (void)printf("{\"address\":%" PRIu32 ",\"name\":", expected_words[index].address);
        print_json_string(expected_words[index].name);
        (void)printf(",\"value\":%" PRIu32 "}", expected[index]);
    }
    (void)fputs("],\"observed\":[", stdout);
    for (index = 0; index < RUNNER_RESULT_COUNT; ++index) {
        if (index != 0) {
            (void)putchar(',');
        }
        (void)printf("{\"address\":%" PRIu32 ",\"name\":", expected_words[index].address);
        print_json_string(expected_words[index].name);
        (void)printf(",\"value\":%" PRIu32 "}", observed[index]);
    }
    (void)printf("],\"pass\":%s},", passed ? "true" : "false");
    (void)fputs("\"time\":{\"unit\":\"synthetic_diagnostic_dispatch_tick\",", stdout);
    (void)printf("\"requested\":%" PRIu64 ",\"requested_by_core\":%" PRIu64 ",\"consumed\":%" PRIu64 ",\"total\":%" PRIu64 ",\"bound\":%" PRIu64 ",\"stop_reason\":",
                 requested_ticks,
                 requested_by_core,
                 consumed_ticks,
                 total_ticks,
                 total_bound);
    print_json_string(stop_reason_name(last_result->stop_reason));
    (void)fputs("},", stdout);
    print_fault(last_result);
    print_fault_history(instance);
    (void)fputs(",\"outputs\":{\"video\":{\"available\":", stdout);
    (void)fputs(video->available != 0 ? "true" : "false", stdout);
    (void)fputs(",\"raw_artifacts_emitted\":false},\"audio\":{\"available\":", stdout);
    (void)fputs(audio->available != 0 ? "true" : "false", stdout);
    (void)fputs(",\"raw_artifacts_emitted\":false}},", stdout);
    (void)fputs("\"qualification_limits\":[\"No Saturn hardware execution or timing qualification\",\"No firmware, retail IPL, or disc boot\",\"No implemented raw video or audio output\",\"No CPU, SCU, media, or peripheral completeness claim\"],", stdout);
    (void)fputs("\"evidence_origins\":{\"execution\":\"executable using public C API\",\"fixture_content_sha256\":\"host harness enrichment\",\"expected_values\":\"runner literals cross-checked with fixture manifest and cited manual\"}}\n", stdout);
    return fflush(stdout) == 0 && ferror(stdout) == 0;
}

static int diagnostic_main(const char *image_path, int argc, char **argv)
{
    uint8_t image[VS_DIAGNOSTIC_IMAGE_CAPACITY + 1];
    size_t image_size = 0;
    uint32_t expected[RUNNER_RESULT_COUNT];
    uint32_t observed[RUNNER_RESULT_COUNT] = {0};
    vs_instance *instance = NULL;
    vs_profile_info profile;
    vs_video_capability_info video;
    vs_audio_capability_info audio;
    vs_advance_result last_result;
    uint64_t total_bound = RUNNER_TOTAL_TICKS;
    uint64_t requested_by_core = 0;
    uint64_t consumed_ticks = 0;
    size_t index;
    int saw_budget = 0;
    int saw_override = 0;
    int result_code = 1;
    vs_status status;

    memset(&last_result, 0, sizeof(last_result));
    last_result.stop_reason = VS_ADVANCE_STOP_BUDGET_EXHAUSTED;
    for (index = 0; index < RUNNER_RESULT_COUNT; ++index) {
        expected[index] = expected_words[index].value;
    }

    for (index = 0; index < (size_t)argc; ++index) {
        if (strcmp(argv[index], "--budget") == 0) {
            uint64_t parsed;
            if (saw_budget != 0 || index + 1 >= (size_t)argc ||
                !parse_unsigned(argv[index + 1], RUNNER_TOTAL_TICKS, &parsed)) {
                (void)fprintf(stderr, "usage: virtuasaturn-headless --diagnostic IMAGE [--budget 0..128] [--expect-override ADDRESS VALUE]\n");
                return 2;
            }
            total_bound = parsed;
            saw_budget = 1;
            ++index;
        } else if (strcmp(argv[index], "--expect-override") == 0) {
            uint64_t address;
            uint64_t value;
            size_t result_index;
            int found = 0;
            if (saw_override != 0 || index + 2 >= (size_t)argc ||
                !parse_unsigned(argv[index + 1], UINT32_MAX, &address) ||
                !parse_unsigned(argv[index + 2], UINT32_MAX, &value)) {
                (void)fprintf(stderr, "usage: virtuasaturn-headless --diagnostic IMAGE [--budget 0..128] [--expect-override ADDRESS VALUE]\n");
                return 2;
            }
            for (result_index = 0; result_index < RUNNER_RESULT_COUNT; ++result_index) {
                if (expected_words[result_index].address == (uint32_t)address) {
                    expected[result_index] = (uint32_t)value;
                    found = 1;
                    break;
                }
            }
            if (found == 0) {
                (void)fprintf(stderr, "virtuasaturn-headless: expectation override address is not in the result layout\n");
                return 2;
            }
            saw_override = 1;
            index += 2;
        } else {
            (void)fprintf(stderr, "usage: virtuasaturn-headless --diagnostic IMAGE [--budget 0..128] [--expect-override ADDRESS VALUE]\n");
            return 2;
        }
    }

    if (!read_bounded_image(image_path, image, VS_DIAGNOSTIC_IMAGE_CAPACITY, &image_size)) {
        return 1;
    }
    status = vs_profile_get(VS_PROFILE_DIRECT_DIAGNOSTIC, &profile);
    if (status != VS_OK) {
        return fail("profile query", status);
    }
    status = vs_video_capability(VS_PROFILE_DIRECT_DIAGNOSTIC, &video);
    if (status != VS_OK) {
        return fail("video capability query", status);
    }
    status = vs_audio_capability(VS_PROFILE_DIRECT_DIAGNOSTIC, &audio);
    if (status != VS_OK) {
        return fail("audio capability query", status);
    }
    status = vs_instance_create(VS_PROFILE_DIRECT_DIAGNOSTIC, &instance);
    if (status != VS_OK || instance == NULL) {
        (void)fail("create diagnostic instance", status);
        goto cleanup;
    }
    status = vs_instance_load(instance, image, image_size, UINT32_C(0), UINT32_C(0));
    if (status != VS_OK) {
        (void)fail("load diagnostic image", status);
        goto cleanup;
    }

    while (consumed_ticks < total_bound &&
           last_result.stop_reason == VS_ADVANCE_STOP_BUDGET_EXHAUSTED) {
        uint64_t remaining = total_bound - consumed_ticks;
        uint64_t chunk = remaining < RUNNER_CHUNK_TICKS ? remaining : RUNNER_CHUNK_TICKS;
        status = vs_instance_advance(instance, chunk, &last_result);
        if (status != VS_OK) {
            (void)fail("advance diagnostic instance", status);
            goto cleanup;
        }
        requested_by_core += chunk;
        consumed_ticks += last_result.consumed_ticks;
        if (last_result.consumed_ticks == 0 &&
            last_result.stop_reason == VS_ADVANCE_STOP_BUDGET_EXHAUSTED) {
            break;
        }
    }

    if (!read_result_words(instance, observed)) {
        goto cleanup;
    }
    {
        int semantics_match = 1;
        int waiting = last_result.stop_reason == VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT;
        for (index = 0; index < RUNNER_RESULT_COUNT; ++index) {
            if (observed[index] != expected[index]) {
                semantics_match = 0;
            }
        }
        if (!print_record(instance,
                          image_size,
                          total_bound,
                          requested_by_core,
                          consumed_ticks,
                          last_result.total_ticks,
                          RUNNER_TOTAL_TICKS,
                          &last_result,
                          expected,
                          observed,
                          semantics_match,
                          waiting,
                          &profile,
                          &video,
                          &audio)) {
            (void)fprintf(stderr, "virtuasaturn-headless: failed to deliver diagnostic record\n");
            result_code = 1;
        } else {
            result_code = semantics_match && waiting &&
                          last_result.stop_reason != VS_ADVANCE_STOP_GUEST_FAULT ? 0 : 1;
        }
    }

cleanup:
    if (instance != NULL) {
        vs_status destroy_status = vs_instance_destroy(&instance);
        if (destroy_status != VS_OK) {
            (void)fail("destroy diagnostic instance", destroy_status);
            result_code = 1;
        }
    }
    return result_code;
}

static const expected_word interaction_words[RUNNER_RESULT_COUNT] = {
    {512, "master_store", 7}, {516, "positive_word", 32767},
    {520, "negative_word", UINT32_C(4294934529)},
    {524, "logical_input", 5}, {528, "shared_store", 7}
};

static int interaction_main(const char *path, int argc, char **argv)
{
    uint8_t image[VS_DIAGNOSTIC_IMAGE_CAPACITY + 1];
    size_t image_size = 0;
    uint64_t bound = RUNNER_TOTAL_TICKS, requested = 0, consumed = 0, transfers = 0;
    uint32_t expected[5], observed[5];
    int saw_budget = 0, saw_override = 0, matched = 1, result_code = 1, success = 0;
    vs_instance *instance = NULL;
    vs_profile_info profile;
    vs_video_capability_info video;
    vs_audio_capability_info audio;
    vs_advance_result result = {0};
    const vs_input_event inputs[] = {{0,1},{12,5}};
    const vs_scu_transfer transfer = {3,UINT32_C(0x06000000),UINT32_C(0x05c00000),4};
    for (size_t i = 0; i < 5; ++i) expected[i] = interaction_words[i].value;
    for (int i = 0; i < argc; ++i) {
        uint64_t value, address;
        if (strcmp(argv[i], "--budget") == 0 && !saw_budget && i + 1 < argc &&
            parse_unsigned(argv[i+1], RUNNER_TOTAL_TICKS, &value)) {
            bound = value; saw_budget = 1; ++i;
        } else if (strcmp(argv[i], "--expect-override") == 0 && !saw_override && i + 2 < argc &&
                   parse_unsigned(argv[i+1], UINT32_MAX, &address) &&
                   parse_unsigned(argv[i+2], UINT32_MAX, &value)) {
            size_t j;
            for (j = 0; j < 5; ++j) if (interaction_words[j].address == address) break;
            if (j == 5) return 2;
            expected[j] = (uint32_t)value; saw_override = 1; i += 2;
        } else {
            (void)fputs("usage: --interaction IMAGE [--budget 0..128] [--expect-override ADDRESS VALUE]\n", stderr);
            return 2;
        }
    }
    if (strcmp(VS_BUILD_COMPILER_ID,"unknown") == 0 ||
        strcmp(VS_BUILD_COMPILER_VERSION,"unknown") == 0 ||
        strcmp(VS_BUILD_CONFIGURATION,"unknown") == 0) return 1;
    if (!read_bounded_image(path,image,VS_DIAGNOSTIC_IMAGE_CAPACITY,&image_size)) return 1;
    if (vs_profile_get(VS_PROFILE_SHARED_DIAGNOSTIC,&profile) != VS_OK ||
        vs_video_capability(VS_PROFILE_SHARED_DIAGNOSTIC,&video) != VS_OK ||
        vs_audio_capability(VS_PROFILE_SHARED_DIAGNOSTIC,&audio) != VS_OK ||
        vs_instance_create(VS_PROFILE_SHARED_DIAGNOSTIC,&instance) != VS_OK) goto cleanup;
    if (vs_instance_load_shared(instance,image,image_size,0,64) != VS_OK ||
        vs_instance_schedule_input(instance,inputs,2) != VS_OK ||
        vs_instance_schedule_scu_transfer(instance,&transfer) != VS_OK) goto cleanup;
    while (consumed < bound && result.stop_reason == VS_ADVANCE_STOP_BUDGET_EXHAUSTED) {
        uint64_t chunk = bound-consumed < RUNNER_CHUNK_TICKS ? bound-consumed : RUNNER_CHUNK_TICKS;
        if (vs_instance_advance(instance,chunk,&result) != VS_OK) goto cleanup;
        requested += chunk;
        consumed += result.consumed_ticks;
        transfers += result.consumed_scu_transfers;
        if (result.consumed_ticks == 0) break;
    }
    for (size_t i = 0; i < 5; ++i) {
        uint8_t bytes[4];
        if (vs_instance_read_memory(instance,interaction_words[i].address,bytes,4) != VS_OK) goto cleanup;
        observed[i] = ((uint32_t)bytes[0]<<24) | ((uint32_t)bytes[1]<<16) |
                      ((uint32_t)bytes[2]<<8) | bytes[3];
        if (observed[i] != expected[i]) matched = 0;
    }
    success = matched && result.stop_reason == VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT &&
              result.fault_kind == VS_GUEST_FAULT_NONE && consumed == 20 &&
              result.total_ticks == 20 && result.total_instructions == 27 && transfers == 1;
    (void)fputs("{\"schema_version\":2,\"producer\":{\"component\":\"virtuasaturn-headless\"},\"build\":{\"compiler_id\":",stdout);
    print_json_string(VS_BUILD_COMPILER_ID);
    (void)fputs(",\"compiler_version\":",stdout); print_json_string(VS_BUILD_COMPILER_VERSION);
    (void)fputs(",\"configuration\":",stdout); print_json_string(VS_BUILD_CONFIGURATION);
    (void)fputs(",\"c_standard\":201710},\"profile\":{\"id\":",stdout);
    print_json_string(profile.name);
    (void)fputs(",\"boot_route\":",stdout); print_json_string(profile.boot_route);
    (void)printf("},\"fixture\":{\"byte_length\":%zu,\"sha256\":null,\"sha256_origin\":\"host harness\"},",image_size);
    (void)fputs("\"input_schedule\":[{\"timestamp\":0,\"buttons\":1},{\"timestamp\":12,\"buttons\":5}],\"scu_schedule\":{\"timestamp\":3,\"source_address\":100663296,\"destination_address\":96468992,\"byte_count\":4},",stdout);
    (void)printf("\"expectation_override\":%s,\"semantic\":{\"expected\":[",saw_override?"true":"false");
    for (size_t i = 0; i < 5; ++i) {
        if (i) (void)putchar(',');
        (void)printf("{\"address\":%" PRIu32 ",\"name\":",interaction_words[i].address);
        print_json_string(interaction_words[i].name);
        (void)printf(",\"value\":%" PRIu32 "}",expected[i]);
    }
    (void)fputs("],\"observed\":[",stdout);
    for (size_t i = 0; i < 5; ++i) {
        if (i) (void)putchar(',');
        (void)printf("{\"address\":%" PRIu32 ",\"name\":",interaction_words[i].address);
        print_json_string(interaction_words[i].name);
        (void)printf(",\"value\":%" PRIu32 "}",observed[i]);
    }
    (void)printf("],\"pass\":%s},\"time\":{\"unit\":\"synthetic_shared_machine_tick\",\"requested\":%" PRIu64 ",\"bound\":128,\"requested_by_core\":%" PRIu64 ",\"consumed\":%" PRIu64 ",\"total\":%" PRIu64 ",\"instructions\":%" PRIu64 ",\"scu_transfers\":%" PRIu64 ",\"stop_reason\":",
                 success?"true":"false",bound,requested,consumed,result.total_ticks,result.total_instructions,transfers);
    print_json_string(stop_reason_name(result.stop_reason));
    (void)fputs("},\"fault\":{\"kind\":",stdout); print_json_string(fault_kind_name(result.fault_kind));
    (void)fputs(",\"cpu\":",stdout);
    if (result.fault_cpu_valid) (void)printf("%" PRIu32,result.fault_cpu); else (void)fputs("null",stdout);
    (void)fputs(",\"pc\":",stdout);
    if (result.fault_pc_valid) (void)printf("%" PRIu32,result.fault_pc); else (void)fputs("null",stdout);
    (void)fputs(",\"opcode\":",stdout);
    if (result.fault_opcode_valid) (void)printf("%" PRIu32,result.fault_opcode); else (void)fputs("null",stdout);
    (void)fputs(",\"address\":",stdout);
    if (result.fault_address_valid) (void)printf("%" PRIu32,result.fault_address); else (void)fputs("null",stdout);
    (void)printf("},\"outputs\":{\"video\":{\"available\":%s,\"raw_artifacts_emitted\":false},\"audio\":{\"available\":%s,\"raw_artifacts_emitted\":false}},",
                 video.available?"true":"false",audio.available?"true":"false");
    (void)fputs("\"expectation_origin\":{\"manual\":\"Renesas SH-1/SH-2/SH-DSP Software Manual Rev 5 and Sega SCU/VDP1 manuals\",\"urls\":[\"https://www.renesas.com/en/document/mas/sh-1sh-2sh-dsp-software-manual?r=1054696\",\"https://antime.kapsi.fi/sega/files/ST-097-R5-072694.pdf\"],\"listing_reference\":\"tests/fixtures/shared-interaction/program.s\"},\"qualification_limits\":[\"Synthetic diagnostic scheduling and input latch; not Saturn timing or SMPC\",\"No hardware qualification, SCU MMIO, interrupt resume, firmware or disc boot\",\"No raw video/audio, rendering, retail compatibility or completeness claim\"]}\n",stdout);
    result_code = success ? 0 : 1;
    if (fflush(stdout) != 0 || ferror(stdout)) result_code = 1;
cleanup:
    if (vs_instance_destroy(&instance) != VS_OK) result_code = 1;
    return result_code;
}

static const expected_word tracer_words[TRACER_RESULT_COUNT] = {
    {UINT32_C(0x06020000), "immediate_and_register_arithmetic", UINT32_C(0x00000080)},
    {UINT32_C(0x06020008), "signed_byte_load", UINT32_MAX},
    {UINT32_C(0x06020010), "signed_word_load", UINT32_C(0xffffff80)},
    {UINT32_C(0x06020018), "big_endian_word_composition", UINT32_C(0x12345678)},
    {UINT32_C(0x0602001c), "cache_through_alias_read", UINT32_C(0x12345678)},
    {UINT32_C(0x06020020), "signed_comparison_and_branch_path", UINT32_C(0x0000002a)},
    {UINT32_C(0x06020024), "bra_delay_slot", UINT32_C(0x00000002)},
    {UINT32_C(0x06020028), "bsr_delay_slot", UINT32_C(0x00000005)},
    {UINT32_C(0x0602002c), "bsr_target", UINT32_C(0x0000002a)},
    {UINT32_C(0x06020030), "rts_after_bsr_delay_slot", UINT32_C(0x00000007)},
    {UINT32_C(0x06020034), "jsr_delay_slot", UINT32_C(0x00000009)},
    {UINT32_C(0x06020038), "jsr_target", UINT32_C(0x00000017)},
    {UINT32_C(0x0602003c), "rts_after_jsr_delay_slot", UINT32_C(0x0000000b)},
    {UINT32_C(0x06020040), "pc_relative_signed_word_load", UINT32_C(0xffffff80)}
};

static int read_tracer_results(const vs_instance *instance,
                               uint32_t values[TRACER_RESULT_COUNT])
{
    size_t index;

    for (index = 0; index < TRACER_RESULT_COUNT; ++index) {
        uint8_t bytes[4];
        vs_status status = vs_instance_read_memory(instance, tracer_words[index].address,
                                                   bytes, sizeof(bytes));
        if (status != VS_OK) {
            (void)fprintf(stderr, "virtuasaturn-headless: failed to read tracer result %zu\n", index);
            return 0;
        }
        values[index] = ((uint32_t)bytes[0] << 24) |
                        ((uint32_t)bytes[1] << 16) |
                        ((uint32_t)bytes[2] << 8) |
                        (uint32_t)bytes[3];
    }
    return 1;
}

static int print_tracer_record(const vs_instance *instance,
                               size_t image_size,
                               uint64_t budget,
                               uint64_t chunk_size,
                               uint64_t requested_by_core,
                               uint64_t consumed_ticks,
                               const vs_advance_result *last_result,
                               const uint32_t expected[TRACER_RESULT_COUNT],
                               const uint32_t observed[TRACER_RESULT_COUNT],
                               int semantics_match,
                               const vs_profile_info *profile,
                               const vs_video_capability_info *video,
                               const vs_audio_capability_info *audio)
{
    size_t index;
    int waiting = last_result->stop_reason == VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT;
    int passed = semantics_match && waiting && last_result->fault_kind == VS_GUEST_FAULT_NONE &&
                 consumed_ticks == TRACER_EXPECTED_DISPATCHES &&
                 last_result->total_ticks == TRACER_EXPECTED_DISPATCHES &&
                 last_result->total_instructions == TRACER_EXPECTED_DISPATCHES;

    (void)fputs("{\"schema_version\":1,\"producer\":{\"component\":\"virtuasaturn-headless\",\"field_origin\":\"executable\"},\"build\":{\"compiler_id\":", stdout);
    print_json_string(VS_BUILD_COMPILER_ID);
    (void)fputs(",\"compiler_version\":", stdout);
    print_json_string(VS_BUILD_COMPILER_VERSION);
    (void)fputs(",\"configuration\":", stdout);
    print_json_string(VS_BUILD_CONFIGURATION);
    (void)fputs(",\"c_standard\":201710},\"profile\":{\"id\":\"direct-load\",\"name\":", stdout);
    print_json_string(profile->name);
    (void)fputs(",\"machine\":", stdout);
    print_json_string(profile->machine);
    (void)fputs(",\"boot_route\":", stdout);
    print_json_string(profile->boot_route);
    (void)fputs(",\"entry\":100679680,\"qualification\":\"synthetic direct-load software profile only\"},", stdout);
    (void)printf("\"fixture\":{\"byte_length\":%zu,\"entry\":100679680,\"sha256\":null,\"sha256_origin\":\"Python standard-library host harness\"},", image_size);
    (void)fputs("\"semantic\":{\"expected\":[", stdout);
    for (index = 0; index < TRACER_RESULT_COUNT; ++index) {
        if (index != 0) (void)putchar(',');
        (void)printf("{\"address\":%" PRIu32 ",\"value\":%" PRIu32 "}",
                     tracer_words[index].address, expected[index]);
    }
    (void)fputs("],\"observed\":[", stdout);
    for (index = 0; index < TRACER_RESULT_COUNT; ++index) {
        if (index != 0) (void)putchar(',');
        (void)printf("{\"address\":%" PRIu32 ",\"value\":%" PRIu32 "}",
                     tracer_words[index].address, observed[index]);
    }
    (void)printf("],\"pass\":%s},\"time\":{\"unit\":\"synthetic_direct_load_instruction_dispatch\",\"requested\":%" PRIu64 ",\"requested_by_core\":%" PRIu64 ",\"consumed\":%" PRIu64 ",\"total\":%" PRIu64 ",\"bound\":%" PRIu64 ",\"chunk\":%" PRIu64 ",\"instructions\":%" PRIu64 ",\"stop_reason\":",
                 passed ? "true" : "false", budget, requested_by_core, consumed_ticks,
                 last_result->total_ticks, budget, chunk_size,
                 last_result->total_instructions);
    print_json_string(stop_reason_name(last_result->stop_reason));
    (void)fputs("},", stdout);
    print_fault(last_result);
    print_fault_history(instance);
    (void)fputs(",\"outputs\":{\"video\":{\"available\":", stdout);
    (void)fputs(video->available != 0 ? "true" : "false", stdout);
    (void)fputs(",\"raw_artifacts_emitted\":false},\"audio\":{\"available\":", stdout);
    (void)fputs(audio->available != 0 ? "true" : "false", stdout);
    (void)fputs(",\"raw_artifacts_emitted\":false}},", stdout);
    (void)fputs("\"expectation_origin\":{\"source\":\"Renesas SH-1/SH-2/SH-DSP Software Manual, Rev. 5.00\",\"url\":\"https://www.renesas.com/en/document/mas/sh-1sh-2sh-dsp-software-manual\",\"sections\":[\"3.2\",\"6.1.2\",\"6.1.8\",\"6.1.10\",\"6.1.12-13\",\"6.1.16\",\"6.1.26\",\"6.1.33-34\",\"6.1.52\",\"6.1.61\"],\"claim\":\"manual-derived instruction facts and source-reviewed fixture trace; not hardware validation\"},", stdout);
    (void)fputs("\"qualification_limits\":[\"No Saturn hardware execution or timing qualification\",\"No firmware, retail IPL, or disc boot\",\"No raw video or audio output\",\"No CPU, SCU, media, or peripheral completeness claim\"],", stdout);
    (void)fputs("\"evidence_origins\":{\"execution\":\"executable using public C API\",\"fixture_content_sha256\":\"Python standard-library host harness\",\"expected_values\":\"independent runner literals cross-checked with the assembled manifest and cited manual\"}}\n", stdout);
    return fflush(stdout) == 0 && ferror(stdout) == 0;
}

static int tracer_main(const char *path, int argc, char **argv)
{
    uint8_t image[VS_DIRECT_LOAD_IMAGE_CAPACITY + 1U];
    size_t image_size = 0;
    uint32_t expected[TRACER_RESULT_COUNT];
    uint32_t observed[TRACER_RESULT_COUNT] = {0};
    vs_instance *instance = NULL;
    vs_profile_info profile;
    vs_video_capability_info video;
    vs_audio_capability_info audio;
    vs_advance_result last_result;
    uint64_t budget = TRACER_DEFAULT_BUDGET;
    uint64_t chunk_size = TRACER_DEFAULT_CHUNK;
    uint64_t requested_by_core = 0;
    uint64_t consumed_ticks = 0;
    int saw_budget = 0;
    int saw_chunk = 0;
    int saw_override = 0;
    int semantics_match = 1;
    int result_code = 1;
    size_t index;
    vs_status status;

    memset(&last_result, 0, sizeof(last_result));
    last_result.stop_reason = VS_ADVANCE_STOP_BUDGET_EXHAUSTED;
    for (index = 0; index < TRACER_RESULT_COUNT; ++index) {
        expected[index] = tracer_words[index].value;
    }

    for (index = 0; index < (size_t)argc; ++index) {
        if (strcmp(argv[index], "--budget") == 0) {
            uint64_t parsed;
            if (saw_budget != 0 || index + 1U >= (size_t)argc ||
                !parse_unsigned(argv[index + 1U], VS_DIRECT_LOAD_TICKS_PER_CALL, &parsed)) {
                (void)fprintf(stderr, "usage: virtuasaturn-headless --tracer IMAGE [--budget 0..4096] [--chunk 1..4096] [--expect-override ADDRESS VALUE]\n");
                return 2;
            }
            budget = parsed;
            saw_budget = 1;
            ++index;
        } else if (strcmp(argv[index], "--chunk") == 0) {
            uint64_t parsed;
            if (saw_chunk != 0 || index + 1U >= (size_t)argc ||
                !parse_unsigned(argv[index + 1U], VS_DIRECT_LOAD_TICKS_PER_CALL, &parsed) ||
                parsed == 0) {
                (void)fprintf(stderr, "usage: virtuasaturn-headless --tracer IMAGE [--budget 0..4096] [--chunk 1..4096] [--expect-override ADDRESS VALUE]\n");
                return 2;
            }
            chunk_size = parsed;
            saw_chunk = 1;
            ++index;
        } else if (strcmp(argv[index], "--expect-override") == 0) {
            uint64_t address;
            uint64_t value;
            int found = 0;
            if (saw_override != 0 || index + 2U >= (size_t)argc ||
                !parse_unsigned(argv[index + 1U], UINT32_MAX, &address) ||
                !parse_unsigned(argv[index + 2U], UINT32_MAX, &value)) {
                (void)fprintf(stderr, "usage: virtuasaturn-headless --tracer IMAGE [--budget 0..4096] [--chunk 1..4096] [--expect-override ADDRESS VALUE]\n");
                return 2;
            }
            for (size_t result_index = 0; result_index < TRACER_RESULT_COUNT; ++result_index) {
                if (tracer_words[result_index].address == (uint32_t)address) {
                    expected[result_index] = (uint32_t)value;
                    found = 1;
                    break;
                }
            }
            if (found == 0) {
                (void)fprintf(stderr, "virtuasaturn-headless: expectation override address is not in the tracer result layout\n");
                return 2;
            }
            saw_override = 1;
            index += 2U;
        } else {
            (void)fprintf(stderr, "usage: virtuasaturn-headless --tracer IMAGE [--budget 0..4096] [--chunk 1..4096] [--expect-override ADDRESS VALUE]\n");
            return 2;
        }
    }

    if (!read_bounded_regular_image(path, image,
                                    VS_DIRECT_LOAD_IMAGE_CAPACITY, &image_size)) {
        return 1;
    }
    status = vs_profile_get(VS_PROFILE_DIRECT_LOAD, &profile);
    if (status != VS_OK) return fail("direct-load profile query", status);
    status = vs_video_capability(VS_PROFILE_DIRECT_LOAD, &video);
    if (status != VS_OK) return fail("direct-load video capability query", status);
    status = vs_audio_capability(VS_PROFILE_DIRECT_LOAD, &audio);
    if (status != VS_OK) return fail("direct-load audio capability query", status);
    status = vs_instance_create(VS_PROFILE_DIRECT_LOAD, &instance);
    if (status != VS_OK || instance == NULL) {
        (void)fail("create direct-load instance", status);
        goto cleanup;
    }
    status = vs_instance_load_direct(instance, image, image_size,
                                     VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                     VS_DIRECT_LOAD_DEFAULT_ADDRESS);
    if (status != VS_OK) {
        (void)fail("load direct-load image", status);
        goto cleanup;
    }

    while (consumed_ticks < budget &&
           last_result.stop_reason == VS_ADVANCE_STOP_BUDGET_EXHAUSTED) {
        uint64_t remaining = budget - consumed_ticks;
        uint64_t request = remaining < chunk_size ? remaining : chunk_size;
        status = vs_instance_advance(instance, request, &last_result);
        if (status != VS_OK) {
            (void)fail("advance direct-load instance", status);
            goto cleanup;
        }
        requested_by_core += request;
        consumed_ticks += last_result.consumed_ticks;
        if (last_result.consumed_ticks == 0 &&
            last_result.stop_reason == VS_ADVANCE_STOP_BUDGET_EXHAUSTED) break;
    }
    if (!read_tracer_results(instance, observed)) goto cleanup;
    for (index = 0; index < TRACER_RESULT_COUNT; ++index) {
        if (observed[index] != expected[index]) semantics_match = 0;
    }
    if (!print_tracer_record(instance, image_size, budget, chunk_size, requested_by_core,
                             consumed_ticks, &last_result, expected, observed,
                             semantics_match, &profile, &video, &audio)) {
        (void)fprintf(stderr, "virtuasaturn-headless: failed to deliver tracer record\n");
        result_code = 1;
    } else {
        int passed = semantics_match &&
                     last_result.stop_reason == VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT &&
                     last_result.fault_kind == VS_GUEST_FAULT_NONE &&
                     consumed_ticks == TRACER_EXPECTED_DISPATCHES &&
                     last_result.total_ticks == TRACER_EXPECTED_DISPATCHES &&
                     last_result.total_instructions == TRACER_EXPECTED_DISPATCHES;
        result_code = passed ? 0 : 1;
    }

cleanup:
    if (instance != NULL) {
        vs_status destroy_status = vs_instance_destroy(&instance);
        if (destroy_status != VS_OK) {
            (void)fail("destroy direct-load instance", destroy_status);
            result_code = 1;
        }
    }
    return result_code;
}

static void frame_usage(void)
{
    (void)fprintf(stderr,
                  "usage: virtuasaturn-headless --frame IMAGE [--profile 5|6|7|9|10|11|12] "
                  "[--ticks 0..2097152 for profiles 6/7/9/10/11/12; 0..8388608 for profile 5] "
                  "(--out PPM and/or --wav WAV; --wav requires profile 5) "
                  "[--input-start N] [--input-step N] [--buttons a,b,c]\n");
}

/* Convert the published 143,360-byte big-endian RGB555 frame to 215,040 PPM
 * RGB24 bytes under the pinned bit-replication rule. Bit 15 is clear and the
 * fields are B[14:10], G[9:5], R[4:0]; each channel is (c5 << 3) | (c5 >> 2). */
static void frame_rgb555_to_rgb24(const uint8_t *rgb555, uint8_t *rgb24)
{
    size_t pixel;

    for (pixel = 0; pixel < (size_t)FRAME_WIDTH * (size_t)FRAME_HEIGHT; ++pixel) {
        const unsigned word = ((unsigned)rgb555[pixel * 2U] << 8U) |
                              (unsigned)rgb555[pixel * 2U + 1U];
        const unsigned r5 = word & 0x1fU;
        const unsigned g5 = (word >> 5U) & 0x1fU;
        const unsigned b5 = (word >> 10U) & 0x1fU;
        rgb24[pixel * 3U] = (uint8_t)((r5 << 3U) | (r5 >> 2U));
        rgb24[pixel * 3U + 1U] = (uint8_t)((g5 << 3U) | (g5 >> 2U));
        rgb24[pixel * 3U + 2U] = (uint8_t)((b5 << 3U) | (b5 >> 2U));
    }
}

static int write_frame_ppm(const char *path, const uint8_t *payload)
{
    FILE *file = fopen(path, "wb");
    int ok;

    if (file == NULL) {
        (void)fprintf(stderr, "virtuasaturn-headless: could not open frame output\n");
        return 0;
    }
    ok = fwrite(FRAME_PPM_HEADER, 1, FRAME_PPM_HEADER_BYTES, file) == FRAME_PPM_HEADER_BYTES &&
         fwrite(payload, 1, FRAME_PIXEL_PAYLOAD_BYTES, file) == FRAME_PIXEL_PAYLOAD_BYTES;
    if (fclose(file) != 0) {
        ok = 0;
    }
    if (ok == 0) {
        (void)fprintf(stderr, "virtuasaturn-headless: failed while writing frame output\n");
        (void)remove(path);
    }
    return ok;
}

static int write_frame_sidecar(const char *path, const char *text, size_t length)
{
    FILE *file = fopen(path, "wb");
    int ok;

    if (file == NULL) {
        (void)fprintf(stderr, "virtuasaturn-headless: could not open frame sidecar\n");
        return 0;
    }
    ok = fwrite(text, 1, length, file) == length;
    if (fclose(file) != 0) {
        ok = 0;
    }
    if (ok == 0) {
        (void)fprintf(stderr, "virtuasaturn-headless: failed while writing frame sidecar\n");
        (void)remove(path);
    }
    return ok;
}

/* Parse up to FRAME_INPUT_MAX_EVENTS comma-separated uint32 button masks.
 * Empty tokens, a trailing comma and an over-capacity list are refused. */
static int frame_parse_buttons(const char *text, uint32_t *buttons, size_t capacity,
                               size_t *out_count)
{
    const char *cursor = text;
    size_t count = 0;

    if (text == NULL || text[0] == '\0') {
        return 0;
    }
    while (*cursor != '\0') {
        char token[16];
        size_t length = 0;
        uint64_t parsed;

        while (cursor[length] != '\0' && cursor[length] != ',') {
            if (length + 1U >= sizeof token) {
                return 0;
            }
            token[length] = cursor[length];
            ++length;
        }
        token[length] = '\0';
        if (length == 0 || !parse_unsigned(token, UINT32_MAX, &parsed) ||
            count >= capacity) {
            return 0;
        }
        buttons[count] = (uint32_t)parsed;
        ++count;
        cursor += length;
        if (*cursor == ',') {
            ++cursor;
            if (*cursor == '\0') {
                return 0;
            }
        }
    }
    *out_count = count;
    return count > 0 ? 1 : 0;
}

static void frame_wav_le16(uint8_t *out, uint32_t value)
{
    out[0] = (uint8_t)(value & UINT32_C(0xff));
    out[1] = (uint8_t)((value >> 8U) & UINT32_C(0xff));
}

static void frame_wav_le32(uint8_t *out, uint32_t value)
{
    out[0] = (uint8_t)(value & UINT32_C(0xff));
    out[1] = (uint8_t)((value >> 8U) & UINT32_C(0xff));
    out[2] = (uint8_t)((value >> 16U) & UINT32_C(0xff));
    out[3] = (uint8_t)((value >> 24U) & UINT32_C(0xff));
}

/* Canonical 44-byte RIFF/WAVE header, fmt PCM, S16 stereo at 44,100 Hz, then
 * the interleaved PCM little-endian. pcm_bytes is a multiple of four. */
static int write_frame_wav(const char *path, const uint8_t *pcm, size_t pcm_bytes)
{
    uint8_t header[FRAME_WAV_HEADER_BYTES];
    uint8_t chunk[4096];
    const uint32_t data_bytes = (uint32_t)pcm_bytes;
    FILE *file;
    size_t offset = 0;
    int ok = 1;

    if (pcm_bytes % 4U != 0 || pcm_bytes > (size_t)UINT32_MAX) {
        return 0;
    }
    memcpy(header + 0, "RIFF", 4);
    frame_wav_le32(header + 4, UINT32_C(36) + data_bytes);
    memcpy(header + 8, "WAVE", 4);
    memcpy(header + 12, "fmt ", 4);
    frame_wav_le32(header + 16, UINT32_C(16));
    frame_wav_le16(header + 20, UINT32_C(1));
    frame_wav_le16(header + 22, FRAME_WAV_CHANNELS);
    frame_wav_le32(header + 24, FRAME_WAV_RATE);
    frame_wav_le32(header + 28,
                   FRAME_WAV_RATE * FRAME_WAV_CHANNELS * (FRAME_WAV_BITS / 8U));
    frame_wav_le16(header + 32,
                   FRAME_WAV_CHANNELS * (FRAME_WAV_BITS / 8U));
    frame_wav_le16(header + 34, FRAME_WAV_BITS);
    memcpy(header + 36, "data", 4);
    frame_wav_le32(header + 40, data_bytes);

    file = fopen(path, "wb");
    if (file == NULL) {
        (void)fprintf(stderr, "virtuasaturn-headless: could not open WAV output\n");
        return 0;
    }
    if (fwrite(header, 1, sizeof header, file) != sizeof header) {
        ok = 0;
    }
    while (ok != 0 && offset < pcm_bytes) {
        size_t amount = pcm_bytes - offset;
        size_t k;

        if (amount > sizeof chunk) {
            amount = sizeof chunk;
        }
        for (k = 0; k + 1U < amount; k += 2U) {
            int16_t sample;
            uint16_t value;

            memcpy(&sample, pcm + offset + k, sizeof sample);
            value = (uint16_t)sample;
            chunk[k] = (uint8_t)(value & UINT16_C(0xff));
            chunk[k + 1U] = (uint8_t)(value >> 8U);
        }
        if (fwrite(chunk, 1, amount, file) != amount) {
            ok = 0;
        }
        offset += amount;
    }
    if (fclose(file) != 0) {
        ok = 0;
    }
    if (ok == 0) {
        (void)fprintf(stderr, "virtuasaturn-headless: failed while writing WAV output\n");
        (void)remove(path);
    }
    return ok;
}

/* Split a path into its parent directory and final component. Returns 0 when
 * the path has no usable final component or the directory does not fit. */
static int frame_split_path(const char *path, char *directory, size_t capacity,
                            const char **base)
{
    const char *separator = NULL;
    const char *cursor;
    size_t length;

    for (cursor = path; *cursor != '\0'; ++cursor) {
        if (*cursor == '/'
#if defined(_WIN32)
            || *cursor == '\\'
#endif
        ) {
            separator = cursor;
        }
    }
    if (separator == NULL) {
        if (capacity < 2U) {
            return 0;
        }
        directory[0] = '.';
        directory[1] = '\0';
        *base = path;
    } else {
        length = (size_t)(separator - path);
        if (length == 0U) {
            if (capacity < 2U) {
                return 0;
            }
            directory[0] = '/';
            directory[1] = '\0';
        } else {
            if (length + 1U > capacity) {
                return 0;
            }
            memcpy(directory, path, length);
            directory[length] = '\0';
        }
        *base = separator + 1;
    }
    return **base != '\0' && strcmp(*base, ".") != 0 && strcmp(*base, "..") != 0;
}

/* True when two directory names resolve to the same directory. POSIX compares
 * the directory inode; Windows compares the absolute names because its _stat
 * does not report a stable inode. */
static int frame_paths_same_directory(const char *a, const char *b)
{
#if defined(_WIN32)
    char *a_full = _fullpath(NULL, a, 0);
    char *b_full = _fullpath(NULL, b, 0);
    int equal = a_full != NULL && b_full != NULL && _stricmp(a_full, b_full) == 0;

    free(a_full);
    free(b_full);
    return equal;
#else
    vs_input_stat a_info;
    vs_input_stat b_info;

    return VS_PATH_STAT(a, &a_info) == 0 && VS_PATH_STAT(b, &b_info) == 0 &&
           a_info.st_dev == b_info.st_dev && a_info.st_ino != 0 &&
           a_info.st_ino == b_info.st_ino;
#endif
}

/* Resolved path identity for the frame CLI's output guard. The CLI refuses an
 * output path that names the input image through a different spelling
 * ("./image.bin"), a symlink or a hardlink, and refuses two outputs that
 * collide. Existing names are compared by (st_dev, st_ino); a name that does
 * not exist yet is compared by parent-directory identity plus final component,
 * since a missing name cannot be the existing input. The check runs before any
 * output is opened, so a refused run never truncates the input. Build-tree
 * confinement stays the harness's responsibility. */
static int frame_paths_equal(const char *a, const char *b)
{
    vs_input_stat a_info;
    vs_input_stat b_info;
    char a_directory[FRAME_SIDECAR_PATH_CAPACITY];
    char b_directory[FRAME_SIDECAR_PATH_CAPACITY];
    const char *a_base;
    const char *b_base;

    if (a == NULL || b == NULL) {
        return 0;
    }
    if (strcmp(a, b) == 0) {
        return 1;
    }
    if (VS_PATH_STAT(a, &a_info) == 0 && VS_PATH_STAT(b, &b_info) == 0 &&
        a_info.st_dev == b_info.st_dev && a_info.st_ino != 0 &&
        a_info.st_ino == b_info.st_ino) {
        return 1;
    }
    if (!frame_split_path(a, a_directory, sizeof a_directory, &a_base) ||
        !frame_split_path(b, b_directory, sizeof b_directory, &b_base) ||
        strcmp(a_base, b_base) != 0) {
        return 0;
    }
    return frame_paths_same_directory(a_directory, b_directory);
}

static int frame_main(const char *path, int argc, char **argv)
{
    /* read_bounded_regular_image requests image_capacity + 1 bytes so it can
     * detect an oversize file; match the tracer's allocation so the read loop
     * can never write past the array on a growing or size-misreporting file. */
    uint8_t image[VS_DIRECT_LOAD_IMAGE_CAPACITY + 1U];
    size_t image_size = 0;
    uint8_t rgb555[FRAME_BYTES];
    uint8_t ppm_payload[FRAME_PIXEL_PAYLOAD_BYTES];
    uint8_t *wav_pcm = NULL;
    char sidecar_path[FRAME_SIDECAR_PATH_CAPACITY];
    char sidecar[FRAME_SIDECAR_CAPACITY];
    char detail_buffer[48];
    vs_instance *instance = NULL;
    vs_profile_info profile;
    vs_video_capability_info video;
    vs_advance_result last_result;
    vs_video_frame_info frame_info;
    vs_input_event events[FRAME_INPUT_MAX_EVENTS];
    uint32_t buttons[FRAME_INPUT_MAX_EVENTS];
    uint64_t ticks = FRAME_DEFAULT_TICKS;
    uint64_t consumed_ticks = 0;
    uint64_t observed_tick = 0;
    uint64_t input_start = 0;
    uint64_t input_step = 0;
    uint64_t wav_frames = 0;
    size_t button_count = 0;
    size_t event_count = 0;
    uint32_t profile_id = UINT32_C(7);
    const char *out_path = NULL;
    const char *wav_path = NULL;
    const char *buttons_text = NULL;
    const char *detail = NULL;
    int saw_profile = 0;
    int saw_ticks = 0;
    int saw_out = 0;
    int saw_wav = 0;
    int saw_input_start = 0;
    int saw_input_step = 0;
    int saw_buttons = 0;
    int have_frame = 0;
    /* Track only the artifacts this run actually wrote so a failure never
     * unlinks a pre-existing file the run never opened. */
    int wrote_out = 0;
    int wrote_sidecar = 0;
    int wrote_wav = 0;
    int sidecar_length;
    int index;
    vs_status status;

    memset(&last_result, 0, sizeof last_result);
    memset(&frame_info, 0, sizeof frame_info);
    last_result.stop_reason = VS_ADVANCE_STOP_BUDGET_EXHAUSTED;

    for (index = 0; index < argc; ++index) {
        if (strcmp(argv[index], "--profile") == 0) {
            uint64_t parsed;
            if (saw_profile != 0 || index + 1 >= argc ||
                !parse_unsigned(argv[index + 1], UINT32_MAX, &parsed) ||
                (parsed != 5U && parsed != 6U && parsed != 7U && parsed != 9U &&
                 parsed != 10U && parsed != 11U && parsed != 12U)) {
                frame_usage();
                return 2;
            }
            profile_id = (uint32_t)parsed;
            saw_profile = 1;
            ++index;
        } else if (strcmp(argv[index], "--ticks") == 0) {
            uint64_t parsed;
            if (saw_ticks != 0 || index + 1 >= argc ||
                !parse_unsigned(argv[index + 1], FRAME_WAV_MAX_TICKS, &parsed)) {
                frame_usage();
                return 2;
            }
            ticks = parsed;
            saw_ticks = 1;
            ++index;
        } else if (strcmp(argv[index], "--out") == 0) {
            if (saw_out != 0 || index + 1 >= argc || argv[index + 1][0] == '\0') {
                frame_usage();
                return 2;
            }
            out_path = argv[index + 1];
            saw_out = 1;
            ++index;
        } else if (strcmp(argv[index], "--wav") == 0) {
            if (saw_wav != 0 || index + 1 >= argc || argv[index + 1][0] == '\0') {
                frame_usage();
                return 2;
            }
            wav_path = argv[index + 1];
            saw_wav = 1;
            ++index;
        } else if (strcmp(argv[index], "--input-start") == 0) {
            uint64_t parsed;
            if (saw_input_start != 0 || index + 1 >= argc ||
                !parse_unsigned(argv[index + 1], FRAME_WAV_MAX_TICKS, &parsed)) {
                frame_usage();
                return 2;
            }
            input_start = parsed;
            saw_input_start = 1;
            ++index;
        } else if (strcmp(argv[index], "--input-step") == 0) {
            uint64_t parsed;
            if (saw_input_step != 0 || index + 1 >= argc ||
                !parse_unsigned(argv[index + 1], FRAME_WAV_MAX_TICKS, &parsed)) {
                frame_usage();
                return 2;
            }
            input_step = parsed;
            saw_input_step = 1;
            ++index;
        } else if (strcmp(argv[index], "--buttons") == 0) {
            if (saw_buttons != 0 || index + 1 >= argc || argv[index + 1][0] == '\0') {
                frame_usage();
                return 2;
            }
            buttons_text = argv[index + 1];
            saw_buttons = 1;
            ++index;
        } else {
            frame_usage();
            return 2;
        }
    }
    if (saw_out == 0 && saw_wav == 0) {
        frame_usage();
        return 2;
    }
    if (saw_wav != 0 && profile_id != 5U) {
        (void)fprintf(stderr, "virtuasaturn-headless: --wav requires --profile 5\n");
        frame_usage();
        return 2;
    }
    if (profile_id == 5U) {
        if (ticks > FRAME_WAV_MAX_TICKS) {
            frame_usage();
            return 2;
        }
    } else if (ticks > FRAME_MAX_TICKS) {
        frame_usage();
        return 2;
    }
    if ((saw_input_start != 0 || saw_input_step != 0 || saw_buttons != 0) &&
        profile_id != 5U) {
        (void)fprintf(stderr, "virtuasaturn-headless: input flags require --profile 5\n");
        frame_usage();
        return 2;
    }
    if (input_step != 0) {
        if (buttons_text == NULL ||
            !frame_parse_buttons(buttons_text, buttons, FRAME_INPUT_MAX_EVENTS, &button_count)) {
            frame_usage();
            return 2;
        }
        event_count = button_count;
        for (index = 0; index < (int)event_count; ++index) {
            events[index].timestamp = input_start + (uint64_t)index * input_step;
            events[index].buttons = buttons[index];
        }
    } else if (saw_input_start != 0 || saw_buttons != 0) {
        frame_usage();
        return 2;
    }
    if (saw_out != 0) {
        sidecar_length = snprintf(sidecar_path, sizeof sidecar_path, "%s.json", out_path);
        if (sidecar_length < 0 || (size_t)sidecar_length >= sizeof sidecar_path) {
            (void)fprintf(stderr, "virtuasaturn-headless: frame sidecar path is too long\n");
            (void)printf("{\"status\":\"fail\",\"detail\":\"path_too_long\"}\n");
            return 1;
        }
    }
    /* Refuse an output that names the input image: the read is about to
     * succeed, and a later cleanup must never be able to delete the input. */
    if ((saw_out != 0 && frame_paths_equal(out_path, path)) ||
        (saw_out != 0 && frame_paths_equal(sidecar_path, path)) ||
        (saw_wav != 0 && frame_paths_equal(wav_path, path))) {
        detail = "output_aliases_image";
        goto cleanup;
    }
    /* Refuse colliding outputs: the later write would silently overwrite the
     * earlier artifact while the JSON record claimed both. */
    if (saw_out != 0 && saw_wav != 0 &&
        (frame_paths_equal(out_path, wav_path) ||
         frame_paths_equal(sidecar_path, wav_path))) {
        detail = "output_collision";
        goto cleanup;
    }

    if (!read_bounded_regular_image(path, image, VS_DIRECT_LOAD_IMAGE_CAPACITY, &image_size)) {
        detail = "image";
        goto cleanup;
    }
    status = vs_profile_get((vs_profile_id)profile_id, &profile);
    if (status != VS_OK) {
        detail = "profile_query";
        (void)fail("frame profile query", status);
        goto cleanup;
    }
    status = vs_video_capability((vs_profile_id)profile_id, &video);
    if (status != VS_OK) {
        detail = "video_capability";
        (void)fail("frame video capability query", status);
        goto cleanup;
    }
    if (video.available == 0 || video.format != VS_VIDEO_FORMAT_RGB555_BE ||
        video.width != FRAME_WIDTH || video.height != FRAME_HEIGHT) {
        (void)fprintf(stderr, "virtuasaturn-headless: frame video capability is unavailable\n");
        detail = "video_unavailable";
        goto cleanup;
    }
    status = vs_instance_create((vs_profile_id)profile_id, &instance);
    if (status != VS_OK || instance == NULL) {
        detail = "create";
        (void)fail("create frame instance", status);
        goto cleanup;
    }
    status = vs_instance_load_direct(instance, image, image_size,
                                     VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                     VS_DIRECT_LOAD_DEFAULT_ADDRESS);
    if (status != VS_OK) {
        detail = "load";
        (void)fail("load frame image", status);
        goto cleanup;
    }

    if (profile_id == 5U) {
        /* The profile-5 path advances the whole bounded budget and drains the
         * audio FIFO after every advance; the first published frame is copied
         * only when a PPM was requested. */
        if (saw_wav != 0) {
            wav_pcm = (uint8_t *)malloc(FRAME_WAV_DATA_CAPACITY);
            if (wav_pcm == NULL) {
                detail = "wav_buffer";
                goto cleanup;
            }
        }
        if (event_count > 0) {
            status = vs_instance_schedule_input(instance, events, event_count);
            if (status != VS_OK) {
                (void)snprintf(detail_buffer, sizeof detail_buffer, "input_status_%d", (int)status);
                detail = detail_buffer;
                (void)fail("schedule frame input", status);
                goto cleanup;
            }
        }
        while (consumed_ticks < ticks) {
            const uint64_t remaining = ticks - consumed_ticks;
            const uint64_t request = remaining < VS_DIRECT_LOAD_TICKS_PER_CALL ?
                remaining : VS_DIRECT_LOAD_TICKS_PER_CALL;

            status = vs_instance_advance(instance, request, &last_result);
            if (status != VS_OK) {
                (void)snprintf(detail_buffer, sizeof detail_buffer, "advance_status_%d", (int)status);
                detail = detail_buffer;
                (void)fail("advance frame guest", status);
                goto cleanup;
            }
            consumed_ticks += last_result.consumed_ticks;
            if (last_result.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT) {
                (void)fprintf(stderr,
                              "virtuasaturn-headless: frame guest fault kind=%s pc=%08x tick=%" PRIu64 "\n",
                              fault_kind_name(last_result.fault_kind),
                              (unsigned)last_result.fault_pc,
                              last_result.total_ticks);
                detail = "guest_fault";
                goto cleanup;
            }
            if (last_result.consumed_ticks == 0) {
                detail = "no_progress";
                goto cleanup;
            }
            if (saw_out != 0 && have_frame == 0) {
                const vs_status copy_status =
                    vs_instance_copy_video_frame(instance, rgb555, sizeof rgb555, &frame_info);
                if (copy_status == VS_OK) {
                    observed_tick = last_result.total_ticks;
                    have_frame = 1;
                } else if (copy_status != VS_NOT_READY) {
                    (void)snprintf(detail_buffer, sizeof detail_buffer, "copy_status_%d", (int)copy_status);
                    detail = detail_buffer;
                    (void)fail("copy frame", copy_status);
                    goto cleanup;
                }
            }
            for (;;) {
                int16_t drain[FRAME_WAV_DRAIN_FRAMES * 2U];
                vs_audio_read_info audio_info;

                status = vs_instance_audio_read(instance, drain, FRAME_WAV_DRAIN_FRAMES, &audio_info);
                if (status != VS_OK) {
                    (void)snprintf(detail_buffer, sizeof detail_buffer, "audio_status_%d", (int)status);
                    detail = detail_buffer;
                    (void)fail("drain frame audio", status);
                    goto cleanup;
                }
                if (audio_info.frames == 0) {
                    break;
                }
                /* vs_instance_audio_read returns VS_LIMIT_EXCEEDED when the
                 * pending FIFO exceeds the requested capacity, so on VS_OK
                 * frames <= FRAME_WAV_DRAIN_FRAMES. That refusal above is the
                 * real bound; a post-read overrun check would be dead code. */
                if (saw_wav != 0) {
                    if (wav_frames + audio_info.frames > (uint64_t)FRAME_WAV_MAX_FRAMES) {
                        detail = "wav_limit";
                        goto cleanup;
                    }
                    memcpy(wav_pcm + (size_t)wav_frames * 4U, drain,
                           (size_t)audio_info.frames * 4U);
                }
                wav_frames += audio_info.frames;
                if (audio_info.frames < FRAME_WAV_DRAIN_FRAMES) {
                    break;
                }
            }
        }
        if (saw_wav != 0) {
            if (!write_frame_wav(wav_path, wav_pcm, (size_t)wav_frames * 4U)) {
                detail = "wav_write";
                goto cleanup;
            }
            wrote_wav = 1;
        }
        if (saw_out == 0) {
            if (instance != NULL) {
                status = vs_instance_destroy(&instance);
                if (status != VS_OK) {
                    detail = "destroy";
                    (void)fail("destroy frame instance", status);
                    goto cleanup;
                }
            }
            (void)printf("{\"status\":\"pass\",\"profile\":%u,\"ticks\":%" PRIu64
                         ",\"frames\":%" PRIu64 ",\"wav_bytes\":%" PRIu64
                         ",\"rate\":%u,\"channels\":%u,\"bits\":%u,\"presentation_only\":true}\n",
                         (unsigned)profile_id, consumed_ticks, wav_frames,
                         saw_wav != 0 ? wav_frames * UINT64_C(4) : UINT64_C(0),
                         (unsigned)FRAME_WAV_RATE, (unsigned)FRAME_WAV_CHANNELS,
                         (unsigned)FRAME_WAV_BITS);
            free(wav_pcm);
            return fflush(stdout) == 0 && ferror(stdout) == 0 ? 0 : 1;
        }
    } else {
        while (consumed_ticks < ticks && have_frame == 0) {
            const uint64_t remaining = ticks - consumed_ticks;
            const uint64_t request = remaining < VS_DIRECT_LOAD_TICKS_PER_CALL ?
                remaining : VS_DIRECT_LOAD_TICKS_PER_CALL;
            vs_status copy_status;

            status = vs_instance_advance(instance, request, &last_result);
            if (status != VS_OK) {
                (void)snprintf(detail_buffer, sizeof detail_buffer, "advance_status_%d", (int)status);
                detail = detail_buffer;
                (void)fail("advance frame guest", status);
                goto cleanup;
            }
            consumed_ticks += last_result.consumed_ticks;
            if (last_result.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT) {
                (void)fprintf(stderr,
                              "virtuasaturn-headless: frame guest fault kind=%s pc=%08x tick=%" PRIu64 "\n",
                              fault_kind_name(last_result.fault_kind),
                              (unsigned)last_result.fault_pc,
                              last_result.total_ticks);
                detail = "guest_fault";
                goto cleanup;
            }
            copy_status = vs_instance_copy_video_frame(instance, rgb555, sizeof rgb555, &frame_info);
            if (copy_status == VS_OK) {
                observed_tick = last_result.total_ticks;
                have_frame = 1;
                break;
            }
            if (copy_status != VS_NOT_READY) {
                (void)snprintf(detail_buffer, sizeof detail_buffer, "copy_status_%d", (int)copy_status);
                detail = detail_buffer;
                (void)fail("copy frame", copy_status);
                goto cleanup;
            }
            if (last_result.consumed_ticks == 0) {
                detail = "no_progress";
                goto cleanup;
            }
        }
    }
    if (have_frame == 0) {
        detail = "frame_unavailable";
        goto cleanup;
    }
    /* The converter below is fixed at 320x224x640; refuse rather than write a
     * PPM whose sidecar geometry disagrees with its 215,040-byte payload. */
    if (frame_info.width != FRAME_WIDTH || frame_info.height != FRAME_HEIGHT ||
        frame_info.row_stride_bytes != (uint32_t)FRAME_ROW_BYTES) {
        detail = "geometry";
        goto cleanup;
    }

    frame_rgb555_to_rgb24(rgb555, ppm_payload);
    if (!write_frame_ppm(out_path, ppm_payload)) {
        detail = "ppm_write";
        goto cleanup;
    }
    wrote_out = 1;
    sidecar_length = snprintf(sidecar, sizeof sidecar,
        "{\"schema_version\":1,\"profile\":%u,\"tick\":%" PRIu64 ",\"frame_id\":%" PRIu64
        ",\"width\":%u,\"height\":%u,\"stride\":%u,\"ppm_row_bytes\":%zu,\"format\":\"P6\","
        "\"pixel_payload_bytes\":%zu,\"total_bytes\":%zu,"
        "\"rgb555_to_8bit\":\"bit_replication\","
        "\"rgb555_to_8bit_rule\":\"r8=(r5<<3)|(r5>>2); g8=(g5<<3)|(g5>>2); b8=(b5<<3)|(b5>>2)\","
        "\"presentation_only\":true,\"release_claim\":false}\n",
        (unsigned)profile_id, observed_tick, frame_info.frame_id,
        (unsigned)frame_info.width, (unsigned)frame_info.height,
        (unsigned)frame_info.row_stride_bytes, FRAME_PPM_ROW_BYTES,
        FRAME_PIXEL_PAYLOAD_BYTES, FRAME_PPM_TOTAL_BYTES);
    if (sidecar_length < 0 || (size_t)sidecar_length >= sizeof sidecar) {
        (void)fprintf(stderr, "virtuasaturn-headless: frame sidecar exceeds its bound\n");
        detail = "sidecar_too_large";
        goto cleanup;
    }
    if (!write_frame_sidecar(sidecar_path, sidecar, (size_t)sidecar_length)) {
        detail = "sidecar_write";
        goto cleanup;
    }
    wrote_sidecar = 1;

    if (instance != NULL) {
        status = vs_instance_destroy(&instance);
        if (status != VS_OK) {
            detail = "destroy";
            (void)fail("destroy frame instance", status);
            goto cleanup;
        }
    }
    if (profile_id == 5U) {
        (void)printf("{\"status\":\"pass\",\"profile\":%u,\"ticks\":%" PRIu64
                     ",\"frames\":%" PRIu64 ",\"wav_bytes\":%" PRIu64
                     ",\"rate\":%u,\"channels\":%u,\"bits\":%u,\"presentation_only\":true,\"out\":",
                     (unsigned)profile_id, consumed_ticks, wav_frames,
                     saw_wav != 0 ? wav_frames * UINT64_C(4) : UINT64_C(0),
                     (unsigned)FRAME_WAV_RATE, (unsigned)FRAME_WAV_CHANNELS,
                     (unsigned)FRAME_WAV_BITS);
        print_json_string(out_path);
        (void)fputs(",\"sidecar\":", stdout);
        print_json_string(sidecar_path);
        (void)fputs("}\n", stdout);
    } else {
        (void)printf("{\"status\":\"pass\",\"profile\":%u,\"tick\":%" PRIu64 ",\"frame_id\":%" PRIu64
                     ",\"width\":%u,\"height\":%u,\"stride\":%u,\"ppm_row_bytes\":%zu,\"format\":\"P6\","
                     "\"pixel_payload_bytes\":%zu,\"total_bytes\":%zu,\"out\":",
                     (unsigned)profile_id, observed_tick, frame_info.frame_id,
                     (unsigned)frame_info.width, (unsigned)frame_info.height,
                     (unsigned)frame_info.row_stride_bytes, FRAME_PPM_ROW_BYTES,
                     FRAME_PIXEL_PAYLOAD_BYTES, FRAME_PPM_TOTAL_BYTES);
        print_json_string(out_path);
        (void)fputs(",\"sidecar\":", stdout);
        print_json_string(sidecar_path);
        (void)fputs("}\n", stdout);
    }
    free(wav_pcm);
    return fflush(stdout) == 0 && ferror(stdout) == 0 ? 0 : 1;

cleanup:
    if (instance != NULL) {
        (void)vs_instance_destroy(&instance);
    }
    free(wav_pcm);
    (void)printf("{\"status\":\"fail\",\"detail\":");
    print_json_string(detail != NULL ? detail : "internal");
    (void)fputs("}\n", stdout);
    /* Remove only the artifacts this run actually wrote. A failure before an
     * artifact is opened (bad image, create/load failure, zero ticks, guest
     * fault, no_progress) must leave a pre-existing file untouched. */
    if (wrote_out != 0) {
        (void)remove(out_path);
    }
    if (wrote_sidecar != 0) {
        (void)remove(sidecar_path);
    }
    if (wrote_wav != 0) {
        (void)remove(wav_path);
    }
    return 1;
}

int main(int argc, char **argv)
{
    if (argc == 1) {
        return lifecycle_main();
    }
    if (argc >= 3 && strcmp(argv[1], "--interaction") == 0) {
        return interaction_main(argv[2], argc - 3, argv + 3);
    }
    if (argc >= 3 && strcmp(argv[1], "--tracer") == 0) {
        return tracer_main(argv[2], argc - 3, argv + 3);
    }
    if (argc >= 3 && strcmp(argv[1], "--frame") == 0) {
        return frame_main(argv[2], argc - 3, argv + 3);
    }
    if (argc < 3 || strcmp(argv[1], "--diagnostic") != 0) {
        (void)fprintf(stderr, "usage: virtuasaturn-headless [--diagnostic IMAGE [--budget 0..128] [--expect-override ADDRESS VALUE] | --interaction IMAGE | --tracer IMAGE [--budget 0..4096] [--chunk 1..4096] [--expect-override ADDRESS VALUE] | --frame IMAGE [--profile 5|6|7|9|10|11|12] [--ticks 0..2097152 for profiles 6/7/9/10/11/12; 0..8388608 for profile 5] (--out PPM and/or --wav WAV; --wav requires profile 5) [--input-start N] [--input-step N] [--buttons a,b,c]]\n");
        return 2;
    }
    return diagnostic_main(argv[2], argc - 3, argv + 3);
}
