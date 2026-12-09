/* Public-API and private-seam contract for provisional profile 7
 * (direct-load-sh2-tile-provisional): the tile capability query, the colour-RAM
 * window at 0x05F00000/0x25F00000, the mode-0 first-half mirror, typed CRAM
 * faults and the pure CC/B/G/R decode and palette-index helpers. Guest programs
 * are hand-encoded opcode streams (encoding copied from tests/audio_access_contract.c,
 * not the file). Links the public library plus the private src/vdp2.h seam. */
#include "virtuasaturn/core.h"
#include "../src/vdp2.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(c) do { if (!(c)) { fprintf(stderr,"tile_profile_cram_contract:%d: %s\n",__LINE__,#c); return 0; } } while (0)
#define BASE UINT32_C(0x06004000)
#define RESULT UINT32_C(0x06008000)
#define TILE VS_PROFILE_DIRECT_LOAD_SH2_TILE
#define CRAM UINT32_C(0x25f00000)
#define RAMCTL UINT32_C(0x05f80000 + 0x00e)

/* MOV.x width codes: the low nibble of 0x2nm0..2 stores and 0x6nm0..2 loads. */
enum { W_BYTE = 0, W_WORD = 1, W_LONG = 2 };

static uint16_t words[1024];
static size_t cursor, loads[256], literal_count, fetch_count;
static uint32_t literals[256];
static uint8_t image[4096];

static int encode_bad; /* a word or literal did not fit; finish() then refuses */

static void begin(void) { cursor = literal_count = fetch_count = 0; encode_bad = 0; }
static void emit(uint16_t word)
{
    if (cursor < sizeof words / sizeof words[0]) words[cursor++] = word;
    else encode_bad = 1;
}
/* MOV.L @(disp,PC),Rn; the displacement is fixed up when the pool is appended. */
static void literal(unsigned reg, uint32_t value)
{
    if (literal_count >= sizeof literals / sizeof literals[0]) {
        encode_bad = 1;
        return;
    }
    loads[literal_count] = cursor;
    literals[literal_count++] = value;
    emit((uint16_t)(0xd000U | (reg << 8)));
}
/* Three instructions: R1 = address, R0 = value, MOV.x R0,@R1. Returns the
 * word index of the store. */
static size_t store(uint32_t address, uint32_t value, unsigned width)
{
    size_t at;
    literal(1, address);
    literal(0, value);
    at = cursor;
    emit((uint16_t)(0x2100U | width));
    return at;
}
/* MOV.x @R1,R0 (sign-extending), then MOV.L R0 to the next result slot at
 * RESULT + 4 * i. Returns the word index of the load. */
static size_t fetch(uint32_t address, unsigned width)
{
    size_t at;
    literal(1, address);
    at = cursor;
    emit((uint16_t)(0x6010U | width));
    literal(1, RESULT + 4U * (uint32_t)fetch_count++);
    emit(0x2102);
    return at;
}
/* BRA self plus NOP, then the 4-byte aligned literal pool. */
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
    return cursor * 2U;
}
static int load(vs_instance *m, size_t size)
{
    return size != 0 && vs_instance_load_direct(m, image, size, BASE, BASE) == VS_OK;
}

/* Address of the instruction at word index, for fault_pc checks. */
static uint32_t pc_of(size_t word_index) { return BASE + (uint32_t)(word_index * 2U); }

/* Run a loaded program to completion and require the single access at word
 * index access to fault with kind at address, with pc/opcode/address provenance. */
static int expect_fault(vs_profile_id profile, size_t size, size_t access, uint32_t opcode,
                        vs_guest_fault_kind kind, uint32_t address, const char *what)
{
    vs_instance *m = NULL;
    vs_advance_result r = {0};
    int ok = 0;

    if (vs_instance_create(profile, &m) != VS_OK) return 0;
    if (load(m, size) && vs_instance_advance(m, 4096, &r) == VS_OK &&
        r.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT && r.fault_kind == kind &&
        r.fault_pc == pc_of(access) && r.fault_opcode == opcode && r.fault_address == address &&
        r.fault_pc_valid && r.fault_opcode_valid && r.fault_address_valid) {
        ok = 1;
    } else {
        fprintf(stderr, "tile_profile_cram_contract: fault %s stop %d kind %d pc %08x opcode %04x "
                "address %08x\n", what, (int)r.stop_reason, (int)r.fault_kind, (unsigned)r.fault_pc,
                (unsigned)r.fault_opcode, (unsigned)r.fault_address);
    }
    (void)vs_instance_destroy(&m);
    return ok;
}

