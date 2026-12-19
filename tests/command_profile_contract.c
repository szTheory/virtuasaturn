/* Public-API contract for provisional profile 9
 * (direct-load-sh2-command-priority-provisional): the command-record and
 * per-sprite priority capability query, the public identity and profile-8
 * inheritance, the profile-8-only sprite query refusal, and the required-pointer
 * first refusal contract. Every pinned value is asserted against the frozen gate
 * record (38-GATE.md); the command-list control is implemented in Phase 39 and
 * per-sprite priority is implemented in Phase 40. */
#include "virtuasaturn/core.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(c) do { if (!(c)) { fprintf(stderr, "command_profile_contract:%d: %s\n", __LINE__, #c); return 0; } } while (0)

/* Guest-driven harness: the guest assembles a tiny SH-2 program that stores
 * VDP1 VRAM/registers, starts a command list through FBCR and then sleeps. The
 * test observes only the public work info, advance result and fault ring; there
 * is no host write path into private device state. Copied from
 * tests/graphics_profile_contract.c. */
#define BASE UINT32_C(0x06004000)
static uint8_t guest[65536];
static size_t gp;
static void op(uint16_t value) { guest[gp++]=(uint8_t)(value>>8);guest[gp++]=(uint8_t)value; }
static void imm(unsigned reg,uint32_t value)
{
    if(gp&3U) op(9);
    op((uint16_t)(0xd000U|(reg<<8)|1));op(0xa003);op(9);op(9);
    op((uint16_t)(value>>16));op((uint16_t)value);
}
static void put(uint32_t address,uint32_t value,unsigned width)
{imm(1,address);imm(0,value);op((uint16_t)(0x2100U|width));}
static int launch(vs_instance **m)
{
    CHECK(gp<=sizeof guest);
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY,m)==VS_OK);
    CHECK(vs_instance_load_direct(*m,guest,gp,BASE,BASE)==VS_OK);return 1;
}
static int launch_profile8(vs_instance **m)
{
    CHECK(gp<=sizeof guest);
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2_INDEXED,m)==VS_OK);
    CHECK(vs_instance_load_direct(*m,guest,gp,BASE,BASE)==VS_OK);return 1;
}
static int launch_profile10(vs_instance **m)
{
    CHECK(gp<=sizeof guest);
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2_ADDRESS_ERROR,m)==VS_OK);
    CHECK(vs_instance_load_direct(*m,guest,gp,BASE,BASE)==VS_OK);return 1;
}
static int launch_profile11(vs_instance **m)
{
    CHECK(gp<=sizeof guest);
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2_NBG1,m)==VS_OK);
    CHECK(vs_instance_load_direct(*m,guest,gp,BASE,BASE)==VS_OK);return 1;
}
static int launch_id(vs_profile_id id, vs_instance **m)
{
    CHECK(gp<=sizeof guest);
    CHECK(vs_instance_create(id,m)==VS_OK);
    CHECK(vs_instance_load_direct(*m,guest,gp,BASE,BASE)==VS_OK);return 1;
}

/* --- Phase 53 address-error guest helpers -----------------------------------
 * A tiny guest installs its vector handler word, sets VBR, SR and SP, then takes
 * one fault. The handler is built at a fixed image offset so the main code can
 * name its address before the handler bytes are emitted. The scratch words below
 * sit in the unused gap between the main code and the handler. */
#define AE_VECTOR_TABLE (BASE + UINT32_C(0x400))
#define AE_HANDLER      (BASE + UINT32_C(0x800))
#define AE_SENTINEL     (BASE + UINT32_C(0x300))
#define AE_STACK_PC     (BASE + UINT32_C(0x304))
#define AE_LIVE_SR      (BASE + UINT32_C(0x308))
#define AE_OBSERVED_SP  (BASE + UINT32_C(0x30c))
#define AE_FIXED_ADDR   (BASE + UINT32_C(0x380))
#define AE_ODD_ADDR     (BASE + UINT32_C(0x381))
#define AE_SLOT_TARGET  (BASE + UINT32_C(0x940))
#define AE_FETCH_RANGE_MARKER (BASE + UINT32_C(0x920))
#define AE_FETCH_SLOT_BRANCH  UINT32_C(0x060FFFFE)
#define AE_FETCH_SLOT_TARGET  UINT32_C(0x060FF002)
#define AE_PRE_FAULT_SP UINT32_C(0x060F0000)
#define AE_SENTINEL_WORD UINT32_C(0x53454e54)

/* Store R0 to an absolute address through R1 without clobbering R0. */
static void st_r0(uint32_t address, unsigned width)
{
    imm(1, address);
    op((uint16_t)(0x2100U | width)); /* MOV.{B/W/L} R0,@R1 */
}

/* Install a handler word at VBR + vector_offset and set VBR. */
static void ae_prologue_at(uint32_t vector_offset, uint32_t handler)
{
    put(AE_VECTOR_TABLE + vector_offset, handler, 2);
    imm(0, AE_VECTOR_TABLE);
    op(0x402e); /* LDC R0,VBR */
}
static void ae_prologue(uint32_t handler)
{
    ae_prologue_at(UINT32_C(0x24), handler);
}

/* Standard handler: sentinel, stacked PC, live SR, fix the faulting R1, RTE. */
static void ae_standard_handler(void)
{
    put(AE_SENTINEL, AE_SENTINEL_WORD, 2);
    op(0x60f2);            /* MOV.L @R15,R0 -> stacked PC */
    st_r0(AE_STACK_PC, 2);
    op(0x0002);            /* STC SR,R0 -> live SR at handler entry */
    st_r0(AE_LIVE_SR, 2);
    imm(1, AE_FIXED_ADDR); /* fix the faulting address register */
    op(0x002b);            /* RTE */
    op(0x0009);            /* RTE delay slot */
}

/* Fetch-alignment handler: record the stacked PC, add 1 to it, RTE. */
static void ae_handler_add_one_pc(void)
{
    put(AE_SENTINEL, AE_SENTINEL_WORD, 2);
    op(0x60f2);            /* MOV.L @R15,R0 -> stacked PC */
    st_r0(AE_STACK_PC, 2);
    op(0x7001);            /* ADD #1,R0 */
    op(0x2f02);            /* MOV.L R0,@R15 */
    op(0x002b);            /* RTE */
    op(0x0009);
}

/* Fetch-range handler: record the stacked PC, rewrite it to the marker, RTE. */
static void ae_handler_set_marker_pc(void)
{
    put(AE_SENTINEL, AE_SENTINEL_WORD, 2);
    op(0x60f2);
    st_r0(AE_STACK_PC, 2);
    imm(0, AE_FETCH_RANGE_MARKER);
    op(0x2f02);            /* MOV.L R0,@R15 */
    op(0x002b);
    op(0x0009);
}

/* Shared-entry handler: record live SR and stop without transforming SR. */
static void ae_handler_record_sr_sleep(void)
{
    put(AE_SENTINEL, AE_SENTINEL_WORD, 2);
    op(0x0002);            /* STC SR,R0 */
    st_r0(AE_LIVE_SR, 2);
    op(0x001b);            /* SLEEP */
}

/* Stack-order handler: record the stacked PC, live SR and the handler SP. */
static void ae_handler_stack_order(void)
{
    put(AE_SENTINEL, AE_SENTINEL_WORD, 2);
    op(0x60f2);
    st_r0(AE_STACK_PC, 2);
    op(0x0002);
    st_r0(AE_LIVE_SR, 2);
    imm(1, AE_OBSERVED_SP);
    op(0x21f2);            /* MOV.L R15,@R1 -> handler SP */
    imm(1, AE_FIXED_ADDR);
    op(0x002b);
    op(0x0009);
}

/* Build a handler at the fixed offset; the main code always ends below it. */
static void ae_finish_with(void (*emit)(void))
{
    gp = 0x800U;
    emit();
}
static void ae_finish(void)
{
    ae_finish_with(ae_standard_handler);
}

static uint32_t ae_u32(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24U) | ((uint32_t)p[1] << 16U) |
           ((uint32_t)p[2] << 8U) | (uint32_t)p[3];
}

static int drain(vs_instance *m,unsigned chunk,vs_advance_result *r)
{
    for(unsigned calls=0;calls<1000000;++calls) {
        CHECK(vs_instance_advance(m,chunk,r)==VS_OK);
        CHECK(r->total_ticks<=1000000);
        if(r->stop_reason!=VS_ADVANCE_STOP_BUDGET_EXHAUSTED) return 1;
    }
    CHECK(0);return 0;
}

/* Profile-9 record: CMDCTRL +0, CMDLINK +2, CMDPMOD +4 (indexed mode 0),
 * CMDSRCA +8, CMDSIZE +10, CMDXA +12, CMDYA +14. */
static void sprite9(unsigned record,uint16_t cmdctrl,uint16_t cmdlink,uint16_t source,uint16_t size)
{
    const uint32_t a=0x05c00000U+record*32;
    put(a+0,cmdctrl,1);put(a+2,cmdlink,1);put(a+4,0x0000,1);
    put(a+8,source,1);put(a+10,size,1);put(a+12,0,1);put(a+14,0,1);
}

/* Literal-frame harness for profile-9 per-sprite priority. The guest stores the
 * profile-8 tile tuple with a profile-9 SPCTL and PRISA-PRISD, one or two 8x1
 * indexed sprites, the tile character and PNT, the source nibbles and an 8x2
 * erase span, then drives FETCH/ERASE and the FBCR=3 trigger. The test observes
 * only the published frame through the public API. */
#define FRAME_CAPACITY ((size_t)320U * (size_t)224U * 2U)
#define REG UINT32_C(0x05f80000)
#define VRAM UINT32_C(0x05e00000)
#define CRAM UINT32_C(0x25f00000)
#define VDP1 UINT32_C(0x05c00000)

static int frame_word(const uint8_t *pixels, size_t x, size_t y, uint16_t expected)
{
    const size_t offset = y * 640U + x * 2U;
    return pixels[offset] == (uint8_t)(expected >> 8U) && pixels[offset + 1U] == (uint8_t)expected;
}

/* Bounded busy-wait: R2 counts down from count, looping while R2 >= R3 (0). */
static void bounded_wait(unsigned count)
{
    imm(2,count);
    imm(3,0);
    op(0x72ff); /* ADD #-1,R2 */
    op(0x3230); /* CMP/GE R3,R2 */
    op(0x8bfc); /* BF back to the ADD */
}

/* The profile-9 tile tuple: the profile-8 tile tuple with a profile-9 SPCTL and
 * the four priority registers written through the 0x0707 admission mask. */
static void write_priority_tile_tuple(uint16_t spctl, uint16_t prina,
                                      uint16_t prisa, uint16_t prisb,
                                      uint16_t prisc, uint16_t prisd)
{
    put(REG + 0x000U, 0x8000, 1); /* TVMD: display on */
    put(REG + 0x00eU, 0x0000, 1); /* RAMCTL: mode 0 */
    put(REG + 0x010U, 0x04ef, 1); /* CYCA0L: cell-mode cycle tuple */
    put(REG + 0x012U, 0xffff, 1); /* CYCA0U */
    put(REG + 0x018U, 0xffff, 1); /* CYCB0L */
    put(REG + 0x01aU, 0xffff, 1); /* CYCB0U */
    put(REG + 0x020U, 0x0001, 1); /* BGON: N0ON */
    put(REG + 0x028U, 0x0000, 1); /* CHCTLA: 16-colour cell */
    put(REG + 0x030U, 0x8000, 1); /* PNCN0: one word */
    put(REG + 0x03aU, 0x0000, 1); /* PLSZ: 1x1 page */
    put(REG + 0x03cU, 0x0000, 1); /* MPOFN */
    put(REG + 0x040U, 0x0000, 1); /* MPABN0 */
    put(REG + 0x042U, 0x0000, 1); /* MPCDN0 */
    put(REG + 0x070U, 128, 1);    /* SCXIN0: screen x=0 -> cell 16 */
    put(REG + 0x074U, 0, 1);      /* SCYIN0 */
    put(REG + 0x078U, 0x0001, 1); /* ZMXIN0 */
    put(REG + 0x07aU, 0x0000, 1); /* ZMXDN0 */
    put(REG + 0x07cU, 0x0001, 1); /* ZMYIN0 */
    put(REG + 0x07eU, 0x0000, 1); /* ZMYDN0 */
    put(REG + 0x0e4U, 0x0000, 1); /* CRAOFA */
    put(REG + 0x0f8U, prina, 1);  /* PRINA */
    put(REG + 0x0e0U, spctl, 1);  /* SPCTL: SPTYPE 0/1 */
    put(REG + 0x0f0U, prisa, 1);  /* PRISA */
    put(REG + 0x0f2U, prisb, 1);  /* PRISB */
    put(REG + 0x0f4U, prisc, 1);  /* PRISC */
    put(REG + 0x0f6U, prisd, 1);  /* PRISD */
    put(REG + 0x0ecU, 0x0000, 1); /* CCCTL */
}

/* One 8x1 indexed sprite record: jump next, CMDCOLR carries the PR bits and
 * palette, source 0x0100 and size 8x1. */
static void priority_sprite(unsigned record, uint16_t cmdcolr, uint16_t x, uint16_t y)
{
    const uint32_t a = VDP1 + record * 32U;
    put(a + 0x00U, 0x0000, 1); /* CMDCTRL: jump next */
    put(a + 0x02U, 0x0000, 1); /* CMDLINK: ignored */
    put(a + 0x04U, 0x0000, 1); /* CMDPMOD: mode 0 */
    put(a + 0x06U, cmdcolr, 1); /* CMDCOLR: palette + PR bits */
    put(a + 0x08U, 0x0100, 1); /* CMDSRCA */
    put(a + 0x0aU, 0x0101, 1); /* CMDSIZE: 8x1 */
    put(a + 0x0cU, x, 1);      /* CMDXA */
    put(a + 0x0eU, y, 1);      /* CMDYA */
}

static int run_to_frame(vs_instance *m, uint8_t *pixels, vs_video_frame_info *info)
{
    vs_advance_result r;
    for (unsigned call = 0; call < 64U; ++call) {
        if (vs_instance_advance(m, 4096, &r) != VS_OK) return 0;
        if (r.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT) return 0;
        if (vs_instance_copy_video_frame(m, pixels, FRAME_CAPACITY, info) == VS_OK) return 1;
    }
    return 0;
}

/* One literal-frame scene: the tuple, the opaque tile (char 0x100 at row 0 and
 * row 1 so screen (0,0) and (0,1) are opaque), the sprites, the source nibbles,
 * the END record and an 8x2 erase span. */
static int run_priority_scene(uint16_t spctl, uint16_t prina,
                              uint16_t prisa, uint16_t prisb,
                              uint16_t prisc, uint16_t prisd,
                              unsigned sprites, const uint16_t *cmdcolr,
                              const uint16_t *x, const uint16_t *y,
                              uint8_t *pixels, vs_video_frame_info *info)
{
    vs_instance *m = NULL;
    int ok = 0;

    gp = 0;
    write_priority_tile_tuple(spctl, prina, prisa, prisb, prisc, prisd);
    put(CRAM + 2U, 0x03E0, 1);    /* CRAM[1]: tile colour */
    put(CRAM + 34U, 0x7C1F, 1);   /* CRAM[17]: sprite colour */
    put(VRAM + 0x2000U, 0x1111, 1); /* char 0x100 row 0: opaque */
    put(VRAM + 0x2004U, 0x1111, 1); /* char 0x100 row 1: opaque */
    put(VRAM + 0x20U, 0x0100, 1);   /* PNT cell 16 -> char 0x100 */
    for (unsigned i = 0; i < sprites; ++i)
        priority_sprite(i, cmdcolr[i], x[i], y[i]);
    put(VDP1 + 0x800U, 0x1111, 1); /* source nibbles: code 1, 8 pixels */
    put(VDP1 + 0x802U, 0x1111, 1);
    put(VDP1 + sprites * 32U, 0x8000, 1); /* END record, zero payload */
    put(UINT32_C(0x05d00006), 0x0000, 1); /* EWDR: pinned 0 */
    put(UINT32_C(0x05d00008), 0x0000, 1); /* erase left/top */
    put(UINT32_C(0x05d0000a), 0x0201, 1); /* erase right: 8x2 */
    put(UINT32_C(0x05d00004), 0x0001, 1); /* FETCH */
    bounded_wait(40);
    put(UINT32_C(0x05d00002), 0x0002, 1); /* ERASE */
    bounded_wait(40);
    put(UINT32_C(0x05d00002), 0x0003, 1); /* trigger composition */
    op(0x001b);                            /* SLEEP */
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY, &m) == VS_OK);
    CHECK(vs_instance_load_direct(m, guest, gp, BASE, BASE) == VS_OK);
    if (run_to_frame(m, pixels, info)) ok = 1;
    (void)vs_instance_destroy(&m);
    return ok;
}

/* One frame places sprite A (PR index 3 -> PRISB high field 3) above NBG0 and
 * sprite B (PR index 1 -> PRISA high field 1) below it. */
static int check_priority_above_below_same_frame(void)
{
    static uint8_t pixels[FRAME_CAPACITY];
    static const uint16_t cmdcolr[2] = {0x6010, 0x2010};
    static const uint16_t x[2] = {0, 0};
    static const uint16_t y[2] = {0, 1};
    vs_video_frame_info info;

    CHECK(run_priority_scene(0x0001, 2, 0x0100, 0x0300, 0, 0, 2, cmdcolr, x, y,
                             pixels, &info));
    CHECK(info.frame_id == 1U);
    CHECK(frame_word(pixels, 0U, 0U, 0x7C1F)); /* sprite A above NBG0 */
    CHECK(frame_word(pixels, 0U, 1U, 0x03E0)); /* sprite B below NBG0 */
    return 1;
}

