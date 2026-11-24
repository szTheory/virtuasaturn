#include "scsp.h"

#include <string.h>

/* Every file-scope static here carries the scsp_ prefix: three tests include
 * this file textually beside core.c. External functions carry vs_scsp_ because
 * they land in the installed archive. Integer-only; no allocation. */

#define SCSP_FIFO_FRAMES ((uint32_t)VS_AUDIO_FIFO_FRAMES)
#define SCSP_STRIDE UINT32_C(0x20)
#define SCSP_RAM_MASK (VS_SCSP_RAM_BYTES - 1U)
#define SCSP_KYONEX UINT16_C(0x1000)
#define SCSP_KYONB UINT16_C(0x0800)
#define SCSP_INIT_WORD UINT16_C(0x0200)
#define SCSP_MVOL_FULL UINT16_C(0x020f)

static vs_guest_fault_kind scsp_refuse(uint32_t *fault_address, uint32_t address,
                                       vs_guest_fault_kind kind)
{
    *fault_address = address;
    return kind;
}

static uint32_t scsp_slot_sa(const uint16_t *reg)
{
    return ((uint32_t)(reg[0] & 0x000fU) << 16) | reg[1];
}

static uint32_t scsp_pcm8(const uint16_t *reg) { return (reg[0] >> 4) & 1U; }
static uint32_t scsp_lpctl(const uint16_t *reg) { return (reg[0] >> 5) & 3U; }
static uint32_t scsp_sdir(const uint16_t *reg) { return (reg[6] >> 8) & 1U; }

/* Validator predicates: nonzero when the word violates the admitted subset. */
static int scsp_bad_reserved_00(const uint16_t *r) { return (r[0] & 0xe000U) != 0U; }
static int scsp_bad_sbctl(const uint16_t *r) { return (r[0] & 0x0600U) != 0U; }
static int scsp_bad_ssctl(const uint16_t *r) { return (r[0] & 0x0180U) != 0U; }
static int scsp_bad_lpctl(const uint16_t *r) { return scsp_lpctl(r) >= 2U; }
static int scsp_bad_sa_parity(const uint16_t *r) { return !scsp_pcm8(r) && (scsp_slot_sa(r) & 1U); }
static int scsp_bad_loop_order(const uint16_t *r) { return scsp_lpctl(r) == 1U && r[2] >= r[3]; }
static int scsp_bad_lea_zero(const uint16_t *r) { return r[3] == 0U; }
static int scsp_bad_range(const uint16_t *r)
{
    return scsp_slot_sa(r) + (uint32_t)r[3] * (scsp_pcm8(r) ? 1U : 2U) > VS_SCSP_RAM_BYTES;
}
static int scsp_bad_eg_08(const uint16_t *r) { return !scsp_sdir(r) && r[4] != 0x001fU; }
static int scsp_bad_eg_0a(const uint16_t *r) { return !scsp_sdir(r) && r[5] != 0x3c1fU; }
static int scsp_bad_reserved_0c(const uint16_t *r) { return (r[6] & 0xfc00U) != 0U; }
static int scsp_bad_stwinh(const uint16_t *r) { return (r[6] & 0x0200U) != 0U; }
static int scsp_bad_tl_low(const uint16_t *r) { return !scsp_sdir(r) && (r[6] & 0x000fU) != 0U; }
static int scsp_bad_fm(const uint16_t *r) { return r[7] != 0U; }
static int scsp_bad_reserved_10(const uint16_t *r) { return (r[8] & 0x8400U) != 0U; }
static int scsp_bad_oct_negative(const uint16_t *r) { return (r[8] & 0x4000U) != 0U; }
static int scsp_bad_fns(const uint16_t *r) { return (r[8] & 0x03ffU) != 0U; }
static int scsp_bad_lfo(const uint16_t *r) { return r[9] != 0U; }
static int scsp_bad_dsp_input(const uint16_t *r) { return r[10] != 0U; }
static int scsp_bad_dsp_send(const uint16_t *r) { return (r[11] & 0x00ffU) != 0U; }
static int scsp_bad_dipan_odd(const uint16_t *r)
{
    const uint32_t n = ((uint32_t)r[11] >> 8) & 0x0fU;
    return (n & 1U) && n != 0x0fU;
}

