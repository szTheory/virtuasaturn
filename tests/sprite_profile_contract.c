/* Public-API contract for provisional profile 8
 * (direct-load-sh2-indexed-provisional): the indexed-sprite capability query,
 * the public identity and profile-7 inheritance, a preservation digest over
 * profiles 1-7, and the profile-8 indexed draw contract. The guest programs are
 * hand-encoded SH-2 opcode streams (encoding copied from
 * tests/tile_plane_contract.c, not the file) that drive VDP2 registers, colour
 * RAM, VDP2 VRAM and the VDP1 graphics pipeline through the public bus. It
 * asserts every pinned field against the frozen gate record (34-GATE.md) and
 * the literal values in 34-RESEARCH.md. */
#include "virtuasaturn/core.h"
#include "../src/vdp2.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(c) do { if (!(c)) { fprintf(stderr, "sprite_profile_contract:%d: %s\n", __LINE__, #c); return 0; } } while (0)

#define FRAME_CAPACITY ((size_t)320U * (size_t)224U * 2U)
#define BASE UINT32_C(0x06004000)
#define IDX VS_PROFILE_DIRECT_LOAD_SH2_INDEXED
#define NBG1 VS_PROFILE_DIRECT_LOAD_SH2_NBG1
#define BREADTH VS_PROFILE_DIRECT_LOAD_SH2_VDP1_BREADTH
#define REG UINT32_C(0x05f80000)
#define VRAM UINT32_C(0x05e00000)
#define CRAM UINT32_C(0x25f00000)
#define VDP1 UINT32_C(0x05c00000)

/* MOV.x width codes: the low nibble of 0x2nm0..2 stores and 0x6nm0..2 loads. */
enum { W_BYTE = 0, W_WORD = 1, W_LONG = 2 };

static uint16_t words[2048];
static size_t cursor, loads[512], literal_count;
static uint32_t literals[512];
static uint8_t image[8192];
static int encode_bad;

static void begin(void) { cursor = 0; literal_count = 0; encode_bad = 0; }
static void emit(uint16_t word)
{
    if (cursor < sizeof words / sizeof words[0]) words[cursor++] = word;
    else encode_bad = 1;
}
/* MOV.L @(disp,PC),Rn; the displacement is fixed up when the pool is appended. */
static void literal(unsigned reg, uint32_t value)
{
    if (literal_count >= sizeof literals / sizeof literals[0]) { encode_bad = 1; return; }
    loads[literal_count] = cursor;
    literals[literal_count++] = value;
    emit((uint16_t)(0xd000U | (reg << 8)));
}
static size_t store(uint32_t address, uint32_t value, unsigned width)
{
    size_t at;
    literal(1, address);
    literal(0, value);
    at = cursor;
    emit((uint16_t)(0x2100U | width));
    return at;
}
static void nops(unsigned count) { while (count-- != 0U) emit(0x0009); }
/* BRA self plus its delay slot, then the 4-byte aligned literal pool. */
static size_t finish(void)
{
    emit(0xaffe);
    emit(0x0009);
    if (cursor & 1U) emit(0x0009);
    for (size_t i = 0; i < literal_count; ++i) {
        const uint32_t target = BASE + (uint32_t)(cursor * 2U);
        const uint32_t origin = (BASE + (uint32_t)(loads[i] * 2U) + 4U) & ~UINT32_C(3);
        const uint32_t disp = (target - origin) / 4U;
        if (disp > 0xffU) return 0;
        words[loads[i]] |= (uint16_t)disp;
        emit((uint16_t)(literals[i] >> 16));
        emit((uint16_t)literals[i]);
    }
    if (encode_bad || cursor >= sizeof words / sizeof words[0] || cursor * 2U > sizeof image) return 0;
    for (size_t i = 0; i < cursor; ++i) {
        image[2 * i] = (uint8_t)(words[i] >> 8);
        image[2 * i + 1] = (uint8_t)words[i];
    }
    literal_count = 0;
    return cursor * 2U;
}

static int frame_word(const uint8_t *pixels, size_t x, size_t y, uint16_t expected)
{
    const size_t offset = y * 640U + x * 2U;
    return pixels[offset] == (uint8_t)(expected >> 8U) && pixels[offset + 1U] == (uint8_t)expected;
}

static void put_be16(uint8_t *p, uint16_t value)
{
    p[0] = (uint8_t)(value >> 8U);
    p[1] = (uint8_t)value;
}

/* Bounded busy-wait: R2 counts down from count, looping while R2 >= R3 (0). */
static void bounded_wait(unsigned count)
{
    literal(2, count);
    literal(3, 0);
    emit(0x72ff); /* ADD #-1,R2 */
    emit(0x3230); /* CMP/GE R3,R2 */
    emit(0x8bfc); /* BF back to the ADD */
}

/* Profile-8 sprite tuple: SPCTL=0x0000 (all-palette 16-bit/dot), PRISA=2,
 * CCCTL=0, PRINA=1. BGON=0 keeps sprites only so no background is selected. */
static void write_indexed_sprites_tuple(void)
{
    store(REG + 0x000U, 0x8000, W_WORD); /* TVMD: display on */
    store(REG + 0x00eU, 0x0000, W_WORD); /* RAMCTL: mode 0 */
    store(REG + 0x020U, 0x0000, W_WORD); /* BGON: sprites only */
    store(REG + 0x028U, 0x0000, W_WORD); /* CHCTLA: 16-colour cell */
    store(REG + 0x0e0U, 0x0000, W_WORD); /* SPCTL: profile-8 tuple */
    store(REG + 0x0f0U, 0x0002, W_WORD); /* PRISA */
    store(REG + 0x0f8U, 0x0001, W_WORD); /* PRINA */
    store(REG + 0x0ecU, 0x0000, W_WORD); /* CCCTL */
}

/* One 8x1 indexed sprite command plus the end-of-list record. */
static void write_indexed_sprite_command(uint16_t cmdcolr, uint16_t cmdmod,
                                         uint16_t source, uint16_t size,
                                         uint16_t x, uint16_t y)
{
    store(VDP1 + 0x04U, cmdmod, W_WORD);  /* CMDPMOD */
    store(VDP1 + 0x06U, cmdcolr, W_WORD); /* CMDCOLR */
    store(VDP1 + 0x08U, source, W_WORD);  /* CMDSRCA */
    store(VDP1 + 0x0aU, size, W_WORD);    /* CMDSIZE */
    store(VDP1 + 0x0cU, x, W_WORD);       /* CMDXA */
    store(VDP1 + 0x0eU, y, W_WORD);       /* CMDYA */
    store(VDP1 + 0x20U, 0x8000, W_WORD);  /* end of list */
}

/* Erase the 8x1 top-left rectangle with the pinned profile-8 EWDR=0. */
static void write_indexed_erase_span(void)
{
    store(UINT32_C(0x05d00006), 0x0000, W_WORD); /* EWDR: pinned 0 */
    store(UINT32_C(0x05d00008), 0x0000, W_WORD); /* erase left/top */
    store(UINT32_C(0x05d0000a), 0x0200, W_WORD); /* erase right: 8x1 */
}

/* FETCH, wait for the draw and the end record, then ERASE and wait again. The
 * second wait leaves a wide ERASED window so a 1-tick poll can read the raw
 * drawing surface before FBCR=3 swaps the surfaces. */
static void drive_fetch_erase_wait(void)
{
    store(UINT32_C(0x05d00004), 0x0001, W_WORD); /* FETCH */
    bounded_wait(40U);
    store(UINT32_C(0x05d00002), 0x0002, W_WORD); /* ERASE */
    bounded_wait(40U);
}

static int advance_to_erased(vs_instance *m, unsigned max_ticks)
{
    vs_advance_result r;
    vs_graphics_work_info work;
    for (unsigned i = 0; i < max_ticks; ++i) {
        if (vs_instance_advance(m, 1, &r) != VS_OK) return 0;
        if (r.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT) return 0;
        if (vs_instance_graphics_work_get(m, &work) != VS_OK) return 0;
        if (work.job == VS_GRAPHICS_JOB_ERASED) return 1;
    }
    return 0;
}

static int run_to_frame(vs_instance *m, uint8_t *pixels, vs_video_frame_info *info)
{
    vs_advance_result r;
    for (unsigned call = 0; call < 64U; ++call) {
        if (vs_instance_advance(m, 4096, &r) != VS_OK) return 0;
        if (r.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT) {
            fprintf(stderr, "sprite_profile_contract: fault kind %d pc %08x opcode %04x address %08x\n",
                    (int)r.fault_kind, (unsigned)r.fault_pc, (unsigned)r.fault_opcode,
                    (unsigned)r.fault_address);
            return 0;
        }
        if (vs_instance_copy_video_frame(m, pixels, FRAME_CAPACITY, info) == VS_OK) return 1;
    }
    return 0;
}

typedef struct {
    uint16_t cmdcolr;
    uint16_t cmdmod;
    uint16_t source_word;
    uint16_t cram_index[8];
    uint16_t cram_value[8];
    size_t cram_count;
} indexed_scene;

/* Build and run one profile-8 sprites-only scene. Returns the raw drawing-surface
 * word read after ERASE and before FBCR=3, and the published frame. When
 * out_reads is non-NULL it receives the charged source-read count. */
static int run_indexed_scene(const indexed_scene *scene, uint16_t *out_raw,
                             uint8_t *pixels, vs_video_frame_info *info,
                             uint64_t *out_reads)
{
    vs_instance *m = NULL;
    vs_graphics_work_info work;
    uint8_t raw[2];
    int ok = 0;

    begin();
    write_indexed_sprites_tuple();
    for (size_t i = 0; i < scene->cram_count; ++i)
        store(CRAM + (uint32_t)scene->cram_index[i] * 2U, scene->cram_value[i], W_WORD);
    write_indexed_sprite_command(scene->cmdcolr, scene->cmdmod, 0x0100, 0x0101, 0, 0);
    store(VDP1 + 0x800U, scene->source_word, W_WORD);
    write_indexed_erase_span();
    drive_fetch_erase_wait();
    store(UINT32_C(0x05d00002), 0x0003, W_WORD); /* FBCR=3: trigger composition */
    nops(4U);
    CHECK(vs_instance_create(IDX, &m) == VS_OK);
    CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
    CHECK(advance_to_erased(m, 4000U));
    if (out_reads != NULL) {
        CHECK(vs_instance_graphics_work_get(m, &work) == VS_OK);
        *out_reads = work.source_reads;
    }
    CHECK(vs_instance_read_memory(m, UINT32_C(0x05c80000), raw, 2U) == VS_OK);
    *out_raw = (uint16_t)(((uint16_t)raw[0] << 8U) | (uint16_t)raw[1]);
    CHECK(run_to_frame(m, pixels, info));
    ok = 1;
    (void)vs_instance_destroy(&m);
    return ok;
}

typedef struct {
    uint16_t cmdcolr;
    uint16_t cmdmod;
    uint16_t sprite_offset;      /* VDP2 1800E6H bits 6-4; 0 for the base cases */
    uint16_t source_words[8];    /* one 16-bit word per dot */
    size_t source_count;
    uint16_t cram_index[8];
    uint16_t cram_value[8];
    size_t cram_count;
} breadth_scene;

/* Build and run one profile-12 sprites-only scene. The profile-12 tuple is the
 * same register set as the profile-8 sprite tuple (TVMD 0x8000, RAMCTL 0,
 * BGON 0, CHCTLA 0, SPCTL 0x0000, PRISA 0x0002, PRINA 0x0001, CCCTL 0). Source
 * data is one 16-bit word per dot at VDP1+0x800. Returns the raw drawing-surface
 * word read after ERASE and before FBCR=3, the published frame and, when
 * out_reads is non-NULL, the charged source-read count. */
static int run_breadth_scene(const breadth_scene *scene, uint16_t *out_raw,
                             uint8_t *pixels, vs_video_frame_info *info,
                             uint64_t *out_reads)
{
    vs_instance *m = NULL;
    vs_graphics_work_info work;
    uint8_t raw[2];
    int ok = 0;

    begin();
    write_indexed_sprites_tuple();
    for (size_t i = 0; i < scene->cram_count; ++i)
        store(CRAM + (uint32_t)scene->cram_index[i] * 2U, scene->cram_value[i], W_WORD);
    store(REG + 0x0e6U, scene->sprite_offset, W_WORD); /* SPCAOS: sprite offset */
    write_indexed_sprite_command(scene->cmdcolr, scene->cmdmod, 0x0100, 0x0101, 0, 0);
    for (size_t i = 0; i < scene->source_count; ++i)
        store(VDP1 + 0x800U + (uint32_t)i * 2U, scene->source_words[i], W_WORD);
    write_indexed_erase_span();
    drive_fetch_erase_wait();
    store(UINT32_C(0x05d00002), 0x0003, W_WORD); /* FBCR=3: trigger composition */
    nops(4U);
    CHECK(vs_instance_create(BREADTH, &m) == VS_OK);
    CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
    CHECK(advance_to_erased(m, 4000U));
    if (out_reads != NULL) {
        CHECK(vs_instance_graphics_work_get(m, &work) == VS_OK);
        *out_reads = work.source_reads;
    }
    CHECK(vs_instance_read_memory(m, UINT32_C(0x05c80000), raw, 2U) == VS_OK);
    *out_raw = (uint16_t)(((uint16_t)raw[0] << 8U) | (uint16_t)raw[1]);
    CHECK(run_to_frame(m, pixels, info));
    ok = 1;
    (void)vs_instance_destroy(&m);
    return ok;
}

/* The inherited bitmap tuple (CHCTLA 0x0032, BGON 0x0101) with the profile-8
 * sprite tuple; the profile-8 bitmap cycle tuple is 4444/FFFF (is_sh2_profile). */
static void write_indexed_bitmap_tuple(void)
{
    store(REG + 0x000U, 0x8000, W_WORD); /* TVMD */
    store(REG + 0x00eU, 0x0000, W_WORD); /* RAMCTL */
    store(REG + 0x010U, 0x4444, W_WORD); /* CYCA0L */
    store(REG + 0x012U, 0xffff, W_WORD); /* CYCA0U */
    store(REG + 0x018U, 0xffff, W_WORD); /* CYCB0L */
    store(REG + 0x01aU, 0xffff, W_WORD); /* CYCB0U */
    store(REG + 0x020U, 0x0101, W_WORD); /* BGON: NBG0 + opaque RGB */
    store(REG + 0x028U, 0x0032, W_WORD); /* CHCTLA: 512x256 RGB555 bitmap */
    store(REG + 0x03cU, 0x0000, W_WORD); /* MPOFN */
    store(REG + 0x070U, 0x0000, W_WORD); /* SCXIN0 */
    store(REG + 0x074U, 0x0000, W_WORD); /* SCYIN0 */
    store(REG + 0x078U, 0x0001, W_WORD); /* ZMXIN0 */
    store(REG + 0x07cU, 0x0001, W_WORD); /* ZMYIN0 */
    store(REG + 0x0f8U, 0x0001, W_WORD); /* PRINA */
    store(REG + 0x0e0U, 0x0000, W_WORD); /* SPCTL: profile-8 tuple */
    store(REG + 0x0f0U, 0x0002, W_WORD); /* PRISA */
    store(REG + 0x0ecU, 0x0000, W_WORD); /* CCCTL */
}

static int run_to_stop(vs_instance *m, vs_advance_result *r, unsigned max_calls)
{
    for (unsigned call = 0; call < max_calls; ++call) {
        if (vs_instance_advance(m, 4096, r) != VS_OK) return 0;
        if (r->stop_reason != VS_ADVANCE_STOP_BUDGET_EXHAUSTED) return 1;
    }
    return 0;
}

/* Build a sprites-only scene whose command admission must fault before any
 * pixel is drawn. Returns 1 when the typed fault, the untouched drawing surface
 * and the NOT_READY frame copy all hold. */
static int expect_command_fault(uint16_t cmdmod, uint16_t cmdcolr, uint16_t source,
                                uint16_t size, uint16_t source_word)
{
    vs_instance *m = NULL;
    vs_advance_result r;
    uint8_t raw[2];
    uint8_t frame[FRAME_CAPACITY];
    vs_video_frame_info info;
    int ok = 0;

    begin();
    write_indexed_sprites_tuple();
    write_indexed_sprite_command(cmdcolr, cmdmod, source, size, 0, 0);
    store(VDP1 + 0x800U, source_word, W_WORD);
    write_indexed_erase_span();
    store(UINT32_C(0x05d00004), 0x0001, W_WORD); /* FETCH only */
    nops(40U);
    CHECK(vs_instance_create(IDX, &m) == VS_OK);
    CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
    if (run_to_stop(m, &r, 64U) && r.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT &&
        r.fault_kind == VS_GUEST_FAULT_GRAPHICS_COMMAND &&
        r.fault_address == UINT32_C(0x05c00000)) {
        ok = vs_instance_copy_video_frame(m, frame, FRAME_CAPACITY, &info) == VS_NOT_READY &&
             vs_instance_read_memory(m, UINT32_C(0x05c80000), raw, 2U) == VS_OK &&
             raw[0] == 0U && raw[1] == 0U;
    }
    (void)vs_instance_destroy(&m);
    return ok;
}

/* Code 0 shows the background; code 1 with CRAM[1]=0x0000 publishes 0x0000, so
 * an opaque-black sprite pixel is not collapsed into transparency. */
static int check_indexed_transparency(void)
{
    static uint8_t pixels[FRAME_CAPACITY];
    vs_instance *m = NULL;
    vs_video_frame_info info;
    int ok = 0;

    begin();
    write_indexed_bitmap_tuple();
    store(VRAM + 0x000U, 0x03FF, W_WORD); /* pixel 0 background */
    store(VRAM + 0x002U, 0x03FF, W_WORD); /* pixel 1 background */
    store(VRAM + 0x004U, 0x03FF, W_WORD); /* pixel 2 background */
    store(CRAM + 2U, 0x0000, W_WORD);     /* CRAM[1]: opaque black */
    write_indexed_sprite_command(0x0000, 0x0000, 0x0100, 0x0101, 0, 0);
    store(VDP1 + 0x800U, 0x0100, W_WORD); /* pixel 0 code 0, pixel 1 code 1 */
    write_indexed_erase_span();
    drive_fetch_erase_wait();
    store(UINT32_C(0x05d00002), 0x0003, W_WORD);
    nops(4U);
    CHECK(vs_instance_create(IDX, &m) == VS_OK);
    CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
    if (run_to_frame(m, pixels, &info)) {
        ok = info.frame_id == 1U &&
             frame_word(pixels, 0U, 0U, 0x03FF) && /* code 0 -> background */
             frame_word(pixels, 1U, 0U, 0x0000) && /* code 1 -> opaque black */
             frame_word(pixels, 2U, 0U, 0x03FF);   /* code 0 -> background */
    }
    (void)vs_instance_destroy(&m);
    return ok;
}

/* ECD=0: the first 0xF is undrawn and the second ends the row, so codes
 * [1,1,1,F,1,F,1,1] draw pixels 0,1,2,4 and skip 3,5,6,7. CRAM[15] is a
 * distinct colour so a mutant that draws the end code instead of skipping it
 * cannot hide behind an unset CRAM entry. The 8x2 scene proves the second
 * occurrence ends the row, not the whole sprite. */
