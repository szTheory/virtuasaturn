#include "scu.h"

/* Profile-6 synthetic raster, Timer 0 and TVSTAT shadow. Tick 0 is the
 * V-Blank-OUT boundary after line 262; line l occupies [l*1024, (l+1)*1024),
 * H-Blank-IN is at line tick 768, V-Blank-IN is at line 224 tick 0, and the
 * next V-Blank-OUT is at tick 269312. The phase is a pure function of the
 * consumed tick count; the device state (IMS/IST, Timer 0) is explicit. */
void vs_scu_reset(vs_scu *s)
{
    s->ims = UINT32_C(0x0000bfff);
    s->ist = 0;
    s->pending_ims = 0;
    s->ims_pending = 0;
    s->t0c = 0;
    s->t1md = 0;
    s->rsel = 0;
    s->timer0_counter = 0;
    for (uint32_t i = 0; i < 4U; ++i) {
        s->raised[i] = 0;
        s->accepted[i] = 0;
    }
    s->sleep_ticks = 0;
    s->last_line = 0;
    s->last_tick_in_line = 0;
}

uint16_t vs_scu_tick(vs_scu *s, uint64_t tick, uint32_t disp)
{
    const uint64_t phase = tick % VS_SCU_TICKS_PER_FRAME;
    const uint32_t line = (uint32_t)(phase / (uint64_t)VS_SCU_TICKS_PER_LINE);
    const uint32_t in_line = (uint32_t)(phase % (uint64_t)VS_SCU_TICKS_PER_LINE);
    const uint32_t vblank = line >= UINT32_C(224);
    const uint32_t hblank = in_line >= UINT32_C(768);

    /* A staged IMS write takes effect at this tick boundary, before any event:
     * enabled bits clear their pending IST bits, masked bits maintain them. */
    if (s->ims_pending) {
        s->ims = s->pending_ims;
        s->ist &= s->ims;
        s->ims_pending = 0;
    }

    if (phase == 0) { /* V-Blank-OUT boundary after line 262 */
        s->timer0_counter = 0;
        s->ist |= (UINT32_C(1) << VS_SCU_SOURCE_VBLANK_OUT);
        ++s->raised[VS_SCU_SOURCE_VBLANK_OUT];
        if ((s->t1md & UINT32_C(1)) && s->t0c == 0) {
            s->ist |= (UINT32_C(1) << VS_SCU_SOURCE_TIMER0);
            ++s->raised[VS_SCU_SOURCE_TIMER0];
        }
    }
    if (line == UINT32_C(224) && in_line == 0) { /* V-Blank-IN */
        s->ist |= (UINT32_C(1) << VS_SCU_SOURCE_VBLANK_IN);
        ++s->raised[VS_SCU_SOURCE_VBLANK_IN];
    }
    if (in_line == UINT32_C(768)) { /* H-Blank-IN, processed before Timer 0 */
        s->ist |= (UINT32_C(1) << VS_SCU_SOURCE_HBLANK_IN);
        ++s->raised[VS_SCU_SOURCE_HBLANK_IN];
        if (s->t1md & UINT32_C(1)) {
            ++s->timer0_counter;
            if (s->timer0_counter == s->t0c) {
                s->ist |= (UINT32_C(1) << VS_SCU_SOURCE_TIMER0);
                ++s->raised[VS_SCU_SOURCE_TIMER0];
            }
        }
    }

    s->last_line = line;
    s->last_tick_in_line = in_line;
    return (uint16_t)(((vblank || !disp) ? UINT16_C(0x8) : UINT16_C(0)) |
                      (hblank ? UINT16_C(0x4) : UINT16_C(0)) | UINT16_C(0x2));
}

/* Cache-through SCU register window: only the four modeled registers are
 * admitted. A guest access is longword-only and 4-byte aligned; every refusal
 * reports a typed fault and leaves device state untouched. */
int vs_scu_in_window(uint32_t address)
{
    return address >= VS_SCU_REG_BASE &&
           address < VS_SCU_REG_BASE + VS_SCU_REG_BYTES;
}

