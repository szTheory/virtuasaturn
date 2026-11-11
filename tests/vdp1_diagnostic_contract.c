/* Public consumer: independent literals; no private state or renderer imports. */
#include "virtuasaturn/core.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BASE UINT32_C(0x06004000)
#define RESULT UINT32_C(0x06020200)
#define FRAME_BYTES (320U * 224U * 2U)
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "diagnostic:%d: %s\n", __LINE__, #c); return 0; } } while (0)

static int wrong_marker;
static int marker_mismatch;
static uint8_t fixture[VS_DIRECT_LOAD_IMAGE_CAPACITY];
static size_t fixture_size;

static int no_frame(vs_instance *machine)
{
    uint8_t pixels[FRAME_BYTES];
    vs_video_frame_info info, before;
    memset(pixels, 0xa5, sizeof pixels);
    memset(&info, 0x5a, sizeof info);
    memcpy(&before, &info, sizeof info);
    CHECK(vs_instance_copy_video_frame(machine, pixels, sizeof pixels, &info) == VS_NOT_READY);
    CHECK(memcmp(&info, &before, sizeof info) == 0);
    for (size_t i = 0; i < sizeof pixels; ++i) CHECK(pixels[i] == 0xa5);
    return 1;
}

static int partition(const uint64_t *chunks, size_t count)
{
    /* Independent bytes: markers, OREG0..3, SR/SF, VRAM, TVMD, zero padding. */
    uint8_t expected[] = {0x56,0x53,0x44,0x31,0x42,0x41,0x53,0x45,
                         0xf1,0x02,0xff,0xff,0xcc,0x00,0x00,0x1f,0,0,0,0};
    uint8_t actual[sizeof expected], copied[VS_DIRECT_LOAD_IMAGE_CAPACITY];
    vs_instance *machine = NULL;
    vs_advance_result result;
    vs_graphics_work_info work;
    uint64_t calls = 0, attempted = 0, ticks = 0;
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_GRAPHICS, &machine) == VS_OK);
    memcpy(copied, fixture, fixture_size);
    CHECK(vs_instance_load_direct(machine, copied, fixture_size, BASE, BASE) == VS_OK);
    memset(copied, 0xff, fixture_size); /* Prove caller mutation cannot change loaded code. */
    CHECK(vs_instance_read_memory(machine, BASE, copied, fixture_size) == VS_OK);
    CHECK(memcmp(copied, fixture, fixture_size) == 0);
    CHECK(vs_instance_advance(machine, 0, &result) == VS_OK && !result.consumed_ticks &&
          !result.consumed_instructions && !result.total_instructions && !result.total_ticks);
    do {
        const uint64_t request = chunks[calls % count];
        CHECK(vs_instance_advance(machine, request, &result) == VS_OK);
        CHECK(result.consumed_ticks <= request && result.consumed_instructions <= request);
        attempted += result.consumed_instructions;
        ticks += result.consumed_ticks;
        CHECK(vs_instance_graphics_work_get(machine, &work) == VS_OK);
        CHECK(work.last_cpu_attempts == result.consumed_instructions &&
              work.total_cpu_attempts == attempted && !work.last_device_units && !work.total_device_units);
        CHECK(result.fault_kind == VS_GUEST_FAULT_NONE && result.total_ticks == ticks &&
              result.total_instructions == attempted);
        CHECK(++calls <= 4096 && attempted <= 4096);
    } while (result.stop_reason != VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT);
    /* Source-reviewed: 5*3 clear + 2*3 markers + 5*3 SMPC issue + 6*4 report
     * copies + 2*(3 write + 4 read/copy) VDP2 + SLEEP = 75. */
    CHECK(attempted == 75 && ticks == 75);
    CHECK(vs_instance_read_memory(machine, RESULT, actual, sizeof actual) == VS_OK);
    if (wrong_marker) expected[3] ^= 1U;
    if (memcmp(actual, expected, 4) != 0) {
        marker_mismatch = 1;
        fputs("literal_marker_mismatch\n", stderr);
        vs_instance_destroy(&machine);
        return 0;
    }
    CHECK(memcmp(actual, expected, sizeof actual) == 0);
    CHECK(no_frame(machine));
    CHECK(vs_instance_advance(machine, 4096, &result) == VS_OK &&
          result.stop_reason == VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT &&
          !result.consumed_instructions && !result.consumed_ticks && result.total_instructions == 75);
    CHECK(vs_instance_graphics_work_get(machine, &work) == VS_OK &&
          !work.last_cpu_attempts && work.total_cpu_attempts == 75 && !work.total_device_units);
    CHECK(vs_instance_destroy(&machine) == VS_OK);
    return 1;
}