static int check_indexed_end_code(void)
{
    static uint8_t pixels[FRAME_CAPACITY];
    vs_instance *m = NULL;
    vs_video_frame_info info;
    int ok = 0;

    begin();
    write_indexed_sprites_tuple();
    store(CRAM + 2U, 0x001F, W_WORD);  /* CRAM[1] red */
    store(CRAM + 30U, 0x7C00, W_WORD); /* CRAM[15] blue: must stay undrawn */
    write_indexed_sprite_command(0x0000, 0x0000, 0x0100, 0x0101, 0, 0);
    store(VDP1 + 0x800U, 0x111F, W_WORD); /* codes 1,1,1,F */
    store(VDP1 + 0x802U, 0x1F11, W_WORD); /* codes 1,F,1,1 */
    write_indexed_erase_span();
    drive_fetch_erase_wait();
    store(UINT32_C(0x05d00002), 0x0003, W_WORD);
    nops(4U);
    CHECK(vs_instance_create(IDX, &m) == VS_OK);
    CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
    if (run_to_frame(m, pixels, &info)) {
        ok = info.frame_id == 1U &&
             frame_word(pixels, 0U, 0U, 0x001F) &&
             frame_word(pixels, 1U, 0U, 0x001F) &&
             frame_word(pixels, 2U, 0U, 0x001F) &&
             frame_word(pixels, 3U, 0U, 0x0000) && /* first end code undrawn */
             frame_word(pixels, 4U, 0U, 0x001F) &&
             frame_word(pixels, 5U, 0U, 0x0000) && /* second end code ends row */
             frame_word(pixels, 6U, 0U, 0x0000) &&
             frame_word(pixels, 7U, 0U, 0x0000);
    }
    (void)vs_instance_destroy(&m);
    CHECK(ok);

    /* Two rows: the second 0xF in row 0 ends only that row; row 1 still draws.
     * Row 0 codes [1,F,1,F,1,1,1,1] draw 0 and 2, skip 1 and 3-7; row 1 codes
     * [1,1,1,1,1,1,1,1] draw all eight. */
    m = NULL;
    begin();
    write_indexed_sprites_tuple();
    store(CRAM + 2U, 0x001F, W_WORD);  /* CRAM[1] red */
    store(CRAM + 30U, 0x7C00, W_WORD); /* CRAM[15] blue: must stay undrawn */
    write_indexed_sprite_command(0x0000, 0x0000, 0x0100, 0x0102, 0, 0); /* 8x2 */
    store(VDP1 + 0x800U, 0x1F1F, W_WORD); /* row 0: codes 1,F,1,F */
    store(VDP1 + 0x802U, 0x1111, W_WORD); /* row 0 tail: codes 1,1,1,1 */
    store(VDP1 + 0x804U, 0x1111, W_WORD); /* row 1: codes 1,1,1,1 */
    store(VDP1 + 0x806U, 0x1111, W_WORD); /* row 1 tail: codes 1,1,1,1 */
    write_indexed_erase_span();
    drive_fetch_erase_wait();
    store(UINT32_C(0x05d00002), 0x0003, W_WORD);
    nops(4U);
    CHECK(vs_instance_create(IDX, &m) == VS_OK);
    CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
    if (run_to_frame(m, pixels, &info)) {
        ok = info.frame_id == 1U &&
             frame_word(pixels, 0U, 0U, 0x001F) &&
             frame_word(pixels, 1U, 0U, 0x0000) && /* first end code undrawn */
             frame_word(pixels, 2U, 0U, 0x001F) &&
             frame_word(pixels, 3U, 0U, 0x0000) && /* second ends row 0 */
             frame_word(pixels, 4U, 0U, 0x0000) && /* skipped tail of row 0 */
             frame_word(pixels, 7U, 0U, 0x0000) &&
             frame_word(pixels, 0U, 1U, 0x001F) && /* row 1 draws normally */
             frame_word(pixels, 1U, 1U, 0x001F) &&
             frame_word(pixels, 7U, 1U, 0x001F);
    }
    (void)vs_instance_destroy(&m);
    return ok;
}

/* ECD=1: 0xF is a normal code and resolves CRAM[bank*16+15]. */
static int check_indexed_ecd(void)
{
    static uint8_t pixels[FRAME_CAPACITY];
    vs_instance *m = NULL;
    vs_video_frame_info info;
    int ok = 0;

    begin();
    write_indexed_sprites_tuple();
    store(CRAM + 2U, 0x001F, W_WORD);  /* CRAM[1] red */
    store(CRAM + 30U, 0x7C00, W_WORD); /* CRAM[15] blue */
    write_indexed_sprite_command(0x0000, 0x0080, 0x0100, 0x0101, 0, 0); /* ECD=1 */
    store(VDP1 + 0x800U, 0x111F, W_WORD); /* codes 1,1,1,F */
    store(VDP1 + 0x802U, 0x1111, W_WORD); /* codes 1,1,1,1 */
    write_indexed_erase_span();
    drive_fetch_erase_wait();
    store(UINT32_C(0x05d00002), 0x0003, W_WORD);
    nops(4U);
    CHECK(vs_instance_create(IDX, &m) == VS_OK);
    CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
    if (run_to_frame(m, pixels, &info)) {
        ok = info.frame_id == 1U &&
             frame_word(pixels, 0U, 0U, 0x001F) &&
             frame_word(pixels, 1U, 0U, 0x001F) &&
             frame_word(pixels, 2U, 0U, 0x001F) &&
             frame_word(pixels, 3U, 0U, 0x7C00) && /* ECD=1 draws the end code */
             frame_word(pixels, 4U, 0U, 0x001F) &&
             frame_word(pixels, 7U, 0U, 0x001F);
    }
    (void)vs_instance_destroy(&m);
    return ok;
}

/* SPD=1 (0x0040) and ECD=1/SPD=1 (0x00C0) are refused before publication. */
static int check_indexed_spd_fault(void)
{
    CHECK(expect_command_fault(0x0040, 0x0000, 0x0100, 0x0101, 0x1111));
    CHECK(expect_command_fault(0x00C0, 0x0000, 0x0100, 0x0101, 0x1111));
    return 1;
}

/* Every CMDPMOD bit except ECD (bit 7) is refused: the colour-mode field is
 * bits 5-3 (modes 1-7), SPD is bit 6, and the remaining control and
 * colour-calculation bits are unadmitted. Sweeping each disallowed bit
 * individually proves no subset can be silently admitted. */
static int check_indexed_cmdmod_fault(void)
{
    for (unsigned bit = 0; bit < 16U; ++bit) {
        if (bit == 7U) continue; /* ECD=1 is admitted and proven by indexed_ecd */
        CHECK(expect_command_fault((uint16_t)(1U << bit), 0x0000, 0x0100, 0x0101, 0x1111));
    }
    return 1;
}

/* Every reserved CMDCOLR bit is refused: PR 15-14, CC 13-11 and the low 4 bits
 * are zero, leaving the 7-bit palette (bits 10-4). Sweeping each reserved bit
 * individually proves none is silently masked. */
static int check_indexed_cmdcolr_fault(void)
{
    for (unsigned bit = 0; bit < 16U; ++bit) {
        if (bit >= 4U && bit <= 10U) continue; /* palette bits 10-4 are admitted */
        CHECK(expect_command_fault(0x0000, (uint16_t)(1U << bit), 0x0100, 0x0101, 0x1111));
    }
    return 1;
}

/* The source span is width*height/2: 128x128 at VRAM 0x7C000 fits under the
 * /2 span but a *2 span would cross VRAM and fault. An unaligned CMDSRCA faults
 * GRAPHICS_COMMAND. */
static int check_indexed_span_fault(void)
{
    static uint8_t pixels[FRAME_CAPACITY];
    vs_instance *m = NULL;
    vs_video_frame_info info;
    int ok = 0;

    begin();
    write_indexed_sprites_tuple();
    write_indexed_sprite_command(0x0000, 0x0000, 0xF800, 0x1080, 0, 0); /* 128x128 at 0x7C000 */
    write_indexed_erase_span();
    store(UINT32_C(0x05d00004), 0x0001, W_WORD); /* FETCH */
    bounded_wait(8000U);                         /* 16384 reads + the end record */
    store(UINT32_C(0x05d00002), 0x0002, W_WORD); /* ERASE */
    bounded_wait(40U);
    store(UINT32_C(0x05d00002), 0x0003, W_WORD);
    nops(4U);
    CHECK(vs_instance_create(IDX, &m) == VS_OK);
    CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
    if (run_to_frame(m, pixels, &info)) {
        ok = info.frame_id == 1U && frame_word(pixels, 0U, 0U, 0x0000);
    }
    (void)vs_instance_destroy(&m);
    CHECK(ok);
    CHECK(expect_command_fault(0x0000, 0x0000, 0x0101, 0x0101, 0x1111));
    return 1;
}

/* Profile 8's EWDR is a raw indexed word, so the pinned transparent erase fill
 * 0x0000 is the only admitted value. A nonzero EWDR must fault
 * GRAPHICS_CONFIGURATION at the register write before any ERASE runs: the
 * drawing surface stays untouched and no frame is published. Without this
 * guard a guest could erase the surface with a nonzero bank word, which
 * composition would decode as an opaque sprite colour instead of transparent. */
static int check_indexed_ewdr_fault(void)
{
    vs_instance *m = NULL;
    vs_advance_result r;
    uint8_t raw[2];
    uint8_t frame[FRAME_CAPACITY];
    vs_video_frame_info info;
    int ok = 0;

    begin();
    write_indexed_sprites_tuple();
    write_indexed_sprite_command(0x0000, 0x0000, 0x0100, 0x0101, 0, 0);
    store(VDP1 + 0x800U, 0x1111, W_WORD);
    store(UINT32_C(0x05d00006), 0x83e0, W_WORD); /* EWDR: nonzero raw indexed word */
    store(UINT32_C(0x05d00004), 0x0001, W_WORD); /* FETCH: never reached */
    nops(40U);
    CHECK(vs_instance_create(IDX, &m) == VS_OK);
    CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
    if (run_to_stop(m, &r, 64U) && r.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT &&
        r.fault_kind == VS_GUEST_FAULT_GRAPHICS_CONFIGURATION &&
        r.fault_address == UINT32_C(0x05d00006)) {
        ok = vs_instance_copy_video_frame(m, frame, FRAME_CAPACITY, &info) == VS_NOT_READY &&
             vs_instance_read_memory(m, UINT32_C(0x05c80000), raw, 2U) == VS_OK &&
             raw[0] == 0U && raw[1] == 0U;
    }
    (void)vs_instance_destroy(&m);
    return ok;
}

/* Profile 8 pins SPCTL=0x0000 (all-palette 16-bit/dot). The inherited RGB
 * sprite tuple 0x0020 must be refused at the FBCR=3 composition trigger with a
 * typed GRAPHICS_CONFIGURATION fault and no published frame. */
static void write_empty_command_list(void);

static int check_indexed_spctl_fault(void)
{
    vs_instance *m = NULL;
    vs_advance_result r;
    uint8_t frame[FRAME_CAPACITY];
    vs_video_frame_info info;
    int ok = 0;

    begin();
    write_indexed_sprites_tuple();
    store(REG + 0x0e0U, 0x0020, W_WORD); /* SPCTL: profile-7 RGB tuple, refused */
    write_empty_command_list();
    write_indexed_erase_span();
    drive_fetch_erase_wait();
    store(UINT32_C(0x05d00002), 0x0003, W_WORD); /* trigger: tuple refused */
    nops(40U);
    CHECK(vs_instance_create(IDX, &m) == VS_OK);
    CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
    if (run_to_stop(m, &r, 64U) && r.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT &&
        r.fault_kind == VS_GUEST_FAULT_GRAPHICS_CONFIGURATION &&
        r.fault_address == UINT32_C(0x05d00002)) {
        ok = vs_instance_copy_video_frame(m, frame, FRAME_CAPACITY, &info) == VS_NOT_READY;
    }
    (void)vs_instance_destroy(&m);
    return ok;
}

/* One literal pixel per bank, nibble order and palette case: the raw bank word
 * is written to the surface and composition resolves it through CRAM to RGB555.
 * The pre-trigger surface read proves the surface holds the bank word, not
 * RGB555. */
static int check_indexed_literal_pixel(void)
{
    static uint8_t pixels[FRAME_CAPACITY];
    vs_video_frame_info info;
    uint16_t raw = 0;
    uint64_t reads = 0;

    /* Bank 0 / code 1 -> CRAM[1]; bank 1 / code 1 -> CRAM[17]. */
    {
        const indexed_scene scene = {
            .cmdcolr = 0x0000, .cmdmod = 0x0000, .source_word = 0x1111,
            .cram_index = {1, 17}, .cram_value = {0x001F, 0x03E0}, .cram_count = 2
        };
        CHECK(run_indexed_scene(&scene, &raw, pixels, &info, &reads));
        CHECK(raw == 0x0001); /* raw bank word, not RGB555 */
        CHECK(reads == 8U);   /* one charged source read per pixel (8x1) */
        CHECK(info.frame_id == 1U);
        CHECK(frame_word(pixels, 0U, 0U, 0x001F)); /* CRAM[1] red */
        CHECK(!frame_word(pixels, 0U, 0U, 0x0001)); /* raw-word-as-RGB mutant */
        CHECK(!frame_word(pixels, 0U, 0U, 0x0002)); /* deliberately wrong expected */
    }

    /* CMDCOLR 0x0010 selects palette 1: bank*16+code -> CRAM[17]. */
    {
        const indexed_scene scene = {
            .cmdcolr = 0x0010, .cmdmod = 0x0000, .source_word = 0x1111,
            .cram_index = {1, 17}, .cram_value = {0x001F, 0x03E0}, .cram_count = 2
        };
        CHECK(run_indexed_scene(&scene, &raw, pixels, &info, NULL));
        CHECK(raw == 0x0011);
        CHECK(frame_word(pixels, 0U, 0U, 0x03E0)); /* CRAM[17] green */
    }

    /* 4bpp order: source 0x1234 decodes left-to-right as codes 1,2,3,4. */
    {
        const indexed_scene scene = {
            .cmdcolr = 0x0000, .cmdmod = 0x0000, .source_word = 0x1234,
            .cram_index = {1, 2, 3, 4},
            .cram_value = {0x001F, 0x03E0, 0x7C00, 0x03FF}, .cram_count = 4
        };
        CHECK(run_indexed_scene(&scene, &raw, pixels, &info, NULL));
        CHECK(frame_word(pixels, 0U, 0U, 0x001F)); /* code 1 */
        CHECK(frame_word(pixels, 1U, 0U, 0x03E0)); /* code 2 */
        CHECK(frame_word(pixels, 2U, 0U, 0x7C00)); /* code 3 */
        CHECK(frame_word(pixels, 3U, 0U, 0x03FF)); /* code 4 */
        CHECK(frame_word(pixels, 4U, 0U, 0x0000)); /* code 0 transparent */
    }

    /* palette 16 (CMDCOLR 0x0100): all palette bits 10-4 admitted, index 257. */
    {
        const indexed_scene scene = {
            .cmdcolr = 0x0100, .cmdmod = 0x0000, .source_word = 0x1111,
            .cram_index = {257}, .cram_value = {0x7C1F}, .cram_count = 1
        };
        CHECK(run_indexed_scene(&scene, &raw, pixels, &info, NULL));
        CHECK(raw == 0x0101);
        CHECK(frame_word(pixels, 0U, 0U, 0x7C1F)); /* CRAM[16*16+1] */
    }
    return 1;
}

/* Profile 12 mode-4 golden vector: bank 0x12 + dot 0xCD composes the raw surface
 * word 0x12CD and the published pixel resolves CRAM[0x2CD]. The raw surface read
 * proves the surface holds the bank word, not RGB555; the 8-read count proves one
 * 16-bit source word per dot. */
static int check_breadth_literal_pixel(void)
{
    static uint8_t pixels[FRAME_CAPACITY];
    vs_video_frame_info info;
    uint16_t raw = 0;
    uint64_t reads = 0;
    const breadth_scene scene = {
        .cmdcolr = 0x1200, .cmdmod = 0x0020, .sprite_offset = 0,
        .source_words = {0x00CD, 0x00CD, 0x00CD, 0x00CD,
                         0x00CD, 0x00CD, 0x00CD, 0x00CD},
        .source_count = 8,
        .cram_index = {0x2CD}, .cram_value = {0x7C1F}, .cram_count = 1
    };

    CHECK(run_breadth_scene(&scene, &raw, pixels, &info, &reads));
    CHECK(raw == 0x12CD); /* bank 0x12 composed with dot 0xCD */
    CHECK(reads == 8U);   /* one charged source read per 16-bit dot (8x1) */
    CHECK(info.frame_id == 1U);
    CHECK(frame_word(pixels, 0U, 0U, 0x7C1F)); /* CRAM[0x2CD] */
    CHECK(!frame_word(pixels, 0U, 0U, 0x12CD)); /* raw-word-as-RGB mutant */
    return 1;
}

/* The sprite offset register 1800E6H (bits 6-4) is admitted for profile 12 and
 * shifts the CRAM index by offset<<8 modulo 0x7FF. Offset 3 moves the golden
 * index 0x2CD to 0x5CD; a wrap case (CMDCOLR 0x1700, ECD=1, dot 0xFF, offset 1)
 * resolves (0x7FF + 0x100) & 0x7FF = 0x0FF without a fault or an out-of-bounds
 * read. */
static int check_breadth_offset(void)
{
    static uint8_t pixels[FRAME_CAPACITY];
    vs_video_frame_info info;
    uint16_t raw = 0;

    /* Offset 3: 0x2CD + 0x300 = 0x5CD. */
    {
        const breadth_scene scene = {
            .cmdcolr = 0x1200, .cmdmod = 0x0020, .sprite_offset = 0x0030,
            .source_words = {0x00CD, 0x00CD, 0x00CD, 0x00CD,
                             0x00CD, 0x00CD, 0x00CD, 0x00CD},
            .source_count = 8,
            .cram_index = {0x2CD, 0x5CD}, .cram_value = {0x001F, 0x7C1F},
            .cram_count = 2
        };
        CHECK(run_breadth_scene(&scene, &raw, pixels, &info, NULL));
        CHECK(raw == 0x12CD); /* the surface word is unchanged by the offset */
        CHECK(info.frame_id == 1U);
        CHECK(frame_word(pixels, 0U, 0U, 0x7C1F)); /* CRAM[0x5CD] */
        CHECK(!frame_word(pixels, 0U, 0U, 0x001F)); /* unshifted CRAM[0x2CD] mutant */
    }

    /* Wrap: CMDCOLR 0x1700, dot 0xFF (ECD=1), offset 1 -> 0x0FF. */
    {
        const breadth_scene scene = {
            .cmdcolr = 0x1700, .cmdmod = 0x00A0, .sprite_offset = 0x0010,
            .source_words = {0x00FF, 0x0000, 0x0000, 0x0000,
                             0x0000, 0x0000, 0x0000, 0x0000},
            .source_count = 8,
            .cram_index = {0x0FF}, .cram_value = {0x03E0}, .cram_count = 1
        };
        CHECK(run_breadth_scene(&scene, &raw, pixels, &info, NULL));
        CHECK(info.frame_id == 1U);
        CHECK(frame_word(pixels, 0U, 0U, 0x03E0)); /* CRAM[0x0FF] */
    }
    return 1;
}

/* The mode-0 alias discriminator. vdp2_cram_store_word mirrors a write below
 * 1024 into index + 1024, so CRAM[0x2CD] is written first (mirrored to
 * CRAM[0x6CD]) and CRAM[0x6CD] is then written directly, which is not mirrored
 * back down. A correct 11-bit index reads CRAM[0x6CD] = B; an MSB-ignoring
 * decoder that masked with 0x3FF would read CRAM[0x2CD] = A. The store order is
 * the whole discriminator: reversing it makes both entries agree and the case
 * vacuous. The composed surface word is (0x1600 & 0x1F00) | (0x00CD & 0xE000)
 * | 0x00CD = 0x16CD, and the index is (0x16CD & 0x7FF) + (0 << 8) = 0x6CD. */
static int check_breadth_cram_alias(void)
{
    static uint8_t pixels[FRAME_CAPACITY];
    vs_video_frame_info info;
    uint16_t raw = 0;
    const breadth_scene scene = {
        .cmdcolr = 0x1600, .cmdmod = 0x0020, .sprite_offset = 0,
        .source_words = {0x00CD, 0x00CD, 0x00CD, 0x00CD,
                         0x00CD, 0x00CD, 0x00CD, 0x00CD},
        .source_count = 8,
        /* A first (0x001F) is mirrored up; B second (0x7C1F) is above the
         * mirror boundary and overwrites only the upper entry. */
        .cram_index = {0x2CD, 0x6CD}, .cram_value = {0x001F, 0x7C1F},
        .cram_count = 2
    };

    CHECK(run_breadth_scene(&scene, &raw, pixels, &info, NULL));
    CHECK(raw == 0x16CD); /* bank 0x16 composed with dot 0xCD */
    CHECK(info.frame_id == 1U);
    CHECK(frame_word(pixels, 0U, 0U, 0x7C1F));  /* CRAM[0x6CD] = B */
    CHECK(!frame_word(pixels, 0U, 0U, 0x001F)); /* an MSB-ignoring read is A */
    return 1;
}

