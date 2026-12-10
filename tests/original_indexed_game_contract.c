/* Public-API contract for the original profile-8 indexed/priority guest
 * (Phase 36, plan 36-01).
 *
 * Loads the assembled guest through vs_instance_load_direct, advances in
 * chunks of at most 4096 synthetic ticks until both composed frames are
 * published, and checks hand-authored literal pixels derived from the Phase 34
 * gate record and 34-RESEARCH.md: the PNT index, the character cell byte
 * offset, the high-nibble-leftmost decode, the palette*16+code CRAM lookup and
 * the per-pixel priority comparator.  Frame 0 is PRINA=1 (sprite above) and
 * frame 1 is PRINA=3 (NBG0 above).  Emits exactly one JSON line.  This is a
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

/* ---- Hand-authored literal frame (Phase 34 gate record) ---- */

/* One output pixel from the pinned rules:
 *  - tile: SCXIN0=128, SCYIN0=0, PNT cell 16 selects character 0x100; only
 *    word 0 of the cell is written (0x1203, dots 0..3 = 1,2,0,3); CRAM[1] is
 *    opaque black, CRAM[2] red, CRAM[3] green.  PNT row 0 only; cells other
 *    than 16 and rows 1..7 are transparent.
 *  - sprite: 8x1 at (0,0), bank 1, source 0x1011/0x0000 (codes 1,0,1,1 for
 *    x 0..3); CRAM[17] blue.
 *  - priority: sprite priority 2 versus the tile's PRINA; the larger wins, a
 *    tie gives the sprite the pixel, and PRINA=0 or code/dot 0 is transparent.
 */
static uint16_t authored_pixel(unsigned x, unsigned y, unsigned prina)
{
    static const uint16_t cram_dot[4] = {
        UINT16_C(0x0000), UINT16_C(0x0000), UINT16_C(0x001f), UINT16_C(0x03e0)
    };
    static const unsigned sprite_codes[4] = {1U, 0U, 1U, 1U};
    const unsigned px = (128U + x) & 511U;
    const unsigned py = y & 511U;
    const unsigned cx = px >> 3U;
    const unsigned cy = py >> 3U;
    const unsigned dx = px & 7U;
    const unsigned dy = py & 7U;
    int tile_opaque = 0;
    int sprite_opaque = 0;
    uint16_t tile_colour = UINT16_C(0x0000);
    uint16_t sprite_colour = UINT16_C(0x0000);

    if (prina != 0U && cy == 0U && cx == 16U) {
        /* Row 0 holds two words; only word 0 is written (0x1203). */
        const unsigned word = (dy == 0U && (dx >> 2U) == 0U) ? 0x1203U : 0x0000U;
        const unsigned dot = (word >> ((3U - (dx & 3U)) * 4U)) & 0x0fU;
        if (dot != 0U) {
            tile_opaque = 1;
            tile_colour = cram_dot[dot & 3U];
        }
    }
    if (y == 0U && x < 8U) {
        const unsigned code = x < 4U ? sprite_codes[x] : 0U;
        if (code != 0U) {
            sprite_opaque = 1;
            sprite_colour = UINT16_C(0x7c00);
        }
    }
    if (tile_opaque && sprite_opaque)
        return prina > 2U ? tile_colour : sprite_colour;
    if (tile_opaque) return tile_colour;
    if (sprite_opaque) return sprite_colour;
    return UINT16_C(0x0000);
}

static uint16_t frame_word(const uint8_t *frame, unsigned x, unsigned y)
{
    const size_t offset = (size_t)y * 640U + (size_t)x * 2U;
    return (uint16_t)(((unsigned)frame[offset] << 8U) | (unsigned)frame[offset + 1U]);
}

