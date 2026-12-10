/* Public-API contract for the original profile-7 tile guest (Phase 30, plan 30-01).
 *
 * Loads the assembled guest through vs_instance_load_direct, advances in
 * chunks of at most 4096 synthetic ticks until the first composed frame is
 * published, and checks hand-authored literal rows derived from
 * docs/tile-profile.md: the PNT index, the character cell byte offset, the
 * high-nibble-leftmost decode and the palette index.  Emits exactly one JSON
 * line.  This is a software-model observation, not Saturn hardware evidence.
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

/* ---- Hand-authored literal frame (docs/tile-profile.md) ---- */

/* The two uniform 4bpp cells: 16 words each, row-major, high nibble leftmost.
 * Cell 0x100 holds dot 1 everywhere; cell 0x101 holds dot 2 everywhere. */
static uint16_t authored_cell_word(unsigned character, unsigned row, unsigned pair)
{
    static const uint16_t cell100[16] = {
        UINT16_C(0x1111), UINT16_C(0x1111), UINT16_C(0x1111), UINT16_C(0x1111),
        UINT16_C(0x1111), UINT16_C(0x1111), UINT16_C(0x1111), UINT16_C(0x1111),
        UINT16_C(0x1111), UINT16_C(0x1111), UINT16_C(0x1111), UINT16_C(0x1111),
        UINT16_C(0x1111), UINT16_C(0x1111), UINT16_C(0x1111), UINT16_C(0x1111)
    };
    static const uint16_t cell101[16] = {
        UINT16_C(0x2222), UINT16_C(0x2222), UINT16_C(0x2222), UINT16_C(0x2222),
        UINT16_C(0x2222), UINT16_C(0x2222), UINT16_C(0x2222), UINT16_C(0x2222),
        UINT16_C(0x2222), UINT16_C(0x2222), UINT16_C(0x2222), UINT16_C(0x2222),
        UINT16_C(0x2222), UINT16_C(0x2222), UINT16_C(0x2222), UINT16_C(0x2222)
    };
    if (character == 0x100U) return cell100[row * 2U + pair];
    if (character == 0x101U) return cell101[row * 2U + pair];
    return UINT16_C(0x0000); /* character 0's cell data is zero */
}

/* One output pixel for a given SCXIN0 value: plane px = (scx + x) & 511, cell
 * cx = px / 8, PNT cell 0..15 zero, cells 16..63 alternate 0x0100/0x0101,
 * dot = high-nibble-leftmost cell nibble, colour = CRAM[palette*16 + dot]. */
static uint16_t authored_pixel(unsigned x, unsigned y, unsigned scx)
{
    static const uint16_t cram[16] = {
        UINT16_C(0x0000), UINT16_C(0x001f), UINT16_C(0x7c00), UINT16_C(0x0000),
        UINT16_C(0x0000), UINT16_C(0x0000), UINT16_C(0x0000), UINT16_C(0x0000),
        UINT16_C(0x0000), UINT16_C(0x0000), UINT16_C(0x0000), UINT16_C(0x0000),
        UINT16_C(0x0000), UINT16_C(0x0000), UINT16_C(0x0000), UINT16_C(0x0000)
    };
    const unsigned px = (scx + x) & 511U;
    const unsigned py = y & 511U; /* SCYIN0 = 0 for this contract */
    const unsigned cx = px >> 3U;
    const unsigned cy = py >> 3U;
    /* Only PNT row 0 is written; rows 1..63 stay zero (character 0, dot 0). */
    const unsigned pnt = (cy == 0U && cx >= 16U) ?
        ((cx & 1U) != 0U ? 0x0101U : 0x0100U) : 0x0000U;
    const unsigned palette = (pnt >> 12U) & 0x0fU;
    const unsigned character = pnt & 0x3ffU;
    const unsigned dx = px & 7U;
    const unsigned dy = py & 7U;
    const uint16_t word = authored_cell_word(character, dy, dx >> 2U);
    const unsigned shift = (3U - (dx & 3U)) * 4U;
    const unsigned dot = (word >> shift) & 0x0fU;

    return dot == 0U ? UINT16_C(0x0000) : (uint16_t)(cram[palette * 16U + dot] & 0x7fffU);
}

static uint16_t frame_word(const uint8_t *frame, unsigned x, unsigned y)
{
    const size_t offset = (size_t)y * 640U + (size_t)x * 2U;
    return (uint16_t)(((unsigned)frame[offset] << 8U) | (unsigned)frame[offset + 1U]);
}

