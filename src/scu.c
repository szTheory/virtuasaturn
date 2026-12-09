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

/* Admission is implemented in Wave 2 (plan 24-02); these bodies only keep the
 * translation unit linkable and never mutate state. */
int vs_scu_in_window(uint32_t address)
{
    (void)address;
    return 0;
}

vs_guest_fault_kind vs_scu_read(const vs_scu *s, uint32_t address, size_t size,
                                uint32_t *value, uint32_t *fault_address)
{
    (void)s;
    (void)address;
    (void)size;
    (void)value;
    (void)fault_address;
    return VS_GUEST_FAULT_NONE;
}

vs_guest_fault_kind vs_scu_write(vs_scu *s, uint32_t address, size_t size,
                                 uint32_t value, uint32_t *fault_address)
{
    (void)s;
    (void)address;
    (void)size;
    (void)value;
    (void)fault_address;
    return VS_GUEST_FAULT_NONE;
}

void vs_scu_accept(vs_scu *s, uint32_t source_index)
{
    (void)s;
    (void)source_index;
}