static int check_literal_rows(const uint8_t *frame, unsigned prina)
{
    static const unsigned rows[] = {0U, 1U, 100U, 223U};
    for (size_t r = 0; r < sizeof rows / sizeof rows[0]; ++r) {
        const unsigned y = rows[r];
        for (unsigned x = 0; x < 320U; ++x) {
            const uint16_t actual = frame_word(frame, x, y);
            const uint16_t expected = authored_pixel(x, y, prina);
            if (actual != expected) {
                fprintf(stderr,
                        "original_indexed_game_contract: pixel x=%u y=%u actual=%04x expected=%04x\n",
                        x, y, (unsigned)actual, (unsigned)expected);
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

/* Advance to both published frames through the public API.  Each observed tick
 * is the first chunk boundary at which that frame was seen. */
static int run_to_two_frames(vs_instance *m, int partition, uint8_t *frame0,
                             uint8_t *frame1, vs_video_frame_info *info0,
                             vs_video_frame_info *info1, uint64_t *first_tick,
                             uint64_t *second_tick)
{
    vs_advance_result result;
    uint64_t tick = 0U;
    uint64_t last_tick = 0U;
    uint64_t calls = 0U;
    int have_first = 0;

    while (tick < TICK_LIMIT) {
        if (vs_instance_advance(m, chunk_ticks(partition, calls++), &result) != VS_OK) return 0;
        tick = result.total_ticks;
        if (result.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT) {
            fprintf(stderr,
                    "original_indexed_game_contract: fault kind=%u pc=%08x address=%08x tick=%" PRIu64 "\n",
                    (unsigned)result.fault_kind, (unsigned)result.fault_pc,
                    (unsigned)result.fault_address, result.total_ticks);
            return 0;
        }
        if (tick == last_tick) {
            fprintf(stderr, "original_indexed_game_contract: no progress at tick=%" PRIu64
                    " stop_reason=%u\n", tick, (unsigned)result.stop_reason);
            return 0;
        }
        last_tick = tick;
        if (have_first) {
            if (vs_instance_copy_video_frame(m, frame1, FRAME_BYTES, info1) == VS_OK &&
                info1->frame_id == info0->frame_id + 1U) {
                *second_tick = tick;
                return 1;
            }
        } else if (vs_instance_copy_video_frame(m, frame0, FRAME_BYTES, info0) == VS_OK) {
            *first_tick = tick;
            have_first = 1;
        }
    }
    fprintf(stderr, "original_indexed_game_contract: no two frames within %" PRIu64 " ticks\n",
            TICK_LIMIT);
    return 0;
}

/* The two frames differ only where the priority comparator changes the owner of
 * an opaque pixel: row 0 x=0 (opaque black vs sprite blue) and x=3 (tile green
 * vs sprite blue).  Every other tested pixel is identical. */
static int check_frame_relation(const uint8_t *frame0, const uint8_t *frame1)
{
    static const unsigned rows[] = {0U, 1U, 100U, 223U};
    for (size_t r = 0; r < sizeof rows / sizeof rows[0]; ++r) {
        const unsigned y = rows[r];
        for (unsigned x = 0; x < 320U; ++x) {
            const uint16_t a = frame_word(frame0, x, y);
            const uint16_t b = frame_word(frame1, x, y);
            const int may_differ = (y == 0U && (x == 0U || x == 3U));
            if (!may_differ && a != b) {
                fprintf(stderr,
                        "original_indexed_game_contract: relation x=%u y=%u first=%04x second=%04x\n",
                        x, y, (unsigned)a, (unsigned)b);
                return 0;
            }
        }
    }
    return 1;
}

int main(int argc, char **argv)
{
    uint8_t image[VS_DIRECT_LOAD_IMAGE_CAPACITY];
    uint8_t frame0[FRAME_BYTES];
    uint8_t frame1[FRAME_BYTES];
    vs_video_frame_info info0, info1;
    vs_instance *m = NULL;
    struct stat st;
    const char *failure = "none";
    char digest0[65], digest1[65];
    uint64_t first_tick = 0U;
    uint64_t second_tick = 0U;
    int fd = -1;
    int ok = 0;
    size_t size = 0U;
    int partition = PARTITION_REGULAR;
    int saw_partition = 0;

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
    if (vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2_INDEXED, &m) != VS_OK) {
        failure = "create";
        goto done;
    }
    if (vs_instance_load_direct(m, image, size, IMAGE_BASE, IMAGE_BASE) != VS_OK) {
        failure = "load";
        goto done;
    }
    if (!run_to_two_frames(m, partition, frame0, frame1, &info0, &info1,
                           &first_tick, &second_tick)) {
        failure = "frames_unavailable";
        goto done;
    }
    if (info0.width != 320U || info0.height != 224U || info0.row_stride_bytes != 640U ||
        info0.frame_id != 1U || info1.width != 320U || info1.height != 224U ||
        info1.row_stride_bytes != 640U || info1.frame_id != 2U) {
        failure = "frame_geometry";
        goto done;
    }
    if (!check_literal_rows(frame0, 1U)) {
        failure = "literal_rows";
        goto done;
    }
    if (!check_literal_rows(frame1, 3U)) {
        failure = "literal_rows_next";
        goto done;
    }
    if (!check_frame_relation(frame0, frame1)) {
        failure = "frame_relation";
        goto done;
    }
    if (!check_bit15_clear(frame0) || !check_bit15_clear(frame1)) {
        failure = "bit15";
        goto done;
    }
    if (!capture("frame0", frame0) || !capture("frame1", frame1)) {
        failure = "capture";
        goto done;
    }
    sha256_hex(frame0, FRAME_BYTES, digest0);
    sha256_hex(frame1, FRAME_BYTES, digest1);
    printf("{\"status\":\"pass\",\"frames\":["
           "{\"capture_index\":0,\"rgb555_sha256\":\"%s\"},"
           "{\"capture_index\":1,\"rgb555_sha256\":\"%s\"}],"
           "\"priority\":[1,3],"
           "\"first_frame_tick\":%" PRIu64 ","
           "\"second_frame_tick\":%" PRIu64 "}\n",
           digest0, digest1, first_tick, second_tick);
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
