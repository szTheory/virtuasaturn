/* Public-API contract for the original profile-9 command-list control guest
 * (Phase 48, plan 48-01).
 *
 * Loads the assembled guest through vs_instance_load_direct, advances in
 * chunks of at most 4096 synthetic ticks until the composed control-scene frame
 * is published, and checks hand-authored literal pixels derived from the frozen
 * Phase 38 gate record (38-GATE.md rows 1-17): the profile-9 jump-next,
 * skip-next, jump-assign and skip-assign command-list walk, the sprite overlay
 * and the per-sprite priority comparator.  It also reads the public work info
 * (command_records, command_words, source_reads, drawing_writes, edsr) that the
 * command-list control produces.  The negative scene's jump-call record (JP=2)
 * is out of profile 9 and must stop the machine with
 * VS_GUEST_FAULT_GRAPHICS_COMMAND; the contract reports that refusal while the
 * positive scenes still pass.  Emits exactly one JSON line.  This is a
 * software-model observation, not Saturn hardware evidence.
 */
#define _POSIX_C_SOURCE 200809L
#if defined(__APPLE__)
#define _DARWIN_C_SOURCE
#endif
#include "virtuasaturn/core.h"

#include <fcntl.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define FRAME_BYTES ((size_t)320U * (size_t)224U * 2U)
#define TICK_LIMIT UINT64_C(2097152)
#define CHUNK_TICKS UINT64_C(4096)
#define IMAGE_BASE UINT32_C(0x06004000)

/* Number of positive scenes the guest publishes before the negative scene. */
#define SCENE_COUNT 6U

enum { PARTITION_REGULAR, PARTITION_IRREGULAR };

static const char *capture_dir;

/* ---- SHA-256 (no external dependency) ---- */

typedef struct {
    uint32_t state[8];
    uint64_t length_bits;
    uint8_t buffer[64];
    size_t used;
} sha256_state;

static uint32_t sha256_rotr(uint32_t value, unsigned count)
{
    return (value >> count) | (value << (32U - count));
}