/* The 8-bit opacity test: dot 0x00 is transparent and dot 0x10 is opaque. The
 * inherited 4-bit test would have made 0x10 transparent, so the non-zero pixel
 * assertion catches a mutant that keeps the 4-bit mask. */
static int check_breadth_transparency(void)
{
    static uint8_t pixels[FRAME_CAPACITY];
    vs_video_frame_info info;
    uint16_t raw = 0;
    const breadth_scene scene = {
        .cmdcolr = 0x1200, .cmdmod = 0x0020, .sprite_offset = 0,
        .source_words = {0x0000, 0x0010, 0x0000, 0x0000,
                         0x0000, 0x0000, 0x0000, 0x0000},
        .source_count = 8,
        .cram_index = {0x210}, .cram_value = {0x7C1F}, .cram_count = 1
    };

    CHECK(run_breadth_scene(&scene, &raw, pixels, &info, NULL));
    CHECK(info.frame_id == 1U);
    CHECK(frame_word(pixels, 0U, 0U, 0x0000)); /* dot 0x00 transparent */
    CHECK(frame_word(pixels, 1U, 0U, 0x7C1F)); /* dot 0x10 opaque -> CRAM[0x210] */
    CHECK(!frame_word(pixels, 1U, 0U, 0x0000)); /* 4-bit-mask mutant would be 0 */
    return 1;
}

/* The 8-bit end code: under ECD=0 the first 0xFF is undrawn and the second ends
 * the row, so {1,F,2,F,3,...} draws pixels 0 and 2 and leaves 1 and 3-7 empty.
 * Under ECD=1 a 0xFF at pixel 1 draws CRAM[bank|0xFF]. */
static int check_breadth_end_code(void)
{
    static uint8_t pixels[FRAME_CAPACITY];
    vs_video_frame_info info;
    uint16_t raw = 0;

    /* ECD=0. */
    {
        const breadth_scene scene = {
            .cmdcolr = 0x1200, .cmdmod = 0x0020, .sprite_offset = 0,
            .source_words = {0x0001, 0x00FF, 0x0002, 0x00FF,
                             0x0003, 0x0003, 0x0003, 0x0003},
            .source_count = 8,
            .cram_index = {0x201, 0x202, 0x2FF},
            .cram_value = {0x001F, 0x03E0, 0x7C00}, .cram_count = 3
        };
        CHECK(run_breadth_scene(&scene, &raw, pixels, &info, NULL));
        CHECK(info.frame_id == 1U);
        CHECK(frame_word(pixels, 0U, 0U, 0x001F)); /* dot 1 -> CRAM[0x201] */
        CHECK(frame_word(pixels, 1U, 0U, 0x0000)); /* first end code undrawn */
        CHECK(frame_word(pixels, 2U, 0U, 0x03E0)); /* dot 2 -> CRAM[0x202] */
        CHECK(frame_word(pixels, 3U, 0U, 0x0000)); /* second end code ends row */
        CHECK(frame_word(pixels, 4U, 0U, 0x0000)); /* row tail skipped */
        CHECK(frame_word(pixels, 7U, 0U, 0x0000));
    }

    /* ECD=1: 0xFF draws. */
    {
        const breadth_scene scene = {
            .cmdcolr = 0x1200, .cmdmod = 0x00A0, .sprite_offset = 0,
            .source_words = {0x0001, 0x00FF, 0x0001, 0x0001,
                             0x0001, 0x0001, 0x0001, 0x0001},
            .source_count = 8,
            .cram_index = {0x201, 0x2FF},
            .cram_value = {0x001F, 0x7C00}, .cram_count = 2
        };
        CHECK(run_breadth_scene(&scene, &raw, pixels, &info, NULL));
        CHECK(info.frame_id == 1U);
        CHECK(frame_word(pixels, 0U, 0U, 0x001F));
        CHECK(frame_word(pixels, 1U, 0U, 0x7C00)); /* 0xFF drawn -> CRAM[0x2FF] */
        CHECK(frame_word(pixels, 2U, 0U, 0x001F));
    }
    return 1;
}

/* The source stride is one 16-bit word per dot, so the span is pixels*2. A
 * 128x128 sprite at VRAM 0x7C000 fits under the inherited /2 span (0x2000) but
 * its *2 span (0x8000) crosses the 0x80000 VRAM end, so the command must fault
 * GRAPHICS_RANGE at the command address. A regression to /2 would draw. The
 * per-dot read count is pinned separately by breadth_literal_pixel. */
static int check_breadth_stride(void)
{
    vs_instance *m = NULL;
    vs_advance_result r;
    uint8_t frame[FRAME_CAPACITY];
    vs_video_frame_info info;
    int ok = 0;

    begin();
    write_indexed_sprites_tuple();
    write_indexed_sprite_command(0x1200, 0x0020, 0xF800, 0x1080, 0, 0); /* 128x128 at 0x7C000 */
    write_indexed_erase_span();
    store(UINT32_C(0x05d00004), 0x0001, W_WORD); /* FETCH */
    nops(40U);
    CHECK(vs_instance_create(BREADTH, &m) == VS_OK);
    CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
    if (run_to_stop(m, &r, 64U) && r.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT &&
        r.fault_kind == VS_GUEST_FAULT_GRAPHICS_RANGE &&
        r.fault_address == UINT32_C(0x05c00000)) {
        ok = vs_instance_copy_video_frame(m, frame, FRAME_CAPACITY, &info) == VS_NOT_READY;
    }
    (void)vs_instance_destroy(&m);
    return ok;
}

/* A non-zero source CC is a GRAPHICS_COMMAND refusal at the source READ address
 * (source 0x0100 -> 0x05c00800 for pixel 0), before any pixel publishes. */
static int expect_breadth_read_fault(uint16_t spctl, uint16_t source_word)
{
    vs_instance *m = NULL;
    vs_advance_result r;
    uint8_t frame[FRAME_CAPACITY];
    vs_video_frame_info info;
    int ok = 0;

    begin();
    write_indexed_sprites_tuple();
    store(REG + 0x0e0U, spctl, W_WORD); /* SPCTL: admitted type 0/1 */
    write_indexed_sprite_command(0x1200, 0x0020, 0x0100, 0x0101, 0, 0);
    store(VDP1 + 0x800U, source_word, W_WORD);
    write_indexed_erase_span();
    store(UINT32_C(0x05d00004), 0x0001, W_WORD); /* FETCH only */
    nops(40U);
    CHECK(vs_instance_create(BREADTH, &m) == VS_OK);
    CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
    if (run_to_stop(m, &r, 64U) && r.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT &&
        r.fault_kind == VS_GUEST_FAULT_GRAPHICS_COMMAND &&
        r.fault_address == UINT32_C(0x05c00800) && r.fault_address_valid == 1) {
        ok = vs_instance_copy_video_frame(m, frame, FRAME_CAPACITY, &info) == VS_NOT_READY;
    }
    (void)vs_instance_destroy(&m);
    return ok;
}

/* One profile-12 sprites-only scene with an explicit SPCTL and PRISA for the
 * source-PR priority carrier. Returns the raw surface word and the frame. */
static int run_breadth_priority_scene(uint16_t spctl, uint16_t prisa,
                                      uint16_t source_word, uint16_t *out_raw,
                                      uint8_t *pixels, vs_video_frame_info *info)
{
    vs_instance *m = NULL;
    uint8_t raw[2];
    int ok = 0;

    begin();
    write_indexed_sprites_tuple();
    store(REG + 0x0e0U, spctl, W_WORD); /* SPCTL: admitted type 0/1 */
    store(REG + 0x0f0U, prisa, W_WORD); /* PRISA: two 3-bit fields */
    write_indexed_sprite_command(0x1200, 0x0020, 0x0100, 0x0101, 0, 0);
    for (unsigned i = 0; i < 8U; ++i)
        store(VDP1 + 0x800U + i * 2U, source_word, W_WORD);
    store(CRAM + 0x59aU, 0x7C1F, W_WORD); /* CRAM[0x2CD] */
    write_indexed_erase_span();
    drive_fetch_erase_wait();
    store(UINT32_C(0x05d00002), 0x0003, W_WORD); /* FBCR=3: trigger composition */
    nops(4U);
    CHECK(vs_instance_create(BREADTH, &m) == VS_OK);
    CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
    CHECK(advance_to_erased(m, 4000U));
    CHECK(vs_instance_read_memory(m, UINT32_C(0x05c80000), raw, 2U) == VS_OK);
    *out_raw = (uint16_t)(((uint16_t)raw[0] << 8U) | (uint16_t)raw[1]);
    CHECK(run_to_frame(m, pixels, info));
    ok = 1;
    (void)vs_instance_destroy(&m);
    return ok;
}

/* The draw runs on the FBCR=1 trigger, before the FBCR=3 composition latch, so
 * a mid-frame SPCTL write must not make the source CC refusal and the priority
 * comparator disagree. Source 0x2001 sets bit 13, which is CC2 under type 0 and
 * PR2 under type 1; PRISA 0x0300 makes the type-1 PR field 1 opaque and the
 * type-0 PR field 0 transparent. SPCTL starts at type 1 and is switched to type
 * 0 immediately after FETCH. A live decode would refuse 0x2001 as type-0 CC; a
 * live comparator would read field 0 and publish black. */
static int run_breadth_midframe_sptype(void)
{
    static uint8_t pixels[FRAME_CAPACITY];
    vs_instance *m = NULL;
    vs_video_frame_info info;
    int ok = 0;

    begin();
    write_indexed_sprites_tuple();
    store(REG + 0x0e0U, 0x0001, W_WORD); /* SPCTL: type 1 before FETCH */
    store(REG + 0x0f0U, 0x0300, W_WORD); /* PRISA: field 1 = 3, field 0 = 0 */
    write_indexed_sprite_command(0x1200, 0x0020, 0x0100, 0x0101, 0, 0);
    for (unsigned i = 0; i < 8U; ++i)
        store(VDP1 + 0x800U + i * 2U, 0x2001, W_WORD); /* bit 13: CC2 / PR2 */
    store(CRAM + 0x402U, 0x7C1F, W_WORD); /* CRAM[0x201] */
    write_indexed_erase_span();
    store(UINT32_C(0x05d00004), 0x0001, W_WORD); /* FETCH: latch type 1 */
    store(REG + 0x0e0U, 0x0000, W_WORD);          /* mid-frame SPCTL: type 0 */
    bounded_wait(40U);
    store(UINT32_C(0x05d00002), 0x0002, W_WORD); /* ERASE */
    bounded_wait(40U);
    store(UINT32_C(0x05d00002), 0x0003, W_WORD); /* FBCR=3: trigger composition */
    nops(4U);
    CHECK(vs_instance_create(BREADTH, &m) == VS_OK);
    CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
    if (run_to_frame(m, pixels, &info)) {
        ok = info.frame_id == 1U &&
             frame_word(pixels, 0U, 0U, 0x7C1F); /* latched type 1: PR field 1 */
    }
    (void)vs_instance_destroy(&m);
    return ok;
}

/* Type 0 reads CC from bits 13-11 and type 1 from bits 12-11; 0x0801 sets bit
 * 11, so both types refuse it at the READ. 0x2001 sets bit 13, which type 0
 * refuses as CC2 but type 1 carries as PR2. The dot is the low byte: 0x07CD
 * (bits 10-8 set) composes the same 0x12CD surface word and dot as 0x00CD. */
static int check_breadth_cc_refusal(void)
{
    static uint8_t pixels[FRAME_CAPACITY];
    vs_video_frame_info info;
    uint16_t raw = 0;

    CHECK(expect_breadth_read_fault(0x0000, 0x0801)); /* type 0: CC bits 13-11 */
    CHECK(expect_breadth_read_fault(0x0001, 0x0801)); /* type 1: CC bits 12-11 */
    CHECK(expect_breadth_read_fault(0x0000, 0x2001)); /* type 0: bit 13 is CC2 */
    {
        /* Type 1 admits bit 13 as PR2 and carries it into the surface word. */
        CHECK(run_breadth_priority_scene(0x0001, 0x0300, 0x2001, &raw, pixels, &info));
        CHECK(raw == 0x3201); /* source PR2 in bits 15-13, bank 0x12, dot 0x01 */
    }
    /* A mid-frame SPCTL write cannot split the decode and the comparator. */
    CHECK(run_breadth_midframe_sptype());

    {
        const breadth_scene plain = {
            .cmdcolr = 0x1200, .cmdmod = 0x0020, .sprite_offset = 0,
            .source_words = {0x00CD, 0x00CD, 0x00CD, 0x00CD,
                             0x00CD, 0x00CD, 0x00CD, 0x00CD},
            .source_count = 8,
            .cram_index = {0x2CD}, .cram_value = {0x7C1F}, .cram_count = 1
        };
        const breadth_scene high_bits = {
            .cmdcolr = 0x1200, .cmdmod = 0x0020, .sprite_offset = 0,
            .source_words = {0x07CD, 0x07CD, 0x07CD, 0x07CD,
                             0x07CD, 0x07CD, 0x07CD, 0x07CD},
            .source_count = 8,
            .cram_index = {0x2CD}, .cram_value = {0x7C1F}, .cram_count = 1
        };
        CHECK(run_breadth_scene(&plain, &raw, pixels, &info, NULL));
        CHECK(raw == 0x12CD && info.frame_id == 1U);
        CHECK(frame_word(pixels, 0U, 0U, 0x7C1F));
        CHECK(run_breadth_scene(&high_bits, &raw, pixels, &info, NULL));
        CHECK(raw == 0x12CD && info.frame_id == 1U); /* bits 10-8 ignored */
        CHECK(frame_word(pixels, 0U, 0U, 0x7C1F));
    }
    return 1;
}

/* The source PR bits select the PRISA field that drives the per-pixel priority:
 * type 1 reads PR 15-13, so 0x20CD carries PR 1. PRISA 0x0003 has field 1 = 0
 * (transparent) while field 0 = 3; PRISA 0x0300 has field 1 = 3. The bank is
 * 0x12 in both runs, so a comparator reading the bank's high bits would not
 * change between them. */
static int check_breadth_source_priority(void)
{
    static uint8_t pixels[FRAME_CAPACITY];
    vs_video_frame_info info;
    uint16_t raw = 0;

    CHECK(run_breadth_priority_scene(0x0001, 0x0003, 0x20CD, &raw, pixels, &info));
    CHECK(raw == 0x32CD); /* bank 0x12 + source PR 1 + dot 0xCD */
    CHECK(info.frame_id == 1U);
    CHECK(frame_word(pixels, 0U, 0U, 0x0000)); /* field 1 = 0: transparent */

    CHECK(run_breadth_priority_scene(0x0001, 0x0300, 0x20CD, &raw, pixels, &info));
    CHECK(raw == 0x32CD);
    CHECK(info.frame_id == 1U);
    CHECK(frame_word(pixels, 0U, 0U, 0x7C1F)); /* field 1 = 3: CRAM[0x2CD] */
    return 1;
}

/* The profile-8 tile tuple: the profile-7 tile tuple with SPCTL=0x0000. */
static void write_indexed_tile_tuple(void)
{
    store(REG + 0x000U, 0x8000, W_WORD); /* TVMD: display on */
    store(REG + 0x00eU, 0x0000, W_WORD); /* RAMCTL: mode 0 */
    store(REG + 0x010U, 0x04ef, W_WORD); /* CYCA0L: cell-mode cycle tuple */
    store(REG + 0x012U, 0xffff, W_WORD); /* CYCA0U */
    store(REG + 0x018U, 0xffff, W_WORD); /* CYCB0L */
    store(REG + 0x01aU, 0xffff, W_WORD); /* CYCB0U */
    store(REG + 0x020U, 0x0001, W_WORD); /* BGON: N0ON */
    store(REG + 0x028U, 0x0000, W_WORD); /* CHCTLA: 16-colour cell */
    store(REG + 0x030U, 0x8000, W_WORD); /* PNCN0: one word */
    store(REG + 0x03aU, 0x0000, W_WORD); /* PLSZ: 1x1 page */
    store(REG + 0x03cU, 0x0000, W_WORD); /* MPOFN */
    store(REG + 0x040U, 0x0000, W_WORD); /* MPABN0 */
    store(REG + 0x042U, 0x0000, W_WORD); /* MPCDN0 */
    store(REG + 0x070U, 128, W_WORD);    /* SCXIN0 */
    store(REG + 0x074U, 0, W_WORD);      /* SCYIN0 */
    store(REG + 0x078U, 0x0001, W_WORD); /* ZMXIN0 */
    store(REG + 0x07aU, 0x0000, W_WORD); /* ZMXDN0 */
    store(REG + 0x07cU, 0x0001, W_WORD); /* ZMYIN0 */
    store(REG + 0x07eU, 0x0000, W_WORD); /* ZMYDN0 */
    store(REG + 0x0e4U, 0x0000, W_WORD); /* CRAOFA */
    store(REG + 0x0f8U, 0x0001, W_WORD); /* PRINA */
    store(REG + 0x0e0U, 0x0000, W_WORD); /* SPCTL: profile-8 tuple */
    store(REG + 0x0f0U, 0x0002, W_WORD); /* PRISA */
    store(REG + 0x0ecU, 0x0000, W_WORD); /* CCCTL */
}

/* The profile-7 tile tuple: the inherited SPCTL=0x0020 RGB sprite tuple. */
static void write_profile7_tile_tuple(void)
{
    store(REG + 0x000U, 0x8000, W_WORD); /* TVMD */
    store(REG + 0x00eU, 0x0000, W_WORD); /* RAMCTL */
    store(REG + 0x010U, 0x04ef, W_WORD); /* CYCA0L */
    store(REG + 0x012U, 0xffff, W_WORD); /* CYCA0U */
    store(REG + 0x018U, 0xffff, W_WORD); /* CYCB0L */
    store(REG + 0x01aU, 0xffff, W_WORD); /* CYCB0U */
    store(REG + 0x020U, 0x0001, W_WORD); /* BGON: N0ON */
    store(REG + 0x028U, 0x0000, W_WORD); /* CHCTLA: tile */
    store(REG + 0x030U, 0x8000, W_WORD); /* PNCN0 */
    store(REG + 0x03aU, 0x0000, W_WORD); /* PLSZ */
    store(REG + 0x03cU, 0x0000, W_WORD); /* MPOFN */
    store(REG + 0x040U, 0x0000, W_WORD); /* MPABN0 */
    store(REG + 0x042U, 0x0000, W_WORD); /* MPCDN0 */
    store(REG + 0x070U, 128, W_WORD);    /* SCXIN0 */
    store(REG + 0x074U, 0, W_WORD);      /* SCYIN0 */
    store(REG + 0x078U, 0x0001, W_WORD); /* ZMXIN0 */
    store(REG + 0x07aU, 0x0000, W_WORD); /* ZMXDN0 */
    store(REG + 0x07cU, 0x0001, W_WORD); /* ZMYIN0 */
    store(REG + 0x07eU, 0x0000, W_WORD); /* ZMYDN0 */
    store(REG + 0x0e4U, 0x0000, W_WORD); /* CRAOFA */
    store(REG + 0x0f8U, 0x0001, W_WORD); /* PRINA */
    store(REG + 0x0e0U, 0x0020, W_WORD); /* SPCTL: profile-7 tuple */
    store(REG + 0x0f0U, 0x0002, W_WORD); /* PRISA */
    store(REG + 0x0ecU, 0x0000, W_WORD); /* CCCTL */
}

static void write_empty_command_list(void)
{
    store(VDP1, 0x8000, W_WORD); /* record 0 word 0 ends the list */
}

static void write_rgb_sprite_command(uint16_t source, uint16_t size, uint16_t x, uint16_t y)
{
    store(VDP1 + 0x04U, 0x0028, W_WORD); /* command type: polygon */
    store(VDP1 + 0x08U, source, W_WORD); /* source address / 8 */
    store(VDP1 + 0x0aU, size, W_WORD);   /* size */
    store(VDP1 + 0x0cU, x, W_WORD);
    store(VDP1 + 0x0eU, y, W_WORD);
    store(VDP1 + 0x20U, 0x8000, W_WORD); /* end of list */
}

static void write_rgb_sprite_source(uint16_t color)
{
    for (uint16_t i = 0U; i < 8U; ++i) store(VDP1 + 0x800U + i * 2U, color, W_WORD);
}

