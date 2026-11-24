/* KYONEX validator matrix (textual include, so the test reads vs_scsp directly):
 * one refused and one admitted configuration per VS_SCSP_CHECK_* bit, the
 * all-or-nothing refusal, the narrowed KYONEX state machine, the latched slot
 * fields and the test-only skip mask. Every helper is fc_-prefixed so it cannot
 * collide with a core.c or scsp.c static. */
#include "../src/core.c"
#include "../src/scsp.c"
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
/* Heap copy: vs_scsp holds the 512 KiB sound RAM, so it is never a stack local. */
static vs_scsp *fc_before;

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

typedef struct { const char *name; int (*run)(void); } fc_case;

int main(void)
{
    static const fc_case cases[] = {
        {"validator_matrix", fc_check_matrix},
        {"attribution", fc_check_attribution},
        {"state_machine", fc_check_state_machine},
        {"latch", fc_check_latch},
        {"skip_mask", fc_check_skip_mask},
    };
    const size_t count = sizeof cases / sizeof cases[0];
    int passed = 1;
    fc_before = malloc(sizeof *fc_before);
    if (fc_before == NULL || vs_instance_create(VS_PROFILE_DIRECT_LOAD_AUDIO, &fc_m) != VS_OK) {
        fprintf(stderr, "audio_fault_contract: setup failed\n");
        free(fc_before);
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
    if (passed) puts("audio_fault_contract: PASS");
    return passed ? 0 : 1;
}
