/*
 * Internal retail boot probe (Phase 69, BOOT-01/BOOT-02/BOOT-03).
 *
 * Built only when VS_ENABLE_RETAIL_PROBE=ON. It is never installed, never a
 * CTest and never a release-tarball member. It constructs the retail instance
 * through the internal seam in src/retail.h, loads a caller-supplied BIOS,
 * resets from the vector and emits one deterministic JSON record.
 *
 * The record carries guest numbers and a descriptor digest only: no host path,
 * timestamp, byte dump, compiler identity or pointer value.
 */

#include "virtuasaturn/core.h"
#include "retail.h"
#include "sh2.h"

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
#define VS_INPUT_CLOSE(fd) close(fd)
#define VS_INPUT_IS_REGULAR(info) S_ISREG((info).st_mode)
#endif

#define PROBE_SCHEMA_VERSION 1
#define PROBE_DIGEST_CHARS 64U
/* A named cap keeps an owner typo from requesting an unbounded run. The real
 * descriptor asks for 600 frames. */
#define PROBE_MAX_FRAMES UINT64_C(100000)
#define PROBE_RECORD_CAPACITY ((size_t)1024)

typedef struct {
    int first_fault;
    char descriptor_sha256[PROBE_DIGEST_CHARS + 1U];
    uint32_t reset_pc;
    uint32_t reset_sp;
    vs_guest_fault_kind kind;
    vs_retail_stage stage;
    uint32_t pc;
    uint32_t address;
    uint64_t tick;
    uint64_t frames_observed;
    uint64_t ticks_per_frame;
    uint64_t ticks;
    uint64_t instructions;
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

    while (amount <= image_capacity) {
        vs_input_read_result count = VS_INPUT_READ(
            descriptor, image + amount, image_capacity + 1U - amount);
        if (count < 0) {
            if (errno == EINTR) continue;
            (void)fprintf(stderr, "virtuasaturn-probe: failed while reading BIOS image\n");
            (void)VS_INPUT_CLOSE(descriptor);
            return 0;
        }
        if (count == 0) break;
        amount += (size_t)count;
    }

    close_status = VS_INPUT_CLOSE(descriptor);
    if (close_status != 0) {
        (void)fprintf(stderr, "virtuasaturn-probe: failed while closing BIOS image\n");
        return 0;
    }
    if (amount > image_capacity) {
        (void)fprintf(stderr, "virtuasaturn-probe: BIOS image exceeds 512 KiB\n");
        return 0;
    }
    if (amount == 0) {
        (void)fprintf(stderr, "virtuasaturn-probe: BIOS image is empty\n");
        return 0;
    }

    *out_size = amount;
    return 1;
}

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

/* Minimal tracer mapping, replaced by the full taxonomy in plan 02: the
 * measured 0xFFFFFFE0 access is in the SH-2 on-chip block. */
