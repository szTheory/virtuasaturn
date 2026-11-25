/* Test-owned profile-5 reference stream and offset comparison (Phase 18 D-03, I10/I11).
 *
 * Pure C17, header-only, static inline: no Objective-C, no allocation, public
 * core API only. tests/appkit_audio_smoke.m uses it as the oracle the AppKit
 * host's capture is compared against, and tests/host_audio_sink_contract.c runs
 * the same code headless (case reference_helper), so this non-AppKit part of
 * the smoke is observed under ASan/UBSan before any native stage.
 *
 * The reference is a fresh profile-5 instance on a regular 4096-tick partition,
 * drained straight through vs_instance_audio_read after every advance; it never
 * passes through the host sink, so equality with the host path is not true by
 * construction.
 */
#ifndef VIRTUASATURN_TESTS_AUDIO_REFERENCE_H
#define VIRTUASATURN_TESTS_AUDIO_REFERENCE_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <virtuasaturn/core.h>

#define VS_AUDIO_REFERENCE_EVENTS 16u
#define VS_AUDIO_REFERENCE_ADVANCE_TICKS UINT64_C(4096)

typedef struct {
    uint64_t frames;
    uint64_t nonzero_frames; /* frames with either channel nonzero */
    uint32_t peak;           /* largest |sample| over both channels */
} vs_audio_reference_stats;

/* Runs the image on the schedule start + k * step (k = 0..15, buttons[k]) to
 * `end` ticks and writes the drained stream to out_pcm (interleaved int16).
 * Every advance is 4096 ticks (the last clipped) and must consume its whole
 * budget without a guest fault; every nonempty drain must continue the frame
 * ids. A drain that would write past cap_frames is VS_LIMIT_EXCEEDED before
 * any byte is written there. The instance is always destroyed; out_stats is
 * written only on VS_OK. */
static inline vs_status vs_audio_reference_run(const uint8_t *image, size_t image_bytes, uint64_t start,
                                               uint64_t step, uint64_t end,
                                               const uint32_t buttons[VS_AUDIO_REFERENCE_EVENTS],
                                               int16_t *out_pcm, uint64_t cap_frames,
                                               vs_audio_reference_stats *out_stats)
{
    int16_t scratch[2u * VS_AUDIO_READ_FRAMES_PER_CALL];
    vs_input_event events[VS_AUDIO_REFERENCE_EVENTS];
    vs_audio_reference_stats stats = {0, 0, 0};
    vs_instance *instance = NULL;
    uint64_t now = 0;
    vs_status status;
    if (image == NULL || image_bytes == 0 || buttons == NULL || out_pcm == NULL || out_stats == NULL ||
        step == 0 || end < start + (uint64_t)(VS_AUDIO_REFERENCE_EVENTS - 1u) * step)
        return VS_INVALID_ARGUMENT;
    for (unsigned k = 0; k < VS_AUDIO_REFERENCE_EVENTS; ++k) {
        events[k].timestamp = start + (uint64_t)k * step;
        events[k].buttons = buttons[k];
    }
    status = vs_instance_create(VS_PROFILE_DIRECT_LOAD_AUDIO, &instance);
    if (status != VS_OK) return status;
    status = vs_instance_load_direct(instance, image, image_bytes, VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                     VS_DIRECT_LOAD_DEFAULT_ADDRESS);
    if (status == VS_OK) status = vs_instance_schedule_input(instance, events, VS_AUDIO_REFERENCE_EVENTS);
    while (status == VS_OK && now < end) {
        vs_advance_result result;
        vs_audio_read_info info = {0, 0};
        uint64_t budget = end - now < VS_AUDIO_REFERENCE_ADVANCE_TICKS ? end - now : VS_AUDIO_REFERENCE_ADVANCE_TICKS;
        memset(&result, 0, sizeof result);
        status = vs_instance_advance(instance, budget, &result);
        if (status != VS_OK) break;
        if (result.consumed_ticks != budget || result.total_ticks != now + budget ||
            result.fault_kind != VS_GUEST_FAULT_NONE) {
            status = VS_INVALID_ARGUMENT;
            break;
        }
        now += budget;
        status = vs_instance_audio_read(instance, scratch, VS_AUDIO_READ_FRAMES_PER_CALL, &info);
        if (status != VS_OK || info.frames == 0) continue;
        if (info.frames > VS_AUDIO_READ_FRAMES_PER_CALL || info.first_frame_id != stats.frames) {
            status = VS_INVALID_ARGUMENT;
            break;
        }
        if (info.frames > cap_frames - stats.frames) {
            status = VS_LIMIT_EXCEEDED;
            break;
        }
        for (uint64_t k = 0; k < info.frames; ++k) {
            int32_t l = scratch[2u * k], r = scratch[2u * k + 1u];
            uint32_t al = (uint32_t)(l < 0 ? -l : l), ar = (uint32_t)(r < 0 ? -r : r);
            if (l != 0 || r != 0) stats.nonzero_frames++;
            if (al > stats.peak) stats.peak = al;
            if (ar > stats.peak) stats.peak = ar;
        }
        memcpy(out_pcm + 2u * (size_t)stats.frames, scratch, (size_t)info.frames * VS_AUDIO_BYTES_PER_FRAME);
        stats.frames += info.frames;
    }
    vs_instance_destroy(&instance);
    if (status == VS_OK) *out_stats = stats;
    return status;
}

/* Compares engine frame i + offset with pulled frame i over their overlap
 * (frames is each buffer's length in stereo frames). out_max_error is the
 * largest |difference| in LSB over both channels and out_mismatch_frames the
 * number of frames that differ at all; no overlap gives 0 and 0. */
static inline void vs_audio_compare_offset(const int16_t *engine, const int16_t *pulled, uint64_t frames,
                                           uint64_t offset, uint32_t *out_max_error,
                                           uint64_t *out_mismatch_frames)
{
    uint32_t max_error = 0;
    uint64_t mismatches = 0;
    if (engine != NULL && pulled != NULL && offset < frames) {
        for (uint64_t i = 0; i + offset < frames; ++i) {
            int32_t dl = (int32_t)engine[2u * (i + offset)] - (int32_t)pulled[2u * i];
            int32_t dr = (int32_t)engine[2u * (i + offset) + 1u] - (int32_t)pulled[2u * i + 1u];
            uint32_t el = (uint32_t)(dl < 0 ? -dl : dl), er = (uint32_t)(dr < 0 ? -dr : dr);
            if (el != 0 || er != 0) mismatches++;
            if (el > max_error) max_error = el;
            if (er > max_error) max_error = er;
        }
    }
    if (out_max_error != NULL) *out_max_error = max_error;
    if (out_mismatch_frames != NULL) *out_mismatch_frames = mismatches;
}

#endif
