#include "scu.h"

/* Resolved raster geometry for one call. The per-instance fields hold the
 * active geometry; a zero ticks_per_line means the caller never ran
 * vs_scu_reset or vs_scu_reset_pal (e.g. a memset stack vs_scu in the
 * profile-6 wakeable predicate), so the profiles 1-12 macro defaults apply.
 * The fallback also keeps the HBlank count from dividing by zero. */
typedef struct {
    uint32_t frame_lines, ticks_per_line, hblank_tick;
    uint32_t vblank_in_line, vblank_out_line;
    uint64_t ticks_per_frame;
    uint32_t pal;
} scu_geometry;

/* One SCU interrupt source. This table is the single level/vector mapping:
 * the four internal sources keep the profile-6 values, the SMPC (System
 * Manager) is level 8 / vector 0x47 masked by IMS bit 7, and the external
 * A-Bus input 16 (External Interrupt 00) is level 7 / vector 0x50, masked by
 * IMS bit 15. Scanning the table in order is the fixed tie order because the
 * levels descend (15, 14, 13, 12, 8, 7). */
typedef struct {
    uint32_t ist_bit, mask_bit, level, vector;
} scu_source;

static const scu_source scu_sources[6] = {
    {0U, 0U, 15U, UINT32_C(0x40)},
    {1U, 1U, 14U, UINT32_C(0x41)},
    {2U, 2U, 13U, UINT32_C(0x42)},
    {3U, 3U, 12U, UINT32_C(0x43)},
    {VS_SCU_SMPC_BIT, VS_SCU_SMPC_BIT, 8U, UINT32_C(0x47)},
    {16U, 15U, 7U, UINT32_C(0x50)}
};

uint32_t vs_scu_source_level(uint32_t source_index)
{
    return source_index < 6U ? scu_sources[source_index].level : 0U;
}

uint32_t vs_scu_source_vector(uint32_t source_index)
{
    return source_index < 6U ? scu_sources[source_index].vector : 0U;
}

static scu_geometry scu_geometry_resolve(const vs_scu *s)
{
    scu_geometry g;

    if (s->ticks_per_line == 0U || s->ticks_per_frame == 0U) {
        g.frame_lines = VS_SCU_FRAME_LINES;
        g.ticks_per_line = VS_SCU_TICKS_PER_LINE;
        g.hblank_tick = VS_SCU_HBLANK_TICK;
        g.vblank_in_line = VS_SCU_VBLANK_IN_LINE;
        g.vblank_out_line = VS_SCU_VBLANK_OUT_LINE;
        g.ticks_per_frame = VS_SCU_TICKS_PER_FRAME;
        g.pal = 0U;
    } else {
        g.frame_lines = s->frame_lines;
        g.ticks_per_line = s->ticks_per_line;
        g.hblank_tick = s->hblank_tick;
        g.vblank_in_line = s->vblank_in_line;
        g.vblank_out_line = s->vblank_out_line;
        g.ticks_per_frame = s->ticks_per_frame;
        g.pal = s->pal;
    }
    return g;
}