/* An equal 3-bit priority gives the sprite the tie. */
static int check_priority_tie_sprite(void)
{
    static uint8_t pixels[FRAME_CAPACITY];
    static const uint16_t cmdcolr[1] = {0x4010};
    static const uint16_t x[1] = {0};
    static const uint16_t y[1] = {0};
    vs_video_frame_info info;

    CHECK(run_priority_scene(0x0001, 2, 0, 0x0002, 0, 0, 1, cmdcolr, x, y,
                             pixels, &info));
    CHECK(info.frame_id == 1U);
    CHECK(frame_word(pixels, 0U, 0U, 0x7C1F)); /* sprite wins the tie */
    return 1;
}

/* Priority 0 is transparent even when the sprite is opaque. */
static int check_priority_zero_transparent(void)
{
    static uint8_t pixels[FRAME_CAPACITY];
    static const uint16_t cmdcolr[1] = {0x0010};
    static const uint16_t x[1] = {0};
    static const uint16_t y[1] = {0};
    vs_video_frame_info info;

    CHECK(run_priority_scene(0x0001, 1, 0x0000, 0, 0, 0, 1, cmdcolr, x, y,
                             pixels, &info));
    CHECK(info.frame_id == 1U);
    CHECK(frame_word(pixels, 0U, 0U, 0x03E0)); /* NBG0 shows through */
    return 1;
}

/* Both layers at priority 0: the sprite is transparent and NBG0 at priority 0
 * is not published, so the frame is black. Catches a missing priority-0
 * transparency clause: without it the equal-priority tie gives the sprite and
 * this frame publishes 0x7C1F instead of 0x0000. */
static int check_priority_zero_tie_transparent(void)
{
    static uint8_t pixels[FRAME_CAPACITY];
    static const uint16_t cmdcolr[1] = {0x0010};
    static const uint16_t x[1] = {0};
    static const uint16_t y[1] = {0};
    vs_video_frame_info info;

    CHECK(run_priority_scene(0x0001, 0, 0, 0, 0, 0, 1, cmdcolr, x, y,
                             pixels, &info));
    CHECK(info.frame_id == 1U);
    CHECK(frame_word(pixels, 0U, 0U, 0x0000)); /* both priority 0: black */
    return 1;
}

/* SPTYPE 0 reads PR1-PR0 from bits 15-14 and ignores bit 13: CMDCOLR 0xE010
 * selects PR index 3 (PRISB high field 3), not index 7. */
static int check_priority_type0_extraction(void)
{
    static uint8_t pixels[FRAME_CAPACITY];
    static const uint16_t cmdcolr[1] = {0xE010};
    static const uint16_t x[1] = {0};
    static const uint16_t y[1] = {0};
    vs_video_frame_info info;

    CHECK(run_priority_scene(0x0000, 1, 0, 0x0300, 0, 0, 1, cmdcolr, x, y,
                             pixels, &info));
    CHECK(info.frame_id == 1U);
    CHECK(frame_word(pixels, 0U, 0U, 0x7C1F)); /* PR index 3 wins */
    return 1;
}

/* SPTYPE 0 reads only PR1-PR0 from bits 15-14 and ignores bit 13. CMDCOLR
 * 0x8010 builds the surface word 0x8011, whose bits 15-14 are 2 and bits 14-13
 * are 0, so a >>13 extraction would read PRISA low (0, transparent) and publish
 * 0x03E0; the correct extraction reads PRISB low (3) and wins. */
static int check_priority_type0_narrow_bits(void)
{
    static uint8_t pixels[FRAME_CAPACITY];
    static const uint16_t cmdcolr[1] = {0x8010};
    static const uint16_t x[1] = {0};
    static const uint16_t y[1] = {0};
    vs_video_frame_info info;

    CHECK(run_priority_scene(0x0000, 1, 0, 0x0003, 0, 0, 1, cmdcolr, x, y,
                             pixels, &info));
    CHECK(info.frame_id == 1U);
    CHECK(frame_word(pixels, 0U, 0U, 0x7C1F)); /* PR index 2 -> PRISB low 3 wins */
    return 1;
}

/* SPTYPE 1 reads PR2-PR0 from bits 15-13: the same CMDCOLR 0xE010 selects PR
 * index 7 (PRISD high field 0, transparent). A wrong type-0 extraction would
 * select PR index 3 and publish the sprite instead. */
static int check_priority_type1_same_word_differs(void)
{
    static uint8_t pixels[FRAME_CAPACITY];
    static const uint16_t cmdcolr[1] = {0xE010};
    static const uint16_t x[1] = {0};
    static const uint16_t y[1] = {0};
    vs_video_frame_info info;

    CHECK(run_priority_scene(0x0001, 1, 0, 0x0300, 0, 0x0000, 1, cmdcolr, x, y,
                             pixels, &info));
    CHECK(info.frame_id == 1U);
    CHECK(frame_word(pixels, 0U, 0U, 0x03E0)); /* PR index 7 is transparent */
    return 1;
}

/* PR index 0 reads the PRISA LOW field. Target low = 3, sibling high = 1,
 * PRINA = 2: reading the right field wins, reading PRISA high (1) loses.
 * Catches a mapping that routes index 0 to the high half. */
static int check_priority_prisa_low(void)
{
    static uint8_t pixels[FRAME_CAPACITY];
    static const uint16_t cmdcolr[1] = {0x0010};
    static const uint16_t x[1] = {0};
    static const uint16_t y[1] = {0};
    vs_video_frame_info info;

    CHECK(run_priority_scene(0x0001, 2, 0x0103, 0, 0, 0, 1, cmdcolr, x, y,
                             pixels, &info));
    CHECK(info.frame_id == 1U);
    CHECK(frame_word(pixels, 0U, 0U, 0x7C1F)); /* PRISA low field 3 wins */
    return 1;
}

/* PR index 4 reads the PRISC LOW field. Target low = 3, sibling high = 1,
 * PRINA = 2. PRISC was never selected before this case. Catches a mapping that
 * routes index 4 to PRISB or to the high half. */
static int check_priority_prisc_low(void)
{
    static uint8_t pixels[FRAME_CAPACITY];
    static const uint16_t cmdcolr[1] = {0x8010};
    static const uint16_t x[1] = {0};
    static const uint16_t y[1] = {0};
    vs_video_frame_info info;

    CHECK(run_priority_scene(0x0001, 2, 0, 0, 0x0103, 0, 1, cmdcolr, x, y,
                             pixels, &info));
    CHECK(info.frame_id == 1U);
    CHECK(frame_word(pixels, 0U, 0U, 0x7C1F)); /* PRISC low field 3 wins */
    return 1;
}

/* PR index 5 reads the PRISC HIGH field. Target high = 3, sibling low = 1,
 * PRINA = 2. Catches a mapping that routes index 5 to the low half or PRISD. */
static int check_priority_prisc_high(void)
{
    static uint8_t pixels[FRAME_CAPACITY];
    static const uint16_t cmdcolr[1] = {0xA010};
    static const uint16_t x[1] = {0};
    static const uint16_t y[1] = {0};
    vs_video_frame_info info;

    CHECK(run_priority_scene(0x0001, 2, 0, 0, 0x0301, 0, 1, cmdcolr, x, y,
                             pixels, &info));
    CHECK(info.frame_id == 1U);
    CHECK(frame_word(pixels, 0U, 0U, 0x7C1F)); /* PRISC high field 3 wins */
    return 1;
}

/* PR index 6 reads the PRISD LOW field. Target low = 3, sibling high = 1,
 * PRINA = 2. PRISD low was never selected before this case. Catches a mapping
 * that routes index 6 to PRISC. */
static int check_priority_prisd_low(void)
{
    static uint8_t pixels[FRAME_CAPACITY];
    static const uint16_t cmdcolr[1] = {0xC010};
    static const uint16_t x[1] = {0};
    static const uint16_t y[1] = {0};
    vs_video_frame_info info;

    CHECK(run_priority_scene(0x0001, 2, 0, 0, 0, 0x0103, 1, cmdcolr, x, y,
                             pixels, &info));
    CHECK(info.frame_id == 1U);
    CHECK(frame_word(pixels, 0U, 0U, 0x7C1F)); /* PRISD low field 3 wins */
    return 1;
}

/* PR index 7 reads the PRISD HIGH field, distinct from PRISC. Target high = 3,
 * sibling low = 1, PRISC low = 1, PRINA = 2. Previously index 7 was asserted
 * only with PRISD = 0, so a mapping that read PRISC would also pass. Catches
 * that swap now. */
static int check_priority_prisd_high(void)
{
    static uint8_t pixels[FRAME_CAPACITY];
    static const uint16_t cmdcolr[1] = {0xE010};
    static const uint16_t x[1] = {0};
    static const uint16_t y[1] = {0};
    vs_video_frame_info info;

    CHECK(run_priority_scene(0x0001, 2, 0, 0, 0x0001, 0x0301, 1, cmdcolr, x, y,
                             pixels, &info));
    CHECK(info.frame_id == 1U);
    CHECK(frame_word(pixels, 0U, 0U, 0x7C1F)); /* PRISD high field 3 wins */
    return 1;
}


/* One SPTYPE-1 sprite carrying PR index 1 in CMDCOLR 0x2010 selects the PRISA
 * high field (2) and publishes above NBG0 at (0,0); the opaque tile at (0,1)
 * publishes below the sprite. */
static int check_priority_tracer(void)
{
    static uint8_t pixels[FRAME_CAPACITY];
    static const uint16_t cmdcolr[1] = {0x2010};
    static const uint16_t x[1] = {0};
    static const uint16_t y[1] = {0};
    vs_video_frame_info info;

    CHECK(run_priority_scene(0x0001, 1, 0x0200, 0, 0, 0, 1, cmdcolr, x, y,
                             pixels, &info));
    CHECK(info.frame_id == 1U);
    CHECK(frame_word(pixels, 0U, 0U, 0x7C1F)); /* sprite above NBG0 */
    CHECK(frame_word(pixels, 0U, 1U, 0x03E0)); /* tile below the sprite */
    return 1;
}


/* SPTYPE 2-F is refused at the FBCR=3 trigger with GRAPHICS_CONFIGURATION before
 * any frame publishes; the job stays ERASED and the fault names the trigger
 * store. */
static int check_sptype_fault(void)
{
    vs_instance *m = NULL;
    vs_advance_result r;
    vs_graphics_work_info w;
    static uint8_t pixels[FRAME_CAPACITY];
    vs_video_frame_info info;
    static const uint16_t cmdcolr[1] = {0x2010};
    static const uint16_t x[1] = {0};
    static const uint16_t y[1] = {0};

    gp = 0;
    write_priority_tile_tuple(0x0002, 1, 0x0200, 0, 0, 0);
    put(CRAM + 2U, 0x03E0, 1);
    put(CRAM + 34U, 0x7C1F, 1);
    put(VRAM + 0x2000U, 0x1111, 1);
    put(VRAM + 0x2004U, 0x1111, 1);
    put(VRAM + 0x20U, 0x0100, 1);
    priority_sprite(0, cmdcolr[0], x[0], y[0]);
    put(VDP1 + 0x800U, 0x1111, 1);
    put(VDP1 + 0x802U, 0x1111, 1);
    put(VDP1 + 0x20U, 0x8000, 1);
    put(UINT32_C(0x05d00006), 0x0000, 1);
    put(UINT32_C(0x05d00008), 0x0000, 1);
    put(UINT32_C(0x05d0000a), 0x0201, 1);
    put(UINT32_C(0x05d00004), 0x0001, 1); /* FETCH */
    bounded_wait(40);
    put(UINT32_C(0x05d00002), 0x0002, 1); /* ERASE */
    bounded_wait(40);
    put(UINT32_C(0x05d00002), 0x0003, 1); /* trigger: SPTYPE 2 refused */
    op(0x001b);
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY, &m) == VS_OK);
    CHECK(vs_instance_load_direct(m, guest, gp, BASE, BASE) == VS_OK);
    CHECK(drain(m, 4096, &r));
    CHECK(r.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT);
    CHECK(r.fault_kind == VS_GUEST_FAULT_GRAPHICS_CONFIGURATION);
    CHECK(r.fault_address == 0x05d00002 && r.fault_address_valid == 1);
    CHECK(vs_instance_graphics_work_get(m, &w) == VS_OK && w.job == VS_GRAPHICS_JOB_ERASED);
    CHECK(vs_instance_copy_video_frame(m, pixels, FRAME_CAPACITY, &info) == VS_NOT_READY);
    CHECK(vs_instance_destroy(&m) == VS_OK);
    return 1;
}

/* A reserved PRINA bit on profile 9 keeps the whole-word > 7 refusal: the 0x7777
 * write mask accepts the store and the FBCR=3 trigger faults
 * GRAPHICS_CONFIGURATION, leaving the job ERASED and publishing no frame. */
static int check_profile9_reserved_prina_fault(void)
{
    vs_instance *m = NULL;
    vs_advance_result r;
    vs_graphics_work_info w;
    static uint8_t pixels[FRAME_CAPACITY];
    vs_video_frame_info info;
    static const uint16_t cmdcolr[1] = {0x2010};
    static const uint16_t x[1] = {0};
    static const uint16_t y[1] = {0};

    gp = 0;
    write_priority_tile_tuple(0x0001, 0x0010, 0x0200, 0, 0, 0);
    put(CRAM + 2U, 0x03E0, 1);
    put(CRAM + 34U, 0x7C1F, 1);
    put(VRAM + 0x2000U, 0x1111, 1);
    put(VRAM + 0x2004U, 0x1111, 1);
    put(VRAM + 0x20U, 0x0100, 1);
    priority_sprite(0, cmdcolr[0], x[0], y[0]);
    put(VDP1 + 0x800U, 0x1111, 1);
    put(VDP1 + 0x802U, 0x1111, 1);
    put(VDP1 + 0x20U, 0x8000, 1);
    put(UINT32_C(0x05d00006), 0x0000, 1);
    put(UINT32_C(0x05d00008), 0x0000, 1);
    put(UINT32_C(0x05d0000a), 0x0201, 1);
    put(UINT32_C(0x05d00004), 0x0001, 1); /* FETCH */
    bounded_wait(40);
    put(UINT32_C(0x05d00002), 0x0002, 1); /* ERASE */
    bounded_wait(40);
    put(UINT32_C(0x05d00002), 0x0003, 1); /* trigger: reserved PRINA refused */
    op(0x001b);
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY, &m) == VS_OK);
    CHECK(vs_instance_load_direct(m, guest, gp, BASE, BASE) == VS_OK);
    CHECK(drain(m, 4096, &r));
    CHECK(r.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT);
    CHECK(r.fault_kind == VS_GUEST_FAULT_GRAPHICS_CONFIGURATION);
    CHECK(r.fault_address == 0x05d00002 && r.fault_address_valid == 1);
    CHECK(vs_instance_graphics_work_get(m, &w) == VS_OK && w.job == VS_GRAPHICS_JOB_ERASED);
    CHECK(vs_instance_copy_video_frame(m, pixels, FRAME_CAPACITY, &info) == VS_NOT_READY);
    CHECK(vs_instance_destroy(&m) == VS_OK);
    return 1;
}

/* PRISA-PRISD admit only bits 2-0 and 10-8. 0x0707 publishes; 0x0808 (bit 11)
 * faults DATA_RANGE at the register store before any frame. */
static int check_prisa_prisd_admission(void)
{
    static uint8_t pixels[FRAME_CAPACITY];
    static const uint16_t cmdcolr[1] = {0x2010};
    static const uint16_t x[1] = {0};
    static const uint16_t y[1] = {0};
    vs_video_frame_info info;
    vs_instance *m = NULL;
    vs_advance_result r;

    CHECK(run_priority_scene(0x0001, 1, 0x0707, 0x0707, 0x0707, 0x0707, 1,
                             cmdcolr, x, y, pixels, &info));
    CHECK(info.frame_id == 1U);
    CHECK(frame_word(pixels, 0U, 0U, 0x7C1F)); /* PRISA high field 7 wins */

    gp = 0;
    write_priority_tile_tuple(0x0001, 1, 0x0707, 0x0707, 0x0707, 0x0707);
    put(REG + 0x0f0U, 0x0808, 1); /* reserved bit 11 */
    op(0x001b);
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY, &m) == VS_OK);
    CHECK(vs_instance_load_direct(m, guest, gp, BASE, BASE) == VS_OK);
    CHECK(drain(m, 4096, &r));
    CHECK(r.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT);
    CHECK(r.fault_kind == VS_GUEST_FAULT_DATA_RANGE);
    CHECK(r.fault_address == UINT32_C(0x05f800f0) && r.fault_address_valid == 1);
    CHECK(vs_instance_copy_video_frame(m, pixels, FRAME_CAPACITY, &info) == VS_NOT_READY);
    CHECK(vs_instance_destroy(&m) == VS_OK);
    return 1;
}

/* A profile-9 CMDCOLR reserved bit (CC 12-11 or low 3-0) faults GRAPHICS_COMMAND
 * at decode and no frame publishes. */
static int run_cmdcolr_fault(uint16_t cmdcolr)
{
    vs_instance *m = NULL;
    vs_advance_result r;
    static uint8_t pixels[FRAME_CAPACITY];
    vs_video_frame_info info;

    gp = 0;
    priority_sprite(0, cmdcolr, 0, 0);
    put(VDP1 + 0x800U, 0x1111, 1);
    put(VDP1 + 0x802U, 0x1111, 1);
    put(VDP1 + 0x20U, 0x8000, 1);
    put(UINT32_C(0x05d00004), 0x0001, 1);
    op(0x001b);
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY, &m) == VS_OK);
    CHECK(vs_instance_load_direct(m, guest, gp, BASE, BASE) == VS_OK);
    CHECK(drain(m, 4096, &r));
    CHECK(r.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT);
    CHECK(r.fault_kind == VS_GUEST_FAULT_GRAPHICS_COMMAND);
    CHECK(vs_instance_copy_video_frame(m, pixels, FRAME_CAPACITY, &info) == VS_NOT_READY);
    CHECK(vs_instance_destroy(&m) == VS_OK);
    return 1;
}