static vs_retail_stage stage_for_fault_address(uint32_t address)
{
    if (address >= UINT32_C(0xFFFFFE00) && address <= UINT32_C(0xFFFFFFFF))
        return VS_RETAIL_STAGE_ON_CHIP;
    return VS_RETAIL_STAGE_UNMODELED;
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

static int emit_record(const char *path, const probe_record *record)
{
    char buffer[PROBE_RECORD_CAPACITY];
    size_t length = 0;
    FILE *file;
    int ok;

    ok = append_text(buffer, sizeof buffer, &length, "{\"schema_version\":") &&
         append_format(buffer, sizeof buffer, &length, "%d", PROBE_SCHEMA_VERSION) &&
         append_text(buffer, sizeof buffer, &length, ",\"profile\":\"retail\",") &&
         append_text(buffer, sizeof buffer, &length, "\"descriptor_sha256\":\"") &&
         append_text(buffer, sizeof buffer, &length, record->descriptor_sha256) &&
         append_text(buffer, sizeof buffer, &length, "\",") &&
         append_format(buffer, sizeof buffer, &length, "\"reset_pc\":%" PRIu32 ",",
                       record->reset_pc) &&
         append_format(buffer, sizeof buffer, &length, "\"reset_sp\":%" PRIu32 ",",
                       record->reset_sp);
    if (!ok) return 0;

    if (record->first_fault) {
        ok = append_text(buffer, sizeof buffer, &length, "\"outcome\":\"first_fault\",") &&
             append_text(buffer, sizeof buffer, &length, "\"first_fault\":{\"kind\":\"") &&
             append_text(buffer, sizeof buffer, &length, fault_kind_name(record->kind)) &&
             append_text(buffer, sizeof buffer, &length, "\",\"stage\":\"") &&
             append_text(buffer, sizeof buffer, &length, retail_stage_name(record->stage)) &&
             append_text(buffer, sizeof buffer, &length, "\",") &&
             append_format(buffer, sizeof buffer, &length, "\"pc\":%" PRIu32 ",",
                           record->pc) &&
             append_format(buffer, sizeof buffer, &length, "\"address\":%" PRIu32 ",",
                           record->address) &&
             append_format(buffer, sizeof buffer, &length, "\"tick\":%" PRIu64 "},",
                           record->tick);
    } else {
        ok = append_text(buffer, sizeof buffer, &length, "\"outcome\":\"stall\",") &&
             append_text(buffer, sizeof buffer, &length, "\"first_fault\":null,");
    }
    if (!ok) return 0;

    ok = append_text(buffer, sizeof buffer, &length, "\"stall\":null,") &&
         append_text(buffer, sizeof buffer, &length, "\"frame_sha256\":[],") &&
         append_format(buffer, sizeof buffer, &length, "\"frames_observed\":%" PRIu64 ",",
                       record->frames_observed) &&
         append_format(buffer, sizeof buffer, &length, "\"ticks_per_frame\":%" PRIu64 ",",
                       record->ticks_per_frame) &&
         append_format(buffer, sizeof buffer, &length, "\"ticks\":%" PRIu64 ",",
                       record->ticks) &&
         append_format(buffer, sizeof buffer, &length, "\"instructions\":%" PRIu64 "}\n",
                       record->instructions);
    if (!ok) return 0;

    file = fopen(path, "wb");
    if (file == NULL) {
        (void)fprintf(stderr, "virtuasaturn-probe: could not open record output\n");
        return 0;
    }
    ok = fwrite(buffer, 1, length, file) == length;
    if (fclose(file) != 0) ok = 0;
    if (ok == 0) {
        (void)fprintf(stderr, "virtuasaturn-probe: failed while writing record output\n");
        (void)remove(path);
    }
    return ok;
}

static int run_probe(const char *bios_path, const char *digest, uint64_t max_frames,
                     probe_record *record)
{
    uint8_t *bios = NULL;
    size_t bios_size = 0;
    vs_instance *instance = NULL;
    vs_cpu_state state;
    vs_fault_history history;
    vs_advance_result last = {0};
    uint64_t budget;
    uint64_t remaining;
    size_t index;
    int result = 0;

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
    if (vs_retail_cpu_state_get(instance, &state) != VS_OK) {
        (void)fprintf(stderr, "virtuasaturn-probe: could not read CPU state\n");
        goto done;
    }

    record->reset_pc = state.pc;
    record->reset_sp = state.registers[15];
    record->ticks_per_frame = VS_RETAIL_TICKS_PER_FRAME;

    if (max_frames > UINT64_MAX / VS_RETAIL_TICKS_PER_FRAME) {
        (void)fprintf(stderr, "virtuasaturn-probe: frame budget overflows the tick counter\n");
        goto done;
    }
    budget = max_frames * VS_RETAIL_TICKS_PER_FRAME;
    remaining = budget;
    while (remaining != 0U) {
        const uint64_t chunk = remaining < VS_DIRECT_LOAD_TICKS_PER_CALL ?
            remaining : VS_DIRECT_LOAD_TICKS_PER_CALL;
        const vs_status status = vs_instance_advance(instance, chunk, &last);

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
        remaining -= last.consumed_ticks;
        if (last.stop_reason != VS_ADVANCE_STOP_BUDGET_EXHAUSTED || remaining == 0U) break;
    }

    record->ticks = last.total_ticks;
    record->frames_observed = last.total_ticks / VS_RETAIL_TICKS_PER_FRAME;
    record->instructions = last.total_instructions;

    if (vs_instance_fault_history_get(instance, &history) != VS_OK) {
        (void)fprintf(stderr, "virtuasaturn-probe: could not read fault history\n");
        goto done;
    }
    if (history.count != 0U) {
        const vs_fault_event *event = &history.events[0];

        record->first_fault = 1;
        record->kind = event->kind;
        record->stage = stage_for_fault_address(event->address_valid != 0U ?
                                                event->address : 0U);
        record->pc = event->pc;
        record->address = event->address;
        record->tick = event->tick;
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
                  "--max-frames 0..%" PRIu64 " --record PATH | --map-self-test)\n",
                  PROBE_MAX_FRAMES);
    return 2;
}

static int probe_main(int argc, char **argv)
{
    const char *bios_path = NULL;
    const char *digest = NULL;
    const char *record_path = NULL;
    probe_record record = {0};
    uint64_t max_frames = 0;
    int have_max_frames = 0;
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
            if (!parse_u64(argv[index], &max_frames) || max_frames > PROBE_MAX_FRAMES)
                return usage_error();
            have_max_frames = 1;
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

    if (!run_probe(bios_path, digest, max_frames, &record)) return 1;
    if (!emit_record(record_path, &record)) return 1;

    if (record.first_fault) {
        (void)printf("virtuasaturn-probe: outcome=first_fault kind=%s stage=%s tick=%" PRIu64 "\n",
                     fault_kind_name(record.kind), retail_stage_name(record.stage), record.tick);
    } else {
        (void)printf("virtuasaturn-probe: outcome=stall ticks=%" PRIu64 "\n", record.ticks);
    }
    return fflush(stdout) == 0 && ferror(stdout) == 0 ? 0 : 1;
}

#define PROBE_MAP_CHECKS 8U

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

int main(int argc, char **argv)
{
    if (argc < 2) return usage_error();
    if (argc == 2 && strcmp(argv[1], "--map-self-test") == 0) return map_self_test();
    return probe_main(argc - 1, argv + 1);
}