typedef struct {
    uint32_t offset, check;
    int (*bad)(const uint16_t *reg);
} scsp_rule;

/* The complete KYONEX validator in evaluation order (word, then check); the
 * first rule that fails names its word. */
static const scsp_rule scsp_rules[] = {
    {0x00, VS_SCSP_CHECK_RESERVED_00, scsp_bad_reserved_00},
    {0x00, VS_SCSP_CHECK_SBCTL, scsp_bad_sbctl},
    {0x00, VS_SCSP_CHECK_SSCTL, scsp_bad_ssctl},
    {0x00, VS_SCSP_CHECK_LPCTL, scsp_bad_lpctl},
    {0x02, VS_SCSP_CHECK_SA_PARITY, scsp_bad_sa_parity},
    {0x04, VS_SCSP_CHECK_LOOP_ORDER, scsp_bad_loop_order},
    {0x06, VS_SCSP_CHECK_LEA_ZERO, scsp_bad_lea_zero},
    {0x06, VS_SCSP_CHECK_RANGE, scsp_bad_range},
    {0x08, VS_SCSP_CHECK_EG_08, scsp_bad_eg_08},
    {0x0a, VS_SCSP_CHECK_EG_0A, scsp_bad_eg_0a},
    {0x0c, VS_SCSP_CHECK_RESERVED_0C, scsp_bad_reserved_0c},
    {0x0c, VS_SCSP_CHECK_STWINH, scsp_bad_stwinh},
    {0x0c, VS_SCSP_CHECK_TL_LOW, scsp_bad_tl_low},
    {0x0e, VS_SCSP_CHECK_FM, scsp_bad_fm},
    {0x10, VS_SCSP_CHECK_RESERVED_10, scsp_bad_reserved_10},
    {0x10, VS_SCSP_CHECK_OCT_NEGATIVE, scsp_bad_oct_negative},
    {0x10, VS_SCSP_CHECK_FNS, scsp_bad_fns},
    {0x12, VS_SCSP_CHECK_LFO, scsp_bad_lfo},
    {0x14, VS_SCSP_CHECK_DSP_INPUT, scsp_bad_dsp_input},
    {0x16, VS_SCSP_CHECK_DSP_SEND, scsp_bad_dsp_send},
    {0x16, VS_SCSP_CHECK_DIPAN_ODD, scsp_bad_dipan_odd},
};

/* Offset of the word named by the first failing unmasked check of a slot
 * KYONEX would start, or SCSP_STRIDE when the slot passes. */
static uint32_t scsp_offender(const uint16_t *reg, uint32_t skip_mask)
{
    for (size_t i = 0; i < sizeof scsp_rules / sizeof scsp_rules[0]; ++i)
        if (!(skip_mask & scsp_rules[i].check) && scsp_rules[i].bad(reg)) return scsp_rules[i].offset;
    return SCSP_STRIDE;
}

/* Latches a started slot. Defined for every word, including configurations
 * admitted only by a test skip mask: LPCTL 2/3 latch as loop-off, OCT 8..15 as
 * step 1, FNS and TL bits 3:0 are ignored and odd DIPAN n shifts by n >> 1.
 * tl_shift = SDIR ? 0 : TL >> 4; DISDL 0 mutes both sides (shift 0, so no
 * shift exceeds 15 + 6 + 7 = 28); DIPAN bit 4 = 0 attenuates left, 1 right; n
 * = 15 mutes that side. */
