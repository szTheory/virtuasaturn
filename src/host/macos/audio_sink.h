/* Host-side audio sink for the profile-5 stream (Phase 18, D-01/D-03).
 *
 * Pure C17, header-only and host-only: every function is static inline, there
 * is no Objective-C, no allocation and no host clock. The deterministic core
 * is reached only through include/virtuasaturn/core.h.
 *
 * Threads: one producer and one consumer. The producer (the host's main
 * thread) calls init, set_capture, reset, drain and advance. The consumer (a
 * render callback whose thread the audio framework does not specify) calls
 * pull and pull_f32. head is written only by the producer and tail only by the
 * consumer, each with a release store read by the other side with an acquire
 * load. Producer counters are plain integers; consumer counters are atomics so
 * the producer can read them while the consumer runs.
 *
 * Counters (frames unless named otherwise):
 *   produced            frames the core returned to drain
 *   enqueued            frames pushed into the ring
 *   overrun_frames      frames dropped because the ring was full (newest dropped)
 *   core_not_ready      VS_NOT_READY results returned by vs_instance_advance
 *   core_next_frame_id  first_frame_id + frames of the last nonempty drain
 *   pulled              real frames the consumer took from the ring
 *   underrun_frames     zero frames written because the ring ran short
 *   underrun_events     pulls that wrote at least one zero frame
 *   source_frames       every frame a pull wrote, real or zero
 *   captured_frames     real pulled frames copied to the optional capture buffer
 * Identities: produced == enqueued + overrun_frames,
 *             enqueued == pulled + pending, source_frames == pulled + underrun_frames.
 *
 * The 44100 Hz figure is a nominal playback label only (D-04): the core's
 * cadence is a synthetic 512 ticks per frame, and nothing here resamples.
 * The pull-plus-conversion path below, with no audio engine, is a design-time
 * fallback (Phase 18 correction 2); no host selects it at runtime.
 */
#ifndef VIRTUASATURN_HOST_AUDIO_SINK_H
#define VIRTUASATURN_HOST_AUDIO_SINK_H

#include <stdatomic.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <virtuasaturn/core.h>

/* Two core FIFOs (correction 7): one callback's frames plus a full NOT_READY drain fit. */
#define VS_HOST_AUDIO_RING_FRAMES 512u
/* Largest single render request a host issues. */
#define VS_HOST_AUDIO_RENDER_MAX_FRAMES 512u
/* Largest ring init admits. */
#define VS_HOST_AUDIO_RING_MAX_FRAMES 4096u
/* Nominal playback label only (D-04); no pitch or real-time relation is claimed. */
#define VS_HOST_AUDIO_RATE_LABEL_HZ 44100.0
/* int16 <-> float32 scale: v / 32768 and back is exact for every int16 value. */
#define VS_HOST_AUDIO_SCALE 32768.0f

typedef struct {
    int16_t *ring;          /* caller-owned, cap_frames interleaved stereo frames */
    uint32_t cap_frames;
    uint64_t read_frames_per_call; /* from vs_audio_profile_get(5); scratch must hold this many */
    /* producer side (main thread only) */
    uint64_t produced, enqueued, overrun_frames, core_not_ready, core_next_frame_id;
    /* indices: head written by the producer, tail by the consumer */
    _Atomic uint64_t head, tail;
    /* consumer side */
    _Atomic uint64_t pulled, underrun_frames, underrun_events, source_frames;
    /* optional capture of real pulled frames (caller-owned, interleaved) */
    int16_t *capture;
    size_t capture_frames;
    _Atomic uint64_t captured_frames;
} vs_host_audio_sink;

/* A copied view of every counter, for reports and identity checks. */
typedef struct {
    uint64_t produced, enqueued, overrun_frames, core_not_ready, core_next_frame_id;
    uint64_t pulled, underrun_frames, underrun_events, source_frames, captured_frames;
    uint64_t pending;
} vs_host_audio_counters;

static inline void vs_host_audio__zero(vs_host_audio_sink *sink)
{
    sink->produced = sink->enqueued = sink->overrun_frames = 0;
    sink->core_not_ready = sink->core_next_frame_id = 0;
    atomic_store_explicit(&sink->head, 0, memory_order_relaxed);
    atomic_store_explicit(&sink->tail, 0, memory_order_relaxed);
    atomic_store_explicit(&sink->pulled, 0, memory_order_relaxed);
    atomic_store_explicit(&sink->underrun_frames, 0, memory_order_relaxed);
    atomic_store_explicit(&sink->underrun_events, 0, memory_order_relaxed);
    atomic_store_explicit(&sink->source_frames, 0, memory_order_relaxed);
    atomic_store_explicit(&sink->captured_frames, 0, memory_order_relaxed);
}