static int baseline(void)
{
    vs_profile_info profile;
    vs_graphics_profile_info graphics;
    CHECK(vs_profile_get(VS_PROFILE_DIRECT_LOAD_GRAPHICS, &profile) == VS_OK &&
          strcmp(profile.name, "direct-load-vdp1-graphics") == 0);
    CHECK(vs_graphics_profile_get(VS_PROFILE_DIRECT_LOAD_GRAPHICS, &graphics) == VS_OK &&
          graphics.stage == VS_GRAPHICS_STAGE_BASELINE && !graphics.drawing_implemented &&
          !graphics.composition_implemented && graphics.ticks_per_call == 4096);
    const uint64_t one[] = {1}, eight[] = {8}, max[] = {4096}, irregular[] = {3,1,17,2,31};
    return partition(one, 1) && partition(eight, 1) && partition(max, 1) && partition(irregular, 5);
}

static int boundaries(void)
{
    vs_instance *machine = NULL;
    vs_advance_result result, result_before;
    vs_graphics_work_info work, work_before;
    uint8_t image[VS_DIRECT_LOAD_IMAGE_CAPACITY + 2], before[20], after[20];
    memset(image, 0, sizeof image);
    /* Independent maximum-sized looping guest: BRA self; NOP. */
    image[0] = 0xaf; image[1] = 0xfe; image[2] = 0; image[3] = 9;
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_GRAPHICS, &machine) == VS_OK);
    CHECK(vs_instance_advance(machine, 4096, &result) == VS_OK &&
          result.stop_reason == VS_ADVANCE_STOP_NO_IMAGE && !result.total_instructions);
    CHECK(vs_instance_load_direct(machine, image, 65536, BASE, BASE) == VS_OK);
    CHECK(vs_instance_advance(machine, 4096, &result) == VS_OK &&
          result.consumed_ticks == 4096 && result.consumed_instructions == 4096 &&
          result.total_ticks == 4096 && result.total_instructions == 4096);
    CHECK(vs_instance_graphics_work_get(machine, &work_before) == VS_OK);
    CHECK(vs_instance_read_memory(machine, BASE, before, sizeof before) == VS_OK);
    memset(&result, 0xa5, sizeof result); memcpy(&result_before, &result, sizeof result);
    CHECK(vs_instance_advance(machine, 4097, &result) == VS_LIMIT_EXCEEDED &&
          memcmp(&result, &result_before, sizeof result) == 0);
    CHECK(vs_instance_advance(machine, UINT64_MAX, &result) == VS_LIMIT_EXCEEDED &&
          memcmp(&result, &result_before, sizeof result) == 0);
    CHECK(vs_instance_load_direct(machine, image, 0, BASE, BASE) == VS_INVALID_ARGUMENT);
    CHECK(vs_instance_load_direct(machine, NULL, 2, BASE, BASE) == VS_INVALID_ARGUMENT);
    CHECK(vs_instance_load_direct(machine, image, 1, BASE, BASE) == VS_INVALID_ARGUMENT);
    CHECK(vs_instance_load_direct(machine, image, 3, BASE, BASE) == VS_INVALID_ARGUMENT);
    CHECK(vs_instance_load_direct(machine, image, 65538, BASE, BASE) == VS_LIMIT_EXCEEDED);
    CHECK(vs_instance_load_direct(machine, image, 4, BASE+1, BASE) == VS_INVALID_ARGUMENT);
    CHECK(vs_instance_load_direct(machine, image, 4, BASE, BASE+1) == VS_INVALID_ARGUMENT);
    CHECK(vs_instance_load_direct(machine, image, 4, BASE, BASE+4) == VS_INVALID_ARGUMENT);
    CHECK(vs_instance_load_direct(machine, image, 4, 0x060efffe, 0x060efffe) == VS_INVALID_ARGUMENT);
    CHECK(vs_instance_load_direct(machine, image, 4, 0x060ffffe, 0x060ffffe) == VS_INVALID_ARGUMENT);
    CHECK(vs_instance_load_direct(machine, image, 4, 0x26004000, 0x26004000) == VS_INVALID_ARGUMENT);
    CHECK(vs_instance_graphics_work_get(machine, &work) == VS_OK &&
          memcmp(&work, &work_before, sizeof work) == 0);
    CHECK(vs_instance_read_memory(machine, BASE, after, sizeof after) == VS_OK &&
          memcmp(before, after, sizeof before) == 0);
    memset(after, 0xa5, sizeof after);
    CHECK(vs_instance_read_memory(machine, 0x060ffffe, after, 4) == VS_INVALID_ARGUMENT);
    for (size_t i=0; i<sizeof after; ++i) CHECK(after[i] == 0xa5);
    CHECK(vs_instance_advance(machine, 0, &result) == VS_OK && !result.consumed_ticks &&
          !result.consumed_instructions && result.total_instructions == 4096);
    CHECK(no_frame(machine));
    /* Smallest even image and last valid entry within the maximum image. */
    const uint8_t sleep[] = {0,0x1b};
    CHECK(vs_instance_load_direct(machine, sleep, 2, BASE, BASE) == VS_OK);
    CHECK(vs_instance_advance(machine, 4096, &result) == VS_OK && result.total_instructions == 1 &&
          result.stop_reason == VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT);
    image[65534]=0; image[65535]=0x1b;
    CHECK(vs_instance_load_direct(machine, image, 65536, BASE, BASE+65534) == VS_OK);
    CHECK(vs_instance_advance(machine, 1, &result) == VS_OK && result.total_instructions == 1);
    CHECK(vs_instance_load_direct(machine, image, 65536, BASE, BASE+65536) == VS_INVALID_ARGUMENT);
    CHECK(vs_instance_load_direct(machine, fixture, fixture_size, BASE, BASE) == VS_OK);
    CHECK(vs_instance_graphics_work_get(machine, &work) == VS_OK &&
          !work.total_cpu_attempts && !work.total_device_units);
    CHECK(vs_instance_advance(machine, 8, &result) == VS_OK && result.total_instructions == 8);
    CHECK(vs_instance_reset(machine) == VS_OK);
    CHECK(vs_instance_graphics_work_get(machine, &work) == VS_OK &&
          !work.last_cpu_attempts && !work.total_cpu_attempts && !work.total_device_units);
    CHECK(vs_instance_advance(machine, 1, &result) == VS_OK &&
          result.stop_reason == VS_ADVANCE_STOP_NO_IMAGE && !result.total_instructions);
    CHECK(no_frame(machine));
    CHECK(vs_instance_destroy(&machine) == VS_OK);
    return 1;
}