static int check_cmdcolr_reserved_refused(void)
{
    CHECK(run_cmdcolr_fault(0x1010)); /* CC bit 12 */
    CHECK(run_cmdcolr_fault(0x0810)); /* CC bit 11 */
    CHECK(run_cmdcolr_fault(0x0001)); /* low bit 0 */
    return 1;
}

/* Profile 8 keeps the 0xF80F CMDCOLR mask: the profile-9 PR carrier 0x2010
 * faults GRAPHICS_COMMAND, proving the 0x180F widening is profile-9-only. */
static int check_profile8_cmdcolr_preservation(void)
{
    vs_instance *m = NULL;
    vs_advance_result r;

    gp = 0;
    put(VDP1 + 0x04U, 0x0000, 1); /* CMDPMOD */
    put(VDP1 + 0x06U, 0x2010, 1); /* CMDCOLR: admitted only by profile 9 */
    put(VDP1 + 0x08U, 0x0100, 1);
    put(VDP1 + 0x0aU, 0x0101, 1);
    put(VDP1 + 0x0cU, 0, 1);
    put(VDP1 + 0x0eU, 0, 1);
    put(VDP1 + 0x20U, 0x8000, 1);
    put(UINT32_C(0x05d00004), 0x0001, 1);
    op(0x001b);
    CHECK(launch_profile8(&m) && drain(m, 4096, &r));
    CHECK(r.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT);
    CHECK(r.fault_kind == VS_GUEST_FAULT_GRAPHICS_COMMAND);
    CHECK(vs_instance_destroy(&m) == VS_OK);
    return 1;
}


/* Every pinned field, the unavailable mask, and the required-pointer/profile
 * refusal precedence with caller storage preserved. */
static int check_query_contract(void)
{
    vs_vdp1_command_profile_info info, before;

    CHECK(VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY == 9);
    CHECK(VS_GUEST_FAULT_CRAM_UNSUPPORTED == 22);
    CHECK(VS_GUEST_FAULT_GRAPHICS_LINK_TARGET == 23);
    CHECK(VS_GUEST_FAULT_GRAPHICS_LIST_EXHAUSTED == 24);
    CHECK(VS_GUEST_FAULT_GRAPHICS_NBG1_MODE == 25);
    CHECK(VS_GUEST_FAULT_GRAPHICS_NBG1_CONFLICT == 26);
    CHECK(VS_GUEST_FAULT_GRAPHICS_CALL_NESTED == 27);
    CHECK(VS_GUEST_FAULT_GRAPHICS_RETURN_EMPTY == 28);
    CHECK(vs_vdp1_command_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY, &info) == VS_OK);

    CHECK(info.command_list_available == 1);
    CHECK(info.jp_next == 1);
    CHECK(info.jp_assign == 1);
    CHECK(info.jp_skip_next == 1);
    CHECK(info.jp_skip_assign == 1);
    CHECK(info.jp_call == 0);
    CHECK(info.jp_return == 0);
    CHECK(info.cmdctrl_jp_first_bit == 12);
    CHECK(info.cmdctrl_jp_last_bit == 14);
    CHECK(info.cmdlink_vram_divisor == 8);
    CHECK(info.cmdlink_alignment == 0x20);
    CHECK(info.cmdlink_max_target == 0x7ffe0);
    CHECK(info.fetched_word_cap == 4096);
    CHECK(info.command_record_bytes == 32);
    CHECK(info.sptype_type0_available == 1);
    CHECK(info.sptype_type1_available == 1);
    CHECK(info.pr_type0_first_bit == 15);
    CHECK(info.pr_type0_last_bit == 14);
    CHECK(info.pr_type1_first_bit == 15);
    CHECK(info.pr_type1_last_bit == 13);
    CHECK(info.priority_registers == 4);
    CHECK(info.priority_fields_per_register == 2);
    CHECK(info.priority_bits == 3);
    CHECK(info.priority_min == 0);
    CHECK(info.priority_max == 7);
    CHECK(info.priority_transparent == 0);
    CHECK(info.priority_larger_wins == 1);
    CHECK(info.priority_tie_sprite == 1);
    CHECK(info.surface_encoding == VS_VDP1_SURFACE_INDEXED_BANK_WORD);
    CHECK(info.cram_write_policy == VS_VDP1_CRAM_LIVE);
    CHECK(info.raster_sample_policy == VS_VDP1_SAMPLE_TILE_LATCHED_BITMAP_LIVE);
    CHECK(info.bits_per_pixel == 4);
    CHECK(info.cram_entries == 2048);
    CHECK(info.unavailable_features ==
          (VS_VDP1_COMMAND_UNAVAILABLE_8BPP |
           VS_VDP1_COMMAND_UNAVAILABLE_CALL_RETURN |
           VS_VDP1_COMMAND_UNAVAILABLE_HARDWARE_TIMING));
    CHECK(info.hardware_timing_qualified == 0);
    CHECK(info.time_model_version == VS_TIME_MODEL_VERSION);

    /* Required pointer first, then the profile check; output unchanged on refusal.
     * The wrong-profile NULL cases are what make the precedence observable: an
     * implementation that checked the profile first would return VS_UNSUPPORTED
     * instead of VS_INVALID_ARGUMENT. */
    CHECK(vs_vdp1_command_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY, NULL) ==
          VS_INVALID_ARGUMENT);
    CHECK(vs_vdp1_command_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_INDEXED, NULL) ==
          VS_INVALID_ARGUMENT);
    CHECK(vs_vdp1_command_profile_get((vs_profile_id)13, NULL) == VS_INVALID_ARGUMENT);

    memset(&info, 0xa5, sizeof info);
    memcpy(&before, &info, sizeof info);
    CHECK(vs_vdp1_command_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_INDEXED, &info) == VS_UNSUPPORTED);
    CHECK(memcmp(&info, &before, sizeof info) == 0);

    memset(&info, 0xa5, sizeof info);
    memcpy(&before, &info, sizeof info);
    CHECK(vs_vdp1_command_profile_get((vs_profile_id)13, &info) == VS_UNSUPPORTED);
    CHECK(memcmp(&info, &before, sizeof info) == 0);

    memset(&info, 0xa5, sizeof info);
    memcpy(&before, &info, sizeof info);
    CHECK(vs_vdp1_command_profile_get((vs_profile_id)99, &info) == VS_UNSUPPORTED);
    CHECK(memcmp(&info, &before, sizeof info) == 0);
    return 1;
}

/* Profile 9 is a first-class public profile that inherits profile 8. The
 * profile-8 sprite query stays exact-equality profile 8 and refuses profile 9. */
static int check_identity(void)
{
    vs_profile_info p9;
    vs_profile_info p10;
    vs_profile_info p11;
    vs_vdp1_sprite_profile_info sprite, sprite_sentinel;
    vs_vdp1_command_profile_info command, command_sentinel;
    vs_vdp2_tile_profile_info tile;
    vs_raster_profile_info raster;
    vs_graphics_profile_info graphics;
    vs_video_capability_info video;
    vs_instance *slot = NULL;

    CHECK(VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY == 9);
    CHECK(vs_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY, &p9) == VS_OK);
    CHECK(p9.name != NULL && strcmp(p9.name, "direct-load-sh2-command-priority-provisional") == 0);
    CHECK(p9.machine != NULL && strstr(p9.machine, "built on profile 8") != NULL);
    /* The machine string must present the command-list control as implemented in
     * Phase 39 and per-sprite priority as implemented in Phase 40. */
    CHECK(p9.machine != NULL &&
          strstr(p9.machine, "implements the Phase 39 VDP1 command-list control") != NULL);
    CHECK(p9.machine != NULL &&
          strstr(p9.machine, "implements per-sprite priority (SPTYPE 0/1, PRISA-PRISD, per-pixel comparison against NBG0)") != NULL);
    CHECK(!p9.retail_ipl_available && !p9.firmware_boot_available && !p9.disc_boot_available);

    /* Profile 10 is an append-only identity built on profile 9. */
    CHECK(VS_PROFILE_DIRECT_LOAD_SH2_ADDRESS_ERROR == 10);
    CHECK(vs_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_ADDRESS_ERROR, &p10) == VS_OK);
    CHECK(p10.name != NULL &&
          strcmp(p10.name, "direct-load-sh2-address-error-provisional") == 0);
    CHECK(p10.machine != NULL && strstr(p10.machine, "built on profile 9") != NULL);
    CHECK(p10.machine != NULL &&
          strstr(p10.machine, "Phase 53 vector 9 data/fetch alignment and range delivery to VBR+0x24") != NULL);
    CHECK(p10.machine != NULL &&
          strstr(p10.machine, "profiles 1-9 keep the typed terminal fault") != NULL);
    CHECK(!p10.retail_ipl_available && !p10.firmware_boot_available &&
          !p10.disc_boot_available);

    /* The profile-8 sprite query stays exact-equality 8. */
    CHECK(vs_vdp1_sprite_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY, &sprite) ==
          VS_UNSUPPORTED);

    /* Profile-8 inheritance through the shared predicates. */
    CHECK(vs_vdp2_tile_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY, &tile) == VS_OK);
    CHECK(tile.tile_plane_available == 1 && tile.color_ram_available == 1);

    CHECK(vs_raster_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY, &raster) == VS_OK);
    CHECK(raster.time_policy == VS_RASTER_TIME_SYNTHETIC);
    CHECK(raster.source_policy == VS_INTERRUPT_SOURCE_POLICY_HIGHEST_LEVEL_FIXED_ORDER);

    CHECK(vs_graphics_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY, &graphics) == VS_OK);
    CHECK(graphics.interrupts_available == 1);

    CHECK(vs_video_capability(VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY, &video) == VS_OK);
    CHECK(video.available == 1 && video.format == VS_VIDEO_FORMAT_RGB555_BE &&
          video.width == 320 && video.height == 224);

    /* The created instance is released before the test returns so ASan/UBSan is
     * clean. */
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY, &slot) == VS_OK);
    CHECK(vs_instance_destroy(&slot) == VS_OK);

    /* Profile 10 is a true profile-9 superset through the shared predicates. */
    CHECK(vs_vdp2_tile_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_ADDRESS_ERROR, &tile) == VS_OK);
    CHECK(tile.tile_plane_available == 1 && tile.color_ram_available == 1);
    CHECK(vs_raster_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_ADDRESS_ERROR, &raster) == VS_OK);
    CHECK(vs_graphics_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_ADDRESS_ERROR, &graphics) == VS_OK);
    CHECK(vs_video_capability(VS_PROFILE_DIRECT_LOAD_SH2_ADDRESS_ERROR, &video) == VS_OK);
    CHECK(video.available == 1 && video.format == VS_VIDEO_FORMAT_RGB555_BE &&
          video.width == 320 && video.height == 224);

    /* The exact-equality sprite (8) and command (9) queries refuse profile 10 and
     * preserve caller storage. */
    memset(&sprite, 0xa5, sizeof sprite);
    memcpy(&sprite_sentinel, &sprite, sizeof sprite);
    CHECK(vs_vdp1_sprite_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_ADDRESS_ERROR, &sprite) ==
          VS_UNSUPPORTED);
    CHECK(memcmp(&sprite, &sprite_sentinel, sizeof sprite) == 0);
    memset(&command, 0xa5, sizeof command);
    memcpy(&command_sentinel, &command, sizeof command);
    CHECK(vs_vdp1_command_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_ADDRESS_ERROR, &command) ==
          VS_UNSUPPORTED);
    CHECK(memcmp(&command, &command_sentinel, sizeof command) == 0);

    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2_ADDRESS_ERROR, &slot) == VS_OK);
    CHECK(vs_instance_destroy(&slot) == VS_OK);

    /* Profile 11 is an append-only identity built on profile 10. */
    CHECK(VS_PROFILE_DIRECT_LOAD_SH2_NBG1 == 11);
    CHECK(vs_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_NBG1, &p11) == VS_OK);
    CHECK(p11.name != NULL &&
          strcmp(p11.name, "direct-load-sh2-nbg1-provisional") == 0);
    CHECK(p11.machine != NULL && strstr(p11.machine, "built on profile 10") != NULL);
    CHECK(p11.machine != NULL &&
          strstr(p11.machine,
                 "vector 9 data/fetch alignment and range delivery to VBR+0x24 inherited from profile 10") != NULL);
    CHECK(!p11.retail_ipl_available && !p11.firmware_boot_available &&
          !p11.disc_boot_available);

    /* Profile 11 is a true profile-10 superset through the shared predicates. */
    CHECK(vs_vdp2_tile_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_NBG1, &tile) == VS_OK);
    CHECK(tile.tile_plane_available == 1 && tile.color_ram_available == 1);
    CHECK(vs_raster_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_NBG1, &raster) == VS_OK);
    CHECK(raster.time_policy == VS_RASTER_TIME_SYNTHETIC);
    CHECK(raster.source_policy == VS_INTERRUPT_SOURCE_POLICY_HIGHEST_LEVEL_FIXED_ORDER);
    CHECK(vs_graphics_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_NBG1, &graphics) == VS_OK);
    CHECK(graphics.interrupts_available == 1);
    CHECK(vs_video_capability(VS_PROFILE_DIRECT_LOAD_SH2_NBG1, &video) == VS_OK);
    CHECK(video.available == 1 && video.format == VS_VIDEO_FORMAT_RGB555_BE &&
          video.width == 320 && video.height == 224);

    /* The exact-equality sprite (8) and command (9) queries refuse profile 11 and
     * preserve caller storage. */
    memset(&sprite, 0xa5, sizeof sprite);
    memcpy(&sprite_sentinel, &sprite, sizeof sprite);
    CHECK(vs_vdp1_sprite_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_NBG1, &sprite) ==
          VS_UNSUPPORTED);
    CHECK(memcmp(&sprite, &sprite_sentinel, sizeof sprite) == 0);
    memset(&command, 0xa5, sizeof command);
    memcpy(&command_sentinel, &command, sizeof command);
    CHECK(vs_vdp1_command_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_NBG1, &command) ==
          VS_UNSUPPORTED);
    CHECK(memcmp(&command, &command_sentinel, sizeof command) == 0);

    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2_NBG1, &slot) == VS_OK);
    CHECK(vs_instance_destroy(&slot) == VS_OK);
    return 1;
}

/* A canonical byte stream over profiles 1-7 metadata plus the profile-7 tile and
 * profile-6/7 raster scalars, hashed with 32-bit FNV-1a. The exact string and
 * field assertions above are the independent anchors; this digest is a
 * regression guard over the same data and must stay 0x13d34bad. */
static void digest_append(uint8_t *stream, size_t *length, const void *data, size_t size)
{
    memcpy(stream + *length, data, size);
    *length += size;
}

static void digest_text(uint8_t *stream, size_t *length, const char *text)
{
    const size_t size = strlen(text);
    digest_append(stream, length, text, size);
    stream[(*length)++] = 0;
}

static void digest_scalar(uint8_t *stream, size_t *length, uint64_t value)
{
    char text[32];
    const int size = snprintf(text, sizeof text, "%llu", (unsigned long long)value);
    digest_append(stream, length, text, (size_t)size);
    stream[(*length)++] = 0;
}

static uint32_t preservation_digest(void)
{
    static const vs_profile_id profiles[] = {
        VS_PROFILE_DIRECT_DIAGNOSTIC, VS_PROFILE_SHARED_DIAGNOSTIC, VS_PROFILE_DIRECT_LOAD,
        VS_PROFILE_DIRECT_LOAD_GRAPHICS, VS_PROFILE_DIRECT_LOAD_AUDIO,
        VS_PROFILE_DIRECT_LOAD_SH2, VS_PROFILE_DIRECT_LOAD_SH2_TILE
    };
    uint8_t stream[8192];
    size_t length = 0;
    uint32_t hash = UINT32_C(2166136261);
    vs_vdp2_tile_profile_info tile;
    vs_raster_profile_info raster6, raster7;

    for (size_t i = 0; i < sizeof profiles / sizeof profiles[0]; ++i) {
        vs_profile_info info;
        if (vs_profile_get(profiles[i], &info) != VS_OK) return 0;
        digest_text(stream, &length, info.name);
        digest_text(stream, &length, info.machine);
        digest_text(stream, &length, info.revision);
        digest_text(stream, &length, info.area);
        digest_text(stream, &length, info.video_timing);
        digest_text(stream, &length, info.boot_route);
        digest_text(stream, &length, info.media);
        digest_text(stream, &length, info.peripherals);
    }

    if (vs_vdp2_tile_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_TILE, &tile) != VS_OK) return 0;
    digest_scalar(stream, &length, tile.tile_plane_available);
    digest_scalar(stream, &length, tile.color_ram_available);
    digest_scalar(stream, &length, tile.cell_width);
    digest_scalar(stream, &length, tile.cell_height);
    digest_scalar(stream, &length, tile.bits_per_dot);
    digest_scalar(stream, &length, tile.colors);
    digest_scalar(stream, &length, tile.cram_entries);
    digest_scalar(stream, &length, tile.palette_bits);
    digest_scalar(stream, &length, tile.dot_bits);
    digest_scalar(stream, &length, tile.plane_width_cells);
    digest_scalar(stream, &length, tile.plane_height_cells);
    digest_scalar(stream, &length, tile.integer_scroll_available);
    digest_scalar(stream, &length, tile.priority_under_sprites);
    digest_scalar(stream, &length, tile.unavailable_features);
    digest_scalar(stream, &length, tile.hardware_timing_qualified);

    if (vs_raster_profile_get(VS_PROFILE_DIRECT_LOAD_SH2, &raster6) != VS_OK) return 0;
    if (vs_raster_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_TILE, &raster7) != VS_OK) return 0;
    digest_scalar(stream, &length, raster6.lines);
    digest_scalar(stream, &length, raster6.effective_lines);
    digest_scalar(stream, &length, raster6.ticks_per_line);
    digest_scalar(stream, &length, raster6.hblank_tick);
    digest_scalar(stream, &length, raster6.vblank_in_line);
    digest_scalar(stream, &length, raster6.vblank_out_line);
    digest_scalar(stream, &length, raster6.ticks_per_frame);
    digest_scalar(stream, &length, (uint64_t)raster6.time_policy);
    digest_scalar(stream, &length, (uint64_t)raster6.source_policy);
    digest_scalar(stream, &length, raster6.not_modelled_mask);
    digest_scalar(stream, &length, raster6.hardware_timing_qualified);
    digest_scalar(stream, &length, raster6.time_model_version);
    digest_scalar(stream, &length, raster7.lines);
    digest_scalar(stream, &length, raster7.effective_lines);
    digest_scalar(stream, &length, raster7.ticks_per_line);
    digest_scalar(stream, &length, raster7.hblank_tick);
    digest_scalar(stream, &length, raster7.vblank_in_line);
    digest_scalar(stream, &length, raster7.vblank_out_line);
    digest_scalar(stream, &length, raster7.ticks_per_frame);
    digest_scalar(stream, &length, (uint64_t)raster7.time_policy);
    digest_scalar(stream, &length, (uint64_t)raster7.source_policy);
    digest_scalar(stream, &length, raster7.not_modelled_mask);
    digest_scalar(stream, &length, raster7.hardware_timing_qualified);
    digest_scalar(stream, &length, raster7.time_model_version);

    for (size_t i = 0; i < length; ++i) {
        hash ^= stream[i];
        hash *= UINT32_C(16777619);
    }
    return hash;
}