/* Binds a caller-owned ring of cap_frames stereo frames (1..4096) and zeroes
 * every counter and index. No capture buffer is set. */
static inline vs_status vs_host_audio_sink_init(vs_host_audio_sink *sink, int16_t *ring, uint32_t cap_frames)
{
    vs_audio_profile_info info;
    vs_status status;
    if (sink == NULL || ring == NULL || cap_frames == 0 || cap_frames > VS_HOST_AUDIO_RING_MAX_FRAMES)
        return VS_INVALID_ARGUMENT;
    status = vs_audio_profile_get(VS_PROFILE_DIRECT_LOAD_AUDIO, &info);
    if (status != VS_OK) return status;
    if (info.read_frames_per_call == 0) return VS_UNSUPPORTED;
    sink->ring = ring;
    sink->cap_frames = cap_frames;
    sink->read_frames_per_call = info.read_frames_per_call;
    sink->capture = NULL;
    sink->capture_frames = 0;
    atomic_init(&sink->head, 0);
    atomic_init(&sink->tail, 0);
    atomic_init(&sink->pulled, 0);
    atomic_init(&sink->underrun_frames, 0);
    atomic_init(&sink->underrun_events, 0);
    atomic_init(&sink->source_frames, 0);
    atomic_init(&sink->captured_frames, 0);
    vs_host_audio__zero(sink);
    return VS_OK;
}

/* Sets (or clears, with NULL and 0) the capture buffer and zeroes captured_frames.
 * Valid only while no consumer runs. */
static inline vs_status vs_host_audio_sink_set_capture(vs_host_audio_sink *sink, int16_t *buffer, size_t frames)
{
    if (sink == NULL || (buffer == NULL) != (frames == 0)) return VS_INVALID_ARGUMENT;
    sink->capture = buffer;
    sink->capture_frames = frames;
    atomic_store_explicit(&sink->captured_frames, 0, memory_order_relaxed);
    return VS_OK;
}

/* Zeroes every counter and index; pending frames are discarded. The ring and
 * capture bindings are kept. Valid only while no consumer runs. */
static inline void vs_host_audio_sink_reset(vs_host_audio_sink *sink)
{
    if (sink != NULL) vs_host_audio__zero(sink);
}

/* Frames in the ring: head minus tail. Callable from either side. */
static inline uint64_t vs_host_audio_pending(vs_host_audio_sink *sink)
{
    uint64_t head, tail;
    if (sink == NULL) return 0;
    head = atomic_load_explicit(&sink->head, memory_order_acquire);
    tail = atomic_load_explicit(&sink->tail, memory_order_acquire);
    return head - tail;
}

static inline void vs_host_audio_get_counters(vs_host_audio_sink *sink, vs_host_audio_counters *out)
{
    if (sink == NULL || out == NULL) return;
    out->produced = sink->produced;
    out->enqueued = sink->enqueued;
    out->overrun_frames = sink->overrun_frames;
    out->core_not_ready = sink->core_not_ready;
    out->core_next_frame_id = sink->core_next_frame_id;
    out->pulled = atomic_load_explicit(&sink->pulled, memory_order_relaxed);
    out->underrun_frames = atomic_load_explicit(&sink->underrun_frames, memory_order_relaxed);
    out->underrun_events = atomic_load_explicit(&sink->underrun_events, memory_order_relaxed);
    out->source_frames = atomic_load_explicit(&sink->source_frames, memory_order_relaxed);
    out->captured_frames = atomic_load_explicit(&sink->captured_frames, memory_order_relaxed);
    out->pending = vs_host_audio_pending(sink);
}

/* One consuming read of the core FIFO into scratch, then push into the ring
 * until it is full; the remainder counts as overrun (newest frames dropped).
 * Scratch below read_frames_per_call is VS_LIMIT_EXCEEDED before the core is
 * touched. A core refusal is returned unchanged with no counter moved.
 * Producer side only. */
