/*
 * Internal retail boot probe (Phase 69, BOOT-01/BOOT-02/BOOT-03).
 *
 * Built only when VS_ENABLE_RETAIL_PROBE=ON. It is never installed, never a
 * CTest and never a release-tarball member. It constructs the retail instance
 * through the internal seam in src/retail.h, loads a caller-supplied BIOS,
 * resets from the vector, advances in bounded chunks and emits one
 * deterministic JSON record.
 *
 * The record carries guest numbers, enum strings and digests only: no host
 * path, timestamp, byte dump, compiler identity or pointer value.
 */

#include "virtuasaturn/core.h"
#include "cd.h"
#include "onchip.h"
#include "retail.h"
#include "scu.h"
#include "sh2.h"
#include "smpc.h"

#include <errno.h>
#include <inttypes.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
#include <fcntl.h>
#include <io.h>
#include <sys/stat.h>
#include <sys/types.h>
typedef struct _stat vs_input_stat;
typedef int vs_input_read_result;
#define VS_INPUT_OPEN(path) _open((path), _O_RDONLY | _O_BINARY)
#define VS_INPUT_FSTAT(fd, info) _fstat((fd), (info))
#define VS_INPUT_READ(fd, buffer, length) \
    _read((fd), (buffer), (unsigned int)(length))
#define VS_INPUT_SEEK(fd, offset) _lseeki64((fd), (offset), SEEK_SET)
#define VS_INPUT_CLOSE(fd) _close(fd)
#define VS_INPUT_IS_REGULAR(info) \
    (((info).st_mode & _S_IFMT) == _S_IFREG)
#else
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
typedef struct stat vs_input_stat;
typedef ssize_t vs_input_read_result;
#define VS_INPUT_OPEN(path) open((path), O_RDONLY | O_NONBLOCK)
#define VS_INPUT_FSTAT(fd, info) fstat((fd), (info))
#define VS_INPUT_READ(fd, buffer, length) read((fd), (buffer), (length))
#define VS_INPUT_SEEK(fd, offset) lseek((fd), (off_t)(offset), SEEK_SET)
#define VS_INPUT_CLOSE(fd) close(fd)
#define VS_INPUT_IS_REGULAR(info) S_ISREG((info).st_mode)
#endif

#define PROBE_SCHEMA_VERSION 1
#define PROBE_DIGEST_CHARS 64U
/* One record entry per frame plus the fixed fields; 4096 entries stay well
 * under the driver's 1 MiB read cap. Discovery adds a per-frame sample on top,
 * so --trace-on-chip checks its two per-frame arrays against this same cap
 * before it runs, and emit_record refuses with a typed error rather than write
 * a truncated record when the discovery lists push a smaller run over. */
#define PROBE_RECORD_CAPACITY ((size_t)1048576)

/* Conservative upper bounds for the two per-frame entries: the largest decimal
 * and digest widths plus the array separator. The emitted entry is smaller. */
#define PROBE_FRAME_HASH_ENTRY_MAX_BYTES ((size_t)96)
#define PROBE_FRAME_SAMPLE_MAX_BYTES ((size_t)400)

/* Frame hash input: 8-byte big-endian tick, 4-byte pc, 4-byte sp, 4-byte sr,
 * then the full WorkRAM low, WorkRAM high and sound RAM buffers. */
#define PROBE_HASH_FIELDS_BYTES ((size_t)20)
#define PROBE_HASH_INPUT_BYTES \
    (PROBE_HASH_FIELDS_BYTES + VS_RETAIL_WORKRAM_CAPACITY * 2U + \
     VS_RETAIL_SOUND_RAM_CAPACITY)

/* One discovery-only per-frame sample: the master CPU registers, the three
 * guest-order region digests and the semantic command state at one frame
 * boundary (or the frame containing the stop tick). The normal record never
 * carries this; only --trace-on-chip emits it after `cpus`. */
typedef struct {
    uint64_t index;
    uint64_t tick;
    uint32_t pc;
    uint32_t sp;
    uint32_t sr;
    char workram_low_sha256[65];
    char workram_high_sha256[65];
    char sound_ram_sha256[65];
    uint8_t smpc_last_command;
    uint8_t cd_last_command;
} probe_frame_sample;

typedef struct {
    int first_fault;
    int has_stall;
    char descriptor_sha256[PROBE_DIGEST_CHARS + 1U];
    uint32_t reset_pc;
    uint32_t reset_sp;
    vs_guest_fault_kind kind;
    vs_retail_stage stage;
    uint32_t pc;
    uint32_t pc_valid;
    uint32_t address;
    uint32_t address_valid;
    uint64_t tick;
    uint32_t stall_last_pc;
    const char *stall_pending_device;
    uint64_t stall_tick;
    char (*frame_sha256)[65];
    uint64_t frame_count;
    uint64_t frames_observed;
    uint64_t ticks_per_frame;
    uint64_t ticks;
    uint64_t instructions;
    int discovery;
    vs_retail_discovery_entry discovery_entries[VS_RETAIL_DISCOVERY_MAX];
    size_t discovery_count;
    vs_retail_discovery_entry scu_entries[VS_RETAIL_DISCOVERY_MAX];
    size_t scu_count;
    vs_retail_discovery_entry vdp2_entries[VS_RETAIL_DISCOVERY_MAX];
    size_t vdp2_count;
    vs_retail_discovery_entry smpc_entries[VS_RETAIL_DISCOVERY_MAX];
    size_t smpc_count;
    vs_retail_smpc_command_entry smpc_command_entries[VS_RETAIL_DISCOVERY_MAX];
    size_t smpc_command_count;
    vs_retail_discovery_entry cd_entries[VS_RETAIL_DISCOVERY_MAX];
    size_t cd_count;
    vs_retail_cd_command_entry cd_command_entries[VS_RETAIL_DISCOVERY_MAX];
    size_t cd_command_count;
    uint32_t cd_boot_fad;
    int cd_boot_valid;
    uint32_t cd_boot_load_pc;
    uint32_t cd_boot_entry_pc;
    int cd_boot_has_command;
    uint8_t cd_boot_first_command;
    uint64_t cd_boot_first_command_tick;
    int first_game_owned_frame_valid;
    uint64_t first_game_owned_frame;
    vs_retail_cpu_reset_states cpu_states;
    probe_frame_sample *frame_samples;
    size_t frame_sample_count;
} probe_record;

static int read_bounded_regular_image(const char *path,
                                      uint8_t *image,
                                      size_t image_capacity,
                                      size_t *out_size)
{
    vs_input_stat info;
    size_t amount = 0;
    int descriptor;
    int close_status;

    /* O_NONBLOCK keeps opening a FIFO from waiting for a writer. The type and
     * size checks then apply to the descriptor actually read, including when
     * the path is a symlink or changes between lookup and open. */
    descriptor = VS_INPUT_OPEN(path);
    if (descriptor < 0) {
        (void)fprintf(stderr, "virtuasaturn-probe: could not open BIOS image\n");
        return 0;
    }
    if (VS_INPUT_FSTAT(descriptor, &info) != 0 || !VS_INPUT_IS_REGULAR(info)) {
        (void)fprintf(stderr, "virtuasaturn-probe: BIOS image must be a regular file\n");
        (void)VS_INPUT_CLOSE(descriptor);
        return 0;
    }
    if (info.st_size < 0 || (uintmax_t)info.st_size > (uintmax_t)image_capacity) {
        (void)fprintf(stderr, "virtuasaturn-probe: BIOS image exceeds 512 KiB\n");
        (void)VS_INPUT_CLOSE(descriptor);
        return 0;
    }

    /* Never write past the allocation: the bounded loop fills at most
     * image_capacity bytes, then one scratch byte detects a file that grew
     * after fstat (the TOCTOU the descriptor checks cannot close). */
    while (amount < image_capacity) {
        vs_input_read_result count = VS_INPUT_READ(
            descriptor, image + amount, image_capacity - amount);
        if (count < 0) {
            if (errno == EINTR) continue;
            (void)fprintf(stderr, "virtuasaturn-probe: failed while reading BIOS image\n");
            (void)VS_INPUT_CLOSE(descriptor);
            return 0;
        }
        if (count == 0) break;
        amount += (size_t)count;
    }
    if (amount == image_capacity) {
        uint8_t extra;
        vs_input_read_result count;

        do {
            count = VS_INPUT_READ(descriptor, &extra, 1U);
        } while (count < 0 && errno == EINTR);
        if (count < 0) {
            (void)fprintf(stderr, "virtuasaturn-probe: failed while reading BIOS image\n");
            (void)VS_INPUT_CLOSE(descriptor);
            return 0;
        }
        if (count > 0) {
            (void)VS_INPUT_CLOSE(descriptor);
            (void)fprintf(stderr, "virtuasaturn-probe: BIOS image exceeds 512 KiB\n");
            return 0;
        }
    }

    close_status = VS_INPUT_CLOSE(descriptor);
    if (close_status != 0) {
        (void)fprintf(stderr, "virtuasaturn-probe: failed while closing BIOS image\n");
        return 0;
    }
    if (amount == 0) {
        (void)fprintf(stderr, "virtuasaturn-probe: BIOS image is empty\n");
        return 0;
    }

    *out_size = amount;
    return 1;
}

/* ---- Host-side disc provider (Phase 73) ---- */

/* The bounded cue track table the driver passes. Track numbers are the slot
 * index + 1; only the type and the INDEX 01 start LBA are needed. */
#define PROBE_TRACK_DATA UINT8_C(0)
#define PROBE_TRACK_AUDIO UINT8_C(1)

typedef struct {
    uint8_t type;
    uint32_t start_lba;
} probe_track;

typedef struct {
    int descriptor;
    uint64_t sector_count;
    uint32_t data_start_lba;
    uint32_t data_frames;
    probe_track tracks[VS_CD_MAX_TRACKS];
    size_t track_count;
} probe_disc_reader;

/* Returns 1 when the LBA lies in an audio track's range. The last track ends
 * at the bin's sector count; any other track ends where the next starts. */
static int probe_lba_in_audio(const probe_disc_reader *reader, uint32_t lba)
{
    size_t index;

    for (index = 0U; index < reader->track_count; ++index) {
        uint64_t end;
        if (reader->tracks[index].type != PROBE_TRACK_AUDIO) continue;
        end = index + 1U < reader->track_count
                  ? (uint64_t)reader->tracks[index + 1U].start_lba
                  : reader->sector_count;
        if ((uint64_t)lba >= (uint64_t)reader->tracks[index].start_lba &&
            (uint64_t)lba < end)
            return 1;
    }
    return 0;
}

/* The sector reader installed on the retail instance. It serves only the data
 * track at (fad - 150) * 2352, reads exactly 2352 bytes, and reports audio,
 * out-of-range and I/O failures as typed statuses. */
static vs_cd_sector_status probe_disc_read(void *context, uint32_t fad,
                                           uint8_t out[VS_CD_SECTOR_BYTES])
{
    probe_disc_reader *reader = context;
    uint64_t lba;
    uint64_t offset;
    size_t amount = 0U;

    if (reader == NULL || reader->descriptor < 0) return VS_CD_SECTOR_UNAVAILABLE;
    if (fad < UINT32_C(150)) return VS_CD_SECTOR_OUT_OF_RANGE;
    lba = (uint64_t)fad - UINT64_C(150);
    if (probe_lba_in_audio(reader, (uint32_t)lba)) return VS_CD_SECTOR_AUDIO;
    if (lba < (uint64_t)reader->data_start_lba ||
        lba >= (uint64_t)reader->data_start_lba + (uint64_t)reader->data_frames ||
        lba >= reader->sector_count)
        return VS_CD_SECTOR_OUT_OF_RANGE;

    offset = lba * (uint64_t)VS_CD_SECTOR_BYTES;
    if (VS_INPUT_SEEK(reader->descriptor, offset) < 0)
        return VS_CD_SECTOR_UNAVAILABLE;
    while (amount < (size_t)VS_CD_SECTOR_BYTES) {
        const vs_input_read_result count = VS_INPUT_READ(
            reader->descriptor, out + amount, (size_t)VS_CD_SECTOR_BYTES - amount);
        if (count < 0) {
            if (errno == EINTR) continue;
            return VS_CD_SECTOR_UNAVAILABLE;
        }
        if (count == 0) return VS_CD_SECTOR_UNAVAILABLE;
        amount += (size_t)count;
    }
    return VS_CD_SECTOR_OK;
}

/* Opens the verified bin read-only and keeps the descriptor open for the run.
 * A non-regular file, an empty file or a table without a data track refuses.
 * On success the caller owns `reader->descriptor` and closes it. */
static int open_disc_reader(const char *path, probe_disc_reader *reader,
                            const probe_track *tracks, size_t track_count)
{
    vs_input_stat info;
    size_t index;
    int descriptor;

    if (path == NULL || reader == NULL || tracks == NULL || track_count == 0U ||
        track_count > (size_t)VS_CD_MAX_TRACKS)
        return 0;
    descriptor = VS_INPUT_OPEN(path);
    if (descriptor < 0) {
        (void)fprintf(stderr, "virtuasaturn-probe: could not open disc image\n");
        return 0;
    }
    if (VS_INPUT_FSTAT(descriptor, &info) != 0 || !VS_INPUT_IS_REGULAR(info) ||
        info.st_size <= 0) {
        (void)fprintf(stderr, "virtuasaturn-probe: disc image must be a regular file\n");
        (void)VS_INPUT_CLOSE(descriptor);
        return 0;
    }

    (void)memset(reader, 0, sizeof *reader);
    reader->descriptor = descriptor;
    reader->sector_count = (uint64_t)info.st_size / (uint64_t)VS_CD_SECTOR_BYTES;
    reader->track_count = track_count;
    for (index = 0U; index < track_count; ++index) reader->tracks[index] = tracks[index];

    /* The first data track's start LBA and frame count bound what is served. */
    for (index = 0U; index < track_count; ++index) {
        uint64_t end;
        if (tracks[index].type != PROBE_TRACK_DATA) continue;
        end = index + 1U < track_count ? (uint64_t)tracks[index + 1U].start_lba
                                       : reader->sector_count;
        if (end <= (uint64_t)tracks[index].start_lba) break;
        reader->data_start_lba = tracks[index].start_lba;
        reader->data_frames = (uint32_t)(end - (uint64_t)tracks[index].start_lba);
        return 1;
    }

    (void)fprintf(stderr, "virtuasaturn-probe: disc image has no usable data track\n");
    (void)VS_INPUT_CLOSE(descriptor);
    reader->descriptor = -1;
    return 0;
}

/* Builds the 408-byte TOC in the MAME cd_readTOC layout: 102 four-byte entries,
 * no header. Entry i (0-98) is (control << 4) | adr plus the 24-bit big-endian
 * FAD (LBA + 150); unused slots are 0xFFFFFFFF. Entry 99 is the first-track
 * metadata, 100 the last-track metadata and 101 the lead-out. */
static void build_disc_toc(const probe_disc_reader *reader, uint8_t toc[VS_CD_TOC_BYTES])
{
    size_t index;
    const size_t last = reader->track_count - 1U;
    const uint32_t lead_out =
        (uint32_t)(reader->sector_count + UINT64_C(150)) & UINT32_C(0xffffff);

    (void)memset(toc, 0xff, VS_CD_TOC_BYTES);
    for (index = 0U; index < reader->track_count && index < (size_t)VS_CD_MAX_TRACKS;
         ++index) {
        const uint32_t fad = reader->tracks[index].start_lba + UINT32_C(150);
        uint8_t *entry = toc + index * 4U;
        entry[0] = reader->tracks[index].type == PROBE_TRACK_AUDIO ? UINT8_C(0x01)
                                                                  : UINT8_C(0x41);
        entry[1] = (uint8_t)((fad >> 16U) & UINT32_C(0xff));
        entry[2] = (uint8_t)((fad >> 8U) & UINT32_C(0xff));
        entry[3] = (uint8_t)(fad & UINT32_C(0xff));
    }
    toc[99U * 4U] = toc[0]; /* first track's CTRL/ADR */
    toc[99U * 4U + 1U] = UINT8_C(1);
    toc[99U * 4U + 2U] = UINT8_C(0);
    toc[99U * 4U + 3U] = UINT8_C(0);
    toc[100U * 4U] = toc[last * 4U]; /* last track's CTRL/ADR */
    toc[100U * 4U + 1U] = (uint8_t)(last + 1U);
    toc[100U * 4U + 2U] = UINT8_C(0);
    toc[100U * 4U + 3U] = UINT8_C(0);
    toc[101U * 4U] = toc[0]; /* lead-out inherits track 1's CTRL/ADR */
    toc[101U * 4U + 1U] = (uint8_t)((lead_out >> 16U) & UINT32_C(0xff));
    toc[101U * 4U + 2U] = (uint8_t)((lead_out >> 8U) & UINT32_C(0xff));
    toc[101U * 4U + 3U] = (uint8_t)(lead_out & UINT32_C(0xff));
}

/* ---- SHA-256 (copied project-owned code, no external dependency) ---- */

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

/* ---- Enum names and boot-stage mapping ---- */

static const char *fault_kind_name(vs_guest_fault_kind kind)
{
    switch (kind) {
    case VS_GUEST_FAULT_NONE:
        return "none";
    case VS_GUEST_FAULT_FETCH_ALIGNMENT:
        return "fetch_alignment";
    case VS_GUEST_FAULT_FETCH_RANGE:
        return "fetch_range";
    case VS_GUEST_FAULT_DATA_ALIGNMENT:
        return "data_alignment";
    case VS_GUEST_FAULT_DATA_RANGE:
        return "data_range";
    case VS_GUEST_FAULT_UNKNOWN_OPCODE:
        return "unknown_opcode";
    case VS_GUEST_FAULT_ILLEGAL_DELAY_SLOT:
        return "illegal_delay_slot";
    case VS_GUEST_FAULT_UNSUPPORTED_INSTRUCTION:
        return "unsupported_instruction";
    case VS_GUEST_FAULT_GRAPHICS_COMMAND:
        return "graphics_command";
    case VS_GUEST_FAULT_GRAPHICS_CONFIGURATION:
        return "graphics_configuration";
    case VS_GUEST_FAULT_GRAPHICS_RANGE:
        return "graphics_range";
    case VS_GUEST_FAULT_GRAPHICS_TRANSITION:
        return "graphics_transition";
    case VS_GUEST_FAULT_GRAPHICS_LIMIT:
        return "graphics_limit";
    case VS_GUEST_FAULT_AUDIO_ACCESS_WIDTH:
        return "audio_access_width";
    case VS_GUEST_FAULT_AUDIO_UNADMITTED:
        return "audio_unadmitted";
    case VS_GUEST_FAULT_AUDIO_UNINITIALIZED:
        return "audio_uninitialized";
    case VS_GUEST_FAULT_AUDIO_UNSUPPORTED:
        return "audio_unsupported";
    case VS_GUEST_FAULT_SCU_ACCESS_WIDTH:
        return "scu_access_width";
    case VS_GUEST_FAULT_SCU_UNADMITTED:
        return "scu_unadmitted";
    case VS_GUEST_FAULT_SCU_WRITE_PROTECTED:
        return "scu_write_protected";
    case VS_GUEST_FAULT_SCU_UNIMPLEMENTED:
        return "scu_unimplemented";
    case VS_GUEST_FAULT_CRAM_ACCESS_WIDTH:
        return "cram_access_width";
    case VS_GUEST_FAULT_CRAM_UNSUPPORTED:
        return "cram_unsupported";
    case VS_GUEST_FAULT_GRAPHICS_LINK_TARGET:
        return "graphics_link_target";
    case VS_GUEST_FAULT_GRAPHICS_LIST_EXHAUSTED:
        return "graphics_list_exhausted";
    case VS_GUEST_FAULT_GRAPHICS_NBG1_MODE:
        return "graphics_nbg1_mode";
    case VS_GUEST_FAULT_GRAPHICS_NBG1_CONFLICT:
        return "graphics_nbg1_conflict";
    case VS_GUEST_FAULT_GRAPHICS_CALL_NESTED:
        return "graphics_call_nested";
    case VS_GUEST_FAULT_GRAPHICS_RETURN_EMPTY:
        return "graphics_return_empty";
    }
    return "unknown";
}

static const char *retail_stage_name(vs_retail_stage stage)
{
    switch (stage) {
    case VS_RETAIL_STAGE_RESET:
        return "reset";
    case VS_RETAIL_STAGE_FETCH:
        return "fetch";
    case VS_RETAIL_STAGE_ON_CHIP:
        return "on_chip";
    case VS_RETAIL_STAGE_SCU:
        return "scu";
    case VS_RETAIL_STAGE_SMPC:
        return "smpc";
    case VS_RETAIL_STAGE_VDP2:
        return "vdp2";
    case VS_RETAIL_STAGE_CD:
        return "cd";
    case VS_RETAIL_STAGE_UNMODELED:
        return "unmodeled";
    }
    return "unknown";
}

static int fault_is_fetch_kind(vs_guest_fault_kind kind)
{
    switch (kind) {
    case VS_GUEST_FAULT_FETCH_ALIGNMENT:
    case VS_GUEST_FAULT_FETCH_RANGE:
    case VS_GUEST_FAULT_UNKNOWN_OPCODE:
        return 1;
    default:
        return 0;
    }
}

vs_retail_stage vs_retail_stage_for_fault(uint32_t address, uint32_t address_valid,
                                          vs_guest_fault_kind kind, uint64_t tick,
                                          int image_loaded)
{
    /* No image, or a fetch/opcode fault on the reset fetch itself. */
    if (!image_loaded) return VS_RETAIL_STAGE_RESET;
    if (fault_is_fetch_kind(kind)) {
        if (tick == 0U) return VS_RETAIL_STAGE_RESET;
        return VS_RETAIL_STAGE_FETCH;
    }
    if (!address_valid) return VS_RETAIL_STAGE_UNMODELED;

    if (address >= UINT32_C(0xFFFFFE00))
        return VS_RETAIL_STAGE_ON_CHIP;
    /* The SDRAM-mode window and the three cache control spaces are documented
     * no-ops on the same on-chip block, so a fault there is still on_chip. */
    if (address >= UINT32_C(0xFFFF8000) && address <= UINT32_C(0xFFFFBFFF))
        return VS_RETAIL_STAGE_ON_CHIP;
    if ((address >= UINT32_C(0x60000000) && address <= UINT32_C(0x600003FF)) ||
        (address >= UINT32_C(0xC0000000) && address <= UINT32_C(0xC0000FFF)) ||
        (address >= UINT32_C(0x40000000) && address <= UINT32_C(0x47FFFFFF)))
        return VS_RETAIL_STAGE_ON_CHIP;
    if (address >= UINT32_C(0x25FE0000) && address <= UINT32_C(0x25FE00FF))
        return VS_RETAIL_STAGE_SCU;
    if ((address >= UINT32_C(0x00100000) && address <= UINT32_C(0x0010007F)) ||
        (address >= UINT32_C(0x20100000) && address <= UINT32_C(0x2010007F)))
        return VS_RETAIL_STAGE_SMPC;
    /* CRAM is 4 KiB at 0x05F00000/0x25F00000; the register block is 256 bytes
     * at 0x05F80000/0x25F80000 (src/vdp2.h, src/core.c). A boot write to the
     * register block is the likely VDP2 access, so both windows are vdp2. */
    if ((address >= UINT32_C(0x05F00000) && address <= UINT32_C(0x05F00FFF)) ||
        (address >= UINT32_C(0x25F00000) && address <= UINT32_C(0x25F00FFF)) ||
        (address >= UINT32_C(0x05F80000) && address <= UINT32_C(0x05F800FF)) ||
        (address >= UINT32_C(0x25F80000) && address <= UINT32_C(0x25F800FF))) {
        return VS_RETAIL_STAGE_VDP2;
    }
    /* A4: the primary-source CD window is not in the repo; Phase 73 pins it.
     * The cache-through aliases of the control window, data port and info port
     * are the same CD block, so a fault there is the CD stage too. */
    if ((address >= UINT32_C(0x25890000) && address <= UINT32_C(0x2589002F)) ||
        (address >= UINT32_C(0x25818000) && address <= UINT32_C(0x25818003)) ||
        (address >= UINT32_C(0x25898000) && address <= UINT32_C(0x25898001)))
        return VS_RETAIL_STAGE_CD;
    if (address >= UINT32_C(0x05800000) && address <= UINT32_C(0x05900000))
        return VS_RETAIL_STAGE_CD;
    return VS_RETAIL_STAGE_UNMODELED;
}

static int stage_self_test(void)
{
    static const struct {
        const char *name;
        uint32_t address;
        uint32_t address_valid;
        vs_guest_fault_kind kind;
        uint64_t tick;
        int image_loaded;
        vs_retail_stage expected;
    } cases[] = {
        {"reset_no_image", UINT32_C(0), 0U, VS_GUEST_FAULT_NONE, UINT64_C(0), 0,
         VS_RETAIL_STAGE_RESET},
        {"reset_fetch_tick0", UINT32_C(0), 0U, VS_GUEST_FAULT_FETCH_RANGE, UINT64_C(0), 1,
         VS_RETAIL_STAGE_RESET},
        {"fetch_after_tick0", UINT32_C(0), 0U, VS_GUEST_FAULT_FETCH_RANGE, UINT64_C(1), 1,
         VS_RETAIL_STAGE_FETCH},
        {"on_chip", UINT32_C(0xFFFFFFE0), 1U, VS_GUEST_FAULT_DATA_RANGE, UINT64_C(1), 1,
         VS_RETAIL_STAGE_ON_CHIP},
        {"on_chip_cache_address", UINT32_C(0x60000000), 1U, VS_GUEST_FAULT_DATA_RANGE,
         UINT64_C(1), 1, VS_RETAIL_STAGE_ON_CHIP},
        {"on_chip_cache_data", UINT32_C(0xC0000000), 1U, VS_GUEST_FAULT_DATA_RANGE,
         UINT64_C(1), 1, VS_RETAIL_STAGE_ON_CHIP},
        {"on_chip_cache_purge", UINT32_C(0x40000000), 1U, VS_GUEST_FAULT_DATA_RANGE,
         UINT64_C(1), 1, VS_RETAIL_STAGE_ON_CHIP},
        {"on_chip_sdram_mode", UINT32_C(0xFFFF8888), 1U, VS_GUEST_FAULT_DATA_RANGE,
         UINT64_C(1), 1, VS_RETAIL_STAGE_ON_CHIP},
        {"icr_byte", UINT32_C(0xFFFFFEE0), 1U, VS_GUEST_FAULT_DATA_RANGE, UINT64_C(1), 1,
         VS_RETAIL_STAGE_ON_CHIP},
        {"scu", UINT32_C(0x25FE00C4), 1U, VS_GUEST_FAULT_DATA_RANGE, UINT64_C(1), 1,
         VS_RETAIL_STAGE_SCU},
        {"smpc", UINT32_C(0x20100000), 1U, VS_GUEST_FAULT_DATA_RANGE, UINT64_C(1), 1,
         VS_RETAIL_STAGE_SMPC},
        {"smpc_alias", UINT32_C(0x0010001F), 1U, VS_GUEST_FAULT_DATA_RANGE, UINT64_C(1), 1,
         VS_RETAIL_STAGE_SMPC},
        {"vdp2", UINT32_C(0x05F80000), 1U, VS_GUEST_FAULT_DATA_RANGE, UINT64_C(1), 1,
         VS_RETAIL_STAGE_VDP2},
        {"cd", UINT32_C(0x05800000), 1U, VS_GUEST_FAULT_DATA_RANGE, UINT64_C(1), 1,
         VS_RETAIL_STAGE_CD},
        {"unmodeled", UINT32_C(0x00100080), 1U, VS_GUEST_FAULT_DATA_RANGE, UINT64_C(1), 1,
         VS_RETAIL_STAGE_UNMODELED}
    };
    const size_t case_count = sizeof cases / sizeof cases[0];
    vs_retail_stage actual[sizeof cases / sizeof cases[0]];
    size_t index;
    int passed = 1;

    for (index = 0U; index < case_count; ++index) {
        actual[index] = vs_retail_stage_for_fault(
            cases[index].address, cases[index].address_valid, cases[index].kind,
            cases[index].tick, cases[index].image_loaded);
        if (actual[index] != cases[index].expected) passed = 0;
    }

    /* The printed vdp2 case covers the register block, the boot-likely access.
     * Keep the case set stable while proving both CRAM bounds and both aliases. */
    if (vs_retail_stage_for_fault(UINT32_C(0x05F00000), 1U,
                                  VS_GUEST_FAULT_DATA_RANGE, UINT64_C(1), 1) !=
            VS_RETAIL_STAGE_VDP2 ||
        vs_retail_stage_for_fault(UINT32_C(0x05F00FFF), 1U,
                                  VS_GUEST_FAULT_DATA_RANGE, UINT64_C(1), 1) !=
            VS_RETAIL_STAGE_VDP2 ||
        vs_retail_stage_for_fault(UINT32_C(0x25F00000), 1U,
                                  VS_GUEST_FAULT_DATA_RANGE, UINT64_C(1), 1) !=
            VS_RETAIL_STAGE_VDP2 ||
        vs_retail_stage_for_fault(UINT32_C(0x25F80000), 1U,
                                  VS_GUEST_FAULT_DATA_RANGE, UINT64_C(1), 1) !=
            VS_RETAIL_STAGE_VDP2) {
        passed = 0;
    }

    /* The cache-through CD aliases (control window, data port and info port)
     * map to the same stage as the physical window; the printed case set stays
     * stable. */
    if (vs_retail_stage_for_fault(UINT32_C(0x25890000), 1U,
                                  VS_GUEST_FAULT_DATA_RANGE, UINT64_C(1), 1) !=
            VS_RETAIL_STAGE_CD ||
        vs_retail_stage_for_fault(UINT32_C(0x2589002F), 1U,
                                  VS_GUEST_FAULT_DATA_RANGE, UINT64_C(1), 1) !=
            VS_RETAIL_STAGE_CD ||
        vs_retail_stage_for_fault(UINT32_C(0x25818000), 1U,
                                  VS_GUEST_FAULT_DATA_RANGE, UINT64_C(1), 1) !=
            VS_RETAIL_STAGE_CD ||
        vs_retail_stage_for_fault(UINT32_C(0x25818003), 1U,
                                  VS_GUEST_FAULT_DATA_RANGE, UINT64_C(1), 1) !=
            VS_RETAIL_STAGE_CD ||
        vs_retail_stage_for_fault(UINT32_C(0x25898000), 1U,
                                  VS_GUEST_FAULT_DATA_RANGE, UINT64_C(1), 1) !=
            VS_RETAIL_STAGE_CD ||
        vs_retail_stage_for_fault(UINT32_C(0x25898001), 1U,
                                  VS_GUEST_FAULT_DATA_RANGE, UINT64_C(1), 1) !=
            VS_RETAIL_STAGE_CD) {
        passed = 0;
    }

    (void)printf("{\"status\":\"%s\",\"cases\":[", passed ? "pass" : "fail");
    for (index = 0U; index < case_count; ++index) {
        if (index != 0U) (void)putchar(',');
        (void)printf("{\"name\":\"%s\",\"stage\":\"%s\"}", cases[index].name,
                     retail_stage_name(actual[index]));
    }
    (void)printf("]}\n");
    return passed && fflush(stdout) == 0 && ferror(stdout) == 0 ? 0 : 1;
}

#define PROBE_SCU_CHECKS 128U
#define PROBE_SCU_SENTINEL UINT32_C(0xDEADBEEF)

/* A refused read must leave the caller's destination untouched and report the
 * expected typed kind at the accessed address. */
static int scu_read_refused(vs_instance *instance, uint32_t address, size_t width,
                            vs_guest_fault_kind expected)
{
    uint32_t value = PROBE_SCU_SENTINEL;
    uint32_t fault_address = 0;

    if (vs_core_read(instance, address, width, &value)) return 0;
    if (value != PROBE_SCU_SENTINEL) return 0;
    return vs_core_data_fault(instance, &fault_address) == expected &&
           fault_address == address;
}

static int scu_write_refused(vs_instance *instance, uint32_t address, size_t width,
                             uint32_t written, vs_guest_fault_kind expected)
{
    uint32_t fault_address = 0;

    if (vs_core_write(instance, address, width, written)) return 0;
    return vs_core_data_fault(instance, &fault_address) == expected &&
           fault_address == address;
}

/* Longword reset-then-round-trip case. The reset read comes first, so each
 * register is used once per self-test. */
static int scu_long_case(vs_instance *instance, uint32_t address, uint32_t reset,
                         uint32_t written, uint32_t expected)
{
    uint32_t value = PROBE_SCU_SENTINEL;

    if (!vs_core_read(instance, address, 4U, &value) || value != reset) return 0;
    if (!vs_core_write(instance, address, 4U, written)) return 0;
    if (!vs_core_read(instance, address, 4U, &value) || value != expected) return 0;
    return 1;
}

/* Proves the retail-only SCU admission through the guest read/write path: every
 * modelled register answers with the manual's reset value, width or access
 * class, every refusal is typed and commits nothing, and the reserved ranges
 * are unadmitted. DMA and DSP are plain state; no transfer or DSP program runs.
 * No guest program runs. */
