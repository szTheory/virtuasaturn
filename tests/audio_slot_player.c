/* Public-API image player for profile 5 (direct-load SCSP audio).
 * Links only the public library; every observation goes through core.h.
 *
 * usage: audio_slot_player --image PATH --frames N --schedule regular|irregular|tiny
 *        audio_slot_player --script PATH --frames N
 *
 * Loads PATH (a regular file of at most 65536 bytes) at 0x06004000 with entry
 * 0x06004000, advances until exactly N*512 ticks or the first stop other than
 * budget exhaustion, and drains often enough that the 256-frame FIFO preflight
 * never refuses:
 *   regular    4096-tick advances, drain after each;
 *   irregular  the repeating chunks 3,1,17,2,31, drain whenever the tick count
 *              crosses a multiple of 4096;
 *   tiny       1-tick advances, drain whenever it crosses a multiple of 8192.
 * The last chunk is truncated to the total. Prints one "frame I L R" line per
 * drained frame in id order, then "end ticks=T frames=N stop=S fault=K pc=P
 * address=A" (pc and address are 0x%08x when valid, else none). Exit 0 after
 * printing; exit 2 with one stderr line on bad arguments, an unreadable image,
 * any API status other than VS_OK or a first_frame_id gap. N is 1..2000, so
 * stdout stays under 51,000 bytes (a frame line is at most 25 bytes).
 *
 * Script mode (plan 16-06 script contract; the slot oracle authors every script and owns every
 * expected value) encodes a text file of at most 16 KiB and 400 ops into guest code at the same
 * base and runs it with the regular schedule. Ops start at tick 1 (one tick per dispatch):
 *   w ADDR VALUE  0x + 1..8 / 1..4 hex digits: MOV.L @(disp,PC),R1; MOV.L @(disp,PC),R0;
 *                 MOV.W R0,@R1 -- three ticks, the store on the third;
 *   n COUNT       decimal 1..1000000, no leading zero: exactly COUNT ticks with no store. COUNT < 5
 *                 emits COUNT NOPs. Otherwise MOV.L @(disp,PC),R2 loads K = (COUNT-2)/3 and MOV #0,R3
 *                 clears R3 (2 ticks), the loop ADD #-1,R2; CMP/EQ R3,R2; BF loop runs K times
 *                 (3K ticks) and (COUNT-2)%3 NOPs pad, so 2 + 3K + pad == COUNT;
 *   p             BRA over the pending literal pool with a NOP in the delay slot: exactly two ticks;
 *   # comments and blank lines are ignored.
 * After the last op the program is BRA-self with a NOP delay slot, followed by the final pool. The
 * player never inserts a pool itself, so tick ordinals are fixed by the ops; a literal beyond the
 * 255-longword MOV.L reach is refused (exit 2, script_literal_range), as are malformed lines
 * (script_syntax:<line>), more than 400 ops (script_op_limit) and code-array overflow. */
#include "virtuasaturn/core.h"
#include <fcntl.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define BASE UINT32_C(0x06004000)
#define TICKS_PER_FRAME UINT64_C(512)
#define MAX_FRAMES UINT64_C(2000)
#define DRAIN_CAPACITY 256U
#define SCRIPT_LIMIT 16384U
#define SCRIPT_OPS 400U
#define BURN_LIMIT UINT32_C(1000000)
#define CODE_WORDS 16384U
#define LITERAL_SLOTS 1024U

enum { SCHEDULE_REGULAR, SCHEDULE_IRREGULAR, SCHEDULE_TINY };

static uint8_t image[VS_DIRECT_LOAD_IMAGE_CAPACITY];
static int16_t samples[2 * MAX_FRAMES];
static int16_t drained[2 * DRAIN_CAPACITY];
static char script[SCRIPT_LIMIT];
static uint16_t code[CODE_WORDS];
static size_t code_count, pool_count, pool_loads[LITERAL_SLOTS];
static uint32_t pool_values[LITERAL_SLOTS];

static const char *const stop_names[] = {"budget_exhausted", "no_image", "waiting_for_interrupt", "guest_fault"};
static const char *const fault_names[] = {
    "none", "fetch_alignment", "fetch_range", "data_alignment", "data_range", "unknown_opcode",
    "illegal_delay_slot", "unsupported_instruction", "graphics_command", "graphics_configuration",
    "graphics_range", "graphics_transition", "graphics_limit", "audio_access_width", "audio_unadmitted",
    "audio_uninitialized", "audio_unsupported"};