static void drive_rgb_sprite_composition(void)
{
    store(UINT32_C(0x05d00006), 0x83e0, W_WORD); /* erase fill */
    store(UINT32_C(0x05d00008), 0x0000, W_WORD); /* erase left/top */
    store(UINT32_C(0x05d0000a), 0x0200, W_WORD); /* erase right */
    store(UINT32_C(0x05d00004), 0x0001, W_WORD); /* FETCH */
    nops(60U);
    store(UINT32_C(0x05d00002), 0x0002, W_WORD); /* ERASE */
    nops(10U);
}

/* The internal marker distinguishes an opaque-black tile cell (0x8000) from a
 * transparent one (0x0000) and never reaches a published word. */
static int check_tile_marker_leak(void)
{
    static vs_vdp2 state;
    static uint8_t vram[0x40000];
    static uint8_t marked[FRAME_CAPACITY];
    static uint8_t pixels[FRAME_CAPACITY];
    vs_instance *m = NULL;
    vs_video_frame_info info;
    int ok = 0;

    vs_vdp2_reset(&state);
    memset(vram, 0, sizeof vram);
    state.cram[1] = 0x0000U; /* opaque black */
    put_be16(vram + 0x2000U, 0x0100U); /* char 0x100 dot 1 */
    put_be16(vram + 0x20U, 0x0100U);   /* PNT cell 16 */
    CHECK(vs_vdp2_tile_render_marked(&state, vram, sizeof vram, 128, 0, 1, marked) ==
          VS_GUEST_FAULT_NONE);
    CHECK(frame_word(marked, 1U, 0U, 0x8000U)); /* opaque black carries the marker */
    CHECK(frame_word(marked, 0U, 0U, 0x0000U)); /* transparent cell stays clear */

    begin();
    write_indexed_tile_tuple();
    store(CRAM + 2U, 0x0000, W_WORD);      /* CRAM[1] opaque black */
    store(VRAM + 0x2000U, 0x0100, W_WORD); /* char 0x100 dot 1 */
    store(VRAM + 0x20U, 0x0100, W_WORD);   /* PNT cell 16 */
    write_empty_command_list();
    write_indexed_erase_span();
    drive_fetch_erase_wait();
    store(UINT32_C(0x05d00002), 0x0003, W_WORD);
    nops(4U);
    CHECK(vs_instance_create(IDX, &m) == VS_OK);
    CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
    if (run_to_frame(m, pixels, &info)) {
        ok = info.frame_id == 1U && frame_word(pixels, 1U, 0U, 0x0000U);
        for (size_t i = 0; i < FRAME_CAPACITY / 2U && ok; ++i) {
            const uint16_t word =
                (uint16_t)(((uint16_t)pixels[i * 2U] << 8U) | pixels[i * 2U + 1U]);
            ok = (word & 0x8000U) == 0U;
        }
    }
    (void)vs_instance_destroy(&m);
    return ok;
}

/* Profile 7 keeps the tile_plane_contract literals: the marked render did not
 * change the unmarked profile-7 frame. */
static int check_profile7_preserved_frame(void)
{
    static uint8_t pixels[FRAME_CAPACITY];
    vs_instance *m = NULL;
    vs_video_frame_info info;
    int ok = 0;

    begin();
    write_profile7_tile_tuple();
    store(CRAM + 2U, 0x841F, W_WORD);      /* CRAM[1] -> 0x041F */
    store(VRAM + 0x2000U, 0x0100, W_WORD); /* char 0x100 dot 1 */
    store(VRAM + 0x2020U, 0x1000, W_WORD); /* char 0x101 dot 0 = 1 */
    store(VRAM + 0x20U, 0x0100, W_WORD);   /* PNT cell 16: char 0x100 */
    store(VRAM + 0x22U, 0x0101, W_WORD);   /* PNT cell 17: char 0x101 */
    write_rgb_sprite_command(0x100, 0x0101, 0, 0);
    write_rgb_sprite_source(0x801F);
    drive_rgb_sprite_composition();
    store(UINT32_C(0x05d00002), 0x0003, W_WORD);
    nops(4U);
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2_TILE, &m) == VS_OK);
    CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
    if (run_to_frame(m, pixels, &info)) {
        ok = info.frame_id == 1U &&
             frame_word(pixels, 0U, 0U, 0x001F) && /* sprite */
             frame_word(pixels, 1U, 0U, 0x001F) && /* sprite */
             frame_word(pixels, 8U, 0U, 0x041F);   /* tile */
    }
    (void)vs_instance_destroy(&m);
    return ok;
}

/* The profile-8 priority anchor: the sprite and NBG0 are both opaque at (1,0)
 * and PRISA=2 beats PRINA=1, so the sprite wins; the transparent tile at (0,0)
 * falls through to the sprite; the tile outside the 8x1 sprite shows at (8,0).
 * The raw drawing-surface read before the trigger proves the surface holds the
 * bank word 0x0011, not RGB555. This case passes on the current fixed order and
 * becomes the end-to-end anchor for the per-pixel comparator. */
static int check_indexed_priority_sprite_above(void)
{
    static uint8_t pixels[FRAME_CAPACITY];
    vs_instance *m = NULL;
    vs_video_frame_info info;
    uint8_t raw[2];
    uint16_t raw_word;
    int ok = 0;

    begin();
    write_indexed_tile_tuple();
    store(CRAM + 2U, 0x001F, W_WORD);      /* CRAM[1] tile red */
    store(CRAM + 34U, 0x03E0, W_WORD);     /* CRAM[17] sprite green */
    store(VRAM + 0x2000U, 0x0100, W_WORD); /* char 0x100 dot 1 opaque */
    store(VRAM + 0x2020U, 0x1000, W_WORD); /* char 0x101 dot 0 opaque */
    store(VRAM + 0x20U, 0x0100, W_WORD);   /* PNT cell 16: char 0x100 */
    store(VRAM + 0x22U, 0x0101, W_WORD);   /* PNT cell 17: char 0x101 */
    write_indexed_sprite_command(0x0010, 0x0000, 0x0100, 0x0101, 0, 0);
    store(VDP1 + 0x800U, 0x1111, W_WORD);  /* all 8 pixels code 1, bank 1 */
    write_indexed_erase_span();
    drive_fetch_erase_wait();
    store(UINT32_C(0x05d00002), 0x0003, W_WORD); /* trigger composition */
    nops(4U);
    CHECK(vs_instance_create(IDX, &m) == VS_OK);
    CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
    CHECK(advance_to_erased(m, 4000U));
    CHECK(vs_instance_read_memory(m, UINT32_C(0x05c80000), raw, 2U) == VS_OK);
    raw_word = (uint16_t)(((uint16_t)raw[0] << 8U) | (uint16_t)raw[1]);
    CHECK(raw_word == 0x0011); /* raw bank word, not RGB555 */
    if (run_to_frame(m, pixels, &info)) {
        ok = info.frame_id == 1U &&
             frame_word(pixels, 0U, 0U, 0x03E0) && /* transparent tile -> sprite */
             frame_word(pixels, 1U, 0U, 0x03E0) && /* two opaque: sprite wins */
             frame_word(pixels, 8U, 0U, 0x001F);   /* tile outside the sprite */
        for (size_t i = 0; i < FRAME_CAPACITY / 2U && ok; ++i) {
            const uint16_t word =
                (uint16_t)(((uint16_t)pixels[i * 2U] << 8U) | pixels[i * 2U + 1U]);
            ok = (word & 0x8000U) == 0U;
        }
    }
    (void)vs_instance_destroy(&m);
    return ok;
}

/* The pure comparator truth table: a larger 3-bit priority wins, an equal
 * priority gives the sprite the tie, a transparent layer falls through, and a
 * zero priority is transparent even when the raw opacity flag is set. */
static int check_priority_helper_truth_table(void)
{
    /* Two opaque layers: sprite priority 2 wins ties and lower NBG0 priorities. */
    CHECK(vs_vdp2_priority_sprite_wins(2U, 1, 1U, 1) == 1);
    CHECK(vs_vdp2_priority_sprite_wins(2U, 1, 2U, 1) == 1);
    CHECK(vs_vdp2_priority_sprite_wins(2U, 1, 3U, 1) == 0);
    CHECK(vs_vdp2_priority_sprite_wins(2U, 1, 4U, 1) == 0);
    CHECK(vs_vdp2_priority_sprite_wins(2U, 1, 7U, 1) == 0);
    /* A transparent sprite never wins; a transparent NBG0 falls through. */
    CHECK(vs_vdp2_priority_sprite_wins(2U, 0, 1U, 1) == 0);
    CHECK(vs_vdp2_priority_sprite_wins(2U, 1, 1U, 0) == 1);
    /* Priority 0 is transparent even when the raw opacity flag is set. The
     * both-zero case is the falsifiable control: without the sprite field-0
     * guard a visible sprite would win the 0-vs-0 comparison. */
    CHECK(vs_vdp2_priority_sprite_wins(0U, 1, 1U, 1) == 0);
    CHECK(vs_vdp2_priority_sprite_wins(2U, 1, 0U, 1) == 1);
    CHECK(vs_vdp2_priority_sprite_wins(0U, 1, 0U, 1) == 0);
    CHECK(vs_vdp2_priority_sprite_wins(2U, 0, 1U, 0) == 0);
    return 1;
}

/* The compositor falls through a transparent layer: a sprite code 0 over an
 * opaque tile publishes the tile colour, code 0 over a transparent tile
 * publishes 0x0000, and code 1 over a transparent tile publishes the sprite
 * colour. The internal bit-15 marker never reaches a published word. */
static int check_indexed_priority_transparent_fallthrough(void)
{
    static uint8_t pixels[FRAME_CAPACITY];
    vs_instance *m = NULL;
    vs_video_frame_info info;
    int ok = 0;

    begin();
    write_indexed_tile_tuple();
    store(CRAM + 2U, 0x001F, W_WORD);      /* CRAM[1] tile red */
    store(CRAM + 34U, 0x03E0, W_WORD);     /* CRAM[17] sprite green */
    store(VRAM + 0x2000U, 0x0100, W_WORD); /* char 0x100 dot 1 opaque */
    store(VRAM + 0x2020U, 0x1000, W_WORD); /* char 0x101 dot 0 opaque */
    store(VRAM + 0x20U, 0x0100, W_WORD);   /* PNT cell 16: char 0x100 */
    store(VRAM + 0x22U, 0x0101, W_WORD);   /* PNT cell 17: char 0x101 */
    write_indexed_sprite_command(0x0010, 0x0000, 0x0100, 0x0101, 0, 0);
    store(VDP1 + 0x800U, 0x0010, W_WORD);  /* x=0,1 code 0; x=2 code 1 */
    store(VDP1 + 0x802U, 0x0000, W_WORD);  /* x=3..7 code 0 */
    write_indexed_erase_span();
    drive_fetch_erase_wait();
    store(UINT32_C(0x05d00002), 0x0003, W_WORD);
    nops(4U);
    CHECK(vs_instance_create(IDX, &m) == VS_OK);
    CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
    if (run_to_frame(m, pixels, &info)) {
        ok = info.frame_id == 1U &&
             frame_word(pixels, 0U, 0U, 0x0000) && /* code 0 over transparent tile */
             frame_word(pixels, 1U, 0U, 0x001F) && /* code 0 over opaque tile */
             frame_word(pixels, 2U, 0U, 0x03E0);   /* code 1 over transparent tile */
        for (size_t i = 0; i < FRAME_CAPACITY / 2U && ok; ++i) {
            const uint16_t word =
                (uint16_t)(((uint16_t)pixels[i * 2U] << 8U) | pixels[i * 2U + 1U]);
            ok = (word & 0x8000U) == 0U;
        }
    }
    (void)vs_instance_destroy(&m);
    return ok;
}

/* The sprite tuple and CRAM[1]=red for the live-CRAM split. */
static void build_indexed_live_setup(void)
{
    write_indexed_sprites_tuple();
    store(CRAM + 2U, 0x001F, W_WORD); /* CRAM[1] red */
    write_indexed_sprite_command(0x0000, 0x0000, 0x0100, 0x0101, 0, 0);
    store(VDP1 + 0x800U, 0x1100, W_WORD); /* pixels 0,1 code 1 */
    write_indexed_erase_span();
    drive_fetch_erase_wait();
}

/* mode 0: CRAM store on the tick after the trigger (pixel 0 old, pixel 1 new).
 * mode 1: store before the trigger (both new). mode 2: store after both opaque
 * pixels are composed (both old). */
static int run_live_variant(int mode, uint8_t *pixels)
{
    vs_instance *m = NULL;
    vs_video_frame_info info;
    int ok = 0;

    begin();
    build_indexed_live_setup();
    if (mode == 0) {
        literal(0, 0x03E0);
        literal(1, CRAM + 2U);
        literal(2, UINT32_C(0x05d00002));
        literal(3, 3);
        emit(0x2231); /* MOV.W R3,@R2: FBCR=3 */
        emit(0x2101); /* MOV.W R0,@R1: CRAM[1] = green */
        emit(0x001b); /* SLEEP: composition keeps progressing while pending */
    } else if (mode == 1) {
        store(CRAM + 2U, 0x03E0, W_WORD);
        store(UINT32_C(0x05d00002), 0x0003, W_WORD);
        nops(4U);
    } else {
        store(UINT32_C(0x05d00002), 0x0003, W_WORD);
        nops(4U);
        store(CRAM + 2U, 0x03E0, W_WORD);
        nops(4U);
    }
    CHECK(vs_instance_create(IDX, &m) == VS_OK);
    CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
    if (run_to_frame(m, pixels, &info)) ok = info.frame_id == 1U;
    (void)vs_instance_destroy(&m);
    return ok;
}

/* CRAM is decoded live per composition unit: the trigger tick composes pixel 0
 * with the old entry and the next tick composes pixel 1 with the new one. */
static int check_indexed_cram_live(void)
{
    static uint8_t pixels[FRAME_CAPACITY];

    CHECK(run_live_variant(0, pixels));
    CHECK(frame_word(pixels, 0U, 0U, 0x001F)); /* old CRAM on the trigger tick */
    CHECK(frame_word(pixels, 1U, 0U, 0x03E0)); /* new CRAM on the next tick */
    CHECK(!frame_word(pixels, 0U, 0U, 0x0001)); /* raw bank word is not the pixel */

    CHECK(run_live_variant(1, pixels));
    CHECK(frame_word(pixels, 0U, 0U, 0x03E0)); /* store before: both new */
    CHECK(frame_word(pixels, 1U, 0U, 0x03E0));

    CHECK(run_live_variant(2, pixels));
    CHECK(frame_word(pixels, 0U, 0U, 0x001F)); /* store after: both old */
    CHECK(frame_word(pixels, 1U, 0U, 0x001F));
    return 1;
}

/* D-07: the tile plane is trigger-latched at FBCR=3 while the bitmap path is
 * live per composition unit. A post-trigger VRAM/CRAM write leaves the tile
 * pixel unchanged and changes the bitmap pixel. */
static int check_raster_sample_split(void)
{
    static uint8_t pixels[FRAME_CAPACITY];
    vs_instance *m = NULL;
    vs_video_frame_info info;
    int ok = 0;

    /* Tile half: the pre-render happens on the trigger tick. */
    begin();
    write_indexed_tile_tuple();
    store(CRAM + 2U, 0x841F, W_WORD);      /* CRAM[1] -> 0x041F */
    store(VRAM + 0x2000U, 0x0100, W_WORD); /* char 0x100 dot 1 */
    store(VRAM + 0x20U, 0x0100, W_WORD);   /* PNT cell 16 */
    write_empty_command_list();
    write_indexed_erase_span();
    drive_fetch_erase_wait();
    store(UINT32_C(0x05d00002), 0x0003, W_WORD); /* trigger: pre-render here */
    store(VRAM + 0x2000U, 0x0000, W_WORD);       /* post-trigger character change */
    store(CRAM + 2U, 0x03E0, W_WORD);            /* post-trigger CRAM change */
    nops(4U);
    CHECK(vs_instance_create(IDX, &m) == VS_OK);
    CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
    if (run_to_frame(m, pixels, &info)) {
        ok = info.frame_id == 1U &&
             frame_word(pixels, 1U, 0U, 0x041F) && /* latched tile colour */
             frame_word(pixels, 0U, 0U, 0x0000);
    }
    (void)vs_instance_destroy(&m);
    CHECK(ok);

    /* Bitmap half: each composition unit samples live VDP2 VRAM. */
    begin();
    write_indexed_bitmap_tuple();
    store(VRAM + 0x000U, 0x001F, W_WORD); /* pixel 0 */
    store(VRAM + 200U, 0x001F, W_WORD);   /* pixel 100 */
    write_empty_command_list();
    write_indexed_erase_span();
    drive_fetch_erase_wait();
    store(UINT32_C(0x05d00002), 0x0003, W_WORD); /* trigger: pixel 0 composed */
    store(VRAM + 200U, 0x03E0, W_WORD);          /* post-trigger live change */
    nops(4U);
    m = NULL;
    CHECK(vs_instance_create(IDX, &m) == VS_OK);
    CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
    if (run_to_frame(m, pixels, &info)) {
        ok = info.frame_id == 1U &&
             frame_word(pixels, 0U, 0U, 0x001F) &&  /* composed on the trigger tick */
             frame_word(pixels, 100U, 0U, 0x03E0); /* composed after the store */
    }
    (void)vs_instance_destroy(&m);
    return ok;
}

/* Build a profile-8 tile+sprite scene with one opaque tile cell at screen x=0
 * (SCX=128 maps screen x=0 to cell 16, dot 0) and an opaque 8x1 sprite at (0,0)
 * with CMDCOLR 0x0010 (bank 1) and code 1. The caller supplies the PRINA
 * override stored after the tuple, the tile character word and both colours.
 * Returns 1 when the frame publishes with no fault. */
static int run_indexed_tile_priority(uint16_t prina, uint16_t tile_char_word,
                                     uint16_t source_word, uint16_t cram_tile,
                                     uint16_t cram_sprite, uint8_t *pixels,
                                     vs_video_frame_info *info)
{
    vs_instance *m = NULL;
    int ok = 0;

    begin();
    write_indexed_tile_tuple();
    store(CRAM + 2U, cram_tile, W_WORD);    /* CRAM[1] tile colour */
    store(CRAM + 34U, cram_sprite, W_WORD); /* CRAM[17] sprite colour */
    store(VRAM + 0x2000U, tile_char_word, W_WORD); /* char 0x100 */
    store(VRAM + 0x20U, 0x0100, W_WORD);           /* PNT cell 16 */
    write_indexed_sprite_command(0x0010, 0x0000, 0x0100, 0x0101, 0, 0);
    store(VDP1 + 0x800U, source_word, W_WORD);
    store(VDP1 + 0x802U, 0x0000, W_WORD);
    write_indexed_erase_span();
    drive_fetch_erase_wait();
    store(REG + 0x0f8U, prina, W_WORD); /* override PRINA after the tuple */
    store(UINT32_C(0x05d00002), 0x0003, W_WORD); /* trigger composition */
    nops(4U);
    CHECK(vs_instance_create(IDX, &m) == VS_OK);
    CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
    if (run_to_frame(m, pixels, info)) ok = 1;
    (void)vs_instance_destroy(&m);
    return ok;
}

/* PRINA 0-7 is admitted for profile 8. The tile and the sprite are both opaque
 * at (0,0); sprite priority PRISA=2 wins PRINA 0-2 and loses PRINA 3-7. */
static int check_indexed_priority_admission_sweep(void)
{
    static uint8_t pixels[FRAME_CAPACITY];
    vs_video_frame_info info;

    for (uint16_t prina = 0U; prina <= 7U; ++prina) {
        CHECK(run_indexed_tile_priority(prina, 0x1000U, 0x1111U, 0x001F, 0x03E0,
                                        pixels, &info));
        CHECK(info.frame_id == 1U);
        if (prina <= 2U) {
            CHECK(frame_word(pixels, 0U, 0U, 0x03E0)); /* sprite green */
        } else {
            CHECK(frame_word(pixels, 0U, 0U, 0x001F)); /* tile red */
        }
    }
    return 1;
}

/* The inherited bitmap tuple admits PRINA 0-7 too. PRINA=0 makes the always-
 * opaque bitmap NBG0 transparent, so the sprite wins; PRINA=7 beats sprite
 * priority 2, so the bitmap pixel wins. */