static int scu_self_test(void)
{
    static const uint32_t dma_bases[3] = {
        UINT32_C(0x00), UINT32_C(0x20), UINT32_C(0x40)
    };
    static const char *const dma_names[3][6] = {
        {"d0r_mask", "d0w_mask", "d0c_mask", "d0ad_roundtrip", "d0en_roundtrip",
         "d0md_roundtrip"},
        {"d1r_mask", "d1w_mask", "d1c_mask", "d1ad_roundtrip", "d1en_roundtrip",
         "d1md_roundtrip"},
        {"d2r_mask", "d2w_mask", "d2c_mask", "d2ad_roundtrip", "d2en_roundtrip",
         "d2md_roundtrip"}
    };
    vs_instance *instance = NULL;
    const char *checks[PROBE_SCU_CHECKS];
    size_t check_count = 0U;
    uint32_t value = 0;
    uint32_t channel;
    int passed = 1;
    size_t index;

    if (vs_retail_create(&instance) != VS_OK) {
        (void)fprintf(stderr, "virtuasaturn-probe: could not create retail instance\n");
        return 1;
    }
    if (vs_retail_reset(instance) != VS_OK) {
        (void)fprintf(stderr, "virtuasaturn-probe: could not reset retail instance\n");
        (void)vs_instance_destroy(&instance);
        return 1;
    }

    /* DMA (Table 3.1): DnAD reset 0x101, DnEN reset 0, DnMD reset 7, DnR/DnW
     * masked to 27 bits, D0C to 20 bits and D1C/D2C to 12 bits. Plain state:
     * no transfer runs. */
    for (channel = 0U; channel < 3U; ++channel) {
        const uint32_t base = VS_SCU_REG_BASE + dma_bases[channel];
        if (scu_long_case(instance, base + UINT32_C(0x00), UINT32_C(0),
                          UINT32_C(0xFFFFFFFF), UINT32_C(0x07FFFFFF)))
            checks[check_count++] = dma_names[channel][0];
        else
            passed = 0;
        if (scu_long_case(instance, base + UINT32_C(0x04), UINT32_C(0),
                          UINT32_C(0xFFFFFFFF), UINT32_C(0x07FFFFFF)))
            checks[check_count++] = dma_names[channel][1];
        else
            passed = 0;
        if (scu_long_case(instance, base + UINT32_C(0x08), UINT32_C(0),
                          UINT32_C(0xFFFFFFFF),
                          channel == 0U ? UINT32_C(0x000FFFFF) : UINT32_C(0x00000FFF)))
            checks[check_count++] = dma_names[channel][2];
        else
            passed = 0;
        if (scu_long_case(instance, base + UINT32_C(0x0C), UINT32_C(0x101),
                          UINT32_C(0x12345678), UINT32_C(0x12345678)))
            checks[check_count++] = dma_names[channel][3];
        else
            passed = 0;
        if (scu_long_case(instance, base + UINT32_C(0x10), UINT32_C(0),
                          UINT32_C(0xFFFFFFFF), UINT32_C(0xFFFFFFFF)))
            checks[check_count++] = dma_names[channel][4];
        else
            passed = 0;
        if (scu_long_case(instance, base + UINT32_C(0x14), UINT32_C(7),
                          UINT32_C(0xFFFFFFFF), UINT32_C(0xFFFFFFFF)))
            checks[check_count++] = dma_names[channel][5];
        else
            passed = 0;
    }

    /* DSTP is write-only bit 0; DSTA is read-only 0. */
    if (scu_read_refused(instance, VS_SCU_REG_BASE + VS_SCU_DSTP, 4U,
                         VS_GUEST_FAULT_SCU_UNADMITTED))
        checks[check_count++] = "dstp_read_refused";
    else
        passed = 0;
    if (vs_core_write(instance, VS_SCU_REG_BASE + VS_SCU_DSTP, 4U, UINT32_C(0xFFFFFFFF)))
        checks[check_count++] = "dstp_write_bit0";
    else
        passed = 0;
    value = PROBE_SCU_SENTINEL;
    if (vs_core_read(instance, VS_SCU_REG_BASE + VS_SCU_DSTA, 4U, &value) &&
        value == UINT32_C(0))
        checks[check_count++] = "dsta_read_zero";
    else
        passed = 0;
    if (scu_write_refused(instance, VS_SCU_REG_BASE + VS_SCU_DSTA, 4U,
                          UINT32_C(0xFFFFFFFF), VS_GUEST_FAULT_SCU_WRITE_PROTECTED))
        checks[check_count++] = "dsta_write_refused";
    else
        passed = 0;

    /* DSP ports are plain state; no DSP program executes. */
    if (scu_long_case(instance, VS_SCU_REG_BASE + VS_SCU_PPAF, UINT32_C(0),
                      UINT32_C(0x12345678), UINT32_C(0x12345678)))
        checks[check_count++] = "ppaf_roundtrip";
    else
        passed = 0;
    if (scu_long_case(instance, VS_SCU_REG_BASE + VS_SCU_PPD, UINT32_C(0),
                      UINT32_C(0x9ABCDEF0), UINT32_C(0x9ABCDEF0)))
        checks[check_count++] = "ppd_roundtrip";
    else
        passed = 0;
    if (scu_long_case(instance, VS_SCU_REG_BASE + VS_SCU_PDA, UINT32_C(0),
                      UINT32_C(0x0F0F0F0F), UINT32_C(0x0F0F0F0F)))
        checks[check_count++] = "pda_roundtrip";
    else
        passed = 0;
    if (scu_long_case(instance, VS_SCU_REG_BASE + VS_SCU_PDD, UINT32_C(0),
                      UINT32_C(0xF0F0F0F0), UINT32_C(0xF0F0F0F0)))
        checks[check_count++] = "pdd_roundtrip";
    else
        passed = 0;

    /* Timers are write-only; their reads are typed refusals. */
    if (scu_read_refused(instance, VS_SCU_REG_BASE + VS_SCU_T0C, 4U,
                         VS_GUEST_FAULT_SCU_UNADMITTED))
        checks[check_count++] = "t0c_read_refused";
    else
        passed = 0;
    if (vs_core_write(instance, VS_SCU_REG_BASE + VS_SCU_T0C, 4U, UINT32_C(0xFFFFFFFF)))
        checks[check_count++] = "t0c_write_accepted";
    else
        passed = 0;
    if (scu_read_refused(instance, VS_SCU_REG_BASE + VS_SCU_T1S, 4U,
                         VS_GUEST_FAULT_SCU_UNADMITTED))
        checks[check_count++] = "t1s_read_refused";
    else
        passed = 0;
    if (vs_core_write(instance, VS_SCU_REG_BASE + VS_SCU_T1S, 4U, UINT32_C(0xFFFFFFFF)))
        checks[check_count++] = "t1s_write_accepted";
    else
        passed = 0;
    if (scu_read_refused(instance, VS_SCU_REG_BASE + VS_SCU_T1MD, 4U,
                         VS_GUEST_FAULT_SCU_UNADMITTED))
        checks[check_count++] = "t1md_read_refused";
    else
        passed = 0;
    if (vs_core_write(instance, VS_SCU_REG_BASE + VS_SCU_T1MD, 4U, UINT32_C(0xFFFFFFFF)))
        checks[check_count++] = "t1md_write_accepted";
    else
        passed = 0;

    /* IMS is write-only: the reserved pattern is refused and a bit-15-cleared
     * value is accepted (the A-Bus mask may be released). IST is read-only. */
    if (scu_read_refused(instance, VS_SCU_REG_BASE + VS_SCU_IMS, 4U,
                         VS_GUEST_FAULT_SCU_UNADMITTED))
        checks[check_count++] = "ims_read_refused";
    else
        passed = 0;
    if (scu_write_refused(instance, VS_SCU_REG_BASE + VS_SCU_IMS, 4U,
                          UINT32_C(0x00003FE0), VS_GUEST_FAULT_SCU_UNIMPLEMENTED))
        checks[check_count++] = "ims_bad_pattern_refused";
    else
        passed = 0;
    if (vs_core_write(instance, VS_SCU_REG_BASE + VS_SCU_IMS, 4U, UINT32_C(0x00003FFF)))
        checks[check_count++] = "ims_bit15_clear_accepted";
    else
        passed = 0;

    /* Source-table index 4 is the SMPC: level 8 / vector 0x47, distinct from
     * external input 16 at index 5 (level 7 / vector 0x50). */
    if (vs_scu_source_level(VS_SCU_SOURCE_SMPC) == UINT32_C(8) &&
        vs_scu_source_vector(VS_SCU_SOURCE_SMPC) == UINT32_C(0x47) &&
        vs_scu_source_level(VS_SCU_SOURCE_EXTERNAL0) == UINT32_C(7) &&
        vs_scu_source_vector(VS_SCU_SOURCE_EXTERNAL0) == UINT32_C(0x50))
        checks[check_count++] = "smpc_source_level_vector";
    else
        passed = 0;

    /* Bit 7 (SMPC) is variable in the retail IMS pattern while bits 4-6 and
     * 8-13 stay one and bit 14 stays zero; a set bit 14 is still refused. */
    if (vs_core_write(instance, VS_SCU_REG_BASE + VS_SCU_IMS, 4U, UINT32_C(0x0000BF7F)))
        checks[check_count++] = "ims_bit7_clear_accepted";
    else
        passed = 0;
    if (vs_core_write(instance, VS_SCU_REG_BASE + VS_SCU_IMS, 4U, UINT32_C(0x0000BFFF)))
        checks[check_count++] = "ims_bit7_set_accepted";
    else
        passed = 0;
    if (scu_write_refused(instance, VS_SCU_REG_BASE + VS_SCU_IMS, 4U,
                          UINT32_C(0x0000FFFF), VS_GUEST_FAULT_SCU_UNIMPLEMENTED))
        checks[check_count++] = "ims_reserved_bit14_refused";
    else
        passed = 0;

    value = PROBE_SCU_SENTINEL;
    if (vs_core_read(instance, VS_SCU_REG_BASE + VS_SCU_IST, 4U, &value) &&
        value == UINT32_C(0))
        checks[check_count++] = "ist_reset_zero";
    else
        passed = 0;
    if (scu_write_refused(instance, VS_SCU_REG_BASE + VS_SCU_IST, 4U, UINT32_C(0),
                          VS_GUEST_FAULT_SCU_WRITE_PROTECTED))
        checks[check_count++] = "ist_write_refused";
    else
        passed = 0;

    if (scu_long_case(instance, VS_SCU_REG_BASE + VS_SCU_AIACK, UINT32_C(0),
                      UINT32_C(0xFFFFFFFF), UINT32_C(1)))
        checks[check_count++] = "aiack_roundtrip";
    else
        passed = 0;

    /* A-Bus and SCU control registers are write-only plain state. */
    if (scu_read_refused(instance, VS_SCU_REG_BASE + VS_SCU_ASR0, 4U,
                         VS_GUEST_FAULT_SCU_UNADMITTED))
        checks[check_count++] = "asr0_read_refused";
    else
        passed = 0;
    if (vs_core_write(instance, VS_SCU_REG_BASE + VS_SCU_ASR0, 4U, UINT32_C(0xFFFFFFFF)))
        checks[check_count++] = "asr0_write_accepted";
    else
        passed = 0;
    if (scu_read_refused(instance, VS_SCU_REG_BASE + VS_SCU_ASR1, 4U,
                         VS_GUEST_FAULT_SCU_UNADMITTED))
        checks[check_count++] = "asr1_read_refused";
    else
        passed = 0;
    if (vs_core_write(instance, VS_SCU_REG_BASE + VS_SCU_ASR1, 4U, UINT32_C(0xFFFFFFFF)))
        checks[check_count++] = "asr1_write_accepted";
    else
        passed = 0;
    if (scu_read_refused(instance, VS_SCU_REG_BASE + VS_SCU_AREF, 4U,
                         VS_GUEST_FAULT_SCU_UNADMITTED))
        checks[check_count++] = "aref_read_refused";
    else
        passed = 0;
    if (vs_core_write(instance, VS_SCU_REG_BASE + VS_SCU_AREF, 4U, UINT32_C(0xFFFFFFFF)))
        checks[check_count++] = "aref_write_accepted";
    else
        passed = 0;

    /* RSEL: 32-bit plain state, only bit 0 writable. */
    value = PROBE_SCU_SENTINEL;
    if (vs_core_read(instance, VS_SCU_REG_BASE + VS_SCU_RSEL, 4U, &value) &&
        value == UINT32_C(0))
        checks[check_count++] = "rsel_reset_zero";
    else
        passed = 0;

    value = 0;
    if (vs_core_write(instance, VS_SCU_REG_BASE + VS_SCU_RSEL, 4U, UINT32_C(1)) &&
        vs_core_read(instance, VS_SCU_REG_BASE + VS_SCU_RSEL, 4U, &value) &&
        value == UINT32_C(1))
        checks[check_count++] = "rsel_write_one";
    else
        passed = 0;

    value = 0;
    if (vs_core_write(instance, VS_SCU_REG_BASE + VS_SCU_RSEL, 4U, UINT32_C(0xFFFFFFFE)) &&
        vs_core_read(instance, VS_SCU_REG_BASE + VS_SCU_RSEL, 4U, &value) &&
        value == UINT32_C(0))
        checks[check_count++] = "rsel_bit0_only";
    else
        passed = 0;

    if (scu_read_refused(instance, VS_SCU_REG_BASE + VS_SCU_RSEL, 2U,
                         VS_GUEST_FAULT_SCU_ACCESS_WIDTH))
        checks[check_count++] = "rsel_word_read_refused";
    else
        passed = 0;

    if (scu_read_refused(instance, VS_SCU_REG_BASE + VS_SCU_RSEL + 2U, 4U,
                         VS_GUEST_FAULT_SCU_ACCESS_WIDTH))
        checks[check_count++] = "rsel_misaligned_read_refused";
    else
        passed = 0;

    value = 0;
    if (vs_core_write(instance, VS_SCU_REG_BASE + VS_SCU_RSEL, 4U, UINT32_C(1)) &&
        scu_write_refused(instance, VS_SCU_REG_BASE + VS_SCU_RSEL, 2U, UINT32_C(0),
                          VS_GUEST_FAULT_SCU_ACCESS_WIDTH) &&
        vs_core_read(instance, VS_SCU_REG_BASE + VS_SCU_RSEL, 4U, &value) &&
        value == UINT32_C(1))
        checks[check_count++] = "rsel_word_write_refused_preserves";
    else
        passed = 0;

    /* VER is read-only 0. */
    value = PROBE_SCU_SENTINEL;
    if (vs_core_read(instance, VS_SCU_REG_BASE + VS_SCU_VER, 4U, &value) &&
        value == UINT32_C(0))
        checks[check_count++] = "ver_read_zero";
    else
        passed = 0;
    if (scu_write_refused(instance, VS_SCU_REG_BASE + VS_SCU_VER, 4U, UINT32_C(0),
                          VS_GUEST_FAULT_SCU_WRITE_PROTECTED))
        checks[check_count++] = "ver_write_refused";
    else
        passed = 0;

    /* Reserved and undocumented offsets are typed refusals with the caller's
     * destination unchanged, and a reserved write commits nothing. */
    if (scu_read_refused(instance, VS_SCU_REG_BASE + UINT32_C(0x018), 4U,
                         VS_GUEST_FAULT_SCU_UNADMITTED))
        checks[check_count++] = "reserved_long_refused";
    else
        passed = 0;
    if (scu_read_refused(instance, VS_SCU_REG_BASE + UINT32_C(0x0D0), 4U,
                         VS_GUEST_FAULT_SCU_UNADMITTED))
        checks[check_count++] = "unmodelled_long_refused";
    else
        passed = 0;
    if (scu_write_refused(instance, VS_SCU_REG_BASE + UINT32_C(0x018), 4U,
                          UINT32_C(0xFFFFFFFF), VS_GUEST_FAULT_SCU_UNADMITTED))
        checks[check_count++] = "reserved_write_refused";
    else
        passed = 0;

    /* The discovery predicate names modelled registers (including read-only
     * and write-only ones) and rejects the reserved ranges. */
    if (vs_scu_retail_modelled_offset(VS_SCU_D0R) &&
        vs_scu_retail_modelled_offset(VS_SCU_IST) &&
        vs_scu_retail_modelled_offset(VS_SCU_VER) &&
        !vs_scu_retail_modelled_offset(UINT32_C(0x018)) &&
        !vs_scu_retail_modelled_offset(UINT32_C(0x0CC)))
        checks[check_count++] = "modelled_offset_predicate";
    else
        passed = 0;

    /* Raster geometry: the default reset is the profiles 1-12 263-line model
     * with PAL=0; the retail reset installs the labelled PAL 313-line model;
     * and a zero-initialized vs_scu resolves to the default geometry with no
     * divide by zero, matching the default wakeable level. */
    {
        vs_scu geometry;
        vs_scu zero;
        vs_scu defaults;
        int geometry_ok;

        vs_scu_reset(&geometry);
        geometry_ok = geometry.frame_lines == UINT32_C(263) &&
                      geometry.ticks_per_frame == UINT64_C(269312) &&
                      geometry.pal == UINT32_C(0);
        vs_scu_reset_pal(&geometry, VS_RETAIL_TICKS_PER_FRAME);
        geometry_ok = geometry_ok &&
                      geometry.frame_lines == UINT32_C(313) &&
                      geometry.vblank_out_line == UINT32_C(312) &&
                      geometry.ticks_per_frame == UINT64_C(320512) &&
                      geometry.pal == UINT32_C(1);
        /* A zero or sub-line frame length is refused: the 263-line defaults stay
         * installed, so the tick modulo cannot divide by zero and the wake
         * predicate cannot underflow frame_lines. */
        vs_scu_reset_pal(&geometry, UINT64_C(0));
        geometry_ok = geometry_ok &&
                      geometry.frame_lines == UINT32_C(263) &&
                      geometry.ticks_per_frame == UINT64_C(269312) &&
                      geometry.pal == UINT32_C(0);
        vs_scu_reset_pal(&geometry, (uint64_t)VS_SCU_TICKS_PER_LINE + UINT64_C(1));
        geometry_ok = geometry_ok &&
                      geometry.frame_lines == UINT32_C(263) &&
                      geometry.ticks_per_frame == UINT64_C(269312) &&
                      geometry.pal == UINT32_C(0) &&
                      vs_scu_tick(&geometry, UINT64_C(0), UINT32_C(1)) ==
                          UINT16_C(0x0002);
        (void)memset(&zero, 0, sizeof zero);
        vs_scu_reset(&defaults);
        defaults.ims = 0;
        geometry_ok = geometry_ok &&
                      vs_scu_wakeable_level(&zero, UINT32_C(0)) ==
                          vs_scu_wakeable_level(&defaults, UINT32_C(0));
        if (geometry_ok)
            checks[check_count++] = "raster_geometry";
        else
            passed = 0;
    }

    /* External input 16 delivery through the production advance loop. The
     * authored image clears SR I with LDC R0,SR (reset SR is 0xF0, so the first
     * tick cannot accept level 7) and then loops; the vector 0x50 slot points at
     * a BRA -2 handler. LDC Rm,SR inhibits the next instruction, so the entry
     * comes on the third tick with the NOP's successor (0x104) stacked. */
    {
        uint8_t *image = calloc(1U, VS_RETAIL_BIOS_CAPACITY);
        vs_instance *profile6 = NULL;
        vs_advance_result advance = {0};
        vs_cpu_state state = {0};
        vs_interrupt_work_info work = {0};
        int delivery_ok;

        if (image == NULL) {
            (void)fprintf(stderr, "virtuasaturn-probe: out of memory\n");
            passed = 0;
        } else {
            /* Reset vector: PC 0x00000100, SP 0x06002000 (big-endian). */
            image[2] = UINT8_C(0x01);
            image[4] = UINT8_C(0x06);
            image[6] = UINT8_C(0x20);
            /* 0x100: LDC R0,SR (0x400E), NOP (0x0009), BRA -2 (0xAFFE), NOP. */
            image[0x100U] = UINT8_C(0x40);
            image[0x101U] = UINT8_C(0x0E);
            image[0x102U] = UINT8_C(0x00);
            image[0x103U] = UINT8_C(0x09);
            image[0x104U] = UINT8_C(0xAF);
            image[0x105U] = UINT8_C(0xFE);
            image[0x106U] = UINT8_C(0x00);
            image[0x107U] = UINT8_C(0x09);
            /* Vector 0x50 (0x140) holds the handler address 0x00000200. */
            image[0x142U] = UINT8_C(0x02);
            /* Vector 0x47 (0x11C) points the SMPC source at the same handler. */
            image[0x11EU] = UINT8_C(0x02);
            /* 0x200: BRA -2 plus its NOP delay slot. */
            image[0x200U] = UINT8_C(0xAF);
            image[0x201U] = UINT8_C(0xFE);
            image[0x202U] = UINT8_C(0x00);
            image[0x203U] = UINT8_C(0x09);
            if (vs_retail_load_bios(instance, image, VS_RETAIL_BIOS_CAPACITY) != VS_OK ||
                vs_retail_reset(instance) != VS_OK) {
                (void)fprintf(stderr, "virtuasaturn-probe: could not load delivery image\n");
                passed = 0;
            } else {
                /* Unmasked: IMS bit 15 clear (0x3FFF masks every internal
                 * source). The raise precedes the staging tick, so this case
                 * also proves the external IST bit survives the IMS
                 * application. */
                delivery_ok =
                    vs_core_write(instance, VS_SCU_REG_BASE + VS_SCU_IMS, 4U,
                                  UINT32_C(0x00003FFF)) &&
                    vs_scu_raise_external(instance, 16U) == 1 &&
                    vs_instance_advance(instance, 3U, &advance) == VS_OK &&
                    advance.consumed_ticks == 3U &&
                    vs_retail_cpu_state_get(instance, &state) == VS_OK &&
                    state.pc == UINT32_C(0x200) &&
                    (state.sr & UINT32_C(0xF0)) == UINT32_C(0x70) &&
                    vs_core_read(instance, VS_SCU_REG_BASE + VS_SCU_IST, 4U, &value) &&
                    (value & (UINT32_C(1) << 16U)) == 0U &&
                    vs_core_read(instance, UINT32_C(0x06001FF8), 4U, &value) &&
                    value == UINT32_C(0x104) &&
                    vs_core_read(instance, UINT32_C(0x06001FFC), 4U, &value) &&
                    value == UINT32_C(0);
                if (delivery_ok)
                    checks[check_count++] = "external16_unmasked_entry";
                else
                    passed = 0;

                /* Masked: IMS bit 15 set. The same two executed instructions
                 * leave PC at 0x104 with IST bit 16 still pending. */
                delivery_ok =
                    vs_retail_reset(instance) == VS_OK &&
                    vs_core_write(instance, VS_SCU_REG_BASE + VS_SCU_IMS, 4U,
                                  UINT32_C(0x0000BFFF)) &&
                    vs_scu_raise_external(instance, 16U) == 1 &&
                    vs_instance_advance(instance, 2U, &advance) == VS_OK &&
                    advance.consumed_ticks == 2U &&
                    vs_retail_cpu_state_get(instance, &state) == VS_OK &&
                    state.pc == UINT32_C(0x104) &&
                    (state.sr & UINT32_C(0xF0)) == 0U &&
                    vs_core_read(instance, VS_SCU_REG_BASE + VS_SCU_IST, 4U, &value) &&
                    (value & (UINT32_C(1) << 16U)) != 0U;
                if (delivery_ok)
                    checks[check_count++] = "external16_masked_pending";
                else
                    passed = 0;

                /* Direct raise of SCU source 7 (SMPC) proves the source-table
                 * delivery independently of the SMPC engine. The IMS write is
                 * applied on its own tick first, so the staged application
                 * cannot clear a later raise of the masked bit. */
                delivery_ok =
                    vs_retail_reset(instance) == VS_OK &&
                    vs_core_write(instance, VS_SCU_REG_BASE + VS_SCU_IMS, 4U,
                                  UINT32_C(0x0000BF7F)) &&
                    vs_instance_advance(instance, 1U, &advance) == VS_OK;
                if (delivery_ok) {
                    delivery_ok =
                        vs_scu_raise_smpc(instance) == 1 &&
                        vs_instance_advance(instance, 2U, &advance) == VS_OK &&
                        advance.consumed_ticks == 2U &&
                        vs_retail_cpu_state_get(instance, &state) == VS_OK &&
                        state.pc == UINT32_C(0x200) &&
                        (state.sr & UINT32_C(0xF0)) == UINT32_C(0x80) &&
                        vs_core_read(instance, VS_SCU_REG_BASE + VS_SCU_IST, 4U, &value) &&
                        (value & (UINT32_C(1) << 7U)) == 0U &&
                        vs_core_read(instance, UINT32_C(0x06001FF8), 4U, &value) &&
                        value == UINT32_C(0x104);
                }
                if (delivery_ok)
                    checks[check_count++] = "smpc_raise_unmasked_entry";
                else
                    passed = 0;

                delivery_ok =
                    vs_retail_reset(instance) == VS_OK &&
                    vs_core_write(instance, VS_SCU_REG_BASE + VS_SCU_IMS, 4U,
                                  UINT32_C(0x0000BFFF)) &&
                    vs_instance_advance(instance, 1U, &advance) == VS_OK;
                if (delivery_ok) {
                    delivery_ok =
                        vs_scu_raise_smpc(instance) == 1 &&
                        vs_instance_advance(instance, 2U, &advance) == VS_OK &&
                        advance.consumed_ticks == 2U &&
                        vs_retail_cpu_state_get(instance, &state) == VS_OK &&
                        /* The third tick executes the loop BRA at 0x104, so
                         * PC rests on its delay slot 0x106, not the handler. */
                        state.pc == UINT32_C(0x106) &&
                        (state.sr & UINT32_C(0xF0)) == 0U &&
                        vs_core_read(instance, VS_SCU_REG_BASE + VS_SCU_IST, 4U, &value) &&
                        (value & (UINT32_C(1) << 7U)) != 0U;
                }
                if (delivery_ok)
                    checks[check_count++] = "smpc_raise_masked_pending";
                else
                    passed = 0;

                /* Only input 16 is modelled; a refused raise changes nothing. */
                value = 0U;
                if (vs_core_read(instance, VS_SCU_REG_BASE + VS_SCU_IST, 4U, &value) &&
                    vs_scu_raise_external(instance, 17U) == 0) {
                    uint32_t after = 0U;
                    if (vs_core_read(instance, VS_SCU_REG_BASE + VS_SCU_IST, 4U, &after) &&
                        after == value)
                        checks[check_count++] = "external16_wrong_input_refused";
                    else
                        passed = 0;
                } else {
                    passed = 0;
                }

                /* A non-retail instance is refused with no state change. */
                if (vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2, &profile6) == VS_OK &&
                    vs_scu_raise_external(profile6, 16U) == 0 &&
                    vs_instance_interrupt_work_get(profile6, &work) == VS_OK &&
                    work.ist == UINT32_C(0))
                    checks[check_count++] = "external16_non_retail_refused";
                else
                    passed = 0;
            }
            free(image);
        }
        if (profile6 != NULL) (void)vs_instance_destroy(&profile6);
    }

    /* Discovery: an unmodelled SCU offset is stubbed (read 0) and recorded,
     * while a modelled refusal (write-only IMS read, wrong-width RSEL read)
     * stays typed and is still recorded. A local list proves the 256-entry
     * bound and dedup through the record function. */
    {
        vs_retail_discovery_entry scu_entries[VS_RETAIL_DISCOVERY_MAX];
        vs_onchip local;
        size_t scu_count = 0U;
        uint32_t cap_index;
        int filled = 1;
        int discovery_ok;

        vs_retail_discovery_enable(instance);
        value = PROBE_SCU_SENTINEL;
        discovery_ok =
            vs_core_read(instance, VS_SCU_REG_BASE + UINT32_C(0xD0), 4U, &value) &&
            value == UINT32_C(0) &&
            vs_retail_discovery_get_scu(instance, scu_entries,
                                        VS_RETAIL_DISCOVERY_MAX, &scu_count) &&
            scu_count == 1U &&
            scu_entries[0].address == VS_SCU_REG_BASE + UINT32_C(0xD0) &&
            scu_entries[0].width == 4U && scu_entries[0].write == 0U;
        if (discovery_ok)
            checks[check_count++] = "discovery_unmodelled_scu_stubbed";
        else
            passed = 0;

        discovery_ok =
            scu_read_refused(instance, VS_SCU_REG_BASE + VS_SCU_IMS, 4U,
                             VS_GUEST_FAULT_SCU_UNADMITTED) &&
            vs_retail_discovery_get_scu(instance, scu_entries,
                                        VS_RETAIL_DISCOVERY_MAX, &scu_count) &&
            scu_count == 2U;
        if (discovery_ok)
            checks[check_count++] = "discovery_modelled_refusal_recorded";
        else
            passed = 0;

        discovery_ok =
            scu_read_refused(instance, VS_SCU_REG_BASE + VS_SCU_RSEL, 2U,
                             VS_GUEST_FAULT_SCU_ACCESS_WIDTH) &&
            vs_retail_discovery_get_scu(instance, scu_entries,
                                        VS_RETAIL_DISCOVERY_MAX, &scu_count) &&
            scu_count == 3U;
        if (discovery_ok)
            checks[check_count++] = "discovery_wrong_width_refused";
        else
            passed = 0;

        (void)memset(&local, 0, sizeof local);
        for (cap_index = 0U; cap_index < VS_ONCHIP_DISCOVERY_MAX; ++cap_index) {
            if (!vs_onchip_discovery_record_scu(&local, cap_index, 4U, 0,
                                                UINT32_C(0), UINT64_C(0))) {
                filled = 0;
                break;
            }
        }
        discovery_ok =
            filled &&
            vs_onchip_discovery_record_scu(&local, 0U, 4U, 0, UINT32_C(0),
                                           UINT64_C(0)) == 1 &&
            vs_onchip_discovery_record_scu(&local, VS_ONCHIP_DISCOVERY_MAX, 4U, 0,
                                           UINT32_C(0), UINT64_C(0)) == 0;
        if (discovery_ok)
            checks[check_count++] = "discovery_cap_256";
        else
            passed = 0;
    }

    (void)printf("{\"status\":\"%s\",\"cases\":[", passed ? "pass" : "fail");
    for (index = 0U; index < check_count; ++index) {
        if (index != 0U) (void)putchar(',');
        (void)printf("\"%s\"", checks[index]);
    }
    (void)printf("]}\n");

    (void)vs_instance_destroy(&instance);
    return passed && fflush(stdout) == 0 && ferror(stdout) == 0 ? 0 : 1;
}

#define PROBE_VDP2_CHECKS 24U

static int vdp2_read_word(vs_instance *instance, uint32_t address, uint32_t *out_value)
{
    uint32_t value = PROBE_SCU_SENTINEL;

    if (!vs_core_read(instance, address, 2U, &value)) return 0;
    *out_value = value;
    return 1;
}

static int vdp2_read_refused(vs_instance *instance, uint32_t address, size_t width,
                             vs_guest_fault_kind expected)
{
    uint32_t value = PROBE_SCU_SENTINEL;
    uint32_t fault_address = 0;

    if (vs_core_read(instance, address, width, &value)) return 0;
    if (value != PROBE_SCU_SENTINEL) return 0;
    return vs_core_data_fault(instance, &fault_address) == expected &&
           fault_address == address;
}

static int vdp2_write_refused(vs_instance *instance, uint32_t address, size_t width,
                              uint32_t value, vs_guest_fault_kind expected)
{
    uint32_t fault_address = 0;

    if (vs_core_write(instance, address, width, value)) return 0;
    return vs_core_data_fault(instance, &fault_address) == expected &&
           fault_address == address;
}

/* Advances through target_tick inclusive, in chunks no larger than one call
 * budget. vs_instance_advance writes the counters for the tick it is processing
 * before incrementing, so the registers hold target_tick's values after this
 * returns (tick T requires processing through T, not T - 1). */
static int vdp2_advance_through(vs_instance *instance, uint64_t *tick,
                                uint64_t target_tick)
{
    while (*tick <= target_tick) {
        const uint64_t remaining = target_tick + 1U - *tick;
        const uint64_t chunk =
            remaining < VS_DIRECT_LOAD_TICKS_PER_CALL ? remaining : VS_DIRECT_LOAD_TICKS_PER_CALL;
        vs_advance_result result;

        if (vs_instance_advance(instance, chunk, &result) != VS_OK) return 0;
        if (result.fault_kind != VS_GUEST_FAULT_NONE || result.consumed_ticks == 0U)
            return 0;
        *tick = result.total_ticks;
    }
    return 1;
}

/* Authored 512 KiB image shared by the device self-tests: reset PC 0x100,
 * reset SP 0x06002000, and BRA -2 (0xAFFE) with its NOP (0x0009) delay slot at
 * 0x100. The CPU loops without touching memory, so a self-test drives device
 * state only. Returns NULL on allocation or instance-creation failure. */
static vs_instance *probe_authored_instance(void)
{
    vs_instance *instance = NULL;
    uint8_t *image = calloc(1U, VS_RETAIL_BIOS_CAPACITY);

    if (image == NULL) return NULL;
    /* Reset vector: PC 0x00000100, SP 0x06002000 (big-endian). */
    image[0] = UINT8_C(0x00);
    image[1] = UINT8_C(0x00);
    image[2] = UINT8_C(0x01);
    image[3] = UINT8_C(0x00);
    image[4] = UINT8_C(0x06);
    image[5] = UINT8_C(0x00);
    image[6] = UINT8_C(0x20);
    image[7] = UINT8_C(0x00);
    image[0x100U] = UINT8_C(0xAF);
    image[0x101U] = UINT8_C(0xFE);
    image[0x102U] = UINT8_C(0x00);
    image[0x103U] = UINT8_C(0x09);
    if (vs_retail_create(&instance) != VS_OK) {
        free(image);
        return NULL;
    }
    if (vs_retail_load_bios(instance, image, VS_RETAIL_BIOS_CAPACITY) != VS_OK ||
        vs_retail_reset(instance) != VS_OK) {
        free(image);
        (void)vs_instance_destroy(&instance);
        return NULL;
    }
    free(image);
    return instance;
}

/* Proves the retail VDP2 counter model through the guest read/write path: the
 * counters are derived from the deterministic tick at the PAL 313-line model,
 * DISP gates VBLANK, and every other access is a typed refusal that commits
 * nothing. The authored program is BRA -2 plus its NOP delay slot, so the CPU
 * loops without touching memory. It asserts modelled counter behavior only; it
 * does not name a next boot blocker. */
