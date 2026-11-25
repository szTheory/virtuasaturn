/* Public-API contract for profile-5 SCSP access: sound RAM and register words
 * reached by guest stores and loads, the literal fault table, write-only
 * read-back, host reads, SNDON and reset gating. Links only the public library;
 * guest programs are hand-encoded opcode streams (encoding copied from
 * tests/smpc_contract.c, not the file). */
#include "virtuasaturn/core.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(c) do { if (!(c)) { fprintf(stderr,"audio_access_contract:%d: %s\n",__LINE__,#c); return 0; } } while (0)
#define BASE UINT32_C(0x06004000)
#define RESULT UINT32_C(0x06008000)
#define AUDIO VS_PROFILE_DIRECT_LOAD_AUDIO
#define RAM UINT32_C(0x25a00000)
#define REG UINT32_C(0x25b00000)
#define COMMON UINT32_C(0x25b00400)

/* MOV.x width codes: the low nibble of 0x2nm0..2 stores and 0x6nm0..2 loads. */
enum { W_BYTE = 0, W_WORD = 1, W_LONG = 2 };

static uint16_t words[1024];
static size_t cursor, loads[256], literal_count, fetch_count;
static uint32_t literals[256];
static uint8_t image[4096];
static int16_t samples[2 * 256];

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
/* Counted delay of 2 + 3n ticks using only MOV #imm, ADD #imm, CMP/EQ and BF:
 * R4 = n, R3 = 0, then ADD #1,R3; CMP/EQ R4,R3; BF back to the ADD. */
static void pad(uint32_t n)
{
    literal(4, n);
    emit(0xe300);
    emit(0x7301);
    emit(0x3340);
    emit(0x8bfc);
}
/* BRA self plus NOP, then the 4-byte aligned literal pool. Returns 0 when a
 * displacement exceeds the 8-bit MOV.L reach, the buffers would overflow, or a
 * word or literal was dropped (review IN-05: a dropped MOV.L shifts the program). */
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
/* Address of the instruction at word index, for fault_pc checks. */
static uint32_t pc_of(size_t word_index) { return BASE + (uint32_t)(word_index * 2U); }

static int load(vs_instance *m, size_t size)
{
    return size != 0 && vs_instance_load_direct(m, image, size, BASE, BASE) == VS_OK;
}

static int drain(vs_instance *m, vs_audio_read_info *info)
{
    memset(samples, 0x5a, sizeof samples);
    return vs_instance_audio_read(m, samples, 256, info) == VS_OK;
}

static int all_zero(const uint8_t *bytes, size_t size)
{
    for (size_t i = 0; i < size; ++i) if (bytes[i] != 0) return 0;
    return 1;
}

static uint32_t read_u32(const vs_instance *m, uint32_t address)
{
    uint8_t b[4] = {0xa5, 0xa5, 0xa5, 0xa5};
    if (vs_instance_read_memory(m, address, b, sizeof b) != VS_OK) return UINT32_C(0xdeadbeef);
    return ((uint32_t)b[0] << 24) | ((uint32_t)b[1] << 16) | ((uint32_t)b[2] << 8) | b[3];
}

/* Appended after GRAPHICS_LIMIT; values are pinned literally. */
static int check_fault_ordinals(void)
{
    CHECK(VS_GUEST_FAULT_GRAPHICS_LIMIT == 12);
    CHECK(VS_GUEST_FAULT_AUDIO_ACCESS_WIDTH == 13);
    CHECK(VS_GUEST_FAULT_AUDIO_UNADMITTED == 14);
    CHECK(VS_GUEST_FAULT_AUDIO_UNINITIALIZED == 15);
    CHECK(VS_GUEST_FAULT_AUDIO_UNSUPPORTED == 16);
    return 1;
}

/* Initialize, store two 16-bit samples, program slot 0 (KYONB, normal loop,
 * LSA 0, LEA 2, EG stub, DISDL 7 centre), MVOL Fh, then one KYONEX store. */
static size_t tracer_program(int with_init)
{
    begin();
    if (with_init) store(COMMON, 0x0200, W_WORD);
    store(RAM, 0x1234, W_WORD);
    store(RAM + 2U, 0x5678, W_WORD);
    store(REG + 0x00U, 0x0820, W_WORD);
    store(REG + 0x02U, 0x0000, W_WORD);
    store(REG + 0x04U, 0x0000, W_WORD);
    store(REG + 0x06U, 0x0002, W_WORD);
    store(REG + 0x08U, 0x001f, W_WORD);
    store(REG + 0x0aU, 0x3c1f, W_WORD);
    store(REG + 0x16U, 0xe000, W_WORD);
    store(COMMON, 0x020f, W_WORD);
    store(REG + 0x00U, 0x1820, W_WORD);
    return finish();
}

static int check_tracer_keyon(void)
{
    vs_instance *m = NULL;
    vs_advance_result r;
    vs_audio_read_info info;
    int ok = 0;
    CHECK(vs_instance_create(AUDIO, &m) == VS_OK);
    /* Twelve 3-instruction stores: KYONEX is tick 36, first sounding frame (36-1)//512 = 0. */
    if (!load(m, tracer_program(1))) goto done;
    if (vs_instance_advance(m, 4096, &r) != VS_OK || r.stop_reason != VS_ADVANCE_STOP_BUDGET_EXHAUSTED ||
        r.consumed_ticks != 4096 || r.fault_kind != VS_GUEST_FAULT_NONE) {
        fprintf(stderr, "audio_access_contract: tracer stop %d kind %d pc %08x address %08x ticks %llu\n",
                (int)r.stop_reason, (int)r.fault_kind, (unsigned)r.fault_pc, (unsigned)r.fault_address,
                (unsigned long long)r.consumed_ticks);
        goto done;
    }
    if (!drain(m, &info) || info.frames != 8 || info.first_frame_id != 0) goto done;
    for (size_t f = 0; f < 8; ++f) {
        const int16_t expected = (int16_t)((f & 1U) ? 0x5678 : 0x1234);
        if (samples[2 * f] != expected || samples[2 * f + 1] != expected) {
            fprintf(stderr, "audio_access_contract: tracer frame %zu L=%d R=%d expected %d\n",
                    f, samples[2 * f], samples[2 * f + 1], expected);
            goto done;
        }
    }
    /* Without the 0x0200 init store the first sound store faults typed and commits nothing. */
    if (!load(m, tracer_program(0))) goto done;
    if (vs_instance_advance(m, 4096, &r) != VS_OK || r.stop_reason != VS_ADVANCE_STOP_GUEST_FAULT ||
        r.fault_kind != VS_GUEST_FAULT_AUDIO_UNINITIALIZED || r.fault_pc != pc_of(2) ||
        r.fault_opcode != 0x2101 || r.fault_address != RAM || !r.fault_pc_valid ||
        !r.fault_address_valid || !r.fault_opcode_valid || r.consumed_ticks != 3) {
        fprintf(stderr, "audio_access_contract: pre-init stop %d kind %d pc %08x address %08x ticks %llu\n",
                (int)r.stop_reason, (int)r.fault_kind, (unsigned)r.fault_pc, (unsigned)r.fault_address,
                (unsigned long long)r.consumed_ticks);
        goto done;
    }
    if (!drain(m, &info) || info.frames != 0) goto done;
    ok = 1;
done:
    (void)vs_instance_destroy(&m);
    return ok;
}

