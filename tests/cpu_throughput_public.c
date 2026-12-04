/* Idle-run output digests and advance-loop time through the public API only.
 *
 * Usage: cpu_throughput_public --profile N --image PATH --ticks T --outdir DIR
 *
 * Loads the image with vs_instance_load_direct at 0x06004000, advances in chunks no larger than
 * the per-call cap until T ticks, a guest fault or WAITING_FOR_INTERRUPT. Profile 5 drains PCM after
 * each chunk so the FIFO never overflows. Writes video.bin (final frame), pcm.bin (drained PCM,
 * profile 5) and wram.bin (the work-RAM-H result region) into DIR and prints one JSON line.
 * No input is scheduled: these are idle runs, a deliberate limit. */
#include "virtuasaturn/core.h"

#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#define CT_WRAM_BASE UINT32_C(0x06020000)
#define CT_WRAM_BYTES ((size_t)0x1000)
#define CT_DRAIN_FRAMES ((size_t)256)
#define CT_MAX_TICKS UINT64_C(4000000000)

static FILE *ct_open_output(const char *path)
{
    int descriptor = open(path, O_WRONLY | O_CREAT | O_TRUNC | O_NOFOLLOW, 0600);
    FILE *stream;
    if (descriptor < 0) return NULL;
    stream = fdopen(descriptor, "wb");
    if (stream == NULL) (void)close(descriptor);
    return stream;
}

static int ct_usage(void)
{
    (void)fputs("usage: cpu_throughput_public --profile N --image PATH --ticks T --outdir DIR\n",
                stderr);
    return 2;
}

static uint64_t ct_now_ns(void)
{
    struct timespec now;

    (void)clock_gettime(CLOCK_MONOTONIC, &now);
    return (uint64_t)now.tv_sec * UINT64_C(1000000000) + (uint64_t)now.tv_nsec;
}

static int ct_number(const char *text, uint64_t maximum, uint64_t *out)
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

static int ct_write_file(const char *dir, const char *name, const void *bytes, size_t size)
{
    char path[4096];
    FILE *file;
    int written;

    written = snprintf(path, sizeof(path), "%s/%s", dir, name);
    if (written < 0 || (size_t)written >= sizeof(path)) return 0;
    file = ct_open_output(path);
    if (file == NULL) return 0;
    if (size != 0U && fwrite(bytes, 1U, size, file) != size) {
        (void)fclose(file);
        return 0;
    }
    return fclose(file) == 0;
}

static const char *ct_stop_name(vs_advance_stop_reason reason)
{
    switch (reason) {
    case VS_ADVANCE_STOP_BUDGET_EXHAUSTED: return "budget_exhausted";
    case VS_ADVANCE_STOP_NO_IMAGE: return "no_image";
    case VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT: return "waiting_for_interrupt";
    case VS_ADVANCE_STOP_GUEST_FAULT: return "guest_fault";
    }
    return "unknown";
}