static int fail(const char *code)
{
    fprintf(stderr, "audio_slot_player: %s\n", code);
    return 2;
}

static uint64_t chunk_for(int schedule, uint64_t call)
{
    static const uint64_t irregular[] = {3, 1, 17, 2, 31};
    if (schedule == SCHEDULE_REGULAR) return 4096;
    if (schedule == SCHEDULE_TINY) return 1;
    return irregular[call % 5];
}

/* Decimal 1..2000 without sign, leading zero or trailing text. */
static int parse_frames(const char *text, uint64_t *out)
{
    uint64_t value = 0;
    size_t length = strlen(text);
    if (length == 0 || length > 4 || text[0] < '1' || text[0] > '9') return 0;
    for (size_t i = 0; i < length; ++i) {
        if (text[i] < '0' || text[i] > '9') return 0;
        value = value * 10 + (uint64_t)(text[i] - '0');
    }
    if (value < 1 || value > MAX_FRAMES) return 0;
    *out = value;
    return 1;
}

/* Bounded read of one regular file into buffer; refuses oversized or changing input. */
static int read_regular(const char *path, void *buffer, size_t capacity, size_t *out_size)
{
    struct stat info;
    int ok = 0;
    const int fd = open(path, O_RDONLY | O_NONBLOCK);
    if (fd < 0) return 0;
    if (fstat(fd, &info) == 0 && S_ISREG(info.st_mode) && info.st_size >= 0 &&
        (uint64_t)info.st_size <= capacity) {
        const size_t size = (size_t)info.st_size;
        size_t done = 0;
        while (done < size) {
            const ssize_t got = read(fd, (uint8_t *)buffer + done, size - done);
            if (got <= 0) break;
            done += (size_t)got;
        }
        uint8_t extra;
        if (done == size && read(fd, &extra, 1) == 0) {
            *out_size = size;
            ok = 1;
        }
    }
    close(fd);
    return ok;
}

/* Bounded read of the image; refuses empty, odd-sized, oversized or changing input. */
static int read_image(const char *path, size_t *out_size)
{
    return read_regular(path, image, sizeof image, out_size) && *out_size > 0 && (*out_size & 1U) == 0;
}

static int emit(uint16_t word)
{
    if (code_count >= CODE_WORDS) return 0;
    code[code_count++] = word;
    return 1;
}

/* MOV.L @(disp,PC),Rn whose displacement place_pool patches. */
static int emit_literal(unsigned reg, uint32_t value)
{
    if (pool_count >= LITERAL_SLOTS) return 0;
    pool_loads[pool_count] = code_count;
    pool_values[pool_count++] = value;
    return emit((uint16_t)(0xd000U | (reg << 8)));
}

/* Places the pending literals at the cursor, longword aligned, and patches each load. */
static const char *place_pool(void)
{
    if ((code_count & 1U) != 0 && !emit(0x0009)) return "script_code_capacity";
    for (size_t i = 0; i < pool_count; ++i) {
        const uint32_t target = BASE + (uint32_t)(code_count * 2U);
        const uint32_t origin = (BASE + (uint32_t)(pool_loads[i] * 2U) + 4U) & ~UINT32_C(3);
        const uint32_t disp = (target - origin) / 4U;
        if (disp > 255U) return "script_literal_range";
        code[pool_loads[i]] |= (uint16_t)disp;
        if (!emit((uint16_t)(pool_values[i] >> 16)) || !emit((uint16_t)pool_values[i]))
            return "script_code_capacity";
    }
    pool_count = 0;
    return NULL;
}

/* The p op: BRA (disp = words skipped after the delay slot), NOP, then the pool. */
static const char *flush_pool(void)
{
    const size_t skip = ((code_count + 2U) & 1U) + 2U * pool_count;
    if (skip > 0x7ffU) return "script_literal_range";
    if (!emit((uint16_t)(0xa000U | skip)) || !emit(0x0009)) return "script_code_capacity";
    return place_pool();
}

/* The n op; see the tick arithmetic in the header comment. */
static const char *emit_burn(uint32_t count)
{
    uint32_t pad = count;
    if (count >= 5U) {
        if (!emit_literal(2U, (count - 2U) / 3U) || !emit(0xe300) || !emit(0x72ff) || !emit(0x3230) ||
            !emit(0x8bfc))
            return "script_code_capacity";
        pad = (count - 2U) % 3U;
    }
    for (uint32_t i = 0; i < pad; ++i)
        if (!emit(0x0009)) return "script_code_capacity";
    return NULL;
}