vs_guest_fault_kind vs_scu_read(const vs_scu *s, uint32_t address, size_t size,
                                uint32_t *value, uint32_t *fault_address)
{
    if (!vs_scu_in_window(address)) {
        if (fault_address != NULL) *fault_address = address;
        return VS_GUEST_FAULT_SCU_UNADMITTED;
    }
    if (size != 4U || (address & 3U) != 0U) {
        if (fault_address != NULL) *fault_address = address;
        return VS_GUEST_FAULT_SCU_ACCESS_WIDTH;
    }
    if (address - VS_SCU_REG_BASE == VS_SCU_IST) {
        if (value != NULL) *value = s->ist;
        return VS_GUEST_FAULT_NONE;
    }
    if (fault_address != NULL) *fault_address = address;
    return VS_GUEST_FAULT_SCU_UNADMITTED;
}

vs_guest_fault_kind vs_scu_write(vs_scu *s, uint32_t address, size_t size,
                                 uint32_t value, uint32_t *fault_address)
{
    uint32_t offset;

    /* Validate width, alignment, address and the unimplemented-bit pattern
     * before any mutation so a refused access commits nothing. */
    if (!vs_scu_in_window(address)) {
        if (fault_address != NULL) *fault_address = address;
        return VS_GUEST_FAULT_SCU_UNADMITTED;
    }
    if (size != 4U || (address & 3U) != 0U) {
        if (fault_address != NULL) *fault_address = address;
        return VS_GUEST_FAULT_SCU_ACCESS_WIDTH;
    }
    offset = address - VS_SCU_REG_BASE;
    switch (offset) {
    case VS_SCU_IST:
        if (fault_address != NULL) *fault_address = address;
        return VS_GUEST_FAULT_SCU_WRITE_PROTECTED;
    case VS_SCU_IMS:
        /* Bits 4-31 keep the reset pattern (bit 14 = 0, the rest 1); the
         * upper half is rejected rather than silently stored. */
        if ((value & UINT32_C(0xfffffff0)) != UINT32_C(0x0000bff0)) {
            if (fault_address != NULL) *fault_address = address;
            return VS_GUEST_FAULT_SCU_UNIMPLEMENTED;
        }
        s->pending_ims = value & UINT32_C(0x0000bfff);
        s->ims_pending = 1;
        return VS_GUEST_FAULT_NONE;
    case VS_SCU_T0C:
        s->t0c = value & UINT32_C(0x3ff);
        return VS_GUEST_FAULT_NONE;
    case VS_SCU_T1MD:
        s->t1md = value;
        return VS_GUEST_FAULT_NONE;
    default:
        if (fault_address != NULL) *fault_address = address;
        return VS_GUEST_FAULT_SCU_UNADMITTED;
    }
}

/* Retail-only admission: the manual's SCU block, separate from the pinned
 * profile-6 four-register admission. Longword-only and 4-byte aligned; every
 * refusal reports a typed fault and commits nothing. */
vs_guest_fault_kind vs_scu_retail_read(const vs_scu *s, uint32_t address, size_t size,
                                       uint32_t *value, uint32_t *fault_address)
{
    uint32_t offset;

    if (!vs_scu_in_window(address)) {
        if (fault_address != NULL) *fault_address = address;
        return VS_GUEST_FAULT_SCU_UNADMITTED;
    }
    if (size != 4U || (address & 3U) != 0U) {
        if (fault_address != NULL) *fault_address = address;
        return VS_GUEST_FAULT_SCU_ACCESS_WIDTH;
    }
    offset = address - VS_SCU_REG_BASE;
    switch (offset) {
    case VS_SCU_RSEL:
        if (value != NULL) *value = s->rsel & UINT32_C(1);
        return VS_GUEST_FAULT_NONE;
    case VS_SCU_IST:
        if (value != NULL) *value = s->ist;
        return VS_GUEST_FAULT_NONE;
    default:
        if (fault_address != NULL) *fault_address = address;
        return VS_GUEST_FAULT_SCU_UNADMITTED;
    }
}

vs_guest_fault_kind vs_scu_retail_write(vs_scu *s, uint32_t address, size_t size,
                                        uint32_t value, uint32_t *fault_address)
{
    uint32_t offset;

    /* Validate width, alignment and offset before any mutation so a refusal
     * commits nothing. */
    if (!vs_scu_in_window(address)) {
        if (fault_address != NULL) *fault_address = address;
        return VS_GUEST_FAULT_SCU_UNADMITTED;
    }
    if (size != 4U || (address & 3U) != 0U) {
        if (fault_address != NULL) *fault_address = address;
        return VS_GUEST_FAULT_SCU_ACCESS_WIDTH;
    }
    offset = address - VS_SCU_REG_BASE;
    switch (offset) {
    case VS_SCU_RSEL:
        s->rsel = value & UINT32_C(1);
        return VS_GUEST_FAULT_NONE;
    case VS_SCU_IST:
        if (fault_address != NULL) *fault_address = address;
        return VS_GUEST_FAULT_SCU_WRITE_PROTECTED;
    default:
        if (fault_address != NULL) *fault_address = address;
        return VS_GUEST_FAULT_SCU_UNADMITTED;
    }
}