static int vdp2_self_test(void)
{
    static const uint32_t tvmd_address = UINT32_C(0x25F80000);
    static const uint32_t tvstat_address = UINT32_C(0x25F80004);
    static const uint32_t hcnt_address = UINT32_C(0x25F80008);
    static const uint32_t vcnt_address = UINT32_C(0x25F8000A);
    const char *checks[PROBE_VDP2_CHECKS];
    size_t check_count = 0U;
    vs_instance *instance = NULL;
    uint64_t tick = 0U;
    uint32_t value = 0U;
    int passed = 1;
    size_t index;

    instance = probe_authored_instance();
    if (instance == NULL) {
        (void)fprintf(stderr, "virtuasaturn-probe: could not create the authored retail instance\n");
        return 1;
    }

    /* TVMD reset 0; a DISP write round-trips. */
    if (vdp2_read_word(instance, tvmd_address, &value) && value == UINT32_C(0))
        checks[check_count++] = "tvmd_reset_zero";
    else
        passed = 0;

    /* Tick 0 with DISP=0 forces VBLANK: 0x8 | ODD 0x2 | PAL 0x1 = 0x000B. */
    if (vdp2_advance_through(instance, &tick, UINT64_C(0)) &&
        vdp2_read_word(instance, tvstat_address, &value) && value == UINT32_C(0x000B))
        checks[check_count++] = "tvstat_tick0_disp_off";
    else
        passed = 0;

    if (vs_core_write(instance, tvmd_address, 2U, UINT32_C(0x8000)) &&
        vdp2_read_word(instance, tvmd_address, &value) && value == UINT32_C(0x8000))
        checks[check_count++] = "tvmd_disp_roundtrip";
    else
        passed = 0;

    /* Line 0 with DISP=1: no VBLANK or HBLANK, ODD 0x2 | PAL 0x1 = 0x0003. */
    if (vdp2_advance_through(instance, &tick, UINT64_C(1)) &&
        vdp2_read_word(instance, tvstat_address, &value) && value == UINT32_C(0x0003))
        checks[check_count++] = "tvstat_line0_disp_on";
    else
        passed = 0;

    /* A reserved TVMD value bit is a typed refusal that stores nothing. */
    if (vdp2_write_refused(instance, tvmd_address, 2U, UINT32_C(0x0008),
                           VS_GUEST_FAULT_DATA_RANGE) &&
        vdp2_read_word(instance, tvmd_address, &value) && value == UINT32_C(0x8000))
        checks[check_count++] = "tvmd_reserved_refused";
    else
        passed = 0;

    /* The counters are read-only; the refusal preserves the tick's values. */
    if (vdp2_write_refused(instance, tvstat_address, 2U, UINT32_C(0),
                           VS_GUEST_FAULT_DATA_RANGE) &&
        vdp2_write_refused(instance, hcnt_address, 2U, UINT32_C(0),
                           VS_GUEST_FAULT_DATA_RANGE) &&
        vdp2_write_refused(instance, vcnt_address, 2U, UINT32_C(0),
                           VS_GUEST_FAULT_DATA_RANGE) &&
        vdp2_read_word(instance, tvstat_address, &value) && value == UINT32_C(0x0003))
        checks[check_count++] = "counters_write_refused";
    else
        passed = 0;

    /* Word-only: byte and longword accesses are typed refusals. */
    if (vdp2_read_refused(instance, tvmd_address, 1U, VS_GUEST_FAULT_DATA_RANGE) &&
        vdp2_write_refused(instance, tvmd_address, 1U, UINT32_C(0),
                           VS_GUEST_FAULT_DATA_RANGE))
        checks[check_count++] = "byte_refused";
    else
        passed = 0;
    if (vdp2_read_refused(instance, tvmd_address, 4U, VS_GUEST_FAULT_DATA_RANGE) &&
        vdp2_write_refused(instance, tvmd_address, 4U, UINT32_C(0),
                           VS_GUEST_FAULT_DATA_RANGE))
        checks[check_count++] = "longword_refused";
    else
        passed = 0;

    /* The four modelled registers are 16-bit, so a byte read of a register's
     * upper byte is still a modelled access: a typed wrong-width refusal, never
     * a synthesized value. */
    if (vdp2_read_refused(instance, UINT32_C(0x25F80001), 1U,
                          VS_GUEST_FAULT_DATA_RANGE))
        checks[check_count++] = "upper_byte_refused";
    else
        passed = 0;

    /* An unmodelled offset is a typed refusal with the destination and stored
     * state unchanged (normal mode never stubs). */
    if (vdp2_read_refused(instance, UINT32_C(0x25F80010), 4U, VS_GUEST_FAULT_DATA_RANGE) &&
        vdp2_write_refused(instance, UINT32_C(0x25F80010), 4U, UINT32_C(0xDEADBEEF),
                           VS_GUEST_FAULT_DATA_RANGE) &&
        vdp2_read_word(instance, tvmd_address, &value) && value == UINT32_C(0x8000))
        checks[check_count++] = "unmodelled_offset_refused";
    else
        passed = 0;

    /* Tick 768: HCNT 768 and HBLANK 0x4 | ODD 0x2 | PAL 0x1 = 0x0007. */
    if (vdp2_advance_through(instance, &tick, UINT64_C(768)) &&
        vdp2_read_word(instance, hcnt_address, &value) && value == UINT32_C(768) &&
        vdp2_read_word(instance, tvstat_address, &value) && value == UINT32_C(0x0007))
        checks[check_count++] = "hblank_tick_768";
    else
        passed = 0;

    /* Tick 229376: VCNT 224 and VBLANK 0x8 | ODD 0x2 | PAL 0x1 = 0x000B. */
    if (vdp2_advance_through(instance, &tick, UINT64_C(229376)) &&
        vdp2_read_word(instance, vcnt_address, &value) && value == UINT32_C(224) &&
        vdp2_read_word(instance, tvstat_address, &value) && value == UINT32_C(0x000B))
        checks[check_count++] = "vblank_in_line_224";
    else
        passed = 0;

    /* The 320512-tick frame boundary wraps VCNT to 0. */
    if (vdp2_advance_through(instance, &tick, UINT64_C(320512)) &&
        vdp2_read_word(instance, vcnt_address, &value) && value == UINT32_C(0) &&
        vdp2_read_word(instance, hcnt_address, &value) && value == UINT32_C(0))
        checks[check_count++] = "frame_boundary_vcnt_zero";
    else
        passed = 0;

    /* Discovery: an unmodelled VDP2 offset is stubbed (read 0) and recorded,
     * while a modelled read-only refusal (TVSTAT write) and a wrong-width
     * modelled read stay typed and are still recorded. */
    {
        vs_retail_discovery_entry vdp2_entries[VS_RETAIL_DISCOVERY_MAX];
        size_t vdp2_count = 0U;
        int discovery_ok;

        vs_retail_discovery_enable(instance);
        value = PROBE_SCU_SENTINEL;
        discovery_ok =
            vs_core_read(instance, UINT32_C(0x25F80010), 4U, &value) &&
            value == UINT32_C(0) &&
            vs_retail_discovery_get_vdp2(instance, vdp2_entries,
                                         VS_RETAIL_DISCOVERY_MAX, &vdp2_count) &&
            vdp2_count == 1U &&
            vdp2_entries[0].address == UINT32_C(0x25F80010) &&
            vdp2_entries[0].width == 4U && vdp2_entries[0].write == 0U;
        if (discovery_ok)
            checks[check_count++] = "discovery_unmodelled_vdp2_stubbed";
        else
            passed = 0;

        discovery_ok =
            vdp2_write_refused(instance, tvstat_address, 2U, UINT32_C(0),
                               VS_GUEST_FAULT_DATA_RANGE) &&
            vs_retail_discovery_get_vdp2(instance, vdp2_entries,
                                         VS_RETAIL_DISCOVERY_MAX, &vdp2_count) &&
            vdp2_count == 2U;
        if (discovery_ok)
            checks[check_count++] = "discovery_modelled_refusal_recorded";
        else
            passed = 0;

        discovery_ok =
            vdp2_read_refused(instance, tvmd_address, 1U, VS_GUEST_FAULT_DATA_RANGE) &&
            vs_retail_discovery_get_vdp2(instance, vdp2_entries,
                                         VS_RETAIL_DISCOVERY_MAX, &vdp2_count) &&
            vdp2_count == 3U;
        if (discovery_ok)
            checks[check_count++] = "discovery_wrong_width_refused";
        else
            passed = 0;

        /* The upper byte of a modelled register is a modelled access, so its
         * wrong-width refusal stays typed instead of being discovery-stubbed. */
        discovery_ok =
            vdp2_read_refused(instance, UINT32_C(0x25F80001), 1U,
                              VS_GUEST_FAULT_DATA_RANGE) &&
            vs_retail_discovery_get_vdp2(instance, vdp2_entries,
                                         VS_RETAIL_DISCOVERY_MAX, &vdp2_count) &&
            vdp2_count == 4U;
        if (discovery_ok)
            checks[check_count++] = "discovery_upper_byte_refused";
        else
            passed = 0;

        /* An access that starts in the window but crosses out of it is an
         * address fault, never a stubbable unmodelled offset. */
        discovery_ok =
            vdp2_read_refused(instance, UINT32_C(0x25F800FF), 2U,
                              VS_GUEST_FAULT_DATA_RANGE) &&
            vs_retail_discovery_get_vdp2(instance, vdp2_entries,
                                         VS_RETAIL_DISCOVERY_MAX, &vdp2_count) &&
            vdp2_count == 5U;
        if (discovery_ok)
            checks[check_count++] = "discovery_crossing_window_refused";
        else
            passed = 0;
    }

    (void)printf("{\"status\":\"%s\",\"cases\":[", passed ? "pass" : "fail");
    for (index = 0U; index < check_count; ++index) {
        if (index != 0U) (void)putchar(',');
        (void)printf("\"%s\"", checks[index]);
    }
    (void)printf("]}\n");

    (void)vs_instance_destroy(&instance);
    return passed && fflush(stdout) == 0 && ferror(stdout) == 0 ? 0 : 1;
}

/* ---- Retail SMPC self-test ---- */
#define PROBE_SMPC_CHECKS 128U

static int smpc_read_byte(vs_instance *instance, uint32_t address, uint32_t *out_value)
{
    uint32_t value = PROBE_SCU_SENTINEL;

    if (!vs_core_read(instance, address, 1U, &value)) return 0;
    *out_value = value;
    return 1;
}

static int smpc_write_byte(vs_instance *instance, uint32_t address, uint32_t value)
{
    return vs_core_write(instance, address, 1U, value);
}

/* A refused write must report the typed kind at the accessed address and leave
 * the engine state unchanged; the caller asserts the surviving register. */
static int smpc_write_refused(vs_instance *instance, uint32_t address, size_t width,
                              uint32_t value, vs_guest_fault_kind expected)
{
    uint32_t fault_address = 0;

    if (vs_core_write(instance, address, width, value)) return 0;
    return vs_core_data_fault(instance, &fault_address) == expected &&
           fault_address == address;
}

/* A refused read must leave the caller's destination untouched and report the
 * expected typed kind at the accessed address. */
static int smpc_read_refused(vs_instance *instance, uint32_t address, size_t width,
                             vs_guest_fault_kind expected)
{
    uint32_t value = PROBE_SCU_SENTINEL;
    uint32_t fault_address = 0;

    if (vs_core_read(instance, address, width, &value)) return 0;
    if (value != PROBE_SCU_SENTINEL) return 0;
    return vs_core_data_fault(instance, &fault_address) == expected &&
           fault_address == address;
}

/* Issues one command through the guest path and advances the two ticks the
 * next-tick completion needs: due = issue tick + 1 and the completion is
 * checked at the top of the following iteration, so the issue tick alone does
 * not complete it. */
static int smpc_issue_command(vs_instance *instance, uint8_t code)
{
    vs_advance_result result;

    if (!smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_COMREG, code)) return 0;
    if (vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK ||
        result.fault_kind != VS_GUEST_FAULT_NONE)
        return 0;
    return vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK &&
           result.fault_kind == VS_GUEST_FAULT_NONE;
}

/* One command answered with OREG31 equal to its code and an optional OREG
 * effect byte. */
static int smpc_command_answers(vs_instance *instance, uint8_t code,
                                uint32_t effect_offset, uint32_t effect_value)
{
    uint32_t value = 0U;

    if (!smpc_issue_command(instance, code)) return 0;
    if (!smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_OREG31, &value) ||
        value != (uint32_t)code)
        return 0;
    if (effect_offset == 0U) return 1;
    return smpc_read_byte(instance, VS_SMPC_REG_BASE + effect_offset, &value) &&
           value == effect_value;
}

/* Reads OREG[index] through the guest path. */
static int smpc_read_oreg(vs_instance *instance, uint32_t index, uint32_t *out_value)
{
    return smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_OREG0 + 2U * index, out_value);
}

/* Writes the INTBACK parameters and issues the command through the two-tick
 * helper. An invalid parameter set is refused at COMREG acceptance. */
static int smpc_issue_intback(vs_instance *instance, uint32_t ireg0, uint32_t ireg1)
{
    return smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_IREG0, ireg0) &&
           smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_IREG1, ireg1) &&
           smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_IREG2,
                           (uint32_t)VS_SMPC_INTBACK_IREG2_REQUIRED) &&
           smpc_issue_command(instance, VS_SMPC_INTBACK_CODE);
}

/* Captures the master PC/SP and a 16-byte WorkRAM slice so a reset-state toggle
 * can prove no 68000 or slave instruction executed and memory was untouched. */
static int reset_state_snapshot(vs_instance *instance, vs_cpu_state *out_state,
                                uint8_t out_ram[16])
{
    return vs_retail_cpu_state_get(instance, out_state) == VS_OK &&
           vs_retail_read_memory(instance, UINT32_C(0x06000000), out_ram, 16U) == VS_OK;
}

/* Compares the master PC/SP and the WorkRAM slice against a prior snapshot. The
 * authored program is a two-tick BRA loop, so the master returns to the same PC
 * after each even tick pair; any difference means a toggle executed something. */
static int reset_state_unchanged(vs_instance *instance,
                                 const vs_cpu_state *before,
                                 const uint8_t before_ram[16])
{
    vs_cpu_state after;
    uint8_t after_ram[16];

    if (!reset_state_snapshot(instance, &after, after_ram)) return 0;
    return after.pc == before->pc &&
           after.registers[15] == before->registers[15] &&
           memcmp(after_ram, before_ram, sizeof after_ram) == 0;
}

/* Proves the retail SMPC tracer end-to-end through the guest read/write path:
 * the measured first access (a COMREG write with no prior SF or IREG access) is
 * accepted while idle, sets SF busy and completes on the next deterministic
 * tick with SF clear and OREG31 equal to the command code. Busy and unknown
 * codes are typed refusals that change nothing. The register-map matrix proves
 * every access class, the alias and the modelled-offset predicate. */
static int smpc_self_test(void)
{
    const char *checks[PROBE_SMPC_CHECKS];
    size_t check_count = 0U;
    vs_instance *instance = probe_authored_instance();
    vs_advance_result result;
    vs_cpu_state before;
    vs_retail_cpu_reset_states states;
    uint8_t before_ram[16];
    uint32_t value = 0U;
    int passed = 1;
    size_t index;
    int ok;

    if (instance == NULL) {
        (void)fprintf(stderr, "virtuasaturn-probe: could not create the authored retail instance\n");
        return 1;
    }

    /* Reset: the readable registers answer 0 through the guest path. The
     * write-only registers have no read, so their reset values are checked on a
     * stack model reset by the same function vs_retail_reset calls. */
    ok = smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_SR, &value) && value == 0U &&
         smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_SF, &value) && value == 0U &&
         smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_OREG0, &value) && value == 0U &&
         smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_OREG31, &value) && value == 0U &&
         smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_PDR1, &value) && value == 0U;
    {
        vs_smpc model;

        vs_smpc_reset(&model);
        ok = ok && model.ireg[0] == 0U && model.ireg[VS_SMPC_IREG_COUNT - 1U] == 0U &&
             model.ddr1 == 0U && model.exle == 0U && model.busy == 0U && model.due == 0U;
    }
    if (ok)
        checks[check_count++] = "register_map_reset_zero";
    else
        passed = 0;

    /* SR and OREG are read-only: a write refuses and the prior value survives. */
    ok = smpc_write_refused(instance, VS_SMPC_REG_BASE + VS_SMPC_SR, 1U, UINT32_C(0x40),
                            VS_GUEST_FAULT_DATA_RANGE) &&
         smpc_write_refused(instance, VS_SMPC_REG_BASE + VS_SMPC_OREG0, 1U, UINT32_C(0xaa),
                            VS_GUEST_FAULT_DATA_RANGE) &&
         smpc_write_refused(instance, VS_SMPC_REG_BASE + VS_SMPC_OREG31, 1U, UINT32_C(0xbb),
                            VS_GUEST_FAULT_DATA_RANGE) &&
         smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_SR, &value) && value == 0U &&
         smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_OREG0, &value) && value == 0U;
    if (ok)
        checks[check_count++] = "read_only_write_refused";
    else
        passed = 0;

    /* COMREG, IREG and the parallel-I/O control registers are write-only: a
     * read is a typed refusal, never a silent zero. */
    ok = smpc_read_refused(instance, VS_SMPC_REG_BASE + VS_SMPC_COMREG, 1U,
                           VS_GUEST_FAULT_DATA_RANGE) &&
         smpc_read_refused(instance, VS_SMPC_REG_BASE + VS_SMPC_IREG0, 1U,
                           VS_GUEST_FAULT_DATA_RANGE) &&
         smpc_read_refused(instance, VS_SMPC_REG_BASE + VS_SMPC_IREG6, 1U,
                           VS_GUEST_FAULT_DATA_RANGE) &&
         smpc_read_refused(instance, VS_SMPC_REG_BASE + VS_SMPC_DDR1, 1U,
                           VS_GUEST_FAULT_DATA_RANGE) &&
         smpc_read_refused(instance, VS_SMPC_REG_BASE + VS_SMPC_DDR2, 1U,
                           VS_GUEST_FAULT_DATA_RANGE) &&
         smpc_read_refused(instance, VS_SMPC_REG_BASE + VS_SMPC_IOSEL, 1U,
                           VS_GUEST_FAULT_DATA_RANGE) &&
         smpc_read_refused(instance, VS_SMPC_REG_BASE + VS_SMPC_EXLE, 1U,
                           VS_GUEST_FAULT_DATA_RANGE);
    if (ok)
        checks[check_count++] = "write_only_read_refused";
    else
        passed = 0;

    /* Every SMPC register is one byte wide; a word access is a refusal that
     * commits nothing (SF stays clear). */
    ok = smpc_read_refused(instance, VS_SMPC_REG_BASE + VS_SMPC_SR, 2U,
                           VS_GUEST_FAULT_DATA_RANGE) &&
         smpc_write_refused(instance, VS_SMPC_REG_BASE + VS_SMPC_COMREG, 2U,
                            UINT32_C(0x0002), VS_GUEST_FAULT_DATA_RANGE) &&
         smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_SF, &value) && value == 0U;
    if (ok)
        checks[check_count++] = "wrong_width_refused";
    else
        passed = 0;

    /* An even address and a gap refuse both a read and a write. */
    ok = smpc_read_refused(instance, UINT32_C(0x20100022), 1U, VS_GUEST_FAULT_DATA_RANGE) &&
         smpc_write_refused(instance, UINT32_C(0x20100022), 1U, UINT32_C(0x01),
                            VS_GUEST_FAULT_DATA_RANGE);
    if (ok)
        checks[check_count++] = "even_address_refused";
    else
        passed = 0;
    ok = smpc_read_refused(instance, UINT32_C(0x20100010), 1U, VS_GUEST_FAULT_DATA_RANGE) &&
         smpc_write_refused(instance, UINT32_C(0x20100010), 1U, UINT32_C(0x01),
                            VS_GUEST_FAULT_DATA_RANGE);
    if (ok)
        checks[check_count++] = "gap_refused";
    else
        passed = 0;

    /* A span that starts in the window but leaves it is an address fault, not a
     * widened read. */
    ok = smpc_read_refused(instance, UINT32_C(0x2010007F), 2U, VS_GUEST_FAULT_DATA_RANGE);
    if (ok)
        checks[check_count++] = "crossing_window_refused";
    else
        passed = 0;

    /* The modelled-offset predicate accepts only the documented byte offsets. */
    ok = vs_smpc_modelled_offset(VS_SMPC_COMREG) &&
         vs_smpc_modelled_offset(VS_SMPC_SR) &&
         vs_smpc_modelled_offset(VS_SMPC_SF) &&
         vs_smpc_modelled_offset(VS_SMPC_IREG0) &&
         vs_smpc_modelled_offset(VS_SMPC_OREG31) &&
         vs_smpc_modelled_offset(VS_SMPC_PDR1) &&
         !vs_smpc_modelled_offset(UINT32_C(0x20)) &&
         !vs_smpc_modelled_offset(UINT32_C(0x22)) &&
         !vs_smpc_modelled_offset(UINT32_C(0x62));
    if (ok)
        checks[check_count++] = "modelled_offset_predicate";
    else
        passed = 0;

    /* MSHON 0x00 is also the reset value of OREG31, so SF busy -> clear is the
     * discriminating assertion for the handshake. */
    ok = smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_COMREG, UINT32_C(0x00)) &&
         smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_SF, &value) && value == UINT32_C(1) &&
         smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_OREG31, &value) && value == UINT32_C(0);
    if (ok)
        ok = smpc_write_refused(instance, VS_SMPC_REG_BASE + VS_SMPC_COMREG, 1U,
                                UINT32_C(0x02), VS_GUEST_FAULT_DATA_RANGE) &&
             smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_SF, &value) && value == UINT32_C(1);
    if (ok)
        ok = vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK &&
             result.fault_kind == VS_GUEST_FAULT_NONE &&
             smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_SF, &value) && value == UINT32_C(1);
    if (ok)
        ok = vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK &&
             result.fault_kind == VS_GUEST_FAULT_NONE &&
             smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_SF, &value) && value == UINT32_C(0) &&
             smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_OREG31, &value) && value == UINT32_C(0x00);
    if (ok)
        checks[check_count++] = "comreg_issue_completes";
    else
        passed = 0;

    /* SYSRES 0x0D and any other unmodelled code are typed refusals that leave
     * SF, OREG31 and the command state unchanged. */
    ok = smpc_write_refused(instance, VS_SMPC_REG_BASE + VS_SMPC_COMREG, 1U, UINT32_C(0x0d),
                            VS_GUEST_FAULT_DATA_RANGE) &&
         smpc_write_refused(instance, VS_SMPC_REG_BASE + VS_SMPC_COMREG, 1U, UINT32_C(0x7f),
                            VS_GUEST_FAULT_DATA_RANGE) &&
         smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_SF, &value) && value == UINT32_C(0) &&
         smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_OREG31, &value) && value == UINT32_C(0x00);
    if (ok)
        checks[check_count++] = "unknown_command_refused";
    else
        passed = 0;

    /* The cache-through alias shares one engine: an alias COMREG write is
     * accepted, SF is visible through both addresses and completion writes the
     * shared OREG31. */
    ok = smpc_write_byte(instance, UINT32_C(0x0010001f), UINT32_C(0x02)) &&
         smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_SF, &value) && value == UINT32_C(1) &&
         smpc_read_byte(instance, UINT32_C(0x00100063), &value) && value == UINT32_C(1) &&
         vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK &&
         result.fault_kind == VS_GUEST_FAULT_NONE &&
         smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_SF, &value) && value == UINT32_C(1) &&
         vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK &&
         result.fault_kind == VS_GUEST_FAULT_NONE &&
         smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_SF, &value) && value == UINT32_C(0) &&
         smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_OREG31, &value) && value == UINT32_C(0x02) &&
         smpc_read_byte(instance, UINT32_C(0x0010005f), &value) && value == UINT32_C(0x02);
    if (ok)
        checks[check_count++] = "alias_shares_state";
    else
        passed = 0;

    /* SF accepts only 01H and reflects bit 0; PDR1 round-trips. */
    ok = smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_SF, UINT32_C(0x01)) &&
         smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_SF, &value) && value == UINT32_C(1) &&
         smpc_write_refused(instance, VS_SMPC_REG_BASE + VS_SMPC_SF, 1U, UINT32_C(0x02),
                            VS_GUEST_FAULT_DATA_RANGE) &&
         smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_SF, &value) && value == UINT32_C(1) &&
         smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_PDR1, UINT32_C(0xa5)) &&
         smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_PDR1, &value) && value == UINT32_C(0xa5);
    if (ok)
        checks[check_count++] = "sf_pdr_roundtrip";
    else
        passed = 0;

    /* ---- The eleven named commands answer with their documented effects ---- */
    ok = vs_retail_reset(instance) == VS_OK;

    /* MSHON and NMIREQ acknowledge with OREG31 only: neither invents a status
     * or device effect, so OREG0-30 stay at their reset zero. */
    if (ok) {
        for (index = 0U; ok && index < 31U; ++index)
            ok = smpc_read_byte(instance,
                                VS_SMPC_REG_BASE + VS_SMPC_OREG0 + 2U * index, &value) &&
                 value == 0U;
        ok = ok && smpc_command_answers(instance, UINT8_C(0x00), 0U, 0U);
        for (index = 0U; ok && index < 31U; ++index)
            ok = smpc_read_byte(instance,
                                VS_SMPC_REG_BASE + VS_SMPC_OREG0 + 2U * index, &value) &&
                 value == 0U;
        ok = ok && smpc_command_answers(instance, UINT8_C(0x18), 0U, 0U);
        for (index = 0U; ok && index < 31U; ++index)
            ok = smpc_read_byte(instance,
                                VS_SMPC_REG_BASE + VS_SMPC_OREG0 + 2U * index, &value) &&
                 value == 0U;
    }
    if (ok)
        checks[check_count++] = "parameterless_oreg_payload";
    else
        passed = 0;

    ok = smpc_command_answers(instance, UINT8_C(0x00), 0U, 0U);
    if (ok)
        checks[check_count++] = "command_mshon";
    else
        passed = 0;
    ok = smpc_command_answers(instance, UINT8_C(0x02), 0U, 0U);
    if (ok)
        checks[check_count++] = "command_sshon";
    else
        passed = 0;
    ok = smpc_command_answers(instance, UINT8_C(0x03), 0U, 0U);
    if (ok)
        checks[check_count++] = "command_sshoff";
    else
        passed = 0;
    /* OREG10 carries the sound-reset status byte (0x35 is OREG10). */
    ok = smpc_command_answers(instance, UINT8_C(0x06), UINT32_C(0x35), UINT32_C(0x37));
    if (ok)
        checks[check_count++] = "command_sndon";
    else
        passed = 0;
    ok = smpc_command_answers(instance, UINT8_C(0x07), UINT32_C(0x35), UINT32_C(0x36));
    if (ok)
        checks[check_count++] = "command_sndoff";
    else
        passed = 0;
    /* OREG11 carries the CD-reset status byte (0x37 is OREG11). */
    ok = smpc_command_answers(instance, UINT8_C(0x08), UINT32_C(0x37), UINT32_C(0x40));
    if (ok)
        checks[check_count++] = "command_cdon";
    else
        passed = 0;
    ok = smpc_command_answers(instance, UINT8_C(0x09), UINT32_C(0x37), UINT32_C(0x00));
    if (ok)
        checks[check_count++] = "command_cdoff";
    else
        passed = 0;
    /* INTBACK parameters are written here so the same case stays valid once
     * Task 2 validates them; Task 1 asserts the code answer only. */
    ok = smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_IREG0, UINT32_C(0x01)) &&
         smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_IREG1, UINT32_C(0x40)) &&
         smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_IREG2, UINT32_C(0xf0)) &&
         smpc_command_answers(instance, UINT8_C(0x10), 0U, 0U);
    if (ok)
        checks[check_count++] = "command_intback";
    else
        passed = 0;
    ok = smpc_command_answers(instance, UINT8_C(0x18), 0U, 0U);
    if (ok)
        checks[check_count++] = "command_nmireq";
    else
        passed = 0;
    ok = smpc_command_answers(instance, UINT8_C(0x19), 0U, 0U);
    if (ok)
        checks[check_count++] = "command_resenab";
    else
        passed = 0;
    ok = smpc_command_answers(instance, UINT8_C(0x1a), 0U, 0U);
    if (ok)
        checks[check_count++] = "command_resdisa";
    else
        passed = 0;

    /* A second COMREG write while the first command is busy is a typed refusal
     * that changes nothing, and the first command still completes. */
    ok = smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_COMREG, UINT32_C(0x00)) &&
         smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_SF, &value) && value == UINT32_C(1) &&
         smpc_write_refused(instance, VS_SMPC_REG_BASE + VS_SMPC_COMREG, 1U, UINT32_C(0x02),
                            VS_GUEST_FAULT_DATA_RANGE) &&
         smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_SF, &value) && value == UINT32_C(1) &&
         vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK &&
         result.fault_kind == VS_GUEST_FAULT_NONE &&
         vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK &&
         result.fault_kind == VS_GUEST_FAULT_NONE &&
         smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_SF, &value) && value == UINT32_C(0) &&
         smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_OREG31, &value) && value == UINT32_C(0x00);
    if (ok)
        checks[check_count++] = "busy_comreg_refused";
    else
        passed = 0;

    /* The four paired commands update their model flag as documented; the flag
     * has no OREG bit of its own, so it is asserted on the pure model. */
    {
        vs_smpc model;

        vs_smpc_reset(&model);
        ok = vs_smpc_write(&model, VS_SMPC_REG_BASE + VS_SMPC_COMREG, 1U, UINT8_C(0x02), UINT64_C(0), NULL) ==
                 VS_GUEST_FAULT_NONE &&
             vs_smpc_tick(&model, UINT64_C(1)) == 0 && model.slave_on == 1U &&
             vs_smpc_write(&model, VS_SMPC_REG_BASE + VS_SMPC_COMREG, 1U, UINT8_C(0x03), UINT64_C(2), NULL) ==
                 VS_GUEST_FAULT_NONE &&
             vs_smpc_tick(&model, UINT64_C(3)) == 0 && model.slave_on == 0U &&
             vs_smpc_write(&model, VS_SMPC_REG_BASE + VS_SMPC_COMREG, 1U, UINT8_C(0x19), UINT64_C(4), NULL) ==
                 VS_GUEST_FAULT_NONE &&
             vs_smpc_tick(&model, UINT64_C(5)) == 0 && model.reset_enable == 1U &&
             vs_smpc_write(&model, VS_SMPC_REG_BASE + VS_SMPC_COMREG, 1U, UINT8_C(0x1a), UINT64_C(6), NULL) ==
                 VS_GUEST_FAULT_NONE &&
             vs_smpc_tick(&model, UINT64_C(7)) == 0 && model.reset_enable == 0U &&
             vs_smpc_write(&model, VS_SMPC_REG_BASE + VS_SMPC_COMREG, 1U, UINT8_C(0x06), UINT64_C(8), NULL) ==
                 VS_GUEST_FAULT_NONE &&
             vs_smpc_tick(&model, UINT64_C(9)) == 0 && model.sndres == 1U &&
             model.oreg[10] == UINT8_C(0x37) &&
             vs_smpc_write(&model, VS_SMPC_REG_BASE + VS_SMPC_COMREG, 1U, UINT8_C(0x07), UINT64_C(10), NULL) ==
                 VS_GUEST_FAULT_NONE &&
             vs_smpc_tick(&model, UINT64_C(11)) == 0 && model.sndres == 0U &&
             model.oreg[10] == UINT8_C(0x36) &&
             vs_smpc_write(&model, VS_SMPC_REG_BASE + VS_SMPC_COMREG, 1U, UINT8_C(0x08), UINT64_C(12), NULL) ==
                 VS_GUEST_FAULT_NONE &&
             vs_smpc_tick(&model, UINT64_C(13)) == 0 && model.cdres == 1U &&
             model.oreg[11] == UINT8_C(0x40) &&
             vs_smpc_write(&model, VS_SMPC_REG_BASE + VS_SMPC_COMREG, 1U, UINT8_C(0x09), UINT64_C(14), NULL) ==
                 VS_GUEST_FAULT_NONE &&
             vs_smpc_tick(&model, UINT64_C(15)) == 0 && model.cdres == 0U &&
             model.oreg[11] == UINT8_C(0x00);
    }
    if (ok)
        checks[check_count++] = "command_state_flags";
    else
        passed = 0;

    /* ---- Typed reset states: derived from the SMPC flags, no execution ---- */
    /* A fresh reset leaves the master running and both the slave SH-2 and the
     * 68000 held. */
    ok = vs_retail_reset(instance) == VS_OK &&
         vs_retail_cpu_reset_states_get(instance, &states) == VS_OK &&
         states.master == VS_RETAIL_CPU_RUNNING &&
         states.slave == VS_RETAIL_CPU_HELD &&
         states.m68k == VS_RETAIL_CPU_HELD;
    if (ok)
        checks[check_count++] = "reset_states_default";
    else
        passed = 0;

    /* SNDOFF keeps the 68000 held and SNDON releases the typed state; both
     * acknowledge OREG31 and OREG10 with SF clear, and neither runs a 68000
     * instruction nor touches WorkRAM. */
    ok = vs_retail_reset(instance) == VS_OK &&
         reset_state_snapshot(instance, &before, before_ram) &&
         vs_retail_cpu_reset_states_get(instance, &states) == VS_OK &&
         states.m68k == VS_RETAIL_CPU_HELD &&
         smpc_command_answers(instance, UINT8_C(0x07), UINT32_C(0x35), UINT32_C(0x36)) &&
         smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_SF, &value) && value == 0U &&
         vs_retail_cpu_reset_states_get(instance, &states) == VS_OK &&
         states.m68k == VS_RETAIL_CPU_HELD &&
         smpc_command_answers(instance, UINT8_C(0x06), UINT32_C(0x35), UINT32_C(0x37)) &&
         smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_SF, &value) && value == 0U &&
         vs_retail_cpu_reset_states_get(instance, &states) == VS_OK &&
         states.m68k == VS_RETAIL_CPU_RUNNING &&
         reset_state_unchanged(instance, &before, before_ram);
    if (ok)
        checks[check_count++] = "snd_toggle_reset_state";
    else
        passed = 0;

    /* SSHON releases the slave SH-2 typed state and SSHOFF holds it again; the
     * master PC/SP and WorkRAM are identical, proving the slave did not run. */
    ok = vs_retail_reset(instance) == VS_OK &&
         reset_state_snapshot(instance, &before, before_ram) &&
         vs_retail_cpu_reset_states_get(instance, &states) == VS_OK &&
         states.slave == VS_RETAIL_CPU_HELD &&
         smpc_command_answers(instance, UINT8_C(0x02), 0U, 0U) &&
         vs_retail_cpu_reset_states_get(instance, &states) == VS_OK &&
         states.slave == VS_RETAIL_CPU_RUNNING &&
         smpc_command_answers(instance, UINT8_C(0x03), 0U, 0U) &&
         vs_retail_cpu_reset_states_get(instance, &states) == VS_OK &&
         states.slave == VS_RETAIL_CPU_HELD &&
         reset_state_unchanged(instance, &before, before_ram);
    if (ok)
        checks[check_count++] = "ssh_toggle_reset_state";
    else
        passed = 0;

    /* ---- INTBACK status, area, pad and SR layouts ---- */
    /* A fresh engine, then CDON so the status block reports the released CD
     * reset. PEN=0 (IREG1 0x00) selects the status page. */
    {
        uint32_t oreg[VS_SMPC_OREG_COUNT] = {0};

        ok = vs_retail_reset(instance) == VS_OK &&
             smpc_command_answers(instance, UINT8_C(0x08), UINT32_C(0x37),
                                  UINT32_C(0x40)) &&
             smpc_issue_intback(instance, UINT32_C(0x01), UINT32_C(0x00));
        for (index = 0U; ok && index < VS_SMPC_OREG_COUNT; ++index)
            ok = smpc_read_oreg(instance, (uint32_t)index, &oreg[index]);

        if (ok && oreg[9] == (uint32_t)VS_SMPC_AREA_EUROPE)
            checks[check_count++] = "intback_europe";
        else
            passed = 0;

        ok = ok && oreg[0] == UINT32_C(0x40) && oreg[1] == UINT32_C(0x19) &&
             oreg[2] == UINT32_C(0x95) && oreg[3] == UINT32_C(0x01) &&
             oreg[4] == UINT32_C(0x01) && oreg[5] == UINT32_C(0x00) &&
             oreg[6] == UINT32_C(0x00) && oreg[7] == UINT32_C(0x00) &&
             oreg[8] == UINT32_C(0x00) && oreg[10] == UINT32_C(0x36) &&
             oreg[11] == UINT32_C(0x40) && oreg[12] == UINT32_C(0x00) &&
             oreg[13] == UINT32_C(0x00) && oreg[14] == UINT32_C(0x00) &&
             oreg[15] == UINT32_C(0x00) && oreg[31] == (uint32_t)VS_SMPC_INTBACK_CODE;
        if (ok)
            checks[check_count++] = "intback_status";
        else
            passed = 0;

        ok = ok && smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_SR, &value) &&
             value == (uint32_t)VS_SMPC_SR_STATUS;
        if (ok)
            checks[check_count++] = "intback_sr_status";
        else
            passed = 0;
    }

    /* P2MD 1 requests the empty port-2 byte; PEN stays 0. */
    {
        uint32_t oreg[VS_SMPC_OREG_COUNT] = {0};

        ok = smpc_issue_intback(instance, UINT32_C(0x01), UINT32_C(0x40));
        for (index = 0U; ok && index < VS_SMPC_OREG_COUNT; ++index)
            ok = smpc_read_oreg(instance, (uint32_t)index, &oreg[index]);
        ok = ok && oreg[16] == UINT32_C(0xf1) && oreg[17] == UINT32_C(0x02) &&
             oreg[18] == UINT32_C(0xff) && oreg[19] == UINT32_C(0xff) &&
             oreg[20] == UINT32_C(0xf0) && oreg[31] == (uint32_t)VS_SMPC_INTBACK_CODE;
        if (ok)
            checks[check_count++] = "intback_pad";
        else
            passed = 0;
    }

    /* PEN=1 selects the peripheral-control page: IREG1 0xCA yields SR 0xCC. */
    {
        uint32_t sr_value = 0U;

        ok = smpc_issue_intback(instance, UINT32_C(0x01), UINT32_C(0xca)) &&
             smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_SR, &sr_value);
        ok = ok && sr_value == UINT32_C(0xcc) &&
             smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_OREG31, &value) &&
             value == (uint32_t)VS_SMPC_INTBACK_CODE;
        if (ok)
            checks[check_count++] = "intback_sr_peripheral";
        else
            passed = 0;
    }

    /* An invalid IREG0 (high bit set) or IREG2 (not 0xF0) refuses at COMREG
     * acceptance and leaves SF, OREG31 and the state unchanged. */
    {
        uint32_t before = 0U;
        uint32_t after = 0U;

        ok = smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_OREG31, &before) &&
             smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_IREG0, UINT32_C(0x02)) &&
             smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_IREG1, UINT32_C(0x00)) &&
             smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_IREG2,
                             (uint32_t)VS_SMPC_INTBACK_IREG2_REQUIRED) &&
             smpc_write_refused(instance, VS_SMPC_REG_BASE + VS_SMPC_COMREG, 1U,
                                (uint32_t)VS_SMPC_INTBACK_CODE, VS_GUEST_FAULT_DATA_RANGE) &&
             smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_SF, &value) &&
             value == UINT32_C(0) &&
             smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_IREG0, UINT32_C(0x00)) &&
             smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_IREG2, UINT32_C(0x00)) &&
             smpc_write_refused(instance, VS_SMPC_REG_BASE + VS_SMPC_COMREG, 1U,
                                (uint32_t)VS_SMPC_INTBACK_CODE, VS_GUEST_FAULT_DATA_RANGE) &&
             smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_SF, &value) &&
             value == UINT32_C(0) &&
             smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_OREG31, &after) &&
             after == before;
        if (ok)
            checks[check_count++] = "intback_bad_ireg_refused";
        else
            passed = 0;
    }

    /* SNDON sets OREG10 bit 0 and CDOFF clears OREG11; INTBACK reports both. */
    {
        uint32_t oreg[VS_SMPC_OREG_COUNT] = {0};

        ok = vs_retail_reset(instance) == VS_OK &&
             smpc_command_answers(instance, UINT8_C(0x06), UINT32_C(0x35),
                                  UINT32_C(0x37)) &&
             smpc_command_answers(instance, UINT8_C(0x09), UINT32_C(0x37),
                                  UINT32_C(0x00)) &&
             smpc_issue_intback(instance, UINT32_C(0x01), UINT32_C(0x00));
        for (index = 0U; ok && index < VS_SMPC_OREG_COUNT; ++index)
            ok = smpc_read_oreg(instance, (uint32_t)index, &oreg[index]);
        ok = ok && (oreg[10] & UINT32_C(1)) == UINT32_C(1) &&
             oreg[11] == UINT32_C(0x00) &&
             oreg[31] == (uint32_t)VS_SMPC_INTBACK_CODE;
        if (ok)
            checks[check_count++] = "intback_after_sndon_cdoff";
        else
            passed = 0;
    }

    /* Status acquisition off (IREG0 bit 0 = 0) returns OREG0-15 all zero. */
    {
        uint32_t oreg[VS_SMPC_OREG_COUNT] = {0};

        ok = smpc_issue_intback(instance, UINT32_C(0x00), UINT32_C(0x00));
        for (index = 0U; ok && index < VS_SMPC_OREG_COUNT; ++index)
            ok = smpc_read_oreg(instance, (uint32_t)index, &oreg[index]);
        ok = ok && oreg[31] == (uint32_t)VS_SMPC_INTBACK_CODE;
        for (index = 0U; ok && index < 16U; ++index) ok = oreg[index] == UINT32_C(0);
        if (ok)
            checks[check_count++] = "intback_status_off";
        else
            passed = 0;
    }

    /* ---- Discovery: the SMPC access list and the command log ---- */
    {
        vs_retail_discovery_entry smpc_entries[VS_RETAIL_DISCOVERY_MAX];
        vs_retail_smpc_command_entry command_entries[VS_RETAIL_DISCOVERY_MAX];
        vs_onchip local;
        size_t smpc_count = 0U;
        size_t command_count = 0U;
        uint32_t cap_index;
        int filled = 1;
        int discovery_ok;

        ok = vs_retail_reset(instance) == VS_OK;
        vs_retail_discovery_enable(instance);

        /* An unmodelled SMPC offset is stubbed (read 0) and recorded. */
        value = PROBE_SCU_SENTINEL;
        discovery_ok = ok &&
            vs_core_read(instance, UINT32_C(0x20100010), 1U, &value) &&
            value == UINT32_C(0) &&
            vs_retail_discovery_get_smpc(instance, smpc_entries,
                                         VS_RETAIL_DISCOVERY_MAX, &smpc_count) &&
            smpc_count == 1U &&
            smpc_entries[0].address == UINT32_C(0x20100010) &&
            smpc_entries[0].width == 1U && smpc_entries[0].write == 0U;
        if (discovery_ok)
            checks[check_count++] = "discovery_unmodelled_smpc_stubbed";
        else
            passed = 0;

        /* A read of write-only COMREG stays a typed refusal and is recorded. */
        discovery_ok =
            smpc_read_refused(instance, VS_SMPC_REG_BASE + VS_SMPC_COMREG, 1U,
                              VS_GUEST_FAULT_DATA_RANGE) &&
            vs_retail_discovery_get_smpc(instance, smpc_entries,
                                         VS_RETAIL_DISCOVERY_MAX, &smpc_count) &&
            smpc_count == 2U;
        if (discovery_ok)
            checks[check_count++] = "discovery_modelled_refusal_recorded";
        else
            passed = 0;

        /* A wrong-width access to a modelled register stays a typed refusal. */
        discovery_ok =
            smpc_read_refused(instance, VS_SMPC_REG_BASE + VS_SMPC_SR, 2U,
                              VS_GUEST_FAULT_DATA_RANGE) &&
            vs_retail_discovery_get_smpc(instance, smpc_entries,
                                         VS_RETAIL_DISCOVERY_MAX, &smpc_count) &&
            smpc_count == 3U;
        if (discovery_ok)
            checks[check_count++] = "discovery_wrong_width_refused";
        else
            passed = 0;

        /* An unknown command is logged while the write still refuses, and the
         * same command/IREG tuple twice appears once. */
        discovery_ok =
            smpc_write_refused(instance, VS_SMPC_REG_BASE + VS_SMPC_COMREG, 1U,
                               UINT32_C(0x7f), VS_GUEST_FAULT_DATA_RANGE) &&
            smpc_write_refused(instance, VS_SMPC_REG_BASE + VS_SMPC_COMREG, 1U,
                               UINT32_C(0x7f), VS_GUEST_FAULT_DATA_RANGE) &&
            vs_retail_discovery_get_smpc_commands(instance, command_entries,
                                                  VS_RETAIL_DISCOVERY_MAX,
                                                  &command_count) &&
            command_count == 1U &&
            command_entries[0].command == UINT8_C(0x7f) &&
            command_entries[0].ireg[0] == UINT8_C(0) &&
            command_entries[0].ireg[VS_SMPC_IREG_COUNT - 1U] == UINT8_C(0);
        if (discovery_ok)
            checks[check_count++] = "discovery_command_log_dedup";
        else
            passed = 0;

        /* A distinct tuple appends; the 256-entry bound returns 1 for a known
         * tuple and 0 for the 257th distinct one. */
        (void)memset(&local, 0, sizeof local);
        for (cap_index = 0U; cap_index < VS_ONCHIP_DISCOVERY_MAX; ++cap_index) {
            uint8_t ireg[7] = {0};
            ireg[0] = (uint8_t)cap_index;
            ireg[1] = (uint8_t)(cap_index >> 8U);
            if (!vs_onchip_discovery_record_smpc_command(&local, UINT8_C(0x10),
                                                         ireg, UINT32_C(0),
                                                         UINT64_C(0))) {
                filled = 0;
                break;
            }
        }
        {
            const uint8_t known[7] = {0};
            const uint8_t fresh[7] = {0, 0, 0, 0, 0, 0, 1};

            discovery_ok = filled &&
                vs_onchip_discovery_record_smpc_command(&local, UINT8_C(0x10),
                                                        known, UINT32_C(0),
                                                        UINT64_C(0)) == 1 &&
                vs_onchip_discovery_record_smpc_command(&local, UINT8_C(0x10),
                                                        fresh, UINT32_C(0),
                                                        UINT64_C(0)) == 0;
        }
        if (discovery_ok)
            checks[check_count++] = "discovery_command_cap_256";
        else
            passed = 0;
    }

    /* ---- SCU internal source 7 delivery ---- */
    /* The authored image clears SR with LDC R0,SR at 0x100 (reset SR 0xF0
     * blocks level 8), NOPs at 0x102, loops at 0x104, and points the vector
     * 0x47 slot (0x11C) at a BRA -2 handler at 0x200. */
    {
        uint8_t *image = calloc(1U, VS_RETAIL_BIOS_CAPACITY);
        vs_advance_result advance = {0};
        vs_cpu_state state = {0};
        int delivery_ok;

        if (image == NULL) {
            (void)fprintf(stderr, "virtuasaturn-probe: out of memory\n");
            passed = 0;
        } else {
            image[2] = UINT8_C(0x01);
            image[4] = UINT8_C(0x06);
            image[6] = UINT8_C(0x20);
            image[0x100U] = UINT8_C(0x40);
            image[0x101U] = UINT8_C(0x0E);
            image[0x102U] = UINT8_C(0x00);
            image[0x103U] = UINT8_C(0x09);
            image[0x104U] = UINT8_C(0xAF);
            image[0x105U] = UINT8_C(0xFE);
            image[0x106U] = UINT8_C(0x00);
            image[0x107U] = UINT8_C(0x09);
            /* Vector 0x47 (0x11C) holds the handler address 0x00000200. */
            image[0x11EU] = UINT8_C(0x02);
            image[0x200U] = UINT8_C(0xAF);
            image[0x201U] = UINT8_C(0xFE);
            image[0x202U] = UINT8_C(0x00);
            image[0x203U] = UINT8_C(0x09);
            if (vs_retail_load_bios(instance, image, VS_RETAIL_BIOS_CAPACITY) != VS_OK ||
                vs_retail_reset(instance) != VS_OK) {
                (void)fprintf(stderr, "virtuasaturn-probe: could not load delivery image\n");
                passed = 0;
            } else {
                /* Unmasked: IMS 0xBF7F leaves bit 7 clear while bit 15 stays
                 * set and every reserved bit stays valid. INTBACK completes at
                 * the top of the second tick; LDC inhibits the next
                 * instruction, so the entry comes on the third tick with 0x104
                 * stacked. */
                delivery_ok =
                    vs_core_write(instance, VS_SCU_REG_BASE + VS_SCU_IMS, 4U,
                                  UINT32_C(0x0000BF7F)) &&
                    smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_IREG0, UINT32_C(0x01)) &&
                    smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_IREG1, UINT32_C(0xca)) &&
                    smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_IREG2,
                                    (uint32_t)VS_SMPC_INTBACK_IREG2_REQUIRED) &&
                    smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_COMREG,
                                    (uint32_t)VS_SMPC_INTBACK_CODE) &&
                    vs_instance_advance(instance, 3U, &advance) == VS_OK &&
                    advance.consumed_ticks == 3U &&
                    vs_retail_cpu_state_get(instance, &state) == VS_OK &&
                    state.pc == UINT32_C(0x200) &&
                    (state.sr & UINT32_C(0xF0)) == UINT32_C(0x80) &&
                    vs_core_read(instance, VS_SCU_REG_BASE + VS_SCU_IST, 4U, &value) &&
                    (value & (UINT32_C(1) << 7U)) == 0U &&
                    vs_core_read(instance, UINT32_C(0x06001FF8), 4U, &value) &&
                    value == UINT32_C(0x104);
                if (delivery_ok)
                    checks[check_count++] = "smpc_interrupt_unmasked";
                else
                    passed = 0;

                /* Masked: IMS 0xBFFF sets bit 7. The completion raises IST bit
                 * 7 but the CPU never enters; the third tick executes the loop
                 * BRA at 0x104, so PC rests on its delay slot 0x106 with SR I=0
                 * and the event still pending. */
                delivery_ok =
                    vs_retail_reset(instance) == VS_OK &&
                    vs_core_write(instance, VS_SCU_REG_BASE + VS_SCU_IMS, 4U,
                                  UINT32_C(0x0000BFFF)) &&
                    smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_IREG0, UINT32_C(0x01)) &&
                    smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_IREG1, UINT32_C(0xca)) &&
                    smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_IREG2,
                                    (uint32_t)VS_SMPC_INTBACK_IREG2_REQUIRED) &&
                    smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_COMREG,
                                    (uint32_t)VS_SMPC_INTBACK_CODE) &&
                    vs_instance_advance(instance, 3U, &advance) == VS_OK &&
                    advance.consumed_ticks == 3U &&
                    vs_retail_cpu_state_get(instance, &state) == VS_OK &&
                    state.pc == UINT32_C(0x106) &&
                    (state.sr & UINT32_C(0xF0)) == 0U &&
                    vs_core_read(instance, VS_SCU_REG_BASE + VS_SCU_IST, 4U, &value) &&
                    (value & (UINT32_C(1) << 7U)) != 0U;
                if (delivery_ok)
                    checks[check_count++] = "smpc_interrupt_masked";
                else
                    passed = 0;

                /* Unmask-after-completion: a completion that lands while IMS
                 * bit 7 is masked raises IST bit 7; the guest's later unmask
                 * must deliver it, not drop it. Two ticks complete the command
                 * and execute the NOP at 0x102, so the LDC inhibit has expired
                 * and 0x104 is the next instruction. The staged unmask applies
                 * at the third tick, which must enter the handler with 0x104
                 * stacked and clear the pending bit. */
                delivery_ok =
                    vs_retail_reset(instance) == VS_OK &&
                    vs_core_write(instance, VS_SCU_REG_BASE + VS_SCU_IMS, 4U,
                                  UINT32_C(0x0000BFFF)) &&
                    smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_IREG0, UINT32_C(0x01)) &&
                    smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_IREG1, UINT32_C(0xca)) &&
                    smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_IREG2,
                                    (uint32_t)VS_SMPC_INTBACK_IREG2_REQUIRED) &&
                    smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_COMREG,
                                    (uint32_t)VS_SMPC_INTBACK_CODE) &&
                    vs_instance_advance(instance, 2U, &advance) == VS_OK &&
                    advance.consumed_ticks == 2U &&
                    vs_core_read(instance, VS_SCU_REG_BASE + VS_SCU_IST, 4U, &value) &&
                    (value & (UINT32_C(1) << 7U)) != 0U &&
                    vs_core_write(instance, VS_SCU_REG_BASE + VS_SCU_IMS, 4U,
                                  UINT32_C(0x0000BF7F)) &&
                    vs_instance_advance(instance, 1U, &advance) == VS_OK &&
                    advance.consumed_ticks == 1U &&
                    vs_retail_cpu_state_get(instance, &state) == VS_OK &&
                    state.pc == UINT32_C(0x200) &&
                    (state.sr & UINT32_C(0xF0)) == UINT32_C(0x80) &&
                    vs_core_read(instance, VS_SCU_REG_BASE + VS_SCU_IST, 4U, &value) &&
                    (value & (UINT32_C(1) << 7U)) == 0U &&
                    vs_core_read(instance, UINT32_C(0x06001FF8), 4U, &value) &&
                    value == UINT32_C(0x104);
                if (delivery_ok)
                    checks[check_count++] = "smpc_interrupt_unmask_after_completion";
                else
                    passed = 0;
            }
            free(image);
        }
    }

    if (vs_scu_source_level(VS_SCU_SOURCE_SMPC) == UINT32_C(8) &&
        vs_scu_source_vector(VS_SCU_SOURCE_SMPC) == UINT32_C(0x47))
        checks[check_count++] = "smpc_interrupt_source7";
    else
        passed = 0;

    /* ---- A waiting retail CPU does not starve the SMPC completion tick ---- */
    /* Mechanism: the authored image's first instruction is SLEEP (opcode 0x001B,
     * enabled for the retail PROFILE6 rule set), which sets
     * cpus[0].waiting_for_interrupt; every later tick then skips the CPU step.
     * SNDON (0x06) is non-INTBACK, so its completion raises no interrupt and
     * the only possible stop is the waiting one. Issued at tick 0, it is due at
     * tick 1. If terminal_waiting ignored smpc.busy, the loop would stop as
     * waiting_for_interrupt at the end of tick 0 with SF still set, OREG31 still
     * 0 and no effect. Instead the guard lets tick 1 run vs_smpc_tick, which
     * completes the command (SF cleared, OREG31 = code, OREG10 = 0x37), and the
     * advance stops as waiting_for_interrupt only after that completion. */
    {
        uint8_t *image = calloc(1U, VS_RETAIL_BIOS_CAPACITY);
        vs_advance_result advance = {0};
        vs_cpu_state state = {0};
        const uint64_t due_tick = UINT64_C(1);
        int waiting_ok;

        if (image == NULL) {
            (void)fprintf(stderr, "virtuasaturn-probe: out of memory\n");
            passed = 0;
        } else {
            /* Reset vector: PC 0x00000100, SP 0x06002000 (big-endian). */
            image[2] = UINT8_C(0x01);
            image[4] = UINT8_C(0x06);
            image[6] = UINT8_C(0x20);
            /* 0x100: SLEEP (0x001B); 0x102: BRA -2 (0xAFFE) plus NOP delay. */
            image[0x100U] = UINT8_C(0x00);
            image[0x101U] = UINT8_C(0x1B);
            image[0x102U] = UINT8_C(0xAF);
            image[0x103U] = UINT8_C(0xFE);
            image[0x104U] = UINT8_C(0x00);
            image[0x105U] = UINT8_C(0x09);
            if (vs_retail_load_bios(instance, image, VS_RETAIL_BIOS_CAPACITY) != VS_OK ||
                vs_retail_reset(instance) != VS_OK) {
                (void)fprintf(stderr, "virtuasaturn-probe: could not load sleep image\n");
                passed = 0;
            } else {
                waiting_ok =
                    smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_COMREG,
                                    UINT8_C(0x06)) &&
                    smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_SF, &value) &&
                    value == UINT32_C(1) &&
                    vs_instance_advance(instance, UINT64_C(3), &advance) == VS_OK &&
                    advance.fault_kind == VS_GUEST_FAULT_NONE &&
                    advance.stop_reason == VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT &&
                    advance.total_ticks >= due_tick &&
                    advance.consumed_ticks >= UINT64_C(2) &&
                    vs_retail_cpu_state_get(instance, &state) == VS_OK &&
                    state.pc == UINT32_C(0x102) &&
                    smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_SF, &value) &&
                    value == UINT32_C(0) &&
                    smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_OREG31, &value) &&
                    value == UINT32_C(0x06) &&
                    smpc_read_byte(instance, VS_SMPC_REG_BASE + 0x35U, &value) &&
                    value == UINT32_C(0x37);
                if (waiting_ok)
                    checks[check_count++] = "smpc_waiting_cpu_completes";
                else
                    passed = 0;
            }
            free(image);
        }
    }

    (void)printf("{\"status\":\"%s\",\"cases\":[", passed ? "pass" : "fail");
    for (index = 0U; index < check_count; ++index) {
        if (index != 0U) (void)putchar(',');
        (void)printf("\"%s\"", checks[index]);
    }
    (void)printf("]}\n");

    (void)vs_instance_destroy(&instance);
    return passed && fflush(stdout) == 0 && ferror(stdout) == 0 ? 0 : 1;
}

