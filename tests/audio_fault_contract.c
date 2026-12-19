/* KYONEX validator matrix (textual include, so the test reads vs_scsp directly):
 * one refused and one admitted configuration per VS_SCSP_CHECK_* bit, the
 * all-or-nothing refusal, the narrowed KYONEX state machine, the latched slot
 * fields and the test-only skip mask. The AUD-08 cases then drive every
 * unsupported feature through guest programs with exact attribution, assert
 * that no refusal publishes a partial frame or partial state, pair each check
 * and store-time row with a control one field away, and require reset and load
 * to clear every slot-internal field (slot_state_cleared). Every helper is
 * fc_-prefixed so it cannot collide with a core.c or scsp.c static. */
#include "../src/core.c"
#include "../src/onchip.c"
#include "../src/vdp2.c"
#include "../src/scu.c"
#include "../src/scsp.c"
#include "../src/sh2_decode.c"
#include "../src/sh2.c"
#include <stdio.h>

#define FC_CHECK(c) do { if (!(c)) { fprintf(stderr, "audio_fault_contract:%d: %s\n", __LINE__, #c); return 0; } } while (0)
#define FC_BASE UINT32_C(0x06004000)
#define FC_SLOT(i) (VS_SCSP_REG_BASE + (uint32_t)(i) * UINT32_C(0x20))
#define FC_INIT (VS_SCSP_REG_BASE + VS_SCSP_COMMON)
#define FC_WITNESS 31U

/* The diagnostic's slot 0 (16-bit normal loop, LSA 0, LEA 128, EG stub, TL 0,
 * DISDL 7 centre), which the complete validator admits. */
static const uint16_t fc_admitted[VS_SCSP_SLOT_WORDS] = {
    0x0820, 0x0000, 0x0000, 0x0080, 0x001f, 0x3c1f, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xe000,
};

static vs_instance *fc_m;
/* Heap copies: vs_scsp holds the 512 KiB sound RAM, so it is never a stack
 * local; fc_expect is built from fc_before, fc_cpu snapshots the CPU. */
static vs_scsp *fc_before, *fc_expect;
static vs_cpu *fc_cpu;

static int fc_store(uint32_t address, uint16_t value)
{
    uint32_t fault_address = 0;
    return vs_scsp_write16(&fc_m->scsp, address, 2, value, &fault_address) == VS_GUEST_FAULT_NONE;
}

/* A fresh load resets vs_scsp (skip mask included); then 0x0200 and MVOL Fh. */
static int fc_load(void)
{
    static const uint8_t bra_self[] = {0xaf, 0xfe, 0x00, 0x09};
    return vs_instance_load_direct(fc_m, bra_self, sizeof bra_self, FC_BASE, FC_BASE) == VS_OK &&
           fc_m->scsp.test_skip_mask == 0U && fc_store(FC_INIT, 0x0200) && fc_store(FC_INIT, 0x020f);
}

/* Words +02..+16, then +00 as given (the KYONEX bit is never part of it). */
static int fc_program(unsigned slot, const uint16_t *w, uint16_t w00)
{
    for (unsigned i = 1; i < VS_SCSP_SLOT_WORDS; ++i)
        if (!fc_store(FC_SLOT(slot) + 2U * i, w[i])) return 0;
    return fc_store(FC_SLOT(slot), (uint16_t)(w00 & ~0x1000U));
}

static vs_guest_fault_kind fc_kyonex(unsigned slot, uint16_t w00, uint32_t *fault_address)
{
    *fault_address = 0;
    return vs_scsp_write16(&fc_m->scsp, FC_SLOT(slot), 2, (uint32_t)w00 | 0x1000U, fault_address);
}

static int fc_advance(uint64_t ticks)
{
    vs_advance_result r;
    return vs_instance_advance(fc_m, ticks, &r) == VS_OK && r.stop_reason == VS_ADVANCE_STOP_BUDGET_EXHAUSTED &&
           r.consumed_ticks == ticks;
}

/* The witness slot 31 is PLAYING at position 2 with KYONB already cleared, so a
 * committed KYONEX would idle it and a refused one must leave it running. */
static int fc_witness(void)
{
    uint32_t fault_address;
    FC_CHECK(fc_program(FC_WITNESS, fc_admitted, fc_admitted[0]));
    FC_CHECK(fc_kyonex(FC_WITNESS, fc_admitted[0], &fault_address) == VS_GUEST_FAULT_NONE);
    FC_CHECK(fc_store(FC_SLOT(FC_WITNESS), 0x0020) && fc_advance(1024));
    FC_CHECK(fc_m->scsp.slot[FC_WITNESS].state == VS_SCSP_PLAYING && fc_m->scsp.slot[FC_WITNESS].pos == 2U);
    return 1;
}

static int fc_unchanged(void)
{
    return memcmp(fc_before, &fc_m->scsp, sizeof *fc_before) == 0;
}

typedef struct {
    uint32_t check;
    unsigned word;
    uint16_t bad, good;
    uint32_t offset;
} fc_row;

/* One violating and one admitted value per check, in validator order; extra
 * rows cover the other encodings a check refuses. */
static const fc_row fc_rows[] = {
    {VS_SCSP_CHECK_RESERVED_00, 0, 0x2820, 0x0820, 0x00},
    {VS_SCSP_CHECK_RESERVED_00, 0, 0x8820, 0x0820, 0x00},
    {VS_SCSP_CHECK_SBCTL, 0, 0x0a20, 0x0820, 0x00},
    {VS_SCSP_CHECK_SBCTL, 0, 0x0c20, 0x0820, 0x00},
    {VS_SCSP_CHECK_SSCTL, 0, 0x08a0, 0x0820, 0x00},
    {VS_SCSP_CHECK_SSCTL, 0, 0x0920, 0x0820, 0x00},
    {VS_SCSP_CHECK_LPCTL, 0, 0x0840, 0x0820, 0x00},
    {VS_SCSP_CHECK_LPCTL, 0, 0x0860, 0x0800, 0x00},
    {VS_SCSP_CHECK_SA_PARITY, 1, 0x0001, 0x0002, 0x02},
    {VS_SCSP_CHECK_LOOP_ORDER, 2, 0x0080, 0x007f, 0x04},
    {VS_SCSP_CHECK_LEA_ZERO, 3, 0x0000, 0x0001, 0x06},
    {VS_SCSP_CHECK_RANGE, 0, 0x0828, 0x0827, 0x06},
    {VS_SCSP_CHECK_EG_08, 4, 0x001e, 0x001f, 0x08},
    {VS_SCSP_CHECK_EG_0A, 5, 0x3c1e, 0x3c1f, 0x0a},
    {VS_SCSP_CHECK_RESERVED_0C, 6, 0x0400, 0x0000, 0x0c},
    {VS_SCSP_CHECK_RESERVED_0C, 6, 0x8000, 0x0000, 0x0c},
    {VS_SCSP_CHECK_STWINH, 6, 0x0200, 0x0000, 0x0c},
    {VS_SCSP_CHECK_TL_LOW, 6, 0x0011, 0x0010, 0x0c},
    {VS_SCSP_CHECK_TL_LOW, 6, 0x0098, 0x0090, 0x0c},
    {VS_SCSP_CHECK_FM, 7, 0x0001, 0x0000, 0x0e},
    {VS_SCSP_CHECK_FM, 7, 0xf000, 0x0000, 0x0e},
    {VS_SCSP_CHECK_RESERVED_10, 8, 0x8000, 0x0000, 0x10},
    {VS_SCSP_CHECK_RESERVED_10, 8, 0x0400, 0x0000, 0x10},
    {VS_SCSP_CHECK_OCT_NEGATIVE, 8, 0x7800, 0x3800, 0x10},
    {VS_SCSP_CHECK_OCT_NEGATIVE, 8, 0x4000, 0x0000, 0x10},
    {VS_SCSP_CHECK_FNS, 8, 0x0001, 0x0000, 0x10},
    {VS_SCSP_CHECK_FNS, 8, 0x0b8d, 0x0800, 0x10},
    {VS_SCSP_CHECK_LFO, 9, 0x0001, 0x0000, 0x12},
    {VS_SCSP_CHECK_LFO, 9, 0x8000, 0x0000, 0x12},
    {VS_SCSP_CHECK_DSP_INPUT, 10, 0x0008, 0x0000, 0x14},
    {VS_SCSP_CHECK_DSP_INPUT, 10, 0x0001, 0x0000, 0x14},
    {VS_SCSP_CHECK_DSP_SEND, 11, 0xe020, 0xe000, 0x16},
    {VS_SCSP_CHECK_DSP_SEND, 11, 0xe001, 0xe000, 0x16},
    {VS_SCSP_CHECK_DIPAN_ODD, 11, 0xe100, 0xe200, 0x16},
    {VS_SCSP_CHECK_DIPAN_ODD, 11, 0xfd00, 0xff00, 0x16},
};

enum { FC_REFUSE, FC_ADMIT, FC_MASK_ONLY, FC_MASK_OTHERS };