static vs_scsp_slot scsp_latch(const uint16_t *reg)
{
    const uint32_t oct = ((uint32_t)reg[8] >> 11) & 0x0fU, disdl = (uint32_t)reg[11] >> 13;
    const uint32_t dipan = ((uint32_t)reg[11] >> 8) & 0x1fU, n = dipan & 0x0fU, right = dipan >> 4;
    const uint32_t base = (scsp_sdir(reg) ? 0U : ((uint32_t)reg[6] & 0xffU) >> 4) +
                          (disdl == 0U ? 0U : 7U - disdl);
    return (vs_scsp_slot){
        .state = VS_SCSP_PLAYING, .pos = 0, .step = oct < 8U ? UINT32_C(1) << oct : 1U,
        .sa = scsp_slot_sa(reg), .lsa = reg[2], .lea = reg[3],
        .lpctl = scsp_lpctl(reg) == 1U, .pcm8 = scsp_pcm8(reg),
        .shift_l = base + (right ? 0U : n >> 1), .shift_r = base + (right ? n >> 1 : 0U),
        .mute_l = disdl == 0U || (!right && n == 0x0fU), .mute_r = disdl == 0U || (right && n == 0x0fU),
    };
}

/* KYONEX acts on every slot by its stored KYONB (D-07, narrowed): IDLE keyed
 * slots start at index 0; PLAYING and ENDED keyed slots are unchanged (a
 * loop-off slot that ended restarts only after a key-off KYONEX); unkeyed slots
 * become IDLE. Every slot it would start is validated, ascending slot then word
 * order, before any change, so a refusal applies nothing (all-or-nothing). */
static vs_guest_fault_kind scsp_kyonex(vs_scsp *s, uint32_t *fault_address)
{
    for (uint32_t i = 0; i < VS_SCSP_SLOTS; ++i) {
        const uint16_t *reg = s->slot_reg[i];
        if (!(reg[0] & SCSP_KYONB) || s->slot[i].state != VS_SCSP_IDLE) continue;
        const uint32_t word = scsp_offender(reg, s->test_skip_mask);
        if (word != SCSP_STRIDE)
            return scsp_refuse(fault_address, VS_SCSP_REG_BASE + i * SCSP_STRIDE + word,
                               VS_GUEST_FAULT_AUDIO_UNSUPPORTED);
    }
    for (uint32_t i = 0; i < VS_SCSP_SLOTS; ++i) {
        const uint16_t *reg = s->slot_reg[i];
        vs_scsp_slot *slot = &s->slot[i];
        if (!(reg[0] & SCSP_KYONB)) *slot = (vs_scsp_slot){0};
        else if (slot->state == VS_SCSP_IDLE) *slot = scsp_latch(reg);
    }
    return VS_GUEST_FAULT_NONE;
}

/* Every RAM index is masked, so no slot configuration can read out of bounds. */
static int32_t scsp_sample(const vs_scsp *s, const vs_scsp_slot *slot)
{
    if (slot->pcm8) {
        const uint32_t b = s->ram[(slot->sa + slot->pos) & SCSP_RAM_MASK];
        return ((int32_t)b - (int32_t)((b & 0x80U) << 1)) * 256;
    }
    const uint32_t at = slot->sa + 2U * slot->pos;
    const uint32_t w = ((uint32_t)s->ram[at & SCSP_RAM_MASK] << 8) | s->ram[(at + 1U) & SCSP_RAM_MASK];
    return (int32_t)w - (int32_t)((w & 0x8000U) << 1);
}

/* Normal loop wraps by exact modular arithmetic; lsa >= lea plays as loop-off,
 * which ends at LEA exclusive. */
static void scsp_advance(vs_scsp_slot *slot)
{
    slot->pos += slot->step;
    if (slot->pos < slot->lea) return;
    if (slot->lpctl == 1U && slot->lsa < slot->lea)
        slot->pos = slot->lsa + (slot->pos - slot->lsa) % (slot->lea - slot->lsa);
    else
        slot->state = VS_SCSP_ENDED;
}

/* One channel's gain: 0 when muted, else one C division by 2^shift, which
 * truncates toward zero. A right shift would floor negative samples, so it is
 * never used for attenuation. shift is at most 28 (scsp_latch). */
static int32_t scsp_gain(int32_t x, uint32_t mute, uint32_t shift)
{
    return mute ? 0 : x / (int32_t)(UINT32_C(1) << shift);
}

