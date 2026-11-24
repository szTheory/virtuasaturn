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

/* Memory-safety subset of the KYONEX validator (the full validator is Plan 03):
 * returns the offset of the lowest offending word of a slot KYONEX would start,
 * or SCSP_STRIDE when the slot passes. */
static uint32_t scsp_unsafe_word(const uint16_t *reg)
{
    const uint32_t pcm8 = (reg[0] >> 4) & 1U, lpctl = (reg[0] >> 5) & 3U;
    const uint32_t sa = scsp_slot_sa(reg), lsa = reg[2], lea = reg[3];
    if (!pcm8 && (sa & 1U)) return 0x02;
    if (lpctl == 1U && lsa >= lea) return 0x04;
    if (lea == 0U || sa + lea * (pcm8 ? 1U : 2U) > VS_SCSP_RAM_BYTES) return 0x06;
    return SCSP_STRIDE;
}

/* KYONEX acts on every slot by its stored KYONB: IDLE keyed slots start at index
 * 0, PLAYING keyed slots continue, unkeyed slots become IDLE. Every slot it would
 * start is checked first, so a refusal applies nothing (all-or-nothing). */
static vs_guest_fault_kind scsp_kyonex(vs_scsp *s, uint32_t *fault_address)
{
    for (uint32_t i = 0; i < VS_SCSP_SLOTS; ++i) {
        const uint16_t *reg = s->slot_reg[i];
        if (!(reg[0] & SCSP_KYONB) || s->slot[i].state != VS_SCSP_IDLE) continue;
        const uint32_t word = scsp_unsafe_word(reg);
        if (word != SCSP_STRIDE)
            return scsp_refuse(fault_address, VS_SCSP_REG_BASE + i * SCSP_STRIDE + word,
                               VS_GUEST_FAULT_AUDIO_UNSUPPORTED);
    }
    for (uint32_t i = 0; i < VS_SCSP_SLOTS; ++i) {
        const uint16_t *reg = s->slot_reg[i];
        vs_scsp_slot *slot = &s->slot[i];
        if (!(reg[0] & SCSP_KYONB)) {
            *slot = (vs_scsp_slot){0};
        } else if (slot->state == VS_SCSP_IDLE) {
            *slot = (vs_scsp_slot){
                .state = VS_SCSP_PLAYING, .pos = 0, .step = 1,
                .sa = scsp_slot_sa(reg), .lsa = reg[2], .lea = reg[3],
                .lpctl = (reg[0] >> 5) & 3U, .pcm8 = (reg[0] >> 4) & 1U,
            };
        }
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

static int16_t scsp_clamp(int32_t sum)
{
    return (int16_t)(sum > 32767 ? 32767 : (sum < -32768 ? -32768 : sum));
}

/* Renders one frame from every PLAYING slot; there is no fault path here. */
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
        left += x;
        right += x;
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
    (void)s;
    return 0;
}

int vs_scsp_in_window(uint32_t address)
{
    return address - VS_SCSP_RAM_BASE < VS_SCSP_RAM_BYTES ||
           address - VS_SCSP_REG_BASE < VS_SCSP_REG_BYTES;
}

/* Literal fault table rows 3-7 for an access inside a window, in precedence
 * order (rows 1 and 2, misalignment and out-of-window, are the core's paths).
 * Only a word write of exactly 0x0200 to +400 passes before initialization. */
static vs_guest_fault_kind scsp_classify(const vs_scsp *s, uint32_t address, size_t size,
                                         int write, uint16_t word)
{
    const uint32_t reg = address - VS_SCSP_REG_BASE;
    const int in_reg = reg < VS_SCSP_REG_BYTES;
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