/* Host views of both windows, kept static: together they are over 512 KiB. */
static uint8_t host_ram[2][0x80000];
static uint8_t host_reg[2][0xee4];

static int snapshot(const vs_instance *m, unsigned slot)
{
    return vs_instance_read_memory(m, RAM, host_ram[slot], sizeof host_ram[slot]) == VS_OK &&
           vs_instance_read_memory(m, REG, host_reg[slot], sizeof host_reg[slot]) == VS_OK;
}

enum { PRE_NONE, PRE_INIT, PRE_SF };
enum { STORE, LOAD };
typedef struct {
    vs_profile_id profile;
    unsigned prelude, direction, width;
    uint32_t address, value;
    vs_guest_fault_kind kind;
} fault_row;

#define PAD_LOOPS 200U

/* Prelude, a 602-tick delay (so the fault lands after frame 0), then the
 * single faulting access. pre_ticks counts every instruction before it. */
static size_t fault_program(const fault_row *row, size_t *access, uint64_t *pre_ticks)
{
    uint64_t ticks = 0;
    begin();
    if (row->prelude == PRE_INIT) { (void)store(COMMON, 0x0200, W_WORD); ticks += 3; }
    if (row->prelude == PRE_SF) { (void)store(UINT32_C(0x20100063), 1, W_BYTE); ticks += 3; }
    pad(PAD_LOOPS);
    ticks += 2U + 3U * PAD_LOOPS;
    if (row->direction == LOAD) { *access = fetch(row->address, row->width); ticks += 1; }
    else { *access = store(row->address, row->value, row->width); ticks += 2; }
    *pre_ticks = ticks;
    return finish();
}

/* Runs the loaded program to just before the access at word index access
 * (pre ticks), then requires that access to fault with kind at address: pc,
 * opcode and validity attribution, one consumed tick, stickiness, frames equal
 * to floor(total ticks / 512) and an unchanged host view of both windows. */
static int expect_fault(vs_profile_id profile, size_t size, size_t access, uint64_t pre, uint32_t opcode,
                        vs_guest_fault_kind kind, uint32_t address, size_t index)
{
    vs_instance *m = NULL;
    vs_advance_result r;
    vs_audio_read_info info;
    const int audio = profile == AUDIO;
    int ok = 0;
    CHECK(vs_instance_create(profile, &m) == VS_OK);
    if (!load(m, size)) goto done;
    if (vs_instance_advance(m, pre, &r) != VS_OK || r.stop_reason != VS_ADVANCE_STOP_BUDGET_EXHAUSTED ||
        r.consumed_ticks != pre) goto done;
    if (audio && !snapshot(m, 0)) goto done;
    if (vs_instance_advance(m, 4096, &r) != VS_OK || r.stop_reason != VS_ADVANCE_STOP_GUEST_FAULT ||
        r.fault_kind != kind || r.fault_pc != pc_of(access) || r.fault_opcode != opcode ||
        r.fault_address != address || !r.fault_pc_valid || !r.fault_opcode_valid ||
        !r.fault_address_valid || r.consumed_ticks != 1 || r.total_ticks != pre + 1U) {
        fprintf(stderr, "audio_access_contract: row %zu address %08x: stop %d kind %d pc %08x opcode %04x "
                "address %08x ticks %llu\n", index, (unsigned)address, (int)r.stop_reason,
                (int)r.fault_kind, (unsigned)r.fault_pc, (unsigned)r.fault_opcode,
                (unsigned)r.fault_address, (unsigned long long)r.consumed_ticks);
        goto done;
    }
    if (vs_instance_advance(m, 4096, &r) != VS_OK || r.stop_reason != VS_ADVANCE_STOP_GUEST_FAULT ||
        r.consumed_ticks != 0 || r.total_ticks != pre + 1U) goto done;
    if (audio) {
        /* A faulting tick still ticks; nothing renders after the sticky fault. */
        if (!drain(m, &info) || info.frames != (pre + 1U) / 512U || info.first_frame_id != 0) goto done;
        if (!snapshot(m, 1) || memcmp(host_ram[0], host_ram[1], sizeof host_ram[0]) != 0 ||
            memcmp(host_reg[0], host_reg[1], sizeof host_reg[0]) != 0) goto done;
    } else if (vs_instance_audio_read(m, samples, 256, &info) != VS_UNSUPPORTED) goto done;
    ok = 1;
done:
    if (!ok) fprintf(stderr, "audio_access_contract: fault row %zu failed\n", index);
    (void)vs_instance_destroy(&m);
    return ok;
}

static int run_fault_row(const fault_row *row, size_t index)
{
    size_t access = 0;
    uint64_t pre = 0;
    const size_t size = fault_program(row, &access, &pre);
    const uint32_t opcode = (row->direction == LOAD ? 0x6010U : 0x2100U) | row->width;
    return expect_fault(row->profile, size, access, pre, opcode, row->kind, row->address, index);
}

#define ROW(pre, dir, w, addr, val, k) {AUDIO, pre, dir, w, addr, val, VS_GUEST_FAULT_##k}