static void sha256_compress(sha256_state *s, const uint8_t *block)
{
    static const uint32_t k[64] = {
        UINT32_C(0x428a2f98), UINT32_C(0x71374491), UINT32_C(0xb5c0fbcf), UINT32_C(0xe9b5dba5),
        UINT32_C(0x3956c25b), UINT32_C(0x59f111f1), UINT32_C(0x923f82a4), UINT32_C(0xab1c5ed5),
        UINT32_C(0xd807aa98), UINT32_C(0x12835b01), UINT32_C(0x243185be), UINT32_C(0x550c7dc3),
        UINT32_C(0x72be5d74), UINT32_C(0x80deb1fe), UINT32_C(0x9bdc06a7), UINT32_C(0xc19bf174),
        UINT32_C(0xe49b69c1), UINT32_C(0xefbe4786), UINT32_C(0x0fc19dc6), UINT32_C(0x240ca1cc),
        UINT32_C(0x2de92c6f), UINT32_C(0x4a7484aa), UINT32_C(0x5cb0a9dc), UINT32_C(0x76f988da),
        UINT32_C(0x983e5152), UINT32_C(0xa831c66d), UINT32_C(0xb00327c8), UINT32_C(0xbf597fc7),
        UINT32_C(0xc6e00bf3), UINT32_C(0xd5a79147), UINT32_C(0x06ca6351), UINT32_C(0x14292967),
        UINT32_C(0x27b70a85), UINT32_C(0x2e1b2138), UINT32_C(0x4d2c6dfc), UINT32_C(0x53380d13),
        UINT32_C(0x650a7354), UINT32_C(0x766a0abb), UINT32_C(0x81c2c92e), UINT32_C(0x92722c85),
        UINT32_C(0xa2bfe8a1), UINT32_C(0xa81a664b), UINT32_C(0xc24b8b70), UINT32_C(0xc76c51a3),
        UINT32_C(0xd192e819), UINT32_C(0xd6990624), UINT32_C(0xf40e3585), UINT32_C(0x106aa070),
        UINT32_C(0x19a4c116), UINT32_C(0x1e376c08), UINT32_C(0x2748774c), UINT32_C(0x34b0bcb5),
        UINT32_C(0x391c0cb3), UINT32_C(0x4ed8aa4a), UINT32_C(0x5b9cca4f), UINT32_C(0x682e6ff3),
        UINT32_C(0x748f82ee), UINT32_C(0x78a5636f), UINT32_C(0x84c87814), UINT32_C(0x8cc70208),
        UINT32_C(0x90befffa), UINT32_C(0xa4506ceb), UINT32_C(0xbef9a3f7), UINT32_C(0xc67178f2)
    };
    uint32_t w[64];
    uint32_t a, b, c, d, e, f, g, h;

    for (unsigned i = 0; i < 16U; ++i) {
        w[i] = ((uint32_t)block[4U * i] << 24U) | ((uint32_t)block[4U * i + 1U] << 16U) |
               ((uint32_t)block[4U * i + 2U] << 8U) | (uint32_t)block[4U * i + 3U];
    }
    for (unsigned i = 16U; i < 64U; ++i) {
        const uint32_t s0 = sha256_rotr(w[i - 15U], 7U) ^ sha256_rotr(w[i - 15U], 18U) ^
                            (w[i - 15U] >> 3U);
        const uint32_t s1 = sha256_rotr(w[i - 2U], 17U) ^ sha256_rotr(w[i - 2U], 19U) ^
                            (w[i - 2U] >> 10U);
        w[i] = w[i - 16U] + s0 + w[i - 7U] + s1;
    }
    a = s->state[0]; b = s->state[1]; c = s->state[2]; d = s->state[3];
    e = s->state[4]; f = s->state[5]; g = s->state[6]; h = s->state[7];
    for (unsigned i = 0; i < 64U; ++i) {
        const uint32_t s1 = sha256_rotr(e, 6U) ^ sha256_rotr(e, 11U) ^ sha256_rotr(e, 25U);
        const uint32_t ch = (e & f) ^ (~e & g);
        const uint32_t t1 = h + s1 + ch + k[i] + w[i];
        const uint32_t s0 = sha256_rotr(a, 2U) ^ sha256_rotr(a, 13U) ^ sha256_rotr(a, 22U);
        const uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
        const uint32_t t2 = s0 + maj;
        h = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2;
    }
    s->state[0] += a; s->state[1] += b; s->state[2] += c; s->state[3] += d;
    s->state[4] += e; s->state[5] += f; s->state[6] += g; s->state[7] += h;
}

static void sha256_init(sha256_state *s)
{
    static const uint32_t initial[8] = {
        UINT32_C(0x6a09e667), UINT32_C(0xbb67ae85), UINT32_C(0x3c6ef372), UINT32_C(0xa54ff53a),
        UINT32_C(0x510e527f), UINT32_C(0x9b05688c), UINT32_C(0x1f83d9ab), UINT32_C(0x5be0cd19)
    };
    memcpy(s->state, initial, sizeof initial);
    s->length_bits = 0U;
    s->used = 0U;
}

static void sha256_update(sha256_state *s, const uint8_t *data, size_t size)
{
    for (size_t i = 0; i < size; ++i) {
        s->buffer[s->used++] = data[i];
        if (s->used == sizeof s->buffer) {
            sha256_compress(s, s->buffer);
            s->length_bits += UINT64_C(512);
            s->used = 0U;
        }
    }
}