/* The profiles 1-7 digest must not move: the profile-11 PRINA exception is the
 * only relaxation and profiles 8/9 keep the whole-word > 7 refusal. */
static int check_preservation_digest(void)
{
    const uint32_t first = preservation_digest();
    const uint32_t second = preservation_digest();

    CHECK(first == UINT32_C(0x13d34bad));
    CHECK(second == first);
    return 1;
}

/* Jump assign: the current record draws, the next fetch is the validated
 * CMDLINK target (0x05c00100), and the sequential record at 0x05c00020 is a
 * trap that must not be fetched. */
static int check_jump_assign(void)
{
    vs_instance *m=NULL;vs_advance_result r;vs_graphics_work_info w;
    gp=0;
    sprite9(0,0x1000,0x0020,0x40,0x0101);   /* jump assign -> 0x05c00100 */
    put(0x05c00020,0x0020,1);               /* trap: nonzero low CMD bits */
    put(0x05c00100,0x8000,1);               /* END at the link target */
    put(0x05d00004,1,1);op(0x001b);
    CHECK(launch(&m) && drain(m,4096,&r));
    CHECK(r.stop_reason==VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT);
    CHECK(r.fault_kind==VS_GUEST_FAULT_NONE);
    CHECK(vs_instance_graphics_work_get(m,&w)==VS_OK && w.command_records==2 && w.edsr==2 &&
          w.source_reads>0);
    CHECK(vs_instance_destroy(&m)==VS_OK);return 1;
}

/* A misaligned CMDLINK target faults at decode before any fetch of the target;
 * the current record does not draw and no source word is read. */
static int check_invalid_link(void)
{
    vs_instance *m=NULL;vs_advance_result r;vs_graphics_work_info w;vs_fault_history h;
    gp=0;
    sprite9(0,0x1000,0x0001,0x40,0x0101);   /* target 0x05c00008, misaligned */
    put(0x05d00004,1,1);op(0x001b);
    CHECK(launch(&m) && drain(m,4096,&r));
    CHECK(r.stop_reason==VS_ADVANCE_STOP_GUEST_FAULT);
    CHECK(r.fault_kind==VS_GUEST_FAULT_GRAPHICS_LINK_TARGET);
    CHECK(r.fault_address==0x05c00008 && r.fault_address_valid==1 && r.fault_pc_valid==0);
    CHECK(vs_instance_graphics_work_get(m,&w)==VS_OK && w.command_words==16 &&
          w.command_records==1 && w.source_reads==0 && w.drawing_writes==0);
    CHECK(vs_instance_fault_history_get(m,&h)==VS_OK && h.count==1 &&
          h.events[0].stage==VS_FAULT_STAGE_GRAPHICS);
    CHECK(vs_instance_destroy(&m)==VS_OK);return 1;
}

/* A valid 32-byte-aligned jump-assign target (0x05c00020) is admitted. A
 * stricter-than-0x1F alignment mask (0x3F) would wrongly reject it with
 * LINK_TARGET, so this case isolates the 0x20 alignment rule from the fetch-site
 * guard that repeats the 0x1F mask. */
static int check_invalid_link_strict_alignment(void)
{
    vs_instance *m=NULL;vs_advance_result r;vs_graphics_work_info w;
    gp=0;
    sprite9(0,0x1000,0x0004,0x40,0x0101);   /* jump assign -> 0x05c00020, 32-aligned */
    put(0x05c00020,0x8000,1);               /* END at the link target */
    put(0x05d00004,1,1);op(0x001b);
    CHECK(launch(&m) && drain(m,4096,&r));
    CHECK(r.stop_reason==VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT);
    CHECK(r.fault_kind==VS_GUEST_FAULT_NONE);
    CHECK(vs_instance_graphics_work_get(m,&w)==VS_OK && w.command_records==2 && w.edsr==2);
    CHECK(vs_instance_destroy(&m)==VS_OK);return 1;
}

/* The largest valid 32-byte-aligned target (0x7FFE0) is admitted and its
 * 16-word record fetch fits inside vdp1_vram. */
static int check_max_target(void)
{
    vs_instance *m=NULL;vs_advance_result r;vs_graphics_work_info w;
    gp=0;
    sprite9(0,0x1000,0xFFFC,0x40,0x0101);   /* jump assign -> 0x05c7FFE0 */
    put(0x05c7FFE0,0x8000,1);               /* END at the last record */
    put(0x05d00004,1,1);op(0x001b);
    CHECK(launch(&m) && drain(m,4096,&r));
    CHECK(r.stop_reason==VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT);
    CHECK(r.fault_kind==VS_GUEST_FAULT_NONE);
    CHECK(vs_instance_graphics_work_get(m,&w)==VS_OK && w.command_records==2 && w.edsr==2 &&
          w.source_reads>0);
    CHECK(vs_instance_destroy(&m)==VS_OK);return 1;
}

/* A sequential advance from the last valid record (0x7FFE0) to 0x80000 faults
 * LINK_TARGET at decode, so no fetch occurs past the last record. */
static int check_sequential_overflow(void)
{
    vs_instance *m=NULL;vs_advance_result r;vs_graphics_work_info w;vs_fault_history h;
    gp=0;
    sprite9(0,0x1000,0xFFFC,0x40,0x0101);           /* jump assign -> 0x05c7FFE0 */
    sprite9(0x7FFE0U/32U,0x0000,0x0000,0x40,0x0101); /* jump next at the last record */
    put(0x05d00004,1,1);op(0x001b);
    CHECK(launch(&m) && drain(m,4096,&r));
    CHECK(r.stop_reason==VS_ADVANCE_STOP_GUEST_FAULT);
    CHECK(r.fault_kind==VS_GUEST_FAULT_GRAPHICS_LINK_TARGET);
    CHECK(r.fault_address==0x05c80000 && r.fault_address_valid==1 && r.fault_pc_valid==0);
    CHECK(vs_instance_graphics_work_get(m,&w)==VS_OK && w.command_records==2 &&
          w.command_words==32);
    CHECK(vs_instance_fault_history_get(m,&h)==VS_OK && h.count==1 &&
          h.events[0].stage==VS_FAULT_STAGE_GRAPHICS);
    CHECK(vs_instance_destroy(&m)==VS_OK);return 1;
}

/* Skip-next: the record is not processed, its CMDLINK is ignored, and the list
 * advances +0x20 to the END record. No source read and no drawing write. */
static int check_skip_next(void)
{
    vs_instance *m=NULL;vs_advance_result r;vs_graphics_work_info w;
    gp=0;
    sprite9(0,0x4000,0x0040,0x40,0x0101);   /* skip-next; CMDLINK must be ignored */
    put(0x05c00020,0x8000,1);               /* END at +0x20 */
    put(0x05d00004,1,1);op(0x001b);
    CHECK(launch(&m) && drain(m,4096,&r));
    CHECK(r.stop_reason==VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT);
    CHECK(r.fault_kind==VS_GUEST_FAULT_NONE);
    CHECK(vs_instance_graphics_work_get(m,&w)==VS_OK && w.command_records==2 && w.edsr==2 &&
          w.drawing_writes==0 && w.source_reads==0);
    CHECK(vs_instance_destroy(&m)==VS_OK);return 1;
}

/* Skip-assign: the record is not processed and the list jumps to the validated
 * CMDLINK target; the sequential trap is never fetched. */
static int check_skip_assign(void)
{
    vs_instance *m=NULL;vs_advance_result r;vs_graphics_work_info w;
    gp=0;
    sprite9(0,0x5000,0x0020,0x40,0x0101);   /* skip-assign -> 0x05c00100 */
    put(0x05c00020,0x0020,1);               /* trap at the sequential record */
    put(0x05c00100,0x8000,1);               /* END at the link target */
    put(0x05d00004,1,1);op(0x001b);
    CHECK(launch(&m) && drain(m,4096,&r));
    CHECK(r.stop_reason==VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT);
    CHECK(r.fault_kind==VS_GUEST_FAULT_NONE);
    CHECK(vs_instance_graphics_work_get(m,&w)==VS_OK && w.command_records==2 && w.edsr==2 &&
          w.drawing_writes==0 && w.source_reads==0);
    CHECK(vs_instance_destroy(&m)==VS_OK);return 1;
}

/* Jump-next with a nonzero CMDLINK is admitted and ignored: the record draws and
 * advances +0x20 rather than following the link. */
static int check_jump_next_ignores_link(void)
{
    vs_instance *m=NULL;vs_advance_result r;vs_graphics_work_info w;
    gp=0;
    sprite9(0,0x0000,0x0040,0x40,0x0101);   /* jump next; CMDLINK ignored */
    put(0x05c00020,0x8000,1);               /* END at +0x20 */
    put(0x05d00004,1,1);op(0x001b);
    CHECK(launch(&m) && drain(m,4096,&r));
    CHECK(r.stop_reason==VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT);
    CHECK(r.fault_kind==VS_GUEST_FAULT_NONE);
    CHECK(vs_instance_graphics_work_get(m,&w)==VS_OK && w.command_records==2 && w.edsr==2 &&
          w.source_reads>0);
    CHECK(vs_instance_destroy(&m)==VS_OK);return 1;
}

/* END is checked before JP: an END bit with JP bits (0x9000) is a command fault,
 * not a jump. */
static int check_end_jp_rejected(void)
{
    vs_instance *m=NULL;vs_advance_result r;
    gp=0;
    sprite9(0,0x9000,0x0000,0x40,0x0101);
    put(0x05d00004,1,1);op(0x001b);
    CHECK(launch(&m) && drain(m,4096,&r));
    CHECK(r.stop_reason==VS_ADVANCE_STOP_GUEST_FAULT);
    CHECK(r.fault_kind==VS_GUEST_FAULT_GRAPHICS_COMMAND);
    CHECK(vs_instance_destroy(&m)==VS_OK);return 1;
}

/* Only exactly 0x8000 with a zero payload terminates: an END record with one
 * nonzero payload word is a command fault. */
static int check_end_payload_rejected(void)
{
    vs_instance *m=NULL;vs_advance_result r;
    gp=0;
    sprite9(0,0x8000,0x0001,0x40,0x0101);   /* END bit plus nonzero CMDLINK payload */
    put(0x05d00004,1,1);op(0x001b);
    CHECK(launch(&m) && drain(m,4096,&r));
    CHECK(r.stop_reason==VS_ADVANCE_STOP_GUEST_FAULT);
    CHECK(r.fault_kind==VS_GUEST_FAULT_GRAPHICS_COMMAND);
    CHECK(vs_instance_destroy(&m)==VS_OK);return 1;
}

/* END exactness covers the whole payload: a nonzero word at i>=2 (not only
 * CMDLINK at i=1) is a command fault. sprite9 places the source at i=4 and the
 * size at i=5 with a zero CMDLINK, so a check restricted to i==1 would let this
 * END terminate normally. */
static int check_end_payload_after_link_rejected(void)
{
    vs_instance *m=NULL;vs_advance_result r;
    gp=0;
    sprite9(0,0x8000,0x0000,0x40,0x0101);   /* END with payload at i=4/5, not CMDLINK */
    put(0x05d00004,1,1);op(0x001b);
    CHECK(launch(&m) && drain(m,4096,&r));
    CHECK(r.stop_reason==VS_ADVANCE_STOP_GUEST_FAULT);
    CHECK(r.fault_kind==VS_GUEST_FAULT_GRAPHICS_COMMAND);
    CHECK(vs_instance_destroy(&m)==VS_OK);return 1;
}

/* A skip record validates only CMDCTRL; a nonzero low CMD (0x4001) faults. */
static int check_skip_cmd_rejected(void)
{
    vs_instance *m=NULL;vs_advance_result r;
    gp=0;
    sprite9(0,0x4001,0x0000,0x40,0x0101);
    put(0x05d00004,1,1);op(0x001b);
    CHECK(launch(&m) && drain(m,4096,&r));
    CHECK(r.stop_reason==VS_ADVANCE_STOP_GUEST_FAULT);
    CHECK(r.fault_kind==VS_GUEST_FAULT_GRAPHICS_COMMAND);
    CHECK(vs_instance_destroy(&m)==VS_OK);return 1;
}

/* Jump-call (JP=6) is out of profile 9 (38-GATE row 19) and is refused at decode
 * with GRAPHICS_COMMAND. An admission set widened to include JP=6 would draw the
 * record and reach the END at +0x20 instead of faulting. */
static int check_jp_call_rejected(void)
{
    vs_instance *m=NULL;vs_advance_result r;
    gp=0;
    sprite9(0,0x6000,0x0000,0x40,0x0101);   /* JP=6 jump call, out of profile 9 */
    put(0x05c00020,0x8000,1);               /* END at +0x20 */
    put(0x05d00004,1,1);op(0x001b);
    CHECK(launch(&m) && drain(m,4096,&r));
    CHECK(r.stop_reason==VS_ADVANCE_STOP_GUEST_FAULT);
    CHECK(r.fault_kind==VS_GUEST_FAULT_GRAPHICS_COMMAND);
    CHECK(vs_instance_destroy(&m)==VS_OK);return 1;
}

/* Profiles 10 and 11 keep the inherited JP 0/1/4/5 admission: a JP 2/3/6/7
 * record is refused at decode with GRAPHICS_COMMAND at the record address and
 * no source read. The admission gate is shared, so these cases are the cheapest
 * guard against an over-wide predicate silently changing profiles that must not
 * move. Each JP value runs on a fresh instance. */
static int jp_call_return_rejected_for(int (*launch_profile)(vs_instance **))
{
    static const uint16_t jp_words[4] = {0x2000, 0x3000, 0x6000, 0x7000};

    for (unsigned i = 0; i < 4; ++i) {
        vs_instance *m = NULL;
        vs_advance_result r;
        vs_graphics_work_info w;

        gp = 0;
        sprite9(0, jp_words[i], 0x0000, 0x40, 0x0101);
        put(0x05d00004, 1, 1); /* PTMR=1 */
        op(0x001b);
        CHECK(launch_profile(&m) && drain(m, 4096, &r));
        CHECK(r.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT);
        CHECK(r.fault_kind == VS_GUEST_FAULT_GRAPHICS_COMMAND);
        CHECK(r.fault_address == 0x05c00000 && r.fault_address_valid == 1 &&
              r.fault_pc_valid == 0);
        CHECK(vs_instance_graphics_work_get(m, &w) == VS_OK &&
              w.command_records == 1 && w.source_reads == 0);
        CHECK(vs_instance_destroy(&m) == VS_OK);
    }
    return 1;
}

static int check_profile10_jp_rejected(void)
{
    return jp_call_return_rejected_for(launch_profile10);
}

static int check_profile11_jp_rejected(void)
{
    return jp_call_return_rejected_for(launch_profile11);
}

/* Profile 8 keeps the flat single-list admission: a JP bit and a nonzero CMDLINK
 * both fault GRAPHICS_COMMAND. */
static int check_profile8_preservation(void)
{
    vs_instance *m=NULL;vs_advance_result r;
    gp=0;
    sprite9(0,0x1000,0x0000,0x40,0x0101);   /* JP bit */
    put(0x05d00004,1,1);op(0x001b);
    CHECK(launch_profile8(&m) && drain(m,4096,&r));
    CHECK(r.stop_reason==VS_ADVANCE_STOP_GUEST_FAULT);
    CHECK(r.fault_kind==VS_GUEST_FAULT_GRAPHICS_COMMAND);
    CHECK(vs_instance_destroy(&m)==VS_OK);

    gp=0;
    sprite9(0,0x0000,0x0040,0x40,0x0101);   /* nonzero CMDLINK word at +2 */
    put(0x05d00004,1,1);op(0x001b);
    CHECK(launch_profile8(&m) && drain(m,4096,&r));
    CHECK(r.stop_reason==VS_ADVANCE_STOP_GUEST_FAULT);
    CHECK(r.fault_kind==VS_GUEST_FAULT_GRAPHICS_COMMAND);
    CHECK(vs_instance_destroy(&m)==VS_OK);
    return 1;
}

/* Profile-8 indexed record: CMDPMOD mode 0, 4bpp source, 8x1 pixels, zero
 * coordinates, and zero CMDCTRL/CMDLINK so the flat list is admitted. */
static void sprite8(unsigned record,uint16_t source,uint16_t size)
{
    const uint32_t a=0x05c00000U+record*32;
    put(a+4,0x0000,1);put(a+8,source,1);put(a+10,size,1);put(a+12,0,1);put(a+14,0,1);
}

/* A profile-9 self-loop list (jump assign back to record 0) reaches the 4,096
 * fetched-word cap and raises the distinct LIST_EXHAUSTED fault with the record
 * counter as reported work info, not a bound. */