/* Witness, then the candidate slot with the row applied (the good value in
 * FC_ADMIT), the skip mask for the mode, and the KYONEX store on the candidate
 * whose staged +00 carries KYONB. The pre-store +00 is unkeyed, so a refusal
 * that kept the staged word would change the register file. */
static int fc_run_row(const fc_row *row, unsigned slot, unsigned mode)
{
    uint16_t w[VS_SCSP_SLOT_WORDS];
    uint32_t fault_address;
    vs_guest_fault_kind kind;
    memcpy(w, fc_admitted, sizeof w);
    /* A normal loop with LEA 0 already fails the +04 order check, so the LEA 0
     * row uses loop-off to reach its own +06 check. */
    if (row->check == VS_SCSP_CHECK_LEA_ZERO) w[0] = 0x0800;
    w[row->word] = mode == FC_ADMIT ? row->good : row->bad;
    FC_CHECK(fc_load() && fc_witness());
    FC_CHECK(fc_program(slot, w, (uint16_t)(w[0] & ~0x0800U)));
    if (mode == FC_MASK_ONLY) fc_m->scsp.test_skip_mask = row->check;
    if (mode == FC_MASK_OTHERS) fc_m->scsp.test_skip_mask = VS_SCSP_CHECK_ALL & ~row->check;
    memcpy(fc_before, &fc_m->scsp, sizeof *fc_before);
    kind = fc_kyonex(slot, w[0], &fault_address);
    if (mode == FC_REFUSE || mode == FC_MASK_OTHERS) {
        FC_CHECK(kind == VS_GUEST_FAULT_AUDIO_UNSUPPORTED);
        FC_CHECK(fault_address == FC_SLOT(slot) + row->offset);
        FC_CHECK(fc_unchanged());
        return 1;
    }
    FC_CHECK(kind == VS_GUEST_FAULT_NONE);
    FC_CHECK(fc_m->scsp.slot[slot].state == VS_SCSP_PLAYING && fc_m->scsp.slot[slot].pos == 0U);
    FC_CHECK(fc_m->scsp.slot_reg[slot][0] == (uint16_t)(w[0] & ~0x1000U));
    FC_CHECK(fc_m->scsp.slot[FC_WITNESS].state == VS_SCSP_IDLE);
    /* Masked or not, the started configuration renders without leaving RAM. */
    FC_CHECK(fc_advance(2048));
    return 1;
}

static int fc_check_matrix(void)
{
    uint32_t seen = 0;
    for (size_t i = 0; i < sizeof fc_rows / sizeof fc_rows[0]; ++i) {
        const unsigned slot = (unsigned)(i % FC_WITNESS);
        for (unsigned mode = FC_REFUSE; mode <= FC_MASK_OTHERS; ++mode) {
            if (!fc_run_row(&fc_rows[i], slot, mode)) {
                fprintf(stderr, "audio_fault_contract: row %zu (check 0x%06x, word +%02x) mode %u failed\n",
                        i, (unsigned)fc_rows[i].check, 2U * fc_rows[i].word, mode);
                return 0;
            }
        }
        seen |= fc_rows[i].check;
    }
    /* Every check bit has a row; each bit is a single check. */
    FC_CHECK(seen == VS_SCSP_CHECK_ALL);
    return 1;
}

/* Ascending slot then word order: slot 2 (+0E) is named before slot 5 (+12);
 * a valid slot 0 beside an invalid slot 1 starts neither. */
static int fc_check_attribution(void)
{
    uint16_t w[VS_SCSP_SLOT_WORDS];
    uint32_t fault_address;
    FC_CHECK(fc_load() && fc_witness());
    memcpy(w, fc_admitted, sizeof w);
    w[9] = 0x0001;
    FC_CHECK(fc_program(5, w, w[0]));
    memcpy(w, fc_admitted, sizeof w);
    w[7] = 0x0001;
    FC_CHECK(fc_program(2, w, w[0]));
    memcpy(fc_before, &fc_m->scsp, sizeof *fc_before);
    FC_CHECK(fc_kyonex(5, fc_admitted[0], &fault_address) == VS_GUEST_FAULT_AUDIO_UNSUPPORTED);
    FC_CHECK(fault_address == FC_SLOT(2) + 0x0eU && fc_unchanged());

    FC_CHECK(fc_load() && fc_witness());
    FC_CHECK(fc_program(0, fc_admitted, fc_admitted[0]));
    memcpy(w, fc_admitted, sizeof w);
    w[10] = 0x0008;
    FC_CHECK(fc_program(1, w, w[0]));
    memcpy(fc_before, &fc_m->scsp, sizeof *fc_before);
    FC_CHECK(fc_kyonex(0, fc_admitted[0], &fault_address) == VS_GUEST_FAULT_AUDIO_UNSUPPORTED);
    FC_CHECK(fault_address == FC_SLOT(1) + 0x14U && fc_unchanged());
    FC_CHECK(fc_m->scsp.slot[0].state == VS_SCSP_IDLE && fc_m->scsp.slot[1].state == VS_SCSP_IDLE);
    return 1;
}

/* KYONB=1 starts IDLE slots only: PLAYING continues, ENDED stays ENDED; a
 * KYONB=0 KYONEX idles both, and a KYONB=1 KYONEX then starts at index 0. */
static int fc_check_state_machine(void)
{
    uint16_t w[VS_SCSP_SLOT_WORDS];
    uint32_t fault_address;
    vs_scsp *s = &fc_m->scsp;
    FC_CHECK(fc_load());
    FC_CHECK(fc_program(0, fc_admitted, fc_admitted[0]));
    memcpy(w, fc_admitted, sizeof w);
    w[3] = 0x0001;
    FC_CHECK(fc_program(1, w, 0x0800));
    FC_CHECK(fc_kyonex(0, fc_admitted[0], &fault_address) == VS_GUEST_FAULT_NONE);
    FC_CHECK(fc_advance(1536));
    FC_CHECK(s->slot[0].state == VS_SCSP_PLAYING && s->slot[0].pos == 3U);
    FC_CHECK(s->slot[1].state == VS_SCSP_ENDED);
    FC_CHECK(fc_kyonex(0, fc_admitted[0], &fault_address) == VS_GUEST_FAULT_NONE);
    FC_CHECK(fc_kyonex(1, 0x0800, &fault_address) == VS_GUEST_FAULT_NONE);
    FC_CHECK(s->slot[0].state == VS_SCSP_PLAYING && s->slot[0].pos == 3U);
    FC_CHECK(s->slot[1].state == VS_SCSP_ENDED);
    FC_CHECK(fc_store(FC_SLOT(0), 0x0020) && fc_store(FC_SLOT(1), 0x0000));
    FC_CHECK(fc_kyonex(7, 0x0000, &fault_address) == VS_GUEST_FAULT_NONE);
    FC_CHECK(s->slot[0].state == VS_SCSP_IDLE && s->slot[1].state == VS_SCSP_IDLE);
    FC_CHECK(fc_kyonex(0, fc_admitted[0], &fault_address) == VS_GUEST_FAULT_NONE);
    FC_CHECK(s->slot[0].state == VS_SCSP_PLAYING && s->slot[0].pos == 0U);
    FC_CHECK(s->slot[1].state == VS_SCSP_IDLE);
    FC_CHECK(fc_kyonex(1, 0x0800, &fault_address) == VS_GUEST_FAULT_NONE);
    FC_CHECK(s->slot[1].state == VS_SCSP_PLAYING && s->slot[1].pos == 0U);
    return 1;
}

/* Latched at KYONEX: SA/LSA/LEA, loop mode, width, step and the gain shifts and
 * mutes; later slot-word stores change only the register file. */
static int fc_latch(const uint16_t *w, vs_scsp_slot *out)
{
    uint32_t fault_address;
    FC_CHECK(fc_load());
    FC_CHECK(fc_program(4, w, w[0]));
    FC_CHECK(fc_kyonex(4, w[0], &fault_address) == VS_GUEST_FAULT_NONE);
    FC_CHECK(fc_m->scsp.slot[4].state == VS_SCSP_PLAYING);
    *out = fc_m->scsp.slot[4];
    return 1;
}

