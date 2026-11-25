#define _POSIX_C_SOURCE 200809L
#if defined(__APPLE__)
#define _DARWIN_C_SOURCE
#endif
/* Compact public-only audio qualification (Phase 18 D-08): profile-5 stream metadata, the four
 * drain/advance refusals, frames == floor(ticks/512) on regular and irregular partitions, and the
 * audible four-cell fork run once on the Phase 17 schedule. Partition byte equality is a prefix
 * through the step-03 checkpoint (first cue window); full-schedule invariance stays with
 * original_audio_game_contract. Controls: --wrong-metadata, --wrong-sample, --withheld-input,
 * --no-drain, each a distinct detail and no PCM. The literal tables below were
 * generated once from tests/fixtures/audio-four-cell-game/expected-vectors.json and the manifest's
 * observed onsets; qualification_evidence_contract.py (test_audio_consumer_literal_drift) keeps
 * them equal. Fixture rights and provenance stay in the manifest. libc and POSIX only. */
#include <virtuasaturn/core.h>
#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define SCHEDULE_START UINT64_C(1048576)
#define SCHEDULE_STEP UINT64_C(262144)
#define SCHEDULE_END UINT64_C(5242880)
#define STEPS 16U
#define CHECKPOINTS 17U
#define CUE_WINDOWS 5U
#define ONSET_BOUND 16U
#define TICKS_PER_FRAME UINT64_C(512)
#define WINDOW_FRAMES (SCHEDULE_STEP / TICKS_PER_FRAME)
#define TOTAL_FRAMES (SCHEDULE_END / TICKS_PER_FRAME)
#define PREFIX_STEP 3U /* the step-03 checkpoint tick 1835008 closes the first cue window (step 2) */
#define PREFIX_END (SCHEDULE_START + PREFIX_STEP * SCHEDULE_STEP)
#define PREFIX_FRAMES (PREFIX_END / TICKS_PER_FRAME)
#define FIFO_ADVANCES 32U /* undrained 4096-tick advances that fill the 256-frame FIFO */
#define NONZERO_FRAMES 544U
#define PEAK 16256U
#define CALL_TICKS UINT64_C(4096)
#define DRAIN_FRAMES 256U
#define IMAGE_CAP 65536U
#define SEMANTIC_BASE UINT32_C(0x06020400)
#define CUE_BASE UINT32_C(0x06020420)
#define CHECK(c, s) do { if (!(c)) { failure = (s); return 0; } } while (0)

static const uint32_t schedule_buttons[16] = {32, 4, 32, 0, 32, 8, 0, 40, 0, 8, 32, 0, 32, 16, 4, 32};
/* {window_step, cue_id, onset}: cue ids 1 collect, 2 win, 3 replay; onsets are the manifest's
 * observed frames from the window start to the cue's first nonzero frame (bound 16). */
static const uint32_t cue_windows[5][3] = {
    {2, 1, 4}, {7, 1, 4}, {10, 2, 0}, {13, 3, 5}, {15, 1, 2}};
static const uint32_t checkpoint_words[17][7] = {
    {1448298311, 1, 1, 0, 0, 0, 0},
    {1448298311, 1, 1, 0, 0, 0, 32},
    {1448298311, 1, 0, 0, 0, 0, 4},
    {1448298311, 1, 0, 1, 1, 0, 32},
    {1448298311, 1, 0, 1, 1, 0, 0},
    {1448298311, 1, 0, 1, 1, 0, 32},
    {1448298311, 1, 1, 1, 1, 0, 8},
    {1448298311, 1, 1, 1, 1, 0, 0},
    {1448298311, 1, 2, 5, 2, 0, 40},
    {1448298311, 1, 2, 5, 2, 0, 0},
    {1448298311, 1, 3, 5, 2, 0, 8},
    {1448298311, 1, 3, 13, 3, 1, 32},
    {1448298311, 1, 3, 13, 3, 1, 0},
    {1448298311, 1, 3, 13, 3, 1, 32},
    {1448298311, 1, 1, 0, 0, 0, 16},
    {1448298311, 1, 0, 0, 0, 0, 4},
    {1448298311, 1, 0, 1, 1, 0, 32}};