int main(int argc, char **argv)
{
    uint64_t profile_number, ticks_target, advance_ns = 0U, total_ticks = 0U, total_instr = 0U;
    uint8_t image[VS_DIRECT_LOAD_IMAGE_CAPACITY];
    static uint8_t frame[143360];
    static int16_t pcm[256U * 2U];
    uint8_t wram[CT_WRAM_BYTES];
    vs_instance *instance = NULL;
    vs_advance_stop_reason stop = VS_ADVANCE_STOP_BUDGET_EXHAUSTED;
    vs_guest_fault_kind fault = VS_GUEST_FAULT_NONE;
    vs_video_frame_info frame_info;
    char pcm_path[4096];
    FILE *pcm_file = NULL;
    FILE *image_file;
    size_t image_size;
    uint64_t pcm_frames = 0U;
    int profile;
    int frame_available = 0;
    struct stat output_info;

    if (argc != 9 || strcmp(argv[1], "--profile") != 0 || strcmp(argv[3], "--image") != 0 ||
        strcmp(argv[5], "--ticks") != 0 || strcmp(argv[7], "--outdir") != 0) {
        return ct_usage();
    }
    if (!ct_number(argv[2], 5U, &profile_number) || profile_number < 3U ||
        !ct_number(argv[6], CT_MAX_TICKS, &ticks_target) || argv[4][0] == '\0' ||
        argv[8][0] == '\0') {
        return ct_usage();
    }
    profile = (int)profile_number;
    if (lstat(argv[8], &output_info) != 0 || !S_ISDIR(output_info.st_mode)) return 2;
    image_file = fopen(argv[4], "rb");
    if (image_file == NULL) return 2;
    image_size = fread(image, 1U, sizeof(image), image_file);
    (void)fclose(image_file);
    if (image_size == 0U || (image_size & 1U) != 0U) return 2;
    if (vs_instance_create((vs_profile_id)profile, &instance) != VS_OK ||
        vs_instance_load_direct(instance, image, image_size, VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                VS_DIRECT_LOAD_DEFAULT_ADDRESS) != VS_OK) {
        return 1;
    }
    if (profile == 5) {
        if (snprintf(pcm_path, sizeof(pcm_path), "%s/pcm.bin", argv[8]) >= (int)sizeof(pcm_path)) {
            return 2;
        }
        pcm_file = ct_open_output(pcm_path);
        if (pcm_file == NULL) return 2;
    }
    while (total_ticks < ticks_target) {
        uint64_t chunk = ticks_target - total_ticks;
        vs_advance_result result;
        uint64_t before;
        vs_status status;

        if (chunk > VS_DIRECT_LOAD_TICKS_PER_CALL) chunk = VS_DIRECT_LOAD_TICKS_PER_CALL;
        before = ct_now_ns();
        status = vs_instance_advance(instance, chunk, &result);
        advance_ns += ct_now_ns() - before;
        if (status != VS_OK) {
            (void)fprintf(stderr, "cpu_throughput_public: advance status %d\n", (int)status);
            return 1;
        }
        total_ticks = result.total_ticks;
        total_instr = result.total_instructions;
        stop = result.stop_reason;
        fault = result.fault_kind;
        if (profile == 5) {
            vs_audio_read_info info;

            if (vs_instance_audio_read(instance, pcm, CT_DRAIN_FRAMES, &info) != VS_OK) return 1;
            if (info.frames != 0U &&
                fwrite(pcm, VS_AUDIO_BYTES_PER_FRAME, (size_t)info.frames, pcm_file) !=
                    (size_t)info.frames) {
                return 1;
            }
            pcm_frames += info.frames;
        }
        if (stop != VS_ADVANCE_STOP_BUDGET_EXHAUSTED) break;
    }
    if (pcm_file != NULL && fclose(pcm_file) != 0) return 1;
    if (profile != 5 && !ct_write_file(argv[8], "pcm.bin", frame, 0U)) return 1;
    (void)memset(frame, 0, sizeof(frame));
    frame_available = vs_instance_copy_video_frame(instance, frame, sizeof(frame), &frame_info) == VS_OK;
    if (vs_instance_read_memory(instance, CT_WRAM_BASE, wram, sizeof(wram)) != VS_OK) return 1;
    if (!ct_write_file(argv[8], "video.bin", frame, frame_available ? sizeof(frame) : 0U) ||
        !ct_write_file(argv[8], "wram.bin", wram, sizeof(wram))) {
        return 1;
    }
    (void)printf("{\"profile\": %d, \"image_bytes\": %zu, \"ticks_requested\": %" PRIu64
                 ", \"stop_reason\": \"%s\", \"fault_kind\": %d, \"total_ticks\": %" PRIu64
                 ", \"total_instructions\": %" PRIu64 ", \"advance_ns\": %" PRIu64
                 ", \"frame_available\": %d, \"pcm_frames\": %" PRIu64 "}\n",
                 profile, image_size, ticks_target, ct_stop_name(stop), (int)fault, total_ticks,
                 total_instr, advance_ns, frame_available, pcm_frames);
    (void)vs_instance_destroy(&instance);
    return 0;
}
