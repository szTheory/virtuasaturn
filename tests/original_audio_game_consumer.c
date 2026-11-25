/* Test-only public-API consumer for the audible four-cell game fork (Phase 17).
 *
 * Uses libc and include/virtuasaturn/core.h only. It loads one direct-load image,
 * schedules one input event per listed button value at start + k * step, advances
 * in bounded calls that land exactly on every checkpoint tick (each event tick and
 * the end tick), drains the audio FIFO after every advance and, at every checkpoint,
 * reads the semantic record (0x06020400, 8 words), the cue record (0x06020420, 3
 * words), on profile 5 the slot 0/1 register words (0x25B00000-0x25B0003F), the
 * graphics work totals, and appends the copied frame to video.bin. It writes
 * audio.wav (profile 5 only), video.bin and run.json under the runner-created
 * --out-dir. The runner owns every expected value; this program asserts nothing
 * about audio or video and reports only fifo_full as a control failure.
 *
 * --partition regular advances by 4096 ticks; irregular by the repeating chunks
 * 1, 17, 997, 4096, 211; both are clipped at the next checkpoint tick.
 * --control no-drain (profile 5) never drains; on the first VS_NOT_READY it drains
 * once, retries the refused budget and prints one JSON line, then exits 1.
 * --lifecycle reset|reload --at T (profile 5, 0 < T < end) runs the schedule to tick T
 * draining after every advance except the last (no checkpoints), so the last advance's
 * frames are still pending at T. It records that pending count (frames produced at 512
 * ticks per frame minus frames drained) and whether a read with capacity one below it is
 * refused with VS_LIMIT_EXCEEDED (a refusal preserves the FIFO, so this observes that at
 * least that many frames are pending), snapshots sound RAM (512 KiB) and the 0xEE4
 * register bytes into heap buffers, then calls vs_instance_reset (reset) or
 * vs_instance_load_direct with no reset (reload), snapshots again and drains once. A
 * reset case then loads the same image; both reschedule the input and rerun the whole
 * schedule from tick 0 with fresh counters, writing the rerun's outputs and a lifecycle
 * record in run.json. A refused API call prints one JSON line naming the call and status.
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

#define MAX_END_TICKS UINT64_C(16777216)
#define MAX_EVENTS 16U
#define MAX_CHECKPOINTS (MAX_EVENTS + 1U)
#define ADVANCE_TICKS UINT64_C(4096)
#define DRAIN_FRAMES 256U
#define MAX_FRAMES (MAX_END_TICKS / VS_AUDIO_TICKS_PER_FRAME)
#define SEMANTIC_BASE UINT32_C(0x06020400)
#define CUE_BASE UINT32_C(0x06020420)
#define SLOT_BASE UINT32_C(0x25B00000)
#define SLOT_WORDS 32U
#define FRAME_WIDTH 320U
#define FRAME_HEIGHT 224U
#define FRAME_STRIDE 640U
#define FRAME_BYTES ((size_t)FRAME_STRIDE * FRAME_HEIGHT)
#define NO_DRAIN_CALL_CAP UINT64_C(64)
#define SOUND_RAM_BASE UINT32_C(0x25A00000)
#define SOUND_RAM_BYTES ((size_t)0x80000)
#define REGISTER_BYTES ((size_t)0xEE4) /* 0x25B00000..0x25B00EE3, the guest view read at SLOT_BASE */
#define SCSP_SLOTS 32U
#define SLOT_STRIDE 0x20U
#define RUN_JSON_LIMIT 65536L
#define WAV_RATE UINT32_C(44100)
static const char icmt_text[] =
    "synthetic cadence 512 ticks/frame; header rate 44100 is a playback convention, "
    "not hardware or tick timing";
static const uint64_t irregular_chunks[] = {1, 17, 997, 4096, 211};