static const uint32_t checkpoint_cue_words[17][3] = {
    {1448298305, 0, 0}, {1448298305, 0, 0}, {1448298305, 0, 0}, {1448298305, 1, 1}, {1448298305, 1, 1}, {1448298305, 1, 1},
    {1448298305, 1, 1}, {1448298305, 1, 1}, {1448298305, 2, 1}, {1448298305, 2, 1}, {1448298305, 2, 1}, {1448298305, 3, 2},
    {1448298305, 3, 2}, {1448298305, 3, 2}, {1448298305, 4, 3}, {1448298305, 4, 3}, {1448298305, 5, 1}};
static const int16_t collect_frames[96][2] = {
    {12000, 12000}, {12000, 12000}, {12000, 12000}, {12000, 12000}, {12000, 12000}, {12000, 12000},
    {12000, 12000}, {12000, 12000}, {-12000, -12000}, {-12000, -12000}, {-12000, -12000}, {-12000, -12000},
    {-12000, -12000}, {-12000, -12000}, {-12000, -12000}, {-12000, -12000}, {12000, 12000}, {12000, 12000},
    {12000, 12000}, {12000, 12000}, {12000, 12000}, {12000, 12000}, {12000, 12000}, {12000, 12000},
    {-12000, -12000}, {-12000, -12000}, {-12000, -12000}, {-12000, -12000}, {-12000, -12000}, {-12000, -12000},
    {-12000, -12000}, {-12000, -12000}, {12000, 12000}, {12000, 12000}, {12000, 12000}, {12000, 12000},
    {12000, 12000}, {12000, 12000}, {12000, 12000}, {12000, 12000}, {-12000, -12000}, {-12000, -12000},
    {-12000, -12000}, {-12000, -12000}, {-12000, -12000}, {-12000, -12000}, {-12000, -12000}, {-12000, -12000},
    {12000, 12000}, {12000, 12000}, {12000, 12000}, {12000, 12000}, {-12000, -12000}, {-12000, -12000},
    {-12000, -12000}, {-12000, -12000}, {12000, 12000}, {12000, 12000}, {12000, 12000}, {12000, 12000},
    {-12000, -12000}, {-12000, -12000}, {-12000, -12000}, {-12000, -12000}, {12000, 12000}, {12000, 12000},
    {12000, 12000}, {12000, 12000}, {-12000, -12000}, {-12000, -12000}, {-12000, -12000}, {-12000, -12000},
    {12000, 12000}, {12000, 12000}, {12000, 12000}, {12000, 12000}, {-12000, -12000}, {-12000, -12000},
    {-12000, -12000}, {-12000, -12000}, {12000, 12000}, {12000, 12000}, {12000, 12000}, {12000, 12000},
    {-12000, -12000}, {-12000, -12000}, {-12000, -12000}, {-12000, -12000}, {12000, 12000}, {12000, 12000},
    {12000, 12000}, {12000, 12000}, {-12000, -12000}, {-12000, -12000}, {-12000, -12000}, {-12000, -12000}};