static int run_indexed_bitmap_priority(uint16_t prina, uint8_t *pixels,
                                       vs_video_frame_info *info)
{
    vs_instance *m = NULL;
    int ok = 0;

    begin();
    write_indexed_bitmap_tuple();
    store(VRAM + 0x000U, 0x001F, W_WORD); /* bitmap pixel for screen (0,0) */
    store(CRAM + 34U, 0x03E0, W_WORD);    /* CRAM[17] sprite green */
    write_indexed_sprite_command(0x0010, 0x0000, 0x0100, 0x0101, 0, 0);
    store(VDP1 + 0x800U, 0x1111, W_WORD);
    write_indexed_erase_span();
    drive_fetch_erase_wait();
    store(REG + 0x0f8U, prina, W_WORD); /* override PRINA after the tuple */
    store(UINT32_C(0x05d00002), 0x0003, W_WORD);
    nops(4U);
    CHECK(vs_instance_create(IDX, &m) == VS_OK);
    CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
    if (run_to_frame(m, pixels, info)) ok = 1;
    (void)vs_instance_destroy(&m);
    return ok;
}

static int check_indexed_priority_bitmap_admission(void)
{
    static uint8_t pixels[FRAME_CAPACITY];
    vs_video_frame_info info;

    CHECK(run_indexed_bitmap_priority(0U, pixels, &info));
    CHECK(info.frame_id == 1U);
    CHECK(frame_word(pixels, 0U, 0U, 0x03E0)); /* zero priority: sprite wins */

    CHECK(run_indexed_bitmap_priority(7U, pixels, &info));
    CHECK(info.frame_id == 1U);
    CHECK(frame_word(pixels, 0U, 0U, 0x001F)); /* priority 7 bitmap wins */
    return 1;
}

/* A PRISA or reserved-PRINA override must fault GRAPHICS_CONFIGURATION at the
 * FBCR=3 trigger, leave the job ERASED and publish no frame. */
static int expect_priority_fault(uint16_t offset, uint16_t value)
{
    vs_instance *m = NULL;
    vs_advance_result r;
    vs_graphics_work_info work;
    uint8_t frame[FRAME_CAPACITY];
    vs_video_frame_info info;
    int ok = 0;

    begin();
    write_indexed_tile_tuple();
    store(CRAM + 2U, 0x001F, W_WORD);
    store(VRAM + 0x2000U, 0x1000, W_WORD);
    store(VRAM + 0x20U, 0x0100, W_WORD);
    write_indexed_sprite_command(0x0010, 0x0000, 0x0100, 0x0101, 0, 0);
    store(VDP1 + 0x800U, 0x1111, W_WORD);
    write_indexed_erase_span();
    drive_fetch_erase_wait();
    store(REG + offset, value, W_WORD);          /* invalid priority override */
    store(UINT32_C(0x05d00002), 0x0003, W_WORD); /* trigger: refused */
    nops(40U);
    CHECK(vs_instance_create(IDX, &m) == VS_OK);
    CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
    if (run_to_stop(m, &r, 64U) && r.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT &&
        r.fault_kind == VS_GUEST_FAULT_GRAPHICS_CONFIGURATION &&
        r.fault_address == UINT32_C(0x05d00002) &&
        vs_instance_graphics_work_get(m, &work) == VS_OK &&
        work.job == VS_GRAPHICS_JOB_ERASED) {
        ok = vs_instance_copy_video_frame(m, frame, FRAME_CAPACITY, &info) == VS_NOT_READY;
    }
    (void)vs_instance_destroy(&m);
    return ok;
}

static int check_indexed_priority_prisa_fault(void)
{
    return expect_priority_fault(0x0f0U, 0x0003U); /* PRISA != 2 */
}

static int check_indexed_priority_reserved_prina_fault(void)
{
    return expect_priority_fault(0x0f8U, 0x0010U); /* reserved PRINA nibble */
}

/* A sprites-only composition (BGON=0) has no NBG0 tuple, but the profile-8
 * reserved-PRINA refusal must still apply: a reserved higher nibble faults
 * GRAPHICS_CONFIGURATION at the trigger instead of being masked to priority 0. */
static int check_indexed_sprites_only_reserved_prina_fault(void)
{
    vs_instance *m = NULL;
    vs_advance_result r;
    vs_graphics_work_info work;
    uint8_t frame[FRAME_CAPACITY];
    vs_video_frame_info info;
    int ok = 0;

    begin();
    write_indexed_sprites_tuple(); /* BGON=0: sprites only */
    write_indexed_sprite_command(0x0010, 0x0000, 0x0100, 0x0101, 0, 0);
    store(VDP1 + 0x800U, 0x1111, W_WORD);
    write_indexed_erase_span();
    drive_fetch_erase_wait();
    store(REG + 0x0f8U, 0x0010U, W_WORD);        /* reserved PRINA nibble */
    store(UINT32_C(0x05d00002), 0x0003, W_WORD); /* trigger: refused */
    nops(40U);
    CHECK(vs_instance_create(IDX, &m) == VS_OK);
    CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
    if (run_to_stop(m, &r, 64U) && r.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT &&
        r.fault_kind == VS_GUEST_FAULT_GRAPHICS_CONFIGURATION &&
        r.fault_address == UINT32_C(0x05d00002) &&
        vs_instance_graphics_work_get(m, &work) == VS_OK &&
        work.job == VS_GRAPHICS_JOB_ERASED) {
        ok = vs_instance_copy_video_frame(m, frame, FRAME_CAPACITY, &info) == VS_NOT_READY;
    }
    (void)vs_instance_destroy(&m);
    return ok;
}

/* The fixed literal scene shared by PRINA 0/1/2/3: SCX=128 and BGON=1; tile
 * character 0x100 word 0x1203 makes cell dots 0..3 = 1,2,0,3; PNT cell 16
 * selects it; CRAM[1]=0x0000 (opaque black), CRAM[2]=0x001F (red) and
 * CRAM[3]=0x03E0 (green). The 8x1 sprite at (0,0) has CMDCOLR 0x0010 (bank 1),
 * source words 0x1011/0x0000 so codes at x=0..3 are 1,0,1,1, and
 * CRAM[17]=0x7C00 (blue). Only PRINA changes between the four fresh instances. */
static int run_indexed_priority_literal(uint16_t prina, uint8_t *pixels,
                                        vs_video_frame_info *info)
{
    vs_instance *m = NULL;
    int ok = 0;

    begin();
    write_indexed_tile_tuple();
    store(CRAM + 2U, 0x0000, W_WORD);  /* CRAM[1] opaque black */
    store(CRAM + 4U, 0x001F, W_WORD);  /* CRAM[2] red */
    store(CRAM + 6U, 0x03E0, W_WORD);  /* CRAM[3] green */
    store(CRAM + 34U, 0x7C00, W_WORD); /* CRAM[17] blue */
    store(VRAM + 0x2000U, 0x1203, W_WORD); /* char 0x100 dots 0..3 = 1,2,0,3 */
    store(VRAM + 0x20U, 0x0100, W_WORD);   /* PNT cell 16 */
    write_indexed_sprite_command(0x0010, 0x0000, 0x0100, 0x0101, 0, 0);
    store(VDP1 + 0x800U, 0x1011, W_WORD); /* x=0..3 codes 1,0,1,1 */
    store(VDP1 + 0x802U, 0x0000, W_WORD); /* x=4..7 transparent */
    write_indexed_erase_span();
    drive_fetch_erase_wait();
    store(REG + 0x0f8U, prina, W_WORD); /* override PRINA after the tuple */
    store(UINT32_C(0x05d00002), 0x0003, W_WORD);
    nops(4U);
    CHECK(vs_instance_create(IDX, &m) == VS_OK);
    CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
    if (run_to_frame(m, pixels, info)) ok = 1;
    (void)vs_instance_destroy(&m);
    return ok;
}

static int frame_has_bit15_clear(const uint8_t *pixels)
{
    for (size_t i = 0; i < FRAME_CAPACITY / 2U; ++i) {
        const uint16_t word =
            (uint16_t)(((uint16_t)pixels[i * 2U] << 8U) | pixels[i * 2U + 1U]);
        if ((word & 0x8000U) != 0U) return 0;
    }
    return 1;
}

/* Four frames at identical coordinates: the only changing input is PRINA. The
 * PRINA=3 row owns the opaque-black case at x=0 and the transparent fall-through
 * at x=2; PRINA=2 pins the tie to the sprite, PRINA=1 pins sprite-above and
 * PRINA=0 pins NBG0 transparency. */
static int check_indexed_priority_literals(void)
{
    static uint8_t pixels[FRAME_CAPACITY];
    vs_video_frame_info info;

    /* PRINA=0: NBG0 transparent. The transparent sprite code at x=1 over the
     * opaque tile cell publishes 0x0000. */
    CHECK(run_indexed_priority_literal(0U, pixels, &info));
    CHECK(info.frame_id == 1U);
    CHECK(frame_word(pixels, 0U, 0U, 0x7C00));
    CHECK(frame_word(pixels, 1U, 0U, 0x0000));
    CHECK(frame_word(pixels, 2U, 0U, 0x7C00));
    CHECK(frame_word(pixels, 3U, 0U, 0x7C00));
    CHECK(frame_has_bit15_clear(pixels));

    /* PRINA=1: sprite above NBG0. */
    CHECK(run_indexed_priority_literal(1U, pixels, &info));
    CHECK(info.frame_id == 1U);
    CHECK(frame_word(pixels, 0U, 0U, 0x7C00));
    CHECK(frame_word(pixels, 1U, 0U, 0x001F));
    CHECK(frame_word(pixels, 2U, 0U, 0x7C00));
    CHECK(frame_word(pixels, 3U, 0U, 0x7C00));
    CHECK(frame_has_bit15_clear(pixels));

    /* PRINA=2: a tie the sprite wins. */
    CHECK(run_indexed_priority_literal(2U, pixels, &info));
    CHECK(info.frame_id == 1U);
    CHECK(frame_word(pixels, 0U, 0U, 0x7C00));
    CHECK(frame_word(pixels, 1U, 0U, 0x001F));
    CHECK(frame_word(pixels, 2U, 0U, 0x7C00));
    CHECK(frame_word(pixels, 3U, 0U, 0x7C00));
    CHECK(frame_has_bit15_clear(pixels));

    /* PRINA=3: NBG0 above. The opaque-black tile beats the opaque blue sprite
     * at x=0, and the transparent tile falls through to the sprite at x=2. */
    CHECK(run_indexed_priority_literal(3U, pixels, &info));
    CHECK(info.frame_id == 1U);
    CHECK(frame_word(pixels, 0U, 0U, 0x0000));
    CHECK(frame_word(pixels, 1U, 0U, 0x001F));
    CHECK(frame_word(pixels, 2U, 0U, 0x7C00));
    CHECK(frame_word(pixels, 3U, 0U, 0x03E0));
    CHECK(frame_has_bit15_clear(pixels));
    return 1;
}

/* A PRINA write after the composition trigger must not change the remaining
 * pixels: the admitted word is latched at the trigger. This is the PRINA=3
 * literal row (tile above sprite at x=3), then PRINA=1 is stored mid-
 * composition. x=3 must stay the tile green, not switch to the sprite blue. */
static int check_indexed_priority_midcomposition_prina(void)
{
    static uint8_t pixels[FRAME_CAPACITY];
    vs_video_frame_info info;
    vs_instance *m = NULL;
    int ok = 0;

    begin();
    write_indexed_tile_tuple();
    store(CRAM + 2U, 0x0000, W_WORD);  /* CRAM[1] opaque black */
    store(CRAM + 4U, 0x001F, W_WORD);  /* CRAM[2] red */
    store(CRAM + 6U, 0x03E0, W_WORD);  /* CRAM[3] green */
    store(CRAM + 34U, 0x7C00, W_WORD); /* CRAM[17] blue */
    store(VRAM + 0x2000U, 0x1203, W_WORD); /* char 0x100 dots 0..3 = 1,2,0,3 */
    store(VRAM + 0x20U, 0x0100, W_WORD);   /* PNT cell 16 */
    write_indexed_sprite_command(0x0010, 0x0000, 0x0100, 0x0101, 0, 0);
    store(VDP1 + 0x800U, 0x1011, W_WORD); /* x=0..3 codes 1,0,1,1 */
    store(VDP1 + 0x802U, 0x0000, W_WORD); /* x=4..7 transparent */
    write_indexed_erase_span();
    drive_fetch_erase_wait();
    store(REG + 0x0f8U, 0x0003U, W_WORD);        /* admitted PRINA, latched */
    store(UINT32_C(0x05d00002), 0x0003, W_WORD); /* trigger composition */
    store(REG + 0x0f8U, 0x0001U, W_WORD);        /* mid-composition write */
    nops(4U);
    CHECK(vs_instance_create(IDX, &m) == VS_OK);
    CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
    if (run_to_frame(m, pixels, &info)) {
        CHECK(info.frame_id == 1U);
        CHECK(frame_word(pixels, 0U, 0U, 0x0000)); /* tile opaque black above sprite */
        CHECK(frame_word(pixels, 1U, 0U, 0x001F)); /* transparent sprite: tile red */
        CHECK(frame_word(pixels, 2U, 0U, 0x7C00)); /* transparent tile: sprite blue */
        CHECK(frame_word(pixels, 3U, 0U, 0x03E0)); /* latched PRINA=3: tile green */
        ok = 1;
    }
    (void)vs_instance_destroy(&m);
    return ok;
}

/* Profile-11 dual-plane tuple: RAMCTL unsplit, the candidate NBG1 cycle codes
 * (CYCA0L 0x0415 / CYCA0U 0xEFFF), BGON N0ON+N1ON, both one-word PNTs, MPABN1
 * map 1 (0x2000) with MPOFN 0, zoom 1.0 on both planes and PRINA 0x0101. */
static void write_nbg1_dual_plane_tuple(void)
{
    store(REG + 0x000U, 0x8000, W_WORD); /* TVMD: display on */
    store(REG + 0x00eU, 0x0000, W_WORD); /* RAMCTL: unsplit A/B */
    store(REG + 0x010U, 0x0415, W_WORD); /* CYCA0L: NBG0 PN/CG, NBG1 PN/CG */
    store(REG + 0x012U, 0xefff, W_WORD); /* CYCA0U */
    store(REG + 0x018U, 0xffff, W_WORD); /* CYCB0L */
    store(REG + 0x01aU, 0xffff, W_WORD); /* CYCB0U */
    store(REG + 0x020U, 0x0003, W_WORD); /* BGON: N0ON + N1ON */
    store(REG + 0x028U, 0x0000, W_WORD); /* CHCTLA: 16-colour cell, 1x1 */
    store(REG + 0x030U, 0x8000, W_WORD); /* PNCN0: one word */
    store(REG + 0x032U, 0x8000, W_WORD); /* PNCN1: one word */
    store(REG + 0x03aU, 0x0000, W_WORD); /* PLSZ: 1x1 page */
    store(REG + 0x03cU, 0x0000, W_WORD); /* MPOFN */
    store(REG + 0x040U, 0x0000, W_WORD); /* MPABN0: plane A map 0 */
    store(REG + 0x042U, 0x0000, W_WORD); /* MPCDN0 */
    store(REG + 0x044U, 0x0001, W_WORD); /* MPABN1: plane A map 1 (0x2000) */
    store(REG + 0x046U, 0x0000, W_WORD); /* MPCDN1 */
    store(REG + 0x070U, 0x0000, W_WORD); /* SCXIN0 */
    store(REG + 0x074U, 0x0000, W_WORD); /* SCYIN0 */
    store(REG + 0x078U, 0x0001, W_WORD); /* ZMXIN0 */
    store(REG + 0x07aU, 0x0000, W_WORD); /* ZMXDN0 */
    store(REG + 0x07cU, 0x0001, W_WORD); /* ZMYIN0 */
    store(REG + 0x07eU, 0x0000, W_WORD); /* ZMYDN0 */
    store(REG + 0x080U, 0x0000, W_WORD); /* SCXIN1 */
    store(REG + 0x082U, 0x0000, W_WORD); /* SCXDN1 */
    store(REG + 0x084U, 0x0000, W_WORD); /* SCYIN1 */
    store(REG + 0x086U, 0x0000, W_WORD); /* SCYDN1 */
    store(REG + 0x088U, 0x0001, W_WORD); /* ZMXIN1 */
    store(REG + 0x08aU, 0x0000, W_WORD); /* ZMXDN1 */
    store(REG + 0x08cU, 0x0001, W_WORD); /* ZMYIN1 */
    store(REG + 0x08eU, 0x0000, W_WORD); /* ZMYDN1 */
    store(REG + 0x0e4U, 0x0000, W_WORD); /* CRAOFA */
    store(REG + 0x0f8U, 0x0101, W_WORD); /* PRINA: NBG1=1, NBG0=1 */
    store(REG + 0x0e0U, 0x0000, W_WORD); /* SPCTL: SPTYPE 0 */
    store(REG + 0x0f0U, 0x0002, W_WORD); /* PRISA */
    store(REG + 0x0ecU, 0x0000, W_WORD); /* CCCTL */
}

/* Drive the dual-plane scene to ERASED without triggering composition. The
 * NBG0 cell 0 (map 0) uses character 0x200 (dots 0..3 = 1,2,0,3); the NBG1 cell
 * 0 (map 1, 0x2000) uses character 0x201 palette 1 (dots 0..3 = 0,2,2,0). The
 * 8x1 sprite is transparent, so only the two planes compete. */
static void arm_nbg1_dual_plane(void)
{
    begin();
    write_nbg1_dual_plane_tuple();
    store(CRAM + 2U, 0x001F, W_WORD);  /* CRAM[1] red */
    store(CRAM + 4U, 0x03E0, W_WORD);  /* CRAM[2] green */
    store(CRAM + 6U, 0x7C00, W_WORD);  /* CRAM[3] blue */
    store(CRAM + 36U, 0x03FF, W_WORD); /* CRAM[18] cyan: NBG1 palette 1 code 2 */
    store(VRAM + 0x4000U, 0x1203, W_WORD); /* char 0x200 dots 0..3 = 1,2,0,3 */
    store(VRAM + 0x4020U, 0x0220, W_WORD); /* char 0x201 dots 0..3 = 0,2,2,0 */
    store(VRAM + 0x00U, 0x0200, W_WORD);   /* NBG0 PNT cell 0: char 0x200 */
    store(VRAM + 0x2000U, 0x1201, W_WORD); /* NBG1 PNT cell 0: palette 1, char 0x201 */
    write_indexed_sprite_command(0x0010, 0x0000, 0x0100, 0x0101, 0, 0);
    store(VDP1 + 0x800U, 0x0000, W_WORD); /* transparent sprite codes */
    write_indexed_erase_span();
    drive_fetch_erase_wait();
}

/* Run one dual-plane frame; prina and the four scroll words are stored after the
 * tuple so the caller varies exactly one input. */
static int run_nbg1_dual_plane_frame(uint16_t prina, uint16_t scxin0, uint16_t scxin1,
                                     uint16_t scxdn1, uint16_t scydn1,
                                     uint8_t *pixels, vs_video_frame_info *info)
{
    vs_instance *m = NULL;
    int ok = 0;

    arm_nbg1_dual_plane();
    store(REG + 0x0f8U, prina, W_WORD);  /* override PRINA after the tuple */
    store(REG + 0x070U, scxin0, W_WORD); /* SCXIN0 */
    store(REG + 0x080U, scxin1, W_WORD); /* SCXIN1 */
    store(REG + 0x082U, scxdn1, W_WORD); /* SCXDN1 */
    store(REG + 0x086U, scydn1, W_WORD); /* SCYDN1 */
    store(UINT32_C(0x05d00002), 0x0003, W_WORD); /* trigger composition */
    nops(4U);
    CHECK(vs_instance_create(NBG1, &m) == VS_OK);
    CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
    if (run_to_frame(m, pixels, info)) ok = 1;
    (void)vs_instance_destroy(&m);
    return ok;
}

/* The dual-plane map-base frame: MPABN1 map 3 places the NBG1 PNT at 0x6000
 * (3 * 0x2000), so the plane reads palette 2 character 0x202 (CRAM[35]) while
 * NBG0's map 0 still reads character 0x200 at 0x0000. Only the map base moves. */