static void sha256_final(sha256_state *s, uint8_t out[32])
{
    const uint64_t bits = s->length_bits + (uint64_t)s->used * UINT64_C(8);
    uint8_t pad = UINT8_C(0x80);
    sha256_update(s, &pad, 1U);
    while (s->used != 56U) {
        const uint8_t zero = 0U;
        sha256_update(s, &zero, 1U);
    }
    for (unsigned i = 0; i < 8U; ++i) {
        const uint8_t byte = (uint8_t)(bits >> (56U - 8U * i));
        sha256_update(s, &byte, 1U);
    }
    for (unsigned i = 0; i < 8U; ++i) {
        out[4U * i] = (uint8_t)(s->state[i] >> 24U);
        out[4U * i + 1U] = (uint8_t)(s->state[i] >> 16U);
        out[4U * i + 2U] = (uint8_t)(s->state[i] >> 8U);
        out[4U * i + 3U] = (uint8_t)s->state[i];
    }
}

static void sha256_hex(const uint8_t *data, size_t size, char out[65])
{
    static const char digits[] = "0123456789abcdef";
    sha256_state state;
    uint8_t digest[32];

    sha256_init(&state);
    sha256_update(&state, data, size);
    sha256_final(&state, digest);
    for (unsigned i = 0; i < 32U; ++i) {
        out[2U * i] = digits[digest[i] >> 4U];
        out[2U * i + 1U] = digits[digest[i] & 0x0fU];
    }
    out[64] = '\0';
}

/* ---- Hand-authored literal frames (Phase 38 gate record) ---- */

/* One output pixel from the pinned profile-9 rules.
 *
 * Scene 0 (control): PRINA=0 (NBG0 transparent), SPTYPE 1, PRISA register 1 =
 * priority 1.  Three 8x1 indexed sprites draw at x=0, 8 and 16 on row 0 with
 * source codes 1,0,1,1; CMDCOLR 0x2010 resolves CRAM[17]=0x7c00.
 *
 * Scenes 1-5 latch the same tile (character 0x100 word 0 = 0x1203, so row-0
 * dots 1,2,0,3 resolve CRAM[1]=0x0000, CRAM[2]=0x001f, transparent, CRAM[3] =
 * 0x03e0) and one 8x1 sprite (codes 1,0,1,1, palette 1 = CRAM[17]=0x7c00).  The
 * first four row-0 pixels are the pinned literals below; every other pixel is
 * transparent (0x0000). */
static uint16_t authored_pixel(unsigned x, unsigned y, unsigned scene)
{
    static const unsigned starts[3] = {0U, 8U, 16U};
    static const unsigned codes[8] = {1U, 0U, 1U, 1U, 0U, 0U, 0U, 0U};
    static const uint16_t row0[SCENE_COUNT][4] = {
        {UINT16_C(0x7c00), UINT16_C(0x0000), UINT16_C(0x7c00), UINT16_C(0x7c00)},
        {UINT16_C(0x7c00), UINT16_C(0x001f), UINT16_C(0x7c00), UINT16_C(0x7c00)},
        {UINT16_C(0x0000), UINT16_C(0x001f), UINT16_C(0x0000), UINT16_C(0x03e0)},
        {UINT16_C(0x7c00), UINT16_C(0x001f), UINT16_C(0x7c00), UINT16_C(0x7c00)},
        {UINT16_C(0x7c00), UINT16_C(0x001f), UINT16_C(0x7c00), UINT16_C(0x7c00)},
        {UINT16_C(0x0000), UINT16_C(0x0000), UINT16_C(0x0000), UINT16_C(0x0000)}
    };

    if (scene >= SCENE_COUNT || y != 0U) return UINT16_C(0x0000);
    if (scene == 0U) {
        for (unsigned sprite = 0U; sprite < 3U; ++sprite) {
            if (x >= starts[sprite] && x < starts[sprite] + 8U) {
                const unsigned sx = x - starts[sprite];
                if (codes[sx] != 0U) return UINT16_C(0x7c00);
            }
        }
        return UINT16_C(0x0000);
    }
    if (x < 4U) return row0[scene][x];
    return UINT16_C(0x0000);
}