static const int16_t win_frames[192][2] = {
    {3000, 6001}, {3000, 6001}, {3000, 6001}, {3000, 6001}, {3000, 6001}, {3000, 6001},
    {3000, 6001}, {3000, 6001}, {-3000, -6001}, {-3000, -6001}, {-3000, -6001}, {-3000, -6001},
    {-3000, -6001}, {-3000, -6001}, {-3000, -6001}, {-3000, -6001}, {3000, 6001}, {3000, 6001},
    {3000, 6001}, {3000, 6001}, {3000, 6001}, {3000, 6001}, {3000, 6001}, {3000, 6001},
    {-3000, -6001}, {-3000, -6001}, {-3000, -6001}, {-3000, -6001}, {-3000, -6001}, {-3000, -6001},
    {-3000, -6001}, {-3000, -6001}, {3000, 6001}, {3000, 6001}, {3000, 6001}, {3000, 6001},
    {3000, 6001}, {3000, 6001}, {3000, 6001}, {3000, 6001}, {-3000, -6001}, {-3000, -6001},
    {-3000, -6001}, {-3000, -6001}, {-3000, -6001}, {-3000, -6001}, {-3000, -6001}, {-3000, -6001},
    {3000, 6001}, {3000, 6001}, {3000, 6001}, {3000, 6001}, {3000, 6001}, {3000, 6001},
    {3000, 6001}, {3000, 6001}, {-3000, -6001}, {-3000, -6001}, {-3000, -6001}, {-3000, -6001},
    {-3000, -6001}, {-3000, -6001}, {-3000, -6001}, {-3000, -6001}, {4000, 8001}, {4000, 8001},
    {4000, 8001}, {4000, 8001}, {4000, 8001}, {4000, 8001}, {-4000, -8001}, {-4000, -8001},
    {-4000, -8001}, {-4000, -8001}, {-4000, -8001}, {-4000, -8001}, {4000, 8001}, {4000, 8001},
    {4000, 8001}, {4000, 8001}, {4000, 8001}, {4000, 8001}, {-4000, -8001}, {-4000, -8001},
    {-4000, -8001}, {-4000, -8001}, {-4000, -8001}, {-4000, -8001}, {4000, 8001}, {4000, 8001},
    {4000, 8001}, {4000, 8001}, {4000, 8001}, {4000, 8001}, {-4000, -8001}, {-4000, -8001},
    {-4000, -8001}, {-4000, -8001}, {-4000, -8001}, {-4000, -8001}, {4000, 8001}, {4000, 8001},
    {4000, 8001}, {4000, 8001}, {4000, 8001}, {4000, 8001}, {-4000, -8001}, {-4000, -8001},
    {-4000, -8001}, {-4000, -8001}, {-4000, -8001}, {-4000, -8001}, {4000, 8001}, {4000, 8001},
    {4000, 8001}, {4000, 8001}, {4000, 8001}, {4000, 8001}, {-4000, -8001}, {-4000, -8001},
    {-4000, -8001}, {-4000, -8001}, {-4000, -8001}, {-4000, -8001}, {4000, 8001}, {4000, 8001},
    {4000, 8001}, {4000, 8001}, {5000, 10001}, {5000, 10001}, {5000, 10001}, {5000, 10001},
    {-5000, -10001}, {-5000, -10001}, {-5000, -10001}, {-5000, -10001}, {5000, 10001}, {5000, 10001},
    {5000, 10001}, {5000, 10001}, {-5000, -10001}, {-5000, -10001}, {-5000, -10001}, {-5000, -10001},
    {5000, 10001}, {5000, 10001}, {5000, 10001}, {5000, 10001}, {-5000, -10001}, {-5000, -10001},
    {-5000, -10001}, {-5000, -10001}, {5000, 10001}, {5000, 10001}, {5000, 10001}, {5000, 10001},
    {-5000, -10001}, {-5000, -10001}, {-5000, -10001}, {-5000, -10001}, {5000, 10001}, {5000, 10001},
    {5000, 10001}, {5000, 10001}, {-5000, -10001}, {-5000, -10001}, {-5000, -10001}, {-5000, -10001},
    {5000, 10001}, {5000, 10001}, {5000, 10001}, {5000, 10001}, {-5000, -10001}, {-5000, -10001},
    {-5000, -10001}, {-5000, -10001}, {5000, 10001}, {5000, 10001}, {5000, 10001}, {5000, 10001},
    {-5000, -10001}, {-5000, -10001}, {-5000, -10001}, {-5000, -10001}, {5000, 10001}, {5000, 10001},
    {5000, 10001}, {5000, 10001}, {-5000, -10001}, {-5000, -10001}, {-5000, -10001}, {-5000, -10001}};