int main(int argc, char **argv)
{
    const char *path = NULL;
    for (int i=1; i<argc; ++i) {
        if (strcmp(argv[i], "--fixture") == 0 && i+1<argc) path = argv[++i];
        else if (strcmp(argv[i], "--wrong-marker") == 0) wrong_marker = 1;
        else { fputs("invalid_arguments\n", stderr); return 2; }
    }
    if (!path) { fputs("fixture_required\n", stderr); return 2; }
    FILE *stream = fopen(path, "rb");
    if (!stream) { fputs("fixture_open_failed\n", stderr); return 2; }
    fixture_size = fread(fixture, 1, sizeof fixture, stream);
    const int extra = fgetc(stream), error = ferror(stream);
    fclose(stream);
    if (error || extra != EOF || !fixture_size || (fixture_size & 1U)) {
        fputs("fixture_read_failed\n", stderr); return 2;
    }
    puts("TAP version 13\n1..2");
    const int first = baseline();
    printf("%s 1 - diagnostic baseline independent marker\n", first ? "ok" : "not ok");
    if (marker_mismatch) return 42;
    const int second = boundaries();
    printf("%s 2 - copied admission and bounded refusal preservation\n", second ? "ok" : "not ok");
    if (!(first && second)) return 1;
    puts("VDP1 diagnostic baseline passed\ndrawing_assertions=pending_phase_12\ncomposition_assertions=pending_phase_13");
    return 0;
}