static int fc_check_latch(void)
{
    uint16_t w[VS_SCSP_SLOT_WORDS];
    vs_scsp_slot slot;
    /* TL 0x90, DISDL 6, DIPAN 0x04 (left attenuated by 2): left 9+1+2, right 9+1. */
    memcpy(w, fc_admitted, sizeof w);
    w[0] = 0x0811;
    w[1] = 0x2000;
    w[2] = 0x0003;
    w[3] = 0x0040;
    w[6] = 0x0090;
    w[8] = 0x1800;
    w[11] = 0xc400;
    FC_CHECK(fc_latch(w, &slot));
    FC_CHECK(slot.sa == 0x12000U && slot.lsa == 3U && slot.lea == 0x40U && slot.lpctl == 0U && slot.pcm8 == 1U);
    FC_CHECK(slot.step == 8U && slot.pos == 0U);
    FC_CHECK(slot.shift_l == 12U && slot.shift_r == 10U && !slot.mute_l && !slot.mute_r);
    FC_CHECK(fc_store(FC_SLOT(4) + 0x06U, 0x0010) && fc_store(FC_SLOT(4) + 0x16U, 0x0000) &&
             fc_store(FC_SLOT(4) + 0x10U, 0x0000));
    FC_CHECK(fc_m->scsp.slot_reg[4][3] == 0x0010U && fc_m->scsp.slot[4].lea == 0x40U);
    FC_CHECK(fc_m->scsp.slot[4].shift_l == 12U && fc_m->scsp.slot[4].step == 8U);
    /* SDIR=1 admits a non-stub EG and TL bits 0-3 and latches no TL shift. */
    memcpy(w, fc_admitted, sizeof w);
    w[4] = 0x1234;
    w[5] = 0x0000;
    w[6] = 0x01f5;
    w[8] = 0x3800;
    FC_CHECK(fc_latch(w, &slot));
    FC_CHECK(slot.shift_l == 0U && slot.shift_r == 0U && slot.step == 128U && slot.lpctl == 1U);
    /* DIPAN 0x1F mutes the right side only; DISDL 0 mutes both. */
    memcpy(w, fc_admitted, sizeof w);
    w[11] = 0xff00;
    FC_CHECK(fc_latch(w, &slot));
    FC_CHECK(!slot.mute_l && slot.mute_r && slot.shift_l == 0U);
    w[11] = 0x0f00;
    FC_CHECK(fc_latch(w, &slot));
    FC_CHECK(slot.mute_l && slot.mute_r);
    /* DIPAN 0x12 attenuates the right side by 1 with DISDL 5 adding 2 to both. */
    w[11] = 0xb200;
    FC_CHECK(fc_latch(w, &slot));
    FC_CHECK(slot.shift_l == 2U && slot.shift_r == 3U && !slot.mute_l && !slot.mute_r);
    return 1;
}

/* Masked configurations stay defined: LPCTL 2/3 loop-off, OCT 8..15 step 1,
 * TL bits 3:0 ignored, odd DIPAN n shifts by n>>1. */
static int fc_masked_latch(uint32_t mask, unsigned word, uint16_t value, vs_scsp_slot *out)
{
    uint16_t w[VS_SCSP_SLOT_WORDS];
    uint32_t fault_address;
    memcpy(w, fc_admitted, sizeof w);
    w[word] = value;
    FC_CHECK(fc_load());
    fc_m->scsp.test_skip_mask = mask;
    FC_CHECK(fc_program(6, w, w[0]));
    FC_CHECK(fc_kyonex(6, w[0], &fault_address) == VS_GUEST_FAULT_NONE);
    *out = fc_m->scsp.slot[6];
    return 1;
}

static int fc_check_skip_mask(void)
{
    vs_scsp_slot slot;
    FC_CHECK(fc_masked_latch(VS_SCSP_CHECK_LPCTL, 0, 0x0860, &slot) && slot.lpctl == 0U);
    FC_CHECK(fc_masked_latch(VS_SCSP_CHECK_LPCTL, 0, 0x0840, &slot) && slot.lpctl == 0U);
    FC_CHECK(fc_masked_latch(VS_SCSP_CHECK_OCT_NEGATIVE, 8, 0x7800, &slot) && slot.step == 1U);
    FC_CHECK(fc_masked_latch(VS_SCSP_CHECK_OCT_NEGATIVE, 8, 0x4000, &slot) && slot.step == 1U);
    FC_CHECK(fc_masked_latch(VS_SCSP_CHECK_FNS, 8, 0x0b8d, &slot) && slot.step == 2U);
    FC_CHECK(fc_masked_latch(VS_SCSP_CHECK_TL_LOW, 6, 0x001f, &slot) && slot.shift_l == 1U && slot.shift_r == 1U);
    FC_CHECK(fc_masked_latch(VS_SCSP_CHECK_DIPAN_ODD, 11, 0xe300, &slot) && slot.shift_l == 1U &&
             slot.shift_r == 0U && !slot.mute_l);
    /* A masked LEA 0 (and the order check it fails) plays index 0 for one frame
     * and ends, since lsa >= lea plays as loop-off; nothing reads past RAM. */
    FC_CHECK(fc_masked_latch(VS_SCSP_CHECK_LEA_ZERO | VS_SCSP_CHECK_LOOP_ORDER, 3, 0x0000, &slot) &&
             fc_advance(1024));
    FC_CHECK(fc_m->scsp.slot[6].state == VS_SCSP_ENDED);
    /* Reset and load both clear the mask. */
    fc_m->scsp.test_skip_mask = VS_SCSP_CHECK_ALL;
    FC_CHECK(vs_instance_reset(fc_m) == VS_OK && fc_m->scsp.test_skip_mask == 0U);
    fc_m->scsp.test_skip_mask = VS_SCSP_CHECK_ALL;
    FC_CHECK(fc_load());
    return 1;
}

/* ---- AUD-08 through guest programs ---- */

/* Appended after GRAPHICS_LIMIT; pinned here as well as in audio_access_contract. */
_Static_assert(VS_GUEST_FAULT_GRAPHICS_LIMIT == 12, "fault ordinal 12");
_Static_assert(VS_GUEST_FAULT_AUDIO_ACCESS_WIDTH == 13, "fault ordinal 13");
_Static_assert(VS_GUEST_FAULT_AUDIO_UNADMITTED == 14, "fault ordinal 14");
_Static_assert(VS_GUEST_FAULT_AUDIO_UNINITIALIZED == 15, "fault ordinal 15");
_Static_assert(VS_GUEST_FAULT_AUDIO_UNSUPPORTED == 16, "fault ordinal 16");

#define FC_RAM VS_SCSP_RAM_BASE
#define FC_COMREG UINT32_C(0x2010001f)
#define FC_SENTINEL UINT32_C(0xa5a5c3c3)
/* MOV.x width codes: the low nibble of the 0x2nm0..2 stores and 0x6nm0..2 loads. */
enum { FC_BYTE = 0, FC_WORD = 1, FC_LONG = 2 };

/* An fc_ copy of the literal encoder in tests/smpc_contract.c (pc-relative
 * MOV.L with a pool fixup), not that file. Every executed instruction is one
 * tick, so fc_ticks is the ordinal of the last executed instruction emitted;
 * fc_at and fc_tick_at name the access under test (the last one marked). */
static uint16_t fc_words[4096];
static uint8_t fc_image[sizeof fc_words], fc_twin[sizeof fc_words];
static uint32_t fc_lits[128];
static size_t fc_cursor, fc_loads[128], fc_nlit, fc_pooled, fc_at;
static uint64_t fc_ticks, fc_tick_at;
static int fc_bad;

static void fc_begin(void)
{
    fc_cursor = fc_nlit = fc_pooled = fc_at = 0;
    fc_ticks = fc_tick_at = 0;
    fc_bad = 0;
}

static void fc_emit(uint16_t word)
{
    if (fc_cursor < sizeof fc_words / sizeof fc_words[0]) fc_words[fc_cursor++] = word;
    else fc_bad = 1;
}

static void fc_op(uint16_t word)
{
    fc_emit(word);
    ++fc_ticks;
}

/* MOV.L @(disp,PC),Rn; the displacement is fixed up when the pool is placed. */
static void fc_lit(unsigned reg, uint32_t value)
{
    if (fc_nlit >= sizeof fc_lits / sizeof fc_lits[0]) {
        fc_bad = 1;
        return;
    }
    fc_loads[fc_nlit] = fc_cursor;
    fc_lits[fc_nlit++] = value;
    fc_op((uint16_t)(0xd000U | (reg << 8)));
}

static void fc_mark(uint16_t opcode)
{
    fc_at = fc_cursor;
    fc_op(opcode);
    fc_tick_at = fc_ticks;
}

/* R1 = address, R0 = value, then the marked MOV.x R0,@R1: three ticks. */
static void fc_st(uint32_t address, uint32_t value, unsigned width)
{
    fc_lit(1, address);
    fc_lit(0, value);
    fc_mark((uint16_t)(0x2100U | width));
}

/* R5 = sentinel, R1 = address, then the marked MOV.W @R1,R5: three ticks. */
static void fc_ld(uint32_t address)
{
    fc_lit(5, FC_SENTINEL);
    fc_lit(1, address);
    fc_mark(0x6511);
}

static void fc_nops(uint64_t n)
{
    while (n-- != 0U) fc_op(0x0009);
}

/* Places the pending literals in a 4-byte aligned pool. With skip, a BRA over
 * the pool and its NOP delay slot come first (two ticks). A displacement past
 * the 8-bit MOV.L reach (1020 bytes) or the buffer marks the program bad. */