typedef struct {
    uint64_t tick, frame_id, cpu_attempts, device_units;
    uint32_t words[8];
    uint32_t cue[3];
    uint16_t slot[SLOT_WORDS];
    unsigned job;
} checkpoint;

/* The schedule: one input event per button value, checkpoints at every event tick and then at end unless end is
 * the last event tick. */
typedef struct {
    vs_input_event schedule[MAX_EVENTS];
    size_t events, checkpoints;
    uint64_t end, profile;
    int irregular, no_drain;
} run_plan;

/* What the host reads of the sound state: whether every byte is zero, and each slot's +00 word. */
typedef struct {
    int sound_ram_zero, registers_zero;
    uint16_t key_words[SCSP_SLOTS];
} sound_view;

typedef struct {
    const char *operation; /* "reset" or "reload" */
    uint64_t tick, frames, nonzero_frames, pending_frames, drain_frames, drain_first_frame_id;
    int last_frame_nonzero, pending_refused;
    sound_view before, after;
} lifecycle_record;

static uint8_t image[VS_DIRECT_LOAD_IMAGE_CAPACITY];
static size_t image_size;
static int16_t pcm[MAX_FRAMES * 2U];
static uint8_t wav_data[MAX_FRAMES * 4U];
static checkpoint checkpoints[MAX_CHECKPOINTS];
static size_t checkpoint_count;
static uint64_t frames, ticks, advance_calls, drain_calls, nonzero_frames;
static uint32_t peak;
static int continuous = 1, last_frame_nonzero;
static uint8_t *frame_buffer; /* FRAME_BYTES, heap */
static uint8_t *sound_ram, *registers; /* SOUND_RAM_BYTES and REGISTER_BYTES heap snapshots (lifecycle only) */
static int video_fd = -1;
static const char *failure = "create";
static vs_advance_result last_result;
static int reported; /* a one-line JSON report was already printed */
static lifecycle_record life;

static int fail(const char *failure, uint64_t tick, unsigned fault_kind, uint32_t fault_pc) {
    printf("{\"failure\":\"%s\",\"tick\":%" PRIu64 ",\"fault_kind\":%u,\"fault_pc\":%" PRIu32 "}\n",
           failure, tick, fault_kind, fault_pc);
    return 1;
}

static int api_failure(const char *call, vs_status status) {
    printf("{\"failure\":\"lifecycle_api\",\"call\":\"%s\",\"status\":%d}\n", call, (int)status);
    reported = 1;
    return 0;
}

static int usage(const char *detail) {
    fprintf(stderr, "original_audio_game_consumer: %s\n", detail);
    return 2;
}

static int parse_u64(const char *text, uint64_t limit, uint64_t *out) {
    char *end = NULL;
    if (!text || !*text || *text == '-' || *text == '+') return 0;
    errno = 0;
    unsigned long long value = strtoull(text, &end, 10);
    if (errno || !end || *end || value > limit) return 0;
    *out = (uint64_t)value;
    return 1;
}

static size_t parse_buttons(const char *text, uint32_t *buttons) {
    size_t count = 0;
    const char *p = text;
    if (!p || !*p) return 0;
    for (;;) {
        char item[16];
        size_t n = strcspn(p, ",");
        uint64_t value;
        if (n == 0 || n >= sizeof item || count >= MAX_EVENTS) return 0;
        memcpy(item, p, n);
        item[n] = '\0';
        if (!parse_u64(item, VS_SHARED_BUTTON_MASK, &value)) return 0;
        buttons[count++] = (uint32_t)value;
        if (!p[n]) break;
        p += n + 1;
    }
    return count;
}