/* The literal fault table, rows 1-7 in precedence order. */
static int check_fault_table(void)
{
    static const fault_row rows[] = {
        /* 1: misaligned for its width, any state */
        ROW(PRE_NONE, STORE, W_WORD, RAM + 1U, 0x1234, DATA_ALIGNMENT),
        ROW(PRE_INIT, STORE, W_WORD, RAM + 1U, 0x1234, DATA_ALIGNMENT),
        ROW(PRE_NONE, LOAD, W_LONG, REG + 0x402U, 0, DATA_ALIGNMENT),
        /* 2: outside both windows */
        ROW(PRE_NONE, STORE, W_WORD, UINT32_C(0x25a80000), 0x1234, DATA_RANGE),
        ROW(PRE_INIT, LOAD, W_WORD, UINT32_C(0x25b00ee4), 0, DATA_RANGE),
        /* 3: byte or aligned long inside a window, any state */
        ROW(PRE_NONE, STORE, W_BYTE, RAM, 0x12, AUDIO_ACCESS_WIDTH),
        ROW(PRE_INIT, LOAD, W_BYTE, REG + 1U, 0, AUDIO_ACCESS_WIDTH),
        ROW(PRE_INIT, LOAD, W_LONG, COMMON, 0, AUDIO_ACCESS_WIDTH),
        /* 4: slot holes +18h..+1Eh, before init */
        ROW(PRE_NONE, STORE, W_WORD, REG + 0x18U, 0x1234, AUDIO_UNADMITTED),
        ROW(PRE_NONE, LOAD, W_WORD, REG + 0x3feU, 0, AUDIO_UNADMITTED),
        /* 5: anything but the 0x0200 write to +400 before init */
        ROW(PRE_NONE, STORE, W_WORD, RAM, 0x1234, AUDIO_UNINITIALIZED),
        ROW(PRE_NONE, STORE, W_WORD, REG + 0x06U, 0x0002, AUDIO_UNINITIALIZED),
        ROW(PRE_NONE, LOAD, W_WORD, COMMON, 0, AUDIO_UNINITIALIZED),
        ROW(PRE_NONE, STORE, W_WORD, COMMON, 0x020f, AUDIO_UNINITIALIZED),
        ROW(PRE_NONE, STORE, W_WORD, REG + 0x418U, 0x0001, AUDIO_UNINITIALIZED),
        /* 6: common words after +400, both directions */
        ROW(PRE_INIT, STORE, W_WORD, REG + 0x402U, 0x0001, AUDIO_UNSUPPORTED),
        ROW(PRE_INIT, LOAD, W_WORD, REG + 0x402U, 0, AUDIO_UNSUPPORTED),
        ROW(PRE_INIT, STORE, W_WORD, REG + 0x412U, 0x0001, AUDIO_UNSUPPORTED),
        ROW(PRE_INIT, LOAD, W_WORD, REG + 0x412U, 0, AUDIO_UNSUPPORTED),
        ROW(PRE_INIT, STORE, W_WORD, REG + 0x418U, 0x0001, AUDIO_UNSUPPORTED),
        ROW(PRE_INIT, LOAD, W_WORD, REG + 0x418U, 0, AUDIO_UNSUPPORTED),
        ROW(PRE_INIT, STORE, W_WORD, REG + 0x42aU, 0x0001, AUDIO_UNSUPPORTED),
        ROW(PRE_INIT, LOAD, W_WORD, REG + 0x42aU, 0, AUDIO_UNSUPPORTED),
        ROW(PRE_INIT, STORE, W_WORD, REG + 0xee2U, 0x0001, AUDIO_UNSUPPORTED),
        ROW(PRE_INIT, LOAD, W_WORD, REG + 0xee2U, 0, AUDIO_UNSUPPORTED),
        /* 7: +400 values other than 0x0200 and 0x020F after init */
        ROW(PRE_INIT, STORE, W_WORD, COMMON, 0x0201, AUDIO_UNSUPPORTED),
        ROW(PRE_INIT, STORE, W_WORD, COMMON, 0x020e, AUDIO_UNSUPPORTED),
        ROW(PRE_INIT, STORE, W_WORD, COMMON, 0x0300, AUDIO_UNSUPPORTED),
        ROW(PRE_INIT, STORE, W_WORD, COMMON, 0x0000, AUDIO_UNSUPPORTED),
        ROW(PRE_INIT, STORE, W_WORD, COMMON, 0x0210, AUDIO_UNSUPPORTED),
        ROW(PRE_INIT, STORE, W_WORD, COMMON, 0x0600, AUDIO_UNSUPPORTED),
    };
    int ok = 1;
    for (size_t i = 0; i < sizeof rows / sizeof rows[0]; ++i) ok = run_fault_row(&rows[i], i) && ok;
    return ok;
}

#define SLOT3 (REG + 3U * 0x20U)

/* Write-only fields read 0, other words read back as written, word stores keep
 * the low 16 bits; loads sign-extend into R0, which the guest stores to RAM. */
static int check_read_back(void)
{
    static const uint32_t expected[] = {
        0x00000000, 0x00000010, 0x00000820, 0x00000820, 0xffffe000, 0xffffbeef, 0x00001234,
    };
    vs_instance *m = NULL;
    vs_advance_result r;
    uint8_t word[2];
    int ok = 0;
    begin();
    (void)store(COMMON, 0x0200, W_WORD);
    /* 0x0200 and 0x020F stay admitted after init. */
    (void)store(COMMON, 0x020f, W_WORD);
    (void)store(COMMON, 0x0200, W_WORD);
    (void)store(COMMON, 0x020f, W_WORD);
    (void)fetch(COMMON, W_WORD);
    (void)store(SLOT3 + 0x0cU, 0x0010, W_WORD);
    (void)fetch(SLOT3 + 0x0cU, W_WORD);
    /* A complete EG-stub slot, so this KYONEX stays valid under the full validator. */
    (void)store(SLOT3 + 0x06U, 0x0001, W_WORD);
    (void)store(SLOT3 + 0x08U, 0x001f, W_WORD);
    (void)store(SLOT3 + 0x0aU, 0x3c1f, W_WORD);
    (void)store(SLOT3 + 0x00U, 0x0820, W_WORD);
    (void)fetch(SLOT3, W_WORD);
    (void)store(SLOT3 + 0x00U, 0x1820, W_WORD);
    (void)fetch(SLOT3, W_WORD);
    (void)store(SLOT3 + 0x16U, 0xffffe000, W_WORD);
    (void)fetch(SLOT3 + 0x16U, W_WORD);
    (void)store(RAM + 0x100U, 0xbeef, W_WORD);
    (void)fetch(RAM + 0x100U, W_WORD);
    (void)store(RAM + 0x102U, 0x1234, W_WORD);
    (void)fetch(RAM + 0x102U, W_WORD);
    CHECK(vs_instance_create(AUDIO, &m) == VS_OK);
    if (!load(m, finish())) goto done;
    if (vs_instance_advance(m, 4096, &r) != VS_OK || r.stop_reason != VS_ADVANCE_STOP_BUDGET_EXHAUSTED ||
        r.fault_kind != VS_GUEST_FAULT_NONE) {
        fprintf(stderr, "audio_access_contract: read_back stop %d kind %d pc %08x address %08x\n",
                (int)r.stop_reason, (int)r.fault_kind, (unsigned)r.fault_pc, (unsigned)r.fault_address);
        goto done;
    }
    for (size_t i = 0; i < sizeof expected / sizeof expected[0]; ++i) {
        const uint32_t got = read_u32(m, RESULT + 4U * (uint32_t)i);
        if (got != expected[i]) {
            fprintf(stderr, "audio_access_contract: read_back result %zu = %08x, expected %08x\n",
                    i, (unsigned)got, (unsigned)expected[i]);
            goto done;
        }
    }
    if (vs_instance_read_memory(m, SLOT3 + 0x16U, word, 2) != VS_OK || word[0] != 0xe0 || word[1] != 0) goto done;
    if (vs_instance_read_memory(m, RAM + 0x100U, word, 2) != VS_OK || word[0] != 0xbe || word[1] != 0xef) goto done;
    ok = 1;
done:
    (void)vs_instance_destroy(&m);
    return ok;
}

