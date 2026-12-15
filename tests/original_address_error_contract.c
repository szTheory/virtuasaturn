/* Public-API contract for the original profile-10 address-error guest
 * (Phase 53, plan 53-02).
 *
 * Loads the assembled guest through vs_instance_load_direct, advances in
 * bounded chunks until the guest executes its terminal SLEEP, captures the
 * post-recovery frame, and reads the WorkRAM sentinels the vector-9 handler
 * wrote (the stacked PC, the stacked SR, the live SR and the scene kind per
 * scene) plus the installed vector-9 entry.  Emits exactly one JSON line.  This
 * is a software-model observation, not Saturn hardware evidence.
 */
#define _POSIX_C_SOURCE 200809L
#if defined(__APPLE__)
#define _DARWIN_C_SOURCE
#endif
#include "virtuasaturn/core.h"

#include <errno.h>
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
#define SCENE_COUNT 3U

#define SCENE_ADDRESS UINT32_C(0x060E0000)
#define PROGRESS_ADDRESS UINT32_C(0x060E0002)
#define RECORD_BASE UINT32_C(0x060E0010)
#define VECTOR9_ADDRESS UINT32_C(0x060E0124)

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

static uint32_t read_u32(const uint8_t *data)
{
    return ((uint32_t)data[0] << 24U) | ((uint32_t)data[1] << 16U) |
           ((uint32_t)data[2] << 8U) | (uint32_t)data[3];
}

static uint16_t read_u16(const uint8_t *data)
{
    return (uint16_t)(((uint16_t)data[0] << 8U) | (uint16_t)data[1]);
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

int main(int argc, char **argv)
{
    static uint8_t image[VS_DIRECT_LOAD_IMAGE_CAPACITY];
    static uint8_t frame[FRAME_BYTES];
    static uint8_t records[SCENE_COUNT * 16U];
    static uint8_t progress_bytes[2];
    static uint8_t vector_bytes[4];
    vs_instance *m = NULL;
    vs_advance_result result = {0};
    vs_video_frame_info info;
    struct stat st;
    const char *failure = "none";
    char digest[65];
    uint64_t tick = 0U;
    uint64_t last_tick = 0U;
    int fd = -1;
    int ok = 0;
    size_t size = 0U;

    if (argc < 3 || strcmp(argv[1], "--fixture") != 0) {
        failure = "arguments";
        goto done;
    }
    for (int i = 3; i < argc; ++i) {
        if (strcmp(argv[i], "--capture-dir") == 0 && i + 1 < argc && capture_dir == NULL) {
            capture_dir = argv[++i];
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
        if (count < 0 && errno == EINTR) continue;
        if (count <= 0) {
            failure = "image_read";
            goto done;
        }
        n += (size_t)count;
    }
    {
        uint8_t extra;
        ssize_t count;
        for (;;) {
            count = read(fd, &extra, 1);
            if (count < 0 && errno == EINTR) continue;
            break;
        }
        if (count != 0) {
            failure = "image_changed";
            goto done;
        }
    }
    if (vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2_ADDRESS_ERROR, &m) != VS_OK) {
        failure = "create";
        goto done;
    }
    if (vs_instance_load_direct(m, image, size, IMAGE_BASE, IMAGE_BASE) != VS_OK) {
        failure = "load";
        goto done;
    }

    while (tick < TICK_LIMIT) {
        if (vs_instance_advance(m, CHUNK_TICKS, &result) != VS_OK) {
            failure = "advance";
            goto done;
        }
        tick = result.total_ticks;
        if (result.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT) {
            failure = "guest_fault";
            goto done;
        }
        if (tick == last_tick) {
            failure = "no_progress";
            goto done;
        }
        last_tick = tick;
        if (result.stop_reason == VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT) break;
    }
    if (result.stop_reason != VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT) {
        failure = "no_terminal_sleep";
        goto done;
    }
    if (vs_instance_copy_video_frame(m, frame, FRAME_BYTES, &info) != VS_OK) {
        failure = "frame_unavailable";
        goto done;
    }
    if (info.width != 320U || info.height != 224U || info.row_stride_bytes != 640U) {
        failure = "frame_geometry";
        goto done;
    }
    sha256_hex(frame, FRAME_BYTES, digest);
    if (!capture("frame0", frame)) {
        failure = "capture";
        goto done;
    }
    if (vs_instance_read_memory(m, RECORD_BASE, records, sizeof records) != VS_OK) {
        failure = "records";
        goto done;
    }
    if (vs_instance_read_memory(m, PROGRESS_ADDRESS, progress_bytes, 2U) != VS_OK) {
        failure = "progress";
        goto done;
    }
    if (vs_instance_read_memory(m, VECTOR9_ADDRESS, vector_bytes, 4U) != VS_OK) {
        failure = "vector";
        goto done;
    }

    printf("{\"status\":\"pass\",\"profile\":10,\"vector_address\":%u,\"handler_address\":%u,"
           "\"scenes\":[",
           (unsigned)VECTOR9_ADDRESS, (unsigned)read_u32(vector_bytes));
    for (unsigned index = 0U; index < SCENE_COUNT; ++index) {
        const uint8_t *record = records + index * 16U;
        printf("%s{\"index\":%u,\"kind\":%u,\"saved_pc\":%u,\"stacked_sr\":%u,\"live_sr\":%u}",
               index ? "," : "", index, (unsigned)read_u32(record + 12U),
               (unsigned)read_u32(record), (unsigned)read_u32(record + 4U),
               (unsigned)read_u32(record + 8U));
    }
    printf("],\"frame\":{\"frame_id\":%" PRIu64 ",\"width\":%u,\"height\":%u,"
           "\"row_stride_bytes\":%u,\"rgb555_sha256\":\"%s\"},"
           "\"stop_reason\":\"waiting_for_interrupt\",\"fault_kind\":%u,\"progress\":%u}\n",
           info.frame_id, (unsigned)info.width, (unsigned)info.height,
           (unsigned)info.row_stride_bytes, digest,
           (unsigned)result.fault_kind, (unsigned)read_u16(progress_bytes));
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