static inline vs_status vs_host_audio_drain(vs_instance *instance, vs_host_audio_sink *sink, int16_t *scratch,
                                            size_t scratch_frames, uint64_t *out_frames)
{
    vs_audio_read_info info = {0, 0};
    vs_status status;
    uint64_t head, tail, room, push;
    if (instance == NULL || sink == NULL || scratch == NULL || out_frames == NULL || sink->ring == NULL)
        return VS_INVALID_ARGUMENT;
    if ((uint64_t)scratch_frames < sink->read_frames_per_call) return VS_LIMIT_EXCEEDED;
    status = vs_instance_audio_read(instance, scratch, scratch_frames, &info);
    if (status != VS_OK) return status;
    if (info.frames > (uint64_t)scratch_frames) return VS_LIMIT_EXCEEDED; /* the core never does this */
    head = atomic_load_explicit(&sink->head, memory_order_relaxed);
    tail = atomic_load_explicit(&sink->tail, memory_order_acquire);
    room = (uint64_t)sink->cap_frames - (head - tail);
    push = info.frames < room ? info.frames : room;
    for (uint64_t k = 0; k < push; ++k) {
        size_t slot = (size_t)((head + k) % sink->cap_frames);
        sink->ring[2u * slot] = scratch[2u * k];
        sink->ring[2u * slot + 1u] = scratch[2u * k + 1u];
    }
    sink->produced += info.frames;
    sink->enqueued += push;
    sink->overrun_frames += info.frames - push;
    if (info.frames > 0) sink->core_next_frame_id = info.first_frame_id + info.frames;
    atomic_store_explicit(&sink->head, head + push, memory_order_release);
    *out_frames = info.frames;
    return VS_OK;
}

/* The drain an advance uses; vs_host_audio_drain in every host. The hook
 * exists so the contract can prove the refused-retry branch with a drain that
 * frees nothing (a real drain always empties the core FIFO). */
typedef vs_status (*vs_host_audio_drain_fn)(vs_instance *instance, vs_host_audio_sink *sink, int16_t *scratch,
                                            size_t scratch_frames, uint64_t *out_frames);

/* vs_instance_advance followed by one drain. On VS_NOT_READY (the core FIFO
 * could overflow; nothing was mutated) it drains once, retries the same budget
 * once and returns VS_NOT_READY if the core still refuses; the host turns that
 * into a stall failure. core_not_ready counts every refusal, so a refused retry
 * adds two. Any other refusal is returned without a drain. Producer side only. */
static inline vs_status vs_host_audio_advance_with_drain(vs_instance *instance, vs_host_audio_sink *sink,
                                                         uint64_t ticks, vs_advance_result *result,
                                                         int16_t *scratch, size_t scratch_frames,
                                                         vs_host_audio_drain_fn drain)
{
    uint64_t frames = 0;
    vs_status status;
    if (instance == NULL || sink == NULL || result == NULL || scratch == NULL || drain == NULL)
        return VS_INVALID_ARGUMENT;
    if ((uint64_t)scratch_frames < sink->read_frames_per_call) return VS_LIMIT_EXCEEDED;
    status = vs_instance_advance(instance, ticks, result);
    if (status == VS_NOT_READY) {
        sink->core_not_ready++;
        status = drain(instance, sink, scratch, scratch_frames, &frames);
        if (status != VS_OK) return status;
        status = vs_instance_advance(instance, ticks, result);
        if (status == VS_NOT_READY) {
            sink->core_not_ready++;
            return VS_NOT_READY;
        }
    }
    if (status != VS_OK) return status;
    return drain(instance, sink, scratch, scratch_frames, &frames);
}

static inline vs_status vs_host_audio_advance(vs_instance *instance, vs_host_audio_sink *sink, uint64_t ticks,
                                              vs_advance_result *result, int16_t *scratch, size_t scratch_frames)
{
    return vs_host_audio_advance_with_drain(instance, sink, ticks, result, scratch, scratch_frames,
                                            vs_host_audio_drain);
}

/* Consumer body shared by pull and pull_f32: copies up to `frames` real frames
 * out of the ring (interleaved int16 into s16, or planar float into left/right),
 * zero-fills the shortfall, updates the consumer counters and the capture,
 * and returns the real count. */