/* Profile 5 host reads: sound RAM bytes and the guest-view register file at any
 * alignment, no init gate, spans wholly inside one window. Profile 4 unchanged. */
static int check_host_read(void)
{
    /* As large as the oversized span below, so a regressed span check fails
     * the comparison instead of writing past caller storage (review IN-05). */
    static uint8_t span[0x80004];
    vs_instance *m = NULL;
    vs_advance_result r;
    uint8_t b[4];
    int ok = 0;
    CHECK(vs_instance_create(AUDIO, &m) == VS_OK);
    if (vs_instance_read_memory(m, RAM, b, 2) != VS_OK || b[0] || b[1]) goto done;
    if (!load(m, tracer_program(1)) || vs_instance_advance(m, 100, &r) != VS_OK ||
        r.stop_reason != VS_ADVANCE_STOP_BUDGET_EXHAUSTED) goto done;
    if (vs_instance_read_memory(m, RAM, b, 4) != VS_OK ||
        b[0] != 0x12 || b[1] != 0x34 || b[2] != 0x56 || b[3] != 0x78) goto done;
    if (vs_instance_read_memory(m, RAM + 1U, b, 3) != VS_OK || b[0] != 0x34 || b[1] != 0x56 || b[2] != 0x78) goto done;
    if (vs_instance_read_memory(m, RAM + 3U, b, 1) != VS_OK || b[0] != 0x78) goto done;
    /* KYONEX bit 12 of +00 reads 0; +06 and +16 read back. */
    if (vs_instance_read_memory(m, REG, b, 2) != VS_OK || b[0] != 0x08 || b[1] != 0x20) goto done;
    if (vs_instance_read_memory(m, REG + 1U, b, 1) != VS_OK || b[0] != 0x20) goto done;
    if (vs_instance_read_memory(m, REG + 0x06U, b, 2) != VS_OK || b[0] != 0x00 || b[1] != 0x02) goto done;
    if (vs_instance_read_memory(m, REG + 0x16U, b, 2) != VS_OK || b[0] != 0xe0 || b[1] != 0x00) goto done;
    /* +400 holds only write-only fields; it reads 0 after 0x020F. */
    memset(b, 0xa5, sizeof b);
    if (vs_instance_read_memory(m, COMMON, b, 2) != VS_OK || b[0] || b[1]) goto done;
    if (vs_instance_read_memory(m, UINT32_C(0x25a7fffe), b, 2) != VS_OK) goto done;
    if (vs_instance_read_memory(m, UINT32_C(0x25b00ee2), b, 2) != VS_OK || b[0] || b[1]) goto done;
    /* A span leaving a window is refused and writes nothing. */
    memset(b, 0xa5, sizeof b);
    memset(span, 0xa5, sizeof span);
    if (vs_instance_read_memory(m, UINT32_C(0x25a7ffff), b, 2) != VS_INVALID_ARGUMENT ||
        vs_instance_read_memory(m, UINT32_C(0x25b00ee3), b, 2) != VS_INVALID_ARGUMENT ||
        vs_instance_read_memory(m, UINT32_C(0x25b00ee4), b, 1) != VS_INVALID_ARGUMENT ||
        vs_instance_read_memory(m, UINT32_C(0x25a7fffc), span, sizeof span) != VS_INVALID_ARGUMENT ||
        b[0] != 0xa5 || b[1] != 0xa5 || span[0] != 0xa5 || span[3] != 0xa5) goto done;
    (void)vs_instance_destroy(&m);
    /* Profile 4: the windows stay unreadable and a guest store is DATA_RANGE. */
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_GRAPHICS, &m) == VS_OK);
    memset(b, 0xa5, sizeof b);
    if (vs_instance_read_memory(m, RAM, b, 2) != VS_INVALID_ARGUMENT ||
        vs_instance_read_memory(m, REG, b, 2) != VS_INVALID_ARGUMENT || b[0] != 0xa5) goto done;
    begin();
    const size_t at = store(RAM, 0x1234, W_WORD);
    if (!load(m, finish()) || vs_instance_advance(m, 4096, &r) != VS_OK ||
        r.stop_reason != VS_ADVANCE_STOP_GUEST_FAULT || r.fault_kind != VS_GUEST_FAULT_DATA_RANGE ||
        r.fault_pc != pc_of(at) || r.fault_address != RAM) goto done;
    ok = 1;
done:
    (void)vs_instance_destroy(&m);
    return ok;
}