/* ---- Deterministic record emission ---- */
static void probe_write_u32_be(uint8_t *bytes, uint32_t value)
{
    bytes[0] = (uint8_t)(value >> 24);
    bytes[1] = (uint8_t)(value >> 16);
    bytes[2] = (uint8_t)(value >> 8);
    bytes[3] = (uint8_t)value;
}

static void probe_write_u64_be(uint8_t *bytes, uint64_t value)
{
    probe_write_u32_be(bytes, (uint32_t)(value >> 32));
    probe_write_u32_be(bytes + 4, (uint32_t)value);
}

/* Reads the three guest-order regions into one contiguous buffer: WorkRAM low
 * (1 MiB), WorkRAM high (1 MiB), sound RAM (512 KiB). The buffer is exactly
 * PROBE_HASH_INPUT_BYTES minus the 20-byte hash prefix. */
static int read_guest_regions(const vs_instance *instance, uint8_t *regions)
{
    if (vs_retail_read_memory(instance, UINT32_C(0x00200000), regions,
                              VS_RETAIL_WORKRAM_CAPACITY) != VS_OK) return 0;
    if (vs_retail_read_memory(instance, UINT32_C(0x06000000),
                              regions + VS_RETAIL_WORKRAM_CAPACITY,
                              VS_RETAIL_WORKRAM_CAPACITY) != VS_OK) return 0;
    if (vs_retail_read_memory(instance, UINT32_C(0x05A00000),
                              regions + VS_RETAIL_WORKRAM_CAPACITY * 2U,
                              VS_RETAIL_SOUND_RAM_CAPACITY) != VS_OK) return 0;
    return 1;
}

static int hash_frame(const vs_instance *instance, uint64_t tick, uint8_t *input,
                      char out[65])
{
    vs_cpu_state state;

    if (vs_retail_cpu_state_get(instance, &state) != VS_OK) return 0;

    probe_write_u64_be(input, tick);
    probe_write_u32_be(input + 8U, state.pc);
    probe_write_u32_be(input + 12U, state.registers[15]);
    probe_write_u32_be(input + 16U, state.sr);
    if (!read_guest_regions(instance, input + PROBE_HASH_FIELDS_BYTES)) return 0;

    sha256_hex(input, PROBE_HASH_INPUT_BYTES, out);
    return 1;
}

/* Fills one discovery sample from the state at the current tick. `regions` is
 * the buffer hash_frame already read through vs_retail_read_memory, so the
 * three digests and the frame hash cover the same bytes. */
static int fill_frame_sample(const vs_instance *instance, uint64_t index,
                             uint64_t tick, const uint8_t *regions,
                             probe_frame_sample *sample)
{
    vs_cpu_state cpu;
    vs_retail_command_state command;

    if (vs_retail_cpu_state_get(instance, &cpu) != VS_OK) return 0;
    if (vs_retail_command_state_get(instance, &command) != VS_OK) return 0;

    sample->index = index;
    sample->tick = tick;
    sample->pc = cpu.pc;
    sample->sp = cpu.registers[15];
    sample->sr = cpu.sr;
    sha256_hex(regions, VS_RETAIL_WORKRAM_CAPACITY, sample->workram_low_sha256);
    sha256_hex(regions + VS_RETAIL_WORKRAM_CAPACITY, VS_RETAIL_WORKRAM_CAPACITY,
               sample->workram_high_sha256);
    sha256_hex(regions + VS_RETAIL_WORKRAM_CAPACITY * 2U,
               VS_RETAIL_SOUND_RAM_CAPACITY, sample->sound_ram_sha256);
    sample->smpc_last_command = command.smpc_last_command;
    sample->cd_last_command = command.cd_last_command;
    return 1;
}

static int append_text(char *buffer, size_t capacity, size_t *length, const char *text)
{
    const size_t text_length = strlen(text);

    if (text_length > capacity - *length) return 0;
    (void)memcpy(buffer + *length, text, text_length);
    *length += text_length;
    return 1;
}

static int append_format(char *buffer, size_t capacity, size_t *length,
                         const char *format, ...)
{
    va_list arguments;
    int written;

    va_start(arguments, format);
    written = vsnprintf(buffer + *length, capacity - *length, format, arguments);
    va_end(arguments);
    if (written < 0 || (size_t)written >= capacity - *length) return 0;
    *length += (size_t)written;
    return 1;
}

/* Emit one discovery array body (no brackets) in first-occurrence order. */
static int append_discovery_entries(char *buffer, size_t capacity, size_t *length,
                                    const vs_retail_discovery_entry *entries,
                                    size_t count)
{
    uint64_t index;

    for (index = 0U; index < count; ++index) {
        const vs_retail_discovery_entry *entry = &entries[index];
        if (index != 0U && !append_text(buffer, capacity, length, ",")) return 0;
        if (!append_format(buffer, capacity, length,
                           "{\"tick\":%" PRIu64 ",\"pc\":%" PRIu32
                           ",\"address\":%" PRIu32 ",\"width\":%u,\"write\":%s}",
                           entry->tick, entry->pc, entry->address,
                           (unsigned)entry->width,
                           entry->write != 0U ? "true" : "false"))
            return 0;
    }
    return 1;
}

/* Emit one command-log array body (no brackets) in first-occurrence order. The
 * command log has its own shape: {tick, pc, command, ireg:[7]}. */
static int append_smpc_command_entries(char *buffer, size_t capacity, size_t *length,
                                       const vs_retail_smpc_command_entry *entries,
                                       size_t count)
{
    uint64_t index;
    size_t byte_index;

    for (index = 0U; index < count; ++index) {
        const vs_retail_smpc_command_entry *entry = &entries[index];
        if (index != 0U && !append_text(buffer, capacity, length, ",")) return 0;
        if (!append_format(buffer, capacity, length,
                           "{\"tick\":%" PRIu64 ",\"pc\":%" PRIu32
                           ",\"command\":%u,\"ireg\":[",
                           entry->tick, entry->pc, (unsigned)entry->command))
            return 0;
        for (byte_index = 0U; byte_index < sizeof entry->ireg; ++byte_index) {
            if (byte_index != 0U && !append_text(buffer, capacity, length, ","))
                return 0;
            if (!append_format(buffer, capacity, length, "%u",
                               (unsigned)entry->ireg[byte_index]))
                return 0;
        }
        if (!append_text(buffer, capacity, length, "]}")) return 0;
    }
    return 1;
}

/* Emit one CD command-log array body (no brackets) in first-occurrence order.
 * The shape is {tick, pc, command, cr:[4], status, refusal}, where cr holds the
 * four CR1-CR4 values. */
static int append_cd_command_entries(char *buffer, size_t capacity, size_t *length,
                                     const vs_retail_cd_command_entry *entries,
                                     size_t count)
{
    uint64_t index;
    size_t cr_index;

    for (index = 0U; index < count; ++index) {
        const vs_retail_cd_command_entry *entry = &entries[index];
        if (index != 0U && !append_text(buffer, capacity, length, ",")) return 0;
        if (!append_format(buffer, capacity, length,
                           "{\"tick\":%" PRIu64 ",\"pc\":%" PRIu32
                           ",\"command\":%u,\"cr\":[",
                           entry->tick, entry->pc, (unsigned)entry->command))
            return 0;
        for (cr_index = 0U; cr_index < sizeof entry->cr / sizeof entry->cr[0];
             ++cr_index) {
            if (cr_index != 0U && !append_text(buffer, capacity, length, ","))
                return 0;
            if (!append_format(buffer, capacity, length, "%u",
                               (unsigned)entry->cr[cr_index]))
                return 0;
        }
        if (!append_format(buffer, capacity, length, "],\"status\":%u,\"refusal\":%u}",
                           (unsigned)entry->status, (unsigned)entry->refusal))
            return 0;
    }
    return 1;
}


/* Emit one discovery-only frames array body (no brackets) in index order. The
 * shape is {index, tick, pc, sp, sr, three digests, smpc/cd last commands}. */
static int append_frame_samples(char *buffer, size_t capacity, size_t *length,
                                const probe_frame_sample *samples, size_t count)
{
    size_t index;

    for (index = 0U; index < count; ++index) {
        const probe_frame_sample *sample = &samples[index];
        if (index != 0U && !append_text(buffer, capacity, length, ",")) return 0;
        if (!append_format(buffer, capacity, length,
                           "{\"index\":%" PRIu64 ",\"tick\":%" PRIu64
                           ",\"pc\":%" PRIu32 ",\"sp\":%" PRIu32
                           ",\"sr\":%" PRIu32 ",\"workram_low_sha256\":\"%s\""
                           ",\"workram_high_sha256\":\"%s\""
                           ",\"sound_ram_sha256\":\"%s\""
                           ",\"smpc_last_command\":%u,\"cd_last_command\":%u}",
                           sample->index, sample->tick, sample->pc, sample->sp,
                           sample->sr, sample->workram_low_sha256,
                           sample->workram_high_sha256, sample->sound_ram_sha256,
                           (unsigned)sample->smpc_last_command,
                           (unsigned)sample->cd_last_command))
            return 0;
    }
    return 1;
}


/* The cpus object carries only the two typed state names, never a numeric
 * code, so the discovery record stays self-describing. */
static const char *cpu_reset_state_name(vs_retail_cpu_reset_state state)
{
    return state == VS_RETAIL_CPU_RUNNING ? "running" : "held";
}

static int emit_record(const char *path, const probe_record *record)
{
    char *buffer = malloc(PROBE_RECORD_CAPACITY);
    size_t length = 0;
    uint64_t index;
    FILE *file;
    int ok;

    if (buffer == NULL) {
        (void)fprintf(stderr, "virtuasaturn-probe: out of memory\n");
        return 0;
    }

    ok = append_text(buffer, PROBE_RECORD_CAPACITY, &length, "{\"schema_version\":") &&
         append_format(buffer, PROBE_RECORD_CAPACITY, &length, "%d", PROBE_SCHEMA_VERSION) &&
         append_text(buffer, PROBE_RECORD_CAPACITY, &length, ",\"profile\":\"retail\",") &&
         append_text(buffer, PROBE_RECORD_CAPACITY, &length, "\"descriptor_sha256\":\"") &&
         append_text(buffer, PROBE_RECORD_CAPACITY, &length, record->descriptor_sha256) &&
         append_text(buffer, PROBE_RECORD_CAPACITY, &length, "\",") &&
         append_format(buffer, PROBE_RECORD_CAPACITY, &length, "\"reset_pc\":%" PRIu32 ",",
                       record->reset_pc) &&
         append_format(buffer, PROBE_RECORD_CAPACITY, &length, "\"reset_sp\":%" PRIu32 ",",
                       record->reset_sp);
    if (!ok) {
        free(buffer);
        return 0;
    }

    if (record->first_fault) {
        ok = append_text(buffer, PROBE_RECORD_CAPACITY, &length, "\"outcome\":\"first_fault\",") &&
             append_text(buffer, PROBE_RECORD_CAPACITY, &length, "\"first_fault\":{\"kind\":\"") &&
             append_text(buffer, PROBE_RECORD_CAPACITY, &length, fault_kind_name(record->kind)) &&
             append_text(buffer, PROBE_RECORD_CAPACITY, &length, "\",\"stage\":\"") &&
             append_text(buffer, PROBE_RECORD_CAPACITY, &length,
                         retail_stage_name(record->stage)) &&
             append_text(buffer, PROBE_RECORD_CAPACITY, &length, "\",\"pc\":");
        if (ok) {
            if (record->pc_valid != 0U)
                ok = append_format(buffer, PROBE_RECORD_CAPACITY, &length, "%" PRIu32,
                                   record->pc);
            else
                ok = append_text(buffer, PROBE_RECORD_CAPACITY, &length, "null");
        }
        if (ok) {
            ok = append_text(buffer, PROBE_RECORD_CAPACITY, &length, ",\"address\":");
        }
        if (ok) {
            if (record->address_valid != 0U)
                ok = append_format(buffer, PROBE_RECORD_CAPACITY, &length, "%" PRIu32,
                                   record->address);
            else
                ok = append_text(buffer, PROBE_RECORD_CAPACITY, &length, "null");
        }
        if (ok) {
            ok = append_format(buffer, PROBE_RECORD_CAPACITY, &length,
                               ",\"tick\":%" PRIu64 "},", record->tick);
        }
    } else {
        ok = append_text(buffer, PROBE_RECORD_CAPACITY, &length, "\"outcome\":\"stall\",") &&
             append_text(buffer, PROBE_RECORD_CAPACITY, &length, "\"first_fault\":null,");
    }
    if (!ok) {
        free(buffer);
        return 0;
    }

    if (record->has_stall) {
        ok = append_text(buffer, PROBE_RECORD_CAPACITY, &length, "\"stall\":{\"last_pc\":") &&
             append_format(buffer, PROBE_RECORD_CAPACITY, &length, "%" PRIu32 ",",
                           record->stall_last_pc) &&
             append_text(buffer, PROBE_RECORD_CAPACITY, &length, "\"pending_device\":\"") &&
             append_text(buffer, PROBE_RECORD_CAPACITY, &length,
                         record->stall_pending_device) &&
             append_format(buffer, PROBE_RECORD_CAPACITY, &length,
                           "\",\"tick\":%" PRIu64 "},", record->stall_tick);
    } else {
        ok = append_text(buffer, PROBE_RECORD_CAPACITY, &length, "\"stall\":null,");
    }
    if (!ok) {
        free(buffer);
        return 0;
    }

    ok = append_text(buffer, PROBE_RECORD_CAPACITY, &length, "\"frame_sha256\":[");
    for (index = 0U; ok && index < record->frame_count; ++index) {
        if (index != 0U)
            ok = append_text(buffer, PROBE_RECORD_CAPACITY, &length, ",");
        if (ok) {
            ok = append_format(buffer, PROBE_RECORD_CAPACITY, &length,
                               "{\"frame\":%" PRIu64 ",\"sha256\":\"", index + 1U) &&
                 append_text(buffer, PROBE_RECORD_CAPACITY, &length,
                             record->frame_sha256[index]) &&
                 append_text(buffer, PROBE_RECORD_CAPACITY, &length, "\"}");
        }
    }
    if (ok) {
        ok = append_text(buffer, PROBE_RECORD_CAPACITY, &length, "],") &&
             append_format(buffer, PROBE_RECORD_CAPACITY, &length,
                           "\"frames_observed\":%" PRIu64 ",", record->frames_observed) &&
             append_format(buffer, PROBE_RECORD_CAPACITY, &length,
                           "\"ticks_per_frame\":%" PRIu64 ",", record->ticks_per_frame) &&
             append_format(buffer, PROBE_RECORD_CAPACITY, &length,
                           "\"ticks\":%" PRIu64 ",", record->ticks) &&
             append_format(buffer, PROBE_RECORD_CAPACITY, &length,
                           "\"instructions\":%" PRIu64, record->instructions);
    }
    /* Discovery is opt-in and append-only: the normal record keeps its exact 13
     * keys, and only --trace-on-chip adds the marked section. */
    if (ok && record->discovery) {
        ok = append_text(buffer, PROBE_RECORD_CAPACITY, &length,
                         ",\"discovery\":true,\"on_chip\":[") &&
             append_discovery_entries(buffer, PROBE_RECORD_CAPACITY, &length,
                                      record->discovery_entries,
                                      record->discovery_count) &&
             append_text(buffer, PROBE_RECORD_CAPACITY, &length, "],\"scu\":[") &&
             append_discovery_entries(buffer, PROBE_RECORD_CAPACITY, &length,
                                      record->scu_entries, record->scu_count) &&
             append_text(buffer, PROBE_RECORD_CAPACITY, &length, "],\"vdp2\":[") &&
             append_discovery_entries(buffer, PROBE_RECORD_CAPACITY, &length,
                                      record->vdp2_entries, record->vdp2_count) &&
             append_text(buffer, PROBE_RECORD_CAPACITY, &length, "],\"smpc\":[") &&
             append_discovery_entries(buffer, PROBE_RECORD_CAPACITY, &length,
                                      record->smpc_entries, record->smpc_count) &&
             append_text(buffer, PROBE_RECORD_CAPACITY, &length,
                         "],\"smpc_commands\":[") &&
             append_smpc_command_entries(buffer, PROBE_RECORD_CAPACITY, &length,
                                         record->smpc_command_entries,
                                         record->smpc_command_count) &&
             append_text(buffer, PROBE_RECORD_CAPACITY, &length, "],\"cd\":[") &&
             append_discovery_entries(buffer, PROBE_RECORD_CAPACITY, &length,
                                      record->cd_entries, record->cd_count) &&
             append_text(buffer, PROBE_RECORD_CAPACITY, &length,
                         "],\"cd_commands\":[") &&
             append_cd_command_entries(buffer, PROBE_RECORD_CAPACITY, &length,
                                       record->cd_command_entries,
                                       record->cd_command_count) &&
             append_format(buffer, PROBE_RECORD_CAPACITY, &length,
                           "],\"cd_boot\":{\"fad\":%" PRIu32 ",\"valid\":%s,"
                           "\"load_pc\":%" PRIu32 ",\"entry_pc\":%" PRIu32 ",",
                           record->cd_boot_fad,
                           record->cd_boot_valid != 0 ? "true" : "false",
                           record->cd_boot_load_pc, record->cd_boot_entry_pc) &&
             (record->cd_boot_has_command
                  ? append_format(buffer, PROBE_RECORD_CAPACITY, &length,
                                  "\"first_command\":%" PRIu8 ","
                                  "\"first_command_tick\":%" PRIu64 "}",
                                  record->cd_boot_first_command,
                                  record->cd_boot_first_command_tick)
                  : append_text(buffer, PROBE_RECORD_CAPACITY, &length,
                                "\"first_command\":null,"
                                "\"first_command_tick\":null}")) &&
             append_format(buffer, PROBE_RECORD_CAPACITY, &length,
                           ",\"cpus\":{\"master\":\"%s\",\"slave\":\"%s\",\"m68k\":\"%s\"}",
                           cpu_reset_state_name(record->cpu_states.master),
                           cpu_reset_state_name(record->cpu_states.slave),
                           cpu_reset_state_name(record->cpu_states.m68k)) &&
             append_text(buffer, PROBE_RECORD_CAPACITY, &length, ",\"frames\":[") &&
             append_frame_samples(buffer, PROBE_RECORD_CAPACITY, &length,
                                  record->frame_samples,
                                  record->frame_sample_count) &&
             append_text(buffer, PROBE_RECORD_CAPACITY, &length, "]") &&
             (record->first_game_owned_frame_valid
                  ? append_format(buffer, PROBE_RECORD_CAPACITY, &length,
                                  ",\"first_game_owned_frame\":%" PRIu64,
                                  record->first_game_owned_frame)
                  : append_text(buffer, PROBE_RECORD_CAPACITY, &length,
                                ",\"first_game_owned_frame\":null"));
    }
    if (ok) ok = append_text(buffer, PROBE_RECORD_CAPACITY, &length, "}\n");
    if (!ok) {
        free(buffer);
        (void)fprintf(stderr, "virtuasaturn-probe: refused: record_capacity\n");
        return 0;
    }

    file = fopen(path, "wb");
    if (file == NULL) {
        (void)fprintf(stderr, "virtuasaturn-probe: could not open record output\n");
        free(buffer);
        return 0;
    }
    ok = fwrite(buffer, 1, length, file) == length;
    if (fclose(file) != 0) ok = 0;
    if (ok == 0) {
        (void)fprintf(stderr, "virtuasaturn-probe: failed while writing record output\n");
        (void)remove(path);
    }
    free(buffer);
    return ok;
}