static int hex_field(const char *text, size_t length, size_t digits, uint32_t *out)
{
    uint32_t value = 0;
    if (length < 3 || length > 2U + digits || text[0] != '0' || text[1] != 'x') return 0;
    for (size_t i = 2; i < length; ++i) {
        const char c = text[i];
        uint32_t digit;
        if (c >= '0' && c <= '9') digit = (uint32_t)(c - '0');
        else if (c >= 'a' && c <= 'f') digit = (uint32_t)(c - 'a') + 10U;
        else if (c >= 'A' && c <= 'F') digit = (uint32_t)(c - 'A') + 10U;
        else return 0;
        value = value * 16U + digit;
    }
    *out = value;
    return 1;
}

static int decimal_field(const char *text, size_t length, uint32_t *out)
{
    uint32_t value = 0;
    if (length == 0 || length > 7 || text[0] < '1' || text[0] > '9') return 0;
    for (size_t i = 0; i < length; ++i) {
        if (text[i] < '0' || text[i] > '9') return 0;
        value = value * 10U + (uint32_t)(text[i] - '0');
    }
    if (value > BURN_LIMIT) return 0;
    *out = value;
    return 1;
}

/* One op line; NULL on success, "script_syntax" for a malformed line, else an encoding failure. */
static const char *encode_op(const char *line, size_t length)
{
    uint32_t address, value;
    if (length == 1 && line[0] == 'p') return flush_pool();
    if (length > 2 && line[0] == 'n' && line[1] == ' ') {
        if (!decimal_field(line + 2, length - 2, &value)) return "script_syntax";
        return emit_burn(value);
    }
    if (length > 2 && line[0] == 'w' && line[1] == ' ') {
        const char *field = line + 2;
        const char *space = memchr(field, ' ', length - 2);
        if (space == NULL || !hex_field(field, (size_t)(space - field), 8, &address) ||
            !hex_field(space + 1, length - 2 - (size_t)(space - field) - 1, 4, &value))
            return "script_syntax";
        if (!emit_literal(1U, address) || !emit_literal(0U, value) || !emit(0x2101)) return "script_code_capacity";
        return NULL;
    }
    return "script_syntax";
}

/* Encodes script[0..size) into code[]; on failure *line names the 1-based line reached. */
static const char *encode_script(size_t size, size_t *line)
{
    size_t start = 0, ops = 0;
    code_count = pool_count = 0;
    *line = 0;
    while (start < size) {
        const char *text = script + start;
        const char *newline = memchr(text, '\n', size - start);
        const size_t length = newline != NULL ? (size_t)(newline - text) : size - start;
        start += length + 1U;
        ++*line;
        if (length == 0 || text[0] == '#') continue;
        if (++ops > SCRIPT_OPS) return "script_op_limit";
        const char *error = encode_op(text, length);
        if (error != NULL) return error;
    }
    if (!emit(0xaffe) || !emit(0x0009)) return "script_code_capacity"; /* BRA-self, NOP */
    return place_pool();
}

/* Reads and encodes the script into image; NULL on success, else the stderr code. */
static const char *load_script(const char *path, size_t *out_size)
{
    static char message[48];
    size_t size = 0, line = 0;
    if (!read_regular(path, script, sizeof script, &size)) return "script_unreadable";
    const char *error = encode_script(size, &line);
    if (error != NULL && strcmp(error, "script_syntax") == 0) {
        (void)snprintf(message, sizeof message, "script_syntax:%zu", line);
        return message;
    }
    if (error != NULL) return error;
    if (code_count * 2U > sizeof image) return "script_code_capacity";
    for (size_t i = 0; i < code_count; ++i) {
        image[2 * i] = (uint8_t)(code[i] >> 8);
        image[2 * i + 1] = (uint8_t)code[i];
    }
    *out_size = code_count * 2U;
    return NULL;
}

/* Appends every pending frame; NULL on success, else the failure code. */
static const char *drain(vs_instance *m, uint64_t *count)
{
    vs_audio_read_info info;
    if (vs_instance_audio_read(m, drained, DRAIN_CAPACITY, &info) != VS_OK) return "audio_read_status";
    if (info.first_frame_id != *count) return "frame_id_gap";
    if (info.frames > DRAIN_CAPACITY || info.frames > MAX_FRAMES - *count) return "frame_capacity";
    memcpy(samples + 2 * *count, drained, (size_t)info.frames * 2 * sizeof drained[0]);
    *count += info.frames;
    return NULL;
}