static const int16_t replay_frames[64][2] = {
    {16256, 8128}, {15744, 7872}, {15232, 7616}, {14720, 7360}, {14208, 7104}, {13696, 6848},
    {13184, 6592}, {12672, 6336}, {12160, 6080}, {11648, 5824}, {11136, 5568}, {10624, 5312},
    {10112, 5056}, {9600, 4800}, {9088, 4544}, {8576, 4288}, {8064, 4032}, {7552, 3776},
    {7040, 3520}, {6528, 3264}, {6016, 3008}, {5504, 2752}, {4992, 2496}, {4480, 2240},
    {3968, 1984}, {3456, 1728}, {2944, 1472}, {2432, 1216}, {1920, 960}, {1408, 704},
    {896, 448}, {384, 192}, {-128, -64}, {-640, -320}, {-1152, -576}, {-1664, -832},
    {-2176, -1088}, {-2688, -1344}, {-3200, -1600}, {-3712, -1856}, {-4224, -2112}, {-4736, -2368},
    {-5248, -2624}, {-5760, -2880}, {-6272, -3136}, {-6784, -3392}, {-7296, -3648}, {-7808, -3904},
    {-8320, -4160}, {-8832, -4416}, {-9344, -4672}, {-9856, -4928}, {-10368, -5184}, {-10880, -5440},
    {-11392, -5696}, {-11904, -5952}, {-12416, -6208}, {-12928, -6464}, {-13440, -6720}, {-13952, -6976},
    {-14464, -7232}, {-14976, -7488}, {-15488, -7744}, {-16000, -8000}};

typedef struct {
    const int16_t (*frames)[2];
    uint32_t count;
} cue_literal;
static const cue_literal cues[4] = {[1] = {collect_frames, 96}, [2] = {win_frames, 192}, [3] = {replay_frames, 64}};

typedef union {
    int16_t samples[2U * DRAIN_FRAMES + 32U];
    vs_audio_read_info infos[68];
    unsigned char bytes[1088];
} drain_area;

static const char *failure = "none";
static int wrong_metadata, wrong_sample, withheld_input, no_drain;
static vs_instance *refusal_audio, *refusal_other, *game_regular, *game_split;
static uint8_t image[IMAGE_CAP];
static size_t image_size;
static int16_t pcm[TOTAL_FRAMES][2], prefix_pcm[PREFIX_FRAMES][2];
static uint64_t frames, nonzero_frames;
static uint32_t peak, observed_words[CHECKPOINTS][7], observed_cue[CHECKPOINTS][3];
static unsigned checkpoints_ok, refusals_ok, prefix_ok;
static size_t pcm_bytes;

static uint32_t be32(const uint8_t *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }
static int same(const char *a, const char *b) { return a && !strcmp(a, b); }

/* A no-follow regular file, nonzero even size at most 64 KiB, unchanged length (extra-byte check). */
static int read_image(const char *path) {
    struct stat st;
    int fd = open(path, O_RDONLY | O_NOFOLLOW | O_NONBLOCK);
    if (fd < 0) return 0;
    int ok = !fstat(fd, &st) && S_ISREG(st.st_mode) && st.st_size > 0 && st.st_size <= (off_t)IMAGE_CAP &&
             !(st.st_size & 1);
    size_t size = ok ? (size_t)st.st_size : 0;
    for (size_t n = 0; ok && n < size;) {
        ssize_t r = read(fd, image + n, size - n);
        if (r < 0 && errno == EINTR) continue;
        if (r <= 0) ok = 0;
        else n += (size_t)r;
    }
    if (ok) {
        uint8_t extra;
        ssize_t r;
        do r = read(fd, &extra, 1); while (r < 0 && errno == EINTR);
        ok = r == 0;
    }
    image_size = size;
    return !close(fd) && ok;
}

/* Raw interleaved left/right S16 little-endian, byte by byte (host-endian independent), the
 * Phase 17 WAV data-chunk layout; a new 0600 file that must not exist yet. Removed on error. */
static int write_pcm(const char *path) {
    static uint8_t bytes[TOTAL_FRAMES * 4U];
    size_t size = (size_t)frames * 4U;
    for (uint64_t k = 0; k < frames; k++)
        for (unsigned c = 0; c < 2; c++) {
            uint16_t v = (uint16_t)pcm[k][c];
            bytes[4U * k + 2U * c] = (uint8_t)(v & 0xffU);
            bytes[4U * k + 2U * c + 1U] = (uint8_t)(v >> 8);
        }
    int fd = open(path, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW, 0600);
    if (fd < 0) return 0;
    int ok = 1;
    for (size_t n = 0; ok && n < size;) {
        ssize_t w = write(fd, bytes + n, size - n);
        if (w < 0 && errno == EINTR) continue;
        if (w <= 0) ok = 0;
        else n += (size_t)w;
    }
    if (close(fd)) ok = 0;
    if (!ok) unlink(path);
    else pcm_bytes = size;
    return ok;
}