/* Profile-6 synthetic raster, Timer 0 and TVSTAT shadow. Tick 0 is the
 * V-Blank-OUT boundary after the last frame line; line l occupies
 * [l*ticks_per_line, (l+1)*ticks_per_line), H-Blank-IN is at line tick
 * hblank_tick, V-Blank-IN is at line vblank_in_line tick 0, and the next
 * V-Blank-OUT is at ticks_per_frame. The phase is a pure function of the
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
    for (uint32_t i = 0; i < 3U; ++i) {
        s->dma_r[i] = 0;
        s->dma_w[i] = 0;
        s->dma_c[i] = 0;
        s->dma_ad[i] = UINT32_C(0x101);
        s->dma_en[i] = 0;
        s->dma_md[i] = UINT32_C(7);
    }
    s->dstp = 0;
    s->ppaf = 0;
    s->ppd = 0;
    s->pda = 0;
    s->pdd = 0;
    s->t1s = 0;
    s->aiack = 0;
    s->asr0 = 0;
    s->asr1 = 0;
    s->aref = 0;
    for (uint32_t i = 0; i < 6U; ++i) {
        s->raised[i] = 0;
        s->accepted[i] = 0;
    }
    s->sleep_ticks = 0;
    s->last_line = 0;
    s->last_tick_in_line = 0;
    /* Profiles 1-12 keep the existing 263-line synthetic geometry. */
    s->frame_lines = VS_SCU_FRAME_LINES;
    s->ticks_per_line = VS_SCU_TICKS_PER_LINE;
    s->hblank_tick = VS_SCU_HBLANK_TICK;
    s->vblank_in_line = VS_SCU_VBLANK_IN_LINE;
    s->vblank_out_line = VS_SCU_VBLANK_OUT_LINE;
    s->ticks_per_frame = VS_SCU_TICKS_PER_FRAME;
    s->pal = 0;
}

void vs_scu_reset_pal(vs_scu *s, uint64_t ticks_per_frame)
{
    vs_scu_reset(s);
    /* A frame length must be a positive whole number of frame lines. A zero or
     * sub-line value would leave ticks_per_frame = 0 (vs_scu_tick's modulo
     * divides by zero) and frame_lines = 0 (the wake predicate and
     * vblank_out_line underflow). Refuse the invalid geometry and keep the
     * 263-line defaults vs_scu_reset just installed, which is exactly the
     * geometry the uninitialized fallback resolves to. */
    if (ticks_per_frame < (uint64_t)VS_SCU_TICKS_PER_LINE ||
        ticks_per_frame % (uint64_t)VS_SCU_TICKS_PER_LINE != 0U)
        return;
    s->ticks_per_frame = ticks_per_frame;
    s->frame_lines = (uint32_t)(ticks_per_frame / (uint64_t)VS_SCU_TICKS_PER_LINE);
    s->ticks_per_line = VS_SCU_TICKS_PER_LINE;
    s->hblank_tick = VS_SCU_HBLANK_TICK;
    s->vblank_in_line = VS_SCU_VBLANK_IN_LINE;
    s->vblank_out_line = s->frame_lines - 1U;
    s->pal = 1;
}

