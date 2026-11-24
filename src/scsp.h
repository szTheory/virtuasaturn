#ifndef VIRTUASATURN_SCSP_H
#define VIRTUASATURN_SCSP_H

/* Private SCSP seam for profile 5; this header is not installed. The functions
 * still have external linkage in the installed archive, so they carry the
 * project's vs_scsp_ prefix; they are not public API. */
#include <stdint.h>

#include "virtuasaturn/core.h"

/*
 * Synthetic frame clock (one frame per VS_AUDIO_TICKS_PER_FRAME consumed ticks),
 * the sub-frame tick carry and a linear FIFO of interleaved left/right frames,
 * held from index 0 because every drain empties it. produced counts frames
 * since reset or load; count never exceeds the FIFO because vs_instance_advance
 * admits only requests that fit.
 */
typedef struct {
    int16_t fifo[VS_AUDIO_FIFO_FRAMES][VS_AUDIO_CHANNELS];
    uint32_t count, carry;
    uint64_t produced;
} vs_scsp;

void vs_scsp_reset(vs_scsp *s);
/* One call per consumed tick, after that tick's CPU, SMPC and graphics work. */
void vs_scsp_tick(vs_scsp *s);
int vs_scsp_would_overflow(const vs_scsp *s, uint64_t tick_budget);
uint32_t vs_scsp_pending(const vs_scsp *s);
uint64_t vs_scsp_first_frame_id(const vs_scsp *s);
/* Copies every pending frame in order as interleaved int16 L,R and empties the FIFO. */
void vs_scsp_drain(vs_scsp *s, int16_t *destination);
/* Phase 16 seam: nonzero while slots must keep ticks flowing. Always 0 for now. */
int vs_scsp_busy(const vs_scsp *s);

#endif