static uint16_t frame_word(const uint8_t *frame, unsigned x, unsigned y)
{
    const size_t offset = (size_t)y * 640U + (size_t)x * 2U;
    return (uint16_t)(((unsigned)frame[offset] << 8U) | (unsigned)frame[offset + 1U]);
}

static int check_literal_rows(const uint8_t *frame, unsigned scene)
{
    static const unsigned rows[] = {0U, 1U, 100U, 223U};
    for (size_t r = 0; r < sizeof rows / sizeof rows[0]; ++r) {
        const unsigned y = rows[r];
        for (unsigned x = 0; x < 320U; ++x) {
            const uint16_t actual = frame_word(frame, x, y);
            const uint16_t expected = authored_pixel(x, y, scene);
            if (actual != expected) {
                fprintf(stderr,
                        "original_command_game_contract: scene=%u pixel x=%u y=%u actual=%04x expected=%04x\n",
                        scene, x, y, (unsigned)actual, (unsigned)expected);
                return 0;
            }
        }
    }
    return 1;
}

static int check_bit15_clear(const uint8_t *frame)
{
    for (size_t i = 0; i < FRAME_BYTES / 2U; ++i) {
        const uint16_t word = (uint16_t)(((uint16_t)frame[2U * i] << 8U) | frame[2U * i + 1U]);
        if ((word & 0x8000U) != 0U) return 0;
    }
    return 1;
}

/* ---- Capture ---- */

static int capture_file(int dir, const char *name)
{
    struct stat st;
    const int fd = openat(dir, name, O_WRONLY | O_CREAT | O_NONBLOCK | O_NOFOLLOW, 0600);
    if (fd < 0) return -1;
    if (fstat(fd, &st) != 0 || !S_ISREG(st.st_mode) || ftruncate(fd, 0) != 0) {
        close(fd);
        return -1;
    }
    return fd;
}

