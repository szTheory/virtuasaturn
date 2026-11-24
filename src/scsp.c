#include "scsp.h"

#include <string.h>

/* Every file-scope static here carries the scsp_ prefix: three tests include
 * this file textually beside core.c. External functions carry vs_scsp_ because
 * they land in the installed archive. Integer-only; no allocation. */

#define SCSP_FIFO_FRAMES ((uint32_t)VS_AUDIO_FIFO_FRAMES)

/* Phase 15 render seam: every frame is idle silence until slot playback exists. */
static void scsp_push_idle(vs_scsp *s)
{
    /* Unreachable while vs_instance_advance's preflight is the only route here;
     * the bound keeps the linear index in range and count within one read call. */
    if (s->count >= SCSP_FIFO_FRAMES) return;
    s->fifo[s->count][0] = 0;
    s->fifo[s->count][1] = 0;
    ++s->count;
    ++s->produced;
}

void vs_scsp_reset(vs_scsp *s)
{
    (void)memset(s, 0, sizeof(*s));
}

void vs_scsp_tick(vs_scsp *s)
{
    if (++s->carry < VS_AUDIO_TICKS_PER_FRAME) return;
    s->carry = 0;
    scsp_push_idle(s);
}

int vs_scsp_would_overflow(const vs_scsp *s, uint64_t tick_budget)
{
    /* tick_budget is already validated <= VS_DIRECT_LOAD_TICKS_PER_CALL. */
    return (uint64_t)s->count + ((uint64_t)s->carry + tick_budget) / VS_AUDIO_TICKS_PER_FRAME >
           VS_AUDIO_FIFO_FRAMES;
}

uint32_t vs_scsp_pending(const vs_scsp *s)
{
    return s->count;
}

uint64_t vs_scsp_first_frame_id(const vs_scsp *s)
{
    return s->produced - s->count;
}

void vs_scsp_drain(vs_scsp *s, int16_t *destination)
{
    for (uint32_t i = 0; i < s->count; ++i) {
        destination[2U * i] = s->fifo[i][0];
        destination[2U * i + 1U] = s->fifo[i][1];
    }
    s->count = 0;
}

int vs_scsp_busy(const vs_scsp *s)
{
    (void)s;
    return 0;
}
