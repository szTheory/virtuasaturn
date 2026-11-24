/* Public-API image player for profile 5 (direct-load SCSP audio).
 * Links only the public library; every observation goes through core.h.
 *
 * usage: audio_slot_player --image PATH --frames N --schedule regular|irregular|tiny
 *
 * Loads PATH (a regular file of at most 65536 bytes) at 0x06004000 with entry
 * 0x06004000, advances until exactly N*512 ticks or the first stop other than
 * budget exhaustion, and drains often enough that the 256-frame FIFO preflight
 * never refuses:
 *   regular    4096-tick advances, drain after each;
 *   irregular  the repeating chunks 3,1,17,2,31, drain whenever the tick count
 *              crosses a multiple of 4096;
 *   tiny       1-tick advances, drain whenever it crosses a multiple of 8192.
 * The last chunk is truncated to the total. Prints one "frame I L R" line per
 * drained frame in id order, then "end ticks=T frames=N stop=S fault=K pc=P
 * address=A" (pc and address are 0x%08x when valid, else none). Exit 0 after
 * printing; exit 2 with one stderr line on bad arguments, an unreadable image,
 * any API status other than VS_OK or a first_frame_id gap. N is 1..2000, so
 * stdout stays under 51,000 bytes (a frame line is at most 25 bytes). */
#include "virtuasaturn/core.h"
#include <fcntl.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define BASE UINT32_C(0x06004000)
#define TICKS_PER_FRAME UINT64_C(512)
#define MAX_FRAMES UINT64_C(2000)
#define DRAIN_CAPACITY 256U

enum { SCHEDULE_REGULAR, SCHEDULE_IRREGULAR, SCHEDULE_TINY };

static uint8_t image[VS_DIRECT_LOAD_IMAGE_CAPACITY];
static int16_t samples[2 * MAX_FRAMES];
static int16_t drained[2 * DRAIN_CAPACITY];

static const char *const stop_names[] = {"budget_exhausted", "no_image", "waiting_for_interrupt", "guest_fault"};
static const char *const fault_names[] = {
    "none", "fetch_alignment", "fetch_range", "data_alignment", "data_range", "unknown_opcode",
    "illegal_delay_slot", "unsupported_instruction", "graphics_command", "graphics_configuration",
    "graphics_range", "graphics_transition", "graphics_limit", "audio_access_width", "audio_unadmitted",
    "audio_uninitialized", "audio_unsupported"};

static int fail(const char *code)
{
    fprintf(stderr, "audio_slot_player: %s\n", code);
    return 2;
}

static uint64_t chunk_for(int schedule, uint64_t call)
{
    static const uint64_t irregular[] = {3, 1, 17, 2, 31};
    if (schedule == SCHEDULE_REGULAR) return 4096;
    if (schedule == SCHEDULE_TINY) return 1;
    return irregular[call % 5];
}

/* Decimal 1..2000 without sign, leading zero or trailing text. */
static int parse_frames(const char *text, uint64_t *out)
{
    uint64_t value = 0;
    size_t length = strlen(text);
    if (length == 0 || length > 4 || text[0] < '1' || text[0] > '9') return 0;
    for (size_t i = 0; i < length; ++i) {
        if (text[i] < '0' || text[i] > '9') return 0;
        value = value * 10 + (uint64_t)(text[i] - '0');
    }
    if (value < 1 || value > MAX_FRAMES) return 0;
    *out = value;
    return 1;
}

/* Bounded read of one regular file; refuses empty, odd-sized, oversized or changing input. */
static int read_image(const char *path, size_t *out_size)
{
    struct stat info;
    int ok = 0;
    const int fd = open(path, O_RDONLY | O_NONBLOCK);
    if (fd < 0) return 0;
    if (fstat(fd, &info) == 0 && S_ISREG(info.st_mode) && info.st_size > 0 &&
        (uint64_t)info.st_size <= sizeof image && (info.st_size & 1) == 0) {
        const size_t size = (size_t)info.st_size;
        size_t done = 0;
        while (done < size) {
            const ssize_t got = read(fd, image + done, size - done);
            if (got <= 0) break;
            done += (size_t)got;
        }
        uint8_t extra;
        if (done == size && read(fd, &extra, 1) == 0) {
            *out_size = size;
            ok = 1;
        }
    }
    close(fd);
    return ok;
}