/* SNDON/SNDOFF COMREG stores fault on profile 5 only, regardless of SMPC state. */
static int check_sndon(void)
{
    static const fault_row rows[] = {
        {AUDIO, PRE_NONE, STORE, W_BYTE, UINT32_C(0x2010001f), 0x06, VS_GUEST_FAULT_AUDIO_UNSUPPORTED},
        {AUDIO, PRE_NONE, STORE, W_BYTE, UINT32_C(0x2010001f), 0x07, VS_GUEST_FAULT_AUDIO_UNSUPPORTED},
        {AUDIO, PRE_SF, STORE, W_BYTE, UINT32_C(0x2010001f), 0x06, VS_GUEST_FAULT_AUDIO_UNSUPPORTED},
        {AUDIO, PRE_INIT, STORE, W_BYTE, UINT32_C(0x2010001f), 0x07, VS_GUEST_FAULT_AUDIO_UNSUPPORTED},
        {VS_PROFILE_DIRECT_LOAD_GRAPHICS, PRE_NONE, STORE, W_BYTE, UINT32_C(0x2010001f), 0x06,
         VS_GUEST_FAULT_DATA_RANGE},
        {VS_PROFILE_DIRECT_LOAD_GRAPHICS, PRE_SF, STORE, W_BYTE, UINT32_C(0x2010001f), 0x07,
         VS_GUEST_FAULT_DATA_RANGE},
    };
    int ok = 1;
    for (size_t i = 0; i < sizeof rows / sizeof rows[0]; ++i) ok = run_fault_row(&rows[i], 100U + i) && ok;
    return ok;
}

/* Slot words +02, +04 and +06 with a valid EG stub and centre DISDL 7, then +00
 * (KYONB and format bits, no KYONEX). 21 ticks. */
static void program_slot(uint32_t slot, uint16_t w00, uint16_t w02, uint16_t w04, uint16_t w06)
{
    const uint32_t at = REG + slot * 0x20U;
    (void)store(at + 0x02U, w02, W_WORD);
    (void)store(at + 0x04U, w04, W_WORD);
    (void)store(at + 0x06U, w06, W_WORD);
    (void)store(at + 0x08U, 0x001f, W_WORD);
    (void)store(at + 0x0aU, 0x3c1f, W_WORD);
    (void)store(at + 0x16U, 0xe000, W_WORD);
    (void)store(at + 0x00U, w00, W_WORD);
}

/* KYONEX refuses a slot it would start whose SA/LSA/LEA could index past sound
 * RAM: AUDIO_UNSUPPORTED naming the lowest offending word of the lowest such
 * slot, pc the KYONEX store, and nothing committed, including the staged +00
 * word (the host view is unchanged and +00 keeps its prior unkeyed value). */
static int check_kyonex_refusal(void)
{
    typedef struct { uint32_t slot; uint16_t w00, w02, w04, w06; uint32_t offender; } kyonex_case;
    static const kyonex_case cases[] = {
        {0, 0x0820, 0x0001, 0x0000, 0x0002, 0x02},  /* 16-bit SA odd */
        {1, 0x0820, 0x0000, 0x0002, 0x0002, 0x04},  /* normal loop with LSA >= LEA */
        {2, 0x0800, 0x0000, 0x0000, 0x0000, 0x06},  /* LEA 0 */
        {3, 0x0827, 0xfffe, 0x0000, 0x0002, 0x06},  /* 16-bit SA 0x7FFFE + 2 words past RAM */
        {31, 0x0817, 0xffff, 0x0000, 0x0002, 0x06}, /* 8-bit SA 0x7FFFF + 2 bytes past RAM */
    };
    uint8_t w[2];
    int ok = 1;
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        const kyonex_case *c = &cases[i];
        size_t access;
        begin();
        (void)store(COMMON, 0x0200, W_WORD);
        (void)store(COMMON, 0x020f, W_WORD);
        program_slot(c->slot, (uint16_t)(c->w00 & 0x07ffU), c->w02, c->w04, c->w06);
        access = store(REG + c->slot * 0x20U, (uint32_t)c->w00 | 0x1000U, W_WORD);
        ok = expect_fault(AUDIO, finish(), access, 6U + 21U + 2U, 0x2101, VS_GUEST_FAULT_AUDIO_UNSUPPORTED,
                          REG + c->slot * 0x20U + c->offender, 200U + i) && ok;
    }
    /* Two unsafe keyed slots: the lower slot is named, the KYONEX target is untouched. */
    begin();
    (void)store(COMMON, 0x0200, W_WORD);
    program_slot(9, 0x0820, 0x0001, 0x0000, 0x0002);
    program_slot(5, 0x0800, 0x0000, 0x0000, 0x0000);
    program_slot(20, 0x0020, 0x0000, 0x0000, 0x0002);
    const size_t access = store(REG + 20U * 0x20U, 0x1820, W_WORD);
    ok = expect_fault(AUDIO, finish(), access, 3U + 3U * 21U + 2U, 0x2101, VS_GUEST_FAULT_AUDIO_UNSUPPORTED,
                      REG + 5U * 0x20U + 0x06U, 210U) && ok;
    if (memcmp(host_reg[1] + 20U * 0x20U, "\x00\x20", 2) != 0) ok = 0;
    /* Boundary controls: a span ending exactly at 0x80000 is admitted. */
    for (unsigned pcm8 = 0; pcm8 < 2; ++pcm8) {
        vs_instance *m = NULL;
        vs_advance_result r;
        begin();
        (void)store(COMMON, 0x0200, W_WORD);
        program_slot(7, pcm8 ? 0x0817 : 0x0827, pcm8 ? 0xfffe : 0xfffc, 0x0000, 0x0002);
        (void)store(REG + 7U * 0x20U, pcm8 ? 0x1817 : 0x1827, W_WORD);
        CHECK(vs_instance_create(AUDIO, &m) == VS_OK);
        if (!load(m, finish()) || vs_instance_advance(m, 4096, &r) != VS_OK ||
            r.stop_reason != VS_ADVANCE_STOP_BUDGET_EXHAUSTED ||
            vs_instance_read_memory(m, REG + 7U * 0x20U, w, 2) != VS_OK || w[0] != 0x08) ok = 0;
        (void)vs_instance_destroy(&m);
    }
    return ok;
}

/* Reset and reload both clear sound RAM, registers, the init gate and the FIFO.
   Slot-internal state is covered by audio_fault_contract slot_state_cleared. */