static void fc_pool(int skip)
{
    const size_t bra = fc_cursor;
    if (fc_cursor + 3U + 2U * (fc_nlit - fc_pooled) > sizeof fc_words / sizeof fc_words[0]) {
        fc_bad = 1;
        return;
    }
    if (skip) {
        fc_op(0xa000);
        fc_op(0x0009);
    }
    if (fc_cursor & 1U) fc_emit(0x0009);
    for (size_t i = fc_pooled; i < fc_nlit; ++i) {
        const uint32_t target = FC_BASE + (uint32_t)(fc_cursor * 2U);
        const uint32_t origin = (FC_BASE + (uint32_t)(fc_loads[i] * 2U) + 4U) & ~UINT32_C(3);
        const uint32_t disp = (target - origin) / 4U;
        if (disp > 0xffU) fc_bad = 1;
        fc_words[fc_loads[i]] |= (uint16_t)(disp & 0xffU);
        fc_emit((uint16_t)(fc_lits[i] >> 16));
        fc_emit((uint16_t)fc_lits[i]);
    }
    fc_pooled = fc_nlit;
    if (skip) fc_words[bra] |= (uint16_t)((fc_cursor - bra - 2U) & 0x7ffU);
}

/* BRA self with a NOP delay slot, the remaining pool, then the image; 0 when
 * the program is bad. */
static size_t fc_finish(void)
{
    fc_emit(0xaffe);
    fc_emit(0x0009);
    fc_pool(0);
    if (fc_bad) return 0;
    for (size_t i = 0; i < fc_cursor; ++i) {
        fc_image[2U * i] = (uint8_t)(fc_words[i] >> 8);
        fc_image[2U * i + 1U] = (uint8_t)fc_words[i];
    }
    return fc_cursor * 2U;
}

static uint32_t fc_pc(size_t at) { return FC_BASE + (uint32_t)(at * 2U); }

static int fc_put(vs_instance *m, const uint8_t *image, size_t size)
{
    return size != 0U && vs_instance_load_direct(m, image, size, FC_BASE, FC_BASE) == VS_OK;
}

/* Exactly ticks ticks, budget exhausted, no fault. */
static int fc_go(vs_instance *m, uint64_t ticks)
{
    vs_advance_result r;
    return vs_instance_advance(m, ticks, &r) == VS_OK && r.stop_reason == VS_ADVANCE_STOP_BUDGET_EXHAUSTED &&
           r.consumed_ticks == ticks && r.fault_kind == VS_GUEST_FAULT_NONE;
}

static void fc_snap(const vs_instance *m)
{
    memcpy(fc_before, &m->scsp, sizeof *fc_before);
    memcpy(fc_cpu, &m->cpus[0], sizeof *fc_cpu);
}

/* The next tick is the marked access. It must fault with kind at address,
 * report that instruction's pc and opcode, consume exactly that tick, commit
 * nothing in the CPU (registers, pc, T) and stay sticky. */
static int fc_fault(vs_instance *m, vs_guest_fault_kind kind, uint32_t address)
{
    vs_advance_result r;
    const uint64_t total = m->diagnostic_ticks + 1U;
    FC_CHECK(total == fc_tick_at);
    FC_CHECK(vs_instance_advance(m, 4096, &r) == VS_OK);
    if (r.stop_reason != VS_ADVANCE_STOP_GUEST_FAULT || r.fault_kind != kind || r.fault_address != address ||
        r.fault_pc != fc_pc(fc_at) || r.fault_opcode != fc_words[fc_at] || r.consumed_ticks != 1U ||
        r.total_ticks != total || !r.fault_pc_valid || !r.fault_address_valid || !r.fault_opcode_valid) {
        fprintf(stderr, "audio_fault_contract: expected kind %d at %08x pc %08x; got stop %d kind %d pc %08x "
                "opcode %04x address %08x ticks %llu\n", (int)kind, (unsigned)address, (unsigned)fc_pc(fc_at),
                (int)r.stop_reason, (int)r.fault_kind, (unsigned)r.fault_pc, (unsigned)r.fault_opcode,
                (unsigned)r.fault_address, (unsigned long long)r.consumed_ticks);
        return 0;
    }
    FC_CHECK(memcmp(&m->cpus[0], fc_cpu, sizeof *fc_cpu) == 0);
    FC_CHECK(vs_instance_advance(m, 4096, &r) == VS_OK && r.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT &&
             r.consumed_ticks == 0U && r.total_ticks == total);
    return 1;
}

/* Loads the program just built, steps to the tick before the marked access
 * with an exact budget, snapshots, and requires the access to fault. */
static int fc_refuse(vs_instance *m, size_t size, vs_guest_fault_kind kind, uint32_t address)
{
    FC_CHECK(fc_put(m, fc_image, size) && fc_tick_at != 0U && fc_go(m, fc_tick_at - 1U));
    fc_snap(m);
    return fc_fault(m, kind, address);
}

/* Off a frame boundary a refusal leaves vs_scsp byte-equal to the snapshot
 * taken before the access, except the frame-clock carry, which the faulting
 * tick still advances by one (docs/audio-profile.md row postconditions). */
static int fc_kept(const vs_instance *m)
{
    memcpy(fc_expect, fc_before, sizeof *fc_expect);
    FC_CHECK(fc_expect->carry + 1U < VS_AUDIO_TICKS_PER_FRAME);
    ++fc_expect->carry;
    FC_CHECK(memcmp(fc_expect, &m->scsp, sizeof *fc_expect) == 0);
    return 1;
}

/* Drains and requires exactly n frames from id 0: all zero, or the tracer's
 * L == R 0x1234 (even index), 0x5678 (odd index). */
static int fc_drained(vs_instance *m, uint32_t n, int tracer)
{
    int16_t lr[2 * 16];
    vs_audio_read_info info;
    FC_CHECK(n <= 16U && vs_instance_audio_read(m, lr, 16, &info) == VS_OK);
    FC_CHECK(info.frames == n && (n == 0U || info.first_frame_id == 0U));
    for (uint32_t f = 0; f < n; ++f) {
        const int16_t expected = !tracer ? 0 : (int16_t)((f & 1U) ? 0x5678 : 0x1234);
        FC_CHECK(lr[2U * f] == expected && lr[2U * f + 1U] == expected);
    }
    return 1;
}

typedef struct {
    const char *name;
    unsigned word;
    uint16_t value;
} fc_feature;

/* One changed word each over the admitted slot 0 base; the +00 rows change the
 * word the KYONEX store itself carries. */
static const fc_feature fc_features[] = {
    {"FM +0E", 7, 0x1000},
    {"LFO +12", 9, 0x8000},
    {"noise SSCTL 1", 0, 0x08a0},
    {"SBCTL 1", 0, 0x0a20},
    {"reverse loop LPCTL 2", 0, 0x0840},
    {"alternating loop LPCTL 3", 0, 0x0860},
    {"DSP input +14", 10, 0x0008},
    {"DSP send EFSDL 1", 11, 0xe020},
};

/* Init, MVOL Fh, the admitted slot 0 base (+02..+16, then +00 without KYONEX),
 * the changed word, then the marked KYONEX store: 16 stores, ordinal 48. */
static size_t fc_feature_program(const fc_feature *f)
{
    const uint16_t w00 = f->word == 0U ? f->value : fc_admitted[0];
    fc_begin();
    fc_st(FC_INIT, 0x0200, FC_WORD);
    fc_st(FC_INIT, 0x020f, FC_WORD);
    for (unsigned i = 1; i < VS_SCSP_SLOT_WORDS; ++i) fc_st(FC_SLOT(0) + 2U * i, fc_admitted[i], FC_WORD);
    fc_st(FC_SLOT(0), fc_admitted[0], FC_WORD);
    fc_st(FC_SLOT(0) + 2U * f->word, f->value, FC_WORD);
    fc_st(FC_SLOT(0), (uint32_t)w00 | 0x1000U, FC_WORD);
    return fc_finish();
}

static int fc_check_features(void)
{
    /* Admitted twin: the same program with +0E written 0 starts slot 0. */
    static const fc_feature twin = {"base", 7, 0x0000};
    FC_CHECK(fc_put(fc_m, fc_image, fc_feature_program(&twin)) && fc_tick_at == 48U);
    FC_CHECK(fc_go(fc_m, 48) && fc_m->scsp.slot[0].state == VS_SCSP_PLAYING && fc_m->scsp.slot[0].pos == 0U);
    for (size_t i = 0; i < sizeof fc_features / sizeof fc_features[0]; ++i) {
        const fc_feature *f = &fc_features[i];
        const size_t size = fc_feature_program(f);
        if (fc_tick_at != 48U ||
            !fc_refuse(fc_m, size, VS_GUEST_FAULT_AUDIO_UNSUPPORTED, FC_SLOT(0) + 2U * f->word) ||
            !fc_kept(fc_m) || fc_m->scsp.slot[0].state != VS_SCSP_IDLE || !fc_drained(fc_m, 0, 0)) {
            fprintf(stderr, "audio_fault_contract: feature %s failed\n", f->name);
            return 0;
        }
    }
    return 1;
}

/* Common words and the undescribed span: guest stores and loads after init. */
static const uint32_t fc_common[] = {
    UINT32_C(0x25b00402), /* first word after +400 (ring buffer) */
    UINT32_C(0x25b00412), /* DMA */
    UINT32_C(0x25b00418), /* timer A */
    UINT32_C(0x25b0041e), /* sound-CPU interrupt enable */
    UINT32_C(0x25b0042a), /* main-CPU interrupt enable */
    UINT32_C(0x25b00700), /* DSP span (undescribed, not admitted) */
};