/* --wrong-metadata expects three channels and fails here, before any instance advances. */
static int metadata(void) {
    const uint32_t channels = wrong_metadata ? 3U : 2U;
    vs_profile_info p;
    vs_audio_capability_info cap;
    vs_audio_profile_info info, sentinel;
    CHECK(vs_profile_get(VS_PROFILE_DIRECT_LOAD_AUDIO, &p) == VS_OK && same(p.name, "direct-load-scsp-audio") &&
          !p.retail_ipl_available && !p.firmware_boot_available && !p.disc_boot_available, "audio_metadata");
    CHECK(vs_audio_capability(VS_PROFILE_DIRECT_LOAD_AUDIO, &cap) == VS_OK && cap.available == 1 &&
          cap.format == VS_AUDIO_FORMAT_S16 && cap.channels == channels && cap.cadence_numerator == 512 &&
          cap.cadence_denominator == 1, "audio_metadata");
    CHECK(vs_audio_profile_get(VS_PROFILE_DIRECT_LOAD_AUDIO, &info) == VS_OK && info.format == VS_AUDIO_FORMAT_S16 &&
          info.channels == channels && info.time_policy == VS_AUDIO_TIME_SYNTHETIC &&
          info.unavailable_features == UINT32_C(0x3ffe) && info.ticks_per_frame == 512 &&
          info.fifo_capacity_frames == 256 && info.read_frames_per_call == 256 && info.frames_per_advance == 8,
          "audio_metadata");
    for (int id = 1; id <= 4; id++) {
        memset(&cap, 0xa5, sizeof cap);
        memset(&info, 0xa5, sizeof info);
        memcpy(&sentinel, &info, sizeof info);
        CHECK(vs_audio_capability((vs_profile_id)id, &cap) == VS_OK && !cap.available &&
              cap.format == VS_AUDIO_FORMAT_NONE && !cap.channels && !cap.cadence_numerator &&
              !cap.cadence_denominator && vs_audio_profile_get((vs_profile_id)id, &info) == VS_UNSUPPORTED &&
              !memcmp(&info, &sentinel, sizeof info), "audio_metadata");
    }
    return 1;
}

static int load(vs_instance **m) {
    return vs_instance_create(VS_PROFILE_DIRECT_LOAD_AUDIO, m) == VS_OK &&
           vs_instance_load_direct(*m, image, image_size, VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                   VS_DIRECT_LOAD_DEFAULT_ADDRESS) == VS_OK;
}

/* One budget; a refused (FIFO-full) advance is fifo_full, anything else short is audio_advance. */
static int advance_one(vs_instance *m, uint64_t budget, uint64_t *ticks) {
    vs_advance_result r;
    vs_status status = vs_instance_advance(m, budget, &r);
    CHECK(status != VS_NOT_READY, "fifo_full");
    CHECK(status == VS_OK && r.consumed_ticks == budget && r.fault_kind == VS_GUEST_FAULT_NONE &&
          r.total_ticks == *ticks + budget, "audio_advance");
    *ticks = r.total_ticks;
    return 1;
}

/* All-or-nothing drain into a 256-frame buffer, appended at *count (cap frames) with continuous ids. */
static int drain(vs_instance *m, int16_t (*dest)[2], uint64_t cap, uint64_t *count) {
    int16_t buffer[DRAIN_FRAMES][2];
    vs_audio_read_info info;
    CHECK(vs_instance_audio_read(m, &buffer[0][0], DRAIN_FRAMES, &info) == VS_OK && info.frames <= DRAIN_FRAMES &&
          info.first_frame_id == *count && info.frames <= cap - *count, "audio_drain");
    if (dest) memcpy(dest + *count, buffer, (size_t)info.frames * sizeof buffer[0]);
    *count += info.frames;
    return 1;
}