static uint32_t read_u32(const vs_instance *m, uint32_t address)
{
    uint8_t b[4] = {0xa5, 0xa5, 0xa5, 0xa5};
    if (vs_instance_read_memory(m, address, b, sizeof b) != VS_OK) return UINT32_C(0xdeadbeef);
    return ((uint32_t)b[0] << 24) | ((uint32_t)b[1] << 16) | ((uint32_t)b[2] << 8) | b[3];
}

/* The appended CRAM fault kinds sit at 21-22 with no renumbering. */
static int check_fault_ordinals(void)
{
    CHECK(VS_GUEST_FAULT_SCU_UNIMPLEMENTED == 20);
    CHECK(VS_GUEST_FAULT_CRAM_ACCESS_WIDTH == 21);
    CHECK(VS_GUEST_FAULT_CRAM_UNSUPPORTED == 22);
    return 1;
}

/* Profile 7 exists, names itself one way, and reports the pinned tile fields. */
static int check_profile_identity(void)
{
    vs_profile_info p7;
    vs_vdp2_tile_profile_info info, before;

    CHECK(VS_PROFILE_DIRECT_LOAD_SH2_TILE == 7);
    CHECK(vs_profile_get(TILE, &p7) == VS_OK);
    CHECK(p7.name != NULL && strcmp(p7.name, "direct-load-sh2-tile-provisional") == 0);
    CHECK(p7.machine != NULL && strstr(p7.machine, "built on profile 6") != NULL);
    CHECK(!p7.retail_ipl_available && !p7.firmware_boot_available && !p7.disc_boot_available);

    CHECK(vs_vdp2_tile_profile_get(TILE, &info) == VS_OK);
    CHECK(info.tile_plane_available == 1 && info.color_ram_available == 1);
    CHECK(info.cell_width == 8 && info.cell_height == 8);
    CHECK(info.bits_per_dot == 4 && info.colors == 16 && info.cram_entries == 2048);
    CHECK(info.palette_bits == 7 && info.dot_bits == 4);
    CHECK(info.plane_width_cells == 64 && info.plane_height_cells == 64);
    CHECK(info.integer_scroll_available == 1 && info.priority_under_sprites == 1);
    CHECK(info.unavailable_features == (VS_VDP2_TILE_UNAVAILABLE_RENDER |
                                        VS_VDP2_TILE_UNAVAILABLE_HARDWARE_TIMING));
    CHECK(info.hardware_timing_qualified == 0);

    /* Required pointer first, then the profile check; output unchanged on refusal. */
    CHECK(vs_vdp2_tile_profile_get(TILE, NULL) == VS_INVALID_ARGUMENT);
    memset(&info, 0xa5, sizeof info);
    memcpy(&before, &info, sizeof info);
    CHECK(vs_vdp2_tile_profile_get(VS_PROFILE_DIRECT_LOAD_SH2, &info) == VS_UNSUPPORTED);
    CHECK(memcmp(&info, &before, sizeof info) == 0);
    return 1;
}

/* Profile 7 inherits profile-6 CPU state (the guard is the predicate, not 6). */
static int check_cpu_state_inheritance(void)
{
    vs_instance *m = NULL;
    vs_cpu_state state;
    int ok = 0;

    CHECK(vs_instance_create(TILE, &m) == VS_OK);
    if (vs_instance_get_cpu_state(m, &state) == VS_OK) ok = 1;
    (void)vs_instance_destroy(&m);
    return ok;
}

/* A first-half word store is mirrored into the second half at write time, so a
 * read of the mirrored address returns the stored literal. */
static int check_cram_mirror_word(void)
{
    vs_instance *m = NULL;
    vs_advance_result r;
    int ok = 0;

    CHECK(vs_instance_create(TILE, &m) == VS_OK);
    begin();
    (void)store(CRAM, 0x1234, W_WORD);
    (void)fetch(CRAM + 0x800U, W_WORD);
    if (!load(m, finish())) goto done;
    if (vs_instance_advance(m, 4096, &r) != VS_OK || r.stop_reason != VS_ADVANCE_STOP_BUDGET_EXHAUSTED ||
        r.fault_kind != VS_GUEST_FAULT_NONE) {
        fprintf(stderr, "tile_profile_cram_contract: mirror stop %d kind %d pc %08x address %08x\n",
                (int)r.stop_reason, (int)r.fault_kind, (unsigned)r.fault_pc, (unsigned)r.fault_address);
        goto done;
    }
    if (read_u32(m, RESULT) != UINT32_C(0x00001234)) goto done;
    ok = 1;
done:
    (void)vs_instance_destroy(&m);
    return ok;
}

/* Byte width, a misaligned word (reported by sh2.c's pre-check) and a word with
 * CRMD != 0 each fault typed at the accessing instruction. */
