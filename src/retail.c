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

#include "retail_probe.h"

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

const char *retail_stage_name(vs_retail_stage stage)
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
                           "],\"cd_boot\":{\"fad\":%" PRIu32 ",\"valid\":%s,\"load_pc\":%"
                           PRIu32 ",\"entry_pc\":%" PRIu32 ",", record->cd_boot_fad,
                           record->cd_boot_valid != 0 ? "true" : "false",
                           record->cd_boot_load_pc, record->cd_boot_entry_pc) &&
             (record->cd_command_count > 0U
                  ? append_format(buffer, PROBE_RECORD_CAPACITY, &length,
                                  "\"first_command\":%" PRIu8 ",\"first_command_tick\":%" PRIu64
                                  "}", record->cd_boot_first_command,
                                  record->cd_boot_first_command_tick)
                  : append_text(buffer, PROBE_RECORD_CAPACITY, &length,
                                "\"first_command\":null,\"first_command_tick\":null}")) &&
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
                  : append_text(buffer, PROBE_RECORD_CAPACITY, &length, ",\"first_game_owned_frame\":null"));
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
 * the entry PC is the full longword. The progress observations derive from the
 * already-populated command log and frame samples. */
void measure_cd_boot(vs_instance *instance, uint32_t stop_pc,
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
    record->cd_boot_first_command = UINT8_C(0);
    record->cd_boot_first_command_tick = UINT64_C(0);
    record->first_game_owned_frame_valid = 0;
    record->first_game_owned_frame = UINT64_C(0);

    /* Null until a command is logged. */
    if (record->cd_command_count > 0U) {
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

    /* Game-owned only after the boot sector validates: the first frame whose
     * alias-masked PC is in WorkRAM high (mask/range mirror reference.py:66-68).
     * The value is a frame index, never a PC. */
    if (record->cd_boot_valid != 0) {
        size_t sample;

        for (sample = 0U; sample < record->frame_sample_count; ++sample) {
            const uint32_t masked = record->frame_samples[sample].pc &
                                    UINT32_C(0x1FFFFFFF);

            if (masked >= UINT32_C(0x06000000) && masked <= UINT32_C(0x060FFFFF)) {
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