static int run_nbg1_map_base_frame(uint8_t *pixels, vs_video_frame_info *info)
{
    vs_instance *m = NULL;
    int ok = 0;

    begin();
    write_nbg1_dual_plane_tuple();
    store(REG + 0x044U, 0x0003, W_WORD);   /* MPABN1: plane A map 3 (0x6000) */
    store(CRAM + 2U, 0x001F, W_WORD);      /* CRAM[1] red */
    store(CRAM + 4U, 0x03E0, W_WORD);      /* CRAM[2] green */
    store(CRAM + 6U, 0x7C00, W_WORD);      /* CRAM[3] blue */
    store(CRAM + 70U, 0x7C1F, W_WORD);     /* CRAM[35] magenta: palette 2 code 3 */
    store(VRAM + 0x4000U, 0x1203, W_WORD); /* char 0x200 dots 0..3 = 1,2,0,3 */
    store(VRAM + 0x4040U, 0x3333, W_WORD); /* char 0x202 dot 3 everywhere */
    store(VRAM + 0x00U, 0x0200, W_WORD);   /* NBG0 PNT cell 0: char 0x200 */
    store(VRAM + 0x6000U, 0x2202, W_WORD); /* NBG1 map-3 PNT: palette 2, char 0x202 */
    write_indexed_sprite_command(0x0010, 0x0000, 0x0100, 0x0101, 0, 0);
    store(VDP1 + 0x800U, 0x0000, W_WORD); /* transparent sprite codes */
    write_indexed_erase_span();
    drive_fetch_erase_wait();
    store(UINT32_C(0x05d00002), 0x0003, W_WORD); /* trigger composition */
    nops(4U);
    CHECK(vs_instance_create(NBG1, &m) == VS_OK);
    CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
    if (run_to_frame(m, pixels, info)) ok = 1;
    (void)vs_instance_destroy(&m);
    return ok;
}

/* Profile-11 scroll-source row: the NBG1 plane has content only in plane cell 1
 * (PNT at 0x2002, character 0x201 palette 1 with dot 2 everywhere). With
 * SCXIN1=0 output x=2 reads plane dot 2 (NBG1 cell 0, transparent); with
 * SCXIN1=8 it reads plane dot 10 (NBG1 cell 1, opaque). SCXIN0 stays 0, so a
 * pre-render that read NBG0's 0x070/0x074 instead of NBG1's 0x080/0x084 would
 * show no shift. */
static int run_nbg1_scroll_frame(uint16_t scxin0, uint16_t scxin1, uint16_t scxdn1,
                                 uint16_t scydn1, uint8_t *pixels, vs_video_frame_info *info)
{
    vs_instance *m = NULL;
    int ok = 0;

    begin();
    write_nbg1_dual_plane_tuple();
    store(CRAM + 2U, 0x001F, W_WORD);      /* CRAM[1] red */
    store(CRAM + 4U, 0x03E0, W_WORD);      /* CRAM[2] green */
    store(CRAM + 6U, 0x7C00, W_WORD);      /* CRAM[3] blue */
    store(CRAM + 36U, 0x03FF, W_WORD);     /* CRAM[18] cyan */
    store(VRAM + 0x4000U, 0x1203, W_WORD); /* char 0x200 dots 0..3 = 1,2,0,3 */
    store(VRAM + 0x4020U, 0x2222, W_WORD); /* char 0x201 dot 2 everywhere */
    store(VRAM + 0x00U, 0x0200, W_WORD);   /* NBG0 PNT cell 0 */
    store(VRAM + 0x2002U, 0x1201, W_WORD); /* NBG1 PNT cell 1 only */
    write_indexed_sprite_command(0x0010, 0x0000, 0x0100, 0x0101, 0, 0);
    store(VDP1 + 0x800U, 0x0000, W_WORD);
    write_indexed_erase_span();
    drive_fetch_erase_wait();
    store(REG + 0x070U, scxin0, W_WORD);
    store(REG + 0x080U, scxin1, W_WORD);
    store(REG + 0x082U, scxdn1, W_WORD);
    store(REG + 0x086U, scydn1, W_WORD);
    store(UINT32_C(0x05d00002), 0x0003, W_WORD);
    nops(4U);
    CHECK(vs_instance_create(NBG1, &m) == VS_OK);
    CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
    if (run_to_frame(m, pixels, info)) ok = 1;
    (void)vs_instance_destroy(&m);
    return ok;
}

/* The dual-plane literal frame: an NBG1 pixel from map 0x2000 whose colour is
 * distinct from NBG0, the PRINA field split (bits 10-8 NBG1, 2-0 NBG0) and the
 * pinned tie order. Coordinates (0..3, 0): NBG0 codes 1,2,0,3 and NBG1 codes
 * 0,2,2,0, so x=2 is NBG1-only and x=1 is opaque on both planes. */
static int check_nbg1_dual_plane_literal(void)
{
    static uint8_t pixels[FRAME_CAPACITY];
    vs_video_frame_info info;

    /* PRINA 0x0101: equal priority; the tie order gives NBG0 the overlap. */
    CHECK(run_nbg1_dual_plane_frame(0x0101U, 0U, 0U, 0U, 0U, pixels, &info));
    CHECK(info.frame_id == 1U);
    CHECK(frame_word(pixels, 0U, 0U, 0x001F)); /* NBG0 red */
    CHECK(frame_word(pixels, 1U, 0U, 0x03E0)); /* both opaque: NBG0 wins the tie */
    CHECK(frame_word(pixels, 2U, 0U, 0x03FF)); /* NBG1 only: cyan from map 0x2000 */
    CHECK(frame_word(pixels, 3U, 0U, 0x7C00)); /* NBG0 blue */
    CHECK(frame_word(pixels, 4U, 0U, 0x0000));
    CHECK(!frame_word(pixels, 2U, 0U, 0x001F)); /* the NBG1 colour is distinct */
    CHECK(frame_has_bit15_clear(pixels));

    /* PRINA 0x0201: the NBG1 field (bits 10-8) is higher, so NBG1 wins the
     * overlap at x=1 while the NBG0-only pixels are unchanged. */
    CHECK(run_nbg1_dual_plane_frame(0x0201U, 0U, 0U, 0U, 0U, pixels, &info));
    CHECK(info.frame_id == 1U);
    CHECK(frame_word(pixels, 0U, 0U, 0x001F));
    CHECK(frame_word(pixels, 1U, 0U, 0x03FF)); /* NBG1 priority 2 beats NBG0 1 */
    CHECK(frame_word(pixels, 2U, 0U, 0x03FF));
    CHECK(frame_word(pixels, 3U, 0U, 0x7C00));

    /* PRINA 0x0001: the NBG1 priority is 0, so the plane is transparent and the
     * pick reduces to the two-layer result (x=2 is empty). */
    CHECK(run_nbg1_dual_plane_frame(0x0001U, 0U, 0U, 0U, 0U, pixels, &info));
    CHECK(info.frame_id == 1U);
    CHECK(frame_word(pixels, 1U, 0U, 0x03E0));
    CHECK(frame_word(pixels, 2U, 0U, 0x0000)); /* zero NBG1 priority: transparent */
    return 1;
}

/* The map base owns the NBG1 PNT address: MPABN1 map 3 moves the PNT to 0x6000,
 * so x=2 shows the map-3 magenta (CRAM[35]) instead of the map-1 cyan, and the
 * NBG0 map-0 red at x=0 is unchanged. */
static int check_nbg1_map_base(void)
{
    static uint8_t pixels[FRAME_CAPACITY];
    vs_video_frame_info info;

    CHECK(run_nbg1_map_base_frame(pixels, &info));
    CHECK(info.frame_id == 1U);
    CHECK(frame_word(pixels, 0U, 0U, 0x001F)); /* NBG0 map 0 red */
    CHECK(frame_word(pixels, 2U, 0U, 0x7C1F)); /* NBG1 map 3 magenta */
    CHECK(frame_has_bit15_clear(pixels));
    return 1;
}

/* BGON 0x0002 is N1ON only: the N0ON-off background path. The NBG1 plane still
 * composes from its own PNT base while the NBG0 tile background is off, so a
 * transparent NBG1 dot falls through to black rather than to the NBG0 cell. */
static int run_nbg1_n1on_only_frame(uint8_t *pixels, vs_video_frame_info *info)
{
    vs_instance *m = NULL;
    int ok = 0;

    arm_nbg1_dual_plane();
    store(REG + 0x020U, 0x0002, W_WORD); /* BGON: N1ON only (N0ON off) */
    store(UINT32_C(0x05d00002), 0x0003, W_WORD); /* trigger composition */
    nops(4U);
    CHECK(vs_instance_create(NBG1, &m) == VS_OK);
    CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
    if (run_to_frame(m, pixels, info)) ok = 1;
    (void)vs_instance_destroy(&m);
    return ok;
}

/* With BGON 0x0002 the NBG0 background is off (graphics_background == 0), so the
 * NBG0 red/blue cells at x=0/3 never compose and the NBG1 cyan at x=1/2 wins
 * even where NBG0 would otherwise be opaque. */
static int check_nbg1_n1on_only(void)
{
    static uint8_t pixels[FRAME_CAPACITY];
    vs_video_frame_info info;

    CHECK(run_nbg1_n1on_only_frame(pixels, &info));
    CHECK(info.frame_id == 1U);
    CHECK(frame_word(pixels, 0U, 0U, 0x0000)); /* N0ON off: no NBG0 red */
    CHECK(frame_word(pixels, 1U, 0U, 0x03FF)); /* NBG1 cyan over the off NBG0 */
    CHECK(frame_word(pixels, 2U, 0U, 0x03FF)); /* NBG1-only pixel unchanged */
    CHECK(frame_word(pixels, 3U, 0U, 0x0000)); /* N0ON off: no NBG0 blue */
    CHECK(frame_has_bit15_clear(pixels));
    return 1;
}

/* The dual-plane scene with an opaque 8x1 sprite at (0,0) and PRISA priority 2;
 * the source codes are all 1, so CRAM[17] is the sprite colour. */
static int run_nbg1_sprite_priority_frame(uint16_t prina, uint8_t *pixels,
                                          vs_video_frame_info *info)
{
    vs_instance *m = NULL;
    int ok = 0;

    begin();
    write_nbg1_dual_plane_tuple();
    store(CRAM + 2U, 0x001F, W_WORD);   /* CRAM[1] red */
    store(CRAM + 4U, 0x03E0, W_WORD);   /* CRAM[2] green */
    store(CRAM + 6U, 0x7C00, W_WORD);   /* CRAM[3] blue */
    store(CRAM + 34U, 0x7C1F, W_WORD);  /* CRAM[17] sprite blue/red */
    store(CRAM + 36U, 0x03FF, W_WORD);  /* CRAM[18] cyan */
    store(VRAM + 0x4000U, 0x1203, W_WORD); /* char 0x200 dots 0..3 = 1,2,0,3 */
    store(VRAM + 0x4020U, 0x0220, W_WORD); /* char 0x201 dots 0..3 = 0,2,2,0 */
    store(VRAM + 0x00U, 0x0200, W_WORD);   /* NBG0 PNT cell 0 */
    store(VRAM + 0x2000U, 0x1201, W_WORD); /* NBG1 PNT cell 0 */
    write_indexed_sprite_command(0x0010, 0x0000, 0x0100, 0x0101, 0, 0);
    store(VDP1 + 0x800U, 0x1111, W_WORD); /* opaque sprite codes 1 */
    write_indexed_erase_span();
    drive_fetch_erase_wait();
    store(REG + 0x0f8U, prina, W_WORD);
    store(UINT32_C(0x05d00002), 0x0003, W_WORD);
    nops(4U);
    CHECK(vs_instance_create(NBG1, &m) == VS_OK);
    CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
    if (run_to_frame(m, pixels, info)) ok = 1;
    (void)vs_instance_destroy(&m);
    return ok;
}

/* Profile-11 PRINA literal frames over one fixed dual-plane scene. At x=1 both
 * planes are opaque (NBG0 green 0x03E0, NBG1 cyan 0x03FF) and at x=2 only NBG1
 * is opaque, so varying only PRINA pins the 10-8/2-0 field split and the tie. */
static int check_nbg1_priority_literals(void)
{
    static uint8_t pixels[FRAME_CAPACITY];
    vs_video_frame_info info;

    /* 0x0001: NBG0=1, NBG1=0. NBG1 is transparent; x=1 shows NBG0, x=2 empty. */
    CHECK(run_nbg1_dual_plane_frame(0x0001U, 0U, 0U, 0U, 0U, pixels, &info));
    CHECK(info.frame_id == 1U);
    CHECK(frame_word(pixels, 1U, 0U, 0x03E0));
    CHECK(frame_word(pixels, 2U, 0U, 0x0000));
    CHECK(frame_has_bit15_clear(pixels));

    /* 0x0100: NBG0=0, NBG1=1. NBG0 is transparent; the NBG1 field shows. */
    CHECK(run_nbg1_dual_plane_frame(0x0100U, 0U, 0U, 0U, 0U, pixels, &info));
    CHECK(info.frame_id == 1U);
    CHECK(frame_word(pixels, 0U, 0U, 0x0000));
    CHECK(frame_word(pixels, 1U, 0U, 0x03FF));
    CHECK(frame_word(pixels, 2U, 0U, 0x03FF));
    CHECK(frame_has_bit15_clear(pixels));

    /* 0x0101: equal fields; the pinned tie gives the earlier plane (NBG0). */
    CHECK(run_nbg1_dual_plane_frame(0x0101U, 0U, 0U, 0U, 0U, pixels, &info));
    CHECK(info.frame_id == 1U);
    CHECK(frame_word(pixels, 1U, 0U, 0x03E0));
    CHECK(frame_word(pixels, 2U, 0U, 0x03FF));
    CHECK(frame_has_bit15_clear(pixels));

    /* 0x0201: NBG1 field 2 beats NBG0 field 1. */
    CHECK(run_nbg1_dual_plane_frame(0x0201U, 0U, 0U, 0U, 0U, pixels, &info));
    CHECK(info.frame_id == 1U);
    CHECK(frame_word(pixels, 1U, 0U, 0x03FF));
    CHECK(frame_has_bit15_clear(pixels));

    /* 0x0102: NBG0 field 2 beats NBG1 field 1. */
    CHECK(run_nbg1_dual_plane_frame(0x0102U, 0U, 0U, 0U, 0U, pixels, &info));
    CHECK(info.frame_id == 1U);
    CHECK(frame_word(pixels, 1U, 0U, 0x03E0));
    CHECK(frame_word(pixels, 2U, 0U, 0x03FF)); /* NBG1 still opaque */
    CHECK(frame_has_bit15_clear(pixels));

    /* A sprite at the same coordinate with priority 2 ties both planes at 2:
     * the pinned order puts Sprite above both. */
    CHECK(run_nbg1_sprite_priority_frame(0x0202U, pixels, &info));
    CHECK(info.frame_id == 1U);
    CHECK(frame_word(pixels, 0U, 0U, 0x7C1F));
    CHECK(frame_word(pixels, 1U, 0U, 0x7C1F)); /* sprite, not green/cyan */
    CHECK(frame_has_bit15_clear(pixels));
    return 1;
}

/* The 11.8 fraction words are never read by the pre-render: a nonzero SCXDN1/
 * SCYDN1 leaves the copied frame byte-identical to the zero-fraction run. */
static int check_nbg1_fraction_dropped(void)
{
    static uint8_t zero_fraction[FRAME_CAPACITY];
    static uint8_t nonzero_fraction[FRAME_CAPACITY];
    vs_video_frame_info info;

    CHECK(run_nbg1_dual_plane_frame(0x0101U, 0U, 0U, 0U, 0U, zero_fraction, &info));
    CHECK(frame_word(zero_fraction, 2U, 0U, 0x03FF)); /* a real dual-plane frame */
    CHECK(run_nbg1_dual_plane_frame(0x0101U, 0U, 0U, 0x00FFU, 0x00FFU, nonzero_fraction, &info));
    CHECK(info.frame_id == 1U);
    CHECK(memcmp(nonzero_fraction, zero_fraction, FRAME_CAPACITY) == 0);
    return 1;
}

/* The pre-render reads SCXIN1/SCYIN1, not SCXIN0/SCYIN0: SCXIN1=8 shifts the
 * NBG1 plane one cell while SCXIN0=0 leaves NBG0 in place. */
static int check_nbg1_independent_scroll(void)
{
    static uint8_t pixels[FRAME_CAPACITY];
    vs_video_frame_info info;

    CHECK(run_nbg1_scroll_frame(0U, 0U, 0U, 0U, pixels, &info));
    CHECK(info.frame_id == 1U);
    CHECK(frame_word(pixels, 0U, 0U, 0x001F)); /* NBG0 red */
    CHECK(frame_word(pixels, 1U, 0U, 0x03E0)); /* NBG0 green */
    CHECK(frame_word(pixels, 2U, 0U, 0x0000)); /* NBG1 cell 0: transparent */

    CHECK(run_nbg1_scroll_frame(0U, 8U, 0U, 0U, pixels, &info));
    CHECK(info.frame_id == 1U);
    CHECK(frame_word(pixels, 0U, 0U, 0x001F)); /* NBG0 unchanged */
    CHECK(frame_word(pixels, 1U, 0U, 0x03E0)); /* NBG0 unchanged */
    CHECK(frame_word(pixels, 2U, 0U, 0x03FF)); /* NBG1 cell 1 now under x=2 */
    return 1;
}

/* 32-bit FNV-1a over a copied frame (offset basis 2166136261, prime 16777619). */
static uint32_t frame_digest(const uint8_t *pixels)
{
    uint32_t hash = UINT32_C(2166136261);
    for (size_t i = 0; i < FRAME_CAPACITY; ++i) {
        hash ^= pixels[i];
        hash *= UINT32_C(16777619);
    }
    return hash;
}

/* The copied profile-11 dual-plane frame is recorded as a deterministic FNV-1a
 * literal over the full 143,360-byte frame. The literal pixels in
 * check_nbg1_dual_plane_literal remain the independent anchors; this digest is a
 * regression guard and is asserted across two independent runs. */
static int check_profile11_frame_digest(void)
{
    static uint8_t first_frame[FRAME_CAPACITY];
    static uint8_t second_frame[FRAME_CAPACITY];
    vs_video_frame_info first_info, second_info;
    uint32_t first, second;

    CHECK(run_nbg1_dual_plane_frame(0x0101U, 0U, 0U, 0U, 0U, first_frame, &first_info));
    CHECK(first_info.frame_id == 1U);
    CHECK(run_nbg1_dual_plane_frame(0x0101U, 0U, 0U, 0U, 0U, second_frame, &second_info));
    CHECK(second_info.frame_id == 1U);
    first = frame_digest(first_frame);
    second = frame_digest(second_frame);
    CHECK(first == UINT32_C(0x0dd5e4ea));
    CHECK(second == first);
    return 1;
}

/* The pure three-layer comparator: a larger 3-bit priority wins, ties follow
 * Sprite > NBG0 > NBG1, priority 0 is transparent, and an invisible NBG1
 * reduces to the two-layer result. */
static int check_priority_three_truth_table(void)
{
    /* Larger priority wins across all three layers. */
    CHECK(vs_vdp2_priority_pick_three(2U, 1, 1U, 1, 1U, 1) == VS_VDP2_LAYER_SPRITE);
    CHECK(vs_vdp2_priority_pick_three(1U, 1, 2U, 1, 1U, 1) == VS_VDP2_LAYER_NBG0);
    CHECK(vs_vdp2_priority_pick_three(1U, 1, 1U, 1, 2U, 1) == VS_VDP2_LAYER_NBG1);
    /* Equal priorities follow the pinned tie order. */
    CHECK(vs_vdp2_priority_pick_three(2U, 1, 2U, 1, 2U, 1) == VS_VDP2_LAYER_SPRITE);
    CHECK(vs_vdp2_priority_pick_three(0U, 0, 2U, 1, 2U, 1) == VS_VDP2_LAYER_NBG0);
    CHECK(vs_vdp2_priority_pick_three(0U, 0, 0U, 0, 2U, 1) == VS_VDP2_LAYER_NBG1);
    /* Priority 0 is transparent even when the raw opacity flag is set. */
    CHECK(vs_vdp2_priority_pick_three(0U, 1, 0U, 1, 1U, 1) == VS_VDP2_LAYER_NBG1);
    CHECK(vs_vdp2_priority_pick_three(0U, 1, 0U, 1, 0U, 1) == VS_VDP2_LAYER_NONE);
    CHECK(vs_vdp2_priority_pick_three(0U, 0, 0U, 0, 0U, 0) == VS_VDP2_LAYER_NONE);
    /* An invisible NBG1 reduces to the two-layer helper's answer. */
    CHECK(vs_vdp2_priority_pick_three(1U, 1, 1U, 1, 7U, 0) == VS_VDP2_LAYER_SPRITE);
    CHECK(vs_vdp2_priority_pick_three(1U, 1, 2U, 1, 7U, 0) == VS_VDP2_LAYER_NBG0);
    CHECK(vs_vdp2_priority_pick_three(0U, 0, 2U, 1, 7U, 0) == VS_VDP2_LAYER_NBG0);
    return 1;
}