static int check_stale_state(void)
{
    vs_instance *m = NULL;
    vs_advance_result r;
    vs_audio_read_info info;
    uint8_t b[2];
    int ok = 0;
    for (unsigned path = 0; path < 2; ++path) {
        size_t probe;
        CHECK(vs_instance_create(AUDIO, &m) == VS_OK);
        /* Nonzero RAM and slot words, MVOL Fh and one PLAYING slot. */
        if (!load(m, tracer_program(1)) || vs_instance_advance(m, 4096, &r) != VS_OK ||
            r.fault_kind != VS_GUEST_FAULT_NONE) goto done;
        if (!drain(m, &info) || info.frames != 8 || samples[0] != 0x1234) goto done;
        if (vs_instance_advance(m, 1024, &r) != VS_OK || r.consumed_ticks != 1024) goto done;
        if (vs_instance_read_memory(m, REG, b, 2) != VS_OK || b[0] != 0x08) goto done;
        begin();
        probe = fetch(RAM, W_WORD);
        const size_t probe_size = finish();
        if (path == 0) {
            if (vs_instance_reset(m) != VS_OK) goto done;
        } else if (!load(m, probe_size)) goto done;
        if (!snapshot(m, 0) || !all_zero(host_ram[0], sizeof host_ram[0]) ||
            !all_zero(host_reg[0], sizeof host_reg[0])) goto done;
        if (!drain(m, &info) || info.frames != 0 || info.first_frame_id != 0) goto done;
        if (path == 0 && !load(m, probe_size)) goto done;
        if (vs_instance_advance(m, 4096, &r) != VS_OK || r.stop_reason != VS_ADVANCE_STOP_GUEST_FAULT ||
            r.fault_kind != VS_GUEST_FAULT_AUDIO_UNINITIALIZED || r.fault_pc != pc_of(probe) ||
            r.fault_address != RAM || r.consumed_ticks != 2) {
            fprintf(stderr, "audio_access_contract: stale path %u stop %d kind %d address %08x\n",
                    path, (int)r.stop_reason, (int)r.fault_kind, (unsigned)r.fault_address);
            goto done;
        }
        (void)vs_instance_destroy(&m);
    }
    ok = 1;
done:
    if (!ok) fprintf(stderr, "audio_access_contract: stale_state failed\n");
    (void)vs_instance_destroy(&m);
    return ok;
}

/* Engine cases: public-API guest programs whose drained frames are compared
 * with literal hand-computed values. Every program keys on before tick 512, so
 * it sounds from frame 0, unless a case places a store at an exact tick:
 * instruction k runs at tick k, pad(n) costs 2 + 3n ticks and a frame renders
 * after the CPU step of its 512th tick, so a store at tick T is visible from
 * frame (T-1)//512. */

static void nops(unsigned n) { while (n-- != 0U) emit(0x0009); }

/* Nine stores (27 ticks): +02 SA low, +04 LSA, +06 LEA, the EG stub, +0C,
 * +10, +16, then +00 without KYONEX. */
static void voice(uint32_t slot, uint16_t w00, uint16_t w02, uint16_t lsa, uint16_t lea, uint16_t w0c,
                  uint16_t w10, uint16_t w16)
{
    const uint32_t at = REG + slot * 0x20U;
    (void)store(at + 0x02U, w02, W_WORD);
    (void)store(at + 0x04U, lsa, W_WORD);
    (void)store(at + 0x06U, lea, W_WORD);
    (void)store(at + 0x08U, 0x001f, W_WORD);
    (void)store(at + 0x0aU, 0x3c1f, W_WORD);
    (void)store(at + 0x0cU, w0c, W_WORD);
    (void)store(at + 0x10U, w10, W_WORD);
    (void)store(at + 0x16U, w16, W_WORD);
    (void)store(at + 0x00U, w00, W_WORD);
}

static void keyon(uint32_t slot, uint16_t w00) { (void)store(REG + slot * 0x20U, (uint32_t)w00 | 0x1000U, W_WORD); }

/* init, then n RAM words from offset 0. */
static void table(const uint16_t *ram, size_t n)
{
    (void)store(COMMON, 0x0200, W_WORD);
    for (size_t i = 0; i < n; ++i) (void)store(RAM + 2U * (uint32_t)i, ram[i], W_WORD);
}

/* Runs the program for ticks (no fault, budget exhausted), drains, and requires
 * ticks / 512 frames from frame 0 equal to the literal L,R pairs in lr. */
static int frames_are(const char *name, size_t size, uint64_t ticks, const int16_t *lr)
{
    vs_instance *m = NULL;
    vs_advance_result r;
    vs_audio_read_info info;
    const size_t frames = (size_t)(ticks / 512U);
    int ok = 0;
    CHECK(size != 0 && ticks <= 4096 && vs_instance_create(AUDIO, &m) == VS_OK);
    if (!load(m, size) || vs_instance_advance(m, ticks, &r) != VS_OK ||
        r.stop_reason != VS_ADVANCE_STOP_BUDGET_EXHAUSTED || r.consumed_ticks != ticks) {
        fprintf(stderr, "audio_access_contract: %s stop %d kind %d pc %08x address %08x ticks %llu\n", name,
                (int)r.stop_reason, (int)r.fault_kind, (unsigned)r.fault_pc, (unsigned)r.fault_address,
                (unsigned long long)r.consumed_ticks);
        goto done;
    }
    if (!drain(m, &info) || info.frames != frames || info.first_frame_id != 0) goto done;
    for (size_t f = 0; f < frames; ++f) {
        if (samples[2 * f] != lr[2 * f] || samples[2 * f + 1] != lr[2 * f + 1]) {
            fprintf(stderr, "audio_access_contract: %s frame %zu L=%d R=%d expected %d %d\n", name, f,
                    samples[2 * f], samples[2 * f + 1], lr[2 * f], lr[2 * f + 1]);
            goto done;
        }
    }
    ok = 1;
done:
    (void)vs_instance_destroy(&m);
    return ok;
}

/* One truncating division per channel: -3 / 2 = -1 (floor or >> gives -2);
 * 8-bit 0xFF is -256 and -256 / 512 = 0 (floor gives -1), 0x80 gives -64. */
static int check_gain_truncation(void)
{
    static const uint16_t ram16[] = {0xfffd, 0x0003};
    static const uint16_t ram8[] = {0x0000, 0xff80};
    static const int16_t expect16[] = {-1, -1, 1, 1, -1, -1, 1, 1, -1, -1, 1, 1, -1, -1, 1, 1};
    static const int16_t expect8[] = {0, 0, -64, -64, 0, 0, -64, -64, 0, 0, -64, -64, 0, 0, -64, -64};
    int ok;
    begin();
    table(ram16, 2);
    voice(0, 0x0820, 0x0000, 0, 2, 0x0010, 0x0000, 0xe000);
    (void)store(COMMON, 0x020f, W_WORD);
    keyon(0, 0x0820);
    ok = frames_are("gain16", finish(), 4096, expect16);
    begin();
    table(ram8, 2);
    voice(0, 0x0830, 0x0002, 0, 2, 0x0090, 0x0000, 0xe000);
    (void)store(COMMON, 0x020f, W_WORD);
    keyon(0, 0x0830);
    return frames_are("gain8", finish(), 4096, expect8) && ok;
}