static int pending(vs_instance *m, uint64_t *drained, uint64_t want) {
    uint64_t before = *drained;
    return drain(m, NULL, UINT64_MAX, drained) && *drained - before == want;
}

/* Advance to target in 4096-tick calls, or in the repeating irregular cycle when chunk is non-null
 * (clipped at target, the cycle continuing across targets), draining after every advance unless
 * --no-drain applies to this instance. */
static int run_to(vs_instance *m, uint64_t *ticks, uint64_t target, unsigned *chunk, int drains,
                  int16_t (*dest)[2], uint64_t cap, uint64_t *count) {
    static const uint64_t cycle[] = {1, 17, 997, 4096, 211};
    while (*ticks < target) {
        uint64_t want = chunk ? cycle[(*chunk)++ % 5U] : CALL_TICKS;
        uint64_t budget = target - *ticks < want ? target - *ticks : want;
        if (!advance_one(m, budget, ticks) || (drains && !drain(m, dest, cap, count))) return 0;
    }
    return 1;
}

/* Each refusal leaves the destination bytes and out_info unchanged, and the next valid drain of the
 * profile-5 instance returns the frames that were pending before it. */
static int refusals(void) {
    static drain_area area, before;
    vs_audio_read_info info, info_before;
    vs_advance_result result, result_before;
    uint64_t ticks = 0, drained = 0;
    CHECK(load(&refusal_audio) && vs_instance_create(VS_PROFILE_DIRECT_LOAD_GRAPHICS, &refusal_other) == VS_OK,
          "audio_setup");
    memset(&area, 0xa5, sizeof area);
    memcpy(&before, &area, sizeof area);
    memset(&info, 0x5a, sizeof info);
    memcpy(&info_before, &info, sizeof info);
#define UNCHANGED (!memcmp(&area, &before, sizeof area) && !memcmp(&info, &info_before, sizeof info))
    /* NULL destination, and out_info inside the destination's first 1024 bytes. */
    if (!advance_one(refusal_audio, CALL_TICKS, &ticks)) return 0;
    CHECK(vs_instance_audio_read(refusal_audio, NULL, DRAIN_FRAMES, &info) == VS_INVALID_ARGUMENT && UNCHANGED &&
          vs_instance_audio_read(refusal_audio, area.samples, DRAIN_FRAMES, &area.infos[4]) == VS_INVALID_ARGUMENT &&
          UNCHANGED && pending(refusal_audio, &drained, 8), "audio_refusal");
    refusals_ok++;
    /* Another profile (4) has no audio route. */
    if (!advance_one(refusal_audio, CALL_TICKS, &ticks)) return 0;
    CHECK(vs_instance_audio_read(refusal_other, area.samples, DRAIN_FRAMES, &info) == VS_UNSUPPORTED && UNCHANGED &&
          pending(refusal_audio, &drained, 8), "audio_refusal");
    refusals_ok++;
    /* Capacity below the pending count. */
    if (!advance_one(refusal_audio, CALL_TICKS, &ticks)) return 0;
    CHECK(vs_instance_audio_read(refusal_audio, area.samples, 7, &info) == VS_LIMIT_EXCEEDED && UNCHANGED &&
          pending(refusal_audio, &drained, 8), "audio_refusal");
    refusals_ok++;
    /* 32 undrained advances fill the FIFO; the 33rd is refused before any mutation, and the next
     * accepted advance continues from the unchanged total. */
    for (unsigned k = 0; k < FIFO_ADVANCES; k++)
        if (!advance_one(refusal_audio, CALL_TICKS, &ticks)) return 0;
    memset(&result, 0x3c, sizeof result);
    memcpy(&result_before, &result, sizeof result);
    CHECK(vs_instance_advance(refusal_audio, CALL_TICKS, &result) == VS_NOT_READY &&
          !memcmp(&result, &result_before, sizeof result) && pending(refusal_audio, &drained, DRAIN_FRAMES) &&
          advance_one(refusal_audio, CALL_TICKS, &ticks) && pending(refusal_audio, &drained, 8) &&
          drained == ticks / TICKS_PER_FRAME, "audio_refusal");
#undef UNCHANGED
    refusals_ok++;
    return 1;
}