static void print_valid(const char *name, uint32_t valid, uint32_t value)
{
    if (valid) printf(" %s=0x%08" PRIx32, name, value);
    else printf(" %s=none", name);
}

int main(int argc, char **argv)
{
    const char *path = NULL, *script_path = NULL, *frames_text = NULL, *schedule_text = NULL;
    for (int i = 1; i < argc; i += 2) {
        const char **slot = NULL;
        if (strcmp(argv[i], "--image") == 0) slot = &path;
        else if (strcmp(argv[i], "--script") == 0) slot = &script_path;
        else if (strcmp(argv[i], "--frames") == 0) slot = &frames_text;
        else if (strcmp(argv[i], "--schedule") == 0) slot = &schedule_text;
        if (slot == NULL || *slot != NULL || i + 1 >= argc) return fail("invalid_arguments");
        *slot = argv[i + 1];
    }
    uint64_t frame_target = 0;
    if ((path == NULL) == (script_path == NULL) || (schedule_text == NULL) != (script_path != NULL) ||
        frames_text == NULL || !parse_frames(frames_text, &frame_target))
        return fail("invalid_arguments");
    if (script_path != NULL) schedule_text = "regular"; /* script mode: 4096-tick advances, drain after each */
    int schedule;
    uint64_t interval;
    if (strcmp(schedule_text, "regular") == 0) { schedule = SCHEDULE_REGULAR; interval = 4096; }
    else if (strcmp(schedule_text, "irregular") == 0) { schedule = SCHEDULE_IRREGULAR; interval = 4096; }
    else if (strcmp(schedule_text, "tiny") == 0) { schedule = SCHEDULE_TINY; interval = 8192; }
    else return fail("invalid_arguments");
    size_t size = 0;
    if (path != NULL && !read_image(path, &size)) return fail("image_unreadable");
    if (script_path != NULL) {
        const char *error = load_script(script_path, &size);
        if (error != NULL) return fail(error);
    }

    vs_instance *m = NULL;
    if (vs_instance_create(VS_PROFILE_DIRECT_LOAD_AUDIO, &m) != VS_OK) return fail("create_status");
    if (vs_instance_load_direct(m, image, size, BASE, BASE) != VS_OK) {
        (void)vs_instance_destroy(&m);
        return fail("load_status");
    }
    const uint64_t tick_target = frame_target * TICKS_PER_FRAME;
    uint64_t ticks = 0, calls = 0, count = 0;
    vs_advance_result result;
    memset(&result, 0, sizeof result);
    const char *error = NULL;
    while (error == NULL && ticks < tick_target) {
        uint64_t chunk = chunk_for(schedule, calls++);
        const uint64_t previous = ticks;
        if (chunk > tick_target - ticks) chunk = tick_target - ticks;
        if (vs_instance_advance(m, chunk, &result) != VS_OK) { error = "advance_status"; break; }
        if (result.consumed_ticks > chunk) { error = "advance_overrun"; break; }
        ticks += result.consumed_ticks;
        if (ticks / interval != previous / interval) error = drain(m, &count);
        if (result.stop_reason != VS_ADVANCE_STOP_BUDGET_EXHAUSTED) break;
        if (result.consumed_ticks != chunk) error = "advance_short";
    }
    if (error == NULL) error = drain(m, &count);
    if (error == NULL && result.total_ticks != ticks) error = "tick_accounting";
    if (error == NULL && ((unsigned)result.stop_reason >= sizeof stop_names / sizeof stop_names[0] ||
                          (unsigned)result.fault_kind >= sizeof fault_names / sizeof fault_names[0]))
        error = "unknown_stop";
    if (vs_instance_destroy(&m) != VS_OK && error == NULL) error = "destroy_status";
    if (error != NULL) return fail(error);

    for (uint64_t i = 0; i < count; ++i)
        printf("frame %" PRIu64 " %d %d\n", i, (int)samples[2 * i], (int)samples[2 * i + 1]);
    printf("end ticks=%" PRIu64 " frames=%" PRIu64 " stop=%s fault=%s", ticks, count,
           stop_names[result.stop_reason], fault_names[result.fault_kind]);
    print_valid("pc", result.fault_pc_valid, result.fault_pc);
    print_valid("address", result.fault_address_valid, result.fault_address);
    printf("\n");
    if (fflush(stdout) != 0 || ferror(stdout)) return fail("stdout_write");
    return 0;
}