/* Measures the boot-sector outcome in discovery mode without carrying a byte:
 * FAD 150 is fixed, `valid` is true only when the 16 bytes at WorkRAM-high
 * 0x06002000 are the "SEGA SEGASATURN " magic, and the load/entry PCs name the
 * first program when valid or the stop PC otherwise. IP offset 0xF0 is the
 * 32-bit big-endian first-read address (0xF4 is its size, ignored for CD), so
 * the entry PC is the full longword, never a truncated high half. The record
 * holds only these guest numbers/booleans; the three progress observations are
 * derived from the already-populated CD command log and frame samples. */
static void measure_cd_boot(vs_instance *instance, uint32_t stop_pc,
                            probe_record *record)
{
    static const uint8_t magic[16] = {
        UINT8_C(0x53), UINT8_C(0x45), UINT8_C(0x47), UINT8_C(0x41),
        UINT8_C(0x20), UINT8_C(0x53), UINT8_C(0x45), UINT8_C(0x47),
        UINT8_C(0x41), UINT8_C(0x53), UINT8_C(0x41), UINT8_C(0x54),
        UINT8_C(0x55), UINT8_C(0x52), UINT8_C(0x4e), UINT8_C(0x20)
    };
    uint8_t header[16];
    uint8_t entry[4];

    record->cd_boot_fad = UINT32_C(150);
    record->cd_boot_valid = 0;
    record->cd_boot_load_pc = UINT32_C(0);
    record->cd_boot_entry_pc = stop_pc;
    record->cd_boot_has_command = 0;
    record->cd_boot_first_command = UINT8_C(0);
    record->cd_boot_first_command_tick = UINT64_C(0);
    record->first_game_owned_frame_valid = 0;
    record->first_game_owned_frame = UINT64_C(0);

    /* The first CD command is observed from the command log the discovery copy
     * already filled; it stays null until a command is logged. */
    if (record->cd_command_count > 0U) {
        record->cd_boot_has_command = 1;
        record->cd_boot_first_command = record->cd_command_entries[0].command;
        record->cd_boot_first_command_tick = record->cd_command_entries[0].tick;
    }

    if (vs_retail_read_memory(instance, UINT32_C(0x06002000), header,
                              sizeof header) != VS_OK)
        return;
    if (memcmp(header, magic, sizeof magic) != 0) return;
    if (vs_retail_read_memory(instance, UINT32_C(0x060020f0), entry,
                              sizeof entry) != VS_OK)
        return;

    record->cd_boot_valid = 1;
    record->cd_boot_load_pc = UINT32_C(0x06002000);
    record->cd_boot_entry_pc = ((uint32_t)entry[0] << 24U) |
                               ((uint32_t)entry[1] << 16U) |
                               ((uint32_t)entry[2] << 8U) |
                               (uint32_t)entry[3];

    /* A frame is game-owned only after the boot sector validates, and only when
     * its alias-masked master PC is in WorkRAM high. The mask and range mirror
     * scripts/reference.py:66-68 (PC_ALIAS_MASK, WORKRAM_HIGH_BASE/END); the
     * Saturn mirrors the first 512 MiB every 0x20000000, so 0x2600073A and
     * 0x0600073A are the same address. The value is the first matching frame
     * index, never a PC. */
    if (record->cd_boot_valid != 0) {
        size_t sample;

        for (sample = 0U; sample < record->frame_sample_count; ++sample) {
            const uint32_t masked =
                record->frame_samples[sample].pc & UINT32_C(0x1FFFFFFF);

            if (masked >= UINT32_C(0x06000000) &&
                masked <= UINT32_C(0x060FFFFF)) {
                record->first_game_owned_frame_valid = 1;
                record->first_game_owned_frame =
                    record->frame_samples[sample].index;
                break;
            }
        }
    }
}

static int run_probe(const char *bios_path, const char *digest, uint64_t max_frames,
                     int discovery, const char *disc_path,
                     const probe_track *tracks, size_t track_count,
                     probe_record *record)
{
    uint8_t *bios = NULL;
    uint8_t *hash_input = NULL;
    char (*frame_hashes)[65] = NULL;
    probe_frame_sample *frame_samples = NULL;
    size_t frame_sample_count = 0U;
    uint8_t toc[VS_CD_TOC_BYTES];
    probe_disc_reader disc = {0};
    size_t bios_size = 0;
    vs_instance *instance = NULL;
    vs_cpu_state state;
    vs_fault_history history;
    vs_advance_result last = {0};
    uint64_t budget;
    uint64_t next_boundary;
    uint64_t frame_count = 0U;
    size_t index;
    int disc_open = 0;
    int result = 0;

    disc.descriptor = -1;

    /* A discovery record adds a frame sample and a hash entry per frame. When
     * those two arrays alone cannot fit the shared 1 MiB cap, refuse before
     * running instead of collecting and failing at emit time. The driver maps
     * the stable record_capacity token to its typed record_limit refusal. */
    if (discovery &&
        (size_t)max_frames *
                (PROBE_FRAME_HASH_ENTRY_MAX_BYTES +
                 PROBE_FRAME_SAMPLE_MAX_BYTES) >
            PROBE_RECORD_CAPACITY) {
        (void)fprintf(stderr, "virtuasaturn-probe: refused: record_capacity\n");
        goto done;
    }

    bios = malloc(VS_RETAIL_BIOS_CAPACITY);
    if (bios == NULL) {
        (void)fprintf(stderr, "virtuasaturn-probe: out of memory\n");
        goto done;
    }
    if (!read_bounded_regular_image(bios_path, bios, VS_RETAIL_BIOS_CAPACITY, &bios_size))
        goto done;
    if (bios_size != VS_RETAIL_BIOS_CAPACITY) {
        (void)fprintf(stderr,
                      "virtuasaturn-probe: BIOS image must be exactly 524288 bytes\n");
        goto done;
    }

    if (vs_retail_create(&instance) != VS_OK) {
        (void)fprintf(stderr, "virtuasaturn-probe: could not create retail instance\n");
        goto done;
    }
    if (vs_retail_load_bios(instance, bios, bios_size) != VS_OK) {
        (void)fprintf(stderr, "virtuasaturn-probe: could not load BIOS image\n");
        goto done;
    }
    if (vs_retail_reset(instance) != VS_OK) {
        (void)fprintf(stderr, "virtuasaturn-probe: could not reset retail instance\n");
        goto done;
    }
    /* The probe owns the verified bin and supplies sectors and the cue-derived
     * TOC through the internal seam; the core never opens a file. */
    if (disc_path != NULL) {
        if (!open_disc_reader(disc_path, &disc, tracks, track_count)) goto done;
        disc_open = 1;
        if (vs_retail_set_sector_source(instance, probe_disc_read, &disc) != VS_OK) {
            (void)fprintf(stderr,
                          "virtuasaturn-probe: could not install the sector source\n");
            goto done;
        }
        build_disc_toc(&disc, toc);
        if (vs_retail_set_toc(instance, toc, VS_CD_TOC_BYTES) != VS_OK) {
            (void)fprintf(stderr, "virtuasaturn-probe: could not install the TOC\n");
            goto done;
        }
    }
    if (discovery) vs_retail_discovery_enable(instance);
    if (vs_retail_cpu_state_get(instance, &state) != VS_OK) {
        (void)fprintf(stderr, "virtuasaturn-probe: could not read CPU state\n");
        goto done;
    }

    record->reset_pc = state.pc;
    record->reset_sp = state.registers[15];
    record->ticks_per_frame = VS_RETAIL_TICKS_PER_FRAME;

    /* probe_main caps max_frames at VS_RETAIL_MAX_FRAMES (4096), so this
     * product cannot overflow uint64_t; no runtime guard is needed. */
    budget = max_frames * VS_RETAIL_TICKS_PER_FRAME;
    frame_hashes = calloc((size_t)max_frames, sizeof *frame_hashes);
    frame_samples = calloc((size_t)max_frames + 1U, sizeof *frame_samples);
    hash_input = malloc(PROBE_HASH_INPUT_BYTES);
    if (frame_hashes == NULL || frame_samples == NULL || hash_input == NULL) {
        (void)fprintf(stderr, "virtuasaturn-probe: out of memory\n");
        goto done;
    }

    /* Advance in chunks no larger than one call budget and no larger than the
     * ticks left before the next frame boundary, so every boundary is observed
     * exactly. A per-chunk BUDGET_EXHAUSTED is normal completion, not a stop. */
    next_boundary = VS_RETAIL_TICKS_PER_FRAME;
    while (last.total_ticks < budget) {
        const uint64_t remaining = budget - last.total_ticks;
        const uint64_t to_boundary = next_boundary - last.total_ticks;
        uint64_t chunk = VS_DIRECT_LOAD_TICKS_PER_CALL;
        vs_status status;

        if (remaining < chunk) chunk = remaining;
        if (to_boundary < chunk) chunk = to_boundary;

        status = vs_instance_advance(instance, chunk, &last);
        if (status != VS_OK) {
            (void)fprintf(stderr, "virtuasaturn-probe: advance failed\n");
            goto done;
        }
        if (last.requested_ticks != chunk || last.consumed_ticks == 0U ||
            last.consumed_ticks > chunk ||
            last.stop_reason < VS_ADVANCE_STOP_BUDGET_EXHAUSTED ||
            last.stop_reason > VS_ADVANCE_STOP_GUEST_FAULT) {
            (void)fprintf(stderr, "virtuasaturn-probe: inconsistent advance result\n");
            goto done;
        }

        if (last.total_ticks == next_boundary) {
            if (frame_count >= max_frames) {
                (void)fprintf(stderr, "virtuasaturn-probe: frame count overflow\n");
                goto done;
            }
            if (!hash_frame(instance, last.total_ticks, hash_input,
                            frame_hashes[frame_count])) {
                (void)fprintf(stderr, "virtuasaturn-probe: could not hash frame\n");
                goto done;
            }
            if (discovery) {
                /* The regions hash_frame just read are the same bytes the
                 * three digests cover; the sample index matches the
                 * frame_sha256 numbering and the reference sample grid. */
                if (!fill_frame_sample(instance, frame_count + 1U,
                                       last.total_ticks,
                                       hash_input + PROBE_HASH_FIELDS_BYTES,
                                       &frame_samples[frame_sample_count])) {
                    (void)fprintf(stderr,
                                  "virtuasaturn-probe: could not sample frame\n");
                    goto done;
                }
                ++frame_sample_count;
            }
            ++frame_count;
            next_boundary += VS_RETAIL_TICKS_PER_FRAME;
        }

        if (last.stop_reason != VS_ADVANCE_STOP_BUDGET_EXHAUSTED ||
            last.consumed_ticks == 0U) {
            break;
        }
    }

    /* A stop inside a frame adds the frame containing the stop tick; a stop
     * exactly on the last observed boundary is already sampled, so it is not
     * duplicated. The stop frame is the project side of the comparison, so it
     * carries the stop-time registers and digests but not a frame hash. */
    if (discovery) {
        const uint64_t last_boundary = frame_count * VS_RETAIL_TICKS_PER_FRAME;

        if (last.total_ticks != last_boundary) {
            const uint64_t stop_index =
                (last.total_ticks + VS_RETAIL_TICKS_PER_FRAME - 1U) /
                VS_RETAIL_TICKS_PER_FRAME;

            if (frame_sample_count >= (size_t)max_frames + 1U) {
                (void)fprintf(stderr, "virtuasaturn-probe: frame sample overflow\n");
                goto done;
            }
            if (!read_guest_regions(instance,
                                    hash_input + PROBE_HASH_FIELDS_BYTES) ||
                !fill_frame_sample(instance, stop_index, last.total_ticks,
                                   hash_input + PROBE_HASH_FIELDS_BYTES,
                                   &frame_samples[frame_sample_count])) {
                (void)fprintf(stderr,
                              "virtuasaturn-probe: could not sample stop frame\n");
                goto done;
            }
            ++frame_sample_count;
        }
    }

    record->ticks = last.total_ticks;
    record->instructions = last.total_instructions;
    record->frames_observed = frame_count;
    record->frame_sha256 = frame_hashes;
    record->frame_count = frame_count;
    frame_hashes = NULL;
    record->frame_samples = frame_samples;
    record->frame_sample_count = frame_sample_count;
    frame_samples = NULL;

    if (discovery) {
        record->discovery = 1;
        if (!vs_retail_discovery_get(instance, record->discovery_entries,
                                     VS_RETAIL_DISCOVERY_MAX,
                                     &record->discovery_count) ||
            !vs_retail_discovery_get_scu(instance, record->scu_entries,
                                         VS_RETAIL_DISCOVERY_MAX,
                                         &record->scu_count) ||
            !vs_retail_discovery_get_vdp2(instance, record->vdp2_entries,
                                          VS_RETAIL_DISCOVERY_MAX,
                                          &record->vdp2_count) ||
            !vs_retail_discovery_get_smpc(instance, record->smpc_entries,
                                          VS_RETAIL_DISCOVERY_MAX,
                                          &record->smpc_count) ||
            !vs_retail_discovery_get_smpc_commands(
                instance, record->smpc_command_entries,
                VS_RETAIL_DISCOVERY_MAX, &record->smpc_command_count) ||
            !vs_retail_discovery_get_cd(instance, record->cd_entries,
                                        VS_RETAIL_DISCOVERY_MAX,
                                        &record->cd_count) ||
            !vs_retail_discovery_get_cd_commands(
                instance, record->cd_command_entries,
                VS_RETAIL_DISCOVERY_MAX, &record->cd_command_count)) {
            (void)fprintf(stderr, "virtuasaturn-probe: could not read discovery log\n");
            goto done;
        }
        if (vs_retail_cpu_state_get(instance, &state) != VS_OK) {
            (void)fprintf(stderr, "virtuasaturn-probe: could not read CPU state\n");
            goto done;
        }
        measure_cd_boot(instance, state.pc, record);
        if (vs_retail_cpu_reset_states_get(instance, &record->cpu_states) != VS_OK) {
            (void)fprintf(stderr,
                          "virtuasaturn-probe: could not read CPU reset states\n");
            goto done;
        }
    }

    if (vs_instance_fault_history_get(instance, &history) != VS_OK) {
        (void)fprintf(stderr, "virtuasaturn-probe: could not read fault history\n");
        goto done;
    }
    if (history.count != 0U) {
        const vs_fault_event *event = &history.events[0];

        record->first_fault = 1;
        record->kind = event->kind;
        record->stage = vs_retail_stage_for_fault(
            event->address, event->address_valid, event->kind, event->tick, 1);
        record->pc = event->pc;
        record->pc_valid = event->pc_valid;
        record->address = event->address;
        record->address_valid = event->address_valid;
        record->tick = event->tick;
    } else {
        if (vs_retail_cpu_state_get(instance, &state) != VS_OK) {
            (void)fprintf(stderr, "virtuasaturn-probe: could not read CPU state\n");
            goto done;
        }
        record->has_stall = 1;
        record->stall_last_pc = state.pc;
        record->stall_tick = last.total_ticks;
        record->stall_pending_device =
            last.stop_reason == VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT ?
                "interrupt" : "frame_budget";
    }

    for (index = 0U; index < PROBE_DIGEST_CHARS; ++index) {
        char character = digest[index];
        if (character >= 'A' && character <= 'F')
            character = (char)(character - 'A' + 'a');
        record->descriptor_sha256[index] = character;
    }
    record->descriptor_sha256[PROBE_DIGEST_CHARS] = '\0';
    result = 1;

done:
    if (disc_open) (void)VS_INPUT_CLOSE(disc.descriptor);
    free(frame_hashes);
    free(frame_samples);
    free(hash_input);
    if (instance != NULL) {
        (void)vs_instance_destroy(&instance);
    }
    free(bios);
    return result;
}

static int parse_u64(const char *text, uint64_t *out_value)
{
    uint64_t value = 0;
    size_t index;

    if (text == NULL || text[0] == '\0') return 0;
    for (index = 0U; text[index] != '\0'; ++index) {
        uint64_t digit;
        if (text[index] < '0' || text[index] > '9') return 0;
        digit = (uint64_t)(text[index] - '0');
        if (value > (UINT64_MAX - digit) / 10U) return 0;
        value = value * 10U + digit;
    }
    *out_value = value;
    return 1;
}

static int valid_digest(const char *digest)
{
    size_t index;

    if (digest == NULL || strlen(digest) != PROBE_DIGEST_CHARS) return 0;
    for (index = 0U; index < PROBE_DIGEST_CHARS; ++index) {
        const char character = digest[index];
        if (!((character >= '0' && character <= '9') ||
              (character >= 'a' && character <= 'f') ||
              (character >= 'A' && character <= 'F'))) {
            return 0;
        }
    }
    return 1;
}

static int usage_error(void)
{
    (void)fprintf(stderr,
                  "usage: virtuasaturn-probe (--bios PATH --descriptor-digest HEX64 "
                  "--max-frames 1..%" PRIu64 " [--trace-on-chip] "
                  "[--disc PATH [--track MODE1|AUDIO:LBA]...] --record PATH | "
                  "--map-self-test | --stage-self-test | --on-chip-self-test | "
                  "--scu-self-test | --vdp2-self-test | --smpc-self-test | "
                  "--cd-self-test)\n",
                  VS_RETAIL_MAX_FRAMES);
    return 2;
}

/* Parses TYPE:START_LBA for --track. TYPE is MODE1 or AUDIO; the LBA is a
 * decimal 0..UINT32_MAX. */
static int parse_track_argument(const char *text, probe_track *out)
{
    const char *colon;
    uint64_t lba;
    size_t name_length;

    if (text == NULL || out == NULL) return 0;
    colon = strchr(text, ':');
    if (colon == NULL) return 0;
    name_length = (size_t)(colon - text);
    if (name_length == 5U && strncmp(text, "MODE1", 5U) == 0)
        out->type = PROBE_TRACK_DATA;
    else if (name_length == 5U && strncmp(text, "AUDIO", 5U) == 0)
        out->type = PROBE_TRACK_AUDIO;
    else
        return 0;
    if (!parse_u64(colon + 1, &lba) || lba > UINT64_C(0xffffffff)) return 0;
    out->start_lba = (uint32_t)lba;
    return 1;
}

static int probe_main(int argc, char **argv)
{
    const char *bios_path = NULL;
    const char *digest = NULL;
    const char *disc_path = NULL;
    const char *record_path = NULL;
    probe_track tracks[VS_CD_MAX_TRACKS];
    size_t track_count = 0U;
    probe_record record = {0};
    uint64_t max_frames = 0;
    int have_max_frames = 0;
    int discovery = 0;
    int index;

    for (index = 0; index < argc; ++index) {
        if (strcmp(argv[index], "--bios") == 0) {
            if (++index >= argc) return usage_error();
            bios_path = argv[index];
        } else if (strcmp(argv[index], "--descriptor-digest") == 0) {
            if (++index >= argc) return usage_error();
            digest = argv[index];
        } else if (strcmp(argv[index], "--max-frames") == 0) {
            if (++index >= argc) return usage_error();
            if (!parse_u64(argv[index], &max_frames) ||
                max_frames == 0U || max_frames > VS_RETAIL_MAX_FRAMES)
                return usage_error();
            have_max_frames = 1;
        } else if (strcmp(argv[index], "--trace-on-chip") == 0) {
            discovery = 1;
        } else if (strcmp(argv[index], "--disc") == 0) {
            if (++index >= argc) return usage_error();
            disc_path = argv[index];
        } else if (strcmp(argv[index], "--track") == 0) {
            if (++index >= argc || track_count >= (size_t)VS_CD_MAX_TRACKS)
                return usage_error();
            if (!parse_track_argument(argv[index], &tracks[track_count]))
                return usage_error();
            ++track_count;
        } else if (strcmp(argv[index], "--record") == 0) {
            if (++index >= argc) return usage_error();
            record_path = argv[index];
        } else {
            return usage_error();
        }
    }

    if (bios_path == NULL || digest == NULL || record_path == NULL || !have_max_frames)
        return usage_error();
    if (!valid_digest(digest)) {
        (void)fprintf(stderr,
                      "virtuasaturn-probe: --descriptor-digest must be 64 hexadecimal characters\n");
        return usage_error();
    }
    if (disc_path == NULL && track_count != 0U) return usage_error();
    if (disc_path != NULL && track_count == 0U) {
        /* The authored fixture is a one-track MODE1 disc at LBA 0. */
        tracks[0].type = PROBE_TRACK_DATA;
        tracks[0].start_lba = 0U;
        track_count = 1U;
    }

    if (!run_probe(bios_path, digest, max_frames, discovery, disc_path,
                   tracks, track_count, &record)) {
        free(record.frame_sha256);
        free(record.frame_samples);
        return 1;
    }
    if (!emit_record(record_path, &record)) {
        free(record.frame_sha256);
        free(record.frame_samples);
        return 1;
    }
    free(record.frame_sha256);
    free(record.frame_samples);

    if (record.first_fault) {
        (void)printf("virtuasaturn-probe: outcome=first_fault kind=%s stage=%s tick=%" PRIu64 "\n",
                     fault_kind_name(record.kind), retail_stage_name(record.stage), record.tick);
    } else {
        (void)printf("virtuasaturn-probe: outcome=stall pending_device=%s ticks=%" PRIu64 "\n",
                     record.stall_pending_device, record.ticks);
    }
    return fflush(stdout) == 0 && ferror(stdout) == 0 ? 0 : 1;
}

#define PROBE_MAP_CHECKS 10U

/* Writes a distinct byte, word and long at one physical region, reads each back
 * through its cache-through alias, then writes through the alias and reads the
 * physical address. Equality proves the pair resolves to one backing buffer. */
static int check_region(vs_instance *instance, uint32_t physical, uint32_t alias)
{
    uint32_t value = 0;

    if (!vs_core_write(instance, physical + UINT32_C(0x10), 1U, UINT32_C(0x11))) return 0;
    if (!vs_core_read(instance, alias + UINT32_C(0x10), 1U, &value) || value != UINT32_C(0x11))
        return 0;
    if (!vs_core_write(instance, physical + UINT32_C(0x20), 2U, UINT32_C(0x2233))) return 0;
    if (!vs_core_read(instance, alias + UINT32_C(0x20), 2U, &value) ||
        value != UINT32_C(0x2233)) return 0;
    if (!vs_core_write(instance, physical + UINT32_C(0x30), 4U, UINT32_C(0x44556677))) return 0;
    if (!vs_core_read(instance, alias + UINT32_C(0x30), 4U, &value) ||
        value != UINT32_C(0x44556677)) return 0;
    if (!vs_core_write(instance, alias + UINT32_C(0x40), 4U, UINT32_C(0xAABBCCDD))) return 0;
    if (!vs_core_read(instance, physical + UINT32_C(0x40), 4U, &value) ||
        value != UINT32_C(0xAABBCCDD)) return 0;
    return 1;
}

/* Proves the four regions and their four aliases through the pointer seam
 * without a guest program. It does not claim to record a fault: the typed
 * VS_GUEST_FAULT_DATA_RANGE is recorded only by the guest SH-2 range_fault
 * path, which the tracer's 0xFFFFFFE0 access asserts. */
static int map_self_test(void)
{
    vs_instance *instance = NULL;
    const char *checks[PROBE_MAP_CHECKS];
    size_t check_count = 0U;
    uint32_t before = 0;
    uint32_t after = 0;
    uint32_t alias_before = 0;
    uint32_t value = 0;
    int bios_write_refused = 0;
    int passed = 1;
    size_t index;

    if (vs_retail_create(&instance) != VS_OK) {
        (void)fprintf(stderr, "virtuasaturn-probe: could not create retail instance\n");
        return 1;
    }

    if (vs_core_read(instance, UINT32_C(0x00000000), 4U, &before))
        checks[check_count++] = "bios_read";
    else
        passed = 0;

    if (!vs_core_write(instance, UINT32_C(0x00000000), 2U, UINT32_C(0x1234))) {
        bios_write_refused = 1;
        checks[check_count++] = "bios_write_refused";
    } else {
        passed = 0;
    }

    if (vs_core_read(instance, UINT32_C(0x00000000), 4U, &after) && after == before)
        checks[check_count++] = "bios_write_unchanged";
    else
        passed = 0;

    /* The BIOS cache-through alias is read-only too: reading it must resolve to
     * the same backing bytes, and a write through it must be refused without
     * changing the physical window. */
    if (vs_core_read(instance, UINT32_C(0x20000000), 4U, &alias_before) &&
        alias_before == before)
        checks[check_count++] = "bios_alias_read";
    else
        passed = 0;
    if (!vs_core_write(instance, UINT32_C(0x20000000), 2U, UINT32_C(0x5678)) &&
        vs_core_read(instance, UINT32_C(0x00000000), 4U, &after) && after == before)
        checks[check_count++] = "bios_alias_write_refused";
    else
        passed = 0;

    if (check_region(instance, UINT32_C(0x00200000), UINT32_C(0x20200000)))
        checks[check_count++] = "workram_low_alias";
    else
        passed = 0;
    if (check_region(instance, UINT32_C(0x06000000), UINT32_C(0x26000000)))
        checks[check_count++] = "workram_high_alias";
    else
        passed = 0;
    if (check_region(instance, UINT32_C(0x05A00000), UINT32_C(0x25A00000)))
        checks[check_count++] = "sound_ram_alias";
    else
        passed = 0;

    if (!vs_core_read(instance, UINT32_C(0xDEADBEE0), 4U, &value))
        checks[check_count++] = "out_of_map_read_refused";
    else
        passed = 0;
    if (!vs_core_write(instance, UINT32_C(0xDEADBEE0), 4U, UINT32_C(0x11223344)))
        checks[check_count++] = "out_of_map_write_refused";
    else
        passed = 0;

    (void)printf("{\"status\":\"%s\",\"regions\":4,\"aliases\":4,"
                 "\"bios_write_refused\":%s,\"checks\":[",
                 passed ? "pass" : "fail", bios_write_refused ? "true" : "false");
    for (index = 0U; index < check_count; ++index) {
        if (index != 0U) (void)putchar(',');
        (void)printf("\"%s\"", checks[index]);
    }
    (void)printf("]}\n");

    (void)vs_instance_destroy(&instance);
    return passed && fflush(stdout) == 0 && ferror(stdout) == 0 ? 0 : 1;
}

#define PROBE_ONCHIP_CHECKS 128U
#define PROBE_ONCHIP_SENTINEL UINT32_C(0xDEADBEEF)

/* BSC register case (Table 7.2): the 32-bit read and the +2 word read return
 * the reset value, a 16-bit write and a longword write without the 0xA55A top
 * word are refused with the value unchanged, and an unlocked write stores the
 * masked low half. */
static int onchip_bsc_case(vs_instance *instance, uint32_t base, uint32_t reset,
                           uint32_t mask, uint32_t probe)
{
    uint32_t value = 0;

    if (!vs_core_read(instance, base, 4U, &value) || value != reset) return 0;
    if (!vs_core_read(instance, base + 2U, 2U, &value) || value != reset) return 0;
    if (vs_core_write(instance, base, 2U, UINT32_C(0x0000))) return 0;
    if (!vs_core_read(instance, base, 4U, &value) || value != reset) return 0;
    if (vs_core_write(instance, base, 4U, UINT32_C(0x12340000) | probe)) return 0;
    if (!vs_core_read(instance, base, 4U, &value) || value != reset) return 0;
    if (!vs_core_write(instance, base, 4U, UINT32_C(0xA55A0000) | probe)) return 0;
    if (!vs_core_read(instance, base, 4U, &value) || value != (probe & mask)) return 0;
    return 1;
}

/* Byte/word/longword reset-then-round-trip cases. The reset read comes first,
 * so each register is used once per self-test. */
static int onchip_byte_case(vs_instance *instance, uint32_t address, uint32_t reset,
                            uint32_t written, uint32_t expected)
{
    uint32_t value = 0;

    if (!vs_core_read(instance, address, 1U, &value) || value != reset) return 0;
    if (!vs_core_write(instance, address, 1U, written)) return 0;
    if (!vs_core_read(instance, address, 1U, &value) || value != expected) return 0;
    return 1;
}

static int onchip_word_case(vs_instance *instance, uint32_t address, uint32_t reset,
                            uint32_t written, uint32_t expected)
{
    uint32_t value = 0;

    if (!vs_core_read(instance, address, 2U, &value) || value != reset) return 0;
    if (!vs_core_write(instance, address, 2U, written)) return 0;
    if (!vs_core_read(instance, address, 2U, &value) || value != expected) return 0;
    return 1;
}

static int onchip_long_case(vs_instance *instance, uint32_t address, uint32_t reset,
                            uint32_t written, uint32_t expected)
{
    uint32_t value = 0;

    if (!vs_core_read(instance, address, 4U, &value) || value != reset) return 0;
    if (!vs_core_write(instance, address, 4U, written)) return 0;
    if (!vs_core_read(instance, address, 4U, &value) || value != expected) return 0;
    return 1;
}

/* Proves the on-chip seam through the guest read/write path: CCR width and the
 * CP read-back rule, BCR1 reset values and the 0xA55A unlock gate, the full
 * BSC/SBYCR/FRT/INTC/DMAC reset values and width rules, and typed refusals for
 * a wrong width or an unmodelled offset. Every refusal must leave the caller's
 * destination sentinel unchanged and, for a write, leave the device value equal
 * to its pre-call value. No guest program runs. */