static int read_state(const vs_instance *m, uint32_t words[7], uint32_t cue[3]) {
    uint8_t s[32], c[12];
    if (vs_instance_read_memory(m, SEMANTIC_BASE, s, sizeof s) != VS_OK ||
        vs_instance_read_memory(m, CUE_BASE, c, sizeof c) != VS_OK) return 0;
    for (unsigned k = 0; k < 7; k++) words[k] = be32(s + 4U * k);
    for (unsigned k = 0; k < 3; k++) cue[k] = be32(c + 4U * k);
    return 1;
}

/* The Phase 17 schedule: 16 inputs at start + k * step, 4096-tick advances, a drain after every
 * advance, semantic and cue records read at every checkpoint (each input tick, then the end). A
 * lock-step second instance on the irregular cycle matches the state at every checkpoint through
 * PREFIX_END and its drained bytes equal the regular prefix. --withheld-input schedules nothing;
 * --no-drain never drains the regular instance (VS_NOT_READY at its 33rd advance). */
static int game(void) {
    vs_input_event events[STEPS];
    uint64_t ticks = 0, split_ticks = 0, split_frames = 0;
    unsigned chunk = 0;
    CHECK(load(&game_regular) && load(&game_split), "audio_setup");
    for (unsigned k = 0; k < STEPS; k++) {
        events[k].timestamp = SCHEDULE_START + (uint64_t)k * SCHEDULE_STEP;
        events[k].buttons = schedule_buttons[k];
    }
    CHECK(withheld_input || (vs_instance_schedule_input(game_regular, events, STEPS) == VS_OK &&
                             vs_instance_schedule_input(game_split, events, STEPS) == VS_OK), "audio_setup");
    for (unsigned k = 0; k < CHECKPOINTS; k++) {
        uint64_t target = k < STEPS ? SCHEDULE_START + (uint64_t)k * SCHEDULE_STEP : SCHEDULE_END;
        if (!run_to(game_regular, &ticks, target, NULL, !no_drain, pcm, TOTAL_FRAMES, &frames)) return 0;
        CHECK(read_state(game_regular, observed_words[k], observed_cue[k]), "audio_read");
        if (target > PREFIX_END) continue;
        uint32_t words[7], cue[3];
        if (!run_to(game_split, &split_ticks, target, &chunk, 1, prefix_pcm, PREFIX_FRAMES, &split_frames)) return 0;
        CHECK(read_state(game_split, words, cue) && !memcmp(words, observed_words[k], sizeof words) &&
              !memcmp(cue, observed_cue[k], sizeof cue), "audio_partition");
        if (target == PREFIX_END) {
            CHECK(split_ticks == PREFIX_END && split_frames == split_ticks / TICKS_PER_FRAME &&
                  frames == split_frames && !memcmp(prefix_pcm, pcm, sizeof prefix_pcm), "audio_partition");
            prefix_ok = 1;
            vs_instance_destroy(&game_split);
        }
    }
    CHECK(ticks == SCHEDULE_END && frames == ticks / TICKS_PER_FRAME && prefix_ok, "audio_partition");
    return 1;
}

/* Before the first window all zero; a cue window is zeros, then exactly its cue's literal frames
 * from the pinned onset, then zeros; every other window is all zero. */
static int windows(void) {
    const uint64_t first = SCHEDULE_START / TICKS_PER_FRAME;
    for (uint64_t f = 0; f < first; f++) CHECK(!pcm[f][0] && !pcm[f][1], "audio_cue_window");
    for (unsigned w = 0; w < STEPS; w++) {
        const int16_t (*window)[2] = pcm + first + (uint64_t)w * WINDOW_FRAMES;
        const uint32_t *row = NULL;
        uint64_t onset = WINDOW_FRAMES;
        for (unsigned k = 0; k < CUE_WINDOWS; k++)
            if (cue_windows[k][0] == w) row = cue_windows[k];
        for (uint64_t f = 0; f < WINDOW_FRAMES && onset == WINDOW_FRAMES; f++)
            if (window[f][0] || window[f][1]) onset = f;
        if (!row) {
            CHECK(onset == WINDOW_FRAMES, "audio_cue_window");
            continue;
        }
        CHECK(row[1] >= 1 && row[1] <= 3 && row[2] <= ONSET_BOUND && onset == row[2] &&
              row[2] + cues[row[1]].count <= WINDOW_FRAMES, "audio_cue_window");
        const cue_literal *cue = &cues[row[1]];
        for (uint32_t f = 0; f < cue->count; f++)
            for (unsigned c = 0; c < 2; c++) {
                int32_t want = cue->frames[f][c];
                if (wrong_sample && cue->frames == collect_frames && f == 17 && c == 0) want ^= 1;
                CHECK(window[onset + f][c] == want, "audio_sample");
            }
        for (uint64_t f = onset + cue->count; f < WINDOW_FRAMES; f++)
            CHECK(!window[f][0] && !window[f][1], "audio_cue_window");
    }
    return 1;
}