static int check_cram_faults(void)
{
    size_t at;

    begin();
    at = store(CRAM, 0x12, W_BYTE);
    CHECK(expect_fault(TILE, finish(), at, 0x2100U, VS_GUEST_FAULT_CRAM_ACCESS_WIDTH, CRAM, "byte"));

    begin();
    at = store(CRAM + 1U, 0x1234, W_WORD);
    CHECK(expect_fault(TILE, finish(), at, 0x2101U, VS_GUEST_FAULT_DATA_ALIGNMENT, CRAM + 1U,
                       "misaligned"));

    begin();
    (void)store(RAMCTL, 0x1000, W_WORD);
    at = store(CRAM, 0x1234, W_WORD);
    CHECK(expect_fault(TILE, finish(), at, 0x2101U, VS_GUEST_FAULT_CRAM_UNSUPPORTED, CRAM, "crmd"));

    /* The read path refuses the same way: byte width and CRMD != 0. */
    begin();
    at = fetch(CRAM, W_BYTE);
    CHECK(expect_fault(TILE, finish(), at, 0x6010U, VS_GUEST_FAULT_CRAM_ACCESS_WIDTH, CRAM,
                       "byte read"));

    begin();
    (void)store(RAMCTL, 0x1000, W_WORD);
    at = fetch(CRAM, W_WORD);
    CHECK(expect_fault(TILE, finish(), at, 0x6011U, VS_GUEST_FAULT_CRAM_UNSUPPORTED, CRAM,
                       "crmd read"));
    return 1;
}

/* Direct-seam refusals change no state: a pre-filled CRAM is byte-identical
 * after every refused write/read, and the span bound rejects 4 bytes at 0xFFE. */
static int check_seam_refusals(void)
{
    static vs_vdp2 v, before;
    uint32_t fault = 0, value = 0;

    vs_vdp2_reset(&v);
    CHECK(vs_vdp2_cram_write(&v, CRAM, 4U, UINT32_C(0xabcd1234), 0U, &fault) == VS_GUEST_FAULT_NONE);
    memcpy(&before, &v, sizeof v);

    CHECK(vs_vdp2_cram_write(&v, CRAM, 1U, 0x12U, 0U, &fault) == VS_GUEST_FAULT_CRAM_ACCESS_WIDTH);
    CHECK(memcmp(&v, &before, sizeof v) == 0);
    CHECK(vs_vdp2_cram_read(&v, CRAM, 1U, 0U, &value, &fault) == VS_GUEST_FAULT_CRAM_ACCESS_WIDTH);
    CHECK(memcmp(&v, &before, sizeof v) == 0);

    CHECK(vs_vdp2_cram_write(&v, CRAM, 2U, 0x1234U, 1U, &fault) == VS_GUEST_FAULT_CRAM_UNSUPPORTED);
    CHECK(memcmp(&v, &before, sizeof v) == 0);
    CHECK(vs_vdp2_cram_read(&v, CRAM, 2U, 1U, &value, &fault) == VS_GUEST_FAULT_CRAM_UNSUPPORTED);
    CHECK(memcmp(&v, &before, sizeof v) == 0);

    CHECK(vs_vdp2_cram_in_window(CRAM + 0xffeU, 4U) == 0);
    CHECK(vs_vdp2_cram_write(&v, CRAM + 0xffeU, 4U, 0U, 0U, &fault) ==
          VS_GUEST_FAULT_CRAM_ACCESS_WIDTH);
    CHECK(memcmp(&v, &before, sizeof v) == 0);

    /* Reset zeroes every entry. */
    vs_vdp2_reset(&v);
    CHECK(vs_vdp2_cram_read(&v, CRAM, 2U, 0U, &value, &fault) == VS_GUEST_FAULT_NONE && value == 0);
    return 1;
}

/* CRAM reads zero after direct load, before any write. */
static int check_cram_zero_after_load(void)
{
    vs_instance *m = NULL;
    vs_advance_result r;
    int ok = 0;

    CHECK(vs_instance_create(TILE, &m) == VS_OK);
    begin();
    (void)fetch(CRAM, W_WORD);
    if (!load(m, finish())) goto done;
    if (vs_instance_advance(m, 4096, &r) != VS_OK || r.stop_reason != VS_ADVANCE_STOP_BUDGET_EXHAUSTED ||
        r.fault_kind != VS_GUEST_FAULT_NONE) goto done;
    if (read_u32(m, RESULT) != 0U) goto done;
    ok = 1;
done:
    (void)vs_instance_destroy(&m);
    return ok;
}

/* A longword store then a read from the mirrored address reconstructs both
 * half-words: (cram[index] << 16) | cram[index + 1] with the mirror applied. */
