#ifndef VIRTUASATURN_SCSP_H
#define VIRTUASATURN_SCSP_H

/* Private SCSP seam for profile 5; this header is not installed. The functions
 * still have external linkage in the installed archive, so they carry the
 * project's vs_scsp_ prefix; they are not public API. */
#include <stddef.h>
#include <stdint.h>

#include "virtuasaturn/core.h"

/* Guest windows: 512 KiB sound RAM and the register file. Each slot owns a
 * 0x20-byte stride whose words +00..+16 are registers and +18..+1E are holes;
 * the common words start at +400. */
#define VS_SCSP_RAM_BASE UINT32_C(0x25a00000)
#define VS_SCSP_RAM_BYTES UINT32_C(0x80000)
#define VS_SCSP_REG_BASE UINT32_C(0x25b00000)
#define VS_SCSP_REG_BYTES UINT32_C(0xee4)
#define VS_SCSP_SLOTS 32U
#define VS_SCSP_SLOT_WORDS 12U
#define VS_SCSP_COMMON UINT32_C(0x400)

enum { VS_SCSP_IDLE = 0, VS_SCSP_PLAYING = 1, VS_SCSP_ENDED = 2 };

/* Playback state; the fields after state are latched from the register file at
 * KYONEX (model policy), so later register writes do not reach a playing slot. */
typedef struct {
    uint32_t state, pos, step;
    uint32_t sa, lsa, lea, lpctl, pcm8;
} vs_scsp_slot;

/*
 * Synthetic frame clock (one frame per VS_AUDIO_TICKS_PER_FRAME consumed ticks),
 * the sub-frame tick carry and a linear FIFO of interleaved left/right frames,
 * held from index 0 because every drain empties it. produced counts frames
 * since reset or load; count never exceeds the FIFO because vs_instance_advance
 * admits only requests that fit. ram is big-endian sound RAM; slot_reg holds the
 * raw guest words (the KYONEX bit is never stored); initialized is set by the
 * 0x0200 write to +400 and mvol is 0 or 15.
 */
typedef struct {
    int16_t fifo[VS_AUDIO_FIFO_FRAMES][VS_AUDIO_CHANNELS];
    uint32_t count, carry;
    uint64_t produced;
    uint8_t ram[VS_SCSP_RAM_BYTES];
    uint16_t slot_reg[VS_SCSP_SLOTS][VS_SCSP_SLOT_WORDS];
    uint32_t initialized, mvol;
    vs_scsp_slot slot[VS_SCSP_SLOTS];
} vs_scsp;

void vs_scsp_reset(vs_scsp *s);
/* One call per consumed tick, after that tick's CPU, SMPC and graphics work.
 * The 512th tick of each frame renders it from the playing slots. */
void vs_scsp_tick(vs_scsp *s);
int vs_scsp_would_overflow(const vs_scsp *s, uint64_t tick_budget);
uint32_t vs_scsp_pending(const vs_scsp *s);
uint64_t vs_scsp_first_frame_id(const vs_scsp *s);
/* Copies every pending frame in order as interleaved int16 L,R and empties the FIFO. */
void vs_scsp_drain(vs_scsp *s, int16_t *destination);
/* Phase 16 seam: nonzero while slots must keep ticks flowing. Always 0 for now. */
int vs_scsp_busy(const vs_scsp *s);

/* Nonzero when address lies inside the sound RAM or register window. */
int vs_scsp_in_window(uint32_t address);
/* Guest store inside a window, after the core's alignment check, in literal
 * fault-table order. Returns VS_GUEST_FAULT_NONE on commit; a refusal sets
 * *fault_address and changes no state. Word stores use the low 16 bits. */
vs_guest_fault_kind vs_scsp_write16(vs_scsp *s, uint32_t address, size_t size, uint32_t value,
                                    uint32_t *fault_address);
/* Guest load inside a window: the same fault order, then the guest view (RAM
 * big-endian, slot words as stored, write-only and unmodeled words 0). */
vs_guest_fault_kind vs_scsp_read16(const vs_scsp *s, uint32_t address, size_t size, uint16_t *value,
                                   uint32_t *fault_address);
/* Host view for vs_instance_read_memory: any alignment, no init gate, the guest
 * view of the register file. 1 when the span lies wholly inside one window;
 * 0 otherwise, with nothing written. */
int vs_scsp_peek(const vs_scsp *s, uint32_t address, uint8_t *destination, size_t size);

#endif
