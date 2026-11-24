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

/*
 * KYONEX validator checks, one bit each, in evaluation order within a slot
 * (word offset in the comment). They exist for the mutation controls: only the
 * textual-include fault contract sets vs_scsp.test_skip_mask, and a set bit
 * skips exactly that check. A refused check names its word in fault_address.
 */
#define VS_SCSP_CHECK_RESERVED_00 (UINT32_C(1) << 0)   /* +00 bits 15:13 */
#define VS_SCSP_CHECK_SBCTL (UINT32_C(1) << 1)         /* +00 SBCTL nonzero */
#define VS_SCSP_CHECK_SSCTL (UINT32_C(1) << 2)         /* +00 SSCTL nonzero (noise, other sources) */
#define VS_SCSP_CHECK_LPCTL (UINT32_C(1) << 3)         /* +00 LPCTL 2 reverse or 3 alternating */
#define VS_SCSP_CHECK_SA_PARITY (UINT32_C(1) << 4)     /* +02 odd SA on a 16-bit slot */
#define VS_SCSP_CHECK_LOOP_ORDER (UINT32_C(1) << 5)    /* +04 LPCTL 1 with LSA >= LEA */
#define VS_SCSP_CHECK_LEA_ZERO (UINT32_C(1) << 6)      /* +06 LEA 0 */
#define VS_SCSP_CHECK_RANGE (UINT32_C(1) << 7)         /* +06 SA + LEA * bytes > 0x80000 */
#define VS_SCSP_CHECK_EG_08 (UINT32_C(1) << 8)         /* +08 not 0x001F with SDIR 0 */
#define VS_SCSP_CHECK_EG_0A (UINT32_C(1) << 9)         /* +0A not 0x3C1F with SDIR 0 */
#define VS_SCSP_CHECK_RESERVED_0C (UINT32_C(1) << 10)  /* +0C bits 15:10 */
#define VS_SCSP_CHECK_STWINH (UINT32_C(1) << 11)       /* +0C STWINH */
#define VS_SCSP_CHECK_TL_LOW (UINT32_C(1) << 12)       /* +0C TL bits 3:0 with SDIR 0 */
#define VS_SCSP_CHECK_FM (UINT32_C(1) << 13)           /* +0E word nonzero */
#define VS_SCSP_CHECK_RESERVED_10 (UINT32_C(1) << 14)  /* +10 bits 15 or 10 */
#define VS_SCSP_CHECK_OCT_NEGATIVE (UINT32_C(1) << 15) /* +10 OCT 8..15 (-8..-1) */
#define VS_SCSP_CHECK_FNS (UINT32_C(1) << 16)          /* +10 FNS nonzero */
#define VS_SCSP_CHECK_LFO (UINT32_C(1) << 17)          /* +12 word nonzero */
#define VS_SCSP_CHECK_DSP_INPUT (UINT32_C(1) << 18)    /* +14 word nonzero */
#define VS_SCSP_CHECK_DSP_SEND (UINT32_C(1) << 19)     /* +16 EFSDL or EFPAN nonzero */
#define VS_SCSP_CHECK_DIPAN_ODD (UINT32_C(1) << 20)    /* +16 DIPAN bits 3:0 odd, not 0Fh */
#define VS_SCSP_CHECK_ALL ((UINT32_C(1) << 21) - 1U)   /* test-only: every check bit */

/* Playback state; the fields after state are latched from the register file at
 * KYONEX (model policy), so later register writes do not reach a playing slot.
 * lpctl is 1 for a normal loop and 0 otherwise; step is 1 << OCT; shift_l and
 * shift_r are the TL + DISDL + DIPAN attenuation (at most 28), mute_l/mute_r
 * silence a side (DISDL 0 or DIPAN n = 15). */
typedef struct {
    uint32_t state, pos, step;
    uint32_t sa, lsa, lea, lpctl, pcm8;
    uint32_t shift_l, shift_r, mute_l, mute_r;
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
    /* Test-only: set only by the textual-include fault contract, zero in
     * production (no public API writes it) and cleared by vs_scsp_reset, so
     * tests set it after every load or reset. A set VS_SCSP_CHECK_* bit skips
     * exactly that KYONEX check; masked configurations stay memory-safe. */
    uint32_t test_skip_mask;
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
/* Nonzero while any slot is PLAYING, so a sleeping guest keeps ticks flowing
 * (D-13); a looping slot therefore never reports WAITING_FOR_INTERRUPT and
 * hosts bound every advance by its tick budget. */
int vs_scsp_busy(const vs_scsp *s);

/* Nonzero when address lies inside the sound RAM or register window. */
int vs_scsp_in_window(uint32_t address);
/* Guest store inside a window, after the core's alignment check, in literal
 * fault-table order (a misaligned word or long is also refused here as
 * DATA_ALIGNMENT, so any input is memory-safe). Returns VS_GUEST_FAULT_NONE on
 * commit; a refusal sets *fault_address and changes no state. Word stores use
 * the low 16 bits. */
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