static inline size_t vs_host_audio__take(vs_host_audio_sink *sink, int16_t *s16, float *left, float *right,
                                         size_t frames)
{
    uint64_t tail, head, avail, captured;
    size_t real, shortfall;
    tail = atomic_load_explicit(&sink->tail, memory_order_relaxed);
    head = atomic_load_explicit(&sink->head, memory_order_acquire);
    avail = head - tail;
    real = (uint64_t)frames < avail ? frames : (size_t)avail;
    shortfall = frames - real;
    captured = atomic_load_explicit(&sink->captured_frames, memory_order_relaxed);
    for (size_t k = 0; k < real; ++k) {
        size_t slot = (size_t)((tail + k) % sink->cap_frames);
        int16_t l = sink->ring[2u * slot], r = sink->ring[2u * slot + 1u];
        if (s16 != NULL) {
            s16[2u * k] = l;
            s16[2u * k + 1u] = r;
        } else {
            left[k] = (float)l / VS_HOST_AUDIO_SCALE;
            right[k] = (float)r / VS_HOST_AUDIO_SCALE;
        }
        if (sink->capture != NULL && captured < (uint64_t)sink->capture_frames) {
            sink->capture[2u * (size_t)captured] = l;
            sink->capture[2u * (size_t)captured + 1u] = r;
            captured++;
        }
    }
    if (shortfall > 0) {
        if (s16 != NULL) {
            memset(s16 + 2u * real, 0, shortfall * 2u * sizeof *s16);
        } else {
            for (size_t k = real; k < frames; ++k) left[k] = right[k] = 0.0f;
        }
    }
    atomic_store_explicit(&sink->tail, tail + real, memory_order_release);
    atomic_store_explicit(&sink->captured_frames, captured, memory_order_relaxed);
    atomic_fetch_add_explicit(&sink->pulled, (uint64_t)real, memory_order_relaxed);
    atomic_fetch_add_explicit(&sink->source_frames, (uint64_t)frames, memory_order_relaxed);
    if (shortfall > 0) {
        atomic_fetch_add_explicit(&sink->underrun_frames, (uint64_t)shortfall, memory_order_relaxed);
        atomic_fetch_add_explicit(&sink->underrun_events, 1, memory_order_relaxed);
    }
    return real;
}

/* Writes exactly `frames` interleaved stereo frames to dst: real frames first,
 * then zeros. Returns the real count. A NULL sink or dst (with frames > 0)
 * writes nothing and returns 0. Consumer side only. */
static inline size_t vs_host_audio_pull(vs_host_audio_sink *sink, int16_t *dst, size_t frames)
{
    if (sink == NULL || sink->ring == NULL || frames == 0 || dst == NULL) return 0;
    return vs_host_audio__take(sink, dst, NULL, NULL, frames);
}

/* As vs_host_audio_pull, into two planar float buffers scaled by 1/32768
 * (the body an audio engine's source callback calls; C only). */
static inline size_t vs_host_audio_pull_f32(vs_host_audio_sink *sink, float *left, float *right, size_t frames)
{
    if (sink == NULL || sink->ring == NULL || frames == 0 || left == NULL || right == NULL) return 0;
    return vs_host_audio__take(sink, NULL, left, right, frames);
}

/* float32 -> int16: multiply by 32768, round to nearest (half away from zero),
 * clamp to [-32768, 32767]; NaN gives 0. Exact inverse of v / 32768. */
static inline int16_t vs_host_audio_s16_from_f32(float x)
{
    double d = (double)(x * VS_HOST_AUDIO_SCALE);
    if (d != d) return 0;
    if (d >= 32767.0) return INT16_MAX;
    if (d <= -32768.0) return INT16_MIN;
    return (int16_t)(d >= 0.0 ? (long)(d + 0.5) : -(long)(-d + 0.5));
}

/* What the host's audio path is doing, for the status text. */
typedef enum {
    VS_HOST_AUDIO_NONE = 0,   /* no audio path (profiles 3 and 4) */
    VS_HOST_AUDIO_OFFLINE,    /* offline render, no speaker output (default and all automation) */
    VS_HOST_AUDIO_LIVE,       /* owner-requested live output is running */
    VS_HOST_AUDIO_LIVE_FAILED /* live output was requested but did not start */
} vs_host_audio_mode;

/* The host's scope line (label index 5) per profile and mode (D-05). Profiles
 * 3 and 4 get their existing bytes in any mode; profile 5 gets one string per
 * audio mode, none with the word for no audio; anything else is NULL. The
 * strings are pinned headless by host_audio_sink_contract. */
static inline const char *vs_host_scope_text(vs_profile_id profile, vs_host_audio_mode mode)
{
    if (profile == VS_PROFILE_DIRECT_LOAD || profile == VS_PROFILE_DIRECT_LOAD_GRAPHICS)
        return "Silent, direct-loaded guest; firmware and CD boot are outside this route.";
    if (profile != VS_PROFILE_DIRECT_LOAD_AUDIO) return NULL;
    switch (mode) {
    case VS_HOST_AUDIO_OFFLINE:
        return "Direct-loaded guest with synthetic-timing audio, rendered offline; no speaker output. Firmware and CD boot are outside this route.";
    case VS_HOST_AUDIO_LIVE:
        return "Direct-loaded guest with synthetic-timing audio, played unpaced and best effort through the default output device (unqualified); underruns are expected. Firmware and CD boot are outside this route.";
    case VS_HOST_AUDIO_LIVE_FAILED:
        return "Audio output unavailable; rendering offline with no speaker output. Firmware and CD boot are outside this route.";
    case VS_HOST_AUDIO_NONE:
    default:
        return NULL;
    }
}

#endif