static int check_cram_longword(void)
{
    vs_instance *m = NULL;
    vs_advance_result r;
    int ok = 0;

    CHECK(vs_instance_create(TILE, &m) == VS_OK);
    begin();
    (void)store(CRAM, UINT32_C(0xabcd1234), W_LONG);
    (void)fetch(CRAM + 0x800U, W_LONG);
    if (!load(m, finish())) goto done;
    if (vs_instance_advance(m, 4096, &r) != VS_OK || r.stop_reason != VS_ADVANCE_STOP_BUDGET_EXHAUSTED ||
        r.fault_kind != VS_GUEST_FAULT_NONE) goto done;
    if (read_u32(m, RESULT) != UINT32_C(0xabcd1234)) goto done;
    ok = 1;
done:
    (void)vs_instance_destroy(&m);
    return ok;
}

/* Pure entry decode: CC bit 15, B 14-10, G 9-5, R 4-0. */
static int check_decode(void)
{
    uint32_t cc, b, g, r;
    const uint16_t entry = (uint16_t)(UINT16_C(0x8000) | (UINT16_C(0x15) << 10) |
                                      (UINT16_C(0x0a) << 5) | UINT16_C(0x1f));

    vs_vdp2_cram_decode(entry, &cc, &b, &g, &r);
    CHECK(cc == 1 && b == 0x15U && g == 0x0aU && r == 0x1fU);
    vs_vdp2_cram_decode(0, &cc, &b, &g, &r);
    CHECK(cc == 0 && b == 0 && g == 0 && r == 0);
    return 1;
}

/* Pure palette index: palette * 16 + dot with a 7-bit palette and 4-bit dot;
 * dot 0 is the transparent code. */
static int check_palette(void)
{
    CHECK(vs_vdp2_palette_index(0x7fU, 0xfU) == 0x7fU * 16U + 0xfU);
    CHECK(vs_vdp2_palette_index(0, 0) == 0);
    CHECK(vs_vdp2_palette_index(1, 0) == 16);
    CHECK(vs_vdp2_palette_index(0x20U, 0U) == 0x200U);
    return 1;
}

/* Profiles 1-6 and any unknown id are refused with output unchanged; the NULL
 * pointer is reported before the profile check. */
static int check_profile_refusals(void)
{
    vs_vdp2_tile_profile_info info, before;

    for (int id = 1; id <= 6; ++id) {
        memset(&info, 0xa5, sizeof info);
        memcpy(&before, &info, sizeof info);
        CHECK(vs_vdp2_tile_profile_get((vs_profile_id)id, &info) == VS_UNSUPPORTED);
        CHECK(memcmp(&info, &before, sizeof info) == 0);
    }
    memset(&info, 0xa5, sizeof info);
    memcpy(&before, &info, sizeof info);
    CHECK(vs_vdp2_tile_profile_get((vs_profile_id)99, &info) == VS_UNSUPPORTED);
    CHECK(memcmp(&info, &before, sizeof info) == 0);
    CHECK(vs_vdp2_tile_profile_get(TILE, NULL) == VS_INVALID_ARGUMENT);
    return 1;
}

/* The direct-load family (profiles 3-6) never enters the CRAM window: a guest
 * store there falls through to the existing DATA_RANGE path, never a CRAM kind.
 * Profiles 1-2 cannot load this WorkRAM-H image at all; their refusal is the
 * query/loader path covered by check_profile_refusals and the profile contract. */
static int check_profiles_1_6_cram(void)
{
    for (int id = 3; id <= 6; ++id) {
        size_t at;
        begin();
        at = store(CRAM, 0x1234, W_WORD);
        CHECK(expect_fault((vs_profile_id)id, finish(), at, 0x2101U,
                           VS_GUEST_FAULT_DATA_RANGE, CRAM, "profiles_1_6_cram"));
    }
    return 1;
}

typedef struct { const char *name; int (*run)(void); } check_case;

int main(void)
{
    static const check_case cases[] = {
        {"fault_ordinals", check_fault_ordinals},
        {"profile_identity", check_profile_identity},
        {"cpu_state_inheritance", check_cpu_state_inheritance},
        {"cram_mirror_word", check_cram_mirror_word},
        {"cram_faults", check_cram_faults},
        {"seam_refusals", check_seam_refusals},
        {"cram_zero_after_load", check_cram_zero_after_load},
        {"cram_longword", check_cram_longword},
        {"decode", check_decode},
        {"palette", check_palette},
        {"profile_refusals", check_profile_refusals},
        {"profiles_1_6_cram", check_profiles_1_6_cram},
    };
    const size_t count = sizeof cases / sizeof cases[0];
    int passed = 1;
    printf("1..%zu\n", count);
    for (size_t i = 0; i < count; ++i) {
        const int ok = cases[i].run();
        printf("%sok %zu - %s\n", ok ? "" : "not ", i + 1, cases[i].name);
        passed = passed && ok;
    }
    if (passed) puts("tile_profile_cram_contract: PASS");
    return passed ? 0 : 1;
}
