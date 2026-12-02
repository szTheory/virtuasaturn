/* Headless contract for the host audio sink (src/host/macos/audio_sink.h, Phase 18 D-01/D-03/D-05).
 *
 * C17, public core API plus the host header; no AppKit, AVFAudio or installed
 * consumer. It drives real profile-5 instances loaded with the audible fork
 * image (--fixture, the audio_game_fixture output) and checks the sink's
 * counters and identities after every operation, plus monotonic counters
 * between calls. The reference stream is a test-owned profile-5 instance on a
 * 4096-tick regular partition drained straight through vs_instance_audio_read,
 * never through the sink (D-03 non-tautological equality). One TAP line per
 * case, then "host_audio_sink_contract: PASS"; a failure prints the case, the
 * failing expression and its operands, and the program exits 1.
 */
#define _POSIX_C_SOURCE 200809L
#if defined(__APPLE__)
#define _DARWIN_C_SOURCE
#endif
#include "audio_sink.h"
#include "audio_reference.h"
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
#define TPF VS_AUDIO_TICKS_PER_FRAME
/* The Phase 17 schedule, tests/fixtures/audio-four-cell-game/expected-vectors.json `schedule`:
 * start 1,048,576, step 262,144, buttons 32,4,32,0,32,... Only the first five events fall at or
 * before the reference end, 2,097,152 ticks (4096 frames); step 2 (A on a token cell) plays the
 * 96-frame collect cue (docs/original-audio-game.md, cue window 2, onset 4). */
#define SCHEDULE_START UINT64_C(1048576)
#define SCHEDULE_STEP UINT64_C(262144)
#define SCHEDULE_EVENTS 5u
static const uint32_t schedule_buttons[SCHEDULE_EVENTS] = {32, 4, 32, 0, 32};
#define REF_END_TICKS UINT64_C(2097152)
#define REF_FRAMES (REF_END_TICKS / TPF)
/* Frames drained outside the sink before the wrap case starts, so the collect cue (frames
 * 3076-3171) passes ring slot 511 -> 0; five feed/pull cycles of 516 frames cover it. */
#define WRAP_PREROLL UINT64_C(558)
#define WRAP_CYCLES 5u

static const char *current = "setup";
static uint8_t *image;
static size_t image_size;
static size_t scratch_frames; /* read_frames_per_call from vs_audio_profile_get */
static const uint64_t regular_chunks[] = {4096};
static const uint64_t uneven_chunks[] = {997, 4096, 211, 17};

#define FAIL_U64(expr, a, b)                                                                     \
    do {                                                                                         \
        printf("# %s: line %d: %s: %" PRIu64 " vs %" PRIu64 "\n", current, __LINE__, expr, (a), (b)); \
        return 0;                                                                                \
    } while (0)