/* The exhaustive pure three-layer pick: for every opaque priority triple the
 * largest 3-bit field wins and ties follow Sprite > NBG0 > NBG1; priority 0 is
 * transparent even when the raw opacity flag is set; and with NBG1 invisible
 * the pick maps the two-layer helper's answer consistently. */
static int check_priority_pick_three_truth_table(void)
{
    /* Exhaustive larger-wins and tie order over all opaque triples 1..7. */
    for (uint32_t sp = 1U; sp <= 7U; ++sp) {
        for (uint32_t n0 = 1U; n0 <= 7U; ++n0) {
            for (uint32_t n1 = 1U; n1 <= 7U; ++n1) {
                const vs_vdp2_layer expected = (sp >= n0 && sp >= n1) ?
                    VS_VDP2_LAYER_SPRITE :
                    (n0 >= n1 ? VS_VDP2_LAYER_NBG0 : VS_VDP2_LAYER_NBG1);
                CHECK(vs_vdp2_priority_pick_three(sp, 1, n0, 1, n1, 1) == expected);
            }
        }
    }
    /* A larger field wins regardless of the other field. */
    CHECK(vs_vdp2_priority_pick_three(2U, 1, 1U, 1, 1U, 1) == VS_VDP2_LAYER_SPRITE);
    CHECK(vs_vdp2_priority_pick_three(1U, 1, 2U, 1, 1U, 1) == VS_VDP2_LAYER_NBG0);
    CHECK(vs_vdp2_priority_pick_three(1U, 1, 1U, 1, 2U, 1) == VS_VDP2_LAYER_NBG1);
    /* Equal priorities follow the pinned order. */
    CHECK(vs_vdp2_priority_pick_three(2U, 1, 2U, 1, 2U, 1) == VS_VDP2_LAYER_SPRITE);
    CHECK(vs_vdp2_priority_pick_three(0U, 0, 2U, 1, 2U, 1) == VS_VDP2_LAYER_NBG0);
    CHECK(vs_vdp2_priority_pick_three(0U, 0, 0U, 0, 2U, 1) == VS_VDP2_LAYER_NBG1);
    /* Priority 0 is transparent even when the raw opacity flag is set. */
    CHECK(vs_vdp2_priority_pick_three(0U, 1, 0U, 1, 1U, 1) == VS_VDP2_LAYER_NBG1);
    CHECK(vs_vdp2_priority_pick_three(0U, 1, 0U, 1, 0U, 1) == VS_VDP2_LAYER_NONE);
    CHECK(vs_vdp2_priority_pick_three(0U, 0, 0U, 0, 0U, 0) == VS_VDP2_LAYER_NONE);
    /* An invisible NBG1 reproduces every two-layer answer: a sprite win maps to
     * SPRITE, an NBG0 win to NBG0 and a transparent pair to NONE. */
    for (uint32_t sp = 0U; sp <= 7U; ++sp) {
        for (uint32_t n0 = 0U; n0 <= 7U; ++n0) {
            for (int so = 0; so <= 1; ++so) {
                for (int n0o = 0; n0o <= 1; ++n0o) {
                    const int two = vs_vdp2_priority_sprite_wins(sp, so, n0, n0o);
                    const vs_vdp2_layer expected = two ? VS_VDP2_LAYER_SPRITE :
                        ((n0o != 0 && (n0 & 7U) != 0U) ?
                         VS_VDP2_LAYER_NBG0 : VS_VDP2_LAYER_NONE);
                    CHECK(vs_vdp2_priority_pick_three(sp, so, n0, n0o, 7U, 0) == expected);
                }
            }
        }
    }
    return 1;
}

/* N1ON=0 suppresses the plane and its pre-render: an out-of-range MPABN1 is
 * never read, the single-plane tuple composes without a fault, and no NBG1
 * pixel appears. */
static int check_nbg1_n1on_off_no_fault(void)
{
    static uint8_t pixels[FRAME_CAPACITY];
    vs_instance *m = NULL;
    vs_video_frame_info info;
    int ok = 0;

    begin();
    write_indexed_tile_tuple();
    store(REG + 0x044U, 0x003FU, W_WORD); /* MPABN1 out of range: never read */
    store(CRAM + 2U, 0x001F, W_WORD);     /* CRAM[1] red */
    store(CRAM + 4U, 0x03E0, W_WORD);     /* CRAM[2] green */
    store(CRAM + 6U, 0x7C00, W_WORD);     /* CRAM[3] blue */
    store(VRAM + 0x4000U, 0x1203, W_WORD); /* char 0x200 dots 0..3 = 1,2,0,3 */
    store(VRAM + 0x20U, 0x0200, W_WORD);   /* NBG0 PNT cell 16 (SCXIN0=128) */
    write_indexed_sprite_command(0x0010, 0x0000, 0x0100, 0x0101, 0, 0);
    store(VDP1 + 0x800U, 0x0000, W_WORD);
    write_indexed_erase_span();
    drive_fetch_erase_wait();
    store(UINT32_C(0x05d00002), 0x0003, W_WORD);
    nops(4U);
    CHECK(vs_instance_create(NBG1, &m) == VS_OK);
    CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
    if (run_to_frame(m, pixels, &info)) {
        ok = info.frame_id == 1U &&
             frame_word(pixels, 0U, 0U, 0x001F) && /* NBG0 only */
             frame_word(pixels, 1U, 0U, 0x03E0) &&
             frame_word(pixels, 2U, 0U, 0x0000) && /* no NBG1 plane */
             frame_word(pixels, 3U, 0U, 0x7C00);
    }
    (void)vs_instance_destroy(&m);
    return ok;
}

/* An unsupported NBG1 mode or a display conflict is a typed refusal at the
 * FBCR=3 trigger (0x05d00002): the job stays ERASED, no frame is exposed, and
 * the fault history records exactly one GRAPHICS-stage event of that kind. */
static int expect_nbg1_refusal(uint16_t offset, uint16_t value, vs_guest_fault_kind expected)
{
    vs_instance *m = NULL;
    vs_advance_result r;
    vs_graphics_work_info work;
    vs_fault_history history;
    uint8_t frame[FRAME_CAPACITY];
    vs_video_frame_info info;
    int ok = 0;

    arm_nbg1_dual_plane();
    store(REG + offset, value, W_WORD);          /* unsupported override */
    store(UINT32_C(0x05d00002), 0x0003, W_WORD); /* trigger: refused */
    nops(8U);
    CHECK(vs_instance_create(NBG1, &m) == VS_OK);
    CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
    if (run_to_stop(m, &r, 64U) && r.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT &&
        r.fault_kind == expected && r.fault_address == UINT32_C(0x05d00002) &&
        vs_instance_graphics_work_get(m, &work) == VS_OK &&
        work.job == VS_GRAPHICS_JOB_ERASED) {
        ok = vs_instance_copy_video_frame(m, frame, FRAME_CAPACITY, &info) == VS_NOT_READY &&
             vs_instance_fault_history_get(m, &history) == VS_OK && history.count == 1U &&
             history.events[0].stage == VS_FAULT_STAGE_GRAPHICS &&
             history.events[0].kind == expected;
    }
    (void)vs_instance_destroy(&m);
    return ok;
}

/* A PRINA store whose set bits fall outside the 0x7777 write mask is refused at
 * the bus store with DATA_RANGE at 0x05f800f8, before any composition trigger. */
static int expect_nbg1_store_fault(uint16_t prina)
{
    vs_instance *m = NULL;
    vs_advance_result r;
    uint8_t frame[FRAME_CAPACITY];
    vs_video_frame_info info;
    int ok = 0;

    begin();
    write_nbg1_dual_plane_tuple();
    store(REG + 0x0f8U, prina, W_WORD);          /* non-writable reserved bit */
    store(UINT32_C(0x05d00002), 0x0003, W_WORD); /* never reached */
    nops(4U);
    CHECK(vs_instance_create(NBG1, &m) == VS_OK);
    CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
    if (run_to_stop(m, &r, 64U) && r.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT &&
        r.fault_kind == VS_GUEST_FAULT_DATA_RANGE &&
        r.fault_address == UINT32_C(0x05f800f8) && r.fault_address_valid == 1) {
        ok = vs_instance_copy_video_frame(m, frame, FRAME_CAPACITY, &info) == VS_NOT_READY;
    }
    (void)vs_instance_destroy(&m);
    return ok;
}

static int check_nbg1_mode_refusals(void)
{
    static const uint16_t chctla_values[] = {0x0100U, 0x0200U, 0x0400U, 0x1000U};

    /* N1TPON=1 (BGON bit 9) is an unsupported NBG1 mode. */
    CHECK(expect_nbg1_refusal(0x020U, 0x0202U, VS_GUEST_FAULT_GRAPHICS_NBG1_MODE));
    /* A nonzero NBG1 CHCTLA field selects an unadmitted colour/size mode. */
    for (size_t i = 0; i < sizeof chctla_values / sizeof chctla_values[0]; ++i) {
        CHECK(expect_nbg1_refusal(0x028U, chctla_values[i],
                                  VS_GUEST_FAULT_GRAPHICS_NBG1_MODE));
    }
    return 1;
}

static int check_nbg1_conflict_refusal(void)
{
    /* A non-cell, non-bitmap NBG0 mode with N1ON set is a display conflict: a
     * distinct conflict kind, not a mode or configuration one. */
    return expect_nbg1_refusal(0x028U, 0x0030U, VS_GUEST_FAULT_GRAPHICS_NBG1_CONFLICT);
}

/* The pinned RGB555 bitmap tuple (CHCTLA 0x0032) is a legitimate single-plane
 * mode, so N1ON over it is an unsupported combination (mode), never a conflict. */
static int check_nbg1_bitmap_is_mode_not_conflict(void)
{
    return expect_nbg1_refusal(0x028U, 0x0032U, VS_GUEST_FAULT_GRAPHICS_NBG1_MODE);
}

/* After a good dual-plane frame A, a conflict trigger refuses and the public
 * copy still returns frame A byte-for-byte. */
static int check_nbg1_conflict_retains_frame(void)
{
    static uint8_t reference[FRAME_CAPACITY];
    static uint8_t pixels[FRAME_CAPACITY];
    vs_instance *m = NULL;
    vs_advance_result r;
    vs_video_frame_info info;
    int ok = 0;

    CHECK(run_nbg1_dual_plane_frame(0x0101U, 0U, 0U, 0U, 0U, reference, &info));
    arm_nbg1_dual_plane();
    store(UINT32_C(0x05d00002), 0x0003, W_WORD); /* frame A composes */
    bounded_wait(32000U);                        /* ~96000 ticks: composition done */
    store(REG + 0x028U, 0x0030U, W_WORD);        /* 16.77M-colour NBG0: conflict */
    drive_fetch_erase_wait();                    /* re-arm FETCH/ERASE */
    store(UINT32_C(0x05d00002), 0x0003, W_WORD); /* trigger: refused */
    nops(8U);
    CHECK(vs_instance_create(NBG1, &m) == VS_OK);
    CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
    if (run_to_frame(m, pixels, &info) && info.frame_id == 1U &&
        memcmp(pixels, reference, FRAME_CAPACITY) == 0) {
        ok = run_to_stop(m, &r, 64U) && r.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT &&
             r.fault_kind == VS_GUEST_FAULT_GRAPHICS_NBG1_CONFLICT &&
             r.fault_address == UINT32_C(0x05d00002) &&
             vs_instance_copy_video_frame(m, pixels, FRAME_CAPACITY, &info) == VS_OK &&
             info.frame_id == 1U && memcmp(pixels, reference, FRAME_CAPACITY) == 0;
    }
    (void)vs_instance_destroy(&m);
    return ok;
}

/* Profile 11's scoped PRINA exception: the only admitted words above 7 are those
 * whose set bits are exactly the two 3-bit fields (10-8 and 2-0). Every other
 * writable word faults GRAPHICS_CONFIGURATION at the composition trigger; a bit
 * outside the 0x7777 write mask faults DATA_RANGE at the bus store. */
static int check_nbg1_prina_admission(void)
{
    static uint8_t pixels[FRAME_CAPACITY];
    vs_video_frame_info info;
    static const uint16_t admitted[] = {0x0101U, 0x0201U, 0x0102U, 0x0707U};
    static const uint16_t refused[] = {0x0010U, 0x1000U, 0x2000U, 0x4000U, 0x0110U};

    for (size_t i = 0; i < sizeof admitted / sizeof admitted[0]; ++i) {
        CHECK(run_nbg1_dual_plane_frame(admitted[i], 0U, 0U, 0U, 0U, pixels, &info));
        CHECK(info.frame_id == 1U);
        CHECK(frame_has_bit15_clear(pixels));
    }
    /* Each reserved bit inside the write mask reaches the composition trigger and
     * is refused there, so the store itself is accepted. */
    for (size_t i = 0; i < sizeof refused / sizeof refused[0]; ++i)
        CHECK(expect_nbg1_refusal(0x0f8U, refused[i],
                                  VS_GUEST_FAULT_GRAPHICS_CONFIGURATION));
    /* Bits outside the write mask are refused at the bus store. */
    CHECK(expect_nbg1_store_fault(0x0800U)); /* bit 11 */
    CHECK(expect_nbg1_store_fault(0x8000U)); /* bit 15 */
    return 1;
}

/* Profiles 8 and 9 keep the whole-word PRINA > 7 refusal; only profile 11's
 * admitted dual-plane word is excepted. The unchanged indexed_priority_literals
 * case still owns the byte-identical profile-8 frames, re-asserted here for the
 * PRINA=1 row. */
static int check_indexed_prina_whole_word_preserved(void)
{
    static uint8_t pixels[FRAME_CAPACITY];
    vs_video_frame_info info;

    CHECK(expect_priority_fault(0x0f8U, 0x0101U)); /* > 7 on profile 8 */
    CHECK(expect_priority_fault(0x0f8U, 0x0010U)); /* reserved nibble */
    CHECK(run_indexed_priority_literal(1U, pixels, &info));
    CHECK(info.frame_id == 1U);
    CHECK(frame_word(pixels, 0U, 0U, 0x7C00));
    CHECK(frame_word(pixels, 1U, 0U, 0x001F));
    CHECK(frame_word(pixels, 2U, 0U, 0x7C00));
    CHECK(frame_word(pixels, 3U, 0U, 0x7C00));
    CHECK(frame_has_bit15_clear(pixels));
    return 1;
}

/* A profile-8 sprite with arbitrary signed CMDXA/CMDYA and size, driven through
 * ERASED so the raw drawing surface can be read before FBCR=3. raw_offsets are
 * 512x256 word indices; the raw surface words and the published frame are
 * returned with the charged read/write counts. */
typedef struct {
    uint16_t cmdcolr;
    uint16_t size;
    uint16_t x;
    uint16_t y;
    const uint16_t *source;
    size_t source_count;
    const uint16_t *cram_index;
    const uint16_t *cram_value;
    size_t cram_count;
} clip_scene;

static int run_indexed_clip_scene(const clip_scene *scene,
                                  const uint32_t *raw_offsets, size_t raw_count,
                                  uint16_t *raw_words,
                                  uint8_t *pixels, vs_video_frame_info *info,
                                  uint64_t *out_reads, uint64_t *out_writes)
{
    vs_instance *m = NULL;
    vs_graphics_work_info work;
    uint8_t raw[2];
    int ok = 0;

    begin();
    write_indexed_sprites_tuple();
    for (size_t i = 0; i < scene->cram_count; ++i)
        store(CRAM + (uint32_t)scene->cram_index[i] * 2U, scene->cram_value[i], W_WORD);
    write_indexed_sprite_command(scene->cmdcolr, 0x0000, 0x0100, scene->size,
                                 scene->x, scene->y);
    for (size_t i = 0; i < scene->source_count; ++i)
        store(VDP1 + 0x800U + (uint32_t)i * 2U, scene->source[i], W_WORD);
    write_indexed_erase_span();
    drive_fetch_erase_wait();
    store(UINT32_C(0x05d00002), 0x0003, W_WORD); /* trigger composition */
    nops(4U);
    CHECK(vs_instance_create(IDX, &m) == VS_OK);
    CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
    CHECK(advance_to_erased(m, 4000U));
    CHECK(vs_instance_graphics_work_get(m, &work) == VS_OK);
    if (out_reads != NULL) *out_reads = work.source_reads;
    if (out_writes != NULL) *out_writes = work.drawing_writes;
    for (size_t i = 0; i < raw_count; ++i) {
        CHECK(vs_instance_read_memory(m, UINT32_C(0x05c80000) + raw_offsets[i] * 2U,
                                      raw, 2U) == VS_OK);
        raw_words[i] = (uint16_t)(((uint16_t)raw[0] << 8U) | (uint16_t)raw[1]);
    }
    CHECK(run_to_frame(m, pixels, info));
    ok = 1;
    (void)vs_instance_destroy(&m);
    return ok;
}

static const uint16_t clip_cram_index[7] = {1U, 2U, 3U, 4U, 5U, 6U, 7U};
static const uint16_t clip_cram_value[7] = {
    0x001FU, 0x03E0U, 0x7C00U, 0x7FFFU, 0x03FFU, 0x7FE0U, 0x7C1FU
};

/* CMDXA=0xFFFC is -4. Source codes 1..7,1: pixels 0..3 are left of the surface
 * and skipped; pixels 4..7 store at row 0 x=0..3. The row-127/128 sentinels are
 * exactly where the old unsigned index wrapped, so they must stay clear. */
static int check_indexed_clip_negative(void)
{
    static uint8_t pixels[FRAME_CAPACITY];
    static const uint16_t source[2] = {0x1234U, 0x5671U}; /* codes 1,2,3,4,5,6,7,1 */
    static const uint32_t offsets[13] = {
        0U, 1U, 2U, 3U, 4U,
        127U * 512U + 508U, 127U * 512U + 509U, 127U * 512U + 510U, 127U * 512U + 511U,
        128U * 512U + 0U, 128U * 512U + 1U, 128U * 512U + 2U, 128U * 512U + 3U
    };
    static uint16_t raw[13];
    const clip_scene scene = {
        0x0000U, 0x0101U, 0xFFFCU, 0x0000U,
        source, 2U, clip_cram_index, clip_cram_value, 7U
    };
    vs_video_frame_info info;
    uint64_t reads = 0U, writes = 0U;

    CHECK(run_indexed_clip_scene(&scene, offsets, 13U, raw, pixels, &info, &reads, &writes));
    CHECK(info.frame_id == 1U);
    CHECK(reads == 8U);
    CHECK(writes == 4U);
    /* Source pixels 4..7 land at row 0 x=0..3 as raw bank words. */
    CHECK(raw[0] == 0x0005U);
    CHECK(raw[1] == 0x0006U);
    CHECK(raw[2] == 0x0007U);
    CHECK(raw[3] == 0x0001U);
    CHECK(raw[4] == 0x0000U); /* row 0 x=4 untouched */
    for (size_t i = 5U; i < 13U; ++i) CHECK(raw[i] == 0x0000U); /* no wrap */
    CHECK(frame_word(pixels, 0U, 0U, 0x03FFU)); /* CRAM[5] */
    CHECK(frame_word(pixels, 1U, 0U, 0x7FE0U)); /* CRAM[6] */
    CHECK(frame_word(pixels, 2U, 0U, 0x7C1FU)); /* CRAM[7] */
    CHECK(frame_word(pixels, 3U, 0U, 0x001FU)); /* CRAM[1] */
    CHECK(frame_word(pixels, 4U, 0U, 0x0000U));
    return 1;
}

