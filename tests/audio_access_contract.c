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

static void begin(void) { cursor = literal_count = fetch_count = 0; }
static void emit(uint16_t word) { if (cursor < sizeof words / sizeof words[0]) words[cursor++] = word; }
/* MOV.L @(disp,PC),Rn; the displacement is fixed up when the pool is appended. */
static void literal(unsigned reg, uint32_t value)
{
    if (literal_count >= sizeof literals / sizeof literals[0]) return;
    loads[literal_count] = cursor;
    literals[literal_count++] = value;
    emit((uint16_t)(0xd000U | (reg << 8)));
}
/* Three instructions: R1 = address, R0 = value, MOV.x R0,@R1. */
static void store(uint32_t address, uint32_t value, unsigned width)
{
    literal(1, address);
    literal(0, value);
    emit((uint16_t)(0x2100U | width));
}
/* BRA self plus NOP, then the 4-byte aligned literal pool. Returns 0 when a
 * displacement exceeds the 8-bit MOV.L reach or the buffers would overflow. */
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
    if (cursor >= sizeof words / sizeof words[0] || cursor * 2U > sizeof image) return 0;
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

typedef struct { const char *name; int (*run)(void); } check_case;

int main(void)
{
    static const check_case cases[] = {
        {"fault_ordinals", check_fault_ordinals},
        {"tracer_keyon", check_tracer_keyon},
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