/* Sample 0x4000 through DIPAN and DISDL (TL in the last row adds 1). */
static int check_pan_disdl(void)
{
    static const uint16_t ram[] = {0x4000};
    static const struct { uint16_t w0c, w16; int16_t l, r; } rows[] = {
        {0x0000, 0xe200, 0x2000, 0x4000}, {0x0000, 0xff00, 0x4000, 0x0000},
        {0x0000, 0xc000, 0x2000, 0x2000}, {0x0000, 0x0000, 0x0000, 0x0000},
        {0x0000, 0xf200, 0x4000, 0x2000}, {0x0000, 0xef00, 0x0000, 0x4000},
        {0x0000, 0xee00, 0x0080, 0x4000}, {0x0010, 0xc200, 0x0800, 0x1000},
    };
    int ok = 1;
    for (size_t i = 0; i < sizeof rows / sizeof rows[0]; ++i) {
        const int16_t expect[] = {rows[i].l, rows[i].r, rows[i].l, rows[i].r};
        begin();
        table(ram, 1);
        voice(0, 0x0820, 0x0000, 0, 1, rows[i].w0c, 0x0000, rows[i].w16);
        (void)store(COMMON, 0x020f, W_WORD);
        keyon(0, 0x0820);
        if (!frames_are("pan_disdl", finish(), 1024, expect)) {
            fprintf(stderr, "audio_access_contract: pan_disdl row %zu\n", i);
            ok = 0;
        }
    }
    return ok;
}

/* Index-coded table 0x0100 * (i + 1): OCT 1 steps 2, OCT 2 steps 4, and OCT 2
 * with LSA 1, LEA 6 wraps the overshoot modularly: 0,4,3,2,1,5,4,3. */
static int check_pitch_steps(void)
{
    static const uint16_t ram[] = {0x0100, 0x0200, 0x0300, 0x0400, 0x0500, 0x0600, 0x0700, 0x0800};
    static const struct { uint16_t w10, lsa, lea; unsigned index[8]; } rows[] = {
        {0x0800, 0, 8, {0, 2, 4, 6, 0, 2, 4, 6}},
        {0x1000, 0, 8, {0, 4, 0, 4, 0, 4, 0, 4}},
        {0x1000, 1, 6, {0, 4, 3, 2, 1, 5, 4, 3}},
        {0x0000, 2, 5, {0, 1, 2, 3, 4, 2, 3, 4}},
    };
    int ok = 1;
    for (size_t i = 0; i < sizeof rows / sizeof rows[0]; ++i) {
        int16_t expect[16];
        for (size_t f = 0; f < 8; ++f)
            expect[2 * f] = expect[2 * f + 1] = (int16_t)(0x0100 * (rows[i].index[f] + 1U));
        begin();
        table(ram, 8);
        voice(0, 0x0820, 0x0000, rows[i].lsa, rows[i].lea, 0x0000, rows[i].w10, 0xe000);
        (void)store(COMMON, 0x020f, W_WORD);
        keyon(0, 0x0820);
        if (!frames_are("pitch_steps", finish(), 4096, expect)) {
            fprintf(stderr, "audio_access_contract: pitch_steps row %zu\n", i);
            ok = 0;
        }
    }
    return ok;
}

/* 8-bit loop-off, step 2, LEA 5: bytes 0x10, 0x90, 0x7F at indices 0, 2, 4
 * expand as byte * 256, then the slot ends and frames are zero. */