static int fc_check_common_words(void)
{
    for (size_t i = 0; i < sizeof fc_common / sizeof fc_common[0]; ++i) {
        for (int load = 0; load < 2; ++load) {
            fc_begin();
            fc_st(FC_INIT, 0x0200, FC_WORD);
            if (load) fc_ld(fc_common[i]);
            else fc_st(fc_common[i], 0x0001, FC_WORD);
            if (!fc_refuse(fc_m, fc_finish(), VS_GUEST_FAULT_AUDIO_UNSUPPORTED, fc_common[i]) ||
                !fc_kept(fc_m) || (load && fc_m->cpus[0].registers[5] != FC_SENTINEL)) {
                fprintf(stderr, "audio_fault_contract: common %08x %s failed\n", (unsigned)fc_common[i],
                        load ? "load" : "store");
                return 0;
            }
        }
    }
    return 1;
}

/* Direct seam sweep of every even word 0x25B00402..0x25B00EE2 after init: a
 * refused write changes nothing and a refused read leaves *value unwritten. */
static int fc_check_common_sweep(void)
{
    uint32_t words = 0;
    FC_CHECK(fc_load());
    memcpy(fc_before, &fc_m->scsp, sizeof *fc_before);
    for (uint32_t a = VS_SCSP_REG_BASE + 0x402U; a <= VS_SCSP_REG_BASE + 0xee2U; a += 2U, ++words) {
        uint32_t fault_address = 0;
        uint16_t value = 0x5a5a;
        FC_CHECK(vs_scsp_write16(&fc_m->scsp, a, 2, 0xffff, &fault_address) == VS_GUEST_FAULT_AUDIO_UNSUPPORTED);
        FC_CHECK(fault_address == a && fc_unchanged());
        fault_address = 0;
        FC_CHECK(vs_scsp_read16(&fc_m->scsp, a, 2, &value, &fault_address) == VS_GUEST_FAULT_AUDIO_UNSUPPORTED);
        FC_CHECK(fault_address == a && value == 0x5a5a);
    }
    FC_CHECK(words == (0xee2U - 0x402U) / 2U + 1U && fc_unchanged());
    return 1;
}

/* SNDON/SNDOFF byte stores to COMREG: AUDIO_UNSUPPORTED only on profile 5;
 * profiles 3 and 4 keep their pre-Phase-16 DATA_RANGE at the same address. */
static int fc_check_sndon(void)
{
    static const struct {
        vs_profile_id profile;
        uint8_t value;
        vs_guest_fault_kind kind;
    } rows[] = {
        {VS_PROFILE_DIRECT_LOAD_AUDIO, 0x06, VS_GUEST_FAULT_AUDIO_UNSUPPORTED},
        {VS_PROFILE_DIRECT_LOAD_AUDIO, 0x07, VS_GUEST_FAULT_AUDIO_UNSUPPORTED},
        {VS_PROFILE_DIRECT_LOAD, 0x06, VS_GUEST_FAULT_DATA_RANGE},
        {VS_PROFILE_DIRECT_LOAD, 0x07, VS_GUEST_FAULT_DATA_RANGE},
        {VS_PROFILE_DIRECT_LOAD_GRAPHICS, 0x06, VS_GUEST_FAULT_DATA_RANGE},
        {VS_PROFILE_DIRECT_LOAD_GRAPHICS, 0x07, VS_GUEST_FAULT_DATA_RANGE},
    };
    for (size_t i = 0; i < sizeof rows / sizeof rows[0]; ++i) {
        vs_instance *m = NULL;
        int ok;
        fc_begin();
        fc_st(FC_COMREG, rows[i].value, FC_BYTE);
        ok = vs_instance_create(rows[i].profile, &m) == VS_OK && fc_tick_at == 3U &&
             fc_refuse(m, fc_finish(), rows[i].kind, FC_COMREG) &&
             (rows[i].profile != VS_PROFILE_DIRECT_LOAD_AUDIO || fc_kept(m)) && m->smpc_pending == 0U;
        (void)vs_instance_destroy(&m);
        if (!ok) {
            fprintf(stderr, "audio_fault_contract: sndon row %zu (profile %d, 0x%02x) failed\n", i,
                    (int)rows[i].profile, rows[i].value);
            return 0;
        }
    }
    return 1;
}

static uint64_t fc_keyon_tick;

/* Shared no-partial-frame setup. The Plan 01 tracer keys slot 0 at ordinal 36
 * (frames alternate 0x1234, 0x5678 from frame 0). Slot 1 then takes the
 * admitted base with KYONB and +0E = 0x1000 (FM), stored raw, so it stays
 * IDLE. R2/R3 take the KYONEX address and value, the pool is flushed behind a
 * BRA (so every MOV.L stays in reach), NOPs pad, and the refused second KYONEX
 * (MOV.W R3,@R2) lands at ordinal t. */
static size_t fc_partial_program(uint64_t t)
{
    fc_begin();
    fc_st(FC_INIT, 0x0200, FC_WORD);
    fc_st(FC_RAM, 0x1234, FC_WORD);
    fc_st(FC_RAM + 2U, 0x5678, FC_WORD);
    fc_st(FC_SLOT(0), 0x0820, FC_WORD);
    fc_st(FC_SLOT(0) + 0x02U, 0x0000, FC_WORD);
    fc_st(FC_SLOT(0) + 0x04U, 0x0000, FC_WORD);
    fc_st(FC_SLOT(0) + 0x06U, 0x0002, FC_WORD);
    fc_st(FC_SLOT(0) + 0x08U, 0x001f, FC_WORD);
    fc_st(FC_SLOT(0) + 0x0aU, 0x3c1f, FC_WORD);
    fc_st(FC_SLOT(0) + 0x16U, 0xe000, FC_WORD);
    fc_st(FC_INIT, 0x020f, FC_WORD);
    fc_st(FC_SLOT(0), 0x1820, FC_WORD);
    fc_keyon_tick = fc_ticks;
    for (unsigned i = 1; i < VS_SCSP_SLOT_WORDS; ++i) fc_st(FC_SLOT(1) + 2U * i, fc_admitted[i], FC_WORD);
    fc_st(FC_SLOT(1), fc_admitted[0], FC_WORD);
    fc_st(FC_SLOT(1) + 0x0eU, 0x1000, FC_WORD);
    fc_lit(2, FC_SLOT(0));
    fc_lit(3, 0x1820);
    fc_pool(1);
    if (fc_ticks != 79U || t <= fc_ticks) return 0;
    fc_nops(t - fc_ticks - 1U);
    fc_mark(0x2231);
    return fc_finish();
}

/* Runs to tick t - 1 and refuses the KYONEX at tick t (fault 0x25B0002E, the
 * KYONEX MOV.W); returns with fc_before holding the tick t - 1 snapshot. */
static int fc_partial_refusal(uint64_t t)
{
    const uint64_t before = (t - 1U) / VS_AUDIO_TICKS_PER_FRAME;
    const size_t size = fc_partial_program(t);
    /* The encoder-computed ordinal of the refused store, before running. */
    FC_CHECK(size != 0U && fc_tick_at == t && fc_keyon_tick == 36U);
    FC_CHECK(fc_put(fc_m, fc_image, size) && fc_go(fc_m, t - 1U));
    FC_CHECK(fc_m->scsp.produced == before && vs_scsp_pending(&fc_m->scsp) == before &&
             vs_scsp_first_frame_id(&fc_m->scsp) == 0U);
    FC_CHECK(fc_m->scsp.slot[0].state == VS_SCSP_PLAYING && fc_m->scsp.slot[1].state == VS_SCSP_IDLE);
    FC_CHECK(fc_m->scsp.slot_reg[1][0] == 0x0820U && fc_m->scsp.slot_reg[1][7] == 0x1000U);
    fc_snap(fc_m);
    FC_CHECK(fc_fault(fc_m, VS_GUEST_FAULT_AUDIO_UNSUPPORTED, FC_SLOT(1) + 0x0eU));
    FC_CHECK(fc_m->diagnostic_ticks == t && fc_m->scsp.slot[1].state == VS_SCSP_IDLE);
    return 1;
}

/* Nothing after the fault: a further advance consumes 0 ticks and adds no frame. */
static int fc_no_growth(uint64_t frames)
{
    vs_advance_result r;
    FC_CHECK(vs_instance_advance(fc_m, 4096, &r) == VS_OK && r.consumed_ticks == 0U &&
             r.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT);
    FC_CHECK(fc_m->scsp.produced == frames && frames == fc_m->diagnostic_ticks / VS_AUDIO_TICKS_PER_FRAME);
    FC_CHECK(vs_scsp_pending(&fc_m->scsp) == 0U);
    return 1;
}

/* T = 1600 lies inside frame 3's interval 1537..2048: produced stays
 * floor(1600/512) = 3 = floor(1599/512) and no frame renders in the faulting tick. */