static int16_t scsp_clamp(int32_t sum)
{
    return (int16_t)(sum > 32767 ? 32767 : (sum < -32768 ? -32768 : sum));
}

/* Renders one frame from every PLAYING slot; there is no fault path here. The
 * 32 slots sum per channel in int32 (at most 32 * 32768), MVOL 0 gives 0,0 and
 * otherwise each sum is clamped once to [-32768, 32767]. */
static void scsp_render(vs_scsp *s)
{
    int32_t left = 0, right = 0;
    /* Unreachable while vs_instance_advance's preflight is the only route here;
     * the bound keeps the linear index in range and count within one read call.
     * That preflight is this refusal's only guard (D-13, review WR-05). */
    if (s->count >= SCSP_FIFO_FRAMES) return;
    for (uint32_t i = 0; i < VS_SCSP_SLOTS; ++i) {
        vs_scsp_slot *slot = &s->slot[i];
        if (slot->state != VS_SCSP_PLAYING) continue;
        const int32_t x = scsp_sample(s, slot);
        left += scsp_gain(x, slot->mute_l, slot->shift_l);
        right += scsp_gain(x, slot->mute_r, slot->shift_r);
        scsp_advance(slot);
    }
    s->fifo[s->count][0] = s->mvol == 0U ? 0 : scsp_clamp(left);
    s->fifo[s->count][1] = s->mvol == 0U ? 0 : scsp_clamp(right);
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
    scsp_render(s);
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
    for (uint32_t i = 0; i < VS_SCSP_SLOTS; ++i)
        if (s->slot[i].state == VS_SCSP_PLAYING) return 1;
    return 0;
}

int vs_scsp_in_window(uint32_t address)
{
    return address - VS_SCSP_RAM_BASE < VS_SCSP_RAM_BYTES ||
           address - VS_SCSP_REG_BASE < VS_SCSP_REG_BYTES;
}

/* Literal fault table rows 1-7 for one access, in precedence order. Rows 1 and
 * 2 (misalignment, out-of-window) are also the core's own paths, which run
 * first; here they keep this externally linked seam memory-safe for any input
 * (review IN-01: an odd word address would index one byte past ram[]).
 * Only a word write of exactly 0x0200 to +400 passes before initialization. */
static vs_guest_fault_kind scsp_classify(const vs_scsp *s, uint32_t address, size_t size,
                                         int write, uint16_t word)
{
    const uint32_t reg = address - VS_SCSP_REG_BASE;
    const int in_reg = reg < VS_SCSP_REG_BYTES;
    if ((size == 2U || size == 4U) && (address & (uint32_t)(size - 1U))) return VS_GUEST_FAULT_DATA_ALIGNMENT;
    if (!vs_scsp_in_window(address)) return VS_GUEST_FAULT_DATA_RANGE;
    if (size != 2U) return VS_GUEST_FAULT_AUDIO_ACCESS_WIDTH;
    if (in_reg && reg < VS_SCSP_COMMON && reg % SCSP_STRIDE >= 2U * VS_SCSP_SLOT_WORDS)
        return VS_GUEST_FAULT_AUDIO_UNADMITTED;
    if (!s->initialized)
        return write && reg == VS_SCSP_COMMON && word == SCSP_INIT_WORD ?
               VS_GUEST_FAULT_NONE : VS_GUEST_FAULT_AUDIO_UNINITIALIZED;
    /* Ring buffer, MIDI, slot monitor, DMA, timers, interrupts and the undescribed span. */
    if (in_reg && reg > VS_SCSP_COMMON) return VS_GUEST_FAULT_AUDIO_UNSUPPORTED;
    if (write && reg == VS_SCSP_COMMON && word != SCSP_INIT_WORD && word != SCSP_MVOL_FULL)
        return VS_GUEST_FAULT_AUDIO_UNSUPPORTED;
    return VS_GUEST_FAULT_NONE;
}

/* Guest view of an even register offset: slot words read as stored (KYONEX is
 * never stored); holes, +400 (MEM4MB, DAC18B and MVOL are write-only; VER reads
 * 0 as model policy) and the unmodeled common words read 0. */