static int onchip_self_test(void)
{
    vs_instance *instance = NULL;
    const char *checks[PROBE_ONCHIP_CHECKS];
    size_t check_count = 0U;
    uint32_t value = 0;
    int passed = 1;
    size_t index;

    if (vs_retail_create(&instance) != VS_OK) {
        (void)fprintf(stderr, "virtuasaturn-probe: could not create retail instance\n");
        return 1;
    }
    if (vs_retail_reset(instance) != VS_OK) {
        (void)fprintf(stderr, "virtuasaturn-probe: could not reset retail instance\n");
        (void)vs_instance_destroy(&instance);
        return 1;
    }

    /* Undefined reset values (SAR/DAR/TCR, VCRDIV, VCRDMA0/1) use 0 as the
     * documented model policy, never a fabricated device value. */
    {
        static const uint32_t undefined_reset[] = {
            UINT32_C(0xFFFFFF80), UINT32_C(0xFFFFFF84), UINT32_C(0xFFFFFF88),
            UINT32_C(0xFFFFFF90), UINT32_C(0xFFFFFF94), UINT32_C(0xFFFFFF98),
            UINT32_C(0xFFFFFF0C), UINT32_C(0xFFFFFFA0), UINT32_C(0xFFFFFFA8)
        };
        int all_zero = 1;
        for (index = 0U;
             index < sizeof(undefined_reset) / sizeof(undefined_reset[0]); ++index) {
            value = PROBE_ONCHIP_SENTINEL;
            if (!vs_core_read(instance, undefined_reset[index], 4U, &value) ||
                value != UINT32_C(0))
                all_zero = 0;
        }
        if (all_zero)
            checks[check_count++] = "undefined_reset_policy";
        else
            passed = 0;
    }

    if (vs_core_write(instance, UINT32_C(0xFFFFFE92), 1U, UINT32_C(0xFF)))
        checks[check_count++] = "ccr_write_ff";
    else
        passed = 0;
    value = 0;
    if (vs_core_read(instance, UINT32_C(0xFFFFFE92), 1U, &value) &&
        value == UINT32_C(0xDF))
        checks[check_count++] = "ccr_read_cp_clear";
    else
        passed = 0;
    value = 0;
    if (vs_core_write(instance, UINT32_C(0xFFFFFE92), 1U, UINT32_C(0x20)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFE92), 1U, &value) &&
        value == UINT32_C(0x00))
        checks[check_count++] = "ccr_write_cp_ignored";
    else
        passed = 0;

    /* A longword access to the byte-wide CCR is a manual address error. */
    value = PROBE_ONCHIP_SENTINEL;
    if (!vs_core_read(instance, UINT32_C(0xFFFFFE92), 4U, &value) &&
        value == PROBE_ONCHIP_SENTINEL)
        checks[check_count++] = "ccr_long_refused";
    else
        passed = 0;

    value = 0;
    if (vs_core_read(instance, UINT32_C(0xFFFFFFE0), 4U, &value) &&
        value == UINT32_C(0x000003F0))
        checks[check_count++] = "bcr1_long_read";
    else
        passed = 0;
    value = 0;
    if (vs_core_read(instance, UINT32_C(0xFFFFFFE2), 2U, &value) &&
        value == UINT32_C(0x03F0))
        checks[check_count++] = "bcr1_word_read";
    else
        passed = 0;

    /* A byte access to the word-wide BSC register is a manual address error. */
    value = PROBE_ONCHIP_SENTINEL;
    if (!vs_core_read(instance, UINT32_C(0xFFFFFFE0), 1U, &value) &&
        value == PROBE_ONCHIP_SENTINEL)
        checks[check_count++] = "bcr1_byte_refused";
    else
        passed = 0;

    if (!vs_core_write(instance, UINT32_C(0xFFFFFFE0), 2U, UINT32_C(0x0000)))
        checks[check_count++] = "bcr1_word_write_refused";
    else
        passed = 0;
    value = 0;
    if (!vs_core_write(instance, UINT32_C(0xFFFFFFE0), 4U, UINT32_C(0x00000000)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFFE0), 4U, &value) &&
        value == UINT32_C(0x000003F0))
        checks[check_count++] = "bcr1_unlock_required";
    else
        passed = 0;
    value = 0;
    if (vs_core_write(instance, UINT32_C(0xFFFFFFE0), 4U, UINT32_C(0xA55A0000)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFFE0), 4U, &value) &&
        value == UINT32_C(0x00000000))
        checks[check_count++] = "bcr1_unlock_write";
    else
        passed = 0;

    /* A refused 32-bit write stores nothing: load a known value, attempt a
     * write with the wrong top word, and read the pre-call value back. */
    value = 0;
    if (vs_core_write(instance, UINT32_C(0xFFFFFFE0), 4U, UINT32_C(0xA55A03F0)) &&
        !vs_core_write(instance, UINT32_C(0xFFFFFFE0), 4U, UINT32_C(0x12340000)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFFE0), 4U, &value) &&
        value == UINT32_C(0x000003F0))
        checks[check_count++] = "bcr1_bad_unlock_preserves";
    else
        passed = 0;

    /* A byte write is admitted; the following word read at the same offset is
     * a wrong-width refusal, not a widened value. */
    value = PROBE_ONCHIP_SENTINEL;
    if (vs_core_write(instance, UINT32_C(0xFFFFFE92), 1U, UINT32_C(0xFF)) &&
        !vs_core_read(instance, UINT32_C(0xFFFFFE92), 2U, &value) &&
        value == PROBE_ONCHIP_SENTINEL)
        checks[check_count++] = "ccr_write_then_word_read_refused";
    else
        passed = 0;

    value = PROBE_ONCHIP_SENTINEL;
    if (!vs_core_read(instance, UINT32_C(0xFFFFFFB4), 4U, &value) &&
        value == PROBE_ONCHIP_SENTINEL)
        checks[check_count++] = "unmodelled_long_refused";
    else
        passed = 0;
    value = PROBE_ONCHIP_SENTINEL;
    if (!vs_core_read(instance, UINT32_C(0xFFFFFEB2), 1U, &value) &&
        value == PROBE_ONCHIP_SENTINEL)
        checks[check_count++] = "reserved_byte_refused";
    else
        passed = 0;

    /* Documented cache/SDRAM no-ops (no cache or timing model in scope): the
     * documented width reads 0 and ignores a write; any other width is a typed
     * refusal that commits nothing. */
    value = PROBE_ONCHIP_SENTINEL;
    if (vs_core_read(instance, UINT32_C(0x60000000), 4U, &value) && value == 0U &&
        vs_core_write(instance, UINT32_C(0x60000000), 4U, UINT32_C(0xFFFFFFFF)) &&
        vs_core_read(instance, UINT32_C(0x60000000), 4U, &value) && value == 0U)
        checks[check_count++] = "cache_address_noop";
    else
        passed = 0;
    value = PROBE_ONCHIP_SENTINEL;
    if (!vs_core_read(instance, UINT32_C(0x60000000), 1U, &value) &&
        value == PROBE_ONCHIP_SENTINEL)
        checks[check_count++] = "cache_address_byte_refused";
    else
        passed = 0;
    value = PROBE_ONCHIP_SENTINEL;
    if (vs_core_read(instance, UINT32_C(0xC0000000), 4U, &value) && value == 0U &&
        vs_core_write(instance, UINT32_C(0xC0000000), 4U, UINT32_C(0x12345678)) &&
        vs_core_read(instance, UINT32_C(0xC0000000), 4U, &value) && value == 0U)
        checks[check_count++] = "cache_data_noop";
    else
        passed = 0;
    value = PROBE_ONCHIP_SENTINEL;
    if (vs_core_read(instance, UINT32_C(0x40000000), 4U, &value) && value == 0U &&
        vs_core_write(instance, UINT32_C(0x40000000), 4U, UINT32_C(0xFFFFFFFF)) &&
        vs_core_read(instance, UINT32_C(0x40000000), 4U, &value) && value == 0U)
        checks[check_count++] = "cache_purge_noop";
    else
        passed = 0;
    value = PROBE_ONCHIP_SENTINEL;
    if (vs_core_read(instance, UINT32_C(0xFFFF8888), 2U, &value) && value == 0U &&
        vs_core_write(instance, UINT32_C(0xFFFF8888), 2U, UINT32_C(0xFFFF)) &&
        vs_core_read(instance, UINT32_C(0xFFFF8888), 2U, &value) && value == 0U)
        checks[check_count++] = "sdram_mode_noop";
    else
        passed = 0;
    value = PROBE_ONCHIP_SENTINEL;
    if (!vs_core_read(instance, UINT32_C(0xFFFF8888), 4U, &value) &&
        value == PROBE_ONCHIP_SENTINEL)
        checks[check_count++] = "sdram_mode_long_refused";
    else
        passed = 0;

    /* SBYCR: byte-only, Table 14.2 reset 0x60 with the §14.2.1 conflict
     * documented in src/onchip.h; writes persist only the 0x5F R/W bits. */
    value = 0;
    if (vs_core_read(instance, UINT32_C(0xFFFFFE91), 1U, &value) &&
        value == UINT32_C(0x60))
        checks[check_count++] = "sbycr_reset_read";
    else
        passed = 0;
    value = 0;
    if (vs_core_write(instance, UINT32_C(0xFFFFFE91), 1U, UINT32_C(0x00)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFE91), 1U, &value) &&
        value == UINT32_C(0x00))
        checks[check_count++] = "sbycr_write";
    else
        passed = 0;
    /* A store persists only the §14.2.1 writable bits (0x5F): the reserved
     * bit 5 and the unmodelled SSBY bit 7 cannot be set by the guest. */
    value = 0;
    if (vs_core_write(instance, UINT32_C(0xFFFFFE91), 1U, UINT32_C(0xFF)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFE91), 1U, &value) &&
        value == UINT32_C(0x5F))
        checks[check_count++] = "sbycr_reserved_bits_masked";
    else
        passed = 0;
    value = PROBE_ONCHIP_SENTINEL;
    if (!vs_core_read(instance, UINT32_C(0xFFFFFE91), 2U, &value) &&
        value == PROBE_ONCHIP_SENTINEL)
        checks[check_count++] = "sbycr_word_refused";
    else
        passed = 0;

    /* BSC registers other than BCR1 share the same reset, width and unlock
     * rules. Each probe value differs from the reset and exercises the mask. */
    if (onchip_bsc_case(instance, UINT32_C(0xFFFFFFE4), UINT32_C(0x00FC),
                        UINT32_C(0x00FC), UINT32_C(0x00F0)))
        checks[check_count++] = "bcr2_roundtrip";
    else
        passed = 0;
    if (onchip_bsc_case(instance, UINT32_C(0xFFFFFFE8), UINT32_C(0xAAFF),
                        UINT32_C(0xFFFF), UINT32_C(0xAAF0)))
        checks[check_count++] = "wcr_roundtrip";
    else
        passed = 0;
    if (onchip_bsc_case(instance, UINT32_C(0xFFFFFFEC), UINT32_C(0x0000),
                        UINT32_C(0xFEFC), UINT32_C(0xFFFF)))
        checks[check_count++] = "mcr_roundtrip";
    else
        passed = 0;
    if (onchip_bsc_case(instance, UINT32_C(0xFFFFFFF0), UINT32_C(0x0000),
                        UINT32_C(0x00F8), UINT32_C(0xFFFF)))
        checks[check_count++] = "rtcsr_roundtrip";
    else
        passed = 0;
    if (onchip_bsc_case(instance, UINT32_C(0xFFFFFFF4), UINT32_C(0x0000),
                        UINT32_C(0x00FF), UINT32_C(0xFFFF)))
        checks[check_count++] = "rtcnt_roundtrip";
    else
        passed = 0;
    if (onchip_bsc_case(instance, UINT32_C(0xFFFFFFF8), UINT32_C(0x0000),
                        UINT32_C(0x00FF), UINT32_C(0x1234)))
        checks[check_count++] = "rtcor_roundtrip";
    else
        passed = 0;

    /* FRT (Table 11.2): plain state with the manual's masks. FRC never counts
     * and no compare or overflow interrupt is delivered. */
    if (onchip_byte_case(instance, UINT32_C(0xFFFFFE10), UINT32_C(0x01),
                         UINT32_C(0xFF), UINT32_C(0x8F)))
        checks[check_count++] = "tier_write";
    else
        passed = 0;
    value = PROBE_ONCHIP_SENTINEL;
    if (!vs_core_read(instance, UINT32_C(0xFFFFFE10), 2U, &value) &&
        value == PROBE_ONCHIP_SENTINEL)
        checks[check_count++] = "tier_word_refused";
    else
        passed = 0;
    if (onchip_byte_case(instance, UINT32_C(0xFFFFFE11), UINT32_C(0x00),
                         UINT32_C(0x0E), UINT32_C(0x00)))
        checks[check_count++] = "ftcsr_flags_never_set";
    else
        passed = 0;
    if (onchip_byte_case(instance, UINT32_C(0xFFFFFE11), UINT32_C(0x00),
                         UINT32_C(0x01), UINT32_C(0x01)))
        checks[check_count++] = "ftcsr_cclra";
    else
        passed = 0;
    if (onchip_word_case(instance, UINT32_C(0xFFFFFE12), UINT32_C(0x0000),
                         UINT32_C(0x1234), UINT32_C(0x1234)))
        checks[check_count++] = "frc_word_roundtrip";
    else
        passed = 0;
    value = 0;
    if (vs_core_write(instance, UINT32_C(0xFFFFFE12), 1U, UINT32_C(0xAB)) &&
        vs_core_write(instance, UINT32_C(0xFFFFFE13), 1U, UINT32_C(0xCD)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFE12), 2U, &value) &&
        value == UINT32_C(0xABCD))
        checks[check_count++] = "frc_byte_halves";
    else
        passed = 0;
    value = 0;
    if (vs_core_read(instance, UINT32_C(0xFFFFFE17), 1U, &value) &&
        value == UINT32_C(0xE0))
        checks[check_count++] = "tocr_reset_read";
    else
        passed = 0;
    if (onchip_word_case(instance, UINT32_C(0xFFFFFE14), UINT32_C(0xFFFF),
                         UINT32_C(0x1111), UINT32_C(0x1111)))
        checks[check_count++] = "ocr_reset_and_ocra";
    else
        passed = 0;
    /* TOCR.OCRS (bit 4) selects OCRA or OCRB at the shared address. */
    value = 0;
    if (vs_core_write(instance, UINT32_C(0xFFFFFE17), 1U, UINT32_C(0x10)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFE14), 2U, &value) &&
        value == UINT32_C(0xFFFF) &&
        vs_core_write(instance, UINT32_C(0xFFFFFE14), 2U, UINT32_C(0x2222)) &&
        vs_core_write(instance, UINT32_C(0xFFFFFE17), 1U, UINT32_C(0x00)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFE14), 2U, &value) &&
        value == UINT32_C(0x1111) &&
        vs_core_write(instance, UINT32_C(0xFFFFFE17), 1U, UINT32_C(0x10)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFE14), 2U, &value) &&
        value == UINT32_C(0x2222))
        checks[check_count++] = "ocr_shared_select";
    else
        passed = 0;
    if (onchip_byte_case(instance, UINT32_C(0xFFFFFE17), UINT32_C(0xF0),
                         UINT32_C(0xFF), UINT32_C(0xF3)))
        checks[check_count++] = "tocr_write";
    else
        passed = 0;
    if (onchip_byte_case(instance, UINT32_C(0xFFFFFE16), UINT32_C(0x00),
                         UINT32_C(0xFF), UINT32_C(0x83)))
        checks[check_count++] = "tcr_write";
    else
        passed = 0;
    value = PROBE_ONCHIP_SENTINEL;
    if (!vs_core_write(instance, UINT32_C(0xFFFFFE18), 2U, UINT32_C(0x1234)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFE18), 2U, &value) &&
        value == UINT32_C(0x0000))
        checks[check_count++] = "ficr_readonly";
    else
        passed = 0;

    /* INTC (Table 5.2): plain state; no interrupt is delivered. */
    if (onchip_word_case(instance, UINT32_C(0xFFFFFEE2), UINT32_C(0x0000),
                         UINT32_C(0xFFFF), UINT32_C(0xFFF0)))
        checks[check_count++] = "ipra_roundtrip";
    else
        passed = 0;
    /* IPRA (SH7604 §5.3.1): the manual admits 8- or 16-bit access. The even
     * address is bits 15-8 and the odd address bits 7-0; the reserved bits 3-0
     * read 0 after any write. ipra_roundtrip left the register at 0xFFF0, so
     * the case starts from a known zero. */
    value = 0;
    if (vs_core_write(instance, UINT32_C(0xFFFFFEE2), 2U, UINT32_C(0x0000)) &&
        vs_core_write(instance, UINT32_C(0xFFFFFEE2), 1U, UINT32_C(0x0F)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFEE2), 2U, &value) &&
        value == UINT32_C(0x0F00) &&            /* even byte 0x0F -> bits 15-8 */
        vs_core_write(instance, UINT32_C(0xFFFFFEE3), 1U, UINT32_C(0xA0)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFEE2), 2U, &value) &&
        value == UINT32_C(0x0FA0) &&            /* odd byte 0xA0 -> bits 7-0 */
        vs_core_read(instance, UINT32_C(0xFFFFFEE2), 1U, &value) &&
        value == UINT32_C(0x0F) &&              /* high byte alone */
        vs_core_read(instance, UINT32_C(0xFFFFFEE3), 1U, &value) &&
        value == UINT32_C(0xA0))                /* low byte alone */
        checks[check_count++] = "ipra_byte_roundtrip";
    else
        passed = 0;
    /* A longword access at IPRA is a manual address error: the read leaves the
     * destination sentinel unchanged and the write commits nothing. */
    value = PROBE_ONCHIP_SENTINEL;
    if (!vs_core_read(instance, UINT32_C(0xFFFFFEE2), 4U, &value) &&
        value == PROBE_ONCHIP_SENTINEL &&
        !vs_core_write(instance, UINT32_C(0xFFFFFEE2), 4U, UINT32_C(0xFFFFFFFF)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFEE2), 2U, &value) &&
        value == UINT32_C(0x0FA0))
        checks[check_count++] = "ipra_long_refused";
    else
        passed = 0;
    if (onchip_word_case(instance, UINT32_C(0xFFFFFE60), UINT32_C(0x0000),
                         UINT32_C(0xFFFF), UINT32_C(0xFF00)))
        checks[check_count++] = "iprb_roundtrip";
    else
        passed = 0;
    /* IPRB (SH7604 §5.3.2): the manual admits 8- or 16-bit access. The even
     * address is bits 15-8 and the odd address bits 7-0; bits 7-0 are reserved
     * and read 0, so an odd-byte write is accepted and stores nothing.
     * iprb_roundtrip left the register at 0xFF00, so start from a known zero. */
    value = 0;
    if (vs_core_write(instance, UINT32_C(0xFFFFFE60), 2U, UINT32_C(0x0000)) &&
        vs_core_write(instance, UINT32_C(0xFFFFFE60), 1U, UINT32_C(0x0F)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFE60), 2U, &value) &&
        value == UINT32_C(0x0F00) &&            /* even byte 0x0F -> bits 15-8 */
        vs_core_read(instance, UINT32_C(0xFFFFFE60), 1U, &value) &&
        value == UINT32_C(0x0F) &&              /* high byte alone */
        vs_core_read(instance, UINT32_C(0xFFFFFE61), 1U, &value) &&
        value == UINT32_C(0x00) &&              /* low byte reserved, reads 0 */
        vs_core_write(instance, UINT32_C(0xFFFFFE61), 1U, UINT32_C(0xA0)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFE60), 2U, &value) &&
        value == UINT32_C(0x0F00))              /* odd byte stores nothing */
        checks[check_count++] = "iprb_byte_roundtrip";
    else
        passed = 0;
    /* A longword access at IPRB is a manual address error: the read leaves the
     * destination sentinel unchanged and the write commits nothing. The prior
     * value is 0x0F00 from iprb_byte_roundtrip. */
    value = PROBE_ONCHIP_SENTINEL;
    if (!vs_core_read(instance, UINT32_C(0xFFFFFE60), 4U, &value) &&
        value == PROBE_ONCHIP_SENTINEL &&
        !vs_core_write(instance, UINT32_C(0xFFFFFE60), 4U, UINT32_C(0xFFFFFFFF)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFE60), 2U, &value) &&
        value == UINT32_C(0x0F00))
        checks[check_count++] = "iprb_long_refused";
    else
        passed = 0;
    if (onchip_word_case(instance, UINT32_C(0xFFFFFE62), UINT32_C(0x0000),
                         UINT32_C(0xFFFF), UINT32_C(0x7F7F)))
        checks[check_count++] = "vcra_roundtrip";
    else
        passed = 0;
    /* VCRA (SH7604 §5.3.4): the manual admits 8- or 16-bit access. The even
     * address is bits 15-8 and the odd address bits 7-0; bits 15 and 7 are
     * reserved and read 0 after any write. vcra_roundtrip left the register at
     * 0x7F7F, so the case starts from a known zero. */
    value = 0;
    if (vs_core_write(instance, UINT32_C(0xFFFFFE62), 2U, UINT32_C(0x0000)) &&
        vs_core_write(instance, UINT32_C(0xFFFFFE62), 1U, UINT32_C(0x7F)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFE62), 2U, &value) &&
        value == UINT32_C(0x7F00) &&            /* even byte 0x7F -> bits 15-8 */
        vs_core_read(instance, UINT32_C(0xFFFFFE62), 1U, &value) &&
        value == UINT32_C(0x7F) &&              /* high byte alone */
        vs_core_read(instance, UINT32_C(0xFFFFFE63), 1U, &value) &&
        value == UINT32_C(0x00) &&              /* low byte reserved, reads 0 */
        vs_core_write(instance, UINT32_C(0xFFFFFE63), 1U, UINT32_C(0xFF)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFE62), 2U, &value) &&
        value == UINT32_C(0x7F7F) &&            /* odd byte 0xFF -> bits 6-0 */
        vs_core_read(instance, UINT32_C(0xFFFFFE63), 1U, &value) &&
        value == UINT32_C(0x7F))                /* bit 7 masked */
        checks[check_count++] = "vcra_byte_roundtrip";
    else
        passed = 0;
    if (onchip_word_case(instance, UINT32_C(0xFFFFFE64), UINT32_C(0x0000),
                         UINT32_C(0xFFFF), UINT32_C(0x7F7F)))
        checks[check_count++] = "vcrb_roundtrip";
    else
        passed = 0;
    /* VCRB (SH7604 §5.3.5): the same even-high/odd-low lane rule and 0x7F7F
     * mask as VCRA. vcrb_roundtrip left the register at 0x7F7F, so start from
     * a known zero. */
    value = 0;
    if (vs_core_write(instance, UINT32_C(0xFFFFFE64), 2U, UINT32_C(0x0000)) &&
        vs_core_write(instance, UINT32_C(0xFFFFFE64), 1U, UINT32_C(0x7F)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFE64), 2U, &value) &&
        value == UINT32_C(0x7F00) &&            /* even byte 0x7F -> bits 15-8 */
        vs_core_read(instance, UINT32_C(0xFFFFFE64), 1U, &value) &&
        value == UINT32_C(0x7F) &&              /* high byte alone */
        vs_core_read(instance, UINT32_C(0xFFFFFE65), 1U, &value) &&
        value == UINT32_C(0x00) &&              /* low byte reserved, reads 0 */
        vs_core_write(instance, UINT32_C(0xFFFFFE65), 1U, UINT32_C(0xFF)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFE64), 2U, &value) &&
        value == UINT32_C(0x7F7F) &&            /* odd byte 0xFF -> bits 6-0 */
        vs_core_read(instance, UINT32_C(0xFFFFFE65), 1U, &value) &&
        value == UINT32_C(0x7F))                /* bit 7 masked */
        checks[check_count++] = "vcrb_byte_roundtrip";
    else
        passed = 0;
    if (onchip_word_case(instance, UINT32_C(0xFFFFFE66), UINT32_C(0x0000),
                         UINT32_C(0xFFFF), UINT32_C(0x7F7F)))
        checks[check_count++] = "vcrc_roundtrip";
    else
        passed = 0;
    /* VCRC (SH7604 §5.3.6): the same even-high/odd-low lane rule and 0x7F7F
     * mask as VCRA. vcrc_roundtrip left the register at 0x7F7F, so start from
     * a known zero. */
    value = 0;
    if (vs_core_write(instance, UINT32_C(0xFFFFFE66), 2U, UINT32_C(0x0000)) &&
        vs_core_write(instance, UINT32_C(0xFFFFFE66), 1U, UINT32_C(0x7F)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFE66), 2U, &value) &&
        value == UINT32_C(0x7F00) &&            /* even byte 0x7F -> bits 15-8 */
        vs_core_read(instance, UINT32_C(0xFFFFFE66), 1U, &value) &&
        value == UINT32_C(0x7F) &&              /* high byte alone */
        vs_core_read(instance, UINT32_C(0xFFFFFE67), 1U, &value) &&
        value == UINT32_C(0x00) &&              /* low byte reserved, reads 0 */
        vs_core_write(instance, UINT32_C(0xFFFFFE67), 1U, UINT32_C(0xFF)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFE66), 2U, &value) &&
        value == UINT32_C(0x7F7F) &&            /* odd byte 0xFF -> bits 6-0 */
        vs_core_read(instance, UINT32_C(0xFFFFFE67), 1U, &value) &&
        value == UINT32_C(0x7F))                /* bit 7 masked */
        checks[check_count++] = "vcrc_byte_roundtrip";
    else
        passed = 0;
    if (onchip_word_case(instance, UINT32_C(0xFFFFFE68), UINT32_C(0x0000),
                         UINT32_C(0xFFFF), UINT32_C(0x7F00)))
        checks[check_count++] = "vcrd_roundtrip";
    else
        passed = 0;
    /* VCRD (SH7604 §5.3.7): the low byte is entirely reserved, so the writable
     * mask is 0x7F00 and an odd-byte write is a legal no-op. Start from a word
     * write of 0xFFFF to prove bits 15 and 7-0 do not store. */
    value = 0;
    if (vs_core_write(instance, UINT32_C(0xFFFFFE68), 2U, UINT32_C(0xFFFF)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFE68), 2U, &value) &&
        value == UINT32_C(0x7F00) &&            /* bit 15 and bits 7-0 masked */
        vs_core_write(instance, UINT32_C(0xFFFFFE68), 1U, UINT32_C(0x7F)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFE68), 2U, &value) &&
        value == UINT32_C(0x7F00) &&            /* even byte stores bits 14-8 */
        vs_core_read(instance, UINT32_C(0xFFFFFE68), 1U, &value) &&
        value == UINT32_C(0x7F) &&              /* high byte alone */
        vs_core_read(instance, UINT32_C(0xFFFFFE69), 1U, &value) &&
        value == UINT32_C(0x00) &&              /* low byte reserved, reads 0 */
        vs_core_write(instance, UINT32_C(0xFFFFFE69), 1U, UINT32_C(0xFF)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFE68), 2U, &value) &&
        value == UINT32_C(0x7F00) &&            /* odd byte stores nothing */
        vs_core_read(instance, UINT32_C(0xFFFFFE69), 1U, &value) &&
        value == UINT32_C(0x00))
        checks[check_count++] = "vcrd_byte_roundtrip";
    else
        passed = 0;
    /* ICR (SH7604 §5.3.8): the manual admits 8- or 16-bit access. The reset
     * value is 0x8000 (NMIL high), so the high byte reads 0x80 and the low
     * byte 0x00. A byte write to the high byte stores NMIE (bit 0) only and
     * keeps NMIL high; a byte write to the low byte stores VECMD (bit 0) only.
     * A longword access stays a manual address error and commits nothing. */
    value = PROBE_ONCHIP_SENTINEL;
    if (vs_core_read(instance, UINT32_C(0xFFFFFEE0), 1U, &value) &&
        value == UINT32_C(0x80))
        checks[check_count++] = "icr_byte_high_read";
    else
        passed = 0;
    value = PROBE_ONCHIP_SENTINEL;
    if (vs_core_read(instance, UINT32_C(0xFFFFFEE1), 1U, &value) &&
        value == UINT32_C(0x00))
        checks[check_count++] = "icr_byte_low_read";
    else
        passed = 0;
    value = 0;
    if (vs_core_write(instance, UINT32_C(0xFFFFFEE0), 1U, UINT32_C(0x01)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFEE0), 1U, &value) &&
        value == UINT32_C(0x81))
        checks[check_count++] = "icr_byte_nmie_set";
    else
        passed = 0;
    value = 0;
    if (vs_core_write(instance, UINT32_C(0xFFFFFEE0), 1U, UINT32_C(0x00)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFEE0), 1U, &value) &&
        value == UINT32_C(0x80))
        checks[check_count++] = "icr_byte_nmie_clear";
    else
        passed = 0;
    value = 0;
    if (vs_core_write(instance, UINT32_C(0xFFFFFEE1), 1U, UINT32_C(0x01)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFEE1), 1U, &value) &&
        value == UINT32_C(0x01) &&
        vs_core_read(instance, UINT32_C(0xFFFFFEE0), 2U, &value) &&
        value == UINT32_C(0x8001))
        checks[check_count++] = "icr_byte_vecmd_set";
    else
        passed = 0;
    value = 0;
    if (vs_core_write(instance, UINT32_C(0xFFFFFEE1), 1U, UINT32_C(0x02)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFEE1), 1U, &value) &&
        value == UINT32_C(0x00))
        checks[check_count++] = "icr_byte_vecmd_mask";
    else
        passed = 0;
    value = PROBE_ONCHIP_SENTINEL;
    if (!vs_core_read(instance, UINT32_C(0xFFFFFEE0), 4U, &value) &&
        value == PROBE_ONCHIP_SENTINEL)
        checks[check_count++] = "icr_long_read_refused";
    else
        passed = 0;
    if (!vs_core_write(instance, UINT32_C(0xFFFFFEE0), 4U, UINT32_C(0xFFFFFFFF)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFEE0), 2U, &value) &&
        value == UINT32_C(0x8000))
        checks[check_count++] = "icr_long_write_refused";
    else
        passed = 0;
    if (onchip_word_case(instance, UINT32_C(0xFFFFFEE0), UINT32_C(0x8000),
                         UINT32_C(0x0101), UINT32_C(0x8101)))
        checks[check_count++] = "icr_roundtrip";
    else
        passed = 0;
    if (onchip_word_case(instance, UINT32_C(0xFFFFFEE4), UINT32_C(0x0000),
                         UINT32_C(0xFFFF), UINT32_C(0x7F7F)))
        checks[check_count++] = "vcrwdt_roundtrip";
    else
        passed = 0;
    /* VCRWDT (SH7604 §5.3.3): the manual admits 8- or 16-bit access. The even
     * address is bits 15-8 and the odd address bits 7-0; bit 15 and bit 7 are
     * reserved and read 0 after any write. vcrwdt_roundtrip left the register
     * at 0x7F7F. A longword access is a manual address error: the read leaves
     * the destination sentinel unchanged and the write commits nothing. */
    value = PROBE_ONCHIP_SENTINEL;
    if (!vs_core_read(instance, UINT32_C(0xFFFFFEE4), 4U, &value) &&
        value == PROBE_ONCHIP_SENTINEL &&
        !vs_core_write(instance, UINT32_C(0xFFFFFEE4), 4U, UINT32_C(0xFFFFFFFF)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFEE4), 2U, &value) &&
        value == UINT32_C(0x7F7F) &&
        vs_core_write(instance, UINT32_C(0xFFFFFEE4), 2U, UINT32_C(0x0000)) &&
        vs_core_write(instance, UINT32_C(0xFFFFFEE4), 1U, UINT32_C(0x68)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFEE4), 2U, &value) &&
        value == UINT32_C(0x6800) &&            /* even byte 0x68 -> bits 15-8 */
        vs_core_write(instance, UINT32_C(0xFFFFFEE5), 1U, UINT32_C(0x69)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFEE4), 2U, &value) &&
        value == UINT32_C(0x6869) &&            /* odd byte 0x69 -> bits 7-0 */
        vs_core_write(instance, UINT32_C(0xFFFFFEE4), 1U, UINT32_C(0x80)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFEE4), 2U, &value) &&
        value == UINT32_C(0x0069) &&            /* bit 15 masked, low byte kept */
        vs_core_write(instance, UINT32_C(0xFFFFFEE4), 2U, UINT32_C(0x0000)) &&
        vs_core_write(instance, UINT32_C(0xFFFFFEE4), 1U, UINT32_C(0x68)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFEE4), 2U, &value) &&
        value == UINT32_C(0x6800) &&
        vs_core_write(instance, UINT32_C(0xFFFFFEE5), 1U, UINT32_C(0x80)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFEE4), 2U, &value) &&
        value == UINT32_C(0x6800))              /* bit 7 masked, high byte kept */
        checks[check_count++] = "vcrwdt_byte_roundtrip";
    else
        passed = 0;
    if (onchip_long_case(instance, UINT32_C(0xFFFFFF0C), UINT32_C(0x00000000),
                         UINT32_C(0xFFFFFFFF), UINT32_C(0x0000007F)))
        checks[check_count++] = "vcrdiv_roundtrip";
    else
        passed = 0;
    if (onchip_long_case(instance, UINT32_C(0xFFFFFFA0), UINT32_C(0x00000000),
                         UINT32_C(0xFFFFFFFF), UINT32_C(0x000000FF)))
        checks[check_count++] = "vcrdma0_roundtrip";
    else
        passed = 0;
    if (onchip_long_case(instance, UINT32_C(0xFFFFFFA8), UINT32_C(0x00000000),
                         UINT32_C(0xFFFFFFFF), UINT32_C(0x000000FF)))
        checks[check_count++] = "vcrdma1_roundtrip";
    else
        passed = 0;

    /* DMAC (Table 9.2): plain state; no transfer runs. */
    if (onchip_long_case(instance, UINT32_C(0xFFFFFF80), UINT32_C(0x00000000),
                         UINT32_C(0x12345678), UINT32_C(0x12345678)))
        checks[check_count++] = "sar0_roundtrip";
    else
        passed = 0;
    value = PROBE_ONCHIP_SENTINEL;
    if (!vs_core_read(instance, UINT32_C(0xFFFFFF80), 1U, &value) &&
        value == PROBE_ONCHIP_SENTINEL)
        checks[check_count++] = "sar0_byte_refused";
    else
        passed = 0;
    if (onchip_long_case(instance, UINT32_C(0xFFFFFF84), UINT32_C(0x00000000),
                         UINT32_C(0x9ABCDEF0), UINT32_C(0x9ABCDEF0)))
        checks[check_count++] = "dar0_roundtrip";
    else
        passed = 0;
    if (onchip_long_case(instance, UINT32_C(0xFFFFFF88), UINT32_C(0x00000000),
                         UINT32_C(0x00000005), UINT32_C(0x00000005)))
        checks[check_count++] = "tcr0_roundtrip";
    else
        passed = 0;
    if (onchip_long_case(instance, UINT32_C(0xFFFFFF90), UINT32_C(0x00000000),
                         UINT32_C(0x11111111), UINT32_C(0x11111111)))
        checks[check_count++] = "sar1_roundtrip";
    else
        passed = 0;
    if (onchip_long_case(instance, UINT32_C(0xFFFFFF94), UINT32_C(0x00000000),
                         UINT32_C(0x22222222), UINT32_C(0x22222222)))
        checks[check_count++] = "dar1_roundtrip";
    else
        passed = 0;
    if (onchip_long_case(instance, UINT32_C(0xFFFFFF98), UINT32_C(0x00000000),
                         UINT32_C(0x00000007), UINT32_C(0x00000007)))
        checks[check_count++] = "tcr1_roundtrip";
    else
        passed = 0;
    if (onchip_long_case(instance, UINT32_C(0xFFFFFF8C), UINT32_C(0x00000000),
                         UINT32_C(0xFFFFFFFF), UINT32_C(0x0000FFFF)))
        checks[check_count++] = "chcr0_roundtrip";
    else
        passed = 0;
    if (onchip_long_case(instance, UINT32_C(0xFFFFFF9C), UINT32_C(0x00000000),
                         UINT32_C(0xFFFFFFFF), UINT32_C(0x0000FFFF)))
        checks[check_count++] = "chcr1_roundtrip";
    else
        passed = 0;
    if (onchip_byte_case(instance, UINT32_C(0xFFFFFE71), UINT32_C(0x00),
                         UINT32_C(0xFF), UINT32_C(0x03)))
        checks[check_count++] = "drcr0_roundtrip";
    else
        passed = 0;
    value = PROBE_ONCHIP_SENTINEL;
    if (!vs_core_read(instance, UINT32_C(0xFFFFFE71), 2U, &value) &&
        value == PROBE_ONCHIP_SENTINEL)
        checks[check_count++] = "drcr0_word_refused";
    else
        passed = 0;
    if (onchip_byte_case(instance, UINT32_C(0xFFFFFE72), UINT32_C(0x00),
                         UINT32_C(0xFF), UINT32_C(0x03)))
        checks[check_count++] = "drcr1_roundtrip";
    else
        passed = 0;
    if (onchip_long_case(instance, UINT32_C(0xFFFFFFB0), UINT32_C(0x00000000),
                         UINT32_C(0xFFFFFFFF), UINT32_C(0x0000000F)))
        checks[check_count++] = "dmaor_roundtrip";
    else
        passed = 0;

    /* Discovery cap: 256 distinct tuples fit and the 257th is refused. */
    {
        vs_onchip probe_state;
        uint32_t probe_index;
        int cap_ok = 1;

        vs_onchip_reset(&probe_state);
        vs_onchip_discovery_enable(&probe_state);
        for (probe_index = 0U; probe_index < VS_ONCHIP_DISCOVERY_MAX; ++probe_index) {
            if (!vs_onchip_discovery_record(&probe_state,
                                            UINT32_C(0xFFFFFE00) + probe_index,
                                            1U, 0, UINT32_C(0x100), UINT64_C(1)))
                cap_ok = 0;
        }
        if (cap_ok && probe_state.discovery_count == VS_ONCHIP_DISCOVERY_MAX &&
            !vs_onchip_discovery_record(&probe_state, UINT32_C(0xFFFFFF00), 1U, 0,
                                        UINT32_C(0x100), UINT64_C(2)))
            checks[check_count++] = "discovery_cap_256";
        else
            passed = 0;
    }

    /* A modelled read is named in the list and answers normally even when the
     * list is full and its tuple is absent: it is never stubbed or refused. */
    {
        vs_onchip probe_state;
        uint32_t probe_index;
        uint32_t probe_address = UINT32_C(0xFFFFFE00);
        uint32_t read_value = 0;
        int model_ok = 1;

        vs_onchip_reset(&probe_state);
        vs_onchip_discovery_enable(&probe_state);
        if (!vs_onchip_read(&probe_state, UINT32_C(0xFFFFFE92), 1U, &read_value,
                            UINT32_C(0x100), UINT64_C(5)) ||
            read_value != UINT32_C(0) || probe_state.discovery_count != 1U ||
            probe_state.discovery_entries[0].address != UINT32_C(0xFFFFFE92))
            model_ok = 0;

        vs_onchip_reset(&probe_state);
        vs_onchip_discovery_enable(&probe_state);
        for (probe_index = 0U; probe_index < VS_ONCHIP_DISCOVERY_MAX; ++probe_index) {
            if (probe_address == UINT32_C(0xFFFFFE92)) ++probe_address;
            (void)vs_onchip_discovery_record(&probe_state, probe_address, 1U, 0,
                                             UINT32_C(0x100), UINT64_C(1));
            ++probe_address;
        }
        read_value = UINT32_C(0xDEADBEEF);
        if (model_ok && vs_onchip_read(&probe_state, UINT32_C(0xFFFFFE92), 1U,
                                       &read_value, UINT32_C(0x100), UINT64_C(6)) &&
            read_value == UINT32_C(0))
            checks[check_count++] = "discovery_modelled_read";
        else
            passed = 0;
    }

    /* The ICR byte offsets are modelled, so discovery records and answers them
     * instead of stubbing; a longword access stays a typed refusal and is still
     * recorded. */
    {
        vs_retail_discovery_entry icr_entries[VS_RETAIL_DISCOVERY_MAX];
        size_t icr_count = 0U;
        uint32_t read_value = 0;
        int discovery_ok;
        int reset_ok = vs_retail_reset(instance) == VS_OK;

        vs_retail_discovery_enable(instance);

        discovery_ok = reset_ok &&
            vs_core_write(instance, UINT32_C(0xFFFFFEE0), 1U, UINT32_C(0x01)) &&
            vs_core_read(instance, UINT32_C(0xFFFFFEE1), 1U, &read_value) &&
            read_value == UINT32_C(0x00) &&
            vs_retail_discovery_get(instance, icr_entries, VS_RETAIL_DISCOVERY_MAX,
                                    &icr_count) &&
            icr_count == 2U &&
            icr_entries[0].address == UINT32_C(0xFFFFFEE0) &&
            icr_entries[0].width == 1U && icr_entries[0].write == 1U &&
            icr_entries[1].address == UINT32_C(0xFFFFFEE1) &&
            icr_entries[1].width == 1U && icr_entries[1].write == 0U;
        if (discovery_ok)
            checks[check_count++] = "discovery_icr_byte_modelled";
        else
            passed = 0;

        read_value = PROBE_ONCHIP_SENTINEL;
        discovery_ok =
            !vs_core_read(instance, UINT32_C(0xFFFFFEE0), 4U, &read_value) &&
            read_value == PROBE_ONCHIP_SENTINEL &&
            vs_retail_discovery_get(instance, icr_entries, VS_RETAIL_DISCOVERY_MAX,
                                    &icr_count) &&
            icr_count == 3U &&
            icr_entries[2].address == UINT32_C(0xFFFFFEE0) &&
            icr_entries[2].width == 4U && icr_entries[2].write == 0U;
        if (discovery_ok)
            checks[check_count++] = "discovery_icr_long_refused";
        else
            passed = 0;
    }

    /* IPRB admits 8- and 16-bit access (SH7604 §5.3.2): the even address is
     * bits 15-8 and the odd address bits 7-0. Under discovery a byte write to
     * 0xFFFFFE60 must be recorded as a modelled access with width 1 and
     * write 1, not refused. VCRA-VCRD likewise admit 8- and 16-bit access
     * (SH7604 §5.3.4-5.3.7). */
    {
        vs_retail_discovery_entry iprb_entries[VS_RETAIL_DISCOVERY_MAX];
        size_t iprb_count = 0U;
        uint32_t read_value = PROBE_ONCHIP_SENTINEL;
        int discovery_ok = vs_retail_reset(instance) == VS_OK;

        vs_retail_discovery_enable(instance);
        discovery_ok = discovery_ok &&
            vs_core_write(instance, UINT32_C(0xFFFFFE60), 1U, UINT32_C(0x0F)) &&
            vs_retail_discovery_get(instance, iprb_entries,
                                    VS_RETAIL_DISCOVERY_MAX, &iprb_count) &&
            iprb_count == 1U &&
            iprb_entries[0].address == UINT32_C(0xFFFFFE60) &&
            iprb_entries[0].width == 1U && iprb_entries[0].write == 1U &&
            vs_core_read(instance, UINT32_C(0xFFFFFE60), 2U, &read_value) &&
            read_value == UINT32_C(0x0F00);
        if (discovery_ok)
            checks[check_count++] = "discovery_iprb_byte_modelled";
        else
            passed = 0;
    }

    /* VCRA-VCRC (SH7604 §5.3.4-5.3.6): bits 15 and 7 are reserved and read 0
     * after any write, whichever byte lane wrote them. */
    {
        static const uint32_t vcr_masked_bases[] = {
            UINT32_C(0xFFFFFE62), UINT32_C(0xFFFFFE64), UINT32_C(0xFFFFFE66)
        };
        size_t vcr_index;
        int reserved_ok = 1;

        for (vcr_index = 0U;
             vcr_index < sizeof(vcr_masked_bases) / sizeof(vcr_masked_bases[0]);
             ++vcr_index) {
            const uint32_t base = vcr_masked_bases[vcr_index];

            reserved_ok = reserved_ok &&
                vs_core_write(instance, base, 2U, UINT32_C(0x0000)) &&
                vs_core_write(instance, base, 1U, UINT32_C(0xFF)) &&
                vs_core_read(instance, base, 2U, &value) &&
                value == UINT32_C(0x7F00) &&        /* bit 15 masked */
                vs_core_write(instance, base + 1U, 1U, UINT32_C(0xFF)) &&
                vs_core_read(instance, base, 2U, &value) &&
                value == UINT32_C(0x7F7F);          /* bit 7 masked, 6-0 set */
        }
        if (reserved_ok)
            checks[check_count++] = "vcr_reserved_bits";
        else
            passed = 0;
    }

    /* A longword access at any VCR base is a manual address error: the read
     * leaves the destination sentinel unchanged and the write commits nothing.
     * Each register is first set to a known value so a refused write is proven
     * not to have committed. */
    {
        static const uint32_t vcr_long_bases[] = {
            UINT32_C(0xFFFFFE62), UINT32_C(0xFFFFFE64),
            UINT32_C(0xFFFFFE66), UINT32_C(0xFFFFFE68)
        };
        static const uint32_t vcr_long_values[] = {
            UINT32_C(0x7F7F), UINT32_C(0x7F7F),
            UINT32_C(0x7F7F), UINT32_C(0x7F00)
        };
        size_t vcr_index;
        int long_ok = 1;

        for (vcr_index = 0U;
             vcr_index < sizeof(vcr_long_bases) / sizeof(vcr_long_bases[0]);
             ++vcr_index) {
            const uint32_t base = vcr_long_bases[vcr_index];
            const uint32_t prior = vcr_long_values[vcr_index];

            long_ok = long_ok &&
                vs_core_write(instance, base, 2U, prior) &&
                vs_core_read(instance, base, 2U, &value) &&
                value == prior;
            value = PROBE_ONCHIP_SENTINEL;
            long_ok = long_ok &&
                !vs_core_read(instance, base, 4U, &value) &&
                value == PROBE_ONCHIP_SENTINEL &&
                !vs_core_write(instance, base, 4U, UINT32_C(0xFFFFFFFF)) &&
                vs_core_read(instance, base, 2U, &value) &&
                value == prior;
        }
        if (long_ok)
            checks[check_count++] = "vcr_long_refused";
        else
            passed = 0;
    }

    /* VCRD's odd byte is entirely reserved: an odd-byte write is accepted and
     * stores nothing (SH7604 §5.3.7). */
    value = PROBE_ONCHIP_SENTINEL;
    if (vs_core_write(instance, UINT32_C(0xFFFFFE68), 2U, UINT32_C(0x7F00)) &&
        vs_core_write(instance, UINT32_C(0xFFFFFE69), 1U, UINT32_C(0xFF)) &&
        vs_core_read(instance, UINT32_C(0xFFFFFE68), 2U, &value) &&
        value == UINT32_C(0x7F00) &&
        vs_core_read(instance, UINT32_C(0xFFFFFE69), 1U, &value) &&
        value == UINT32_C(0x00))
        checks[check_count++] = "vcrd_odd_byte_noop";
    else
        passed = 0;

    /* VCRA-VCRD admit 8- and 16-bit access (SH7604 §5.3.4-5.3.7): under
     * discovery every even and odd byte write across 0xFFFFFE62-0xFFFFFE69
     * must be recorded as a modelled access with width 1 and write 1, not
     * refused. The byte writes also prove the per-register mask: VCRA's odd
     * byte 0xA0 keeps bit 6-0 (0x20), while VCRD's reserved low byte stores
     * nothing. */
    {
        vs_retail_discovery_entry vcr_entries[VS_RETAIL_DISCOVERY_MAX];
        size_t vcr_count = 0U;
        uint32_t read_value = PROBE_ONCHIP_SENTINEL;
        int discovery_ok = vs_retail_reset(instance) == VS_OK;
        size_t vcr_index;

        vs_retail_discovery_enable(instance);
        discovery_ok = discovery_ok &&
            vs_core_write(instance, UINT32_C(0xFFFFFE62), 1U, UINT32_C(0x0F)) &&
            vs_core_write(instance, UINT32_C(0xFFFFFE63), 1U, UINT32_C(0xA0)) &&
            vs_core_write(instance, UINT32_C(0xFFFFFE64), 1U, UINT32_C(0x0F)) &&
            vs_core_write(instance, UINT32_C(0xFFFFFE65), 1U, UINT32_C(0xA0)) &&
            vs_core_write(instance, UINT32_C(0xFFFFFE66), 1U, UINT32_C(0x0F)) &&
            vs_core_write(instance, UINT32_C(0xFFFFFE67), 1U, UINT32_C(0xA0)) &&
            vs_core_write(instance, UINT32_C(0xFFFFFE68), 1U, UINT32_C(0x0F)) &&
            vs_core_write(instance, UINT32_C(0xFFFFFE69), 1U, UINT32_C(0xA0)) &&
            vs_retail_discovery_get(instance, vcr_entries,
                                    VS_RETAIL_DISCOVERY_MAX, &vcr_count) &&
            vcr_count == 8U;
        for (vcr_index = 0U; discovery_ok && vcr_index < 8U; ++vcr_index) {
            discovery_ok =
                vcr_entries[vcr_index].address ==
                    UINT32_C(0xFFFFFE62) + (uint32_t)vcr_index &&
                vcr_entries[vcr_index].width == 1U &&
                vcr_entries[vcr_index].write == 1U;
        }
        discovery_ok = discovery_ok &&
            vs_core_read(instance, UINT32_C(0xFFFFFE62), 2U, &read_value) &&
            read_value == UINT32_C(0x0F20) &&
            vs_core_read(instance, UINT32_C(0xFFFFFE68), 2U, &read_value) &&
            read_value == UINT32_C(0x0F00);
        if (discovery_ok)
            checks[check_count++] = "discovery_vcr_byte_modelled";
        else
            passed = 0;
    }

    (void)printf("{\"status\":\"%s\",\"cases\":[", passed ? "pass" : "fail");
    for (index = 0U; index < check_count; ++index) {
        if (index != 0U) (void)putchar(',');
        (void)printf("\"%s\"", checks[index]);
    }
    (void)printf("]}\n");

    (void)vs_instance_destroy(&instance);
    return passed && fflush(stdout) == 0 && ferror(stdout) == 0 ? 0 : 1;
}