static int fc_check_no_partial_frame_inside(void)
{
    FC_CHECK(fc_partial_refusal(1600));
    FC_CHECK(fc_before->carry == 63U && fc_kept(fc_m));
    FC_CHECK(fc_m->scsp.produced == 3U && fc_m->scsp.produced == fc_before->produced);
    FC_CHECK(vs_scsp_pending(&fc_m->scsp) == vs_scsp_pending(fc_before));
    FC_CHECK(vs_scsp_first_frame_id(&fc_m->scsp) == vs_scsp_first_frame_id(fc_before));
    FC_CHECK(fc_drained(fc_m, 3, 1));
    return fc_no_growth(3);
}

/* T = 2048 is frame 3's boundary: produced goes from floor(2047/512) = 3 to
 * floor(2048/512) = 4, exactly one frame, rendered from pre-fault state (slot 0
 * index 1); slot 1 never sounds and only slot 0's position advanced. */
static int fc_check_no_partial_frame_boundary(void)
{
    FC_CHECK(fc_partial_refusal(2048));
    FC_CHECK(fc_before->carry == 511U && fc_before->produced == 3U && fc_before->slot[0].pos == 1U);
    memcpy(fc_expect, fc_before, sizeof *fc_expect);
    fc_expect->carry = 0;
    fc_expect->fifo[3][0] = fc_expect->fifo[3][1] = 0x5678;
    fc_expect->count = 4;
    fc_expect->produced = 4;
    fc_expect->slot[0].pos = 0;
    FC_CHECK(memcmp(fc_expect, &fc_m->scsp, sizeof *fc_expect) == 0);
    FC_CHECK(memcmp(fc_m->scsp.slot_reg, fc_before->slot_reg, sizeof fc_before->slot_reg) == 0);
    FC_CHECK(memcmp(fc_m->scsp.ram, fc_before->ram, sizeof fc_before->ram) == 0);
    FC_CHECK(memcmp(&fc_m->scsp.slot[1], &fc_before->slot[1], sizeof fc_before->slot[1]) == 0);
    FC_CHECK(fc_drained(fc_m, 4, 1));
    return fc_no_growth(4);
}

/* ---- D-17 mutation controls: the skip mask and paired programs ---- */

/* A 16-bit normal loop over four samples at 0x1000 (LSA 0, LEA 4, EG stub,
 * TL 0, DISDL 7 centre), which the validator admits. */
static const uint16_t fc_mbase[VS_SCSP_SLOT_WORDS] = {
    0x0820, 0x1000, 0x0000, 0x0004, 0x001f, 0x3c1f, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xe000,
};
static const uint16_t fc_msamples[4] = {0x1000, 0x2000, 0x3000, 0x4000};
/* Leading NOPs place KYONEX at ordinal 607, after frame 0, so the refused
 * stream is one counted zero frame. */
#define FC_MPAD 550U
#define FC_MKEYON 607U

typedef struct {
    uint32_t check;
    unsigned word;      /* violating word index */
    uint16_t bad, good; /* violating and admitted values, one field apart */
    uint32_t offset;    /* the word the fault names */
    int effect;         /* the latch uses the field: masked frames differ from the twin's too */
} fc_mutation;

/* One row per VS_SCSP_CHECK_* bit, in validator order. */
static const fc_mutation fc_mutations[] = {
    {VS_SCSP_CHECK_RESERVED_00, 0, 0x2820, 0x0820, 0x00, 0},
    {VS_SCSP_CHECK_SBCTL, 0, 0x0a20, 0x0820, 0x00, 0},
    {VS_SCSP_CHECK_SSCTL, 0, 0x08a0, 0x0820, 0x00, 0},
    {VS_SCSP_CHECK_LPCTL, 0, 0x0840, 0x0820, 0x00, 1},
    {VS_SCSP_CHECK_SA_PARITY, 1, 0x1001, 0x1000, 0x02, 1},
    {VS_SCSP_CHECK_LOOP_ORDER, 2, 0x0004, 0x0003, 0x04, 1},
    {VS_SCSP_CHECK_LEA_ZERO, 3, 0x0000, 0x0004, 0x06, 1},
    {VS_SCSP_CHECK_RANGE, 0, 0x0828, 0x0827, 0x06, 1},
    {VS_SCSP_CHECK_EG_08, 4, 0x001e, 0x001f, 0x08, 0},
    {VS_SCSP_CHECK_EG_0A, 5, 0x3c1e, 0x3c1f, 0x0a, 0},
    {VS_SCSP_CHECK_RESERVED_0C, 6, 0x0400, 0x0000, 0x0c, 0},
    {VS_SCSP_CHECK_STWINH, 6, 0x0200, 0x0000, 0x0c, 0},
    {VS_SCSP_CHECK_TL_LOW, 6, 0x0011, 0x0010, 0x0c, 0},
    {VS_SCSP_CHECK_FM, 7, 0x1000, 0x0000, 0x0e, 0},
    {VS_SCSP_CHECK_RESERVED_10, 8, 0x0400, 0x0000, 0x10, 0},
    {VS_SCSP_CHECK_OCT_NEGATIVE, 8, 0x4800, 0x0800, 0x10, 1},
    {VS_SCSP_CHECK_FNS, 8, 0x0001, 0x0000, 0x10, 0},
    {VS_SCSP_CHECK_LFO, 9, 0x8000, 0x0000, 0x12, 0},
    {VS_SCSP_CHECK_DSP_INPUT, 10, 0x0008, 0x0000, 0x14, 0},
    {VS_SCSP_CHECK_DSP_SEND, 11, 0xe020, 0xe000, 0x16, 0},
    {VS_SCSP_CHECK_DIPAN_ODD, 11, 0xe300, 0xe200, 0x16, 0},
};

/* The row's slot words. A normal loop with LEA 0 also fails the +04 order
 * check, so the LEA 0 row runs as loop-off to reach its own +06 check. */
static void fc_mutation_words(const fc_mutation *row, int bad, uint16_t *w)
{
    memcpy(w, fc_mbase, sizeof fc_mbase);
    if (row->check == VS_SCSP_CHECK_LEA_ZERO) w[0] = 0x0800;
    w[row->word] = bad ? row->bad : row->good;
}

/* NOPs, init, MVOL Fh, the samples, the slot words (+02..+16, then +00), then
 * the marked KYONEX store at ordinal 607. */
static size_t fc_mutation_program(const fc_mutation *row, unsigned slot, int bad)
{
    uint16_t w[VS_SCSP_SLOT_WORDS];
    fc_mutation_words(row, bad, w);
    fc_begin();
    fc_nops(FC_MPAD);
    fc_st(FC_INIT, 0x0200, FC_WORD);
    fc_st(FC_INIT, 0x020f, FC_WORD);
    for (unsigned k = 0; k < 4U; ++k) fc_st(FC_RAM + 0x1000U + 2U * k, fc_msamples[k], FC_WORD);
    for (unsigned i = 1; i < VS_SCSP_SLOT_WORDS; ++i) fc_st(FC_SLOT(slot) + 2U * i, w[i], FC_WORD);
    fc_st(FC_SLOT(slot), w[0], FC_WORD);
    fc_st(FC_SLOT(slot), (uint32_t)w[0] | 0x1000U, FC_WORD);
    return fc_finish();
}

/* The mask is set after the load, which clears it (Pitfall 3). KYONEX starts
 * the slot at index 0; 4096 ticks then give 8 frames, drained into lr. */
static int fc_mutation_sound(size_t size, uint32_t mask, unsigned slot, int16_t *lr)
{
    vs_audio_read_info info;
    FC_CHECK(fc_tick_at == FC_MKEYON && fc_put(fc_m, fc_image, size) && fc_m->scsp.test_skip_mask == 0U);
    fc_m->scsp.test_skip_mask = mask;
    FC_CHECK(fc_go(fc_m, fc_tick_at));
    FC_CHECK(fc_m->scsp.slot[slot].state == VS_SCSP_PLAYING && fc_m->scsp.slot[slot].pos == 0U);
    FC_CHECK(fc_go(fc_m, 4096U - fc_tick_at));
    FC_CHECK(vs_instance_audio_read(fc_m, lr, 8, &info) == VS_OK && info.frames == 8U && info.first_frame_id == 0U);
    return 1;
}

/* The exact fault at the KYONEX store with state kept; the refused stream is
 * floor(607/512) = 1 counted zero frame and nothing after it. */
static int fc_mutation_refused(size_t size, uint32_t mask, uint32_t address)
{
    FC_CHECK(fc_tick_at == FC_MKEYON && fc_put(fc_m, fc_image, size) && fc_m->scsp.test_skip_mask == 0U);
    fc_m->scsp.test_skip_mask = mask;
    FC_CHECK(fc_go(fc_m, fc_tick_at - 1U));
    fc_snap(fc_m);
    FC_CHECK(fc_fault(fc_m, VS_GUEST_FAULT_AUDIO_UNSUPPORTED, address) && fc_kept(fc_m));
    FC_CHECK(fc_drained(fc_m, FC_MKEYON / VS_AUDIO_TICKS_PER_FRAME, 0));
    return 1;
}

static int fc_differ_twin;