static uint32_t be32(const uint8_t *p) {
    return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

static int capture_file(int dir, const char *name) {
    struct stat st;
    int fd = openat(dir, name, O_WRONLY | O_CREAT | O_NONBLOCK | O_NOFOLLOW, 0600);
    if (fd < 0) return -1;
    if (fstat(fd, &st) || !S_ISREG(st.st_mode) || ftruncate(fd, 0)) {
        close(fd);
        return -1;
    }
    return fd;
}

static int write_all(int fd, const uint8_t *bytes, size_t size) {
    for (size_t n = 0; n < size;) {
        ssize_t count = write(fd, bytes + n, size - n);
        if (count <= 0) return 0;
        n += (size_t)count;
    }
    return 1;
}

static int read_checkpoint(const vs_instance *m, int dir, uint64_t profile) {
    uint8_t semantic[32], cue[12], slot[2U * SLOT_WORDS];
    vs_video_frame_info info;
    vs_graphics_work_info work;
    if (checkpoint_count >= MAX_CHECKPOINTS) return 0;
    checkpoint *c = &checkpoints[checkpoint_count];
    if (vs_instance_read_memory(m, SEMANTIC_BASE, semantic, sizeof semantic) != VS_OK ||
        vs_instance_read_memory(m, CUE_BASE, cue, sizeof cue) != VS_OK ||
        (profile == 5 && vs_instance_read_memory(m, SLOT_BASE, slot, sizeof slot) != VS_OK) ||
        vs_instance_graphics_work_get(m, &work) != VS_OK ||
        vs_instance_copy_video_frame(m, frame_buffer, FRAME_BYTES, &info) != VS_OK ||
        info.width != FRAME_WIDTH || info.height != FRAME_HEIGHT || info.row_stride_bytes != FRAME_STRIDE)
        return 0;
    /* video.bin is opened at the first checkpoint and receives one whole frame per checkpoint. */
    if (video_fd < 0 && (video_fd = capture_file(dir, "video.bin")) < 0) return 0;
    if (!write_all(video_fd, frame_buffer, FRAME_BYTES)) return 0;
    c->tick = ticks;
    c->frame_id = info.frame_id;
    c->cpu_attempts = work.total_cpu_attempts;
    c->device_units = work.total_device_units;
    c->job = (unsigned)work.job;
    for (unsigned k = 0; k < 8; k++) c->words[k] = be32(semantic + 4U * k);
    for (unsigned k = 0; k < 3; k++) c->cue[k] = be32(cue + 4U * k);
    for (unsigned k = 0; k < SLOT_WORDS; k++)
        c->slot[k] = profile == 5 ? (uint16_t)((unsigned)slot[2U * k] << 8 | slot[2U * k + 1U]) : 0U;
    checkpoint_count++;
    return 1;
}

static void count_frames(const int16_t *buffer, uint64_t count) {
    for (uint64_t k = 0; k < count; k++) {
        int32_t left = buffer[2U * k], right = buffer[2U * k + 1U];
        uint32_t a = left < 0 ? (uint32_t)-left : (uint32_t)left;
        uint32_t b = right < 0 ? (uint32_t)-right : (uint32_t)right;
        last_frame_nonzero = left || right;
        if (last_frame_nonzero) nonzero_frames++;
        if (a > peak) peak = a;
        if (b > peak) peak = b;
    }
}

/* One drain after an advance: at most VS_AUDIO_FRAMES_PER_ADVANCE pending, so one call normally empties
 * the FIFO; the loop is bounded by MAX_FRAMES / DRAIN_FRAMES full reads. */
static int drain(vs_instance *m) {
    int16_t buffer[DRAIN_FRAMES * 2U];
    for (;;) {
        vs_audio_read_info info;
        drain_calls++;
        if (vs_instance_audio_read(m, buffer, DRAIN_FRAMES, &info) != VS_OK) return 0;
        if (info.frames == 0) return 1;
        if (info.frames > DRAIN_FRAMES || frames + info.frames > MAX_FRAMES) return 0;
        if (info.first_frame_id != frames) continuous = 0;
        count_frames(buffer, info.frames);
        memcpy(pcm + frames * 2U, buffer, (size_t)info.frames * 2U * sizeof buffer[0]);
        frames += info.frames;
        if (info.frames < DRAIN_FRAMES) return 1;
    }
}

/* --control no-drain: the refused advance consumed nothing (ticks is this program's own counter because a
 * refused advance does not write vs_advance_result); drain once, retry the same budget, report one line. */
static int fifo_report(vs_instance *m, uint64_t budget) {
    int16_t buffer[DRAIN_FRAMES * 2U];
    vs_audio_read_info info = {0};
    vs_advance_result next = {0};
    drain_calls++;
    if (vs_instance_audio_read(m, buffer, DRAIN_FRAMES, &info) != VS_OK) return fail("audio_drain", ticks, 0, 0);
    vs_status again = vs_instance_advance(m, budget, &next);
    int next_ok = again == VS_OK && next.consumed_ticks == budget && next.fault_kind == VS_GUEST_FAULT_NONE;
    printf("{\"failure\":\"fifo_full\",\"advance_call\":%" PRIu64 ",\"consumed_ticks\":%" PRIu64
           ",\"pending_frames\":%" PRIu64 ",\"after_drain_first_frame_id\":%" PRIu64 ",\"next_advance_ok\":%s}\n",
           advance_calls, ticks, info.frames, info.first_frame_id, next_ok ? "true" : "false");
    return 1;
}

static uint64_t checkpoint_tick(const run_plan *p, size_t k) {
    return k < p->events ? p->schedule[k].timestamp : p->end;
}

/* Advance from the current tick to `stop`, draining after every advance; with `record`, read a checkpoint at every
 * checkpoint tick on the way. Without `record` (the lifecycle run to --at) the advance that reaches `stop` is left
 * undrained, so its frames are pending at the lifecycle operation. Bounded: every advance consumes at least one tick
 * toward stop (<= 2^24), and no-drain stops at 64 calls. Returns 0 with `failure` set (or `reported` after a printed
 * report). */
static int run_to(vs_instance *m, const run_plan *p, uint64_t stop, int record, int dir) {
    size_t next = 0, chunk = 0;
    for (;;) {
        while (record && next < p->checkpoints && checkpoint_tick(p, next) == ticks) {
            failure = "checkpoint_read";
            if (!read_checkpoint(m, dir, p->profile)) return 0;
            next++;
        }
        if (ticks == stop) return 1;
        uint64_t target = record && next < p->checkpoints && checkpoint_tick(p, next) < stop ? checkpoint_tick(p, next)
                                                                                            : stop;
        uint64_t want = p->irregular ? irregular_chunks[chunk++ % (sizeof irregular_chunks / sizeof irregular_chunks[0])]
                                     : ADVANCE_TICKS;
        uint64_t budget = target - ticks < want ? target - ticks : want;
        failure = "no_drain_cap";
        if (p->no_drain && advance_calls >= NO_DRAIN_CALL_CAP) return 0;
        vs_status status = vs_instance_advance(m, budget, &last_result);
        advance_calls++;
        if (status == VS_NOT_READY && p->no_drain) {
            reported = fifo_report(m, budget);
            return 0;
        }
        failure = "fifo_full";
        if (status == VS_NOT_READY) return 0;
        failure = "guest_fault";
        if (status != VS_OK || last_result.consumed_ticks != budget || last_result.fault_kind != VS_GUEST_FAULT_NONE)
            return 0;
        ticks += budget;
        failure = "audio_drain";
        if (p->profile == 5 && !p->no_drain && (record || ticks != stop) && !drain(m)) return 0;
    }
}

static int all_zero(const uint8_t *bytes, size_t size) {
    for (size_t n = 0; n < size; n++)
        if (bytes[n]) return 0;
    return 1;
}

/* Heap snapshots of all sound RAM and the register bytes through the public read (a host read changes no machine
 * state; the API admits each whole window in one read). */
static int read_sound(const vs_instance *m, sound_view *view) {
    vs_status status = vs_instance_read_memory(m, SOUND_RAM_BASE, sound_ram, SOUND_RAM_BYTES);
    if (status == VS_OK) status = vs_instance_read_memory(m, SLOT_BASE, registers, REGISTER_BYTES);
    if (status != VS_OK) return api_failure("vs_instance_read_memory", status);
    view->sound_ram_zero = all_zero(sound_ram, SOUND_RAM_BYTES);
    view->registers_zero = all_zero(registers, REGISTER_BYTES);
    for (unsigned k = 0; k < SCSP_SLOTS; k++)
        view->key_words[k] = (uint16_t)((unsigned)registers[SLOT_STRIDE * k] << 8 | registers[SLOT_STRIDE * k + 1U]);
    return 1;
}

/* At tick T: record the interrupted state (including the undrained frames of the last advance), reset or reload,
 * record what survives (sound RAM, registers, one drain), load again after a reset, and restart the schedule at
 * tick 0 with fresh counters. */
static int lifecycle_operation(vs_instance *m, const run_plan *p, int reload) {
    int16_t buffer[DRAIN_FRAMES * 2U];
    vs_audio_read_info info = {0};
    vs_status status;
    life.tick = ticks;
    life.frames = frames;
    life.nonzero_frames = nonzero_frames;
    life.last_frame_nonzero = last_frame_nonzero;
    life.pending_frames = ticks / VS_AUDIO_TICKS_PER_FRAME - frames;
    /* A read below the pending count is refused and preserves the FIFO, machine state and both outputs. */
    if (life.pending_frames > 0 && life.pending_frames <= DRAIN_FRAMES)
        life.pending_refused = vs_instance_audio_read(m, buffer, (size_t)life.pending_frames - 1U, &info) ==
                               VS_LIMIT_EXCEEDED;
    if (!read_sound(m, &life.before)) return 0;
    status = reload ? vs_instance_load_direct(m, image, image_size, VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                              VS_DIRECT_LOAD_DEFAULT_ADDRESS)
                    : vs_instance_reset(m);
    if (status != VS_OK) return api_failure(reload ? "vs_instance_load_direct" : "vs_instance_reset", status);
    if (!read_sound(m, &life.after)) return 0;
    status = vs_instance_audio_read(m, buffer, DRAIN_FRAMES, &info);
    if (status != VS_OK) return api_failure("vs_instance_audio_read", status);
    life.drain_frames = info.frames;
    life.drain_first_frame_id = info.first_frame_id;
    if (!reload) {
        status = vs_instance_load_direct(m, image, image_size, VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                         VS_DIRECT_LOAD_DEFAULT_ADDRESS);
        if (status != VS_OK) return api_failure("vs_instance_load_direct", status);
    }
    ticks = frames = advance_calls = drain_calls = nonzero_frames = 0;
    peak = 0;
    continuous = 1;
    last_frame_nonzero = 0;
    status = vs_instance_schedule_input(m, p->schedule, p->events);
    if (status != VS_OK) return api_failure("vs_instance_schedule_input", status);
    return 1;
}

static void le16(uint8_t *p, uint32_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static void le32(uint8_t *p, uint32_t v) { le16(p, v & 0xFFFFU); le16(p + 2, v >> 16); }

static int write_wav(int dir) {
    uint8_t header[12 + 24 + 8 + 4 + 8 + sizeof icmt_text + 1 + 8];
    if (frames > MAX_FRAMES) return 0; /* data <= 4 * 32768 bytes, so every size below fits in uint32 */
    uint32_t text = (uint32_t)(sizeof icmt_text - 1U), pad = text & 1U;
    uint32_t list = 4U + 8U + text + pad, data = (uint32_t)(frames * 4U);
    size_t n = 0;
    memcpy(header + n, "RIFF", 4); le32(header + n + 4, 4U + 24U + 8U + list + 8U + data); memcpy(header + n + 8, "WAVE", 4);
    n += 12;
    memcpy(header + n, "fmt ", 4); le32(header + n + 4, 16); le16(header + n + 8, 1); le16(header + n + 10, 2);
    le32(header + n + 12, WAV_RATE); le32(header + n + 16, WAV_RATE * 4U); le16(header + n + 20, 4);
    le16(header + n + 22, 16);
    n += 24;
    memcpy(header + n, "LIST", 4); le32(header + n + 4, list); memcpy(header + n + 8, "INFO", 4);
    memcpy(header + n + 12, "ICMT", 4); le32(header + n + 16, text); memcpy(header + n + 20, icmt_text, text);
    n += 20 + text;
    if (pad) header[n++] = 0;
    memcpy(header + n, "data", 4); le32(header + n + 4, data);
    n += 8;
    for (uint64_t k = 0; k < frames * 2U; k++) le16(wav_data + 2U * k, (uint16_t)pcm[k]);
    int fd = capture_file(dir, "audio.wav");
    if (fd < 0) return 0;
    int ok = write_all(fd, header, n) && write_all(fd, wav_data, data);
    return close(fd) == 0 && ok;
}

static void write_view(FILE *f, const sound_view *view) {
    fprintf(f, "\"sound_ram_zero\":%s,\"registers_zero\":%s", view->sound_ram_zero ? "true" : "false",
            view->registers_zero ? "true" : "false");
}

static void write_lifecycle(FILE *f) {
    fprintf(f, ",\"lifecycle\":{\"operation\":\"%s\",\"tick\":%" PRIu64 ",\"before\":{\"frames\":%" PRIu64
            ",\"nonzero_frames\":%" PRIu64 ",\"last_frame_nonzero\":%s,\"pending_frames\":%" PRIu64
            ",\"pending_refused\":%s,", life.operation, life.tick, life.frames, life.nonzero_frames,
            life.last_frame_nonzero ? "true" : "false", life.pending_frames, life.pending_refused ? "true" : "false");
    write_view(f, &life.before);
    fputs(",\"key_words\":[", f);
    for (unsigned k = 0; k < SCSP_SLOTS; k++) fprintf(f, "%s%u", k ? "," : "", (unsigned)life.before.key_words[k]);
    fputs("]},", f);
    write_view(f, &life.after);
    fprintf(f, ",\"drain_frames\":%" PRIu64 ",\"drain_first_frame_id\":%" PRIu64 "}", life.drain_frames,
            life.drain_first_frame_id);
}

static int write_run(int dir, uint64_t profile, const char *partition) {
    int fd = capture_file(dir, "run.json");
    if (fd < 0) return 0;
    FILE *f = fdopen(fd, "w");
    if (!f) {
        close(fd);
        return 0;
    }
    fprintf(f, "{\"schema_version\":1,\"origin\":\"original_audio_game_consumer public API\",\"profile\":%" PRIu64
            ",\"partition\":\"%s\",\"ticks\":%" PRIu64 ",\"advance_calls\":%" PRIu64 ",\"drain_calls\":%" PRIu64
            ",\"audio\":", profile, partition, ticks, advance_calls, drain_calls);
    if (profile == 5)
        fprintf(f, "{\"available\":true,\"frames\":%" PRIu64 ",\"nonzero_frames\":%" PRIu64 ",\"peak\":%" PRIu32
                ",\"first_frame_continuous\":%s}", frames, nonzero_frames, peak, continuous ? "true" : "false");
    else
        fputs("{\"available\":false}", f);
    fputs(",\"checkpoints\":[", f);
    for (size_t i = 0; i < checkpoint_count; i++) {
        const checkpoint *c = &checkpoints[i];
        fprintf(f, "%s{\"tick\":%" PRIu64 ",\"frame_id\":%" PRIu64 ",\"words\":[", i ? "," : "", c->tick, c->frame_id);
        for (unsigned k = 0; k < 8; k++) fprintf(f, "%s%" PRIu32, k ? "," : "", c->words[k]);
        fputs("],\"cue\":[", f);
        for (unsigned k = 0; k < 3; k++) fprintf(f, "%s%" PRIu32, k ? "," : "", c->cue[k]);
        fputs("]", f);
        if (profile == 5) {
            fputs(",\"slot_words\":[", f);
            for (unsigned k = 0; k < SLOT_WORDS; k++) fprintf(f, "%s%u", k ? "," : "", (unsigned)c->slot[k]);
            fputs("]", f);
        }
        fprintf(f, ",\"work\":{\"job\":%u,\"total_cpu_attempts\":%" PRIu64 ",\"total_device_units\":%" PRIu64 "}}",
                c->job, c->cpu_attempts, c->device_units);
    }
    fputs("]", f);
    if (life.operation) write_lifecycle(f);
    fputs("}\n", f);
    int error = fflush(f) != 0 || ferror(f);
    long size = ftell(f);
    return fclose(f) == 0 && !error && size > 0 && size <= RUN_JSON_LIMIT;
}

int main(int argc, char **argv) {
    const char *fixture = NULL, *partition = NULL, *out_dir = NULL, *buttons_text = NULL, *control = "none";
    const char *lifecycle = NULL;
    uint64_t profile = 0, start = 0, step = 0, end = 0, at = 0;
    int have_start = 0, have_step = 0, have_end = 0, have_at = 0;
    uint32_t buttons[MAX_EVENTS];
    for (int i = 1; i < argc; i += 2) {
        const char *name = argv[i], *value = i + 1 < argc ? argv[i + 1] : NULL;
        if (!value) return usage("missing value");
        if (!strcmp(name, "--fixture") && !fixture) fixture = value;
        else if (!strcmp(name, "--profile") && !profile) {
            if (!parse_u64(value, 5, &profile) || profile < 4) return usage("--profile must be 4 or 5");
        } else if (!strcmp(name, "--partition") && !partition) partition = value;
        else if (!strcmp(name, "--start") && !have_start) have_start = parse_u64(value, MAX_END_TICKS, &start);
        else if (!strcmp(name, "--step") && !have_step) have_step = parse_u64(value, MAX_END_TICKS, &step);
        else if (!strcmp(name, "--end") && !have_end) have_end = parse_u64(value, MAX_END_TICKS, &end);
        else if (!strcmp(name, "--buttons") && !buttons_text) buttons_text = value;
        else if (!strcmp(name, "--out-dir") && !out_dir) out_dir = value;
        else if (!strcmp(name, "--control") && !strcmp(control, "none")) control = value;
        else if (!strcmp(name, "--lifecycle") && !lifecycle) lifecycle = value;
        else if (!strcmp(name, "--at") && !have_at) have_at = parse_u64(value, MAX_END_TICKS, &at);
        else return usage("unknown or repeated argument");
    }
    size_t events = parse_buttons(buttons_text, buttons);
    if (!fixture || !partition || !out_dir || !profile || !have_start || !have_step || !have_end || step < 1 ||
        events == 0) return usage("required: --fixture --profile --partition --start --step --end --buttons --out-dir");
    int irregular = !strcmp(partition, "irregular");
    if (!irregular && strcmp(partition, "regular")) return usage("--partition must be regular or irregular");
    int no_drain = !strcmp(control, "no-drain");
    if (!no_drain && strcmp(control, "none")) return usage("unknown control");
    if (no_drain && profile != 5) return usage("--control no-drain needs profile 5");
    /* end <= 2^24 and start, step <= 2^24, so start + 15 * step cannot overflow uint64. */
    uint64_t last_event = start + (uint64_t)(events - 1U) * step;
    if (last_event > end) return usage("end precedes the last event tick");
    int reload = lifecycle && !strcmp(lifecycle, "reload");
    if (lifecycle && !reload && strcmp(lifecycle, "reset")) return usage("--lifecycle must be reset or reload");
    if (!lifecycle != !have_at) return usage("--lifecycle and --at go together");
    if (lifecycle && (profile != 5 || no_drain || at == 0 || at >= end))
        return usage("--lifecycle needs profile 5, no control and 0 < --at < --end");
    life.operation = lifecycle ? (reload ? "reload" : "reset") : NULL;

    struct stat st;
    int fd = open(fixture, O_RDONLY | O_NONBLOCK);
    if (fd < 0 || fstat(fd, &st) || !S_ISREG(st.st_mode) || st.st_size <= 0 ||
        (uint64_t)st.st_size > sizeof image || st.st_size % 2) {
        if (fd >= 0) close(fd);
        return fail("image_admission", 0, 0, 0);
    }
    size_t size = (size_t)st.st_size;
    for (size_t n = 0; n < size;) {
        ssize_t r = read(fd, image + n, size - n);
        if (r <= 0) {
            close(fd);
            return fail("image_read", 0, 0, 0);
        }
        n += (size_t)r;
    }
    uint8_t extra;
    ssize_t grown = read(fd, &extra, 1);
    close(fd);
    if (grown != 0) return fail("image_changed", 0, 0, 0);
    image_size = size;
    int dir = open(out_dir, O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
    if (dir < 0) return fail("output", 0, 0, 0);
    frame_buffer = malloc(FRAME_BYTES);
    if (lifecycle) {
        sound_ram = malloc(SOUND_RAM_BYTES);
        registers = malloc(REGISTER_BYTES);
    }
    if (!frame_buffer || (lifecycle && (!sound_ram || !registers))) {
        close(dir);
        free(frame_buffer);
        free(sound_ram);
        free(registers);
        return fail("heap_buffer", 0, 0, 0);
    }

    vs_instance *m = NULL;
    int ok = 0;
    run_plan plan = {.events = events, .checkpoints = events + (end != last_event), .end = end, .profile = profile,
                     .irregular = irregular, .no_drain = no_drain};
    if (vs_instance_create(profile == 5 ? VS_PROFILE_DIRECT_LOAD_AUDIO : VS_PROFILE_DIRECT_LOAD_GRAPHICS, &m) != VS_OK)
        goto done;
    failure = "load";
    if (vs_instance_load_direct(m, image, size, VS_DIRECT_LOAD_DEFAULT_ADDRESS, VS_DIRECT_LOAD_DEFAULT_ADDRESS) != VS_OK)
        goto done;
    for (size_t k = 0; k < events; k++) {
        plan.schedule[k].timestamp = start + (uint64_t)k * step;
        plan.schedule[k].buttons = buttons[k];
    }
    /* At most 16 events, all scheduled before the run reaches the first event tick. */
    failure = "schedule_input";
    if (vs_instance_schedule_input(m, plan.schedule, events) != VS_OK) goto done;
    /* A lifecycle run stops at --at without checkpoints, then reruns the whole schedule from tick 0. */
    if (lifecycle && (!run_to(m, &plan, at, 0, dir) || !lifecycle_operation(m, &plan, reload))) goto done;
    if (!run_to(m, &plan, end, 1, dir)) goto done;
    failure = "output";
    if (video_fd < 0 || close(video_fd) != 0) {
        video_fd = -1;
        goto done;
    }
    video_fd = -1;
    ok = (profile != 5 || write_wav(dir)) && write_run(dir, profile, partition);
done:
    if (video_fd >= 0) close(video_fd);
    close(dir);
    free(frame_buffer);
    free(sound_ram);
    free(registers);
    if (m) vs_instance_destroy(&m);
    if (reported) return 1;
    if (!ok) return fail(failure, ticks, (unsigned)last_result.fault_kind, last_result.fault_pc);
    printf("consumer: ok frames=%" PRIu64 "\n", frames);
    return 0;
}
