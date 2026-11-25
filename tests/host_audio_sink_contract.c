/* Headless contract for the host audio sink (src/host/macos/audio_sink.h, Phase 18 D-01/D-03).
 *
 * C17, public core API plus the host header; no AppKit, AVFAudio or installed
 * consumer. It drives real profile-5 instances loaded with the audible fork
 * image (--fixture, the audio_game_fixture output) and checks the sink's
 * counters and identities after every operation. One TAP line per case, then
 * "host_audio_sink_contract: PASS"; a failure prints the case, the failing
 * expression and its operands, and the program exits 1.
 */
#define _POSIX_C_SOURCE 200809L
#if defined(__APPLE__)
#define _DARWIN_C_SOURCE
#endif
#include "audio_sink.h"
#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define CALLBACK_TICKS UINT64_C(65536)
#define ADVANCE_TICKS UINT64_C(4096)
#define SCRATCH_FRAMES 256u

static const char *current = "setup";
static uint8_t *image;
static size_t image_size;
static size_t scratch_frames; /* read_frames_per_call from vs_audio_profile_get */

#define FAIL_U64(expr, a, b)                                                                          \
    do {                                                                                              \
        printf("# %s: line %d: %s: %" PRIu64 " vs %" PRIu64 "\n", current, __LINE__, expr, (uint64_t)(a), \
               (uint64_t)(b));                                                                        \
        return 0;                                                                                     \
    } while (0)