/* Per bit b: mask 0 and mask ALL & ~b both give the exact fault; mask b lets
 * KYONEX start the slot, and its frames differ from the all-zero refused
 * stream (and from the admitted twin's where the latch uses the field). */
static int fc_mutation_row(const fc_mutation *row, unsigned slot)
{
    const uint32_t address = FC_SLOT(slot) + row->offset;
    int16_t twin[16], masked[16];
    int sounds = 0, differs;
    FC_CHECK(fc_mutation_sound(fc_mutation_program(row, slot, 0), 0, slot, twin));
    FC_CHECK(fc_mutation_refused(fc_mutation_program(row, slot, 1), 0, address));
    FC_CHECK(fc_mutation_refused(fc_mutation_program(row, slot, 1), VS_SCSP_CHECK_ALL & ~row->check, address));
    FC_CHECK(fc_mutation_sound(fc_mutation_program(row, slot, 1), row->check, slot, masked));
    for (size_t i = 0; i < 16U; ++i) sounds = sounds || masked[i] != 0;
    differs = memcmp(twin, masked, sizeof twin) != 0;
    FC_CHECK(sounds && (differs || !row->effect));
    fc_differ_twin += differs;
    return 1;
}

static int fc_check_mutation_controls(void)
{
    const size_t rules = sizeof scsp_rules / sizeof scsp_rules[0];
    const size_t rows = sizeof fc_mutations / sizeof fc_mutations[0];
    uint32_t defined = 0, tested = 0;
    unsigned bits = 0;
    /* The defined check set: one distinct bit per validator rule. */
    for (size_t k = 0; k < rules; ++k) {
        const uint32_t c = scsp_rules[k].check;
        FC_CHECK(c != 0U && (c & (c - 1U)) == 0U && !(defined & c));
        defined |= c;
    }
    FC_CHECK(defined == VS_SCSP_CHECK_ALL && rows == rules);
    fc_differ_twin = 0;
    for (size_t i = 0; i < rows; ++i) {
        const fc_mutation *row = &fc_mutations[i];
        uint16_t bad[VS_SCSP_SLOT_WORDS], good[VS_SCSP_SLOT_WORDS];
        FC_CHECK(!(tested & row->check));
        tested |= row->check;
        ++bits;
        /* The violating words fail exactly this row's rule, at its word; the twin passes. */
        fc_mutation_words(row, 1, bad);
        fc_mutation_words(row, 0, good);
        for (size_t k = 0; k < rules; ++k) {
            const int mine = scsp_rules[k].check == row->check;
            FC_CHECK(!scsp_rules[k].bad(bad) == !mine && (!mine || scsp_rules[k].offset == row->offset));
        }
        FC_CHECK(scsp_offender(good, 0) == SCSP_STRIDE);
        if (!fc_mutation_row(row, (unsigned)i)) {
            fprintf(stderr, "audio_fault_contract: mutation row %zu (check 0x%06x, word +%02x) failed\n", i,
                    (unsigned)row->check, 2U * row->word);
            return 0;
        }
    }
    /* Adding a check bit without a row fails here. */
    FC_CHECK(tested == defined && tested == VS_SCSP_CHECK_ALL);
    printf("# mutation_controls: %u of %zu check bits covered, %d differ from the admitted twin\n", bits, rules,
           fc_differ_twin);
    /* The mask never survives a reset or a load. */
    fc_m->scsp.test_skip_mask = VS_SCSP_CHECK_ALL;
    FC_CHECK(vs_instance_reset(fc_m) == VS_OK && fc_m->scsp.test_skip_mask == 0U);
    fc_m->scsp.test_skip_mask = VS_SCSP_CHECK_ALL;
    FC_CHECK(fc_put(fc_m, fc_image, fc_mutation_program(&fc_mutations[0], 0, 0)) &&
             fc_m->scsp.test_skip_mask == 0U);
    return 1;
}

/* Store-time pairs: one builder, the admitted twin (0) and the refused
 * program (1) differ in one field. */
static void fc_pair_mvol(int refused)
{
    fc_st(FC_INIT, 0x0200, FC_WORD);
    fc_st(FC_INIT, refused ? 0x020e : 0x020f, FC_WORD);
}
static int fc_ok_mvol(const vs_instance *m) { return m->scsp.mvol == 0x0fU; }

static void fc_pair_slot(int refused)
{
    fc_st(FC_INIT, 0x0200, FC_WORD);
    fc_st(FC_SLOT(0) + (refused ? 0x18U : 0x16U), 0xe000, FC_WORD);
}
static int fc_ok_slot(const vs_instance *m) { return m->scsp.slot_reg[0][11] == 0xe000U; }

/* MVOL Fh is written first, so a readable +400 would not read 0. */
static void fc_pair_read(int refused)
{
    fc_st(FC_INIT, 0x0200, FC_WORD);
    fc_st(FC_INIT, 0x020f, FC_WORD);
    fc_ld(FC_INIT + (refused ? 2U : 0U));
}
static int fc_ok_read(const vs_instance *m) { return m->cpus[0].registers[5] == 0U && m->scsp.mvol == 0x0fU; }

static void fc_pair_ram(int refused)
{
    fc_st(FC_INIT, 0x0200, FC_WORD);
    fc_st(refused ? UINT32_C(0x25a80000) : UINT32_C(0x25a7fffe), 0xbeef, FC_WORD);
}
static int fc_ok_ram(const vs_instance *m) { return m->scsp.ram[0x7fffe] == 0xbeU && m->scsp.ram[0x7ffff] == 0xefU; }

static void fc_pair_width(int refused)
{
    fc_st(FC_INIT, 0x0200, FC_WORD);
    fc_st(FC_RAM, 0x12ab, refused ? FC_BYTE : FC_WORD);
}
static int fc_ok_width(const vs_instance *m) { return m->scsp.ram[0] == 0x12U && m->scsp.ram[1] == 0xabU; }

static void fc_pair_init(int refused) { fc_st(FC_INIT, refused ? 0x020f : 0x0200, FC_WORD); }
static int fc_ok_init(const vs_instance *m) { return m->scsp.initialized == 1U && m->scsp.mvol == 0U; }

/* SF, then IREG0-2 = 00/CA/F0 (the SMPC preconditions), then COMREG. */
static void fc_pair_comreg(int refused)
{
    fc_st(UINT32_C(0x20100063), 0x01, FC_BYTE);
    fc_st(UINT32_C(0x20100001), 0x00, FC_BYTE);
    fc_st(UINT32_C(0x20100003), 0xca, FC_BYTE);
    fc_st(UINT32_C(0x20100005), 0xf0, FC_BYTE);
    fc_st(FC_COMREG, refused ? 0x06 : 0x10, FC_BYTE);
}
static int fc_ok_comreg(const vs_instance *m) { return m->smpc_pending == 1U && m->smpc_sf == 1U; }

typedef struct {
    const char *name;
    void (*build)(int refused);
    vs_guest_fault_kind kind;
    uint32_t address;
    int (*admitted)(const vs_instance *m);
} fc_pair;

static const fc_pair fc_pairs[] = {
    {"+400 0x020F / 0x020E", fc_pair_mvol, VS_GUEST_FAULT_AUDIO_UNSUPPORTED, FC_INIT, fc_ok_mvol},
    {"slot 0 +16 / +18", fc_pair_slot, VS_GUEST_FAULT_AUDIO_UNADMITTED, FC_SLOT(0) + 0x18U, fc_ok_slot},
    {"+400 read / +402 read", fc_pair_read, VS_GUEST_FAULT_AUDIO_UNSUPPORTED, FC_INIT + 2U, fc_ok_read},
    {"RAM 0x25A7FFFE / 0x25A80000", fc_pair_ram, VS_GUEST_FAULT_DATA_RANGE, UINT32_C(0x25a80000), fc_ok_ram},
    {"MOV.W / MOV.B 0x25A00000", fc_pair_width, VS_GUEST_FAULT_AUDIO_ACCESS_WIDTH, FC_RAM, fc_ok_width},
    {"first +400 0x0200 / 0x020F", fc_pair_init, VS_GUEST_FAULT_AUDIO_UNINITIALIZED, FC_INIT, fc_ok_init},
    {"COMREG 0x10 / 0x06", fc_pair_comreg, VS_GUEST_FAULT_AUDIO_UNSUPPORTED, FC_COMREG, fc_ok_comreg},
};

/* Both images share layout and the marked access, and their bytes differ only
 * inside one opcode or one aligned literal. The twin commits its effect at the
 * access ordinal and keeps running; the refused program gives the exact fault
 * with nothing committed. */