uint16_t vs_scu_tick(vs_scu *s, uint64_t tick, uint32_t disp)
{
    const scu_geometry g = scu_geometry_resolve(s);
    const uint64_t phase = tick % g.ticks_per_frame;
    const uint32_t line = (uint32_t)(phase / (uint64_t)g.ticks_per_line);
    const uint32_t in_line = (uint32_t)(phase % (uint64_t)g.ticks_per_line);
    const uint32_t vblank = line >= g.vblank_in_line;
    const uint32_t hblank = in_line >= g.hblank_tick;

    /* A staged IMS write takes effect at this tick boundary, before any event:
     * enabled bits clear their pending IST bits, masked bits maintain them.
     * IST bits 16-31 are the external status bits and IMS bit 15 is their
     * A-Bus mask, so an internal-mask update never clears them; selection
     * still gates external delivery on IMS bit 15.
     *
     * The SMPC pending bit (IST bit 7) is never cleared here. An INTBACK
     * completion may raise it while IMS bit 7 is masked, and applying the
     * guest's later unmask keeps it for delivery. It is cleared by a
     * successful delivery (vs_scu_accept) or by a guest IST write of 0 (retail
     * only), so a guest that writes 0 to it after unmasking drops it. */
    if (s->ims_pending) {
        s->ims = s->pending_ims;
        s->ist &= (s->ims | UINT32_C(0xffff0000)) |
                  (UINT32_C(1) << VS_SCU_SMPC_BIT);
        s->ims_pending = 0;
    }

    if (phase == 0) { /* V-Blank-OUT boundary after the last frame line */
        s->timer0_counter = 0;
        s->ist |= (UINT32_C(1) << VS_SCU_SOURCE_VBLANK_OUT);
        ++s->raised[VS_SCU_SOURCE_VBLANK_OUT];
        if ((s->t1md & UINT32_C(1)) && s->t0c == 0) {
            s->ist |= (UINT32_C(1) << VS_SCU_SOURCE_TIMER0);
            ++s->raised[VS_SCU_SOURCE_TIMER0];
        }
    }
    if (line == g.vblank_in_line && in_line == 0) { /* V-Blank-IN */
        s->ist |= (UINT32_C(1) << VS_SCU_SOURCE_VBLANK_IN);
        ++s->raised[VS_SCU_SOURCE_VBLANK_IN];
    }
    if (in_line == g.hblank_tick) { /* H-Blank-IN, processed before Timer 0 */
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
                      (hblank ? UINT16_C(0x4) : UINT16_C(0)) | UINT16_C(0x2) |
                      (g.pal ? UINT16_C(0x1) : UINT16_C(0)));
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
 * refusal reports a typed fault and commits nothing. DMA and DSP are plain
 * state: no transfer runs and no DSP program executes. */

/* Maps a DMA offset to its channel (0-2) and register index (0 R, 1 W, 2 C,
 * 3 AD, 4 EN, 5 MD). Returns 0 outside the three six-register groups. */
static int scu_retail_dma_index(uint32_t offset, uint32_t *channel, uint32_t *index)
{
    uint32_t base;

    /* VS_SCU_D0R is 0, so `offset >= VS_SCU_D0R` is always true for an
     * unsigned offset; GCC 12 rejects it under -Werror=type-limits. */
    if (offset < VS_SCU_D0R + UINT32_C(0x18))
        base = VS_SCU_D0R;
    else if (offset >= VS_SCU_D1R && offset < VS_SCU_D1R + UINT32_C(0x18))
        base = VS_SCU_D1R;
    else if (offset >= VS_SCU_D2R && offset < VS_SCU_D2R + UINT32_C(0x18))
        base = VS_SCU_D2R;
    else
        return 0;
    *channel = base / UINT32_C(0x20);
    *index = (offset - base) / 4U;
    return 1;
}

vs_guest_fault_kind vs_scu_retail_read(const vs_scu *s, uint32_t address, size_t size,
                                       uint32_t *value, uint32_t *fault_address)
{
    uint32_t offset, channel, index;

    if (!vs_scu_in_window(address)) {
        if (fault_address != NULL) *fault_address = address;
        return VS_GUEST_FAULT_SCU_UNADMITTED;
    }
    if (size != 4U || (address & 3U) != 0U) {
        if (fault_address != NULL) *fault_address = address;
        return VS_GUEST_FAULT_SCU_ACCESS_WIDTH;
    }
    offset = address - VS_SCU_REG_BASE;
    if (scu_retail_dma_index(offset, &channel, &index)) {
        uint32_t result;
        switch (index) {
        case 0U: result = s->dma_r[channel]; break;
        case 1U: result = s->dma_w[channel]; break;
        case 2U: result = s->dma_c[channel]; break;
        case 3U: result = s->dma_ad[channel]; break;
        case 4U: result = s->dma_en[channel]; break;
        default: result = s->dma_md[channel]; break;
        }
        if (value != NULL) *value = result;
        return VS_GUEST_FAULT_NONE;
    }
    switch (offset) {
    case VS_SCU_DSTA: /* read-only 0 */
        if (value != NULL) *value = UINT32_C(0);
        return VS_GUEST_FAULT_NONE;
    case VS_SCU_PPAF:
        if (value != NULL) *value = s->ppaf;
        return VS_GUEST_FAULT_NONE;
    case VS_SCU_PPD:
        if (value != NULL) *value = s->ppd;
        return VS_GUEST_FAULT_NONE;
    case VS_SCU_PDA:
        if (value != NULL) *value = s->pda;
        return VS_GUEST_FAULT_NONE;
    case VS_SCU_PDD:
        if (value != NULL) *value = s->pdd;
        return VS_GUEST_FAULT_NONE;
    case VS_SCU_IST:
        if (value != NULL) *value = s->ist;
        return VS_GUEST_FAULT_NONE;
    case VS_SCU_AIACK:
        if (value != NULL) *value = s->aiack & UINT32_C(1);
        return VS_GUEST_FAULT_NONE;
    case VS_SCU_RSEL:
        if (value != NULL) *value = s->rsel & UINT32_C(1);
        return VS_GUEST_FAULT_NONE;
    case VS_SCU_VER: /* read-only 0 */
        if (value != NULL) *value = UINT32_C(0);
        return VS_GUEST_FAULT_NONE;
    case VS_SCU_DSTP:
    case VS_SCU_T0C:
    case VS_SCU_T1S:
    case VS_SCU_T1MD:
    case VS_SCU_IMS:
    case VS_SCU_ASR0:
    case VS_SCU_ASR1:
    case VS_SCU_AREF:
        /* Write-only register: a read is a typed refusal, never a zero. */
        if (fault_address != NULL) *fault_address = address;
        return VS_GUEST_FAULT_SCU_UNADMITTED;
    default:
        if (fault_address != NULL) *fault_address = address;
        return VS_GUEST_FAULT_SCU_UNADMITTED;
    }
}

/* Retail IMS bits. ST-097 §3.5 Figure 3.21 p.57: bits 0-13 and 15 are masks.
 * Bit 14 and bits 31-16 are undefined there, effect unknown; only the ones
 * listed here are accepted and discarded, by owner ruling. */
#define SCU_IMS_MASK_BITS UINT32_C(0x0000bfff)
#define SCU_IMS_UNKNOWN_ACCEPTED UINT32_C(0xFFFF4000)

vs_guest_fault_kind vs_scu_retail_write(vs_scu *s, uint32_t address, size_t size,
                                        uint32_t value, uint32_t *fault_address)
{
    uint32_t offset, channel, index;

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
    if (scu_retail_dma_index(offset, &channel, &index)) {
        switch (index) {
        case 0U: s->dma_r[channel] = value & UINT32_C(0x07ffffff); return VS_GUEST_FAULT_NONE;
        case 1U: s->dma_w[channel] = value & UINT32_C(0x07ffffff); return VS_GUEST_FAULT_NONE;
        case 2U:
            s->dma_c[channel] = value & (channel == 0U ? UINT32_C(0x000fffff)
                                                       : UINT32_C(0x00000fff));
            return VS_GUEST_FAULT_NONE;
        case 3U: s->dma_ad[channel] = value; return VS_GUEST_FAULT_NONE;
        case 4U: s->dma_en[channel] = value; return VS_GUEST_FAULT_NONE;
        default: s->dma_md[channel] = value; return VS_GUEST_FAULT_NONE;
        }
    }
    switch (offset) {
    case VS_SCU_DSTP:
        s->dstp = value & UINT32_C(1);
        return VS_GUEST_FAULT_NONE;
    case VS_SCU_DSTA:
        if (fault_address != NULL) *fault_address = address;
        return VS_GUEST_FAULT_SCU_WRITE_PROTECTED;
    case VS_SCU_PPAF:
        s->ppaf = value;
        return VS_GUEST_FAULT_NONE;
    case VS_SCU_PPD:
        s->ppd = value;
        return VS_GUEST_FAULT_NONE;
    case VS_SCU_PDA:
        s->pda = value;
        return VS_GUEST_FAULT_NONE;
    case VS_SCU_PDD:
        s->pdd = value;
        return VS_GUEST_FAULT_NONE;
    case VS_SCU_T0C:
        s->t0c = value & UINT32_C(0x3ff);
        return VS_GUEST_FAULT_NONE;
    case VS_SCU_T1S:
        s->t1s = value & UINT32_C(0x1ff);
        return VS_GUEST_FAULT_NONE;
    case VS_SCU_T1MD:
        s->t1md = value & UINT32_C(0x0101);
        return VS_GUEST_FAULT_NONE;
    case VS_SCU_IMS:
        /* A bit that is neither a mask nor listed is refused. The list covers
         * every undefined bit today, so no longword value reaches this. */
        if ((value & ~(SCU_IMS_MASK_BITS | SCU_IMS_UNKNOWN_ACCEPTED)) != 0U) {
            if (fault_address != NULL) *fault_address = address;
            return VS_GUEST_FAULT_SCU_UNIMPLEMENTED;
        }
        s->pending_ims = value & SCU_IMS_MASK_BITS;
        s->ims_pending = 1;
        return VS_GUEST_FAULT_NONE;
    case VS_SCU_IST:
        /* ST-097 Table 3.8: 0 resets, 1 maintains; applies at once. ST-210
         * No.07 prohibits application writes because of a lost-interrupt risk;
         * the register table is followed. */
        s->ist &= value;
        return VS_GUEST_FAULT_NONE;
    case VS_SCU_AIACK:
        s->aiack = value & UINT32_C(1);
        return VS_GUEST_FAULT_NONE;
    case VS_SCU_ASR0:
        s->asr0 = value;
        return VS_GUEST_FAULT_NONE;
    case VS_SCU_ASR1:
        s->asr1 = value;
        return VS_GUEST_FAULT_NONE;
    case VS_SCU_AREF:
        s->aref = value;
        return VS_GUEST_FAULT_NONE;
    case VS_SCU_RSEL:
        s->rsel = value & UINT32_C(1);
        return VS_GUEST_FAULT_NONE;
    case VS_SCU_VER:
        if (fault_address != NULL) *fault_address = address;
        return VS_GUEST_FAULT_SCU_WRITE_PROTECTED;
    default:
        if (fault_address != NULL) *fault_address = address;
        return VS_GUEST_FAULT_SCU_UNADMITTED;
    }
}

/* Register granularity so a misaligned or wrong-width access to a modelled
 * 4-byte area still counts as modelled; the reserved ranges return 0. */
int vs_scu_retail_modelled_offset(uint32_t offset)
{
    offset &= ~UINT32_C(3);
    /* VS_SCU_D0R is 0; see scu_retail_dma_index. */
    if ((offset < VS_SCU_D0R + UINT32_C(0x18)) ||
        (offset >= VS_SCU_D1R && offset < VS_SCU_D1R + UINT32_C(0x18)) ||
        (offset >= VS_SCU_D2R && offset < VS_SCU_D2R + UINT32_C(0x18)))
        return 1;
    switch (offset) {
    case VS_SCU_DSTP:
    case VS_SCU_DSTA:
    case VS_SCU_PPAF:
    case VS_SCU_PPD:
    case VS_SCU_PDA:
    case VS_SCU_PDD:
    case VS_SCU_T0C:
    case VS_SCU_T1S:
    case VS_SCU_T1MD:
    case VS_SCU_IMS:
    case VS_SCU_IST:
    case VS_SCU_AIACK:
    case VS_SCU_ASR0:
    case VS_SCU_ASR1:
    case VS_SCU_AREF:
    case VS_SCU_RSEL:
    case VS_SCU_VER:
        return 1;
    default:
        return 0;
    }
}

void vs_scu_accept(vs_scu *s, uint32_t source_index)
{
    if (s == NULL || source_index >= 6U) return;
    s->ist &= ~(UINT32_C(1) << scu_sources[source_index].ist_bit);
    ++s->accepted[source_index];
}

/* Raises one modelled source from the table: sets its IST bit and counts the
 * raise. An out-of-range index changes nothing. The SMPC source is raised here
 * on an INTBACK completion; the external source is raised through
 * vs_scu_raise_external, which applies its own input and retail checks. */
void vs_scu_raise(vs_scu *s, uint32_t source_index)
{
    if (s == NULL || source_index >= 6U) return;
    s->ist |= UINT32_C(1) << scu_sources[source_index].ist_bit;
    ++s->raised[source_index];
}

/* [S] SCU ST-097 Table 2.1 p.27: the internal sources are level/vector
 * 15/0x40, 14/0x41, 13/0x42 and 12/0x43, the SMPC (System Manager) is
 * 8/0x47 masked by IMS bit 7, and the external A-Bus input 16 (External
 * Interrupt 00) is level 7 / vector 0x50 masked by IMS bit 15 (Table 2.1 and
 * §3.5 p.57). The table is scanned in order, so the descending levels give the
 * fixed tie order. IST clear on acceptance is model policy [U]; selection only
 * reads state here. */
int vs_scu_select_source(const vs_scu *s, uint32_t sr_level, uint32_t *out_source_index)
{
    if (s == NULL) return 0;
    for (uint32_t i = 0; i < 6U; ++i) {
        const scu_source *src = &scu_sources[i];
        if ((s->ist & (UINT32_C(1) << src->ist_bit)) != 0U && /* pending */
            (s->ims & (UINT32_C(1) << src->mask_bit)) == 0U && /* 0 = enabled */
            src->level > sr_level) {                           /* level > SR I3-I0 */
            if (out_source_index != NULL) *out_source_index = i;
            return 1;
        }
    }
    return 0;
}

/* [I] Frame-scoped wake predicate: the highest level (12-15, 8 for a pending
 * SMPC source, or 7 for a pending external input) of a source that is pending
 * now or can still occur later this frame, unmasked and above SR I3-I0; 0 means
 * no such source, so a waiting CPU is terminal. The phase is that of the last
 * processed tick, so "later" is strictly after it: VBlank-IN only before line
 * 224, VBlank-OUT always at the closing frame boundary, HBlank-IN while an
 * HBlank tick remains, and Timer 0 while TENB is set and T0C is zero or still
 * reachable from the counter within the remaining HBlanks. The SMPC source is
 * raised only by a command completion, and external input 16 only by the host,
 * so neither predicts a future occurrence while the CD block is Phase 73. Pure
 * read; mutates nothing. */
uint32_t vs_scu_wakeable_level(const vs_scu *s, uint32_t sr_level)
{
    scu_geometry g;
    uint32_t p, hblanks_done, remaining;

    if (s == NULL) return 0U;
    g = scu_geometry_resolve(s);
    p = s->last_line * g.ticks_per_line + s->last_tick_in_line;
    if (p < g.hblank_tick) {
        hblanks_done = 0U;
    } else {
        /* last_line < frame_lines and last_tick_in_line < ticks_per_line, so
         * hblanks_done is at most frame_lines and remaining never underflows. */
        hblanks_done = (p - g.hblank_tick) / g.ticks_per_line + 1U;
    }
    remaining = g.frame_lines - hblanks_done; /* HBlanks strictly after p */

    for (uint32_t i = 0; i < 6U; ++i) {
        const scu_source *src = &scu_sources[i];
        int pending, later;

        if ((s->ims & (UINT32_C(1) << src->mask_bit)) != 0U) continue; /* 1 = masked */
        if (src->level <= sr_level) continue;                          /* not above SR */
        pending = (s->ist & (UINT32_C(1) << src->ist_bit)) != 0U;
        switch (i) {
        case VS_SCU_SOURCE_VBLANK_IN: /* line vblank_in_line tick 0 */
            later = p < g.vblank_in_line * g.ticks_per_line;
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
        case VS_SCU_SOURCE_SMPC: /* raised by a command completion; no prediction */
            later = 0;
            break;
        case VS_SCU_SOURCE_EXTERNAL0: /* host-raised only; no prediction */
            later = 0;
            break;
        default:
            later = 0;
            break;
        }
        if (pending || later) return src->level; /* i ascending = highest first */
    }
    return 0U;
}