#define CHECK_EQ(a, b)                                       \
    do {                                                     \
        uint64_t ca_ = (uint64_t)(a), cb_ = (uint64_t)(b);   \
        if (ca_ != cb_) FAIL_U64(#a " == " #b, ca_, cb_);    \
    } while (0)
#define CHECK(c)                                                              \
    do {                                                                      \
        if (!(c)) {                                                           \
            printf("# %s: line %d: %s\n", current, __LINE__, #c);             \
            return 0;                                                         \
        }                                                                     \
    } while (0)

/* Identities and monotonicity after every sink operation. */
static int check_sink(vs_host_audio_sink *sink, vs_host_audio_counters *prev)
{
    vs_host_audio_counters now;
    vs_host_audio_get_counters(sink, &now);
    CHECK_EQ(now.produced, now.enqueued + now.overrun_frames);
    CHECK_EQ(now.enqueued, now.pulled + now.pending);
    CHECK_EQ(now.source_frames, now.pulled + now.underrun_frames);
    CHECK(now.pending <= sink->cap_frames);
    CHECK(now.captured_frames <= now.pulled);
    CHECK(now.underrun_events <= now.underrun_frames);
    if (prev != NULL) {
        CHECK(now.produced >= prev->produced && now.enqueued >= prev->enqueued);
        CHECK(now.overrun_frames >= prev->overrun_frames && now.core_not_ready >= prev->core_not_ready);
        CHECK(now.core_next_frame_id >= prev->core_next_frame_id && now.pulled >= prev->pulled);
        CHECK(now.underrun_frames >= prev->underrun_frames && now.underrun_events >= prev->underrun_events);
        CHECK(now.source_frames >= prev->source_frames && now.captured_frames >= prev->captured_frames);
        *prev = now;
    }
    return 1;
}

/* A fresh profile-5 instance with the fixture loaded at the default address. */
static vs_instance *new_instance(void)
{
    vs_instance *m = NULL;
    if (vs_instance_create(VS_PROFILE_DIRECT_LOAD_AUDIO, &m) != VS_OK) return NULL;
    if (vs_instance_load_direct(m, image, image_size, VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                VS_DIRECT_LOAD_DEFAULT_ADDRESS) != VS_OK) {
        vs_instance_destroy(&m);
        return NULL;
    }
    return m;
}

/* One host advance with the operands checked: OK, full budget consumed, no fault. */
static int host_advance(vs_instance *m, vs_host_audio_sink *sink, uint64_t ticks, int16_t *scratch)
{
    vs_advance_result r;
    memset(&r, 0, sizeof r);
    vs_status st = vs_host_audio_advance(m, sink, ticks, &r, scratch, scratch_frames);
    CHECK_EQ(st, VS_OK);
    CHECK_EQ(r.consumed_ticks, ticks);
    CHECK_EQ(r.fault_kind, VS_GUEST_FAULT_NONE);
    return 1;
}

/* Tracer: 65,536 ticks in 4096-tick host advances, then pull every pending frame. */
static int case_drain_identity(void)
{
    int16_t ring[2u * VS_HOST_AUDIO_RING_FRAMES], scratch[2u * SCRATCH_FRAMES], out[2u * VS_HOST_AUDIO_RING_FRAMES];
    vs_host_audio_sink sink;
    vs_host_audio_counters prev, now;
    size_t pending;
    int ok = 0;
    vs_instance *m = new_instance();
    CHECK(m != NULL);
    if (vs_host_audio_sink_init(&sink, ring, VS_HOST_AUDIO_RING_FRAMES) != VS_OK) goto done;
    vs_host_audio_get_counters(&sink, &prev);
    for (uint64_t t = 0; t < CALLBACK_TICKS; t += ADVANCE_TICKS) {
        if (!host_advance(m, &sink, ADVANCE_TICKS, scratch) || !check_sink(&sink, &prev)) goto done;
    }
    pending = (size_t)vs_host_audio_pending(&sink);
    if (vs_host_audio_pull(&sink, out, pending) != pending || !check_sink(&sink, &prev)) goto done;
    vs_host_audio_get_counters(&sink, &now);
    ok = now.pending == 0 && now.produced == 128 && now.produced == now.core_next_frame_id &&
         now.pulled == 128 && now.overrun_frames == 0 && now.underrun_frames == 0 &&
         now.underrun_events == 0 && now.core_not_ready == 0;
    if (!ok)
        printf("# %s: pending %" PRIu64 " produced %" PRIu64 " next_id %" PRIu64 " pulled %" PRIu64
               " overrun %" PRIu64 " underrun %" PRIu64 " not_ready %" PRIu64 "\n",
               current, now.pending, now.produced, now.core_next_frame_id, now.pulled, now.overrun_frames,
               now.underrun_frames, now.core_not_ready);
done:
    vs_instance_destroy(&m);
    return ok;
}

/* Bounded regular-file read of an even, nonempty image of at most 65,536 bytes. */
static int read_fixture(const char *path)
{
    struct stat st;
    int fd = open(path, O_RDONLY | O_NONBLOCK | O_NOFOLLOW);
    if (fd < 0 || fstat(fd, &st) != 0 || !S_ISREG(st.st_mode) || st.st_size <= 0 ||
        (uint64_t)st.st_size > VS_DIRECT_LOAD_IMAGE_CAPACITY || st.st_size % 2 != 0) {
        if (fd >= 0) close(fd);
        return 0;
    }
    image_size = (size_t)st.st_size;
    image = malloc(image_size);
    if (image == NULL) {
        close(fd);
        return 0;
    }
    for (size_t n = 0; n < image_size;) {
        ssize_t r = read(fd, image + n, image_size - n);
        if (r <= 0) {
            close(fd);
            return 0;
        }
        n += (size_t)r;
    }
    uint8_t extra;
    ssize_t grown = read(fd, &extra, 1);
    close(fd);
    return grown == 0;
}

typedef struct {
    const char *name;
    int (*run)(void);
} sink_case;

int main(int argc, char **argv)
{
    static const sink_case cases[] = {
        {"drain_identity", case_drain_identity},
    };
    const size_t count = sizeof cases / sizeof cases[0];
    vs_audio_profile_info info;
    int passed = 1;
    if (argc != 3 || strcmp(argv[1], "--fixture") != 0) {
        fprintf(stderr, "usage: host_audio_sink_contract --fixture PATH\n");
        return 2;
    }
    if (!read_fixture(argv[2])) {
        printf("# setup: fixture read failed: %s (errno %d)\n", argv[2], errno);
        free(image);
        return 1;
    }
    if (vs_audio_profile_get(VS_PROFILE_DIRECT_LOAD_AUDIO, &info) != VS_OK || info.read_frames_per_call == 0 ||
        info.read_frames_per_call > SCRATCH_FRAMES) {
        printf("# setup: vs_audio_profile_get(5) read_frames_per_call unusable\n");
        free(image);
        return 1;
    }
    scratch_frames = (size_t)info.read_frames_per_call;
    printf("1..%zu\n", count);
    for (size_t i = 0; i < count; ++i) {
        current = cases[i].name;
        const int ok = cases[i].run();
        printf("%sok %zu - %s\n", ok ? "" : "not ", i + 1, cases[i].name);
        passed = passed && ok;
    }
    free(image);
    if (passed) puts("host_audio_sink_contract: PASS");
    return passed ? 0 : 1;
}