static int check_list_exhausted(void)
{
    vs_instance *m=NULL;vs_advance_result r;vs_graphics_work_info w;vs_fault_history h;
    gp=0;
    sprite9(0,0x1000,0x0000,0x40,0x0101);   /* jump assign -> 0x05c00000 self-loop */
    put(0x05d00004,1,1);op(0x001b);
    CHECK(launch(&m) && drain(m,4096,&r));
    CHECK(r.stop_reason==VS_ADVANCE_STOP_GUEST_FAULT);
    CHECK(r.fault_kind==VS_GUEST_FAULT_GRAPHICS_LIST_EXHAUSTED);
    CHECK(r.fault_pc_valid==0 && r.fault_address_valid==1);
    CHECK(vs_instance_graphics_work_get(m,&w)==VS_OK && w.command_records==256 &&
          w.command_words==4096);
    CHECK(vs_instance_fault_history_get(m,&h)==VS_OK && h.count==1 &&
          h.events[0].stage==VS_FAULT_STAGE_GRAPHICS);
    CHECK(vs_instance_destroy(&m)==VS_OK);return 1;
}

/* Profile 8 keeps the flat single-list cap: 256 records without END still raises
 * GRAPHICS_LIMIT at 0x05c02000, never the profile-9 LIST_EXHAUSTED kind. */
static int check_profile8_cap_preservation(void)
{
    vs_instance *m=NULL;vs_advance_result r;vs_graphics_work_info w;
    gp=0;
    for(unsigned record=0;record<256;++record) sprite8(record,0x40,0x0101);
    put(0x05d00004,1,1);op(0x001b);
    CHECK(launch_profile8(&m) && drain(m,4096,&r));
    CHECK(r.stop_reason==VS_ADVANCE_STOP_GUEST_FAULT);
    CHECK(r.fault_kind==VS_GUEST_FAULT_GRAPHICS_LIMIT);
    CHECK(r.fault_address==0x05c02000 && r.fault_pc_valid==0);
    CHECK(vs_instance_graphics_work_get(m,&w)==VS_OK && w.command_records==256 &&
          w.command_words==4096);
    CHECK(vs_instance_destroy(&m)==VS_OK);return 1;
}

/* A profile-9 non-FETCH category cap keeps the generic graphics limit: three
 * 256x255 indexed sprites drive the source-read count to 131,072, and the next
 * READ raises GRAPHICS_LIMIT rather than LIST_EXHAUSTED. */
static int check_non_fetch_cap(void)
{
    vs_instance *m=NULL;vs_advance_result r;vs_graphics_work_info w;vs_fault_history h;
    gp=0;
    sprite9(0,0x0000,0x0000,0x40,0x20FF);   /* 256x255 = 65,280 pixels each */
    sprite9(1,0x0000,0x0000,0x40,0x20FF);
    sprite9(2,0x0000,0x0000,0x40,0x20FF);
    put(0x05d00004,1,1);op(0x001b);
    CHECK(launch(&m) && drain(m,4096,&r));
    CHECK(r.stop_reason==VS_ADVANCE_STOP_GUEST_FAULT);
    CHECK(r.fault_kind==VS_GUEST_FAULT_GRAPHICS_LIMIT);
    CHECK(r.fault_address==0x05c00300 && r.fault_pc_valid==0 && r.fault_address_valid==1);
    CHECK(vs_instance_graphics_work_get(m,&w)==VS_OK && w.source_reads==131072);
    CHECK(vs_instance_fault_history_get(m,&h)==VS_OK && h.count==1 &&
          h.events[0].stage==VS_FAULT_STAGE_GRAPHICS);
    CHECK(vs_instance_destroy(&m)==VS_OK);return 1;
}

/* Phase 53 tracer: profile 10 routes a data alignment fault to VBR+0x24, the
 * handler observes the faulting instruction address and S=1/T=0, RTE resumes the
 * guest, and it reaches the post-recovery SLEEP marker. Profile 9 stays terminal
 * and a refused delivery records exactly one fault and enters no handler. */
static int check_address_error_data_alignment_recovery(void)
{
    vs_instance *m = NULL;
    vs_advance_result r;
    vs_fault_history h;
    vs_cpu_state cpu;
    uint8_t word[4];
    uint32_t fault_pc;

    /* Profile 10: recover through the vector-9 handler. */
    gp = 0;
    ae_prologue(AE_HANDLER);
    imm(0, UINT32_C(0x0031)); /* IMASK=3, T=1 */
    op(0x400e);               /* LDC R0,SR */
    imm(15, AE_PRE_FAULT_SP); /* SP */
    imm(1, AE_ODD_ADDR);      /* R1 = odd word address */
    fault_pc = BASE + (uint32_t)gp;
    op(0x6011);               /* MOV.W @R1,R0 -> data alignment fault */
    op(0x001b);               /* post-recovery SLEEP marker */
    ae_finish();

    CHECK(launch_profile10(&m) && drain(m, 4096, &r));
    CHECK(r.stop_reason == VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT);
    CHECK(r.fault_kind == VS_GUEST_FAULT_NONE);
    CHECK(vs_instance_get_cpu_state(m, &cpu) == VS_OK);
    CHECK(cpu.pc == fault_pc + 4U); /* SLEEP executed, pc advanced past it */
    CHECK(vs_instance_read_memory(m, AE_SENTINEL, word, sizeof word) == VS_OK);
    CHECK(ae_u32(word) == UINT32_C(0x53454e54));
    /* The handler observed the faulting instruction address and S=1/T=0. */
    CHECK(vs_instance_read_memory(m, AE_STACK_PC, word, sizeof word) == VS_OK);
    CHECK(ae_u32(word) == fault_pc);
    CHECK(vs_instance_read_memory(m, AE_LIVE_SR, word, sizeof word) == VS_OK);
    CHECK(ae_u32(word) == UINT32_C(0x0032));
    /* The frame is SR at SP-4 and PC at SP-8; SR is saved before the transform. */
    CHECK(vs_instance_read_memory(m, AE_PRE_FAULT_SP - UINT32_C(8), word, sizeof word) == VS_OK);
    CHECK(ae_u32(word) == fault_pc);
    CHECK(vs_instance_read_memory(m, AE_PRE_FAULT_SP - UINT32_C(4), word, sizeof word) == VS_OK);
    CHECK(ae_u32(word) == UINT32_C(0x0031));
    /* A successful entry records no terminal fault. */
    CHECK(vs_instance_fault_history_get(m, &h) == VS_OK && h.count == 0U);
    CHECK(vs_instance_destroy(&m) == VS_OK);

    /* Profile 11 inherits the same vector-9 recovery from profile 10. Clear the
     * handler scratch words so only a real handler entry can produce them. */
    gp = 0;
    (void)memset(guest + 0x300, 0, 0x10);
    ae_prologue(AE_HANDLER);
    imm(0, UINT32_C(0x0031)); /* IMASK=3, T=1 */
    op(0x400e);               /* LDC R0,SR */
    imm(15, AE_PRE_FAULT_SP); /* SP */
    imm(1, AE_ODD_ADDR);      /* R1 = odd word address */
    fault_pc = BASE + (uint32_t)gp;
    op(0x6011);               /* MOV.W @R1,R0 -> data alignment fault */
    op(0x001b);               /* post-recovery SLEEP marker */
    ae_finish();

    CHECK(launch_profile11(&m) && drain(m, 4096, &r));
    CHECK(r.stop_reason == VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT);
    CHECK(r.fault_kind == VS_GUEST_FAULT_NONE);
    CHECK(vs_instance_get_cpu_state(m, &cpu) == VS_OK);
    CHECK(cpu.pc == fault_pc + 4U); /* SLEEP executed, pc advanced past it */
    CHECK(vs_instance_read_memory(m, AE_SENTINEL, word, sizeof word) == VS_OK);
    CHECK(ae_u32(word) == UINT32_C(0x53454e54));
    CHECK(vs_instance_read_memory(m, AE_STACK_PC, word, sizeof word) == VS_OK);
    CHECK(ae_u32(word) == fault_pc);
    CHECK(vs_instance_read_memory(m, AE_LIVE_SR, word, sizeof word) == VS_OK);
    CHECK(ae_u32(word) == UINT32_C(0x0032));
    CHECK(vs_instance_read_memory(m, AE_PRE_FAULT_SP - UINT32_C(8), word, sizeof word) == VS_OK);
    CHECK(ae_u32(word) == fault_pc);
    CHECK(vs_instance_read_memory(m, AE_PRE_FAULT_SP - UINT32_C(4), word, sizeof word) == VS_OK);
    CHECK(ae_u32(word) == UINT32_C(0x0031));
    CHECK(vs_instance_fault_history_get(m, &h) == VS_OK && h.count == 0U);
    CHECK(vs_instance_destroy(&m) == VS_OK);

    /* Profile 9: the same guest stays terminal at the faulting instruction. */
    CHECK(launch(&m) && drain(m, 4096, &r));
    CHECK(r.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT);
    CHECK(r.fault_kind == VS_GUEST_FAULT_DATA_ALIGNMENT);
    CHECK(r.fault_pc == fault_pc && r.fault_pc_valid == 1U);
    CHECK(r.fault_address == AE_ODD_ADDR && r.fault_address_valid == 1U);
    CHECK(vs_instance_destroy(&m) == VS_OK);

    /* Profile 10 refused delivery: an odd SP makes the frame write fail. One
     * typed fault is recorded and the handler never runs. */
    gp = 0;
    (void)memset(guest + 0x300, 0, 0x10);
    ae_prologue(AE_HANDLER);
    imm(0, UINT32_C(0x0031));
    op(0x400e);
    imm(15, AE_PRE_FAULT_SP + UINT32_C(1)); /* odd SP */
    imm(1, AE_ODD_ADDR);
    op(0x6011);
    op(0x001b);
    ae_finish();

    CHECK(launch_profile10(&m) && drain(m, 4096, &r));
    CHECK(r.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT);
    CHECK(r.fault_kind == VS_GUEST_FAULT_DATA_ALIGNMENT);
    CHECK(vs_instance_fault_history_get(m, &h) == VS_OK && h.count == 1U);
    CHECK(vs_instance_read_memory(m, AE_SENTINEL, word, sizeof word) == VS_OK);
    CHECK(ae_u32(word) == 0U); /* the handler did not run */
    CHECK(vs_instance_destroy(&m) == VS_OK);
    return 1;
}

/* Fetch alignment: JSR to an odd fetch address; the handler adds 1 to the
 * stacked PC, RTE resumes at the even address and the guest reaches SLEEP. */
static int check_address_error_fetch_alignment_recovery(void)
{
    vs_instance *m = NULL;
    vs_advance_result r;
    vs_cpu_state cpu;
    uint8_t word[4];
    const uint32_t odd_target = BASE + UINT32_C(0x901);

    gp = 0;
    ae_prologue_at(UINT32_C(0x24), AE_HANDLER);
    imm(15, AE_PRE_FAULT_SP);
    put(BASE + UINT32_C(0x902), 0x001b, 1); /* SLEEP at the even resume address */
    imm(0, odd_target);
    op(0x400b); /* JSR @R0 -> odd fetch target */
    op(0x0009);
    ae_finish_with(ae_handler_add_one_pc);

    CHECK(launch_profile10(&m) && drain(m, 4096, &r));
    CHECK(r.stop_reason == VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT);
    CHECK(r.fault_kind == VS_GUEST_FAULT_NONE);
    CHECK(vs_instance_get_cpu_state(m, &cpu) == VS_OK && cpu.pc == odd_target + 3U);
    CHECK(vs_instance_read_memory(m, AE_STACK_PC, word, sizeof word) == VS_OK);
    CHECK(ae_u32(word) == odd_target);
    CHECK(vs_instance_read_memory(m, AE_SENTINEL, word, sizeof word) == VS_OK);
    CHECK(ae_u32(word) == AE_SENTINEL_WORD);
    CHECK(vs_instance_destroy(&m) == VS_OK);
    return 1;
}

/* Fetch range: JSR outside the admitted window; the handler rewrites the stacked
 * PC to a marker, RTE resumes there and the guest reaches SLEEP. */
static int check_address_error_fetch_range_recovery(void)
{
    vs_instance *m = NULL;
    vs_advance_result r;
    vs_cpu_state cpu;
    uint8_t word[4];
    const uint32_t out_of_range = UINT32_C(0x06200000);

    gp = 0;
    ae_prologue_at(UINT32_C(0x24), AE_HANDLER);
    imm(15, AE_PRE_FAULT_SP);
    put(AE_FETCH_RANGE_MARKER, 0x001b, 1);
    imm(0, out_of_range);
    op(0x400b); /* JSR @R0 -> out-of-range fetch target */
    op(0x0009);
    ae_finish_with(ae_handler_set_marker_pc);

    CHECK(launch_profile10(&m) && drain(m, 4096, &r));
    CHECK(r.stop_reason == VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT);
    CHECK(r.fault_kind == VS_GUEST_FAULT_NONE);
    CHECK(vs_instance_get_cpu_state(m, &cpu) == VS_OK && cpu.pc == AE_FETCH_RANGE_MARKER + 2U);
    CHECK(vs_instance_read_memory(m, AE_STACK_PC, word, sizeof word) == VS_OK);
    CHECK(ae_u32(word) == out_of_range);
    CHECK(vs_instance_read_memory(m, AE_SENTINEL, word, sizeof word) == VS_OK);
    CHECK(ae_u32(word) == AE_SENTINEL_WORD);
    CHECK(vs_instance_destroy(&m) == VS_OK);
    return 1;
}

/* Data range: load from an out-of-range address; the handler fixes the register
 * and RTE resumes the faulting instruction to the SLEEP marker. */
static int check_address_error_data_range_recovery(void)
{
    vs_instance *m = NULL;
    vs_advance_result r;
    uint8_t word[4];
    const uint32_t out_of_range = UINT32_C(0x06200000);
    uint32_t fault_pc;

    gp = 0;
    ae_prologue_at(UINT32_C(0x24), AE_HANDLER);
    imm(15, AE_PRE_FAULT_SP);
    imm(1, out_of_range); /* even, outside the admitted window */
    fault_pc = BASE + (uint32_t)gp;
    op(0x6011); /* MOV.W @R1,R0 -> data range */
    op(0x001b);
    ae_finish();

    CHECK(launch_profile10(&m) && drain(m, 4096, &r));
    CHECK(r.stop_reason == VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT);
    CHECK(r.fault_kind == VS_GUEST_FAULT_NONE);
    CHECK(vs_instance_read_memory(m, AE_STACK_PC, word, sizeof word) == VS_OK);
    CHECK(ae_u32(word) == fault_pc);
    CHECK(vs_instance_read_memory(m, AE_SENTINEL, word, sizeof word) == VS_OK);
    CHECK(ae_u32(word) == AE_SENTINEL_WORD);
    CHECK(vs_instance_destroy(&m) == VS_OK);
    return 1;
}

/* Saved PC, stack order, SR policy and handler SP, all in one non-slot data
 * alignment fault. The pre-fault SR carries T=1 and IMASK=3. */
static int check_address_error_saved_pc_and_stack_order(void)
{
    vs_instance *m = NULL;
    vs_advance_result r;
    vs_cpu_state cpu;
    uint8_t word[4];
    uint32_t fault_pc;

    gp = 0;
    ae_prologue_at(UINT32_C(0x24), AE_HANDLER);
    imm(0, UINT32_C(0x0031)); /* IMASK=3, T=1 */
    op(0x400e);
    imm(15, AE_PRE_FAULT_SP);
    imm(1, AE_ODD_ADDR);
    fault_pc = BASE + (uint32_t)gp;
    op(0x6011);
    op(0x001b);
    ae_finish_with(ae_handler_stack_order);

    CHECK(launch_profile10(&m) && drain(m, 4096, &r));
    CHECK(r.stop_reason == VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT);
    CHECK(r.fault_kind == VS_GUEST_FAULT_NONE);
    CHECK(vs_instance_get_cpu_state(m, &cpu) == VS_OK && cpu.pc == fault_pc + 4U);
    CHECK(vs_instance_read_memory(m, AE_STACK_PC, word, sizeof word) == VS_OK);
    CHECK(ae_u32(word) == fault_pc);
    CHECK(vs_instance_read_memory(m, AE_LIVE_SR, word, sizeof word) == VS_OK);
    CHECK(ae_u32(word) == UINT32_C(0x0032)); /* S=1, T=0, IMASK 3 unchanged */
    CHECK(vs_instance_read_memory(m, AE_OBSERVED_SP, word, sizeof word) == VS_OK);
    CHECK(ae_u32(word) == AE_PRE_FAULT_SP - UINT32_C(8));
    CHECK(vs_instance_read_memory(m, AE_PRE_FAULT_SP - UINT32_C(8), word, sizeof word) == VS_OK);
    CHECK(ae_u32(word) == fault_pc); /* PC at SP-8 */
    CHECK(vs_instance_read_memory(m, AE_PRE_FAULT_SP - UINT32_C(4), word, sizeof word) == VS_OK);
    CHECK(ae_u32(word) == UINT32_C(0x0031)); /* SR at SP-4, saved before the transform */
    CHECK(vs_instance_destroy(&m) == VS_OK);
    return 1;
}

/* Delay-slot precedence: a data and a fetch fault in the slot both save the
 * latched branch target, not the slot address. */