static int fc_run_pair(const fc_pair *p)
{
    size_t twin_size, size, at, first = 0, last = 0;
    uint64_t tick;
    int differ = 0;
    fc_begin();
    p->build(0);
    twin_size = fc_finish();
    FC_CHECK(twin_size != 0U);
    memcpy(fc_twin, fc_image, twin_size);
    at = fc_at;
    tick = fc_tick_at;
    fc_begin();
    p->build(1);
    size = fc_finish();
    FC_CHECK(size == twin_size && fc_at == at && fc_tick_at == tick);
    for (size_t b = 0; b < size; ++b) {
        if (fc_twin[b] == fc_image[b]) continue;
        if (!differ) first = b;
        last = b;
        differ = 1;
    }
    FC_CHECK(differ && first / 4U == last / 4U);
    FC_CHECK(fc_put(fc_m, fc_twin, twin_size) && fc_go(fc_m, tick) && p->admitted(fc_m) && fc_go(fc_m, 512));
    FC_CHECK(fc_refuse(fc_m, size, p->kind, p->address) && fc_kept(fc_m) && fc_m->smpc_pending == 0U);
    return 1;
}

static int fc_check_paired_programs(void)
{
    for (size_t i = 0; i < sizeof fc_pairs / sizeof fc_pairs[0]; ++i) {
        if (!fc_run_pair(&fc_pairs[i])) {
            fprintf(stderr, "audio_fault_contract: pair %s failed\n", fc_pairs[i].name);
            return 0;
        }
    }
    return 1;
}

/* ---- Phase 17 gap closure: no stale slot-internal state after reset or load ---- */

/* The first field the reset/load postcondition finds uncleared, or NULL: every
 * slot struct byte-zero and IDLE, every slot register word zero, then the init
 * gate, MVOL, FIFO count, frame carry and produced counter. Sound RAM and the
 * guest-view registers belong to audio_access_contract stale_state; the FIFO
 * contract here is count, carry and produced, so the sample buffer is not read. */
static const char *fc_uncleared(const vs_scsp *s)
{
    static const vs_scsp_slot zero;
    for (unsigned i = 0; i < VS_SCSP_SLOTS; ++i)
        if (memcmp(&s->slot[i], &zero, sizeof zero) != 0 || s->slot[i].state != VS_SCSP_IDLE) return "slot";
    for (unsigned i = 0; i < VS_SCSP_SLOTS; ++i)
        for (unsigned j = 0; j < VS_SCSP_SLOT_WORDS; ++j)
            if (s->slot_reg[i][j] != 0U) return "slot_reg";
    if (s->initialized != 0U) return "initialized";
    if (s->mvol != 0U) return "mvol";
    if (s->count != 0U) return "count";
    if (s->carry != 0U) return "carry";
    if (s->produced != 0U) return "produced";
    return NULL;
}

/* A pre-state: the admitted twin of the fc_mutations row selected by its check
 * field, played on slot until the slot reads state. */
typedef struct {
    const char *name;
    unsigned slot;
    uint32_t state, check;
} fc_prestate;

/* One full direct-load call and then a partial frame, so the carry is nonzero. */
#define FC_CARRY_TICKS 37U
#define FC_SKIP_CLEARS 8U

/* Skip-clear control k copies one cleared field back from the pre-operation
 * snapshot; the predicate must then name exactly that field. */
static const char *const fc_skip_names[FC_SKIP_CLEARS] = {
    "slot", "slot", "slot_reg", "initialized", "mvol", "count", "carry", "produced",
};

static void fc_skip_clear(unsigned k, unsigned slot)
{
    switch (k) {
    case 0: memcpy(fc_expect->slot, fc_before->slot, sizeof fc_expect->slot); break;
    case 1: fc_expect->slot[slot] = fc_before->slot[slot]; break; /* only the pre-state's slot survives */
    case 2: memcpy(fc_expect->slot_reg, fc_before->slot_reg, sizeof fc_expect->slot_reg); break;
    case 3: fc_expect->initialized = fc_before->initialized; break;
    case 4: fc_expect->mvol = fc_before->mvol; break;
    case 5: fc_expect->count = fc_before->count; break;
    case 6: fc_expect->carry = fc_before->carry; break;
    default: fc_expect->produced = fc_before->produced; break;
    }
}

/* Builds the pre-state, requires every field the controls restore to be set,
 * snapshots, resets or reloads the same image (fc_put, not fc_load, which would
 * store the init gate and MVOL again), and requires the cleared predicate on the
 * live state and its rejection of every skip-clear copy. Returns the failing
 * field: precondition, operation, a predicate field name or control. */
static const char *fc_slot_cell(const fc_prestate *p, int load, unsigned *rejected)
{
    static const vs_scsp_slot zero;
    const vs_scsp *s = &fc_m->scsp;
    const fc_mutation *row = NULL;
    const char *field;
    size_t size = 0;
    for (size_t i = 0; i < sizeof fc_mutations / sizeof fc_mutations[0]; ++i)
        if (fc_mutations[i].check == p->check) row = &fc_mutations[i];
    if (row != NULL) size = fc_mutation_program(row, p->slot, 0);
    if (row == NULL || !fc_put(fc_m, fc_image, size) || !fc_go(fc_m, VS_DIRECT_LOAD_TICKS_PER_CALL) ||
        !fc_go(fc_m, FC_CARRY_TICKS))
        return "precondition";
    if (s->slot[p->slot].state != p->state || (s->slot_reg[p->slot][0] & 0x0800U) == 0U ||
        memcmp(&s->slot[p->slot], &zero, sizeof zero) == 0 || s->initialized != 1U || s->mvol != 15U ||
        s->count != 8U || s->produced != 8U || s->carry != FC_CARRY_TICKS)
        return "precondition";
    memcpy(fc_before, s, sizeof *fc_before);
    if (load ? !fc_put(fc_m, fc_image, size) : vs_instance_reset(fc_m) != VS_OK) return "operation";
    field = fc_uncleared(s);
    if (field != NULL) return field;
    for (unsigned k = 0; k < FC_SKIP_CLEARS; ++k) {
        const char *got;
        memcpy(fc_expect, s, sizeof *fc_expect);
        fc_skip_clear(k, p->slot);
        got = fc_uncleared(fc_expect);
        if (got == NULL || strcmp(got, fc_skip_names[k]) != 0) return "control";
        ++*rejected;
    }
    return NULL;
}

/* An ENDED slot (loop-off, LEA 4, KYONB still 1) and a PLAYING one, each cleared
 * by vs_instance_reset and by vs_instance_load_direct; every cell runs, so the
 * log names each failing one. */
static int fc_check_slot_state_cleared(void)
{
    static const fc_prestate pre[] = {
        {"ended", 6, VS_SCSP_ENDED, VS_SCSP_CHECK_LEA_ZERO},
        {"playing", 17, VS_SCSP_PLAYING, VS_SCSP_CHECK_RESERVED_00},
    };
    unsigned cells = 0, rejected = 0;
    int ok = 1;
    for (size_t i = 0; i < sizeof pre / sizeof pre[0]; ++i) {
        for (int load = 0; load < 2; ++load) {
            const char *field = fc_slot_cell(&pre[i], load, &rejected);
            ++cells;
            if (field == NULL) continue;
            fprintf(stderr, "audio_fault_contract: slot_state_cleared %s %s %s\n", pre[i].name,
                    load ? "load" : "reset", field);
            ok = 0;
        }
    }
    printf("# slot_state_cleared: %u cells, %u skip-clear controls rejected\n", cells, rejected);
    return ok;
}

typedef struct { const char *name; int (*run)(void); } fc_case;

int main(void)
{
    static const fc_case cases[] = {
        {"validator_matrix", fc_check_matrix},
        {"attribution", fc_check_attribution},
        {"state_machine", fc_check_state_machine},
        {"latch", fc_check_latch},
        {"skip_mask", fc_check_skip_mask},
        {"feature_matrix", fc_check_features},
        {"common_words", fc_check_common_words},
        {"common_sweep", fc_check_common_sweep},
        {"sndon_matrix", fc_check_sndon},
        {"no_partial_frame_inside", fc_check_no_partial_frame_inside},
        {"no_partial_frame_boundary", fc_check_no_partial_frame_boundary},
        {"mutation_controls", fc_check_mutation_controls},
        {"paired_programs", fc_check_paired_programs},
        {"slot_state_cleared", fc_check_slot_state_cleared},
    };
    const size_t count = sizeof cases / sizeof cases[0];
    int passed = 1;
    fc_before = calloc(1, sizeof *fc_before);
    fc_expect = calloc(1, sizeof *fc_expect);
    fc_cpu = calloc(1, sizeof *fc_cpu);
    if (fc_before == NULL || fc_expect == NULL || fc_cpu == NULL ||
        vs_instance_create(VS_PROFILE_DIRECT_LOAD_AUDIO, &fc_m) != VS_OK) {
        fprintf(stderr, "audio_fault_contract: setup failed\n");
        free(fc_before);
        free(fc_expect);
        free(fc_cpu);
        return 1;
    }
    printf("1..%zu\n", count);
    for (size_t i = 0; i < count; ++i) {
        const int ok = cases[i].run();
        printf("%sok %zu - %s\n", ok ? "" : "not ", i + 1, cases[i].name);
        passed = passed && ok;
    }
    (void)vs_instance_destroy(&fc_m);
    free(fc_before);
    free(fc_expect);
    free(fc_cpu);
    if (passed) puts("audio_fault_contract: PASS");
    return passed ? 0 : 1;
}