static int check_pcm8_loop_off(void)
{
    static const uint16_t ram[] = {0x1020, 0x9040, 0x7f60};
    static const int16_t expect[] = {4096, 4096, -28672, -28672, 32512, 32512, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    begin();
    table(ram, 3);
    voice(0, 0x0810, 0x0000, 0, 5, 0x0000, 0x0800, 0xe000);
    (void)store(COMMON, 0x020f, W_WORD);
    keyon(0, 0x0810);
    return frames_are("pcm8_loop_off", finish(), 4096, expect);
}

/* int32 sum, one clamp: slots 0-1 (left) at 0x7000 give 32767, slots 2-3
 * (right) at 0x9000 give -32768; a 0x0200 store to +400 at tick 128 + 3 * 330
 * = 1118 gives 0,0 from frame 1117 // 512 = 2. Then 0x7000 + 0x7000 + 0x9000
 * centred is 28672 (a running clamp would give 4095). */
static int check_mix_clamp(void)
{
    static const uint16_t ram[] = {0x7000, 0x9000};
    static const int16_t expect[] = {32767, -32768, 32767, -32768, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    static const int16_t once[] = {28672, 28672, 28672, 28672};
    int ok;
    begin();
    table(ram, 2);
    voice(0, 0x0820, 0x0000, 0, 1, 0x0000, 0x0000, 0xff00);
    voice(1, 0x0820, 0x0000, 0, 1, 0x0000, 0x0000, 0xff00);
    voice(2, 0x0820, 0x0002, 0, 1, 0x0000, 0x0000, 0xef00);
    voice(3, 0x0820, 0x0002, 0, 1, 0x0000, 0x0000, 0xef00);
    (void)store(COMMON, 0x020f, W_WORD);
    keyon(0, 0x0820);
    pad(330);
    (void)store(COMMON, 0x0200, W_WORD);
    ok = frames_are("mix_clamp", finish(), 4096, expect);
    begin();
    table(ram, 2);
    voice(0, 0x0820, 0x0000, 0, 1, 0x0000, 0x0000, 0xe000);
    voice(1, 0x0820, 0x0000, 0, 1, 0x0000, 0x0000, 0xe000);
    voice(2, 0x0820, 0x0002, 0, 1, 0x0000, 0x0000, 0xe000);
    (void)store(COMMON, 0x020f, W_WORD);
    keyon(0, 0x0820);
    return frames_are("mix_clamp_once", finish(), 1024, once) && ok;
}

/* A store at tick T is visible from frame (T-1)//512, for key-on and key-off.
 * Key-on: 12 stores (36 ticks), pad(157), k NOPs, KYONEX at 41 + 471 + k.
 * Key-off: 14 stores (42 ticks, the last clears KYONB), pad(n), k NOPs, then a
 * KYONEX store at 47 + 3n + k: 1025 silences frame 2, 1024 frame 1. */
static int check_keyoff_frame(void)
{
    static const uint16_t ram[] = {0x1234};
    static const struct { int off; uint32_t n, k; size_t first; } rows[] = {
        {0, 157, 0, 0}, {0, 157, 1, 1}, {1, 326, 0, 2}, {1, 325, 2, 1},
    };
    int ok = 1;
    for (size_t i = 0; i < sizeof rows / sizeof rows[0]; ++i) {
        int16_t expect[16];
        for (size_t f = 0; f < 8; ++f) {
            const int sounding = rows[i].off ? f < rows[i].first : f >= rows[i].first;
            expect[2 * f] = expect[2 * f + 1] = (int16_t)(sounding ? 0x1234 : 0);
        }
        begin();
        table(ram, 1);
        voice(0, 0x0820, 0x0000, 0, 1, 0x0000, 0x0000, 0xe000);
        (void)store(COMMON, 0x020f, W_WORD);
        if (rows[i].off) {
            keyon(0, 0x0820);
            (void)store(REG, 0x0020, W_WORD);
        }
        pad(rows[i].n);
        nops(rows[i].k);
        keyon(0, rows[i].off ? 0x0020 : 0x0820);
        if (!frames_are("keyoff_frame", finish(), 4096, expect)) {
            fprintf(stderr, "audio_access_contract: keyoff_frame row %zu\n", i);
            ok = 0;
        }
    }
    return ok;
}

/* Slot 0 (left, normal loop over 8 index-coded words) keeps counting through a
 * second KYONEX at tick 92 + 3 * 500 = 1592 (frame 3). Slot 1 (right, loop-off
 * LEA 2) ends after frame 1, stays silent through that KYONEX, is keyed off at
 * 1598 and restarts at index 0 from the KYONB=1 KYONEX at 1603 + 3 * 330 =
 * 2593 (frame 5). */
static int check_keyon_semantics(void)
{
    static const uint16_t ram[] = {0x0100, 0x0200, 0x0300, 0x0400, 0x0500, 0x0600, 0x0700, 0x0800};
    static const int16_t expect[] = {
        0x0100, 0x0100, 0x0200, 0x0200, 0x0300, 0, 0x0400, 0,
        0x0500, 0, 0x0600, 0x0100, 0x0700, 0x0200, 0x0800, 0,
    };
    begin();
    table(ram, 8);
    voice(0, 0x0820, 0x0000, 0, 8, 0x0000, 0x0000, 0xff00);
    voice(1, 0x0800, 0x0000, 0, 2, 0x0000, 0x0000, 0xef00);
    (void)store(COMMON, 0x020f, W_WORD);
    keyon(0, 0x0820);
    pad(500);
    keyon(0, 0x0820);
    (void)store(REG + 0x20U, 0x0000, W_WORD);
    keyon(1, 0x0000);
    pad(330);
    keyon(1, 0x0800);
    return frames_are("keyon_semantics", finish(), 4096, expect);
}

/* SLEEP with a looping slot keeps ticks flowing (busy); with a loop-off slot
 * the advance stops WAITING_FOR_INTERRUPT after the frame that ends it. */
static int check_busy_waiting(void)
{
    static const uint16_t ram[] = {0x1234, 0x5678};
    vs_instance *m = NULL;
    vs_advance_result r;
    vs_audio_read_info info;
    int ok = 0;
    for (unsigned loop = 0; loop < 2; ++loop) {
        begin();
        table(ram, 2);
        voice(0, loop ? 0x0820 : 0x0800, 0x0000, 0, 2, 0x0000, 0x0000, 0xe000);
        (void)store(COMMON, 0x020f, W_WORD);
        keyon(0, loop ? 0x0820 : 0x0800);
        emit(0x001b);
        CHECK(vs_instance_create(AUDIO, &m) == VS_OK);
        if (!load(m, finish()) || vs_instance_advance(m, 4096, &r) != VS_OK) goto done;
        if (loop ? r.stop_reason != VS_ADVANCE_STOP_BUDGET_EXHAUSTED || r.consumed_ticks != 4096
                 : r.stop_reason != VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT || r.consumed_ticks != 1024) {
            fprintf(stderr, "audio_access_contract: busy loop %u stop %d ticks %llu\n", loop,
                    (int)r.stop_reason, (unsigned long long)r.consumed_ticks);
            goto done;
        }
        if (!drain(m, &info) || info.frames != r.consumed_ticks / 512U) goto done;
        for (size_t f = 0; f < info.frames; ++f)
            if (samples[2 * f] != ((f & 1U) ? 0x5678 : 0x1234) || samples[2 * f + 1] != samples[2 * f]) goto done;
        (void)vs_instance_destroy(&m);
    }
    ok = 1;
done:
    if (!ok) fprintf(stderr, "audio_access_contract: busy_waiting failed\n");
    (void)vs_instance_destroy(&m);
    return ok;
}

typedef struct { const char *name; int (*run)(void); } check_case;

int main(void)
{
    static const check_case cases[] = {
        {"fault_ordinals", check_fault_ordinals},
        {"tracer_keyon", check_tracer_keyon},
        {"fault_table", check_fault_table},
        {"read_back", check_read_back},
        {"host_read", check_host_read},
        {"sndon", check_sndon},
        {"stale_state", check_stale_state},
        {"kyonex_refusal", check_kyonex_refusal},
        {"gain_truncation", check_gain_truncation},
        {"pan_disdl", check_pan_disdl},
        {"pitch_steps", check_pitch_steps},
        {"pcm8_loop_off", check_pcm8_loop_off},
        {"mix_clamp", check_mix_clamp},
        {"keyoff_frame", check_keyoff_frame},
        {"keyon_semantics", check_keyon_semantics},
        {"busy_waiting", check_busy_waiting},
    };
    const size_t count = sizeof cases / sizeof cases[0];
    int passed = 1;
    printf("1..%zu\n", count);
    for (size_t i = 0; i < count; ++i) {
        const int ok = cases[i].run();
        printf("%sok %zu - %s\n", ok ? "" : "not ", i + 1, cases[i].name);
        passed = passed && ok;
    }
    if (passed) puts("audio_access_contract: PASS");
    return passed ? 0 : 1;
}