static int check_address_error_delay_slot_target(void)
{
    vs_instance *m = NULL;
    vs_advance_result r;
    vs_cpu_state cpu;
    uint8_t word[4];
    uint32_t p;
    int32_t disp;

    /* Data fault in the delay slot. */
    gp = 0;
    ae_prologue_at(UINT32_C(0x24), AE_HANDLER);
    imm(15, AE_PRE_FAULT_SP);
    put(AE_SLOT_TARGET, 0x001b, 1); /* SLEEP at the branch target */
    imm(1, AE_ODD_ADDR);
    p = BASE + (uint32_t)gp;
    disp = ((int32_t)AE_SLOT_TARGET - (int32_t)(p + UINT32_C(4))) / 2;
    CHECK(disp >= -2048 && disp <= 2047);
    op((uint16_t)(UINT16_C(0xa000) | (uint16_t)(disp & 0x0fff))); /* BRA target */
    op(0x6011); /* delay slot: MOV.W @R1,R0 -> data alignment */
    ae_finish();

    CHECK(launch_profile10(&m) && drain(m, 4096, &r));
    CHECK(r.stop_reason == VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT);
    CHECK(r.fault_kind == VS_GUEST_FAULT_NONE);
    CHECK(vs_instance_get_cpu_state(m, &cpu) == VS_OK && cpu.pc == AE_SLOT_TARGET + 2U);
    CHECK(vs_instance_read_memory(m, AE_STACK_PC, word, sizeof word) == VS_OK);
    CHECK(ae_u32(word) == AE_SLOT_TARGET);
    CHECK(vs_instance_destroy(&m) == VS_OK);

    /* Fetch fault in the delay slot: a BRA at the top of WorkRAM-H whose slot is
     * the first out-of-range address. The saved PC is the latched target. */
    gp = 0;
    ae_prologue_at(UINT32_C(0x24), AE_HANDLER);
    imm(15, AE_PRE_FAULT_SP);
    put(AE_FETCH_SLOT_BRANCH, 0xa800, 1); /* BRA -2048 at 0x060FFFFE */
    put(AE_FETCH_SLOT_TARGET, 0x001b, 1); /* SLEEP at the branch target */
    imm(0, AE_FETCH_SLOT_BRANCH);
    op(0x400b); /* JSR @R0 -> branch at the top of WorkRAM-H */
    op(0x0009);
    ae_finish();

    CHECK(launch_profile10(&m) && drain(m, 4096, &r));
    CHECK(r.stop_reason == VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT);
    CHECK(r.fault_kind == VS_GUEST_FAULT_NONE);
    CHECK(vs_instance_get_cpu_state(m, &cpu) == VS_OK && cpu.pc == AE_FETCH_SLOT_TARGET + 2U);
    CHECK(vs_instance_read_memory(m, AE_STACK_PC, word, sizeof word) == VS_OK);
    CHECK(ae_u32(word) == AE_FETCH_SLOT_TARGET);
    CHECK(vs_instance_destroy(&m) == VS_OK);
    return 1;
}

/* Refused delivery: an odd SP makes the frame write fail. Exactly one terminal
 * fault is recorded and the handler never runs. */
static int check_address_error_failed_delivery_terminal(void)
{
    vs_instance *m = NULL;
    vs_advance_result r;
    vs_fault_history h;
    uint8_t word[4];
    uint32_t fault_pc;

    gp = 0;
    (void)memset(guest + 0x300, 0, 0x10);
    ae_prologue_at(UINT32_C(0x24), AE_HANDLER);
    imm(15, AE_PRE_FAULT_SP + UINT32_C(1)); /* odd SP */
    imm(1, AE_ODD_ADDR);
    fault_pc = BASE + (uint32_t)gp;
    op(0x6011);
    op(0x001b);
    ae_finish();

    CHECK(launch_profile10(&m) && drain(m, 4096, &r));
    CHECK(r.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT);
    CHECK(r.fault_kind == VS_GUEST_FAULT_DATA_ALIGNMENT);
    CHECK(r.fault_pc == fault_pc && r.fault_pc_valid == 1U);
    CHECK(vs_instance_fault_history_get(m, &h) == VS_OK && h.count == 1U);
    CHECK(vs_instance_read_memory(m, AE_SENTINEL, word, sizeof word) == VS_OK);
    CHECK(ae_u32(word) == 0U); /* the handler did not run */
    CHECK(vs_instance_destroy(&m) == VS_OK);
    return 1;
}

/* A device-kind data fault (long store to the VDP1 register window) stays
 * terminal on profiles 10 and 11; the divert helper does not route it. */
static int check_address_error_device_kind_terminal(void)
{
    vs_instance *m = NULL;
    vs_advance_result r;
    vs_fault_history h;
    uint8_t word[4];
    uint32_t fault_pc;

    gp = 0;
    (void)memset(guest + 0x300, 0, 0x10);
    ae_prologue_at(UINT32_C(0x24), AE_HANDLER);
    imm(15, AE_PRE_FAULT_SP);
    imm(1, UINT32_C(0x05d00000));
    imm(0, UINT32_C(0x12345678));
    fault_pc = BASE + (uint32_t)gp;
    op(0x2102); /* MOV.L R0,@R1 -> VDP1 register-window long store */
    op(0x001b);
    ae_finish();

    CHECK(launch_profile10(&m) && drain(m, 4096, &r));
    CHECK(r.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT);
    CHECK(r.fault_kind == VS_GUEST_FAULT_GRAPHICS_CONFIGURATION);
    CHECK(r.fault_pc == fault_pc && r.fault_pc_valid == 1U);
    CHECK(r.fault_address == UINT32_C(0x05d00000) && r.fault_address_valid == 1U);
    CHECK(vs_instance_fault_history_get(m, &h) == VS_OK && h.count == 1U);
    CHECK(vs_instance_read_memory(m, AE_SENTINEL, word, sizeof word) == VS_OK);
    CHECK(ae_u32(word) == 0U); /* the divert helper did not route it */
    CHECK(vs_instance_destroy(&m) == VS_OK);
    return 1;
}

/* Device admission refusals that set no typed kind in the write path (a VDP2
 * reserved value bit and an SMPC protocol error) stay terminal on profiles 10 and 11:
 * they record exactly one typed DATA_RANGE fault and never enter the vector-9
 * handler. Without the typed refusal the profile-10 divert would treat them as
 * recoverable address errors and the fixing handler would retry the store. */
static int check_address_error_device_refusal_terminal(void)
{
    vs_instance *m = NULL;
    vs_advance_result r;
    vs_fault_history h;
    uint8_t word[4];
    uint32_t fault_pc;

    /* VDP2 PRISA reserved bit 11 (0x0808) is a device admission refusal. */
    gp = 0;
    (void)memset(guest + 0x300, 0, 0x10);
    ae_prologue_at(UINT32_C(0x24), AE_HANDLER);
    imm(15, AE_PRE_FAULT_SP);
    imm(1, REG + 0x0f0U);
    imm(0, UINT32_C(0x0808));
    fault_pc = BASE + (uint32_t)gp;
    op(0x2101); /* MOV.W R0,@R1 -> VDP2 register reserved value */
    op(0x001b);
    ae_finish();

    CHECK(launch_profile10(&m) && drain(m, 4096, &r));
    CHECK(r.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT);
    CHECK(r.fault_kind == VS_GUEST_FAULT_DATA_RANGE);
    CHECK(r.fault_pc == fault_pc && r.fault_pc_valid == 1U);
    CHECK(r.fault_address == (REG + 0x0f0U) && r.fault_address_valid == 1U);
    CHECK(vs_instance_fault_history_get(m, &h) == VS_OK && h.count == 1U);
    CHECK(vs_instance_read_memory(m, AE_SENTINEL, word, sizeof word) == VS_OK);
    CHECK(ae_u32(word) == 0U); /* the address-error handler did not run */
    CHECK(vs_instance_destroy(&m) == VS_OK);

    /* An SMPC COMREG byte other than 0x10 is a protocol refusal. */
    gp = 0;
    (void)memset(guest + 0x300, 0, 0x10);
    ae_prologue_at(UINT32_C(0x24), AE_HANDLER);
    imm(15, AE_PRE_FAULT_SP);
    imm(1, UINT32_C(0x2010001f));
    imm(0, UINT32_C(0x11));
    fault_pc = BASE + (uint32_t)gp;
    op(0x2100); /* MOV.B R0,@R1 -> SMPC protocol refusal */
    op(0x001b);
    ae_finish();

    CHECK(launch_profile10(&m) && drain(m, 4096, &r));
    CHECK(r.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT);
    CHECK(r.fault_kind == VS_GUEST_FAULT_DATA_RANGE);
    CHECK(r.fault_pc == fault_pc && r.fault_pc_valid == 1U);
    CHECK(r.fault_address == UINT32_C(0x2010001f) && r.fault_address_valid == 1U);
    CHECK(vs_instance_fault_history_get(m, &h) == VS_OK && h.count == 1U);
    CHECK(vs_instance_read_memory(m, AE_SENTINEL, word, sizeof word) == VS_OK);
    CHECK(ae_u32(word) == 0U); /* the address-error handler did not run */
    CHECK(vs_instance_destroy(&m) == VS_OK);
    return 1;
}

/* The address-error S=1/T=0 transform must not leak into the shared illegal
 * entry path: a profile-9 illegal instruction enters VBR+0x10 with SR unchanged. */
static int shared_entry_sr_unchanged(void)
{
    vs_instance *m = NULL;
    vs_advance_result r;
    vs_fault_history h;
    uint8_t word[4];

    gp = 0;
    ae_prologue_at(UINT32_C(0x10), AE_HANDLER); /* general-illegal vector */
    imm(0, UINT32_C(0x0031)); /* IMASK=3, T=1 */
    op(0x400e);
    imm(15, AE_PRE_FAULT_SP);
    op(0xffff); /* invalid opcode -> general illegal on profile 9 */
    op(0x001b);
    ae_finish_with(ae_handler_record_sr_sleep);

    CHECK(launch(&m) && drain(m, 4096, &r)); /* profile 9 */
    CHECK(r.stop_reason == VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT);
    CHECK(r.fault_kind == VS_GUEST_FAULT_NONE);
    CHECK(vs_instance_read_memory(m, AE_LIVE_SR, word, sizeof word) == VS_OK);
    CHECK(ae_u32(word) == UINT32_C(0x0031)); /* unchanged: S=0, T=1 */
    CHECK(vs_instance_read_memory(m, AE_SENTINEL, word, sizeof word) == VS_OK);
    CHECK(ae_u32(word) == AE_SENTINEL_WORD);
    CHECK(vs_instance_fault_history_get(m, &h) == VS_OK && h.count == 0U);
    CHECK(vs_instance_destroy(&m) == VS_OK);
    return 1;
}

/* The four terminal fault kinds under profiles 3, 6 and 9. JSR is enabled on
 * both the direct and profile-6 rules, so one guest shape covers all three. */
static uint32_t ae_build_fetch_alignment_terminal(void)
{
    const uint32_t odd_target = BASE + UINT32_C(0x901);
    gp = 0;
    imm(15, AE_PRE_FAULT_SP);
    imm(0, odd_target);
    op(0x400b); /* JSR @R0 */
    op(0x0009);
    return odd_target;
}
static uint32_t ae_build_fetch_range_terminal(void)
{
    const uint32_t out_of_range = UINT32_C(0x06200000);
    gp = 0;
    imm(15, AE_PRE_FAULT_SP);
    imm(0, out_of_range);
    op(0x400b); /* JSR @R0 */
    op(0x0009);
    return out_of_range;
}
static uint32_t ae_build_data_alignment_terminal(void)
{
    uint32_t fault_pc;
    gp = 0;
    imm(15, AE_PRE_FAULT_SP);
    imm(1, AE_ODD_ADDR);
    fault_pc = BASE + (uint32_t)gp;
    op(0x6011);
    op(0x001b);
    return fault_pc;
}
static uint32_t ae_build_data_range_terminal(void)
{
    uint32_t fault_pc;
    gp = 0;
    imm(15, AE_PRE_FAULT_SP);
    imm(1, UINT32_C(0x06200000));
    fault_pc = BASE + (uint32_t)gp;
    op(0x6011);
    op(0x001b);
    return fault_pc;
}

static int run_expect_terminal(vs_profile_id id, vs_guest_fault_kind kind,
                               uint32_t pc, uint32_t address, uint32_t address_valid)
{
    vs_instance *m = NULL;
    vs_advance_result r;
    int ok;
    CHECK(launch_id(id, &m));
    ok = drain(m, 4096, &r);
    if (ok) {
        ok = r.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT &&
             r.fault_kind == kind && r.fault_pc == pc && r.fault_pc_valid == 1U &&
             r.fault_address == address && r.fault_address_valid == address_valid;
    }
    CHECK(vs_instance_destroy(&m) == VS_OK);
    return ok;
}

static int check_address_error_preservation_profiles_1_9(void)
{
    static const vs_profile_id ids[] = {
        VS_PROFILE_DIRECT_LOAD,                     /* profile 3 */
        VS_PROFILE_DIRECT_LOAD_SH2,                 /* profile 6 */
        VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY /* profile 9 */
    };
    for (size_t i = 0U; i < sizeof ids / sizeof ids[0]; ++i) {
        uint32_t pc;
        pc = ae_build_fetch_alignment_terminal();
        CHECK(run_expect_terminal(ids[i], VS_GUEST_FAULT_FETCH_ALIGNMENT, pc, 0U, 0U));
        pc = ae_build_fetch_range_terminal();
        CHECK(run_expect_terminal(ids[i], VS_GUEST_FAULT_FETCH_RANGE, pc, pc, 1U));
        pc = ae_build_data_alignment_terminal();
        CHECK(run_expect_terminal(ids[i], VS_GUEST_FAULT_DATA_ALIGNMENT, pc, AE_ODD_ADDR, 1U));
        pc = ae_build_data_range_terminal();
        CHECK(run_expect_terminal(ids[i], VS_GUEST_FAULT_DATA_RANGE, pc,
                                  UINT32_C(0x06200000), 1U));
    }
    return 1;
}

/* --- Profile-12 (VDP1 breadth) admission sweep ------------------------------
 * The profile-12 tuple is the profile-8 sprite tuple with SPCTL 0x0000 and
 * PRISA 0x0002; BGON=0 keeps sprites only. A breadth_sprite record is the
 * profile-9 record with the mode-4 CMDPMOD/CMDCOLR: jump next, CMDLINK
 * ignored, source/size and zero CMDXA/CMDYA. */
static void write_breadth_tuple(uint16_t spctl, uint16_t ccctl)
{
    put(REG + 0x000U, 0x8000, 1); /* TVMD: display on */
    put(REG + 0x00eU, 0x0000, 1); /* RAMCTL: mode 0 */
    put(REG + 0x020U, 0x0000, 1); /* BGON: sprites only */
    put(REG + 0x028U, 0x0000, 1); /* CHCTLA */
    put(REG + 0x0e0U, spctl, 1);  /* SPCTL: admitted type 0/1 */
    put(REG + 0x0f0U, 0x0002, 1); /* PRISA */
    put(REG + 0x0f8U, 0x0001, 1); /* PRINA */
    put(REG + 0x0ecU, ccctl, 1);  /* CCCTL */
}

static void breadth_sprite(unsigned record, uint16_t cmdmod, uint16_t cmdcolr,
                           uint16_t source, uint16_t size)
{
    const uint32_t a = VDP1 + record * 32U;
    put(a + 0x00U, 0x0000, 1);  /* CMDCTRL: jump next */
    put(a + 0x02U, 0x0000, 1);  /* CMDLINK: ignored */
    put(a + 0x04U, cmdmod, 1);  /* CMDPMOD */
    put(a + 0x06U, cmdcolr, 1); /* CMDCOLR */
    put(a + 0x08U, source, 1);  /* CMDSRCA */
    put(a + 0x0aU, size, 1);    /* CMDSIZE */
    put(a + 0x0cU, 0x0000, 1);  /* CMDXA */
    put(a + 0x0eU, 0x0000, 1);  /* CMDYA */
}

/* One 16-bit source word per dot at VDP1+0x800 (the profile-12 stride). */
static void write_breadth_source_words(uint16_t word, unsigned count)
{
    for (unsigned i = 0; i < count; ++i)
        put(VDP1 + 0x800U + i * 2U, word, 1);
}

/* A control-flow-only record: CMDCTRL (JP field) and CMDLINK, zero payload. */
static void breadth_call_record(unsigned record, uint16_t cmdctrl, uint16_t cmdlink)
{
    const uint32_t a = VDP1 + record * 32U;
    put(a + 0x00U, cmdctrl, 1); /* CMDCTRL */
    put(a + 0x02U, cmdlink, 1); /* CMDLINK */
}

/* A profile-12 mode-4 draw record: jump next, zero CMDLINK, the given mode,
 * colour bank, source and size words, and CMDXA/CMDYA. */
static void breadth_draw_record(unsigned record, uint16_t cmdmod, uint16_t cmdcolr,
                                uint16_t source, uint16_t size, uint16_t x, uint16_t y)
{
    const uint32_t a = VDP1 + record * 32U;
    put(a + 0x00U, 0x0000, 1);  /* CMDCTRL: jump next */
    put(a + 0x02U, 0x0000, 1);  /* CMDLINK: ignored */
    put(a + 0x04U, cmdmod, 1);  /* CMDPMOD */
    put(a + 0x06U, cmdcolr, 1); /* CMDCOLR */
    put(a + 0x08U, source, 1);  /* CMDSRCA */
    put(a + 0x0aU, size, 1);    /* CMDSIZE */
    put(a + 0x0cU, x, 1);       /* CMDXA */
    put(a + 0x0eU, y, 1);       /* CMDYA */
}

/* End-to-end call/return: a JP 2 call at record 0 jumps to the subroutine at
 * 0x05c00100 and pushes 0x05c00020; the subroutine sprite draws and its JP 3
 * return resumes at the pushed address, where a second sprite draws before END.
 * Both sprites publish distinct CRAM colours, so a call that fell through, drew,
 * or returned to the target would fail here. */