/* Observed over the drained stream, reported on failure too. */
static void tally(void) {
    for (uint64_t k = 0; k < frames; k++) {
        uint32_t a = (uint32_t)(pcm[k][0] < 0 ? -(int32_t)pcm[k][0] : pcm[k][0]);
        uint32_t b = (uint32_t)(pcm[k][1] < 0 ? -(int32_t)pcm[k][1] : pcm[k][1]);
        nonzero_frames += a || b;
        if (a > peak) peak = a;
        if (b > peak) peak = b;
    }
}

static int totals(void) {
    CHECK(nonzero_frames == NONZERO_FRAMES && peak == PEAK, "audio_totals");
    return 1;
}

/* Semantic words 0-6 and cue words 0-2 at every checkpoint (word 7, the sample counter, is not compared). */
static int checkpoints(void) {
    for (unsigned k = 0; k < CHECKPOINTS; k++) {
        CHECK(!memcmp(observed_words[k], checkpoint_words[k], sizeof observed_words[k]) &&
              !memcmp(observed_cue[k], checkpoint_cue_words[k], sizeof observed_cue[k]), "audio_checkpoint");
        checkpoints_ok++;
    }
    return 1;
}

int main(int argc, char **argv) {
    const char *game_path = NULL, *out_path = NULL;
    int code = 2, usage = 0;
    for (int k = 1; k < argc; k++) {
        if (!strcmp(argv[k], "--game") && k + 1 < argc && !game_path) game_path = argv[++k];
        else if (!strcmp(argv[k], "--out") && k + 1 < argc && !out_path) out_path = argv[++k];
        else if (!strcmp(argv[k], "--wrong-metadata")) wrong_metadata = 1;
        else if (!strcmp(argv[k], "--wrong-sample")) wrong_sample = 1;
        else if (!strcmp(argv[k], "--withheld-input")) withheld_input = 1;
        else if (!strcmp(argv[k], "--no-drain")) no_drain = 1;
        else usage = 1;
    }
    if (usage || !game_path || !out_path) failure = "audio_usage";
    else if (!read_image(game_path)) failure = "audio_image";
    else {
        int ok = metadata() && refusals() && game();
        tally();
        ok = ok && windows() && totals() && checkpoints();
        if (ok && !write_pcm(out_path)) {
            failure = "audio_output";
            ok = 0;
        }
        code = ok ? 0 : 1;
    }
    vs_instance_destroy(&refusal_audio);
    vs_instance_destroy(&refusal_other);
    vs_instance_destroy(&game_regular);
    vs_instance_destroy(&game_split);
    printf("{\"schema_version\":1,\"component\":\"installed-audio-public\",\"status\":\"%s\",\"detail\":\"%s\","
           "\"frames\":%" PRIu64 ",\"nonzero_frames\":%" PRIu64 ",\"peak\":%" PRIu32 ",\"pcm_bytes\":%zu,"
           "\"checkpoints\":%u,\"refusals\":%u,\"prefix_frames\":%u}\n",
           code ? "fail" : "pass", failure, frames, nonzero_frames, peak, pcm_bytes, checkpoints_ok, refusals_ok,
           prefix_ok ? (unsigned)PREFIX_FRAMES : 0U);
    return fflush(stdout) ? 1 : code;
}