static int check_literal_rows(const uint8_t *frame, unsigned scx)
{
    static const unsigned rows[] = {0U, 3U, 7U, 8U, 100U, 223U};
    for (size_t r = 0; r < sizeof rows / sizeof rows[0]; ++r) {
        const unsigned y = rows[r];
        for (unsigned x = 0; x < 320U; ++x) {
            const uint16_t actual = frame_word(frame, x, y);
            const uint16_t expected = authored_pixel(x, y, scx);
            if (actual != expected) {
                fprintf(stderr,
                        "original_tile_game_contract: pixel x=%u y=%u actual=%04x expected=%04x\n",
                        x, y, (unsigned)actual, (unsigned)expected);
                return 0;
            }
        }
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

/* Capture frame 0 and then frame 1, both through the public API.  The guest
 * composes once at SCXIN0 = 0 and once at SCXIN0 = 1, so the two published
 * frames differ by one literal dot. */
static int run_to_two_frames(vs_instance *m, int partition, uint8_t *frame0, uint8_t *frame1,
                             vs_video_frame_info *info0, vs_video_frame_info *info1)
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
                    "original_tile_game_contract: fault kind=%u pc=%08x address=%08x tick=%" PRIu64 "\n",
                    (unsigned)result.fault_kind, (unsigned)result.fault_pc,
                    (unsigned)result.fault_address, result.total_ticks);
            return 0;
        }
        /* A terminal wait that consumes no ticks would otherwise spin here until
         * the CTest timeout; fail cleanly instead. */
        if (tick == last_tick) {
            fprintf(stderr, "original_tile_game_contract: no progress at tick=%" PRIu64
                    " stop_reason=%u\n", tick, (unsigned)result.stop_reason);
            return 0;
        }
        last_tick = tick;
        if (have_first) {
            if (vs_instance_copy_video_frame(m, frame1, FRAME_BYTES, info1) == VS_OK &&
                info1->frame_id == info0->frame_id + 1U) {
                return 1;
            }
        } else if (vs_instance_copy_video_frame(m, frame0, FRAME_BYTES, info0) == VS_OK) {
            have_first = 1;
        }
    }
    fprintf(stderr, "original_tile_game_contract: no two frames within %" PRIu64 " ticks\n",
            TICK_LIMIT);
    return 0;
}

/* SCXIN0 0 -> 1 makes output x sample plane x+1, so within the 320-wide
 * captured window frame1(x) == frame0(x+1) for x in 0..318 (one-dot LEFT).
 * The 512 wrap is covered separately at SCX=511, not by this pair. */
static int check_shift_relation(const uint8_t *frame0, const uint8_t *frame1)
{
    static const unsigned rows[] = {0U, 3U, 7U};
    for (size_t r = 0; r < sizeof rows / sizeof rows[0]; ++r) {
        const unsigned y = rows[r];
        for (unsigned x = 0; x < 319U; ++x) {
            if (frame_word(frame1, x, y) != frame_word(frame0, x + 1U, y)) {
                fprintf(stderr,
                        "original_tile_game_contract: shift x=%u y=%u next=%04x current=%04x\n",
                        x, y, (unsigned)frame_word(frame1, x, y),
                        (unsigned)frame_word(frame0, x + 1U, y));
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
    vs_interrupt_work_info work;
    vs_instance *m = NULL;
    struct stat st;
    const char *failure = "none";
    char digest0[65], digest1[65];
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
    if (vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2_TILE, &m) != VS_OK) {
        failure = "create";
        goto done;
    }
    if (vs_instance_load_direct(m, image, size, IMAGE_BASE, IMAGE_BASE) != VS_OK) {
        failure = "load";
        goto done;
    }
    if (!run_to_two_frames(m, partition, frame0, frame1, &info0, &info1)) {
        failure = "frames_unavailable";
        goto done;
    }
    if (info0.width != 320U || info0.height != 224U || info0.row_stride_bytes != 640U ||
        info0.frame_id != 1U || info1.width != 320U || info1.height != 224U ||
        info1.row_stride_bytes != 640U || info1.frame_id != 2U) {
        failure = "frame_geometry";
        goto done;
    }
    if (!check_literal_rows(frame0, 0U)) {
        failure = "literal_rows";
        goto done;
    }
    if (!check_literal_rows(frame1, 1U)) {
        failure = "literal_rows_next";
        goto done;
    }
    if (!check_shift_relation(frame0, frame1)) {
        failure = "scroll_relation";
        goto done;
    }
    if (vs_instance_interrupt_work_get(m, &work) != VS_OK || work.accepted[0] == 0U) {
        failure = "vblank_in";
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
           "\"scroll\":{\"scx\":0,\"next_scx\":1,\"shift\":\"left\",\"wrap\":512},"
           "\"vblank_in\":%" PRIu64 "}\n",
           digest0, digest1, work.accepted[0]);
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