static int check_call_return_tracer(void)
{
    vs_instance *m = NULL;
    static uint8_t pixels[FRAME_CAPACITY];
    vs_video_frame_info info;
    vs_graphics_work_info w;
    int ok = 0;

    gp = 0;
    write_breadth_tuple(0x0000, 0x0000);
    breadth_call_record(0, 0x2000, 0x0020);                  /* JP 2 call -> 0x05c00100 */
    breadth_draw_record(8, 0x0020, 0x1200, 0x0100, 0x0101, 0, 0); /* subroutine sprite */
    breadth_call_record(9, 0x3000, 0x0040);                  /* JP 3 return; CMDLINK ignored */
    breadth_draw_record(1, 0x0020, 0x1300, 0x0100, 0x0101, 8, 0); /* resume sprite */
    put(VDP1 + 0x40U, 0x8000, 1);                            /* END at record 2 */
    write_breadth_source_words(0x00CD, 8);
    put(CRAM + 0x59aU, 0x7C1F, 1);                           /* CRAM[0x2CD] */
    put(CRAM + 0x79aU, 0x03E0, 1);                           /* CRAM[0x3CD] */
    put(UINT32_C(0x05d00006), 0x0000, 1);                    /* EWDR */
    put(UINT32_C(0x05d00008), 0x0000, 1);                    /* erase left/top */
    put(UINT32_C(0x05d0000a), 0x0200, 1);                    /* erase right: 8x1 */
    put(UINT32_C(0x05d00004), 0x0001, 1);                    /* PTMR=1 */
    bounded_wait(200);
    put(UINT32_C(0x05d00002), 0x0002, 1);                    /* ERASE */
    bounded_wait(40);
    put(UINT32_C(0x05d00002), 0x0003, 1);                    /* FBCR=3: composition */
    op(0x001b);                                              /* SLEEP */
    CHECK(launch_id(VS_PROFILE_DIRECT_LOAD_SH2_VDP1_BREADTH, &m));
    if (run_to_frame(m, pixels, &info)) {
        ok = info.frame_id == 1U &&
             frame_word(pixels, 0U, 0U, 0x7C1F) &&
             frame_word(pixels, 8U, 0U, 0x03E0);
    }
    CHECK(vs_instance_graphics_work_get(m, &w) == VS_OK);
    CHECK(w.command_records == 5 && w.command_words == 80 && w.edsr == 2 &&
          w.source_reads == 16 && w.drawing_writes == 16);
    CHECK(vs_instance_destroy(&m) == VS_OK);
    return ok;
}

/* A nested call reports CALL_NESTED at the inner call site: the slot is tested
 * before it is written, so the outer resume is neither overwritten nor drawn. */
static int check_call_nested(void)
{
    vs_instance *m = NULL;
    vs_advance_result r;
    vs_graphics_work_info w;
    vs_fault_history h;

    gp = 0;
    write_breadth_tuple(0x0000, 0x0000);
    breadth_call_record(0, 0x2000, 0x0020);   /* JP 2 call -> 0x05c00100 */
    breadth_call_record(8, 0x2000, 0x0040);   /* nested JP 2 call at 0x05c00100 */
    put(UINT32_C(0x05d00004), 0x0001, 1);     /* PTMR=1 */
    op(0x001b);
    CHECK(launch_id(VS_PROFILE_DIRECT_LOAD_SH2_VDP1_BREADTH, &m));
    CHECK(drain(m, 4096, &r));
    CHECK(r.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT);
    CHECK(r.fault_kind == VS_GUEST_FAULT_GRAPHICS_CALL_NESTED);
    CHECK(r.fault_address == 0x05c00100 && r.fault_address_valid == 1 &&
          r.fault_pc_valid == 0);
    CHECK(vs_instance_graphics_work_get(m, &w) == VS_OK && w.command_records == 2 &&
          w.command_words == 32 && w.source_reads == 0 && w.drawing_writes == 0);
    CHECK(vs_instance_fault_history_get(m, &h) == VS_OK && h.count == 1 &&
          h.events[0].stage == VS_FAULT_STAGE_GRAPHICS);
    CHECK(vs_instance_destroy(&m) == VS_OK);
    return 1;
}

/* A return with an empty slot reports RETURN_EMPTY at the return record. */
static int check_return_empty(void)
{
    vs_instance *m = NULL;
    vs_advance_result r;
    vs_graphics_work_info w;
    vs_fault_history h;

    gp = 0;
    write_breadth_tuple(0x0000, 0x0000);
    breadth_call_record(0, 0x3000, 0x0000);   /* JP 3 return, CMDLINK ignored */
    put(UINT32_C(0x05d00004), 0x0001, 1);     /* PTMR=1 */
    op(0x001b);
    CHECK(launch_id(VS_PROFILE_DIRECT_LOAD_SH2_VDP1_BREADTH, &m));
    CHECK(drain(m, 4096, &r));
    CHECK(r.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT);
    CHECK(r.fault_kind == VS_GUEST_FAULT_GRAPHICS_RETURN_EMPTY);
    CHECK(r.fault_address == 0x05c00000 && r.fault_address_valid == 1 &&
          r.fault_pc_valid == 0);
    CHECK(vs_instance_graphics_work_get(m, &w) == VS_OK && w.command_records == 1 &&
          w.command_words == 16 && w.source_reads == 0 && w.drawing_writes == 0);
    CHECK(vs_instance_fault_history_get(m, &h) == VS_OK && h.count == 1 &&
          h.events[0].stage == VS_FAULT_STAGE_GRAPHICS);
    CHECK(vs_instance_destroy(&m) == VS_OK);
    return 1;
}

/* A reloaded instance cannot pop a call left by the previous image: the first
 * guest fills the slot, the second starts with a bare return and faults
 * RETURN_EMPTY. */
static int check_return_empty_after_reload(void)
{
    vs_instance *m = NULL;
    vs_advance_result r;
    vs_graphics_work_info w;

    gp = 0;
    write_breadth_tuple(0x0000, 0x0000);
    breadth_call_record(0, 0x2000, 0x0020);   /* JP 2 call -> 0x05c00100 */
    put(VDP1 + 0x100U, 0x8000, 1);            /* END at the call target */
    put(UINT32_C(0x05d00004), 0x0001, 1);     /* PTMR=1 */
    op(0x001b);
    CHECK(launch_id(VS_PROFILE_DIRECT_LOAD_SH2_VDP1_BREADTH, &m));
    CHECK(drain(m, 4096, &r));
    CHECK(r.stop_reason == VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT);
    CHECK(r.fault_kind == VS_GUEST_FAULT_NONE);
    CHECK(vs_instance_graphics_work_get(m, &w) == VS_OK && w.edsr == 2);

    gp = 0;
    write_breadth_tuple(0x0000, 0x0000);
    breadth_call_record(0, 0x3000, 0x0000);   /* JP 3 return in the reloaded guest */
    put(UINT32_C(0x05d00004), 0x0001, 1);     /* PTMR=1 */
    op(0x001b);
    CHECK(vs_instance_load_direct(m, guest, gp, BASE, BASE) == VS_OK);
    CHECK(drain(m, 4096, &r));
    CHECK(r.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT);
    CHECK(r.fault_kind == VS_GUEST_FAULT_GRAPHICS_RETURN_EMPTY);
    CHECK(r.fault_address == 0x05c00000 && r.fault_address_valid == 1 &&
          r.fault_pc_valid == 0);
    CHECK(vs_instance_graphics_work_get(m, &w) == VS_OK && w.command_records == 1 &&
          w.command_words == 16);
    CHECK(vs_instance_destroy(&m) == VS_OK);
    return 1;
}

/* A second list run cannot pop a call from the first run. Run 1 fills the slot
 * with a call that reaches END, then drives the full ERASE and FBCR=3 sequence;
 * run 2 overwrites record 0 with a bare return and starts a new list, and the
 * counters restart, so the case observes a fresh run. */
static int check_return_empty_after_list_start(void)
{
    vs_instance *m = NULL;
    vs_advance_result r;
    vs_graphics_work_info w;

    gp = 0;
    write_breadth_tuple(0x0000, 0x0000);
    breadth_call_record(0, 0x2000, 0x0020);   /* run 1: call -> END at 0x05c00100 */
    put(VDP1 + 0x100U, 0x8000, 1);
    put(UINT32_C(0x05d00006), 0x0000, 1);     /* EWDR */
    put(UINT32_C(0x05d00008), 0x0000, 1);     /* erase left/top */
    put(UINT32_C(0x05d0000a), 0x0200, 1);     /* erase right: 8x1 */
    put(UINT32_C(0x05d00004), 0x0001, 1);     /* PTMR=1 */
    bounded_wait(40);
    put(UINT32_C(0x05d00002), 0x0002, 1);     /* ERASE */
    bounded_wait(40);
    put(UINT32_C(0x05d00002), 0x0003, 1);     /* FBCR=3: composition */
    bounded_wait(100000);                     /* let the composition finish */
    put(VDP1 + 0x000U, 0x3000, 1);            /* run 2: overwrite the call with a return */
    put(VDP1 + 0x002U, 0x0000, 1);
    put(UINT32_C(0x05d00004), 0x0001, 1);     /* PTMR=1: new list */
    op(0x001b);
    CHECK(launch_id(VS_PROFILE_DIRECT_LOAD_SH2_VDP1_BREADTH, &m));
    CHECK(drain(m, 4096, &r));
    CHECK(r.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT);
    CHECK(r.fault_kind == VS_GUEST_FAULT_GRAPHICS_RETURN_EMPTY);
    CHECK(r.fault_address == 0x05c00000 && r.fault_address_valid == 1 &&
          r.fault_pc_valid == 0);
    CHECK(vs_instance_graphics_work_get(m, &w) == VS_OK && w.command_records == 1 &&
          w.command_words == 16);
    CHECK(vs_instance_destroy(&m) == VS_OK);
    return 1;
}

/* A call with a misaligned CMDLINK faults LINK_TARGET at the target at decode. */
static int check_call_target_rejected(void)
{
    vs_instance *m = NULL;
    vs_advance_result r;
    vs_graphics_work_info w;

    gp = 0;
    write_breadth_tuple(0x0000, 0x0000);
    breadth_call_record(0, 0x2000, 0x0001);   /* target 0x05c00008, misaligned */
    put(UINT32_C(0x05d00004), 0x0001, 1);     /* PTMR=1 */
    op(0x001b);
    CHECK(launch_id(VS_PROFILE_DIRECT_LOAD_SH2_VDP1_BREADTH, &m));
    CHECK(drain(m, 4096, &r));
    CHECK(r.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT);
    CHECK(r.fault_kind == VS_GUEST_FAULT_GRAPHICS_LINK_TARGET);
    CHECK(r.fault_address == 0x05c00008 && r.fault_address_valid == 1 &&
          r.fault_pc_valid == 0);
    CHECK(vs_instance_graphics_work_get(m, &w) == VS_OK && w.command_records == 1 &&
          w.command_words == 16 && w.source_reads == 0 && w.drawing_writes == 0);
    CHECK(vs_instance_destroy(&m) == VS_OK);
    return 1;
}

/* A call at the last valid record (0x7FFE0) would push a resume of 0x80000;
 * the decode-time resume guard faults LINK_TARGET there, so the out-of-range
 * resume is never fetched. A JP 5 skip-assign at record 0 reaches the call
 * without drawing, so the case charges no reads or writes. */
static int check_call_window(void)
{
    vs_instance *m = NULL;
    vs_advance_result r;
    vs_graphics_work_info w;

    gp = 0;
    write_breadth_tuple(0x0000, 0x0000);
    breadth_call_record(0, 0x5000, 0xFFFC);   /* JP 5 skip-assign -> 0x05c7FFE0 */
    put(0x05c7FFE0, 0x2000, 1);               /* JP 2 call at the last record */
    put(0x05c7FFE2, 0x0000, 1);               /* CMDLINK: a valid target */
    put(UINT32_C(0x05d00004), 0x0001, 1);     /* PTMR=1 */
    op(0x001b);
    CHECK(launch_id(VS_PROFILE_DIRECT_LOAD_SH2_VDP1_BREADTH, &m));
    CHECK(drain(m, 4096, &r));
    CHECK(r.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT);
    CHECK(r.fault_kind == VS_GUEST_FAULT_GRAPHICS_LINK_TARGET);
    CHECK(r.fault_address == 0x05c80000 && r.fault_address_valid == 1 &&
          r.fault_pc_valid == 0);
    CHECK(vs_instance_graphics_work_get(m, &w) == VS_OK && w.command_records == 2 &&
          w.command_words == 32 && w.source_reads == 0 && w.drawing_writes == 0);
    CHECK(vs_instance_destroy(&m) == VS_OK);
    return 1;
}

/* A return ignores CMDLINK: a misaligned CMDLINK on JP 3 resumes at the pushed
 * address and reaches END rather than faulting. */
static int check_return_ignores_link(void)
{
    vs_instance *m = NULL;
    vs_advance_result r;
    vs_graphics_work_info w;

    gp = 0;
    write_breadth_tuple(0x0000, 0x0000);
    breadth_call_record(0, 0x2000, 0x0020);   /* JP 2 call -> 0x05c00100 */
    breadth_call_record(8, 0x3000, 0x0001);   /* JP 3 return; misaligned CMDLINK ignored */
    put(VDP1 + 0x20U, 0x8000, 1);             /* END at the pushed resume */
    put(UINT32_C(0x05d00004), 0x0001, 1);     /* PTMR=1 */
    op(0x001b);
    CHECK(launch_id(VS_PROFILE_DIRECT_LOAD_SH2_VDP1_BREADTH, &m));
    CHECK(drain(m, 4096, &r));
    CHECK(r.stop_reason == VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT);
    CHECK(r.fault_kind == VS_GUEST_FAULT_NONE);
    CHECK(vs_instance_graphics_work_get(m, &w) == VS_OK && w.command_records == 3 &&
          w.command_words == 48 && w.edsr == 2 && w.source_reads == 0 &&
          w.drawing_writes == 0);
    CHECK(vs_instance_destroy(&m) == VS_OK);
    return 1;
}

/* JP 6 skip call pushes the same call-site + 0x20H resume as JP 2 and jumps to
 * the validated target. */
static int check_skip_call(void)
{
    vs_instance *m = NULL;
    vs_advance_result r;
    vs_graphics_work_info w;

    gp = 0;
    write_breadth_tuple(0x0000, 0x0000);
    breadth_call_record(0, 0x6000, 0x0020);   /* JP 6 skip call -> 0x05c00100 */
    breadth_call_record(8, 0x3000, 0x0000);   /* JP 3 return */
    put(VDP1 + 0x20U, 0x8000, 1);             /* END at the pushed resume */
    put(UINT32_C(0x05d00004), 0x0001, 1);     /* PTMR=1 */
    op(0x001b);
    CHECK(launch_id(VS_PROFILE_DIRECT_LOAD_SH2_VDP1_BREADTH, &m));
    CHECK(drain(m, 4096, &r));
    CHECK(r.stop_reason == VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT);
    CHECK(r.fault_kind == VS_GUEST_FAULT_NONE);
    CHECK(vs_instance_graphics_work_get(m, &w) == VS_OK && w.command_records == 3 &&
          w.command_words == 48 && w.edsr == 2 && w.source_reads == 0 &&
          w.drawing_writes == 0);
    CHECK(vs_instance_destroy(&m) == VS_OK);
    return 1;
}

/* JP 7 skip return pops the slot and ignores CMDLINK exactly like JP 3. */
static int check_skip_return(void)
{
    vs_instance *m = NULL;
    vs_advance_result r;
    vs_graphics_work_info w;

    gp = 0;
    write_breadth_tuple(0x0000, 0x0000);
    breadth_call_record(0, 0x2000, 0x0020);   /* JP 2 call -> 0x05c00100 */
    breadth_call_record(8, 0x7000, 0x0001);   /* JP 7 skip return; CMDLINK ignored */
    put(VDP1 + 0x20U, 0x8000, 1);             /* END at the pushed resume */
    put(UINT32_C(0x05d00004), 0x0001, 1);     /* PTMR=1 */
    op(0x001b);
    CHECK(launch_id(VS_PROFILE_DIRECT_LOAD_SH2_VDP1_BREADTH, &m));
    CHECK(drain(m, 4096, &r));
    CHECK(r.stop_reason == VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT);
    CHECK(r.fault_kind == VS_GUEST_FAULT_NONE);
    CHECK(vs_instance_graphics_work_get(m, &w) == VS_OK && w.command_records == 3 &&
          w.command_words == 48 && w.edsr == 2 && w.source_reads == 0 &&
          w.drawing_writes == 0);
    CHECK(vs_instance_destroy(&m) == VS_OK);
    return 1;
}

/* A two-record call/return ping-pong cannot spin: the 4,096-word fetched cap is
 * the sole bound, so 128 calls and 128 returns exhaust the list at the next
 * fetch (0x05c01000) with LIST_EXHAUSTED and no source read or drawing write. */
static int check_call_return_pingpong(void)
{
    vs_instance *m = NULL;
    vs_advance_result r;
    vs_graphics_work_info w;
    vs_fault_history h;

    gp = 0;
    write_breadth_tuple(0x0000, 0x0000);
    for (unsigned record = 0; record < 128U; ++record)
        breadth_call_record(record, 0x2000, 0x0400); /* JP 2 call -> 0x05c02000 */
    breadth_call_record(256, 0x3000, 0x0001);        /* JP 3 return at 0x05c02000 */
    put(UINT32_C(0x05d00004), 0x0001, 1);            /* PTMR=1 */
    op(0x001b);
    CHECK(launch_id(VS_PROFILE_DIRECT_LOAD_SH2_VDP1_BREADTH, &m));
    CHECK(drain(m, 4096, &r));
    CHECK(r.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT);
    CHECK(r.fault_kind == VS_GUEST_FAULT_GRAPHICS_LIST_EXHAUSTED);
    CHECK(r.fault_address == 0x05c01000 && r.fault_address_valid == 1 &&
          r.fault_pc_valid == 0);
    CHECK(vs_instance_graphics_work_get(m, &w) == VS_OK && w.command_records == 256 &&
          w.command_words == 4096 && w.source_reads == 0 && w.drawing_writes == 0);
    CHECK(vs_instance_fault_history_get(m, &h) == VS_OK && h.count == 1 &&
          h.events[0].stage == VS_FAULT_STAGE_GRAPHICS);
    CHECK(vs_instance_destroy(&m) == VS_OK);
    return 1;
}

/* A refused command faults GRAPHICS_COMMAND at the command address before any
 * pixel publishes: the FETCH decodes the record and refuses it. */