static int capture(const char *name, const uint8_t *frame)
{
    char filename[64];
    int dir, fd;
    size_t written = 0U;

    if (capture_dir == NULL) return 1;
    dir = open(capture_dir, O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
    if (dir < 0) return 0;
    snprintf(filename, sizeof filename, "%s.rgb555", name);
    fd = capture_file(dir, filename);
    if (fd < 0) {
        close(dir);
        return 0;
    }
    while (written < FRAME_BYTES) {
        const ssize_t count = write(fd, frame + written, FRAME_BYTES - written);
        if (count <= 0) {
            close(fd);
            close(dir);
            return 0;
        }
        written += (size_t)count;
    }
    close(dir);
    return close(fd) == 0;
}

/* ---- Run ---- */

/* Advance chunk for a partition: the regular path keeps 4096 ticks; the
 * irregular path cycles 1, 17, 211, 997 and 4096 without changing the total. */
static uint64_t chunk_ticks(int partition, uint64_t call)
{
    static const uint64_t irregular[] = {
        UINT64_C(1), UINT64_C(17), UINT64_C(211), UINT64_C(997), UINT64_C(4096)
    };
    if (partition == PARTITION_IRREGULAR) return irregular[call % 5U];
    return CHUNK_TICKS;
}

typedef struct {
    uint64_t frame_id;
    uint64_t tick;
    uint64_t command_records;
    uint64_t command_words;
    uint64_t source_reads;
    uint64_t drawing_writes;
    uint64_t edsr;
} scene_work;

typedef struct {
    int present;
    uint32_t kind;
    uint32_t stop_reason;
    uint32_t address;
    uint32_t address_valid;
    uint32_t pc_valid;
} refusal_info;

/* Advance to the published scenes and then the expected negative refusal through
 * the public API.  Each observed tick is the first chunk boundary at which that
 * frame was seen; the work info is read at the same boundary, after the
 * composition has completed and before the guest starts the next scene. */
static int run_to_scenes(vs_instance *m, int partition, uint8_t *frame,
                         char digests[SCENE_COUNT][65], scene_work scenes[SCENE_COUNT],
                         uint64_t *first_tick, refusal_info *refusal)
{
    vs_advance_result result;
    vs_video_frame_info info;
    vs_graphics_work_info work;
    uint64_t tick = 0U;
    uint64_t last_tick = 0U;
    uint64_t calls = 0U;
    uint64_t last_frame_id = 0U;
    unsigned captured = 0U;

    refusal->present = 0;
    while (tick < TICK_LIMIT) {
        if (vs_instance_advance(m, chunk_ticks(partition, calls++), &result) != VS_OK) return 0;
        tick = result.total_ticks;
        if (result.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT) {
            if (captured != SCENE_COUNT) {
                fprintf(stderr,
                        "original_command_game_contract: fault before all scenes kind=%u tick=%" PRIu64 "\n",
                        (unsigned)result.fault_kind, result.total_ticks);
                return 0;
            }
            refusal->present = 1;
            refusal->kind = (uint32_t)result.fault_kind;
            refusal->stop_reason = (uint32_t)result.stop_reason;
            refusal->address = (uint32_t)result.fault_address;
            refusal->address_valid = (uint32_t)result.fault_address_valid;
            refusal->pc_valid = (uint32_t)result.fault_pc_valid;
            return 1;
        }
        if (tick == last_tick) {
            fprintf(stderr, "original_command_game_contract: no progress at tick=%" PRIu64
                    " stop_reason=%u\n", tick, (unsigned)result.stop_reason);
            return 0;
        }
        last_tick = tick;
        if (captured >= SCENE_COUNT) continue;
        if (vs_instance_copy_video_frame(m, frame, FRAME_BYTES, &info) != VS_OK) continue;
        if (info.frame_id == last_frame_id + 1U) {
            if (info.width != 320U || info.height != 224U || info.row_stride_bytes != 640U) {
                fprintf(stderr, "original_command_game_contract: frame geometry\n");
                return 0;
            }
            if (vs_instance_graphics_work_get(m, &work) != VS_OK) return 0;
            if (!check_bit15_clear(frame)) {
                fprintf(stderr, "original_command_game_contract: bit15 set scene=%u\n", captured);
                return 0;
            }
            if (!check_literal_rows(frame, captured)) return 0;
            if (captured == 0U) *first_tick = tick;
            scenes[captured].frame_id = info.frame_id;
            scenes[captured].tick = tick;
            scenes[captured].command_records = work.command_records;
            scenes[captured].command_words = work.command_words;
            scenes[captured].source_reads = work.source_reads;
            scenes[captured].drawing_writes = work.drawing_writes;
            scenes[captured].edsr = work.edsr;
            sha256_hex(frame, FRAME_BYTES, digests[captured]);
            {
                char name[16];
                snprintf(name, sizeof name, "frame%u", captured);
                if (!capture(name, frame)) {
                    fprintf(stderr, "original_command_game_contract: capture failed scene=%u\n", captured);
                    return 0;
                }
            }
            last_frame_id = info.frame_id;
            ++captured;
        } else if (info.frame_id > last_frame_id + 1U) {
            fprintf(stderr, "original_command_game_contract: missed frame %" PRIu64 " -> %" PRIu64 "\n",
                    last_frame_id, info.frame_id);
            return 0;
        }
    }
    fprintf(stderr, "original_command_game_contract: no %u scenes and refusal within %" PRIu64 " ticks\n",
            SCENE_COUNT, TICK_LIMIT);
    return 0;
}

int main(int argc, char **argv)
{
    static uint8_t image[VS_DIRECT_LOAD_IMAGE_CAPACITY];
    static uint8_t frame[FRAME_BYTES];
    static char digests[SCENE_COUNT][65];
    scene_work scenes[SCENE_COUNT];
    refusal_info refusal;
    vs_instance *m = NULL;
    struct stat st;
    const char *failure = "none";
    uint64_t first_tick = 0U;
    int fd = -1;
    int ok = 0;
    size_t size = 0U;
    int partition = PARTITION_REGULAR;
    int saw_partition = 0;

    memset(scenes, 0, sizeof scenes);
    if (argc < 3 || strcmp(argv[1], "--fixture") != 0) {
        failure = "arguments";
        goto done;
    }
    for (int i = 3; i < argc; ++i) {
        if (strcmp(argv[i], "--capture-dir") == 0 && i + 1 < argc && capture_dir == NULL) {
            capture_dir = argv[++i];
            continue;
        }
        if (strcmp(argv[i], "--partition") == 0 && i + 1 < argc && saw_partition == 0) {
            ++i;
            if (strcmp(argv[i], "regular") == 0) partition = PARTITION_REGULAR;
            else if (strcmp(argv[i], "irregular") == 0) partition = PARTITION_IRREGULAR;
            else {
                failure = "arguments";
                goto done;
            }
            saw_partition = 1;
            continue;
        }
        failure = "arguments";
        goto done;
    }
    fd = open(argv[2], O_RDONLY | O_NONBLOCK);
    if (fd < 0 || fstat(fd, &st) != 0 || !S_ISREG(st.st_mode) || st.st_size <= 0 ||
        (uint64_t)st.st_size > sizeof image) {
        failure = "image_admission";
        goto done;
    }
    size = (size_t)st.st_size;
    for (size_t n = 0U; n < size;) {
        const ssize_t count = read(fd, image + n, size - n);
        if (count <= 0) {
            failure = "image_read";
            goto done;
        }
        n += (size_t)count;
    }
    {
        uint8_t extra;
        if (read(fd, &extra, 1) != 0) {
            failure = "image_changed";
            goto done;
        }
    }
    if (vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY, &m) != VS_OK) {
        failure = "create";
        goto done;
    }
    if (vs_instance_load_direct(m, image, size, IMAGE_BASE, IMAGE_BASE) != VS_OK) {
        failure = "load";
        goto done;
    }
    if (!run_to_scenes(m, partition, frame, digests, scenes, &first_tick, &refusal)) {
        failure = "scenes_unavailable";
        goto done;
    }
    printf("{\"status\":\"pass\",\"frames\":[");
    for (unsigned i = 0U; i < SCENE_COUNT; ++i) {
        printf("%s{\"capture_index\":%u,\"rgb555_sha256\":\"%s\"}", i ? "," : "", i, digests[i]);
    }
    printf("],\"scenes\":[");
    for (unsigned i = 0U; i < SCENE_COUNT; ++i) {
        printf("%s{\"frame_id\":%" PRIu64 ",\"capture_index\":%u,\"tick\":%" PRIu64 ","
               "\"work\":{\"command_records\":%" PRIu64 ",\"command_words\":%" PRIu64 ","
               "\"source_reads\":%" PRIu64 ",\"drawing_writes\":%" PRIu64 ",\"edsr\":%" PRIu64 "}}",
               i ? "," : "", scenes[i].frame_id, i, scenes[i].tick, scenes[i].command_records,
               scenes[i].command_words, scenes[i].source_reads, scenes[i].drawing_writes,
               scenes[i].edsr);
    }
    printf("],\"first_frame_tick\":%" PRIu64 ","
           "\"refusal\":{\"present\":%d,\"kind\":%u,\"stop_reason\":%u,"
           "\"address\":%u,\"address_valid\":%u,\"pc_valid\":%u}}\n",
           first_tick, refusal.present ? 1 : 0, refusal.kind, refusal.stop_reason,
           refusal.address, refusal.address_valid, refusal.pc_valid);
    ok = 1;

done:
    if (fd >= 0) close(fd);
    if (m != NULL) (void)vs_instance_destroy(&m);
    if (!ok) {
        printf("{\"status\":\"fail\",\"detail\":\"%s\"}\n", failure);
        return 1;
    }
    return 0;
}
