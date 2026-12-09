/* Public-API and private-seam contract for the profile-7 tile plane (Phase 29).
 * Guest programs are hand-encoded opcode streams (encoding copied from
 * tests/tile_profile_cram_contract.c, not the file); they drive the register
 * window, colour RAM, VDP2 VRAM and the VDP1 graphics pipeline through the
 * public bus. The pure 4bpp cell / one-word PNT decode and the 320x224 render
 * sit behind the private src/vdp2.h seam. Links the public library. */
#include "virtuasaturn/core.h"
#include "../src/vdp2.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(c) do { if (!(c)) { fprintf(stderr,"tile_plane_contract:%d: %s\n",__LINE__,#c); return 0; } } while (0)
#define BASE UINT32_C(0x06004000)
#define TILE VS_PROFILE_DIRECT_LOAD_SH2_TILE
#define REG UINT32_C(0x05f80000)
#define VRAM UINT32_C(0x05e00000)
#define CRAM UINT32_C(0x25f00000)
#define FRAME_BYTES ((size_t)320U * (size_t)224U * 2U)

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

/* The pinned tile tuple plus the three VDP1-triple registers the composition
 * admission checks (SPCTL/PRISA/CCCTL). SCXIN0=128, SCYIN0=0 put output pixel
 * (1,0) on PNT cell 16 (byte 0x20), the non-aliasing test layout. */
static void write_tile_tuple(void)
{
    store(REG + 0x000, 0x8000, W_WORD); /* TVMD: display on */
    store(REG + 0x00e, 0x0000, W_WORD); /* RAMCTL: mode 0 */
    store(REG + 0x010, 0x04ef, W_WORD); /* CYCA0L: cell-mode cycle tuple */
    store(REG + 0x012, 0xffff, W_WORD); /* CYCA0U */
    store(REG + 0x018, 0xffff, W_WORD); /* CYCB0L */
    store(REG + 0x01a, 0xffff, W_WORD); /* CYCB0U */
    store(REG + 0x020, 0x0001, W_WORD); /* BGON: N0ON, N0TPON clear */
    store(REG + 0x028, 0x0000, W_WORD); /* CHCTLA: 16-colour cell, 1x1 */
    store(REG + 0x030, 0x8000, W_WORD); /* PNCN0: one word */
    store(REG + 0x03a, 0x0000, W_WORD); /* PLSZ: 1x1 page */
    store(REG + 0x03c, 0x0000, W_WORD); /* MPOFN */
    store(REG + 0x040, 0x0000, W_WORD); /* MPABN0 */
    store(REG + 0x042, 0x0000, W_WORD); /* MPCDN0 */
    store(REG + 0x070, 128, W_WORD);    /* SCXIN0 */
    store(REG + 0x074, 0, W_WORD);      /* SCYIN0 */
    store(REG + 0x078, 0x0001, W_WORD); /* ZMXIN0 */
    store(REG + 0x07a, 0x0000, W_WORD); /* ZMXDN0 */
    store(REG + 0x07c, 0x0001, W_WORD); /* ZMYIN0 */
    store(REG + 0x07e, 0x0000, W_WORD); /* ZMYDN0 */
    store(REG + 0x0e4, 0x0000, W_WORD); /* CRAOFA */
    store(REG + 0x0f8, 0x0001, W_WORD); /* PRINA */
    store(REG + 0x0e0, 0x0020, W_WORD); /* SPCTL */
    store(REG + 0x0f0, 0x0002, W_WORD); /* PRISA */
    store(REG + 0x0ec, 0x0000, W_WORD); /* CCCTL */
}

/* Drive the VDP1 graphics pipeline to composition with an empty sprite command
 * list (record 0 word 0 = 0x8000 ends the list before any sprite is drawn). */
static void drive_composition(void)
{
    store(UINT32_C(0x05c00000), 0x8000, W_WORD); /* empty command list */
    store(UINT32_C(0x05d00006), 0x83e0, W_WORD); /* erase fill (front surface) */
    store(UINT32_C(0x05d00008), 0x0000, W_WORD); /* erase left/top */
    store(UINT32_C(0x05d0000a), 0x0200, W_WORD); /* erase right */
    store(UINT32_C(0x05d00004), 0x0001, W_WORD); /* FETCH */
    nops(20U);
    store(UINT32_C(0x05d00002), 0x0002, W_WORD); /* ERASE */
    nops(10U);
    store(UINT32_C(0x05d00002), 0x0003, W_WORD); /* COMPOSING */
}

