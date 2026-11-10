#include "virtuasaturn/core.h"

#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

static int print_record(size_t image_size,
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
        if (!print_record(image_size,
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

int main(int argc, char **argv)
{
    if (argc == 1) {
        return lifecycle_main();
    }
    if (argc < 3 || strcmp(argv[1], "--diagnostic") != 0) {
        (void)fprintf(stderr, "usage: virtuasaturn-headless [--diagnostic IMAGE [--budget 0..128] [--expect-override ADDRESS VALUE]]\n");
        return 2;
    }
    return diagnostic_main(argv[2], argc - 3, argv + 3);
}