static uint16_t scsp_reg_word(const vs_scsp *s, uint32_t reg)
{
    if (reg < VS_SCSP_COMMON && (reg % SCSP_STRIDE) / 2U < VS_SCSP_SLOT_WORDS)
        return s->slot_reg[reg / SCSP_STRIDE][(reg % SCSP_STRIDE) / 2U];
    return 0;
}

static int scsp_span(uint32_t offset, size_t size, uint32_t bytes)
{
    return offset <= bytes && size <= (size_t)(bytes - offset);
}

vs_guest_fault_kind vs_scsp_write16(vs_scsp *s, uint32_t address, size_t size, uint32_t value,
                                    uint32_t *fault_address)
{
    const uint16_t word = (uint16_t)value;
    const uint32_t ram = address - VS_SCSP_RAM_BASE, reg = address - VS_SCSP_REG_BASE;
    const vs_guest_fault_kind kind = scsp_classify(s, address, size, 1, word);
    if (kind != VS_GUEST_FAULT_NONE) return scsp_refuse(fault_address, address, kind);
    if (!s->initialized) {
        s->initialized = 1;
        s->mvol = 0;
        return VS_GUEST_FAULT_NONE;
    }
    if (ram < VS_SCSP_RAM_BYTES) {
        s->ram[ram] = (uint8_t)(word >> 8);
        s->ram[ram + 1U] = (uint8_t)word;
        return VS_GUEST_FAULT_NONE;
    }
    if (reg == VS_SCSP_COMMON) {
        s->mvol = word & 0x000fU;
        return VS_GUEST_FAULT_NONE;
    }
    /* Classification leaves only slot words +00..+16 here. */
    const uint32_t slot = reg / SCSP_STRIDE, index = (reg % SCSP_STRIDE) / 2U;
    if (index == 0U && (word & SCSP_KYONEX)) {
        /* Stage the word without its write-only KYONEX bit, run KYONEX, and
         * restore the old word if it refuses so the store commits nothing. */
        const uint16_t old = s->slot_reg[slot][0];
        vs_guest_fault_kind started;
        s->slot_reg[slot][0] = (uint16_t)(word & ~SCSP_KYONEX);
        started = scsp_kyonex(s, fault_address);
        if (started != VS_GUEST_FAULT_NONE) s->slot_reg[slot][0] = old;
        return started;
    }
    s->slot_reg[slot][index] = word;
    return VS_GUEST_FAULT_NONE;
}

vs_guest_fault_kind vs_scsp_read16(const vs_scsp *s, uint32_t address, size_t size, uint16_t *value,
                                   uint32_t *fault_address)
{
    const uint32_t ram = address - VS_SCSP_RAM_BASE;
    const vs_guest_fault_kind kind = scsp_classify(s, address, size, 0, 0);
    if (kind != VS_GUEST_FAULT_NONE) return scsp_refuse(fault_address, address, kind);
    if (ram < VS_SCSP_RAM_BYTES)
        *value = (uint16_t)(((uint32_t)s->ram[ram] << 8) | s->ram[ram + 1U]);
    else
        *value = scsp_reg_word(s, address - VS_SCSP_REG_BASE);
    return VS_GUEST_FAULT_NONE;
}

int vs_scsp_peek(const vs_scsp *s, uint32_t address, uint8_t *destination, size_t size)
{
    const uint32_t ram = address - VS_SCSP_RAM_BASE, reg = address - VS_SCSP_REG_BASE;
    if (scsp_span(ram, size, VS_SCSP_RAM_BYTES)) {
        if (size != 0U) (void)memcpy(destination, s->ram + ram, size);
        return 1;
    }
    if (!scsp_span(reg, size, VS_SCSP_REG_BYTES)) return 0;
    for (size_t i = 0; i < size; ++i) {
        const uint32_t at = reg + (uint32_t)i;
        const uint16_t word = scsp_reg_word(s, at & ~UINT32_C(1));
        destination[i] = (at & 1U) ? (uint8_t)word : (uint8_t)(word >> 8);
    }
    return 1;
}