int vs_scu_retail_modelled_offset(uint32_t offset)
{
    return offset == VS_SCU_RSEL || offset == VS_SCU_IST;
}

void vs_scu_accept(vs_scu *s, uint32_t source_index)
{
    if (s == NULL || source_index >= 4U) return;
    s->ist &= ~(UINT32_C(1) << source_index);
    ++s->accepted[source_index];
}

/* [S] SCU ST-097 Table 2.1 p.27: VBlank-IN 0x40/15, VBlank-OUT 0x41/14,
 * HBlank-IN 0x42/13, Timer 0 0x43/12. [I] Source index i therefore has level
 * 15 - i and vector 0x40 + i, so scanning i = 0..3 returns the highest level
 * first, which is the fixed tie order. IST clear on acceptance is model
 * policy [U]; selection only reads state here. */
int vs_scu_select_source(const vs_scu *s, uint32_t sr_level, uint32_t *out_source_index)
{
    if (s == NULL) return 0;
    for (uint32_t i = 0; i < 4U; ++i) {
        const uint32_t level = UINT32_C(15) - i;
        if ((s->ist & (UINT32_C(1) << i)) != 0U && /* pending */
            (s->ims & (UINT32_C(1) << i)) == 0U && /* 0 = enabled */
            level > sr_level) {                    /* level > SR I3-I0 */
            if (out_source_index != NULL) *out_source_index = i;
            return 1;
        }
    }
    return 0;
}

/* [I] Frame-scoped wake predicate: the highest level (12-15) of a source that
 * is pending now or can still occur later this frame, unmasked and above SR
 * I3-I0; 0 means no such source, so a waiting CPU is terminal. The phase is
 * that of the last processed tick, so "later" is strictly after it: VBlank-IN
 * only before line 224, VBlank-OUT always at the closing frame boundary,
 * HBlank-IN while an HBlank tick remains, and Timer 0 while TENB is set and
 * T0C is zero or still reachable from the counter within the remaining
 * HBlanks. Pure read; mutates nothing. */
uint32_t vs_scu_wakeable_level(const vs_scu *s, uint32_t sr_level)
{
    uint32_t p, hblanks_done, remaining;

    if (s == NULL) return 0U;
    p = s->last_line * VS_SCU_TICKS_PER_LINE + s->last_tick_in_line;
    if (p < VS_SCU_HBLANK_TICK) {
        hblanks_done = 0U;
    } else {
        /* last_line <= 262 and last_tick_in_line <= 1023, so hblanks_done
         * is at most 263 and remaining never underflows. */
        hblanks_done = (p - VS_SCU_HBLANK_TICK) / VS_SCU_TICKS_PER_LINE + 1U;
    }
    remaining = VS_SCU_FRAME_LINES - hblanks_done; /* HBlanks strictly after p */

    for (uint32_t i = 0; i < 4U; ++i) {
        const uint32_t level = UINT32_C(15) - i;
        int pending, later;

        if ((s->ims & (UINT32_C(1) << i)) != 0U) continue; /* 1 = masked */
        if (level <= sr_level) continue;                    /* not above SR */
        pending = (s->ist & (UINT32_C(1) << i)) != 0U;
        switch (i) {
        case VS_SCU_SOURCE_VBLANK_IN: /* line 224 tick 0 */
            later = p < VS_SCU_VBLANK_IN_LINE * VS_SCU_TICKS_PER_LINE;
            break;
        case VS_SCU_SOURCE_VBLANK_OUT: /* closing frame boundary */
            later = 1;
            break;
        case VS_SCU_SOURCE_HBLANK_IN: /* line tick 768 */
            later = remaining > 0U;
            break;
        case VS_SCU_SOURCE_TIMER0: /* T0C equality; TENB gates */
            later = (s->t1md & UINT32_C(1)) != 0U &&
                    (s->t0c == 0U ||
                     (s->t0c > s->timer0_counter &&
                      s->t0c <= s->timer0_counter + remaining));
            break;
        default:
            later = 0;
            break;
        }
        if (pending || later) return level; /* i ascending = highest first */
    }
    return 0U;
}