static int run_breadth_command_fault(uint16_t cmdmod, uint16_t cmdcolr,
                                     uint16_t source, uint16_t size)
{
    vs_instance *m = NULL;
    vs_advance_result r;
    static uint8_t pixels[FRAME_CAPACITY];
    vs_video_frame_info info;

    gp = 0;
    write_breadth_tuple(0x0000, 0x0000);
    breadth_sprite(0, cmdmod, cmdcolr, source, size);
    write_breadth_source_words(0x00CD, 8);
    put(UINT32_C(0x05d00006), 0x0000, 1); /* EWDR: pinned 0 */
    put(UINT32_C(0x05d00008), 0x0000, 1); /* erase left/top */
    put(UINT32_C(0x05d0000a), 0x0200, 1); /* erase right: 8x1 */
    put(UINT32_C(0x05d00004), 0x0001, 1); /* FETCH */
    op(0x001b);                           /* SLEEP */
    CHECK(launch_id(VS_PROFILE_DIRECT_LOAD_SH2_VDP1_BREADTH, &m));
    CHECK(drain(m, 4096, &r));
    CHECK(r.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT);
    CHECK(r.fault_kind == VS_GUEST_FAULT_GRAPHICS_COMMAND);
    CHECK(r.fault_address == UINT32_C(0x05c00000) && r.fault_address_valid == 1);
    CHECK(vs_instance_copy_video_frame(m, pixels, FRAME_CAPACITY, &info) == VS_NOT_READY);
    CHECK(vs_instance_destroy(&m) == VS_OK);
    return 1;
}

/* The admitted mode-4 command draws the golden vector: bank 0x12 + dot 0xCD
 * publishes CRAM[0x2CD] through the public frame path. */
static int run_breadth_admitted(void)
{
    vs_instance *m = NULL;
    static uint8_t pixels[FRAME_CAPACITY];
    vs_video_frame_info info;
    int ok = 0;

    gp = 0;
    write_breadth_tuple(0x0000, 0x0000);
    breadth_sprite(0, 0x0020, 0x1200, 0x0100, 0x0101);
    write_breadth_source_words(0x00CD, 8);
    put(CRAM + 0x59aU, 0x7C1F, 1);        /* CRAM[0x2CD] */
    put(VDP1 + 0x20U, 0x8000, 1);         /* END record, zero payload */
    put(UINT32_C(0x05d00006), 0x0000, 1); /* EWDR */
    put(UINT32_C(0x05d00008), 0x0000, 1); /* erase left/top */
    put(UINT32_C(0x05d0000a), 0x0200, 1); /* erase right: 8x1 */
    put(UINT32_C(0x05d00004), 0x0001, 1); /* FETCH */
    bounded_wait(40);
    put(UINT32_C(0x05d00002), 0x0002, 1); /* ERASE */
    bounded_wait(40);
    put(UINT32_C(0x05d00002), 0x0003, 1); /* FBCR=3: trigger composition */
    op(0x001b);
    CHECK(launch_id(VS_PROFILE_DIRECT_LOAD_SH2_VDP1_BREADTH, &m));
    if (run_to_frame(m, pixels, &info)) {
        ok = info.frame_id == 1U && frame_word(pixels, 0U, 0U, 0x7C1F);
    }
    (void)vs_instance_destroy(&m);
    return ok;
}

/* Register CCCTL and an unadmitted SPCTL are refused at the FBCR=3 trigger with
 * GRAPHICS_CONFIGURATION, after the sprite draws and the ERASE completes, so no
 * frame publishes. */
static int run_breadth_trigger_fault(uint16_t spctl, uint16_t ccctl)
{
    vs_instance *m = NULL;
    vs_advance_result r;
    static uint8_t pixels[FRAME_CAPACITY];
    vs_video_frame_info info;

    gp = 0;
    write_breadth_tuple(spctl, ccctl);
    breadth_sprite(0, 0x0020, 0x1200, 0x0100, 0x0101);
    write_breadth_source_words(0x00CD, 8);
    put(CRAM + 0x59aU, 0x7C1F, 1);        /* CRAM[0x2CD] */
    put(VDP1 + 0x20U, 0x8000, 1);         /* END record */
    put(UINT32_C(0x05d00006), 0x0000, 1); /* EWDR */
    put(UINT32_C(0x05d00008), 0x0000, 1);
    put(UINT32_C(0x05d0000a), 0x0200, 1); /* erase right: 8x1 */
    put(UINT32_C(0x05d00004), 0x0001, 1); /* FETCH */
    bounded_wait(40);
    put(UINT32_C(0x05d00002), 0x0002, 1); /* ERASE */
    bounded_wait(40);
    put(UINT32_C(0x05d00002), 0x0003, 1); /* FBCR=3: refused */
    op(0x001b);
    CHECK(launch_id(VS_PROFILE_DIRECT_LOAD_SH2_VDP1_BREADTH, &m));
    CHECK(drain(m, 4096, &r));
    CHECK(r.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT);
    CHECK(r.fault_kind == VS_GUEST_FAULT_GRAPHICS_CONFIGURATION);
    CHECK(r.fault_address == UINT32_C(0x05d00002) && r.fault_address_valid == 1);
    CHECK(vs_instance_copy_video_frame(m, pixels, FRAME_CAPACITY, &info) == VS_NOT_READY);
    CHECK(vs_instance_destroy(&m) == VS_OK);
    return 1;
}

/* The sprite-offset register 1800E6H is admitted only for exact profile 12.
 * Profiles 8, 9 and 11 must keep refusing both the store and the read with a
 * typed DATA_RANGE, so a widening of the gate cannot silently accept them.
 * Profile 11 routes a data-range refusal through vector 9 (VBR+0x24), so only
 * the refusal kind is pinned there; the register address is pinned on the
 * terminal profiles 8 and 9. */
static int run_offset_register_refusal(vs_profile_id id, int read, uint32_t expected_address)
{
    vs_instance *m = NULL;
    vs_advance_result r;

    gp = 0;
    imm(1, REG + 0x0e6U);
    if (read) {
        op(0x6011); /* MOV.W @R1,R0 -> DATA_RANGE */
    } else {
        imm(0, 0x0030U);
        op(0x2101); /* MOV.W R0,@R1 -> DATA_RANGE */
    }
    op(0x001b); /* SLEEP */
    CHECK(launch_id(id, &m));
    CHECK(drain(m, 4096, &r));
    CHECK(r.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT);
    CHECK(r.fault_kind == VS_GUEST_FAULT_DATA_RANGE);
    if (expected_address != 0U)
        CHECK(r.fault_address == expected_address && r.fault_address_valid == 1U);
    CHECK(vs_instance_destroy(&m) == VS_OK);
    return 1;
}

static int check_breadth_offset_register_preserved(void)
{
    CHECK(run_offset_register_refusal(VS_PROFILE_DIRECT_LOAD_SH2_INDEXED, 0, REG + 0x0e6U));
    CHECK(run_offset_register_refusal(VS_PROFILE_DIRECT_LOAD_SH2_INDEXED, 1, REG + 0x0e6U));
    CHECK(run_offset_register_refusal(VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY, 0,
                                      REG + 0x0e6U));
    CHECK(run_offset_register_refusal(VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY, 1,
                                      REG + 0x0e6U));
    CHECK(run_offset_register_refusal(VS_PROFILE_DIRECT_LOAD_SH2_NBG1, 0, 0U)); /* routed */
    CHECK(run_offset_register_refusal(VS_PROFILE_DIRECT_LOAD_SH2_NBG1, 1, 0U)); /* routed */
    return 1;
}

/* Profile 12 admits colour mode 4 only: every other mode, SPD, the
 * colour-calculation mode bits 2-0 (which must be 0), CMDCOLR bits 7-0, an
 * unaligned source and size bits 15-14 are typed refusals before any pixel
 * publishes. The admitted mode-4 command draws separately, so the gate is not
 * merely over-wide. */
static int check_breadth_admission(void)
{
    CHECK(run_breadth_command_fault(0x0000, 0x1200, 0x0100, 0x0101)); /* mode 0 */
    CHECK(run_breadth_command_fault(0x0008, 0x1200, 0x0100, 0x0101)); /* mode 1 */
    CHECK(run_breadth_command_fault(0x0010, 0x1200, 0x0100, 0x0101)); /* mode 2 */
    CHECK(run_breadth_command_fault(0x0018, 0x1200, 0x0100, 0x0101)); /* mode 3 */
    CHECK(run_breadth_command_fault(0x0028, 0x1200, 0x0100, 0x0101)); /* mode 5 */
    CHECK(run_breadth_command_fault(0x0030, 0x1200, 0x0100, 0x0101)); /* mode 6 */
    CHECK(run_breadth_command_fault(0x0038, 0x1200, 0x0100, 0x0101)); /* mode 7 */
    /* SPD (bit 6) and the colour-calculation mode bits 2-0 (which must be 0)
     * are refused on mode 4. */
    CHECK(run_breadth_command_fault(0x0060, 0x1200, 0x0100, 0x0101)); /* mode 4 + SPD */
    CHECK(run_breadth_command_fault(0x0021, 0x1200, 0x0100, 0x0101)); /* mode 4 + colour-calc bit 0 */
    /* CMDCOLR bits 7-0 are refused: the dot supplies the composed low byte. */
    CHECK(run_breadth_command_fault(0x0020, 0x0001, 0x0100, 0x0101));
    CHECK(run_breadth_command_fault(0x0020, 0x0010, 0x0100, 0x0101));
    CHECK(run_breadth_command_fault(0x0020, 0x0080, 0x0100, 0x0101));
    /* An unaligned source and a size with bits 15-14 set are refused. */
    CHECK(run_breadth_command_fault(0x0020, 0x1200, 0x0101, 0x0101));
    CHECK(run_breadth_command_fault(0x0020, 0x1200, 0x0100, 0x8101));
    /* The admitted mode-4 command reaches a published frame. */
    CHECK(run_breadth_admitted());
    /* Register CCCTL and SPCTL type 2 are refused at the FBCR=3 trigger. */
    CHECK(run_breadth_trigger_fault(0x0000, 0x0001)); /* non-zero CCCTL */
    CHECK(run_breadth_trigger_fault(0x0002, 0x0000)); /* unadmitted SPCTL */
    /* The 1800E6H gate is exact-profile-12; profiles 8 and 11 keep refusing. */
    CHECK(check_breadth_offset_register_preserved());
    return 1;
}

/* Profile 12 answers both capability queries with the values pinned in
 * docs/vdp1-breadth-profile.md: the sprite query reports 8bpp/256-colour mode 4
 * and clears the 8bpp, per-sprite-priority and command-list unavailable bits; the
 * command query reports call/return available and clears the 8bpp and call/return
 * bits, leaving only hardware timing unavailable. */
static int check_vdp1_breadth_query(void)
{
    vs_vdp1_sprite_profile_info sprite;
    vs_vdp1_command_profile_info command;
    vs_profile_info profile;

    CHECK(VS_PROFILE_DIRECT_LOAD_SH2_VDP1_BREADTH == 12);
    /* The public machine string must describe the mode-4 8bpp decode, not the
     * inherited 4bpp sprites the profile now refuses. */
    CHECK(vs_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_VDP1_BREADTH, &profile) == VS_OK);
    CHECK(profile.machine != NULL &&
          strstr(profile.machine, "8bpp/256-colour mode-4 colour-bank sprites") != NULL);
    CHECK(profile.machine != NULL &&
          strstr(profile.machine, "4bpp indexed colour-bank sprites inherited") == NULL);
    CHECK(vs_vdp1_sprite_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_VDP1_BREADTH, &sprite) == VS_OK);
    CHECK(sprite.indexed_mode_available == 1);
    CHECK(sprite.color_mode == 4);
    CHECK(sprite.bits_per_pixel == 8);
    CHECK(sprite.colors == 256);
    CHECK(sprite.palette_bits == 8);
    CHECK(sprite.code_bits == 8);
    CHECK(sprite.transparent_code == 0);
    CHECK(sprite.end_code == 0xff);
    CHECK(sprite.cram_entries == 2048);
    CHECK(sprite.ecd_available == 1);
    CHECK(sprite.spd_available == 0);
    CHECK(sprite.cmdmod_mode0 == 0);
    CHECK(sprite.cmdcolr_palette_bits == 8);
    CHECK(sprite.unavailable_features ==
          (VS_VDP1_SPRITE_UNAVAILABLE_MIXED_MODE |
           VS_VDP1_SPRITE_UNAVAILABLE_HARDWARE_TIMING));
    CHECK(sprite.hardware_timing_qualified == 0);

    CHECK(vs_vdp1_command_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_VDP1_BREADTH, &command) == VS_OK);
    CHECK(command.command_list_available == 1);
    CHECK(command.jp_next == 1);
    CHECK(command.jp_assign == 1);
    CHECK(command.jp_skip_next == 1);
    CHECK(command.jp_skip_assign == 1);
    CHECK(command.jp_call == 1);
    CHECK(command.jp_return == 1);
    CHECK(command.cmdctrl_jp_first_bit == 12);
    CHECK(command.cmdctrl_jp_last_bit == 14);
    CHECK(command.sptype_type0_available == 1);
    CHECK(command.sptype_type1_available == 1);
    CHECK(command.bits_per_pixel == 8);
    CHECK(command.cram_entries == 2048);
    CHECK(command.unavailable_features == VS_VDP1_COMMAND_UNAVAILABLE_HARDWARE_TIMING);
    CHECK(command.hardware_timing_qualified == 0);
    return 1;
}

typedef struct { const char *name; int (*run)(void); } check_case;

int main(void)
{
    static const check_case cases[] = {
        {"query_contract", check_query_contract},
        {"identity", check_identity},
        {"preservation_digest", check_preservation_digest},
        {"jump_assign", check_jump_assign},
        {"invalid_link", check_invalid_link},
        {"invalid_link_strict_alignment", check_invalid_link_strict_alignment},
        {"max_target", check_max_target},
        {"sequential_overflow", check_sequential_overflow},
        {"skip_next", check_skip_next},
        {"skip_assign", check_skip_assign},
        {"jump_next_ignores_link", check_jump_next_ignores_link},
        {"end_jp_rejected", check_end_jp_rejected},
        {"end_payload_rejected", check_end_payload_rejected},
        {"end_payload_after_link_rejected", check_end_payload_after_link_rejected},
        {"skip_cmd_rejected", check_skip_cmd_rejected},
        {"jp_call_rejected", check_jp_call_rejected},
        {"profile10_jp_rejected", check_profile10_jp_rejected},
        {"profile11_jp_rejected", check_profile11_jp_rejected},
        {"profile8_preservation", check_profile8_preservation},
        {"list_exhausted", check_list_exhausted},
        {"non_fetch_cap", check_non_fetch_cap},
        {"profile8_cap_preservation", check_profile8_cap_preservation},
        {"priority_tracer", check_priority_tracer},
        {"priority_above_below_same_frame", check_priority_above_below_same_frame},
        {"priority_tie_sprite", check_priority_tie_sprite},
        {"priority_zero_transparent", check_priority_zero_transparent},
        {"priority_zero_tie_transparent", check_priority_zero_tie_transparent},
        {"priority_prisa_low", check_priority_prisa_low},
        {"priority_prisc_low", check_priority_prisc_low},
        {"priority_prisc_high", check_priority_prisc_high},
        {"priority_prisd_low", check_priority_prisd_low},
        {"priority_prisd_high", check_priority_prisd_high},
        {"priority_type0_extraction", check_priority_type0_extraction},
        {"priority_type0_narrow_bits", check_priority_type0_narrow_bits},
        {"priority_type1_same_word_differs", check_priority_type1_same_word_differs},
        {"sptype_fault", check_sptype_fault},
        {"profile9_reserved_prina_fault", check_profile9_reserved_prina_fault},
        {"prisa_prisd_admission", check_prisa_prisd_admission},
        {"cmdcolr_reserved_refused", check_cmdcolr_reserved_refused},
        {"profile8_cmdcolr_preservation", check_profile8_cmdcolr_preservation},
        {"address_error_data_alignment_recovery", check_address_error_data_alignment_recovery},
        {"address_error_fetch_alignment_recovery", check_address_error_fetch_alignment_recovery},
        {"address_error_fetch_range_recovery", check_address_error_fetch_range_recovery},
        {"address_error_data_range_recovery", check_address_error_data_range_recovery},
        {"address_error_saved_pc_and_stack_order", check_address_error_saved_pc_and_stack_order},
        {"address_error_delay_slot_target", check_address_error_delay_slot_target},
        {"address_error_failed_delivery_terminal", check_address_error_failed_delivery_terminal},
        {"address_error_device_kind_terminal", check_address_error_device_kind_terminal},
        {"address_error_device_refusal_terminal", check_address_error_device_refusal_terminal},
        {"shared_entry_sr_unchanged", shared_entry_sr_unchanged},
        {"address_error_preservation_profiles_1_9", check_address_error_preservation_profiles_1_9},
        {"vdp1_breadth_query", check_vdp1_breadth_query},
        {"breadth_admission", check_breadth_admission},
        {"call_return_tracer", check_call_return_tracer},
        {"call_nested", check_call_nested},
        {"return_empty", check_return_empty},
        {"return_empty_after_reload", check_return_empty_after_reload},
        {"return_empty_after_list_start", check_return_empty_after_list_start},
        {"call_target_rejected", check_call_target_rejected},
        {"call_window", check_call_window},
        {"return_ignores_link", check_return_ignores_link},
        {"skip_call", check_skip_call},
        {"skip_return", check_skip_return},
        {"call_return_pingpong", check_call_return_pingpong},
    };
    const size_t count = sizeof cases / sizeof cases[0];
    int passed = 1;

    printf("1..%zu\n", count);
    for (size_t i = 0; i < count; ++i) {
        const int ok = cases[i].run();
        printf("%sok %zu - %s\n", ok ? "" : "not ", i + 1, cases[i].name);
        passed = passed && ok;
    }
    if (passed) puts("command_profile_contract: PASS");
    return passed ? 0 : 1;
}