/* Run the loaded guest in bounded chunks until a published frame exists. */
static int run_to_frame(vs_instance *m, uint8_t *pixels, vs_video_frame_info *info)
{
    vs_advance_result r;
    for (unsigned call = 0; call < 64U; ++call) {
        if (vs_instance_advance(m, 4096, &r) != VS_OK) return 0;
        if (r.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT) {
            fprintf(stderr, "tile_plane_contract: fault kind %d pc %08x opcode %04x address %08x\n",
                    (int)r.fault_kind, (unsigned)r.fault_pc, (unsigned)r.fault_opcode,
                    (unsigned)r.fault_address);
            return 0;
        }
        if (vs_instance_copy_video_frame(m, pixels, FRAME_BYTES, info) == VS_OK) return 1;
    }
    fprintf(stderr, "tile_plane_contract: no frame after %llu ticks\n",
            (unsigned long long)r.total_ticks);
    return 0;
}

/* One literal pixel end to end: a PNT-zero cell decodes to character 0 (the
 * all-zero PNT table at VRAM 0..31) and is transparent; the tested PNT word at
 * cell 16 points at character 0x100 whose cell word +00H has dot 1 set, so only
 * output pixel (1,0) is the CRAM colour and everything else is transparent. */
static int check_literal_pixel(void)
{
    const uint32_t cram_stored = UINT32_C(0x841f); /* CC set; render masks 0x7fff */
    vs_instance *m = NULL;
    uint8_t *pixels = malloc(FRAME_BYTES);
    vs_video_frame_info info;
    int ok = 0;

    CHECK(pixels != NULL);
    CHECK(vs_instance_create(TILE, &m) == VS_OK);
    begin();
    write_tile_tuple();
    store(CRAM + 2U, cram_stored, W_WORD); /* CRAM[1]: palette 0, dot 1 */
    store(VRAM + 0x2000U, 0x0100, W_WORD); /* char 0x100 cell word +00H: dot 1 = 1 */
    store(VRAM + 0x20U, 0x0100, W_WORD);   /* PNT cell 16: palette 0, char 0x100 */
    drive_composition();
    CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
    CHECK(run_to_frame(m, pixels, &info));
    CHECK(info.width == 320U && info.height == 224U && info.row_stride_bytes == 640U);
    CHECK(info.frame_id == 1U);
    CHECK(frame_word(pixels, 1U, 0U, (uint16_t)(cram_stored & 0x7fffU)));
    CHECK(frame_word(pixels, 0U, 0U, 0x0000)); /* dot 0 transparent */
    CHECK(frame_word(pixels, 2U, 0U, 0x0000));
    CHECK(frame_word(pixels, 0U, 1U, 0x0000));
    ok = 1;
    (void)vs_instance_destroy(&m);
    free(pixels);
    return ok;
}

/* N0ON clear makes the plane transparent. The public loop skips the pre-render
 * when BGON bit 0 is clear, so exercise the sampler's own branch directly. */
static int check_render_transparent(void)
{
    static vs_vdp2 state;
    static uint8_t vram[0x40000];
    static uint8_t scratch[320U * 224U * 2U];

    vs_vdp2_reset(&state);
    memset(vram, 0, sizeof vram);
    memset(scratch, 0xa5, sizeof scratch);
    vram[0x20] = 0x01; /* PNT cell 16 -> char 0x100, palette 0 */
    vram[0x2000] = 0x01; /* char 0x100 cell: dot 1 = 1 */
    CHECK(vs_vdp2_tile_render(&state, vram, sizeof vram, 128, 0, 0x0000, scratch) ==
          VS_GUEST_FAULT_NONE);
    for (size_t i = 0; i < sizeof scratch; ++i) CHECK(scratch[i] == 0U);
    return 1;
}

typedef struct { const char *name; int (*run)(void); } check_case;

int main(void)
{
    static const check_case cases[] = {
        {"literal_pixel", check_literal_pixel},
        {"render_transparent", check_render_transparent},
    };
    const size_t count = sizeof cases / sizeof cases[0];
    int passed = 1;
    printf("1..%zu\n", count);
    for (size_t i = 0; i < count; ++i) {
        const int ok = cases[i].run();
        printf("%sok %zu - %s\n", ok ? "" : "not ", i + 1, cases[i].name);
        passed = passed && ok;
    }
    if (passed) puts("tile_plane_contract: PASS");
    return passed ? 0 : 1;
}
