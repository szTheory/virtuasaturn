#ifndef VIRTUASATURN_SCSP_H
#define VIRTUASATURN_SCSP_H

/* Private SCSP seam for profile 5; not installed. */
#include <stdint.h>

#include "virtuasaturn/core.h"

/*
 * Synthetic frame clock (one frame per VS_AUDIO_TICKS_PER_FRAME consumed ticks),
 * the sub-frame tick carry and a ring FIFO of interleaved left/right frames.
 * produced counts frames since reset or load; count never exceeds the FIFO
 * because vs_instance_advance admits only requests that fit.
 */
typedef struct {
    int16_t fifo[VS_AUDIO_FIFO_FRAMES][VS_AUDIO_CHANNELS];
    uint32_t head, count, carry;
    uint64_t produced;
} vs_scsp;

void scsp_reset(vs_scsp *s);
/* One call per consumed tick, after that tick's CPU, SMPC and graphics work. */
void scsp_tick(vs_scsp *s);
int scsp_would_overflow(const vs_scsp *s, uint64_t tick_budget);
uint32_t scsp_pending(const vs_scsp *s);
uint64_t scsp_first_frame_id(const vs_scsp *s);
/* Copies every pending frame in order as interleaved int16 L,R and empties the FIFO. */
void scsp_drain(vs_scsp *s, int16_t *destination);
/* Phase 16 seam: nonzero while slots must keep ticks flowing. Always 0 for now. */
int scsp_busy(const vs_scsp *s);

#endif