/* CMDXA=508 is inside the surface but the 8-wide rectangle runs past x=511:
 * pixels 0..3 store at x=508..511 and 4..7 are skipped. The old unsigned index
 * would have wrapped them to row 1 x=0..3, so those words must stay clear. */
static int check_indexed_clip_oversurface(void)
{
    static uint8_t pixels[FRAME_CAPACITY];
    static const uint16_t source[2] = {0x1234U, 0x5671U};
    static const uint32_t offsets[9] = {
        507U, 508U, 509U, 510U, 511U,
        512U, 513U, 514U, 515U
    };
    static uint16_t raw[9];
    const clip_scene scene = {
        0x0000U, 0x0101U, 508U, 0x0000U,
        source, 2U, clip_cram_index, clip_cram_value, 7U
    };
    vs_video_frame_info info;
    uint64_t reads = 0U, writes = 0U;

    CHECK(run_indexed_clip_scene(&scene, offsets, 9U, raw, pixels, &info, &reads, &writes));
    CHECK(info.frame_id == 1U);
    CHECK(reads == 8U);
    CHECK(writes == 4U);
    CHECK(raw[0] == 0x0000U); /* row 0 x=507 untouched */
    CHECK(raw[1] == 0x0001U);
    CHECK(raw[2] == 0x0002U);
    CHECK(raw[3] == 0x0003U);
    CHECK(raw[4] == 0x0004U);
    for (size_t i = 5U; i < 9U; ++i) CHECK(raw[i] == 0x0000U); /* no wrap to row 1 */
    /* x=508 is outside the 320-wide published crop. */
    CHECK(frame_word(pixels, 0U, 0U, 0x0000U));
    return 1;
}

/* CMDYA=0xFFFF is -1: source row 0 is clipped and source row 1 stores at row 0.
 * A fully clipped 8x1 at CMDYA=0xFFFE charges eight source reads, no write and
 * publishes a black frame. */
static int check_indexed_clip_vertical(void)
{
    static uint8_t pixels[FRAME_CAPACITY];
    static const uint16_t source[4] = {0x1234U, 0x5671U, 0x1111U, 0x1111U};
    static const uint32_t offsets[8] = {0U, 1U, 2U, 3U, 4U, 5U, 6U, 7U};
    static uint16_t raw[8];
    const clip_scene scene = {
        0x0000U, 0x0102U, 0x0000U, 0xFFFFU,
        source, 4U, clip_cram_index, clip_cram_value, 7U
    };
    vs_video_frame_info info;
    uint64_t reads = 0U, writes = 0U;

    CHECK(run_indexed_clip_scene(&scene, offsets, 8U, raw, pixels, &info, &reads, &writes));
    CHECK(info.frame_id == 1U);
    CHECK(reads == 16U);
    CHECK(writes == 8U);
    for (size_t i = 0U; i < 8U; ++i) CHECK(raw[i] == 0x0001U); /* row 1 stored at row 0 */
    for (size_t i = 0U; i < 8U; ++i) CHECK(frame_word(pixels, i, 0U, 0x001FU)); /* CRAM[1] */

    /* Entirely above the surface: eight reads, no stored pixel, black frame. */
    {
        static const uint16_t one_row[2] = {0x1234U, 0x5671U};
        static const uint32_t zero_offset[1] = {0U};
        static uint16_t zero_raw[1];
        const clip_scene clipped = {
            0x0000U, 0x0101U, 0x0000U, 0xFFFEU,
            one_row, 2U, clip_cram_index, clip_cram_value, 7U
        };
        reads = writes = 0U;
        CHECK(run_indexed_clip_scene(&clipped, zero_offset, 1U, zero_raw, pixels,
                                     &info, &reads, &writes));
        CHECK(info.frame_id == 1U);
        CHECK(reads == 8U);
        CHECK(writes == 0U);
        CHECK(zero_raw[0] == 0x0000U);
        CHECK(frame_word(pixels, 0U, 0U, 0x0000U));
        CHECK(frame_word(pixels, 7U, 0U, 0x0000U));
    }
    return 1;
}

/* CMDYA=255 with an 8x2 sprite: source row 0 stores at the last in-surface row
 * 255 and source row 1 (y=256) is clipped. This is the upper-y bound not covered
 * by the negative-y and fully-clipped cases; the 16/8 read/write split pins it
 * and a row-256 store would be an out-of-surface write. */
static int check_indexed_clip_oversurface_y(void)
{
    static uint8_t pixels[FRAME_CAPACITY];
    static const uint16_t source[4] = {0x1234U, 0x5671U, 0x1111U, 0x1111U};
    static const uint32_t offsets[8] = {
        255U * 512U + 0U, 255U * 512U + 1U, 255U * 512U + 2U, 255U * 512U + 3U,
        255U * 512U + 4U, 255U * 512U + 5U, 255U * 512U + 6U, 255U * 512U + 7U
    };
    static uint16_t raw[8];
    const clip_scene scene = {
        0x0000U, 0x0102U, 0x0000U, 0x00FFU,
        source, 4U, clip_cram_index, clip_cram_value, 7U
    };
    vs_video_frame_info info;
    uint64_t reads = 0U, writes = 0U;

    CHECK(run_indexed_clip_scene(&scene, offsets, 8U, raw, pixels, &info, &reads, &writes));
    CHECK(info.frame_id == 1U);
    CHECK(reads == 16U);
    CHECK(writes == 8U);
    /* Source row 0 stores at row 255; source row 1 (y=256) is skipped. */
    CHECK(raw[0] == 0x0001U);
    CHECK(raw[1] == 0x0002U);
    CHECK(raw[2] == 0x0003U);
    CHECK(raw[3] == 0x0004U);
    CHECK(raw[4] == 0x0005U);
    CHECK(raw[5] == 0x0006U);
    CHECK(raw[6] == 0x0007U);
    CHECK(raw[7] == 0x0001U);
    /* Row 255 is outside the 224-row published crop. */
    CHECK(frame_word(pixels, 0U, 0U, 0x0000U));
    return 1;
}

/* Profiles 1-7 keep the exact typed out-of-surface fault: the rectangle check
 * is non-indexed only, so profile 7 still faults at the first command record
 * and publishes no frame. */
static int expect_profile7_clip_fault(uint16_t x)
{
    vs_instance *m = NULL;
    vs_advance_result r;
    uint8_t frame[FRAME_CAPACITY];
    vs_video_frame_info info;
    int ok = 0;

    begin();
    write_profile7_tile_tuple();
    write_rgb_sprite_command(0x100, 0x0101, x, 0);
    write_rgb_sprite_source(0x801F);
    store(UINT32_C(0x05d00004), 0x0001, W_WORD); /* FETCH only */
    nops(40U);
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2_TILE, &m) == VS_OK);
    CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
    if (run_to_stop(m, &r, 64U) && r.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT &&
        r.fault_kind == VS_GUEST_FAULT_GRAPHICS_RANGE &&
        r.fault_address == UINT32_C(0x05c00000)) {
        ok = vs_instance_copy_video_frame(m, frame, FRAME_CAPACITY, &info) == VS_NOT_READY;
    }
    (void)vs_instance_destroy(&m);
    return ok;
}

static int check_profile7_clip_fault_preserved(void)
{
    CHECK(expect_profile7_clip_fault(0xFFFFU)); /* negative x */
    CHECK(expect_profile7_clip_fault(508U));    /* rectangle runs past 511 */
    return 1;
}

/* Every pinned field, the unavailable mask, and the required-pointer/profile
 * refusal precedence with caller storage preserved. */
static int check_query_contract(void)
{
    vs_vdp1_sprite_profile_info info, before;

    CHECK(VS_PROFILE_DIRECT_LOAD_SH2_INDEXED == 8);
    CHECK(vs_vdp1_sprite_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_INDEXED, &info) == VS_OK);

    CHECK(info.indexed_mode_available == 1);
    CHECK(info.color_mode == 0);
    CHECK(info.bits_per_pixel == 4);
    CHECK(info.colors == 16);
    CHECK(info.palette_bits == 7);
    CHECK(info.code_bits == 4);
    CHECK(info.transparent_code == 0);
    CHECK(info.end_code == 0x0f);
    CHECK(info.cram_entries == 2048);
    CHECK(info.surface_encoding == VS_VDP1_SURFACE_INDEXED_BANK_WORD);
    CHECK(info.cram_write_policy == VS_VDP1_CRAM_LIVE);
    CHECK(info.raster_sample_policy == VS_VDP1_SAMPLE_TILE_LATCHED_BITMAP_LIVE);
    CHECK(info.priority_tie_policy == VS_VDP1_TIE_SPRITE_OVER_NBG0);
    CHECK(info.priority_min == 0);
    CHECK(info.priority_max == 7);
    CHECK(info.priority_transparent == 0);
    CHECK(info.ecd_available == 1);
    CHECK(info.spd_available == 0);
    CHECK(info.cmdmod_mode0 == 1);
    CHECK(info.cmdcolr_palette_bits == 7);
    CHECK(info.cmdcolr_low_bits_zero == 1);
    /* Clipping is available for profile 8: signed CMDXA/CMDYA clip to the
     * 512x256 surface, so the mask keeps only the still-unavailable features. */
    CHECK(info.unavailable_features ==
          (VS_VDP1_SPRITE_UNAVAILABLE_PER_SPRITE_PRIORITY |
           VS_VDP1_SPRITE_UNAVAILABLE_8BPP |
           VS_VDP1_SPRITE_UNAVAILABLE_MIXED_MODE |
           VS_VDP1_SPRITE_UNAVAILABLE_COMMAND_LIST |
           VS_VDP1_SPRITE_UNAVAILABLE_HARDWARE_TIMING));
    CHECK(info.hardware_timing_qualified == 0);
    CHECK(info.time_model_version == VS_TIME_MODEL_VERSION);

    /* Required pointer first, then the profile check; output unchanged on refusal. */
    CHECK(vs_vdp1_sprite_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_INDEXED, NULL) ==
          VS_INVALID_ARGUMENT);

    memset(&info, 0xa5, sizeof info);
    memcpy(&before, &info, sizeof info);
    CHECK(vs_vdp1_sprite_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_TILE, &info) == VS_UNSUPPORTED);
    CHECK(memcmp(&info, &before, sizeof info) == 0);

    memset(&info, 0xa5, sizeof info);
    memcpy(&before, &info, sizeof info);
    CHECK(vs_vdp1_sprite_profile_get((vs_profile_id)99, &info) == VS_UNSUPPORTED);
    CHECK(memcmp(&info, &before, sizeof info) == 0);
    return 1;
}

/* Profile 8 is a first-class public profile that inherits profile 7. The
 * profile-6 and profile-7 strings are asserted exactly so the new branch did
 * not shift them. */
static int check_identity(void)
{
    vs_profile_info p6, p7, p8;
    vs_vdp2_tile_profile_info tile;
    vs_raster_profile_info raster, raster7;
    vs_graphics_profile_info graphics;
    vs_video_capability_info video;
    vs_instance *m = NULL;
    vs_cpu_state state;
    vs_video_frame_info frame_info;
    static uint8_t frame[FRAME_CAPACITY];

    CHECK(VS_PROFILE_DIRECT_LOAD_SH2_INDEXED == 8);
    CHECK(vs_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_INDEXED, &p8) == VS_OK);
    CHECK(p8.name != NULL && strcmp(p8.name, "direct-load-sh2-indexed-provisional") == 0);
    CHECK(p8.machine != NULL && strstr(p8.machine, "built on profile 7") != NULL);
    CHECK(!p8.retail_ipl_available && !p8.firmware_boot_available && !p8.disc_boot_available);

    CHECK(vs_vdp2_tile_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_INDEXED, &tile) == VS_OK);
    CHECK(tile.tile_plane_available == 1 && tile.color_ram_available == 1);
    CHECK(tile.cell_width == 8 && tile.cell_height == 8);
    CHECK(tile.bits_per_dot == 4 && tile.colors == 16 && tile.cram_entries == 2048);
    CHECK(tile.palette_bits == 7 && tile.dot_bits == 4);
    CHECK(tile.plane_width_cells == 64 && tile.plane_height_cells == 64);
    CHECK(tile.integer_scroll_available == 1 && tile.priority_under_sprites == 1);
    CHECK(tile.unavailable_features == VS_VDP2_TILE_UNAVAILABLE_HARDWARE_TIMING);
    CHECK(tile.hardware_timing_qualified == 0);

    CHECK(vs_raster_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_INDEXED, &raster) == VS_OK);
    CHECK(vs_raster_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_TILE, &raster7) == VS_OK);
    CHECK(raster.lines == raster7.lines && raster.effective_lines == raster7.effective_lines &&
          raster.ticks_per_line == raster7.ticks_per_line &&
          raster.hblank_tick == raster7.hblank_tick &&
          raster.vblank_in_line == raster7.vblank_in_line &&
          raster.vblank_out_line == raster7.vblank_out_line &&
          raster.ticks_per_frame == raster7.ticks_per_frame &&
          raster.time_policy == raster7.time_policy &&
          raster.source_policy == raster7.source_policy &&
          raster.not_modelled_mask == raster7.not_modelled_mask &&
          raster.hardware_timing_qualified == raster7.hardware_timing_qualified &&
          raster.time_model_version == VS_TIME_MODEL_VERSION);
    CHECK(raster.time_policy == VS_RASTER_TIME_SYNTHETIC);
    CHECK(raster.source_policy == VS_INTERRUPT_SOURCE_POLICY_HIGHEST_LEVEL_FIXED_ORDER);
    CHECK(raster.not_modelled_mask == UINT32_C(0x1f));
    CHECK(raster.hardware_timing_qualified == UINT32_C(0));

    CHECK(vs_graphics_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_INDEXED, &graphics) == VS_OK);
    CHECK(graphics.interrupts_available == 1);

    CHECK(vs_video_capability(VS_PROFILE_DIRECT_LOAD_SH2_INDEXED, &video) == VS_OK);
    CHECK(video.available == 1 && video.format == VS_VIDEO_FORMAT_RGB555_BE &&
          video.width == 320 && video.height == 224);

    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2_INDEXED, &m) == VS_OK);
    CHECK(vs_instance_get_cpu_state(m, &state) == VS_OK);
    CHECK(vs_instance_copy_video_frame(m, frame, sizeof frame, &frame_info) == VS_NOT_READY);
    CHECK(vs_instance_destroy(&m) == VS_OK);

    CHECK(vs_profile_get(VS_PROFILE_DIRECT_LOAD_SH2, &p6) == VS_OK);
    CHECK(p6.name != NULL && strcmp(p6.name, "direct-load-sh2-provisional") == 0);
    CHECK(p6.machine != NULL && strcmp(p6.machine,
        "Sega Saturn target; provisional master SH-2 profile built on profile 4; graphics, no audio; "
        "interrupts available; hardware timing unavailable; hardware unqualified") == 0);
    CHECK(vs_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_TILE, &p7) == VS_OK);
    CHECK(p7.name != NULL && strcmp(p7.name, "direct-load-sh2-tile-provisional") == 0);
    CHECK(p7.machine != NULL && strcmp(p7.machine,
        "Sega Saturn target; provisional master SH-2 profile built on profile 6; graphics, no audio; "
        "interrupts available; colour RAM and the tile plane render available; hardware timing "
        "unavailable; hardware unqualified") == 0);
    return 1;
}

/* A canonical byte stream over profiles 1-7 metadata plus the profile-7 tile and
 * profile-6/7 raster scalars, hashed with 32-bit FNV-1a. The exact string and
 * field assertions above are the independent anchors; this digest is a
 * regression guard over the same data. */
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

static int check_preservation_digest(void)
{
    const uint32_t first = preservation_digest();
    const uint32_t second = preservation_digest();

    CHECK(first == UINT32_C(0x13d34bad));
    CHECK(second == first);
    return 1;
}

typedef struct { const char *name; int (*run)(void); } check_case;

int main(void)
{
    static const check_case cases[] = {
        {"query_contract", check_query_contract},
        {"identity", check_identity},
        {"preservation_digest", check_preservation_digest},
        {"indexed_literal_pixel", check_indexed_literal_pixel},
        {"breadth_literal_pixel", check_breadth_literal_pixel},
        {"breadth_offset", check_breadth_offset},
        {"breadth_cram_alias", check_breadth_cram_alias},
        {"breadth_transparency", check_breadth_transparency},
        {"breadth_end_code", check_breadth_end_code},
        {"breadth_stride", check_breadth_stride},
        {"breadth_cc_refusal", check_breadth_cc_refusal},
        {"breadth_source_priority", check_breadth_source_priority},
        {"indexed_transparency", check_indexed_transparency},
        {"indexed_end_code", check_indexed_end_code},
        {"indexed_ecd", check_indexed_ecd},
        {"indexed_spd_fault", check_indexed_spd_fault},
        {"indexed_cmdmod_fault", check_indexed_cmdmod_fault},
        {"indexed_cmdcolr_fault", check_indexed_cmdcolr_fault},
        {"indexed_span_fault", check_indexed_span_fault},
        {"indexed_ewdr_fault", check_indexed_ewdr_fault},
        {"indexed_spctl_fault", check_indexed_spctl_fault},
        {"tile_marker_leak", check_tile_marker_leak},
        {"profile7_preserved_frame", check_profile7_preserved_frame},
        {"indexed_priority_sprite_above", check_indexed_priority_sprite_above},
        {"priority_helper_truth_table", check_priority_helper_truth_table},
        {"indexed_priority_transparent_fallthrough",
         check_indexed_priority_transparent_fallthrough},
        {"indexed_cram_live", check_indexed_cram_live},
        {"raster_sample_split", check_raster_sample_split},
        {"indexed_priority_admission_sweep", check_indexed_priority_admission_sweep},
        {"indexed_priority_bitmap_admission", check_indexed_priority_bitmap_admission},
        {"indexed_priority_prisa_fault", check_indexed_priority_prisa_fault},
        {"indexed_priority_reserved_prina_fault", check_indexed_priority_reserved_prina_fault},
        {"indexed_sprites_only_reserved_prina_fault",
         check_indexed_sprites_only_reserved_prina_fault},
        {"indexed_priority_literals", check_indexed_priority_literals},
        {"indexed_priority_midcomposition_prina", check_indexed_priority_midcomposition_prina},
        {"nbg1_dual_plane_literal", check_nbg1_dual_plane_literal},
        {"nbg1_map_base", check_nbg1_map_base},
        {"nbg1_n1on_only", check_nbg1_n1on_only},
        {"nbg1_priority_literals", check_nbg1_priority_literals},
        {"nbg1_fraction_dropped", check_nbg1_fraction_dropped},
        {"nbg1_independent_scroll", check_nbg1_independent_scroll},
        {"profile11_frame_digest", check_profile11_frame_digest},
        {"priority_three_truth_table", check_priority_three_truth_table},
        {"priority_pick_three_truth_table", check_priority_pick_three_truth_table},
        {"nbg1_n1on_off_no_fault", check_nbg1_n1on_off_no_fault},
        {"nbg1_mode_refusals", check_nbg1_mode_refusals},
        {"nbg1_conflict_refusal", check_nbg1_conflict_refusal},
        {"nbg1_bitmap_is_mode_not_conflict", check_nbg1_bitmap_is_mode_not_conflict},
        {"nbg1_conflict_retains_frame", check_nbg1_conflict_retains_frame},
        {"nbg1_prina_admission", check_nbg1_prina_admission},
        {"indexed_prina_whole_word_preserved", check_indexed_prina_whole_word_preserved},
        {"indexed_clip_negative", check_indexed_clip_negative},
        {"indexed_clip_oversurface", check_indexed_clip_oversurface},
        {"indexed_clip_vertical", check_indexed_clip_vertical},
        {"indexed_clip_oversurface_y", check_indexed_clip_oversurface_y},
        {"profile7_clip_fault_preserved", check_profile7_clip_fault_preserved},
    };
    const size_t count = sizeof cases / sizeof cases[0];
    int passed = 1;

    printf("1..%zu\n", count);
    for (size_t i = 0; i < count; ++i) {
        const int ok = cases[i].run();
        printf("%sok %zu - %s\n", ok ? "" : "not ", i + 1, cases[i].name);
        passed = passed && ok;
    }
    if (passed) puts("sprite_profile_contract: PASS");
    return passed ? 0 : 1;
}