/* ---- Retail CD block self-test ---- */
#define PROBE_CD_CHECKS 192U

static int cd_read_word(vs_instance *instance, uint32_t address, uint32_t *out_value)
{
    uint32_t value = PROBE_SCU_SENTINEL;

    if (!vs_core_read(instance, address, 2U, &value)) return 0;
    *out_value = value;
    return 1;
}

static int cd_write_word(vs_instance *instance, uint32_t address, uint32_t value)
{
    return vs_core_write(instance, address, 2U, value);
}

/* A refused write must report the typed kind at the accessed address. */
static int cd_write_refused(vs_instance *instance, uint32_t address, size_t width,
                            uint32_t value, vs_guest_fault_kind expected)
{
    uint32_t fault_address = 0;

    if (vs_core_write(instance, address, width, value)) return 0;
    return vs_core_data_fault(instance, &fault_address) == expected &&
           fault_address == address;
}

/* A refused read must leave the caller's destination untouched. */
static int cd_read_refused(vs_instance *instance, uint32_t address, size_t width,
                           vs_guest_fault_kind expected)
{
    uint32_t value = PROBE_SCU_SENTINEL;
    uint32_t fault_address = 0;

    if (vs_core_read(instance, address, width, &value)) return 0;
    if (value != PROBE_SCU_SENTINEL) return 0;
    return vs_core_data_fault(instance, &fault_address) == expected &&
           fault_address == address;
}

static int cd_advance(vs_instance *instance, uint64_t ticks)
{
    vs_advance_result result;

    return vs_instance_advance(instance, ticks, &result) == VS_OK &&
           result.fault_kind == VS_GUEST_FAULT_NONE;
}

/* Latches CR1-CR4 through the guest path; the CR4 write triggers. */
static int cd_issue(vs_instance *instance, uint32_t cr1, uint32_t cr2,
                    uint32_t cr3, uint32_t cr4)
{
    return cd_write_word(instance, VS_CD_REG_BASE + VS_CD_CR1, cr1) &&
           cd_write_word(instance, VS_CD_REG_BASE + VS_CD_CR2, cr2) &&
           cd_write_word(instance, VS_CD_REG_BASE + VS_CD_CR3, cr3) &&
           cd_write_word(instance, VS_CD_REG_BASE + VS_CD_CR4, cr4);
}

/* Loads the interrupt image: LDC R0,SR at 0x100 (clears SR I and inhibits the
 * next instruction), NOP at 0x102, a BRA -2 loop at 0x104 with its NOP delay
 * slot, a BRA -2 handler at 0x200, and the vector 0x50 slot at 0x140 holding
 * 0x00000200. */
static int cd_load_interrupt_image(vs_instance *instance)
{
    uint8_t *image = calloc(1U, VS_RETAIL_BIOS_CAPACITY);
    int ok;

    if (image == NULL) return 0;
    image[2] = UINT8_C(0x01); /* PC 0x00000100 */
    image[4] = UINT8_C(0x06); /* SP 0x06002000 */
    image[6] = UINT8_C(0x20);
    image[0x100U] = UINT8_C(0x40);
    image[0x101U] = UINT8_C(0x0e);
    image[0x102U] = UINT8_C(0x00);
    image[0x103U] = UINT8_C(0x09);
    image[0x104U] = UINT8_C(0xaf);
    image[0x105U] = UINT8_C(0xfe);
    image[0x106U] = UINT8_C(0x00);
    image[0x107U] = UINT8_C(0x09);
    image[0x142U] = UINT8_C(0x02); /* vector 0x50 (0x140) = 0x00000200 */
    image[0x200U] = UINT8_C(0xaf);
    image[0x201U] = UINT8_C(0xfe);
    image[0x202U] = UINT8_C(0x00);
    image[0x203U] = UINT8_C(0x09);
    ok = vs_retail_load_bios(instance, image, VS_RETAIL_BIOS_CAPACITY) == VS_OK &&
         vs_retail_reset(instance) == VS_OK;
    free(image);
    return ok;
}

/* Issues a command from a clean reset and asserts its four response registers
 * and the command's HIRQ bits after the next-tick completion. */
static int cd_command_response(vs_instance *instance, uint32_t cr1, uint32_t cr2,
                               uint32_t cr3, uint32_t cr4, uint16_t expected_hirq,
                               uint32_t expected_cr1, uint32_t expected_cr2,
                               uint32_t expected_cr3, uint32_t expected_cr4)
{
    uint32_t value = 0U;

    if (vs_retail_reset(instance) != VS_OK) return 0;
    if (!cd_issue(instance, cr1, cr2, cr3, cr4)) return 0;
    if (!cd_advance(instance, 2U)) return 0;
    return cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR1, &value) &&
           value == expected_cr1 &&
           cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR2, &value) &&
           value == expected_cr2 &&
           cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR3, &value) &&
           value == expected_cr3 &&
           cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR4, &value) &&
           value == expected_cr4 &&
           cd_read_word(instance, VS_CD_REG_BASE + VS_CD_HIRQ, &value) &&
           (value & expected_hirq) == expected_hirq;
}

/* Issues a command from a clean reset and asserts a refused completion raises
 * the typed data-range fault at the CR4 register (the guest boundary is never
 * shown a refused command as accepted). The model-side contract (CR1-CR4
 * latched, CMOK restored, pending cleared) is checked by cd_model_refusal. */
static int cd_command_refused(vs_instance *instance, uint32_t cr1, uint32_t cr2,
                              uint32_t cr3, uint32_t cr4)
{
    vs_advance_result result;

    if (vs_retail_reset(instance) != VS_OK) return 0;
    if (!cd_issue(instance, cr1, cr2, cr3, cr4)) return 0;
    if (vs_instance_advance(instance, 2U, &result) != VS_OK) return 0;
    return result.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT &&
           result.fault_kind == VS_GUEST_FAULT_DATA_RANGE &&
           result.fault_address == VS_CD_REG_BASE + VS_CD_CR4;
}

/* Drives a stack model to the completion tick and returns its refusal code. */
static int cd_model_refusal(uint32_t cr1, uint32_t cr2, uint32_t cr3, uint32_t cr4,
                            uint8_t expected)
{
    vs_cd model = {0};
    uint32_t fault = 0;

    vs_cd_reset(&model);
    if (vs_cd_write(&model, VS_CD_REG_BASE + VS_CD_CR1, 2U, cr1, 0U, &fault) !=
            VS_GUEST_FAULT_NONE ||
        vs_cd_write(&model, VS_CD_REG_BASE + VS_CD_CR2, 2U, cr2, 0U, &fault) !=
            VS_GUEST_FAULT_NONE ||
        vs_cd_write(&model, VS_CD_REG_BASE + VS_CD_CR3, 2U, cr3, 0U, &fault) !=
            VS_GUEST_FAULT_NONE ||
        vs_cd_write(&model, VS_CD_REG_BASE + VS_CD_CR4, 2U, cr4, 0U, &fault) !=
            VS_GUEST_FAULT_NONE)
        return 0;
    if (vs_cd_tick(&model, 1U) != 2) return 0;
    return model.last_refusal == expected &&
           (model.hirq & VS_CD_HIRQ_CMOK) != 0U && model.pending == 0U &&
           model.cr[0] == (uint16_t)cr1 && model.cr[1] == (uint16_t)cr2 &&
           model.cr[2] == (uint16_t)cr3 && model.cr[3] == (uint16_t)cr4;
}

/* E0 followed by E1 on a stack model: satauth = 4 and CR2 = 4. */
static int cd_model_auth_sequence(void)
{
    vs_cd model = {0};
    uint32_t fault = 0;

    vs_cd_reset(&model);
    if (vs_cd_write(&model, VS_CD_REG_BASE + VS_CD_CR1, 2U, UINT32_C(0x00e0), 0U, &fault) !=
            VS_GUEST_FAULT_NONE ||
        vs_cd_write(&model, VS_CD_REG_BASE + VS_CD_CR2, 2U, 0U, 0U, &fault) !=
            VS_GUEST_FAULT_NONE ||
        vs_cd_write(&model, VS_CD_REG_BASE + VS_CD_CR3, 2U, 0U, 0U, &fault) !=
            VS_GUEST_FAULT_NONE ||
        vs_cd_write(&model, VS_CD_REG_BASE + VS_CD_CR4, 2U, 0U, 0U, &fault) !=
            VS_GUEST_FAULT_NONE)
        return 0;
    if (vs_cd_tick(&model, 1U) != 1 || model.satauth != UINT8_C(4)) return 0;
    if (vs_cd_write(&model, VS_CD_REG_BASE + VS_CD_CR1, 2U, UINT32_C(0x00e1), 0U, &fault) !=
            VS_GUEST_FAULT_NONE ||
        vs_cd_write(&model, VS_CD_REG_BASE + VS_CD_CR2, 2U, 0U, 0U, &fault) !=
            VS_GUEST_FAULT_NONE ||
        vs_cd_write(&model, VS_CD_REG_BASE + VS_CD_CR3, 2U, 0U, 0U, &fault) !=
            VS_GUEST_FAULT_NONE ||
        vs_cd_write(&model, VS_CD_REG_BASE + VS_CD_CR4, 2U, 0U, 0U, &fault) !=
            VS_GUEST_FAULT_NONE)
        return 0;
    if (vs_cd_tick(&model, 3U) != 1) return 0;
    return model.satauth == UINT8_C(4) && model.cr[1] == UINT16_C(0x0004);
}

/* ---- Host-supplied sector provider cases ---- */

/* A fake MODE1/2352 reader for the provider cases. FAD 150-165 returns a
 * synthetic sector with the 12-byte sync, mode byte 1 and 0x53 user bytes (the
 * optional first four user bytes prove big-endian assembly); FAD 200 is an
 * audio track; any other FAD is out of range. A null context is unavailable. */
typedef struct {
    const uint8_t *first_user;
    int non_mode1;
    unsigned calls;
} cd_fake_context;

static vs_cd_sector_status cd_fake_reader(void *context, uint32_t fad,
                                          uint8_t out[VS_CD_SECTOR_BYTES])
{
    cd_fake_context *fake = context;
    size_t index;

    if (fake == NULL) return VS_CD_SECTOR_UNAVAILABLE;
    ++fake->calls;
    if (fad == UINT32_C(200)) return VS_CD_SECTOR_AUDIO;
    if (fad < UINT32_C(150) || fad > UINT32_C(165)) return VS_CD_SECTOR_OUT_OF_RANGE;
    (void)memset(out, 0, VS_CD_SECTOR_BYTES);
    out[0] = UINT8_C(0x00);
    for (index = 1U; index <= 10U; ++index) out[index] = UINT8_C(0xff);
    out[11] = UINT8_C(0x00);
    out[15] = fake->non_mode1 ? UINT8_C(0x02) : UINT8_C(0x01);
    for (index = VS_CD_USER_OFFSET; index < VS_CD_USER_OFFSET + VS_CD_USER_BYTES; ++index)
        out[index] = UINT8_C(0x53);
    if (fake->first_user != NULL)
        (void)memcpy(out + VS_CD_USER_OFFSET, fake->first_user, 4U);
    return VS_CD_SECTOR_OK;
}

/* Latches CR1-CR4 on a stack model (no reset), then completes at tick 1. */
static int cd_model_issue(vs_cd *model, uint32_t cr1, uint32_t cr2,
                          uint32_t cr3, uint32_t cr4)
{
    uint32_t fault = 0U;

    return vs_cd_write(model, VS_CD_REG_BASE + VS_CD_CR1, 2U, cr1, 0U, &fault) ==
               VS_GUEST_FAULT_NONE &&
           vs_cd_write(model, VS_CD_REG_BASE + VS_CD_CR2, 2U, cr2, 0U, &fault) ==
               VS_GUEST_FAULT_NONE &&
           vs_cd_write(model, VS_CD_REG_BASE + VS_CD_CR3, 2U, cr3, 0U, &fault) ==
               VS_GUEST_FAULT_NONE &&
           vs_cd_write(model, VS_CD_REG_BASE + VS_CD_CR4, 2U, cr4, 0U, &fault) ==
               VS_GUEST_FAULT_NONE;
}

/* 0x06 End Data Transfer ends the staged transfer even when the guest passes a
 * non-zero CR4; it must not re-arm the count. */
static int cd_end_transfer_clears(void)
{
    vs_cd model = {0};

    vs_cd_reset(&model);
    model.data_remaining = UINT32_C(5);
    if (!cd_model_issue(&model, UINT32_C(0x0006), UINT32_C(0), UINT32_C(0),
                        UINT32_C(5)))
        return 0;
    if (vs_cd_tick(&model, 1U) != 1) return 0;
    return model.data_remaining == UINT32_C(0);
}

/* A 0x63 transfer staged at `fad` on a stack model with the fake source, then
 * a data-port longword read that must be a typed refusal leaving the FIFO and
 * the transfer counters unchanged. */
static int cd_provider_refusal(uint32_t fad, int non_mode1)
{
    vs_cd model = {0};
    cd_fake_context fake = {0};
    uint32_t value = PROBE_SCU_SENTINEL;
    uint32_t fault = 0U;

    vs_cd_reset(&model);
    model.source.read = cd_fake_reader;
    model.source.context = &fake;
    model.fad = fad;
    fake.non_mode1 = non_mode1;
    if (!cd_model_issue(&model, UINT32_C(0x0063), 0U, 0U, 1U)) return 0;
    if (vs_cd_tick(&model, 1U) != 1) return 0;
    if (model.data_fad != fad || model.data_remaining != 1U) return 0;
    if (vs_cd_read(&model, VS_CD_DATA_PORT_BASE, 4U, &value, &fault) !=
        VS_GUEST_FAULT_DATA_RANGE)
        return 0;
    return fault == VS_CD_DATA_PORT_BASE && value == PROBE_SCU_SENTINEL &&
           model.data_fad == fad && model.data_remaining == 1U &&
           model.fifo_offset == 0U && model.fifo_length == 0U &&
           fake.calls == 1U;
}

/* A missing source with a staged transfer is a typed refusal, and a null
 * reader context reports UNAVAILABLE. */
static int cd_provider_unavailable(void)
{
    vs_cd model = {0};
    uint8_t raw[VS_CD_SECTOR_BYTES];
    uint32_t value = PROBE_SCU_SENTINEL;
    uint32_t fault = 0U;

    vs_cd_reset(&model);
    model.fad = UINT32_C(150);
    model.data_fad = UINT32_C(150);
    model.data_remaining = 1U;
    if (vs_cd_read(&model, VS_CD_DATA_PORT_BASE, 4U, &value, &fault) !=
        VS_GUEST_FAULT_DATA_RANGE)
        return 0;
    return fault == VS_CD_DATA_PORT_BASE && value == PROBE_SCU_SENTINEL &&
           model.data_fad == UINT32_C(150) && model.data_remaining == 1U &&
           model.source_calls == 0U &&
           cd_fake_reader(NULL, UINT32_C(150), raw) == VS_CD_SECTOR_UNAVAILABLE;
}

/* A 0x63 transfer of one sector at FAD 150: the 2048 user bytes are served
 * across 512 longwords from the data port and the DTR, both aliases, in
 * big-endian order. */
static int cd_provider_mode1(vs_instance *instance, cd_fake_context *fake)
{
    static const uint8_t ordered[4] = {UINT8_C(0x01), UINT8_C(0x02),
                                       UINT8_C(0x03), UINT8_C(0x04)};
    static const uint32_t ports[4] = {
        VS_CD_DATA_PORT_BASE, VS_CD_REG_BASE,
        VS_CD_DATA_PORT_ALIAS, VS_CD_REG_ALIAS
    };
    uint32_t value = 0U;
    size_t index;

    fake->first_user = ordered;
    if (vs_retail_set_sector_source(instance, cd_fake_reader, fake) != VS_OK)
        return 0;
    if (vs_retail_reset(instance) != VS_OK) return 0;
    if (!cd_issue(instance, UINT32_C(0x0063), 0U, 0U, 1U)) return 0;
    if (!cd_advance(instance, 2U)) return 0;
    for (index = 0U; index < VS_CD_USER_BYTES / 4U; ++index) {
        const uint32_t expected = index == 0U ? UINT32_C(0x01020304) :
                                                  UINT32_C(0x53535353);
        if (!vs_core_read(instance, ports[index % 4U], 4U, &value) ||
            value != expected)
            return 0;
    }
    return fake->calls == 1U &&
           cd_read_refused(instance, VS_CD_DATA_PORT_BASE, 4U,
                           VS_GUEST_FAULT_DATA_RANGE);
}

/* 0x51 reports the staged transfer's available blocks when a source is
 * installed; the no-source case stays 0 (cd_command_0x51). */
static int cd_sector_number_available(vs_instance *instance, cd_fake_context *fake)
{
    uint32_t value = 0U;

    fake->first_user = NULL;
    fake->non_mode1 = 0;
    if (vs_retail_set_sector_source(instance, cd_fake_reader, fake) != VS_OK)
        return 0;
    if (vs_retail_reset(instance) != VS_OK) return 0;
    /* Stage a one-sector 0x63 transfer, then ask for the available blocks. */
    if (!cd_issue(instance, UINT32_C(0x0063), UINT32_C(0), UINT32_C(0),
                  UINT32_C(1)) ||
        !cd_advance(instance, 2U))
        return 0;
    if (!cd_issue(instance, UINT32_C(0x0051), UINT32_C(0), UINT32_C(0),
                  UINT32_C(0)) ||
        !cd_advance(instance, 2U))
        return 0;
    return cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR4, &value) &&
           value == UINT32_C(1);
}

/* A 0x02 with an installed 408-byte TOC serves 0x4100 first and all 204 words
 * in order; the odd, byte and longword info-port accesses refuse without
 * advancing the cursor. */
static int cd_toc_served(vs_instance *instance)
{
    uint8_t toc[VS_CD_TOC_BYTES];
    uint32_t value = 0U;
    size_t index;

    (void)memset(toc, 0xff, sizeof toc);
    toc[0] = UINT8_C(0x41);
    toc[1] = UINT8_C(0x00);
    toc[2] = UINT8_C(0x00);
    toc[3] = UINT8_C(0x96);
    if (vs_retail_set_toc(instance, toc, VS_CD_TOC_BYTES) != VS_OK) return 0;
    if (!cd_command_response(instance, UINT32_C(0x0002), 0U, 0U, 0U,
                             VS_CD_HIRQ_CMOK | VS_CD_HIRQ_DRDY,
                             UINT32_C(0x0100), UINT32_C(0x00cc),
                             UINT32_C(0x0000), UINT32_C(0x0000)))
        return 0;
    for (index = 0U; index < VS_CD_TOC_BYTES / 2U; ++index) {
        const uint32_t address =
            (index & 1U) != 0U ? VS_CD_INFO_PORT_ALIAS : VS_CD_INFO_PORT_BASE;
        const uint32_t expected =
            ((uint32_t)toc[index * 2U] << 8U) | (uint32_t)toc[index * 2U + 1U];
        if (!cd_read_word(instance, address, &value) || value != expected)
            return 0;
        if (index == 0U && value != UINT32_C(0x4100)) return 0;
    }
    if (!cd_command_response(instance, UINT32_C(0x0002), 0U, 0U, 0U,
                             VS_CD_HIRQ_CMOK | VS_CD_HIRQ_DRDY,
                             UINT32_C(0x0100), UINT32_C(0x00cc),
                             UINT32_C(0x0000), UINT32_C(0x0000)))
        return 0;
    if (!cd_read_word(instance, VS_CD_INFO_PORT_BASE, &value) ||
        value != UINT32_C(0x4100))
        return 0;
    return cd_read_refused(instance, VS_CD_INFO_PORT_BASE + 1U, 2U,
                           VS_GUEST_FAULT_DATA_RANGE) &&
           cd_read_refused(instance, VS_CD_INFO_PORT_BASE, 1U,
                           VS_GUEST_FAULT_DATA_RANGE) &&
           cd_read_refused(instance, VS_CD_INFO_PORT_BASE, 4U,
                           VS_GUEST_FAULT_DATA_RANGE) &&
           cd_read_word(instance, VS_CD_INFO_PORT_BASE, &value) &&
           value == (((uint32_t)toc[2] << 8U) | (uint32_t)toc[3]);
}

/* 0xE0 and 0xE1 fabricate the original-Saturn result without any source call. */
static int cd_auth_no_ring(vs_instance *instance, const cd_fake_context *fake)
{
    const unsigned before = fake->calls;

    if (vs_retail_reset(instance) != VS_OK) return 0;
    return cd_command_response(instance, UINT32_C(0x00e0), 0U, 0U, 0U,
                               VS_CD_HIRQ_CMOK | VS_CD_HIRQ_CSCT | VS_CD_HIRQ_EFLS,
                               UINT32_C(0x0100), UINT32_C(0x4101),
                               UINT32_C(0x0100), UINT32_C(0x0096)) &&
           cd_command_response(instance, UINT32_C(0x00e1), 0U, 0U, 0U,
                               VS_CD_HIRQ_CMOK, UINT32_C(0x0100),
                               UINT32_C(0x0004), UINT32_C(0x0000),
                               UINT32_C(0x0000)) &&
           fake->calls == before;
}

/* The boot measurement reads the 32-bit big-endian first-read address at IP
 * offset 0xF0, not a truncated 16-bit word. */