#define CHECK_EQ(a, b)                                     \
    do {                                                   \
        uint64_t ca_ = (uint64_t)(a), cb_ = (uint64_t)(b); \
        if (ca_ != cb_) FAIL_U64(#a " == " #b, ca_, cb_);  \
    } while (0)
#define CHECK(c)                                                  \
    do {                                                          \
        if (!(c)) {                                               \
            printf("# %s: line %d: %s\n", current, __LINE__, #c); \
            return 0;                                             \
        }                                                         \
    } while (0)

static size_t first_diff(const int16_t *a, const int16_t *b, size_t frames)
{
    for (size_t k = 0; k < frames; ++k)
        if (a[2u * k] != b[2u * k] || a[2u * k + 1u] != b[2u * k + 1u]) return k;
    return frames;
}
#define CHECK_SAME(a, b, frames)                                                                         \
    do {                                                                                                 \
        size_t n_ = (size_t)(frames), d_ = first_diff((a), (b), n_);                                     \
        if (d_ != n_) {                                                                                  \
            printf("# %s: line %d: %s vs %s differ at frame %zu of %zu: (%d,%d) vs (%d,%d)\n", current, \
                   __LINE__, #a, #b, d_, n_, (a)[2u * d_], (a)[2u * d_ + 1u], (b)[2u * d_],             \
                   (b)[2u * d_ + 1u]);                                                                   \
            return 0;                                                                                    \
        }                                                                                                \
    } while (0)

static int16_t *alloc_frames(uint64_t frames)
{
    return calloc((size_t)frames * 2u, sizeof(int16_t));
}

/* Identities after every sink operation and, with prev, no counter decrease since prev. */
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

static int counters_equal(const vs_host_audio_counters *a, const vs_host_audio_counters *b)
{
    CHECK_EQ(a->produced, b->produced);
    CHECK_EQ(a->enqueued, b->enqueued);
    CHECK_EQ(a->overrun_frames, b->overrun_frames);
    CHECK_EQ(a->core_not_ready, b->core_not_ready);
    CHECK_EQ(a->core_next_frame_id, b->core_next_frame_id);
    CHECK_EQ(a->pulled, b->pulled);
    CHECK_EQ(a->underrun_frames, b->underrun_frames);
    CHECK_EQ(a->underrun_events, b->underrun_events);
    CHECK_EQ(a->source_frames, b->source_frames);
    CHECK_EQ(a->captured_frames, b->captured_frames);
    CHECK_EQ(a->pending, b->pending);
    return 1;
}

static int load_image(vs_instance *m)
{
    CHECK_EQ(vs_instance_load_direct(m, image, image_size, VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                     VS_DIRECT_LOAD_DEFAULT_ADDRESS), VS_OK);
    return 1;
}

static int schedule(vs_instance *m)
{
    vs_input_event events[SCHEDULE_EVENTS];
    for (unsigned k = 0; k < SCHEDULE_EVENTS; ++k) {
        events[k].timestamp = SCHEDULE_START + (uint64_t)k * SCHEDULE_STEP;
        events[k].buttons = schedule_buttons[k];
    }
    CHECK_EQ(vs_instance_schedule_input(m, events, SCHEDULE_EVENTS), VS_OK);
    return 1;
}

/* A fresh profile-5 instance with the fixture loaded at the default address and the schedule queued. */
static vs_instance *new_instance(void)
{
    vs_instance *m = NULL;
    if (vs_instance_create(VS_PROFILE_DIRECT_LOAD_AUDIO, &m) != VS_OK) return NULL;
    if (!load_image(m) || !schedule(m)) vs_instance_destroy(&m);
    return m;
}

/* Test-owned path, no sink: one consuming core read appended to pcm with frame-id continuity. */
static int core_drain(vs_instance *m, int16_t *pcm, uint64_t cap_frames, uint64_t *frames)
{
    int16_t buffer[2u * SCRATCH_FRAMES];
    vs_audio_read_info info = {0, 0};
    CHECK_EQ(vs_instance_audio_read(m, buffer, scratch_frames, &info), VS_OK);
    if (info.frames == 0) return 1;
    CHECK_EQ(info.first_frame_id, *frames);
    CHECK(*frames + info.frames <= cap_frames);
    memcpy(pcm + 2u * (size_t)*frames, buffer, (size_t)info.frames * VS_AUDIO_BYTES_PER_FRAME);
    *frames += info.frames;
    return 1;
}

/* Raw 4096-tick advances (the last clipped) from *now to until, each checked; with pcm, a core drain
 * after every advance, otherwise none (frames accumulate in the core FIFO). */
static int core_run(vs_instance *m, uint64_t *now, uint64_t until, int16_t *pcm, uint64_t cap_frames,
                    uint64_t *frames)
{
    while (*now < until) {
        vs_advance_result r;
        uint64_t budget = until - *now < ADVANCE_TICKS ? until - *now : ADVANCE_TICKS;
        memset(&r, 0, sizeof r);
        CHECK_EQ(vs_instance_advance(m, budget, &r), VS_OK);
        CHECK_EQ(r.consumed_ticks, budget);
        CHECK_EQ(r.total_ticks, *now + budget);
        CHECK_EQ(r.fault_kind, VS_GUEST_FAULT_NONE);
        *now += budget;
        if (pcm != NULL && !core_drain(m, pcm, cap_frames, frames)) return 0;
    }
    return 1;
}

static int16_t *ref_pcm;
static uint64_t ref_nonzero;
static int ref_state; /* 0 not computed, 1 ready, -1 failed */

static int reference_run(void)
{
    vs_instance *m = new_instance();
    uint64_t now = 0, frames = 0;
    int ok;
    CHECK(m != NULL);
    ok = core_run(m, &now, REF_END_TICKS, ref_pcm, REF_FRAMES, &frames);
    vs_instance_destroy(&m);
    if (!ok) return 0;
    CHECK_EQ(frames, REF_FRAMES);
    for (uint64_t k = 0; k < frames; ++k)
        if (ref_pcm[2u * k] != 0 || ref_pcm[2u * k + 1u] != 0) ref_nonzero++;
    return 1;
}

/* The reference stream through REF_END_TICKS, computed once. */
static const int16_t *reference_pcm(void)
{
    if (ref_state == 0) {
        ref_pcm = alloc_frames(REF_FRAMES);
        ref_state = ref_pcm != NULL && reference_run() ? 1 : -1;
    }
    return ref_state == 1 ? ref_pcm : NULL;
}

typedef struct {
    vs_instance *m;
    int16_t *ring;
    vs_host_audio_sink sink;
    vs_host_audio_counters prev;
    int16_t scratch[2u * SCRATCH_FRAMES];
    uint64_t ticks, frame_base, zero_17;
    uint64_t backlog; /* frames a test left in the core FIFO on purpose (raw advances, no drain) */
    size_t chunk;
} host_run;

static int host_open(host_run *h, uint32_t ring_frames)
{
    memset(h, 0, sizeof *h);
    h->ring = alloc_frames(ring_frames);
    CHECK(h->ring != NULL);
    h->m = new_instance();
    CHECK(h->m != NULL);
    CHECK_EQ(vs_host_audio_sink_init(&h->sink, h->ring, ring_frames), VS_OK);
    vs_host_audio_get_counters(&h->sink, &h->prev);
    return 1;
}

static void host_close(host_run *h)
{
    vs_instance_destroy(&h->m);
    free(h->ring);
    h->ring = NULL;
}

/* One host advance with its operands checked: OK, full budget, no fault. */
static int host_advance(host_run *h, uint64_t budget)
{
    vs_advance_result r;
    memset(&r, 0, sizeof r);
    CHECK_EQ(vs_host_audio_advance(h->m, &h->sink, budget, &r, h->scratch, scratch_frames), VS_OK);
    CHECK_EQ(r.consumed_ticks, budget);
    CHECK_EQ(r.fault_kind, VS_GUEST_FAULT_NONE);
    return 1;
}

/* `ticks` ticks of host advances in the cycling chunk sizes (clipped). After every advance: the
 * identities, at most VS_AUDIO_FRAMES_PER_ADVANCE new frames, and frames == floor(ticks / 512). */
static int host_ticks(host_run *h, uint64_t ticks, const uint64_t *chunks, size_t n)
{
    for (uint64_t done = 0; done < ticks;) {
        uint64_t want = chunks[h->chunk++ % n], budget = ticks - done < want ? ticks - done : want;
        uint64_t before = h->sink.produced;
        if (!host_advance(h, budget)) return 0;
        done += budget;
        h->ticks += budget;
        if (!check_sink(&h->sink, &h->prev)) return 0;
        CHECK(h->sink.produced - before <= VS_AUDIO_FRAMES_PER_ADVANCE + h->backlog);
        h->backlog = 0;
        CHECK_EQ(h->frame_base + h->sink.produced, h->ticks / TPF);
        if (budget == 17 && h->sink.produced == before) h->zero_17++;
    }
    return 1;
}

static int host_pull(host_run *h, int16_t *dst, size_t frames, size_t expect_real)
{
    CHECK_EQ(vs_host_audio_pull(&h->sink, dst, frames), expect_real);
    return check_sink(&h->sink, &h->prev);
}

static int frame_nonzero(const int16_t *pcm, uint64_t k)
{
    return pcm[2u * k] != 0 || pcm[2u * k + 1u] != 0;
}

/* ---- drain_identity (tracer) ---- */
static int drain_identity_body(host_run *h, int16_t *out)
{
    vs_host_audio_counters now;
    for (uint64_t t = 0; t < CALLBACK_TICKS; t += ADVANCE_TICKS)
        if (!host_ticks(h, ADVANCE_TICKS, regular_chunks, 1)) return 0;
    size_t pending = (size_t)vs_host_audio_pending(&h->sink);
    if (!host_pull(h, out, pending, pending)) return 0;
    vs_host_audio_get_counters(&h->sink, &now);
    CHECK_EQ(now.pending, 0);
    CHECK_EQ(now.produced, 128);
    CHECK_EQ(now.produced, now.core_next_frame_id);
    CHECK_EQ(now.pulled, 128);
    CHECK_EQ(now.overrun_frames, 0);
    CHECK_EQ(now.underrun_frames, 0);
    CHECK_EQ(now.underrun_events, 0);
    CHECK_EQ(now.core_not_ready, 0);
    return 1;
}

static int case_drain_identity(void)
{
    host_run h;
    memset(&h, 0, sizeof h);
    int16_t *out = alloc_frames(VS_HOST_AUDIO_RING_FRAMES);
    int ok = out != NULL && host_open(&h, VS_HOST_AUDIO_RING_FRAMES) && drain_identity_body(&h, out);
    host_close(&h);
    free(out);
    return ok;
}

/* ---- wrap: 512-frame ring, feed 509 / pull 7 / feed 7 / pull 509 per cycle ---- */
static int wrap_body(host_run *h, int16_t *pre, int16_t *out)
{
    static const uint64_t feed[2] = {509, 7}, take[2] = {7, 509};
    const int16_t *ref = reference_pcm();
    vs_host_audio_counters now;
    uint64_t pre_frames = 0, pulled = 0, crossing = 0;
    CHECK(ref != NULL);
    if (!core_run(h->m, &h->ticks, WRAP_PREROLL * TPF, pre, WRAP_PREROLL, &pre_frames)) return 0;
    CHECK_EQ(pre_frames, WRAP_PREROLL);
    CHECK_SAME(pre, ref, WRAP_PREROLL);
    h->frame_base = WRAP_PREROLL;
    for (unsigned c = 0; c < WRAP_CYCLES; ++c) {
        for (unsigned s = 0; s < 2; ++s) {
            if (!host_ticks(h, feed[s] * TPF, regular_chunks, 1)) return 0;
            CHECK_EQ(vs_host_audio_pending(&h->sink), 509);
            if (!host_pull(h, out, (size_t)take[s], (size_t)take[s])) return 0;
            CHECK_SAME(out, ref + 2u * (WRAP_PREROLL + pulled), take[s]);
            pulled += take[s];
        }
    }
    vs_host_audio_get_counters(&h->sink, &now);
    CHECK_EQ(pulled, WRAP_CYCLES * 516u);
    CHECK(pulled >= 3u * VS_HOST_AUDIO_RING_FRAMES);
    CHECK_EQ(now.pulled, pulled);
    CHECK_EQ(now.produced, pulled);
    CHECK_EQ(now.pending, 0);
    CHECK_EQ(now.overrun_frames, 0);
    CHECK_EQ(now.underrun_frames, 0);
    CHECK_EQ(now.core_next_frame_id, WRAP_PREROLL + now.produced);
    /* The premise: nonzero frames sat in ring slots 511 and 0 back to back. */
    for (uint64_t k = VS_HOST_AUDIO_RING_FRAMES - 1u; k + 1u < pulled; k += VS_HOST_AUDIO_RING_FRAMES)
        if (frame_nonzero(ref, WRAP_PREROLL + k) && frame_nonzero(ref, WRAP_PREROLL + k + 1u)) crossing++;
    CHECK(crossing >= 1);
    return 1;
}

static int case_wrap(void)
{
    host_run h;
    memset(&h, 0, sizeof h);
    int16_t *pre = alloc_frames(WRAP_PREROLL), *out = alloc_frames(VS_HOST_AUDIO_RING_FRAMES);
    int ok = pre != NULL && out != NULL && host_open(&h, VS_HOST_AUDIO_RING_FRAMES) && wrap_body(&h, pre, out);
    host_close(&h);
    free(pre);
    free(out);
    return ok;
}

/* ---- overrun_control: 64-frame ring, one 65,536-tick callback before any pull ---- */
static int overrun_body(host_run *h, int16_t *out)
{
    const int16_t *ref = reference_pcm();
    vs_host_audio_counters now;
    CHECK(ref != NULL);
    if (!host_ticks(h, CALLBACK_TICKS, regular_chunks, 1)) return 0;
    vs_host_audio_get_counters(&h->sink, &now);
    CHECK_EQ(now.produced, 128);
    CHECK_EQ(now.enqueued, 64);
    CHECK_EQ(now.overrun_frames, 64);
    CHECK_EQ(now.pending, 64);
    CHECK_EQ(now.core_next_frame_id, 128);
    if (!host_pull(h, out, 64, 64)) return 0;
    CHECK_SAME(out, ref, 64); /* the oldest 64 frames were kept: newest dropped */
    vs_host_audio_get_counters(&h->sink, &now);
    CHECK_EQ(now.pending, 0);
    CHECK_EQ(now.underrun_frames, 0);
    return 1;
}

static int case_overrun_control(void)
{
    host_run h;
    memset(&h, 0, sizeof h);
    int16_t *out = alloc_frames(64);
    int ok = out != NULL && host_open(&h, 64) && overrun_body(&h, out);
    host_close(&h);
    free(out);
    return ok;
}

/* ---- underrun_control: pull 16 frames more than pending; then an empty float pull ---- */
#define SENTINEL INT16_C(0x5a5a)
static int underrun_body(host_run *h, int16_t *out)
{
    const int16_t *ref = reference_pcm();
    vs_host_audio_counters before, now;
    float left[5], right[5];
    CHECK(ref != NULL);
    if (!host_ticks(h, CALLBACK_TICKS, regular_chunks, 1)) return 0;
    CHECK_EQ(vs_host_audio_pending(&h->sink), 128);
    for (size_t k = 0; k < 2u * 148u; ++k) out[k] = SENTINEL;
    if (!host_pull(h, out, 144, 128)) return 0;
    CHECK_SAME(out, ref, 128);
    for (size_t k = 2u * 128u; k < 2u * 144u; ++k) CHECK_EQ(out[k], 0);
    for (size_t k = 2u * 144u; k < 2u * 148u; ++k) CHECK_EQ(out[k], SENTINEL); /* nothing past the request */
    vs_host_audio_get_counters(&h->sink, &now);
    CHECK_EQ(now.underrun_frames, 16);
    CHECK_EQ(now.underrun_events, 1);
    CHECK_EQ(now.pulled, 128);
    CHECK_EQ(now.source_frames, now.pulled + 16u);
    for (size_t k = 0; k < 5; ++k) left[k] = right[k] = 9.0f;
    CHECK_EQ(vs_host_audio_pull_f32(&h->sink, left, right, 4), 0);
    if (!check_sink(&h->sink, &h->prev)) return 0;
    for (size_t k = 0; k < 4; ++k) CHECK(left[k] == 0.0f && right[k] == 0.0f);
    CHECK(left[4] == 9.0f && right[4] == 9.0f);
    vs_host_audio_get_counters(&h->sink, &now);
    CHECK_EQ(now.underrun_frames, 20);
    CHECK_EQ(now.underrun_events, 2);
    CHECK_EQ(now.source_frames, 148);
    /* A refused pull (NULL destination) writes and counts nothing. */
    before = now;
    CHECK_EQ(vs_host_audio_pull(&h->sink, NULL, 4), 0);
    CHECK_EQ(vs_host_audio_pull_f32(&h->sink, left, NULL, 4), 0);
    vs_host_audio_get_counters(&h->sink, &now);
    return counters_equal(&before, &now);
}

static int case_underrun_control(void)
{
    host_run h;
    memset(&h, 0, sizeof h);
    int16_t *out = alloc_frames(148);
    int ok = out != NULL && host_open(&h, VS_HOST_AUDIO_RING_FRAMES) && underrun_body(&h, out);
    host_close(&h);
    free(out);
    return ok;
}

/* ---- not_ready_retry: a full core FIFO, the host retry, and a stub drain that never drains ---- */
static unsigned stub_calls;
static vs_status stub_drain(vs_instance *instance, vs_host_audio_sink *sink, int16_t *scratch, size_t frames,
                            uint64_t *out_frames)
{
    (void)instance;
    (void)sink;
    (void)scratch;
    (void)frames;
    stub_calls++;
    *out_frames = 0;
    return VS_OK;
}

static int retry_body(host_run *h, int16_t *out)
{
    const int16_t *ref = reference_pcm();
    vs_host_audio_counters now;
    vs_advance_result r;
    uint64_t frames = 0;
    CHECK(ref != NULL);
    /* Scratch below read_frames_per_call is refused before the core is touched. */
    CHECK_EQ(vs_host_audio_advance(h->m, &h->sink, ADVANCE_TICKS, &r, h->scratch, scratch_frames - 1u),
             VS_LIMIT_EXCEEDED);
    CHECK_EQ(vs_host_audio_drain(h->m, &h->sink, h->scratch, scratch_frames - 1u, &frames), VS_LIMIT_EXCEEDED);
    /* 32 raw advances without draining fill the FIFO (256 frames); core_run checks total_ticks from 0. */
    if (!core_run(h->m, &h->ticks, 32u * ADVANCE_TICKS, NULL, 0, NULL)) return 0;
    h->backlog = 32u * ADVANCE_TICKS / TPF;
    if (!host_ticks(h, ADVANCE_TICKS, regular_chunks, 1)) return 0;
    vs_host_audio_get_counters(&h->sink, &now);
    CHECK_EQ(now.core_not_ready, 1);
    CHECK_EQ(now.produced, 264);
    CHECK_EQ(now.pending, 264);
    CHECK_EQ(now.core_next_frame_id, 264);
    CHECK_EQ(now.overrun_frames, 0);
    if (!host_pull(h, out, 264, 264)) return 0;
    CHECK_SAME(out, ref, 264);
    return 1;
}

static int stub_body(host_run *h)
{
    vs_host_audio_counters now;
    vs_advance_result r, r0;
    uint64_t frames = 0;
    if (!core_run(h->m, &h->ticks, 32u * ADVANCE_TICKS, NULL, 0, NULL)) return 0;
    h->backlog = 32u * ADVANCE_TICKS / TPF;
    memset(&r, 0xa5, sizeof r);
    memcpy(&r0, &r, sizeof r);
    stub_calls = 0;
    CHECK_EQ(vs_host_audio_advance_with_drain(h->m, &h->sink, ADVANCE_TICKS, &r, h->scratch, scratch_frames,
                                              stub_drain), VS_NOT_READY);
    CHECK_EQ(stub_calls, 1);
    CHECK(memcmp(&r, &r0, sizeof r) == 0); /* both refusals preserved the result */
    if (!check_sink(&h->sink, &h->prev)) return 0;
    vs_host_audio_get_counters(&h->sink, &now);
    CHECK_EQ(now.core_not_ready, 2); /* the refusal and the refused retry */
    CHECK_EQ(now.produced, 0);
    /* The refusals preserved the core FIFO: one real drain returns all 256 frames from id 0. */
    CHECK_EQ(vs_host_audio_drain(h->m, &h->sink, h->scratch, scratch_frames, &frames), VS_OK);
    CHECK_EQ(frames, 256);
    if (!check_sink(&h->sink, &h->prev)) return 0;
    CHECK_EQ(h->sink.core_next_frame_id, 256);
    if (!host_ticks(h, ADVANCE_TICKS, regular_chunks, 1)) return 0;
    vs_host_audio_get_counters(&h->sink, &now);
    CHECK_EQ(now.core_not_ready, 2);
    CHECK_EQ(now.produced, 264);
    return 1;
}

static int case_not_ready_retry(void)
{
    host_run a, b;
    memset(&a, 0, sizeof a);
    memset(&b, 0, sizeof b);
    int16_t *out = alloc_frames(264);
    int ok = out != NULL && host_open(&a, VS_HOST_AUDIO_RING_FRAMES) && retry_body(&a, out);
    host_close(&a);
    ok = ok && host_open(&b, VS_HOST_AUDIO_RING_FRAMES) && stub_body(&b);
    host_close(&b);
    free(out);
    return ok;
}

/* ---- partitions: regular 4096 vs the uneven {997,4096,211,17} cycle in 65,536-tick callbacks ---- */
#define PARTITION_CALLBACKS 4u
static int partition_run(host_run *h, const uint64_t *chunks, size_t n, int16_t *pcm)
{
    for (unsigned c = 0; c < PARTITION_CALLBACKS; ++c) {
        if (!host_ticks(h, CALLBACK_TICKS, chunks, n)) return 0;
        CHECK_EQ(vs_host_audio_pending(&h->sink), CALLBACK_TICKS / TPF);
        if (!host_pull(h, pcm + 2u * c * (CALLBACK_TICKS / TPF), (size_t)(CALLBACK_TICKS / TPF),
                       (size_t)(CALLBACK_TICKS / TPF)))
            return 0;
    }
    return 1;
}

static int partitions_body(host_run *a, host_run *b, int16_t *pa, int16_t *pb, uint64_t frames)
{
    const int16_t *ref = reference_pcm();
    CHECK(ref != NULL);
    if (!partition_run(a, regular_chunks, 1, pa) || !partition_run(b, uneven_chunks, 4, pb)) return 0;
    CHECK_SAME(pa, pb, frames);
    CHECK_SAME(pa, ref, frames);
    CHECK_EQ(a->sink.produced, frames);
    CHECK_EQ(b->sink.produced, frames);
    CHECK(b->zero_17 >= 1); /* a 17-tick advance that drained 0 frames was OK */
    return 1;
}

static int case_partitions(void)
{
    const uint64_t frames = PARTITION_CALLBACKS * (CALLBACK_TICKS / TPF);
    host_run a, b;
    memset(&a, 0, sizeof a);
    memset(&b, 0, sizeof b);
    int16_t *pa = alloc_frames(frames), *pb = alloc_frames(frames);
    int ok = pa != NULL && pb != NULL && host_open(&a, VS_HOST_AUDIO_RING_FRAMES) &&
             host_open(&b, VS_HOST_AUDIO_RING_FRAMES) && partitions_body(&a, &b, pa, pb, frames);
    host_close(&a);
    host_close(&b);
    free(pa);
    free(pb);
    return ok;
}

/* ---- reset_pending: reset with 6 frames pending; a rerun equals a fresh run ---- */
static int reset_sequence(host_run *h, int16_t *out)
{
    if (!host_ticks(h, CALLBACK_TICKS, uneven_chunks, 4)) return 0;
    if (!host_pull(h, out, 100, 100)) return 0;
    return host_pull(h, out + 200, 40, 28);
}

static int reset_body(host_run *a, host_run *b, int16_t *cap_a, int16_t *cap_b, int16_t *out_a, int16_t *out_b)
{
    vs_host_audio_counters now, ca, cb;
    CHECK_EQ(vs_host_audio_sink_set_capture(&a->sink, cap_a, 64), VS_OK);
    if (!host_pull(a, out_a, 3, 0)) return 0;
    if (!host_ticks(a, 3u * ADVANCE_TICKS, regular_chunks, 1)) return 0;
    if (!host_pull(a, out_a, 18, 18)) return 0;
    vs_host_audio_get_counters(&a->sink, &now);
    CHECK_EQ(now.pending, 6);
    CHECK(now.produced == 24 && now.pulled == 18 && now.underrun_frames == 3 && now.captured_frames == 18);
    vs_host_audio_sink_reset(&a->sink);
    vs_host_audio_get_counters(&a->sink, &now);
    CHECK_EQ(now.produced, 0);
    CHECK_EQ(now.enqueued, 0);
    CHECK_EQ(now.overrun_frames, 0);
    CHECK_EQ(now.core_not_ready, 0);
    CHECK_EQ(now.core_next_frame_id, 0);
    CHECK_EQ(now.pulled, 0);
    CHECK_EQ(now.underrun_frames, 0);
    CHECK_EQ(now.underrun_events, 0);
    CHECK_EQ(now.source_frames, 0);
    CHECK_EQ(now.captured_frames, 0);
    CHECK_EQ(now.pending, 0);
    CHECK_EQ(atomic_load(&a->sink.head), 0);
    CHECK_EQ(atomic_load(&a->sink.tail), 0);
    /* Rerun: machine reset and reload, same schedule, same sequence as a fresh sink and instance. */
    CHECK_EQ(vs_instance_reset(a->m), VS_OK);
    if (!load_image(a->m) || !schedule(a->m)) return 0;
    a->ticks = a->frame_base = 0;
    a->chunk = 0;
    a->prev = now;
    if (!reset_sequence(a, out_a)) return 0;
    CHECK_EQ(vs_host_audio_sink_set_capture(&b->sink, cap_b, 64), VS_OK);
    if (!reset_sequence(b, out_b)) return 0;
    vs_host_audio_get_counters(&a->sink, &ca);
    vs_host_audio_get_counters(&b->sink, &cb);
    if (!counters_equal(&ca, &cb)) return 0;
    CHECK_EQ(ca.captured_frames, 64);
    CHECK_EQ(ca.underrun_frames, 12);
    CHECK_SAME(out_a, out_b, 140);
    CHECK_SAME(cap_a, cap_b, 64);
    return 1;
}

static int case_reset_pending(void)
{
    host_run a, b;
    memset(&a, 0, sizeof a);
    memset(&b, 0, sizeof b);
    int16_t *cap_a = alloc_frames(64), *cap_b = alloc_frames(64), *out_a = alloc_frames(140),
            *out_b = alloc_frames(140);
    int ok = cap_a != NULL && cap_b != NULL && out_a != NULL && out_b != NULL &&
             host_open(&a, VS_HOST_AUDIO_RING_FRAMES) && host_open(&b, VS_HOST_AUDIO_RING_FRAMES) &&
             reset_body(&a, &b, cap_a, cap_b, out_a, out_b);
    host_close(&a);
    host_close(&b);
    free(cap_a);
    free(cap_b);
    free(out_a);
    free(out_b);
    return ok;
}

/* ---- reference_equality: host path (65,536-tick callbacks, uneven chunks, float pull) vs reference ---- */
static int reference_body(host_run *h, int16_t *host_pcm, int16_t *capture)
{
    const int16_t *ref = reference_pcm();
    const uint64_t per_callback = CALLBACK_TICKS / TPF;
    vs_host_audio_counters now;
    float left[CALLBACK_TICKS / TPF], right[CALLBACK_TICKS / TPF];
    CHECK(ref != NULL);
    CHECK(ref_nonzero >= 1);
    CHECK_EQ(ref_nonzero, 96); /* exactly the step-2 collect cue */
    CHECK_EQ(vs_host_audio_sink_set_capture(&h->sink, capture, REF_FRAMES), VS_OK);
    for (uint64_t c = 0; c < REF_END_TICKS / CALLBACK_TICKS; ++c) {
        if (!host_ticks(h, CALLBACK_TICKS, uneven_chunks, 4)) return 0;
        CHECK_EQ(vs_host_audio_pending(&h->sink), per_callback);
        CHECK_EQ(vs_host_audio_pull_f32(&h->sink, left, right, (size_t)per_callback), per_callback);
        if (!check_sink(&h->sink, &h->prev)) return 0;
        for (uint64_t k = 0; k < per_callback; ++k) {
            host_pcm[2u * (c * per_callback + k)] = vs_host_audio_s16_from_f32(left[k]);
            host_pcm[2u * (c * per_callback + k) + 1u] = vs_host_audio_s16_from_f32(right[k]);
        }
    }
    CHECK_SAME(host_pcm, ref, REF_FRAMES);
    CHECK_SAME(capture, ref, REF_FRAMES);
    vs_host_audio_get_counters(&h->sink, &now);
    CHECK_EQ(now.produced, REF_FRAMES);
    CHECK_EQ(now.core_next_frame_id, REF_FRAMES);
    CHECK_EQ(now.pulled, REF_FRAMES);
    CHECK_EQ(now.captured_frames, REF_FRAMES);
    CHECK_EQ(now.overrun_frames, 0);
    CHECK_EQ(now.underrun_frames, 0);
    CHECK_EQ(now.core_not_ready, 0);
    printf("# reference_equality: %" PRIu64 " frames, %" PRIu64 " nonzero, byte-equal\n", REF_FRAMES, ref_nonzero);
    return 1;
}

static int case_reference_equality(void)
{
    host_run h;
    memset(&h, 0, sizeof h);
    int16_t *host_pcm = alloc_frames(REF_FRAMES), *capture = alloc_frames(REF_FRAMES);
    int ok = host_pcm != NULL && capture != NULL && host_open(&h, VS_HOST_AUDIO_RING_FRAMES) &&
             reference_body(&h, host_pcm, capture);
    host_close(&h);
    free(host_pcm);
    free(capture);
    return ok;
}

/* ---- reference_helper: the appkit_audio_smoke oracle (tests/audio_reference.h) headless ---- */
/* Full Phase 17 schedule, tests/fixtures/audio-four-cell-game/expected-vectors.json `schedule`
 * (start 1,048,576, step 262,144, end 5,242,880, 16 buttons); the expected totals are that
 * schedule's audio-digest.json frames, nonzero_frames and peak. */
#define FULL_START UINT64_C(1048576)
#define FULL_STEP UINT64_C(262144)
#define FULL_END UINT64_C(5242880)
#define FULL_FRAMES (FULL_END / TPF)
static const uint32_t full_buttons[VS_AUDIO_REFERENCE_EVENTS] = {32, 4, 32, 0, 32, 8, 0, 40,
                                                                 0, 8, 32, 0, 32, 16, 4, 32};

/* The full-schedule reference stream, kept by reference_helper for host_input_order. */
static int16_t *full_ref;

static int reference_helper_body(int16_t *pcm)
{
    vs_audio_reference_stats stats = {0, 0, 0};
    uint32_t max_error = 1;
    uint64_t mismatches = 1;
    CHECK_EQ(vs_audio_reference_run(image, image_size, FULL_START, FULL_STEP, FULL_END, full_buttons, pcm,
                                    FULL_FRAMES, &stats), VS_OK);
    CHECK_EQ(stats.frames, FULL_FRAMES);
    CHECK_EQ(stats.frames, 10240);
    CHECK_EQ(stats.nonzero_frames, 544);
    CHECK_EQ(stats.peak, 16256);
    full_ref = alloc_frames(FULL_FRAMES);
    if (full_ref != NULL) memcpy(full_ref, pcm, (size_t)FULL_FRAMES * VS_AUDIO_BYTES_PER_FRAME);
    /* Control: a one-frame shift of the same stream must be seen. */
    vs_audio_compare_offset(pcm, pcm, FULL_FRAMES, 1, &max_error, &mismatches);
    CHECK(mismatches > 0);
    CHECK(max_error > 0);
    /* Control: a capacity one frame short is refused, never overwritten. Both samples of the final frame
     * hold a sentinel above the stream peak (16256), so a write past the short capacity would show. */
    {
        const int16_t sentinel = 0x5A5A;
        int16_t *last = pcm + (size_t)(FULL_FRAMES - 1u) * 2u;
        last[0] = sentinel;
        last[1] = sentinel;
        CHECK_EQ(vs_audio_reference_run(image, image_size, FULL_START, FULL_STEP, FULL_END, full_buttons, pcm,
                                        FULL_FRAMES - 1u, &stats), VS_LIMIT_EXCEEDED);
        CHECK_EQ(last[0], sentinel);
        CHECK_EQ(last[1], sentinel);
    }
    printf("# reference_helper: %" PRIu64 " frames, %" PRIu64 " nonzero, peak %u (short capacity refused)\n",
           stats.frames, stats.nonzero_frames, (unsigned)stats.peak);
    return 1;
}

static int case_reference_helper(void)
{
    int16_t *pcm = alloc_frames(FULL_FRAMES);
    int ok = pcm != NULL && reference_helper_body(pcm);
    free(pcm);
    return ok;
}

/* ---- host_input_order: appkit_host.m's input order against the core's 16-slot input queue ---- */
/* A replica of VSAppKitHost as appkit_audio_smoke drives it (profile 5, policy {1 ms, 1, uneven}):
 * initWithImage creates the instance and reloadImage resets it, loads the image and clearInput sets
 * inputDirty; each pace: callback (skipped once tick >= stopAtTick) first admits a dirty input as
 * {tick, held buttons}, then advances min(65,536, stopAtTick - tick) ticks in chunks 997, 4096, 211,
 * 17 (restarting every callback) with a drain after every advance, then renders every pending frame
 * in requests of at most 512 (the source block's float pull). The first N-a run pre-scheduled the 16
 * Phase 17 events before any callback, so the host's own tick-0 admission was a 17th event
 * (VS_SHARED_INPUT_CAPACITY 16) and failed; the corrected order runs to the schedule start first. */
#define PACE_CALLBACK_TICKS UINT64_C(65536)
#define PACE_CAPTURE_FRAMES UINT64_C(16384) /* the smoke's audioCaptureLimit, 65,536 bytes */
typedef struct {
    vs_instance *m;
    vs_host_audio_sink sink;
    int16_t *ring, *capture, *engine;
    int16_t scratch[2u * SCRATCH_FRAMES];
    uint64_t tick, stop_at, engine_frames, callbacks, frames_ready, frames_not_ready;
    uint32_t held;
    int input_dirty;
} pace_host;
static uint8_t pace_frame[143360]; /* refreshFrame's raw buffer, 320 x 224 RGB555 */

static int pace_open(pace_host *h)
{
    memset(h, 0, sizeof *h);
    h->ring = alloc_frames(VS_HOST_AUDIO_RING_FRAMES);
    h->capture = alloc_frames(PACE_CAPTURE_FRAMES);
    h->engine = alloc_frames(PACE_CAPTURE_FRAMES);
    CHECK(h->ring != NULL && h->capture != NULL && h->engine != NULL);
    vs_video_capability_info cap;
    CHECK_EQ(vs_video_capability(VS_PROFILE_DIRECT_LOAD_AUDIO, &cap), VS_OK);
    CHECK(cap.available && cap.format == VS_VIDEO_FORMAT_RGB555_BE && cap.width == 320 && cap.height == 224);
    CHECK_EQ(vs_instance_create(VS_PROFILE_DIRECT_LOAD_AUDIO, &h->m), VS_OK);
    CHECK_EQ(vs_instance_reset(h->m), VS_OK);
    if (!load_image(h->m)) return 0;
    CHECK_EQ(vs_host_audio_sink_init(&h->sink, h->ring, VS_HOST_AUDIO_RING_FRAMES), VS_OK);
    CHECK_EQ(vs_host_audio_sink_set_capture(&h->sink, h->capture, PACE_CAPTURE_FRAMES), VS_OK);
    h->held = 0;
    h->input_dirty = 1; /* clearInput */
    return 1;
}

static void pace_close(pace_host *h)
{
    vs_instance_destroy(&h->m);
    free(h->ring);
    free(h->capture);
    free(h->engine);
    h->ring = h->capture = h->engine = NULL;
}

/* One pace: callback; *admission receives the host's input admission status (VS_OK when none). */
static int pace_callback(pace_host *h, vs_status *admission)
{
    static const uint64_t chunks[] = {997, 4096, 211, 17};
    float left[VS_HOST_AUDIO_RENDER_MAX_FRAMES], right[VS_HOST_AUDIO_RENDER_MAX_FRAMES];
    size_t index = 0;
    *admission = VS_OK;
    if (h->tick >= h->stop_at) return 1;
    h->callbacks++;
    if (h->input_dirty) {
        vs_input_event event = {h->tick, h->held};
        *admission = vs_instance_schedule_input(h->m, &event, 1);
        if (*admission != VS_OK) return 1; /* the host fails "Input admission failed" */
        h->input_dirty = 0;
    }
    for (uint64_t remaining = h->stop_at - h->tick < PACE_CALLBACK_TICKS ? h->stop_at - h->tick : PACE_CALLBACK_TICKS;
         remaining;) {
        uint64_t limit = chunks[index++ % 4u], n = remaining < limit ? remaining : limit;
        vs_advance_result r;
        memset(&r, 0, sizeof r);
        CHECK_EQ(vs_host_audio_advance(h->m, &h->sink, n, &r, h->scratch, scratch_frames), VS_OK);
        CHECK_EQ(r.consumed_ticks, n);
        CHECK_EQ(r.stop_reason, VS_ADVANCE_STOP_BUDGET_EXHAUSTED);
        CHECK_EQ(r.fault_kind, VS_GUEST_FAULT_NONE);
        h->tick = r.total_ticks;
        remaining -= n;
    }
    for (uint64_t pending = vs_host_audio_pending(&h->sink); pending;) {
        size_t n = (size_t)(pending < VS_HOST_AUDIO_RENDER_MAX_FRAMES ? pending : VS_HOST_AUDIO_RENDER_MAX_FRAMES);
        CHECK_EQ(vs_host_audio_pull_f32(&h->sink, left, right, n), n);
        CHECK(h->engine_frames + n <= PACE_CAPTURE_FRAMES);
        for (size_t k = 0; k < n; ++k) {
            h->engine[2u * (h->engine_frames + k)] = vs_host_audio_s16_from_f32(left[k]);
            h->engine[2u * (h->engine_frames + k) + 1u] = vs_host_audio_s16_from_f32(right[k]);
        }
        h->engine_frames += n;
        pending -= n;
    }
    /* refreshFrame (renderEvery 1): no frame yet, or 320 x 224, stride 640, nonzero id (else the host fails). */
    {
        vs_video_frame_info frame;
        vs_status copied = vs_instance_copy_video_frame(h->m, pace_frame, sizeof pace_frame, &frame);
        if (copied == VS_NOT_READY) {
            h->frames_not_ready++;
        } else {
            CHECK_EQ(copied, VS_OK);
            CHECK(frame.width == 320 && frame.height == 224 && frame.row_stride_bytes == 640 && frame.frame_id != 0);
            h->frames_ready++;
        }
    }
    return 1;
}

/* The smoke's stepTo: stopAtTick = boundary, callbacks until the tick reaches it. */
static int pace_step_to(pace_host *h, uint64_t boundary, vs_status *admission)
{
    h->stop_at = boundary;
    *admission = VS_OK;
    while (h->tick < boundary) {
        uint64_t before = h->tick;
        if (!pace_callback(h, admission)) return 0;
        if (*admission != VS_OK) return 1;
        CHECK(h->tick > before);
    }
    CHECK_EQ(h->tick, boundary);
    return 1;
}

static int host_input_order_body(pace_host *old_order, pace_host *fixed, int16_t *ref)
{
    vs_input_event events[VS_AUDIO_REFERENCE_EVENTS];
    vs_audio_reference_stats stats = {0, 0, 0};
    vs_host_audio_counters c;
    vs_status admission;
    for (unsigned k = 0; k < VS_AUDIO_REFERENCE_EVENTS; ++k) {
        events[k].timestamp = FULL_START + (uint64_t)k * FULL_STEP;
        events[k].buttons = full_buttons[k];
    }
    /* Old order (first N-a run): 16 events before the first callback fill the queue, so the host's
     * own {tick 0, buttons 0} is refused at its first callback, before any advance. */
    if (!pace_open(old_order)) return 0;
    CHECK_EQ(vs_instance_schedule_input(old_order->m, events, VS_AUDIO_REFERENCE_EVENTS), VS_OK);
    if (!pace_step_to(old_order, FULL_START, &admission)) return 0;
    CHECK_EQ(admission, VS_LIMIT_EXCEEDED);
    CHECK_EQ(old_order->tick, 0);
    CHECK_EQ(old_order->callbacks, 1);
    /* Corrected order: the host's tick-0 event is admitted and consumed on the way to boundary 0,
     * then the 16 events are admitted at their exact timestamps (the first at the current tick). */
    if (!pace_open(fixed)) return 0;
    if (!pace_step_to(fixed, FULL_START, &admission)) return 0;
    CHECK_EQ(admission, VS_OK);
    CHECK_EQ(fixed->input_dirty, 0);
    CHECK_EQ(vs_instance_schedule_input(fixed->m, events, VS_AUDIO_REFERENCE_EVENTS), VS_OK);
    for (unsigned k = 1; k <= VS_AUDIO_REFERENCE_EVENTS; ++k) {
        uint64_t boundary = k < VS_AUDIO_REFERENCE_EVENTS ? FULL_START + (uint64_t)k * FULL_STEP : FULL_END;
        if (!pace_step_to(fixed, boundary, &admission)) return 0;
        CHECK_EQ(admission, VS_OK);
    }
    CHECK_EQ(fixed->callbacks, FULL_END / PACE_CALLBACK_TICKS);
    CHECK_EQ(fixed->frames_ready + fixed->frames_not_ready, fixed->callbacks);
    CHECK(fixed->frames_ready > 0);
    /* The extra tick-0 event equals the reset state: the stream is the reference's, byte for byte
     * (reference_helper's stream when it ran first, else computed here). */
    if (full_ref != NULL) {
        memcpy(ref, full_ref, (size_t)FULL_FRAMES * VS_AUDIO_BYTES_PER_FRAME);
        stats.frames = FULL_FRAMES;
    } else {
        CHECK_EQ(vs_audio_reference_run(image, image_size, FULL_START, FULL_STEP, FULL_END, full_buttons, ref,
                                        PACE_CAPTURE_FRAMES, &stats), VS_OK);
        CHECK_EQ(stats.nonzero_frames, 544);
        CHECK_EQ(stats.peak, 16256);
    }
    CHECK_EQ(stats.frames, 10240);
    vs_host_audio_get_counters(&fixed->sink, &c);
    CHECK_EQ(c.produced, stats.frames);
    CHECK_EQ(c.enqueued, c.produced);
    CHECK_EQ(c.pulled, c.produced);
    CHECK_EQ(c.source_frames, c.produced);
    CHECK_EQ(c.captured_frames, c.produced);
    CHECK_EQ(c.core_next_frame_id, c.produced);
    CHECK_EQ(c.overrun_frames, 0);
    CHECK_EQ(c.underrun_frames, 0);
    CHECK_EQ(c.core_not_ready, 0);
    CHECK_EQ(c.pending, 0);
    CHECK_EQ(fixed->engine_frames, stats.frames);
    CHECK_SAME(fixed->capture, ref, stats.frames);
    CHECK_SAME(fixed->engine, ref, stats.frames);
    printf("# host_input_order: old order refused at tick 0 (VS_LIMIT_EXCEEDED); corrected order %" PRIu64
           " callbacks (%" PRIu64 " with a guest frame), %" PRIu64 " frames byte-equal to the reference\n",
           fixed->callbacks, fixed->frames_ready, stats.frames);
    return 1;
}

static int case_host_input_order(void)
{
    pace_host old_order, fixed;
    int16_t *ref = alloc_frames(PACE_CAPTURE_FRAMES);
    memset(&old_order, 0, sizeof old_order);
    memset(&fixed, 0, sizeof fixed);
    int ok = ref != NULL && host_input_order_body(&old_order, &fixed, ref);
    pace_close(&old_order);
    pace_close(&fixed);
    free(ref);
    return ok;
}

/* ---- f32_round_trip: every int16 through v / 32768 and back ---- */
static int case_f32_round_trip(void)
{
    uint64_t mismatches = 0;
    for (int32_t v = INT16_MIN; v <= INT16_MAX; ++v) {
        float f = (float)v / VS_HOST_AUDIO_SCALE;
        if (vs_host_audio_s16_from_f32(f) != v) mismatches++;
    }
    CHECK_EQ(mismatches, 0);
    CHECK_EQ(vs_host_audio_s16_from_f32(1.0f), INT16_MAX);
    CHECK_EQ(vs_host_audio_s16_from_f32(2.0f), INT16_MAX);
    CHECK_EQ((uint16_t)vs_host_audio_s16_from_f32(-1.0f), (uint16_t)INT16_MIN);
    CHECK_EQ((uint16_t)vs_host_audio_s16_from_f32(-2.0f), (uint16_t)INT16_MIN);
    CHECK_EQ(vs_host_audio_s16_from_f32(0.4f / VS_HOST_AUDIO_SCALE), 0);
    CHECK_EQ(vs_host_audio_s16_from_f32(0.6f / VS_HOST_AUDIO_SCALE), 1);
    CHECK_EQ((uint16_t)vs_host_audio_s16_from_f32(-0.6f / VS_HOST_AUDIO_SCALE), (uint16_t)-1);
    return 1;
}

/* ---- scope_text: per-profile status bytes (D-05) ---- */
static int contains_silent(const char *s)
{
    static const char word[] = "silent";
    for (size_t i = 0; s[i] != '\0'; ++i) {
        size_t k = 0;
        while (word[k] != '\0') {
            char c = s[i + k];
            if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
            if (c != word[k]) break;
            k++;
        }
        if (word[k] == '\0') return 1;
    }
    return 0;
}

static int case_scope_text(void)
{
    /* Profiles 3/4: appkit_host.m prepareView label index 5, byte for byte. */
    static const char p34[] = "Silent, direct-loaded guest; firmware and CD boot are outside this route.";
    /* Profile 5: 18-RESEARCH.md B2. */
    static const char offline[] = "Direct-loaded guest with synthetic-timing audio, rendered offline; no speaker "
                                  "output. Firmware and CD boot are outside this route.";
    static const char live[] = "Direct-loaded guest with synthetic-timing audio, played unpaced and best effort "
                               "through the default output device (unqualified); underruns are expected. "
                               "Firmware and CD boot are outside this route.";
    static const char failed[] = "Audio output unavailable; rendering offline with no speaker output. Firmware and "
                                 "CD boot are outside this route.";
    static const vs_host_audio_mode modes[] = {VS_HOST_AUDIO_NONE, VS_HOST_AUDIO_OFFLINE, VS_HOST_AUDIO_LIVE,
                                               VS_HOST_AUDIO_LIVE_FAILED};
    static const vs_profile_id others[] = {(vs_profile_id)0, VS_PROFILE_DIRECT_DIAGNOSTIC,
                                           VS_PROFILE_SHARED_DIAGNOSTIC, (vs_profile_id)7};
    const char *p5[3];
    for (size_t m = 0; m < sizeof modes / sizeof modes[0]; ++m) {
        const char *s3 = vs_host_scope_text(VS_PROFILE_DIRECT_LOAD, modes[m]);
        const char *s4 = vs_host_scope_text(VS_PROFILE_DIRECT_LOAD_GRAPHICS, modes[m]);
        CHECK(s3 != NULL && strcmp(s3, p34) == 0);
        CHECK(s4 != NULL && strcmp(s4, p34) == 0);
        for (size_t o = 0; o < sizeof others / sizeof others[0]; ++o)
            CHECK(vs_host_scope_text(others[o], modes[m]) == NULL);
    }
    CHECK(vs_host_scope_text(VS_PROFILE_DIRECT_LOAD_AUDIO, VS_HOST_AUDIO_NONE) == NULL);
    p5[0] = vs_host_scope_text(VS_PROFILE_DIRECT_LOAD_AUDIO, VS_HOST_AUDIO_OFFLINE);
    p5[1] = vs_host_scope_text(VS_PROFILE_DIRECT_LOAD_AUDIO, VS_HOST_AUDIO_LIVE);
    p5[2] = vs_host_scope_text(VS_PROFILE_DIRECT_LOAD_AUDIO, VS_HOST_AUDIO_LIVE_FAILED);
    CHECK(p5[0] != NULL && strcmp(p5[0], offline) == 0);
    CHECK(p5[1] != NULL && strcmp(p5[1], live) == 0);
    CHECK(p5[2] != NULL && strcmp(p5[2], failed) == 0);
    CHECK(contains_silent(p34)); /* the search finds the word where it is */
    for (size_t k = 0; k < 3; ++k) CHECK(!contains_silent(p5[k]));
    return 1;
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
        {"wrap", case_wrap},
        {"overrun_control", case_overrun_control},
        {"underrun_control", case_underrun_control},
        {"not_ready_retry", case_not_ready_retry},
        {"partitions", case_partitions},
        {"reset_pending", case_reset_pending},
        {"reference_equality", case_reference_equality},
        {"reference_helper", case_reference_helper},
        {"host_input_order", case_host_input_order},
        {"f32_round_trip", case_f32_round_trip},
        {"scope_text", case_scope_text},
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
    free(ref_pcm);
    free(full_ref);
    if (passed) puts("host_audio_sink_contract: PASS");
    return passed ? 0 : 1;
}