/* Appends every pending frame; NULL on success, else the failure code. */
static const char *drain(vs_instance *m, uint64_t *count)
{
    vs_audio_read_info info;
    if (vs_instance_audio_read(m, drained, DRAIN_CAPACITY, &info) != VS_OK) return "audio_read_status";
    if (info.first_frame_id != *count) return "frame_id_gap";
    if (info.frames > DRAIN_CAPACITY || info.frames > MAX_FRAMES - *count) return "frame_capacity";
    memcpy(samples + 2 * *count, drained, (size_t)info.frames * 2 * sizeof drained[0]);
    *count += info.frames;
    return NULL;
}

static void print_valid(const char *name, uint32_t valid, uint32_t value)
{
    if (valid) printf(" %s=0x%08" PRIx32, name, value);
    else printf(" %s=none", name);
}

int main(int argc, char **argv)
{
    const char *path = NULL, *frames_text = NULL, *schedule_text = NULL;
    for (int i = 1; i < argc; i += 2) {
        const char **slot = NULL;
        if (strcmp(argv[i], "--image") == 0) slot = &path;
        else if (strcmp(argv[i], "--frames") == 0) slot = &frames_text;
        else if (strcmp(argv[i], "--schedule") == 0) slot = &schedule_text;
        if (slot == NULL || *slot != NULL || i + 1 >= argc) return fail("invalid_arguments");
        *slot = argv[i + 1];
    }
    uint64_t frame_target = 0;
    if (path == NULL || frames_text == NULL || schedule_text == NULL || !parse_frames(frames_text, &frame_target))
        return fail("invalid_arguments");
    int schedule;
    uint64_t interval;
    if (strcmp(schedule_text, "regular") == 0) { schedule = SCHEDULE_REGULAR; interval = 4096; }
    else if (strcmp(schedule_text, "irregular") == 0) { schedule = SCHEDULE_IRREGULAR; interval = 4096; }
    else if (strcmp(schedule_text, "tiny") == 0) { schedule = SCHEDULE_TINY; interval = 8192; }
    else return fail("invalid_arguments");
    size_t size = 0;
    if (!read_image(path, &size)) return fail("image_unreadable");

    vs_instance *m = NULL;
    if (vs_instance_create(VS_PROFILE_DIRECT_LOAD_AUDIO, &m) != VS_OK) return fail("create_status");
    if (vs_instance_load_direct(m, image, size, BASE, BASE) != VS_OK) {
        (void)vs_instance_destroy(&m);
        return fail("load_status");
    }
    const uint64_t tick_target = frame_target * TICKS_PER_FRAME;
    uint64_t ticks = 0, calls = 0, count = 0;
    vs_advance_result result;
    memset(&result, 0, sizeof result);
    const char *error = NULL;
    while (error == NULL && ticks < tick_target) {
        uint64_t chunk = chunk_for(schedule, calls++);
        const uint64_t previous = ticks;
        if (chunk > tick_target - ticks) chunk = tick_target - ticks;
        if (vs_instance_advance(m, chunk, &result) != VS_OK) { error = "advance_status"; break; }
        if (result.consumed_ticks > chunk) { error = "advance_overrun"; break; }
        ticks += result.consumed_ticks;
        if (ticks / interval != previous / interval) error = drain(m, &count);
        if (result.stop_reason != VS_ADVANCE_STOP_BUDGET_EXHAUSTED) break;
        if (result.consumed_ticks != chunk) error = "advance_short";
    }
    if (error == NULL) error = drain(m, &count);
    if (error == NULL && result.total_ticks != ticks) error = "tick_accounting";
    if (error == NULL && ((unsigned)result.stop_reason >= sizeof stop_names / sizeof stop_names[0] ||
                          (unsigned)result.fault_kind >= sizeof fault_names / sizeof fault_names[0]))
        error = "unknown_stop";
    if (vs_instance_destroy(&m) != VS_OK && error == NULL) error = "destroy_status";
    if (error != NULL) return fail(error);

    for (uint64_t i = 0; i < count; ++i)
        printf("frame %" PRIu64 " %d %d\n", i, (int)samples[2 * i], (int)samples[2 * i + 1]);
    printf("end ticks=%" PRIu64 " frames=%" PRIu64 " stop=%s fault=%s", ticks, count,
           stop_names[result.stop_reason], fault_names[result.fault_kind]);
    print_valid("pc", result.fault_pc_valid, result.fault_pc);
    print_valid("address", result.fault_address_valid, result.fault_address);
    printf("\n");
    if (fflush(stdout) != 0 || ferror(stdout)) return fail("stdout_write");
    return 0;
}