static int cd_boot_entry_pc(vs_instance *instance)
{
    probe_record record = {0};

    if (vs_retail_reset(instance) != VS_OK) return 0;
    /* "SEGA SEGASATURN " at 0x06002000 and a non-zero first-read address at
     * 0x060020F0, both big-endian. */
    if (!vs_core_write(instance, UINT32_C(0x06002000), 4U, UINT32_C(0x53454741)) ||
        !vs_core_write(instance, UINT32_C(0x06002004), 4U, UINT32_C(0x20534547)) ||
        !vs_core_write(instance, UINT32_C(0x06002008), 4U, UINT32_C(0x41534154)) ||
        !vs_core_write(instance, UINT32_C(0x0600200c), 4U, UINT32_C(0x55524e20)) ||
        !vs_core_write(instance, UINT32_C(0x060020f0), 4U, UINT32_C(0x06004000)))
        return 0;
    measure_cd_boot(instance, UINT32_C(0x106), &record);
    return record.cd_boot_fad == UINT32_C(150) &&
           record.cd_boot_valid == 1 &&
           record.cd_boot_load_pc == UINT32_C(0x06002000) &&
           record.cd_boot_entry_pc == UINT32_C(0x06004000);
}

/* ---- CD discovery cases ---- */

/* With discovery on, an unmodelled control offset is stubbed (read 0, write
 * ignored) and both accesses are appended to the cd list. */
static int cd_discovery_unmodelled_stubbed(vs_instance *instance)
{
    vs_retail_discovery_entry entries[VS_RETAIL_DISCOVERY_MAX];
    size_t count = 0U;
    uint32_t value = PROBE_SCU_SENTINEL;

    if (vs_retail_reset(instance) != VS_OK) return 0;
    vs_retail_discovery_enable(instance);
    return vs_core_read(instance, VS_CD_REG_BASE + UINT32_C(0x10), 2U, &value) &&
           value == UINT32_C(0) &&
           vs_core_write(instance, VS_CD_REG_BASE + UINT32_C(0x14), 2U,
                         UINT32_C(0x1234)) &&
           vs_retail_discovery_get_cd(instance, entries, VS_RETAIL_DISCOVERY_MAX,
                                      &count) &&
           count == 2U &&
           entries[0].address == VS_CD_REG_BASE + UINT32_C(0x10) &&
           entries[0].width == 2U && entries[0].write == 0U &&
           entries[1].address == VS_CD_REG_BASE + UINT32_C(0x14) &&
           entries[1].width == 2U && entries[1].write == 1U;
}

/* A modelled wrong-width read and a modelled read-only write stay typed
 * refusals under discovery and are still recorded. */
static int cd_discovery_modelled_refusal(vs_instance *instance)
{
    vs_retail_discovery_entry entries[VS_RETAIL_DISCOVERY_MAX];
    size_t count = 0U;

    if (vs_retail_reset(instance) != VS_OK) return 0;
    vs_retail_discovery_enable(instance);
    return cd_read_refused(instance, VS_CD_REG_BASE + VS_CD_HIRQ, 4U,
                           VS_GUEST_FAULT_DATA_RANGE) &&
           cd_write_refused(instance, VS_CD_DATA_PORT_BASE, 4U, UINT32_C(0),
                            VS_GUEST_FAULT_DATA_RANGE) &&
           vs_retail_discovery_get_cd(instance, entries, VS_RETAIL_DISCOVERY_MAX,
                                      &count) &&
           count == 2U &&
           entries[0].address == VS_CD_REG_BASE + VS_CD_HIRQ &&
           entries[0].width == 4U && entries[0].write == 0U &&
           entries[1].address == VS_CD_DATA_PORT_BASE &&
           entries[1].width == 4U && entries[1].write == 1U;
}

/* A CR4-triggered command appends exactly one cd_commands entry carrying the
 * command byte, CR1-CR4, status and refusal. */
static int cd_discovery_command_logged(vs_instance *instance)
{
    vs_retail_cd_command_entry entries[VS_RETAIL_DISCOVERY_MAX];
    size_t count = 0U;

    if (vs_retail_reset(instance) != VS_OK) return 0;
    vs_retail_discovery_enable(instance);
    if (!cd_issue(instance, UINT32_C(0x0001), UINT32_C(0), UINT32_C(0),
                  UINT32_C(0)))
        return 0;
    return vs_retail_discovery_get_cd_commands(
               instance, entries, VS_RETAIL_DISCOVERY_MAX, &count) &&
           count == 1U &&
           entries[0].command == UINT8_C(0x01) &&
           entries[0].cr[0] == UINT16_C(0x0001) &&
           entries[0].cr[1] == UINT16_C(0x0000) &&
           entries[0].cr[2] == UINT16_C(0x0000) &&
           entries[0].cr[3] == UINT16_C(0x0000) &&
           entries[0].status == (uint16_t)VS_CD_STATUS_PAUSE &&
           entries[0].refusal == (uint8_t)VS_CD_REFUSAL_NONE;
}

/* A command whose completion is a refusal is rewritten in the log with the
 * refusal code and raises the typed data-range fault at the CR4 register, so
 * discovery cannot show it as accepted. */
static int cd_discovery_completion_refusal(void)
{
    /* A fresh instance: an earlier case installs a TOC, and the installed TOC
     * and source survive a reset, so this needs a source-less machine. */
    vs_instance *instance = probe_authored_instance();
    vs_retail_cd_command_entry entries[VS_RETAIL_DISCOVERY_MAX];
    vs_advance_result result;
    size_t count = 0U;
    int ok;

    if (instance == NULL) return 0;
    if (vs_retail_reset(instance) != VS_OK) {
        (void)vs_instance_destroy(&instance);
        return 0;
    }
    vs_retail_discovery_enable(instance);
    /* 0x02 Get TOC with no installed TOC: accepted at issue, NO_SOURCE at
     * completion. */
    if (!cd_issue(instance, UINT32_C(0x0002), UINT32_C(0), UINT32_C(0),
                  UINT32_C(0))) {
        (void)vs_instance_destroy(&instance);
        return 0;
    }
    ok = vs_instance_advance(instance, 2U, &result) == VS_OK &&
         result.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT &&
         result.fault_kind == VS_GUEST_FAULT_DATA_RANGE &&
         result.fault_address == VS_CD_REG_BASE + VS_CD_CR4 &&
         vs_retail_discovery_get_cd_commands(
             instance, entries, VS_RETAIL_DISCOVERY_MAX, &count) &&
         count == 1U && entries[0].command == UINT8_C(0x0002) &&
         entries[0].refusal == (uint8_t)VS_CD_REFUSAL_NO_SOURCE &&
         entries[0].status == (uint16_t)VS_CD_STATUS_PAUSE;
    (void)vs_instance_destroy(&instance);
    return ok;
}

/* A local vs_onchip CD access list filled to 256 distinct tuples answers 1 for
 * an existing tuple and 0 for the 257th distinct one. */
static int cd_discovery_access_cap(void)
{
    vs_onchip model;
    uint32_t index;
    int filled = 1;

    vs_onchip_reset(&model);
    vs_onchip_discovery_enable(&model);
    for (index = 0U; index < VS_ONCHIP_DISCOVERY_MAX; ++index) {
        if (!vs_onchip_discovery_record_cd(&model, VS_CD_REG_BASE + index, 2U, 0,
                                           UINT32_C(0x100), UINT64_C(1)))
            filled = 0;
    }
    return filled && model.cd_discovery_count == VS_ONCHIP_DISCOVERY_MAX &&
           vs_onchip_discovery_record_cd(&model, VS_CD_REG_BASE, 2U, 0,
                                         UINT32_C(0x100), UINT64_C(2)) == 1 &&
           vs_onchip_discovery_record_cd(&model,
                                         VS_CD_REG_BASE + UINT32_C(0x1000), 2U, 0,
                                         UINT32_C(0x100), UINT64_C(3)) == 0;
}

/* The command log dedups a known tuple and refuses a new tuple on a full log
 * before the CR4 write latches, triggers or changes any register. */
static int cd_discovery_command_cap_no_latch(vs_instance *instance)
{
    vs_retail_cd_command_entry entries[VS_RETAIL_DISCOVERY_MAX];
    size_t count = 0U;
    uint32_t cr1_before = 0U, cr2_before = 0U, cr3_before = 0U;
    uint32_t cr4_before = 0U, hirq_before = 0U, value = 0U;
    uint32_t index;

    if (vs_retail_reset(instance) != VS_OK) return 0;
    vs_retail_discovery_enable(instance);

    /* Fill 256 distinct tuples with a known command (0x00 Get CD Status) and a
     * distinct CR1 high byte. An unknown opcode would now raise a typed
     * completion fault and stop the run, so it cannot fill the log. */
    for (index = 0U; index < VS_ONCHIP_DISCOVERY_MAX; ++index) {
        if (!cd_issue(instance, index << 8U, UINT32_C(0), UINT32_C(0),
                      UINT32_C(0)) ||
            !cd_advance(instance, 2U))
            return 0;
    }
    if (!vs_retail_discovery_get_cd_commands(
            instance, entries, VS_RETAIL_DISCOVERY_MAX, &count) ||
        count != VS_ONCHIP_DISCOVERY_MAX)
        return 0;

    /* Re-issuing a known tuple is accepted but deduplicated. */
    if (!cd_issue(instance, UINT32_C(0), UINT32_C(0), UINT32_C(0), UINT32_C(0)) ||
        !cd_advance(instance, 2U) ||
        !vs_retail_discovery_get_cd_commands(
            instance, entries, VS_RETAIL_DISCOVERY_MAX, &count) ||
        count != VS_ONCHIP_DISCOVERY_MAX)
        return 0;

    /* A new tuple on the full log is refused before the CR4 write latches. */
    if (!cd_write_word(instance, VS_CD_REG_BASE + VS_CD_CR1, UINT32_C(0)) ||
        !cd_write_word(instance, VS_CD_REG_BASE + VS_CD_CR2, UINT32_C(1)) ||
        !cd_write_word(instance, VS_CD_REG_BASE + VS_CD_CR3, UINT32_C(0)) ||
        !cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR1, &cr1_before) ||
        !cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR2, &cr2_before) ||
        !cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR3, &cr3_before) ||
        !cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR4, &cr4_before) ||
        !cd_read_word(instance, VS_CD_REG_BASE + VS_CD_HIRQ, &hirq_before))
        return 0;
    if (!cd_write_refused(instance, VS_CD_REG_BASE + VS_CD_CR4, 2U, UINT32_C(0),
                          VS_GUEST_FAULT_DATA_RANGE))
        return 0;
    if (!cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR1, &value) ||
        value != cr1_before ||
        !cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR2, &value) ||
        value != cr2_before ||
        !cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR3, &value) ||
        value != cr3_before ||
        !cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR4, &value) ||
        value != cr4_before ||
        !cd_read_word(instance, VS_CD_REG_BASE + VS_CD_HIRQ, &value) ||
        value != hirq_before)
        return 0;
    /* No pending completion: one tick changes no response register. */
    return cd_advance(instance, 1U) &&
           cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR4, &value) &&
           value == cr4_before &&
           cd_read_word(instance, VS_CD_REG_BASE + VS_CD_HIRQ, &value) &&
           value == hirq_before;
}

/* Proves the retail CD tracer end-to-end through the guest read/write path:
 * the documented reset registers, the CR4-triggered next-tick completion, the
 * HIRQ write mask, typed wrong-width refusals, the busy gate, and the SCU
 * external input 16 raise on an unmasked HIRQ bit (including a completion that
 * landed while the source was masked at the SCU). */
static int cd_self_test(void)
{
    const char *checks[PROBE_CD_CHECKS];
    size_t check_count = 0U;
    vs_instance *instance = probe_authored_instance();
    vs_cpu_state state = {0};
    cd_fake_context fake = {0};
    uint32_t value = 0U;
    int passed = 1;
    size_t index;
    int ok;

    if (instance == NULL) {
        (void)fprintf(stderr, "virtuasaturn-probe: could not create the authored retail instance\n");
        return 1;
    }

    /* Reset register values; CR1-CR4 read back "CDBLOCK". */
    ok = vs_retail_reset(instance) == VS_OK &&
         cd_read_word(instance, VS_CD_REG_BASE + VS_CD_HIRQ, &value) &&
         value == UINT32_C(0x0bc1) &&
         cd_read_word(instance, VS_CD_REG_BASE + VS_CD_HIRQMASK, &value) &&
         value == UINT32_C(0x0000) &&
         cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR1, &value) &&
         value == UINT32_C(0x0043) &&
         cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR2, &value) &&
         value == UINT32_C(0x4442) &&
         cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR3, &value) &&
         value == UINT32_C(0x4c4f) &&
         cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR4, &value) &&
         value == UINT32_C(0x434b);
    if (ok)
        checks[check_count++] = "cd_register_reset";
    else
        passed = 0;

    /* A 16-bit HIRQ write stores hirq & value, so writing 0 clears a bit. */
    ok = cd_write_word(instance, VS_CD_REG_BASE + VS_CD_HIRQ, UINT32_C(0x0001)) &&
         cd_read_word(instance, VS_CD_REG_BASE + VS_CD_HIRQ, &value) &&
         value == UINT32_C(0x0001) &&
         cd_write_word(instance, VS_CD_REG_BASE + VS_CD_HIRQ, UINT32_C(0x0000)) &&
         cd_read_word(instance, VS_CD_REG_BASE + VS_CD_HIRQ, &value) &&
         value == UINT32_C(0x0000);
    if (ok)
        checks[check_count++] = "cd_hirq_write";
    else
        passed = 0;

    /* A byte or longword access to HIRQ or CR1-CR4 is a typed refusal that
     * leaves state and destination unchanged. */
    (void)vs_retail_reset(instance);
    ok = cd_read_refused(instance, VS_CD_REG_BASE + VS_CD_HIRQ, 1U,
                         VS_GUEST_FAULT_DATA_RANGE) &&
         cd_read_refused(instance, VS_CD_REG_BASE + VS_CD_HIRQ, 4U,
                         VS_GUEST_FAULT_DATA_RANGE) &&
         cd_write_refused(instance, VS_CD_REG_BASE + VS_CD_HIRQ, 1U, UINT32_C(0),
                          VS_GUEST_FAULT_DATA_RANGE) &&
         cd_write_refused(instance, VS_CD_REG_BASE + VS_CD_HIRQ, 4U, UINT32_C(0),
                          VS_GUEST_FAULT_DATA_RANGE) &&
         cd_read_refused(instance, VS_CD_REG_BASE + VS_CD_CR1, 1U,
                         VS_GUEST_FAULT_DATA_RANGE) &&
         cd_read_refused(instance, VS_CD_REG_BASE + VS_CD_CR1, 4U,
                         VS_GUEST_FAULT_DATA_RANGE) &&
         cd_write_refused(instance, VS_CD_REG_BASE + VS_CD_CR1, 1U, UINT32_C(0),
                          VS_GUEST_FAULT_DATA_RANGE) &&
         cd_write_refused(instance, VS_CD_REG_BASE + VS_CD_CR1, 4U, UINT32_C(0),
                          VS_GUEST_FAULT_DATA_RANGE) &&
         cd_read_word(instance, VS_CD_REG_BASE + VS_CD_HIRQ, &value) &&
         value == UINT32_C(0x0bc1) &&
         cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR1, &value) &&
         value == UINT32_C(0x0043);
    if (ok)
        checks[check_count++] = "cd_wrong_width_refused";
    else
        passed = 0;

    /* Only CR4 triggers: CR1-CR3 latch and do not complete a command. */
    (void)vs_retail_reset(instance);
    ok = cd_write_word(instance, VS_CD_REG_BASE + VS_CD_CR1, UINT32_C(0x0001)) &&
         cd_write_word(instance, VS_CD_REG_BASE + VS_CD_CR2, UINT32_C(0x0000)) &&
         cd_write_word(instance, VS_CD_REG_BASE + VS_CD_CR3, UINT32_C(0x0000)) &&
         cd_advance(instance, 2U) &&
         cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR2, &value) &&
         value == UINT32_C(0x0000) &&
         cd_read_word(instance, VS_CD_REG_BASE + VS_CD_HIRQ, &value) &&
         (value & VS_CD_HIRQ_CMOK) != 0U;
    if (ok)
        checks[check_count++] = "cd_cr4_trigger";
    else
        passed = 0;

    /* 0x01 completes at the top of the next tick: CR2 = 0x0201, CR4 = 0x0400,
     * HIRQ CMOK set. The issue tick alone does not complete it. */
    (void)vs_retail_reset(instance);
    ok = cd_issue(instance, UINT32_C(0x0001), UINT32_C(0), UINT32_C(0),
                  UINT32_C(0)) &&
         cd_advance(instance, 1U) &&
         cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR2, &value) &&
         value == UINT32_C(0x0000) &&
         cd_advance(instance, 1U) &&
         cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR1, &value) &&
         value == UINT32_C(0x0100) &&
         cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR2, &value) &&
         value == UINT32_C(0x0201) &&
         cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR3, &value) &&
         value == UINT32_C(0x0000) &&
         cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR4, &value) &&
         value == UINT32_C(0x0400) &&
         cd_read_word(instance, VS_CD_REG_BASE + VS_CD_HIRQ, &value) &&
         (value & VS_CD_HIRQ_CMOK) != 0U;
    if (ok)
        checks[check_count++] = "cd_command_0x01";
    else
        passed = 0;

    /* ---- The ordered 15-command subset ---- */
    ok = cd_command_response(instance, UINT32_C(0x0000), 0U, 0U, 0U,
                             VS_CD_HIRQ_CMOK, UINT32_C(0x0100), UINT32_C(0x4101),
                             UINT32_C(0x0100), UINT32_C(0x0096));
    if (ok)
        checks[check_count++] = "cd_command_0x00";
    else
        passed = 0;

    /* 0x02 Get TOC: no TOC source in this plan, so a NO_SOURCE refusal. */
    ok = cd_command_refused(instance, UINT32_C(0x0002), 0U, 0U, 0U) &&
         cd_model_refusal(UINT32_C(0x0002), 0U, 0U, 0U, VS_CD_REFUSAL_NO_SOURCE);
    if (ok)
        checks[check_count++] = "cd_command_0x02";
    else
        passed = 0;

    /* 0x03 Get Session Info: session 1 (CR1 high byte) returns LBA 150. */
    ok = cd_command_response(instance, UINT32_C(0x0103), 0U, 0U, 0U,
                             VS_CD_HIRQ_CMOK, UINT32_C(0x0100), UINT32_C(0x0000),
                             UINT32_C(0x0100), UINT32_C(0x0096));
    if (ok)
        checks[check_count++] = "cd_command_0x03";
    else
        passed = 0;

    ok = cd_command_response(instance, UINT32_C(0x0004), 0U, 0U, 0U,
                             VS_CD_HIRQ_CMOK | VS_CD_HIRQ_ESEL | VS_CD_HIRQ_EFLS |
                                 VS_CD_HIRQ_ECPY | VS_CD_HIRQ_EHST,
                             UINT32_C(0x0100), UINT32_C(0x4101),
                             UINT32_C(0x0100), UINT32_C(0x0096));
    if (ok)
        checks[check_count++] = "cd_command_0x04";
    else
        passed = 0;

    ok = cd_command_response(instance, UINT32_C(0x0006), 0U, 0U, 0U,
                             VS_CD_HIRQ_CMOK | VS_CD_HIRQ_EHST,
                             UINT32_C(0x0100), UINT32_C(0x0000),
                             UINT32_C(0x0000), UINT32_C(0x0000));
    if (ok)
        checks[check_count++] = "cd_command_0x06";
    else
        passed = 0;

    if (cd_end_transfer_clears())
        checks[check_count++] = "cd_end_transfer_clears";
    else
        passed = 0;

    /* 0x10 Play: the start FAD is CR1 high byte + CR2 (FAD 150), status moves
     * to PLAY, so CR1 = 0x0300. */
    ok = cd_command_response(instance, UINT32_C(0x0010), UINT32_C(150), 0U, 0U,
                             VS_CD_HIRQ_CMOK, UINT32_C(0x0300), UINT32_C(0x4101),
                             UINT32_C(0x0100), UINT32_C(0x0096));
    if (ok)
        checks[check_count++] = "cd_command_0x10";
    else
        passed = 0;

    ok = cd_command_response(instance, UINT32_C(0x0030), 0U, 0U, 0U,
                             VS_CD_HIRQ_CMOK | VS_CD_HIRQ_ESEL,
                             UINT32_C(0x0100), UINT32_C(0x4101),
                             UINT32_C(0x0100), UINT32_C(0x0096));
    if (ok)
        checks[check_count++] = "cd_command_0x30";
    else
        passed = 0;

    ok = cd_command_response(instance, UINT32_C(0x0048), 0U, 0U, 0U,
                             VS_CD_HIRQ_CMOK | VS_CD_HIRQ_ESEL,
                             UINT32_C(0x0100), UINT32_C(0x4101),
                             UINT32_C(0x0100), UINT32_C(0x0096));
    if (ok)
        checks[check_count++] = "cd_command_0x48";
    else
        passed = 0;

    ok = cd_command_response(instance, UINT32_C(0x0051), 0U, 0U, 0U,
                             VS_CD_HIRQ_CMOK, UINT32_C(0x0100), UINT32_C(0x0000),
                             UINT32_C(0x0000), UINT32_C(0x0000));
    if (ok)
        checks[check_count++] = "cd_command_0x51";
    else
        passed = 0;

    /* 0x63 Get/Delete Sector: no sector source in this plan, so NO_SOURCE. */
    ok = cd_command_refused(instance, UINT32_C(0x0063), 0U, 0U, 0U) &&
         cd_model_refusal(UINT32_C(0x0063), 0U, 0U, 0U, VS_CD_REFUSAL_NO_SOURCE);
    if (ok)
        checks[check_count++] = "cd_command_0x63";
    else
        passed = 0;

    ok = cd_command_response(instance, UINT32_C(0x0067), 0U, 0U, 0U,
                             VS_CD_HIRQ_CMOK, UINT32_C(0x0100), UINT32_C(0x0000),
                             UINT32_C(0x0000), UINT32_C(0x0000));
    if (ok)
        checks[check_count++] = "cd_command_0x67";
    else
        passed = 0;

    ok = cd_command_response(instance, UINT32_C(0x0075), 0U, 0U, 0U,
                             VS_CD_HIRQ_CMOK | VS_CD_HIRQ_EFLS,
                             UINT32_C(0x0100), UINT32_C(0x4101),
                             UINT32_C(0x0100), UINT32_C(0x0096));
    if (ok)
        checks[check_count++] = "cd_command_0x75";
    else
        passed = 0;

    ok = cd_command_response(instance, UINT32_C(0x00e0), 0U, 0U, 0U,
                             VS_CD_HIRQ_CMOK | VS_CD_HIRQ_CSCT | VS_CD_HIRQ_EFLS,
                             UINT32_C(0x0100), UINT32_C(0x4101),
                             UINT32_C(0x0100), UINT32_C(0x0096));
    if (ok)
        checks[check_count++] = "cd_command_0xe0";
    else
        passed = 0;

    ok = cd_command_response(instance, UINT32_C(0x00e1), 0U, 0U, 0U,
                             VS_CD_HIRQ_CMOK, UINT32_C(0x0100), UINT32_C(0x0004),
                             UINT32_C(0x0000), UINT32_C(0x0000));
    if (ok)
        checks[check_count++] = "cd_command_0xe1";
    else
        passed = 0;

    /* 0xE0 then 0xE1 fabricate the original-Saturn result (satauth = 4,
     * CR2 = 4) without any sector source. */
    if (cd_model_auth_sequence())
        checks[check_count++] = "cd_auth_sequence";
    else
        passed = 0;

    /* An unknown opcode leaves CR1-CR4 unchanged and restores CMOK. */
    ok = cd_command_refused(instance, UINT32_C(0x0099), UINT32_C(0x1234),
                            UINT32_C(0x5678), UINT32_C(0x9abc)) &&
         cd_model_refusal(UINT32_C(0x0099), UINT32_C(0x1234), UINT32_C(0x5678),
                          UINT32_C(0x9abc), VS_CD_REFUSAL_UNKNOWN_COMMAND);
    if (ok)
        checks[check_count++] = "cd_command_unknown";
    else
        passed = 0;

    /* A CR2 low = 1 MPEG request to E0/E1 is a typed refusal. */
    ok = cd_command_refused(instance, UINT32_C(0x00e0), UINT32_C(0x0001), 0U, 0U) &&
         cd_command_refused(instance, UINT32_C(0x00e1), UINT32_C(0x0001), 0U, 0U) &&
         cd_model_refusal(UINT32_C(0x00e0), UINT32_C(0x0001), 0U, 0U,
                          VS_CD_REFUSAL_UNMODELLED);
    if (ok)
        checks[check_count++] = "cd_command_mpeg_refused";
    else
        passed = 0;

    /* A byte or longword access to every control register is a typed refusal
     * that leaves state unchanged. */
    {
        static const uint32_t registers[] = {
            VS_CD_HIRQ, VS_CD_HIRQMASK, VS_CD_CR1, VS_CD_CR2, VS_CD_CR3, VS_CD_CR4
        };
        int widths_ok = vs_retail_reset(instance) == VS_OK;

        for (index = 0U;
             widths_ok && index < sizeof registers / sizeof registers[0]; ++index) {
            widths_ok =
                cd_read_refused(instance, VS_CD_REG_BASE + registers[index], 1U,
                                VS_GUEST_FAULT_DATA_RANGE) &&
                cd_read_refused(instance, VS_CD_REG_BASE + registers[index], 4U,
                                VS_GUEST_FAULT_DATA_RANGE) &&
                cd_write_refused(instance, VS_CD_REG_BASE + registers[index], 1U,
                                 UINT32_C(0), VS_GUEST_FAULT_DATA_RANGE) &&
                cd_write_refused(instance, VS_CD_REG_BASE + registers[index], 4U,
                                 UINT32_C(0), VS_GUEST_FAULT_DATA_RANGE);
        }
        widths_ok = widths_ok &&
            cd_read_word(instance, VS_CD_REG_BASE + VS_CD_HIRQ, &value) &&
            value == UINT32_C(0x0bc1) &&
            cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR1, &value) &&
            value == UINT32_C(0x0043);
        if (widths_ok)
            checks[check_count++] = "cd_wrong_width_all_registers";
        else
            passed = 0;
    }

    /* A command issued while another is in flight is a typed busy refusal that
     * changes no response register; the accepted command still completes. */
    (void)vs_retail_reset(instance);
    ok = cd_write_word(instance, VS_CD_REG_BASE + VS_CD_HIRQ, UINT32_C(0x0001)) &&
         cd_issue(instance, UINT32_C(0x0001), UINT32_C(0), UINT32_C(0),
                  UINT32_C(0)) &&
         cd_write_refused(instance, VS_CD_REG_BASE + VS_CD_CR4, 2U, UINT32_C(0),
                          VS_GUEST_FAULT_DATA_RANGE) &&
         cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR2, &value) &&
         value == UINT32_C(0x0000) &&
         cd_advance(instance, 2U) &&
         cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR2, &value) &&
         value == UINT32_C(0x0201);
    if (ok)
        checks[check_count++] = "cd_busy_refused";
    else
        passed = 0;

    /* CMOK is the guest acknowledge bit, not the busy gate: completing a
     * command, writing HIRQ 0 to clear CMOK, then issuing a second command must
     * still complete. A CMOK-keyed gate would wedge the engine after the first
     * acknowledgement. */
    (void)vs_retail_reset(instance);
    ok = cd_issue(instance, UINT32_C(0x0001), UINT32_C(0), UINT32_C(0),
                  UINT32_C(0)) &&
         cd_advance(instance, 2U) &&
         cd_read_word(instance, VS_CD_REG_BASE + VS_CD_HIRQ, &value) &&
         (value & VS_CD_HIRQ_CMOK) != 0U &&
         cd_write_word(instance, VS_CD_REG_BASE + VS_CD_HIRQ, UINT32_C(0x0000)) &&
         cd_read_word(instance, VS_CD_REG_BASE + VS_CD_HIRQ, &value) &&
         (value & VS_CD_HIRQ_CMOK) == 0U &&
         cd_issue(instance, UINT32_C(0x0001), UINT32_C(0), UINT32_C(0),
                  UINT32_C(0)) &&
         cd_advance(instance, 2U) &&
         cd_read_word(instance, VS_CD_REG_BASE + VS_CD_CR2, &value) &&
         value == UINT32_C(0x0201) &&
         cd_read_word(instance, VS_CD_REG_BASE + VS_CD_HIRQ, &value) &&
         (value & VS_CD_HIRQ_CMOK) != 0U;
    if (ok)
        checks[check_count++] = "cd_cmok_clear_reissue";
    else
        passed = 0;

    /* An unmasked HIRQ bit raises SCU external input 16 (vector 0x50, level 7)
     * and enters the handler on the completion tick with 0x104 stacked. */
    ok = cd_load_interrupt_image(instance) && cd_advance(instance, 1U) &&
         cd_write_word(instance, VS_CD_REG_BASE + VS_CD_HIRQ, UINT32_C(0x0001)) &&
         vs_core_write(instance, VS_SCU_REG_BASE + VS_SCU_IMS, 4U,
                       UINT32_C(0x00003f7f)) &&
         cd_write_word(instance, VS_CD_REG_BASE + VS_CD_HIRQMASK, UINT32_C(0x0000)) &&
         cd_issue(instance, UINT32_C(0x0001), UINT32_C(0), UINT32_C(0),
                  UINT32_C(0)) &&
         cd_write_word(instance, VS_CD_REG_BASE + VS_CD_HIRQMASK, UINT32_C(0x0001)) &&
         cd_advance(instance, 2U) &&
         vs_retail_cpu_state_get(instance, &state) == VS_OK &&
         state.pc == UINT32_C(0x200) &&
         (state.sr & UINT32_C(0xf0)) == UINT32_C(0x70) &&
         vs_core_read(instance, UINT32_C(0x06001ff8), 4U, &value) &&
         value == UINT32_C(0x104);
    if (ok)
        checks[check_count++] = "cd_interrupt_input16";
    else
        passed = 0;

    /* A completion that landed while IMS bit 15 masked the source stays
     * pending and is delivered on the first tick after the guest unmasks it. */
    ok = cd_load_interrupt_image(instance) &&
         cd_write_word(instance, VS_CD_REG_BASE + VS_CD_HIRQ, UINT32_C(0x0001)) &&
         cd_write_word(instance, VS_CD_REG_BASE + VS_CD_HIRQMASK, UINT32_C(0x0000)) &&
         vs_core_write(instance, VS_SCU_REG_BASE + VS_SCU_IMS, 4U,
                       UINT32_C(0x0000bfff)) &&
         cd_advance(instance, 2U) &&
         cd_issue(instance, UINT32_C(0x0001), UINT32_C(0), UINT32_C(0),
                  UINT32_C(0)) &&
         cd_write_word(instance, VS_CD_REG_BASE + VS_CD_HIRQMASK, UINT32_C(0x0001)) &&
         cd_advance(instance, 2U) &&
         vs_core_read(instance, VS_SCU_REG_BASE + VS_SCU_IST, 4U, &value) &&
         (value & (UINT32_C(1) << 16U)) != 0U &&
         vs_retail_cpu_state_get(instance, &state) == VS_OK &&
         state.pc == UINT32_C(0x104) &&
         vs_core_write(instance, VS_SCU_REG_BASE + VS_SCU_IMS, 4U,
                       UINT32_C(0x00003f7f)) &&
         cd_advance(instance, 1U) &&
         vs_retail_cpu_state_get(instance, &state) == VS_OK &&
         state.pc == UINT32_C(0x200) &&
         (state.sr & UINT32_C(0xf0)) == UINT32_C(0x70) &&
         vs_core_read(instance, UINT32_C(0x06001ff8), 4U, &value) &&
         value == UINT32_C(0x104) &&
         vs_core_read(instance, VS_SCU_REG_BASE + VS_SCU_IST, 4U, &value) &&
         (value & (UINT32_C(1) << 16U)) == 0U;
    if (ok)
        checks[check_count++] = "cd_interrupt_unmask_after_completion";
    else
        passed = 0;

    /* ---- Host-supplied sector provider and TOC ---- */

    /* A 0x63 transfer of one sector at FAD 150 serves the 2048 user bytes from
     * raw offset 16 in big-endian order across 512 longwords. */
    if (cd_provider_mode1(instance, &fake))
        checks[check_count++] = "cd_provider_mode1";
    else
        passed = 0;

    if (cd_sector_number_available(instance, &fake))
        checks[check_count++] = "cd_sector_number_available";
    else
        passed = 0;

    if (cd_provider_refusal(UINT32_C(200), 0))
        checks[check_count++] = "cd_provider_audio_refused";
    else
        passed = 0;

    if (cd_provider_refusal(UINT32_C(166), 0))
        checks[check_count++] = "cd_provider_out_of_range";
    else
        passed = 0;

    if (cd_provider_unavailable())
        checks[check_count++] = "cd_provider_unavailable";
    else
        passed = 0;

    if (cd_provider_refusal(UINT32_C(150), 1))
        checks[check_count++] = "cd_provider_non_mode1";
    else
        passed = 0;

    if (cd_toc_served(instance))
        checks[check_count++] = "cd_toc_served";
    else
        passed = 0;

    if (cd_auth_no_ring(instance, &fake))
        checks[check_count++] = "cd_auth_no_ring";
    else
        passed = 0;

    if (cd_boot_entry_pc(instance))
        checks[check_count++] = "cd_boot_entry_pc";
    else
        passed = 0;

    /* ---- Discovery cases ---- */

    if (cd_discovery_unmodelled_stubbed(instance))
        checks[check_count++] = "discovery_cd_unmodelled_stubbed";
    else
        passed = 0;

    if (cd_discovery_modelled_refusal(instance))
        checks[check_count++] = "discovery_cd_modelled_refusal";
    else
        passed = 0;

    if (cd_discovery_command_logged(instance))
        checks[check_count++] = "discovery_cd_command_logged";
    else
        passed = 0;

    if (cd_discovery_completion_refusal())
        checks[check_count++] = "discovery_cd_completion_refusal";
    else
        passed = 0;

    if (cd_discovery_access_cap())
        checks[check_count++] = "discovery_cd_access_cap_256";
    else
        passed = 0;

    if (cd_discovery_command_cap_no_latch(instance))
        checks[check_count++] = "discovery_cd_command_cap_no_latch";
    else
        passed = 0;

    (void)printf("{\"status\":\"%s\",\"cases\":[", passed ? "pass" : "fail");
    for (index = 0U; index < check_count; ++index) {
        if (index != 0U) (void)putchar(',');
        (void)printf("\"%s\"", checks[index]);
    }
    (void)printf("]}\n");

    (void)vs_instance_destroy(&instance);
    return passed && fflush(stdout) == 0 && ferror(stdout) == 0 ? 0 : 1;
}

int main(int argc, char **argv)
{
    if (argc < 2) return usage_error();
    if (argc == 2 && strcmp(argv[1], "--map-self-test") == 0) return map_self_test();
    if (argc == 2 && strcmp(argv[1], "--stage-self-test") == 0) return stage_self_test();
    if (argc == 2 && strcmp(argv[1], "--on-chip-self-test") == 0) return onchip_self_test();
    if (argc == 2 && strcmp(argv[1], "--scu-self-test") == 0) return scu_self_test();
    if (argc == 2 && strcmp(argv[1], "--vdp2-self-test") == 0) return vdp2_self_test();
    if (argc == 2 && strcmp(argv[1], "--smpc-self-test") == 0) return smpc_self_test();
    if (argc == 2 && strcmp(argv[1], "--cd-self-test") == 0) return cd_self_test();
    return probe_main(argc - 1, argv + 1);
}
