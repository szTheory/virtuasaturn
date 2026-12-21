#include "libretro.h"

#include "virtuasaturn/core.h"

#include <dlfcn.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define VS_SMOKE_WIDTH 320U
#define VS_SMOKE_HEIGHT 224U
#define VS_SMOKE_PIXELS ((size_t)VS_SMOKE_WIDTH * (size_t)VS_SMOKE_HEIGHT)
#define VS_SMOKE_PITCH (VS_SMOKE_WIDTH * 2U)
#define VS_SMOKE_RGB555_BYTES (VS_SMOKE_PIXELS * 2U)
#define VS_SMOKE_TICKS_PER_FRAME UINT64_C(269312)
#define VS_SMOKE_FIXTURE_BYTES 9024U
#define VS_SMOKE_AUDIO_FRAMES 526U
#define VS_SMOKE_RECORD_ADDRESS UINT32_C(0x06020400)
/* The committed 16-frame reference: a 44-byte canonical header plus 16 * 526
 * S16 stereo frames (8,416 frames, 33,664 PCM bytes). */
#define VS_SMOKE_WAV_BYTES 33708U
#define VS_SMOKE_PCM_BYTES 33664U
#define VS_SMOKE_WAV_DATA_OFFSET 44U
/* The committed core metadata is a small text file. The read is capped one byte
 * below the buffer so the text is always null-terminated. */
#define VS_SMOKE_INFO_BYTES 4096U
/* The 60-second soak: 3,590 = round(60 s * 59.83 fps) and 1,888,340 =
 * 3,590 * 526 submitted frames. */
#define VS_SMOKE_SOAK_RUNS 3590U
#define VS_SMOKE_SOAK_FRAMES (VS_SMOKE_SOAK_RUNS * VS_SMOKE_AUDIO_FRAMES)

/* One synthetic frame is 65 chunks of 4,096 plus one chunk of 3,072 ticks. */
_Static_assert(269312U == 65U * 4096U + 3072U, "frame quantum");

#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            (void)fprintf(stderr, "libretro_smoke:%d: check failed: %s\n", __LINE__, #condition); \
            return 1; \
        } \
    } while (0)

static void (*p_retro_init)(void);
static void (*p_retro_deinit)(void);
static unsigned (*p_retro_api_version)(void);
static void (*p_retro_get_system_info)(struct retro_system_info *);
static void (*p_retro_get_system_av_info)(struct retro_system_av_info *);
static void (*p_retro_set_environment)(retro_environment_t);
static void (*p_retro_set_video_refresh)(retro_video_refresh_t);
static void (*p_retro_set_audio_sample)(retro_audio_sample_t);
static void (*p_retro_set_audio_sample_batch)(retro_audio_sample_batch_t);
static void (*p_retro_set_input_poll)(retro_input_poll_t);
static void (*p_retro_set_input_state)(retro_input_state_t);
static void (*p_retro_set_controller_port_device)(unsigned, unsigned);
static bool (*p_retro_load_game)(const struct retro_game_info *);
static bool (*p_retro_load_game_special)(unsigned, const struct retro_game_info *, size_t);
static void (*p_retro_unload_game)(void);
static void (*p_retro_run)(void);
static void (*p_retro_reset)(void);
static unsigned (*p_retro_get_region)(void);
static size_t (*p_retro_serialize_size)(void);
static bool (*p_retro_serialize)(void *, size_t);
static bool (*p_retro_unserialize)(const void *, size_t);
static void *(*p_retro_get_memory_data)(unsigned);
static size_t (*p_retro_get_memory_size)(unsigned);
static void (*p_retro_cheat_reset)(void);
static void (*p_retro_cheat_set)(unsigned, bool, const char *);

static unsigned g_pixel_format_calls;
static bool g_pixel_format_rgb565;
static unsigned g_input_descriptor_count;
static unsigned g_video_frames;
static unsigned g_video_shape_errors;
static const void *g_last_video_data;
static unsigned g_input_polls;
static unsigned g_audio_samples;
static unsigned g_audio_batch_calls;

static unsigned g_message_count;
static char g_last_message[256];

/* Core-option stub state: the captured V2 definitions and a controllable
 * GET_VARIABLE answer. g_option_found == 0 models an unset option. */
static const struct retro_core_options_v2 *g_captured_options;
static const char *g_option_value;
static int g_option_found;

/* Independent RetroPad-id -> Saturn-bit table, written from the documented
 * mapping rather than read from the wrapper. Saturn A is RetroPad B (id 0). */
static const struct {
    unsigned retro_id;
    uint32_t saturn_bit;
} g_test_pad_map[] = {
    {RETRO_DEVICE_ID_JOYPAD_UP,    0U},
    {RETRO_DEVICE_ID_JOYPAD_DOWN,  1U},
    {RETRO_DEVICE_ID_JOYPAD_LEFT,  2U},
    {RETRO_DEVICE_ID_JOYPAD_RIGHT, 3U},
    {RETRO_DEVICE_ID_JOYPAD_START, 4U},
    {RETRO_DEVICE_ID_JOYPAD_B,     5U},  /* Saturn A */
    {RETRO_DEVICE_ID_JOYPAD_A,     6U},  /* Saturn B */
    {RETRO_DEVICE_ID_JOYPAD_R,     7U},
    {RETRO_DEVICE_ID_JOYPAD_Y,     8U},
    {RETRO_DEVICE_ID_JOYPAD_X,     9U},
    {RETRO_DEVICE_ID_JOYPAD_L,    10U},
    {RETRO_DEVICE_ID_JOYPAD_L2,   11U},
    {RETRO_DEVICE_ID_JOYPAD_R2,   12U},
};

static uint32_t g_pad_mask;
static unsigned g_input_state_calls;
static unsigned g_input_shape_errors;
static size_t g_audio_frames;
static size_t g_audio_batch_frames;
static int16_t g_audio_capture[VS_SMOKE_AUDIO_FRAMES * 2U];
/* Frames captured by the per-sample fallback callback. The values are compared
 * against the WAV data chunk so the fallback path is value-checked, not merely
 * count-checked. */
static size_t g_audio_sample_frames;
/* Optional short-accept simulation for the batch callback: 0 accepts every
 * offered frame; a nonzero limit accepts that many and forces the wrapper to
 * resubmit the unaccepted tail. */
static size_t g_batch_accept_limit;
static unsigned g_batch_short_calls;

/* The WAV comparison accumulates every submitted frame across the 16-run
 * sequence into one bounded buffer and compares it against the parsed data
 * chunk. g_capture_total gates the accumulation so the other blocks keep their
 * per-run capture semantics. */
static uint8_t g_wav_bytes[VS_SMOKE_WAV_BYTES];
static size_t g_wav_size;
static const uint8_t *g_wav_data;
static size_t g_wav_data_bytes;
static uint8_t g_audio_total[VS_SMOKE_PCM_BYTES];
static size_t g_audio_total_bytes;
static unsigned g_capture_overflow;
static int g_capture_total;

static unsigned g_descriptor_ids[13];
static char g_descriptor_text[13][16];
static uint64_t g_reference_tick;

/* Each presented frame is copied here; g_previous_video holds the frame that
 * was presented before it, so a run can be checked for duplication. */
static uint16_t g_video_snapshot[VS_SMOKE_PIXELS];
static uint16_t g_previous_video[VS_SMOKE_PIXELS];

static uint8_t g_fixture[VS_DIRECT_LOAD_IMAGE_CAPACITY];
static size_t g_fixture_size;

/* Optional build-tree fixtures for profiles 6-8 and the optional profile-9
 * demo. Each has its own buffer so the profile-5 demo bytes are never
 * overwritten by another profile's content. */
static uint8_t g_fixture6[VS_DIRECT_LOAD_IMAGE_CAPACITY];
static size_t g_fixture6_size;
static int g_fixture6_supplied;
static uint8_t g_fixture7[VS_DIRECT_LOAD_IMAGE_CAPACITY];
static size_t g_fixture7_size;
static int g_fixture7_supplied;
static uint8_t g_fixture8[VS_DIRECT_LOAD_IMAGE_CAPACITY];
static size_t g_fixture8_size;
static int g_fixture8_supplied;
static uint8_t g_demo9[VS_DIRECT_LOAD_IMAGE_CAPACITY];
static size_t g_demo9_size;
static int g_demo9_supplied;
static uint8_t g_demo11[VS_DIRECT_LOAD_IMAGE_CAPACITY];
static size_t g_demo11_size;
static int g_demo11_supplied;
static uint8_t g_demo12[VS_DIRECT_LOAD_IMAGE_CAPACITY];
static size_t g_demo12_size;
static int g_demo12_supplied;

/* Bounded copy of the committed .info text; always null-terminated. */
static char g_info_text[VS_SMOKE_INFO_BYTES];
static size_t g_info_size;

static bool g_reject_pixel_format;
static uint8_t g_boundary_image[VS_DIRECT_LOAD_IMAGE_CAPACITY];

static uint8_t g_reference_rgb555[VS_SMOKE_RGB555_BYTES];
static uint16_t g_reference_rgb565[VS_SMOKE_PIXELS];

#define RESOLVE(handle, variable, name) \
    do { \
        void *symbol = dlsym((handle), (name)); \
        if (symbol == NULL) { \
            (void)fprintf(stderr, "libretro_smoke: missing symbol %s\n", (name)); \
            (void)dlclose(handle); \
            return 1; \
        } \
        (void)memcpy(&(variable), &symbol, sizeof(variable)); \
    } while (0)

static bool environment_callback(unsigned cmd, void *data)
{
    if (cmd == RETRO_ENVIRONMENT_SET_PIXEL_FORMAT) {
        const enum retro_pixel_format *format = (const enum retro_pixel_format *)data;

        if (format == NULL) {
            return false;
        }
        ++g_pixel_format_calls;
        if (g_reject_pixel_format) {
            return false;
        }
        g_pixel_format_rgb565 = (*format == RETRO_PIXEL_FORMAT_RGB565);
        return true;
    }
    if (cmd == RETRO_ENVIRONMENT_SET_INPUT_DESCRIPTORS) {
        const struct retro_input_descriptor *descriptors =
            (const struct retro_input_descriptor *)data;
        unsigned count = 0U;
        unsigned index;

        if (descriptors == NULL) {
            return false;
        }
        while (descriptors[count].description != NULL) {
            ++count;
        }
        g_input_descriptor_count = count;
        for (index = 0U; index < count && index < 13U; ++index) {
            g_descriptor_ids[index] = descriptors[index].id;
            (void)snprintf(g_descriptor_text[index], sizeof g_descriptor_text[index],
                           "%s", descriptors[index].description);
        }
        return true;
    }
    if (cmd == RETRO_ENVIRONMENT_SET_MESSAGE) {
        const struct retro_message *message = (const struct retro_message *)data;

        ++g_message_count;
        if (message != NULL && message->msg != NULL) {
            (void)snprintf(g_last_message, sizeof g_last_message, "%s", message->msg);
        }
        return true;
    }
    if (cmd == RETRO_ENVIRONMENT_GET_CORE_OPTIONS_VERSION) {
        if (data == NULL) {
            return false;
        }
        *(unsigned *)data = 2U;
        return true;
    }
    if (cmd == RETRO_ENVIRONMENT_SET_CORE_OPTIONS_V2) {
        g_captured_options = (const struct retro_core_options_v2 *)data;
        return g_captured_options != NULL;
    }
    if (cmd == RETRO_ENVIRONMENT_GET_VARIABLE) {
        struct retro_variable *var = (struct retro_variable *)data;

        if (var == NULL) {
            return false;
        }
        var->value = g_option_value;
        return g_option_found != 0;
    }
    return false;
}

static void video_refresh_callback(const void *data, unsigned width, unsigned height, size_t pitch)
{
    ++g_video_frames;
    if (data == NULL || width != VS_SMOKE_WIDTH || height != VS_SMOKE_HEIGHT ||
        pitch != VS_SMOKE_PITCH) {
        ++g_video_shape_errors;
    }
    g_last_video_data = data;
    if (data != NULL && width == VS_SMOKE_WIDTH && height == VS_SMOKE_HEIGHT &&
        pitch == VS_SMOKE_PITCH) {
        (void)memcpy(g_previous_video, g_video_snapshot, sizeof g_video_snapshot);
        (void)memcpy(g_video_snapshot, data, sizeof g_video_snapshot);
    }
}

static void audio_sample_callback(int16_t left, int16_t right)
{
    if (g_audio_sample_frames < VS_SMOKE_AUDIO_FRAMES) {
        g_audio_capture[2U * g_audio_sample_frames] = left;
        g_audio_capture[2U * g_audio_sample_frames + 1U] = right;
        ++g_audio_sample_frames;
    }
    ++g_audio_samples;
}

static size_t audio_sample_batch_callback(const int16_t *data, size_t frames)
{
    size_t accepted = frames;

    ++g_audio_batch_calls;
    if (g_batch_accept_limit != 0U && accepted > g_batch_accept_limit) {
        accepted = g_batch_accept_limit;
        ++g_batch_short_calls;
    }
    g_audio_frames += accepted;
    g_audio_batch_frames = frames;
    if (data != NULL && accepted == frames && frames <= VS_SMOKE_AUDIO_FRAMES) {
        (void)memcpy(g_audio_capture, data, frames * 2U * sizeof(int16_t));
    }
    if (g_capture_total != 0) {
        const size_t bytes = accepted * 2U * sizeof(int16_t);

        if (data == NULL || g_audio_total_bytes + bytes > sizeof g_audio_total) {
            ++g_capture_overflow;
        } else {
            (void)memcpy(g_audio_total + g_audio_total_bytes, data, bytes);
            g_audio_total_bytes += bytes;
        }
    }
    return accepted;
}

static void input_poll_callback(void)
{
    ++g_input_polls;
}

static int16_t input_state_callback(unsigned port, unsigned device, unsigned index, unsigned id)
{
    size_t entry;

    ++g_input_state_calls;
    if (port != 0U || device != RETRO_DEVICE_JOYPAD || index != 0U) {
        ++g_input_shape_errors;
    }
    for (entry = 0U; entry < sizeof g_test_pad_map / sizeof g_test_pad_map[0]; ++entry) {
        if (g_test_pad_map[entry].retro_id == id) {
            return (int16_t)((g_pad_mask >> g_test_pad_map[entry].saturn_bit) & 1U);
        }
    }
    return 0;
}

static int check_system_info(void)
{
    struct retro_system_info info;

    (void)memset(&info, 0, sizeof info);
    p_retro_get_system_info(&info);
    CHECK(info.library_name != NULL && strcmp(info.library_name, "VirtuaSaturn") == 0);
    CHECK(info.library_version != NULL && strcmp(info.library_version, "0.3.3") == 0); // x-release-please-version
    CHECK(info.valid_extensions != NULL && strcmp(info.valid_extensions, "vsimg") == 0);
    CHECK(info.need_fullpath == false);
    CHECK(info.block_extract == false);
    return 0;
}

static int check_av_info(void)
{
    struct retro_system_av_info info;

    (void)memset(&info, 0, sizeof info);
    p_retro_get_system_av_info(&info);
    CHECK(info.geometry.base_width == 320U);
    CHECK(info.geometry.base_height == 224U);
    CHECK(info.geometry.max_width == 320U);
    CHECK(info.geometry.max_height == 224U);
    CHECK(info.geometry.aspect_ratio == 0.0f);
    CHECK(info.timing.fps == 59.83);
    CHECK(info.timing.sample_rate == 526.0 * 59.83);
    return 0;
}

static int frame_is_all_zero(const uint16_t *pixels)
{
    size_t index;

    if (pixels == NULL) {
        return 0;
    }
    for (index = 0U; index < VS_SMOKE_PIXELS; ++index) {
        if (pixels[index] != 0U) {
            return 0;
        }
    }
    return 1;
}

/* 32-bit FNV-1a over the presented RGB565 snapshot, using the same construction
 * as tests/sprite_profile_contract.c (offset basis 2166136261, prime 16777619).
 * The paired run asserts the no-input and Right digests differ and pins both
 * observed values in the manifest. */
static uint32_t frame_digest_fnv1a(const uint16_t *pixels)
{
    const uint8_t *bytes = (const uint8_t *)pixels;
    const size_t count = VS_SMOKE_PIXELS * sizeof(uint16_t);
    uint32_t hash = UINT32_C(2166136261);
    size_t index;

    for (index = 0U; index < count; ++index) {
        hash ^= (uint32_t)bytes[index];
        hash *= UINT32_C(16777619);
    }
    return hash;
}

static int check_black_frame(const uint16_t *pixels)
{
    if (frame_is_all_zero(pixels) != 0) {
        return 0;
    }
    (void)fprintf(stderr, "libretro_smoke: frame is not black\n");
    return 1;
}

/* PPM-algebra reference: expand each RGB555 channel to RGB24 with bit
 * replication, then recover the RGB565 fields by shifting back down. This is
 * independent of the wrapper's converter and fails if it swaps fields or
 * mis-expands green. */
static uint16_t reference_word_to_rgb565(uint16_t word)
{
    const uint16_t r5 = (uint16_t)(word & 0x1FU);
    const uint16_t g5 = (uint16_t)((word >> 5U) & 0x1FU);
    const uint16_t b5 = (uint16_t)((word >> 10U) & 0x1FU);
    const uint8_t r8 = (uint8_t)((r5 << 3U) | (r5 >> 2U));
    const uint8_t g8 = (uint8_t)((g5 << 3U) | (g5 >> 2U));
    const uint8_t b8 = (uint8_t)((b5 << 3U) | (b5 >> 2U));
    const uint16_t out_r5 = (uint16_t)(r8 >> 3U);
    const uint16_t out_g6 = (uint16_t)(g8 >> 2U);
    const uint16_t out_b5 = (uint16_t)(b8 >> 3U);

    return (uint16_t)((out_r5 << 11U) | (out_g6 << 5U) | out_b5);
}

static void reference_rgb555be_to_rgb565(const uint8_t *src, uint16_t *dst, size_t pixels)
{
    size_t index;

    for (index = 0U; index < pixels; ++index) {
        const uint16_t word = (uint16_t)(((uint16_t)src[2U * index] << 8U) |
                                         (uint16_t)src[2U * index + 1U]);

        dst[index] = reference_word_to_rgb565(word);
    }
}

static int check_reference_literals(void)
{
    CHECK(reference_word_to_rgb565(0x0000U) == 0x0000U);
    CHECK(reference_word_to_rgb565(0x7C00U) == 0x001FU);
    CHECK(reference_word_to_rgb565(0x7FFFU) == 0xFFFFU);
    CHECK(reference_word_to_rgb565(0x03FFU) == 0xFFE0U);
    CHECK(reference_word_to_rgb565(0x0421U) == 0x0841U);
    CHECK(reference_word_to_rgb565(0x03E0U) == 0x07E0U);
    return 0;
}

/* Bounded fixture read into a caller buffer. expected_size == 0 admits any
 * nonempty even size within capacity; a nonzero expected size is exact. A
 * supplied path that cannot be read or validated is an error the caller turns
 * into a failure (never a skip). */
static int load_fixture_into(const char *path, uint8_t *buffer, size_t capacity,
                             size_t expected_size, size_t *out_size)
{
    FILE *file;
    size_t read;

    file = fopen(path, "rb");
    if (file == NULL) {
        (void)fprintf(stderr, "libretro_smoke: could not open fixture %s\n", path);
        return 1;
    }
    read = fread(buffer, 1U, capacity, file);
    if (ferror(file) != 0 || fgetc(file) != EOF) {
        (void)fclose(file);
        (void)fprintf(stderr, "libretro_smoke: fixture read failed or is too large\n");
        return 1;
    }
    (void)fclose(file);
    if (read == 0U || read > capacity || (read % 2U) != 0U) {
        (void)fprintf(stderr, "libretro_smoke: fixture %s is empty, odd or too large\n", path);
        return 1;
    }
    if (expected_size != 0U && read != expected_size) {
        (void)fprintf(stderr, "libretro_smoke: fixture %s has %zu bytes, expected %zu\n",
                      path, read, expected_size);
        return 1;
    }
    *out_size = read;
    return 0;
}

static int load_fixture(const char *path)
{
    return load_fixture_into(path, g_fixture, sizeof g_fixture,
                             VS_SMOKE_FIXTURE_BYTES, &g_fixture_size);
}

static uint16_t read_le16(const uint8_t *bytes)
{
    return (uint16_t)((uint16_t)bytes[0] | ((uint16_t)bytes[1] << 8U));
}

static uint32_t read_le32(const uint8_t *bytes)
{
    return (uint32_t)bytes[0] | ((uint32_t)bytes[1] << 8U) |
           ((uint32_t)bytes[2] << 16U) | ((uint32_t)bytes[3] << 24U);
}

/* Bounded read of the committed 16-frame reference. The file is never trusted:
 * the read is capped at the pinned size, and the RIFF/WAVE/fmt/data structure,
 * PCM format, channel count, bit depth, header rate and data size are all
 * re-derived from the bytes. g_wav_data points at the parsed data chunk. */
static int load_wav(const char *path)
{
    FILE *file;
    size_t read;

    file = fopen(path, "rb");
    if (file == NULL) {
        (void)fprintf(stderr, "libretro_smoke: could not open WAV %s\n", path);
        return 1;
    }
    read = fread(g_wav_bytes, 1U, sizeof g_wav_bytes, file);
    if (ferror(file) != 0 || fgetc(file) != EOF) {
        (void)fclose(file);
        (void)fprintf(stderr, "libretro_smoke: WAV read failed or is too large\n");
        return 1;
    }
    (void)fclose(file);
    g_wav_size = read;
    CHECK(g_wav_size == VS_SMOKE_WAV_BYTES);
    CHECK(memcmp(g_wav_bytes, "RIFF", 4U) == 0);
    CHECK(memcmp(g_wav_bytes + 8U, "WAVE", 4U) == 0);
    CHECK(memcmp(g_wav_bytes + 12U, "fmt ", 4U) == 0);
    CHECK(read_le32(g_wav_bytes + 16U) == 16U);
    CHECK(read_le16(g_wav_bytes + 20U) == 1U);
    CHECK(read_le16(g_wav_bytes + 22U) == 2U);
    CHECK(read_le32(g_wav_bytes + 24U) == 44100U);
    CHECK(read_le16(g_wav_bytes + 34U) == 16U);
    CHECK(memcmp(g_wav_bytes + 36U, "data", 4U) == 0);
    g_wav_data_bytes = (size_t)read_le32(g_wav_bytes + 40U);
    CHECK(g_wav_data_bytes == VS_SMOKE_PCM_BYTES);
    CHECK(VS_SMOKE_WAV_DATA_OFFSET + g_wav_data_bytes == g_wav_size);
    g_wav_data = g_wav_bytes + VS_SMOKE_WAV_DATA_OFFSET;
    return 0;
}

/* Bounded read of the committed core metadata. The file is never trusted: the
 * read is capped below the buffer size, the result is null-terminated, and the
 * capability flags are asserted as exact whole lines rather than loose
 * substrings. */
static int load_info(const char *path)
{
    FILE *file;
    size_t read;

    file = fopen(path, "rb");
    if (file == NULL) {
        (void)fprintf(stderr, "libretro_smoke: could not open .info %s\n", path);
        return 1;
    }
    read = fread(g_info_text, 1U, sizeof g_info_text - 1U, file);
    if (ferror(file) != 0 || fgetc(file) != EOF) {
        (void)fclose(file);
        (void)fprintf(stderr, "libretro_smoke: .info read failed or is too large\n");
        return 1;
    }
    (void)fclose(file);
    g_info_size = read;
    g_info_text[read] = '\0';
    CHECK(g_info_size > 0U);
    CHECK(strstr(g_info_text, "display_name = \"VirtuaSaturn (direct-load)\"") != NULL);
    return 0;
}

/* True when the .info text holds the exact line, not merely the key or value.
 * Every capability line is preceded by a newline, so anchoring both ends keeps
 * `savestate = "false"` from matching a different key or a partial value. */
static int info_has_line(const char *line)
{
    char needle[96];
    const int written = snprintf(needle, sizeof needle, "\n%s\n", line);

    if (written <= 0 || (size_t)written >= sizeof needle) {
        return 0;
    }
    return strstr(g_info_text, needle) != NULL;
}

/* Drain the reference FIFO. out_frames, when non-NULL, receives this call's
 * frame count so a control can accumulate per-chunk production. */
static int reference_drain(vs_instance *instance, size_t *out_frames)
{
    static int16_t drain[VS_AUDIO_READ_FRAMES_PER_CALL * 2U];
    size_t total = 0U;

    for (;;) {
        vs_audio_read_info info;

        if (vs_instance_audio_read(instance, drain, VS_AUDIO_READ_FRAMES_PER_CALL, &info) != VS_OK) {
            return 0;
        }
        if (info.frames == 0U) {
            if (out_frames != NULL) {
                *out_frames = total;
            }
            return 1;
        }
        total += info.frames;
        if (info.frames < VS_AUDIO_READ_FRAMES_PER_CALL) {
            if (out_frames != NULL) {
                *out_frames = total;
            }
            return 1;
        }
    }
}

/* Mirror the wrapper's one-frame advance, including its stop handling, so the
 * reference instance stays in lockstep with the core under test. The optional
 * outputs expose the call and tick totals for the pacing proof and the
 * machine's current tick for the next scheduled event; a guest stop ends the
 * loop with that stop reason recorded.
 * Returns non-zero only on an API or drain failure. */
static int reference_advance_frame(vs_instance *instance,
                                   uint64_t *out_ticks,
                                   unsigned *out_calls,
                                   vs_advance_stop_reason *out_stop,
                                   uint64_t *out_total_ticks,
                                   int audio_available)
{
    uint64_t remaining = VS_SMOKE_TICKS_PER_FRAME;
    uint64_t consumed_total = 0U;
    uint64_t total_ticks = 0U;
    unsigned calls = 0U;
    vs_advance_stop_reason stop = VS_ADVANCE_STOP_BUDGET_EXHAUSTED;

    while (remaining > 0U) {
        const uint64_t chunk = remaining < VS_DIRECT_LOAD_TICKS_PER_CALL ?
            remaining : VS_DIRECT_LOAD_TICKS_PER_CALL;
        vs_advance_result result;
        vs_status status;

        ++calls;
        status = vs_instance_advance(instance, chunk, &result);
        if (status == VS_NOT_READY) {
            if (audio_available && !reference_drain(instance, NULL)) {
                return 1;
            }
            status = vs_instance_advance(instance, chunk, &result);
        }
        if (status != VS_OK) {
            return 1;
        }
        total_ticks = result.total_ticks;
        consumed_total += result.consumed_ticks;
        stop = result.stop_reason;
        if (result.consumed_ticks >= remaining) {
            remaining = 0U;
        } else {
            remaining -= result.consumed_ticks;
        }
        if (audio_available && !reference_drain(instance, NULL)) {
            return 1;
        }
        /* Mirror src/libretro.c:404-411 exactly for every profile: only a guest
         * fault, a missing image or zero progress ends the run early; a waiting
         * stop with consumed ticks continues, so the oracle cannot silently
         * diverge from the wrapper if the guest ever waits mid-frame. */
        if (stop == VS_ADVANCE_STOP_GUEST_FAULT ||
            stop == VS_ADVANCE_STOP_NO_IMAGE ||
            result.consumed_ticks == 0U) {
            break;
        }
    }
    if (out_ticks != NULL) {
        *out_ticks = consumed_total;
    }
    if (out_calls != NULL) {
        *out_calls = calls;
    }
    if (out_stop != NULL) {
        *out_stop = stop;
    }
    if (out_total_ticks != NULL) {
        *out_total_ticks = total_ticks;
    }
    return 0;
}

/* Schedule one logical event on the reference at the given tick, mirroring the
 * wrapper's per-run rule. */
static int reference_schedule(vs_instance *instance, uint32_t mask, uint64_t tick)
{
    vs_input_event event;

    event.timestamp = tick;
    event.buttons = mask & VS_SHARED_BUTTON_MASK;
    return vs_instance_schedule_input(instance, &event, 1U) == VS_OK ? 0 : 1;
}

typedef struct {
    uint32_t magic;
    uint32_t one;
    uint32_t cell;
    uint32_t tokens;
    uint32_t count;
    uint32_t win;
    uint32_t previous;
    uint32_t publish;
} demo_record;

static uint32_t read_be32(const uint8_t *bytes)
{
    return ((uint32_t)bytes[0] << 24U) | ((uint32_t)bytes[1] << 16U) |
           ((uint32_t)bytes[2] << 8U) | (uint32_t)bytes[3];
}

/* Read the demo's guest-visible record from the lockstep reference instance;
 * the libretro ABI deliberately exposes no guest memory (LIB-07). */
static int read_record(vs_instance *instance, demo_record *out)
{
    uint8_t bytes[32];

    if (vs_instance_read_memory(instance, VS_SMOKE_RECORD_ADDRESS, bytes, sizeof bytes) != VS_OK) {
        return 1;
    }
    out->magic = read_be32(&bytes[0]);
    out->one = read_be32(&bytes[4]);
    out->cell = read_be32(&bytes[8]);
    out->tokens = read_be32(&bytes[12]);
    out->count = read_be32(&bytes[16]);
    out->win = read_be32(&bytes[20]);
    out->previous = read_be32(&bytes[24]);
    out->publish = read_be32(&bytes[28]);
    return 0;
}

static int check_input_descriptors(void)
{
    static const struct {
        unsigned id;
        const char *text;
    } expected[] = {
        {RETRO_DEVICE_ID_JOYPAD_UP, "Up"},
        {RETRO_DEVICE_ID_JOYPAD_DOWN, "Down"},
        {RETRO_DEVICE_ID_JOYPAD_LEFT, "Left"},
        {RETRO_DEVICE_ID_JOYPAD_RIGHT, "Right"},
        {RETRO_DEVICE_ID_JOYPAD_START, "Start"},
        {RETRO_DEVICE_ID_JOYPAD_B, "A"},
        {RETRO_DEVICE_ID_JOYPAD_A, "B"},
        {RETRO_DEVICE_ID_JOYPAD_R, "C"},
        {RETRO_DEVICE_ID_JOYPAD_Y, "X"},
        {RETRO_DEVICE_ID_JOYPAD_X, "Y"},
        {RETRO_DEVICE_ID_JOYPAD_L, "Z"},
        {RETRO_DEVICE_ID_JOYPAD_L2, "L"},
        {RETRO_DEVICE_ID_JOYPAD_R2, "R"},
    };
    size_t index;

    CHECK(g_input_descriptor_count == 13U);
    for (index = 0U; index < 13U; ++index) {
        CHECK(g_descriptor_ids[index] == expected[index].id);
        CHECK(strcmp(g_descriptor_text[index], expected[index].text) == 0);
    }
    return 0;
}

static int expect_refusal(const struct retro_game_info *game, const char *substring)
{
    const unsigned before = g_message_count;

    CHECK(!p_retro_load_game(game));
    CHECK(g_message_count == before + 1U);
    CHECK(strstr(g_last_message, substring) != NULL);
    return 0;
}

static int check_admission_rejections(void)
{
    static const uint8_t image[2] = {0x00U, 0x00U};
    static uint8_t oversized[65537];
    struct retro_game_info game;

    if (expect_refusal(NULL, "no .vsimg data") != 0) {
        return 1;
    }

    (void)memset(&game, 0, sizeof game);
    game.path = "smoke.vsimg";
    game.data = NULL;
    game.size = 2U;
    if (expect_refusal(&game, "no .vsimg data") != 0) {
        return 1;
    }

    game.data = image;
    game.size = 0U;
    if (expect_refusal(&game, "outside the admitted range") != 0) {
        return 1;
    }

    game.data = oversized;
    game.size = sizeof oversized;
    if (expect_refusal(&game, "outside the admitted range") != 0) {
        return 1;
    }

    game.data = image;
    game.size = 3U;
    if (expect_refusal(&game, "must be even") != 0) {
        return 1;
    }

    game.data = image;
    game.size = 2U;
    game.path = "smoke.bin";
    if (expect_refusal(&game, "only .vsimg content") != 0) {
        return 1;
    }

    return 0;
}

/* Negative control: a throwaway profile-5 instance advanced 32 times without
 * draining fills the 256-frame FIFO, so the 33rd advance refuses with
 * VS_NOT_READY; draining the FIFO makes the retry succeed. This proves why the
 * wrapper must drain after every chunk instead of once per run. */
static int check_drain_control(void)
{
    vs_instance *throwaway = NULL;
    vs_advance_result result;
    int index;

    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_AUDIO, &throwaway) == VS_OK);
    CHECK(throwaway != NULL);
    CHECK(vs_instance_load_direct(throwaway, g_fixture, g_fixture_size,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS) == VS_OK);
    for (index = 0; index < 32; ++index) {
        CHECK(vs_instance_advance(throwaway, VS_DIRECT_LOAD_TICKS_PER_CALL, &result) == VS_OK);
    }
    CHECK(vs_instance_advance(throwaway, VS_DIRECT_LOAD_TICKS_PER_CALL, &result) == VS_NOT_READY);
    CHECK(reference_drain(throwaway, NULL) == 1);
    CHECK(vs_instance_advance(throwaway, VS_DIRECT_LOAD_TICKS_PER_CALL, &result) == VS_OK);
    CHECK(vs_instance_destroy(&throwaway) == VS_OK);
    CHECK(throwaway == NULL);
    return 0;
}

static void reset_run_counters(void)
{
    g_video_frames = 0U;
    g_video_shape_errors = 0U;
    g_input_polls = 0U;
    g_input_state_calls = 0U;
    g_input_shape_errors = 0U;
    g_audio_samples = 0U;
    g_audio_batch_calls = 0U;
    g_audio_frames = 0U;
    g_audio_batch_frames = 0U;
    g_audio_sample_frames = 0U;
    g_batch_short_calls = 0U;
}

static int record_matches(const demo_record *record, uint32_t cell, uint32_t tokens,
                          uint32_t count, uint32_t win)
{
    return record->magic == UINT32_C(0x56534747) && record->cell == cell &&
           record->tokens == tokens && record->count == count && record->win == win;
}

/* One core/reference lockstep run with the given logical mask, asserting the
 * per-run poll, query and exact audio invariants. */
static int run_lockstep_once(vs_instance *reference, uint32_t mask)
{
    reset_run_counters();
    g_pad_mask = mask;
    CHECK(reference_schedule(reference, mask, g_reference_tick) == 0);
    p_retro_run();
    CHECK(g_video_frames == 1U);
    CHECK(g_video_shape_errors == 0U);
    CHECK(g_input_polls == 1U);
    CHECK(g_input_state_calls == 13U);
    CHECK(g_input_shape_errors == 0U);
    CHECK(g_audio_batch_calls == 1U);
    CHECK(g_audio_frames == VS_SMOKE_AUDIO_FRAMES);
    CHECK(g_audio_batch_frames == VS_SMOKE_AUDIO_FRAMES);
    CHECK(g_audio_samples == 0U);
    CHECK(reference_advance_frame(reference, NULL, NULL, NULL, &g_reference_tick, 1) == 0);
    return 0;
}

/* One core/reference lockstep run for a silent profile: one video frame, one
 * poll, 13 queries, zero audio callbacks, and the reference advanced with the
 * audio drain disabled exactly as the wrapper does. */
static int run_lockstep_silent(vs_instance *reference, uint32_t mask)
{
    reset_run_counters();
    g_pad_mask = mask;
    CHECK(reference_schedule(reference, mask, g_reference_tick) == 0);
    p_retro_run();
    CHECK(g_video_frames == 1U);
    CHECK(g_video_shape_errors == 0U);
    CHECK(g_input_polls == 1U);
    CHECK(g_input_state_calls == 13U);
    CHECK(g_input_shape_errors == 0U);
    CHECK(g_audio_batch_calls == 0U);
    CHECK(g_audio_frames == 0U);
    CHECK(g_audio_samples == 0U);
    CHECK(reference_advance_frame(reference, NULL, NULL, NULL, &g_reference_tick, 0) == 0);
    return 0;
}

/* Drive the core and reference in lockstep, holding mask until the reference
 * record reaches the expected state or max_runs is exhausted. The demo's first
 * publish lands in its second 269,312-tick run, so a bounded wait-until-record
 * predicate is used instead of fixed run indices (RESEARCH assumption A1). */
static int drive_until(vs_instance *reference, uint32_t mask, uint32_t cell,
                       uint32_t tokens, uint32_t count, uint32_t win, unsigned max_runs)
{
    unsigned attempt;
    demo_record record;

    for (attempt = 0U; attempt < max_runs; ++attempt) {
        if (run_lockstep_once(reference, mask) != 0) {
            return 1;
        }
        if (read_record(reference, &record) != 0) {
            return 1;
        }
        if (record_matches(&record, cell, tokens, count, win)) {
            return 0;
        }
    }
    return 1;
}

/* Hold a mask for a fixed number of runs and require the record to be
 * unchanged, proving a non-observed alias does not alter the guest state. */
static int drive_hold(vs_instance *reference, uint32_t mask, unsigned runs,
                      uint32_t cell, uint32_t tokens, uint32_t count, uint32_t win)
{
    unsigned attempt;
    demo_record record;

    for (attempt = 0U; attempt < runs; ++attempt) {
        if (run_lockstep_once(reference, mask) != 0) {
            return 1;
        }
    }
    if (read_record(reference, &record) != 0) {
        return 1;
    }
    return record_matches(&record, cell, tokens, count, win) ? 0 : 1;
}

static int check_scheduling_limits(void)
{
    vs_instance *first = NULL;
    vs_instance *second = NULL;
    vs_input_event events[17];
    vs_input_event duplicate;
    size_t index;

    /* Duplicate timestamp on an instance already holding the timestamp-0
     * event: the machine rejects the second event at the same tick. */
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_AUDIO, &first) == VS_OK);
    CHECK(first != NULL);
    CHECK(vs_instance_load_direct(first, g_fixture, g_fixture_size,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS) == VS_OK);
    duplicate.timestamp = 0U;
    duplicate.buttons = 0U;
    CHECK(vs_instance_schedule_input(first, &duplicate, 1U) == VS_OK);
    CHECK(vs_instance_schedule_input(first, &duplicate, 1U) == VS_INVALID_ARGUMENT);
    CHECK(vs_instance_destroy(&first) == VS_OK);
    CHECK(first == NULL);

    /* A fresh empty queue accepts the 16-event capacity and refuses the 17th. */
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_AUDIO, &second) == VS_OK);
    CHECK(second != NULL);
    CHECK(vs_instance_load_direct(second, g_fixture, g_fixture_size,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS) == VS_OK);
    for (index = 0U; index < 16U; ++index) {
        events[index].timestamp = (uint64_t)index;
        events[index].buttons = 0U;
    }
    CHECK(vs_instance_schedule_input(second, events, 16U) == VS_OK);
    events[16].timestamp = 16U;
    events[16].buttons = 0U;
    CHECK(vs_instance_schedule_input(second, &events[16], 1U) == VS_LIMIT_EXCEEDED);
    CHECK(vs_instance_destroy(&second) == VS_OK);
    CHECK(second == NULL);
    return 0;
}

/* A waiting guest with a pending event consumes one tick per run, produces no
 * audio and makes no batch call. */
static int check_sleep_control(const struct retro_game_info *demo_game)
{
    static const uint8_t sleep_image[2] = {0x00U, 0x1BU};
    struct retro_game_info sleep_game;
    vs_instance *sleep_reference = NULL;
    unsigned before;
    int run;

    (void)memset(&sleep_game, 0, sizeof sleep_game);
    sleep_game.path = "sleep.vsimg";
    sleep_game.data = sleep_image;
    sleep_game.size = sizeof sleep_image;

    CHECK(p_retro_load_game(&sleep_game));
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_AUDIO, &sleep_reference) == VS_OK);
    CHECK(sleep_reference != NULL);
    CHECK(vs_instance_load_direct(sleep_reference, sleep_image, sizeof sleep_image,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS) == VS_OK);
    g_reference_tick = 0U;
    before = g_message_count;

    for (run = 0; run < 2; ++run) {
        uint64_t consumed = 0U;
        vs_advance_stop_reason stop = VS_ADVANCE_STOP_BUDGET_EXHAUSTED;

        reset_run_counters();
        g_pad_mask = 0U;
        CHECK(reference_schedule(sleep_reference, 0U, g_reference_tick) == 0);
        p_retro_run();
        CHECK(g_video_frames == 1U);
        CHECK(g_audio_frames == 0U);
        CHECK(g_audio_batch_calls == 0U);
        CHECK(g_audio_samples == 0U);
        CHECK(reference_advance_frame(sleep_reference, &consumed, NULL, &stop,
                                      &g_reference_tick, 1) == 0);
        CHECK(consumed == 1U);
        CHECK(stop == VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT);
    }
    CHECK(g_message_count == before);
    CHECK(vs_instance_destroy(&sleep_reference) == VS_OK);
    CHECK(sleep_reference == NULL);

    /* Reload the demo: the next healthy run submits 526 frames (no residual). */
    CHECK(p_retro_load_game(demo_game));
    reset_run_counters();
    g_pad_mask = 0U;
    p_retro_run();
    CHECK(g_audio_batch_calls == 1U);
    CHECK(g_audio_frames == VS_SMOKE_AUDIO_FRAMES);
    return 0;
}

/* 44 IN-07: the loaded core submits no audio for a waiting guest, and the
 * reference mirror continues past the first waiting stop with consumed > 0
 * (two calls) exactly as the wrapper does. */
static int check_waiting_drain_control(const struct retro_game_info *demo_game)
{
    static const uint8_t sleep_image[2] = {0x00U, 0x1BU};
    struct retro_game_info sleep_game;
    vs_instance *reference = NULL;
    uint64_t consumed = 0U;
    unsigned calls = 0U;
    vs_advance_stop_reason stop = VS_ADVANCE_STOP_BUDGET_EXHAUSTED;
    size_t drained = 99U;

    (void)memset(&sleep_game, 0, sizeof sleep_game);
    sleep_game.path = "waiting.vsimg";
    sleep_game.data = sleep_image;
    sleep_game.size = sizeof sleep_image;

    /* The loaded core: one waiting frame presents one video frame and no audio. */
    CHECK(p_retro_load_game(&sleep_game));
    reset_run_counters();
    g_pad_mask = 0U;
    p_retro_run();
    CHECK(g_video_frames == 1U);
    CHECK(g_audio_frames == 0U);
    CHECK(g_audio_batch_calls == 0U);

    /* The reference mirror: the first waiting stop consumes one tick, the loop
     * continues, and the second call makes no progress; the stop is waiting. */
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_AUDIO, &reference) == VS_OK);
    CHECK(reference != NULL);
    CHECK(vs_instance_load_direct(reference, sleep_image, sizeof sleep_image,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS) == VS_OK);
    g_reference_tick = 0U;
    CHECK(reference_schedule(reference, 0U, g_reference_tick) == 0);
    CHECK(reference_advance_frame(reference, &consumed, &calls, &stop,
                                  &g_reference_tick, 1) == 0);
    CHECK(consumed == 1U);
    CHECK(calls == 2U);
    CHECK(stop == VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT);
    CHECK(reference_drain(reference, &drained) == 1);
    CHECK(drained == 0U);
    CHECK(vs_instance_destroy(&reference) == VS_OK);
    CHECK(reference == NULL);

    /* Reload the demo: the next healthy run submits 526 frames (no residual). */
    CHECK(p_retro_load_game(demo_game));
    reset_run_counters();
    g_pad_mask = 0U;
    p_retro_run();
    CHECK(g_audio_batch_calls == 1U);
    CHECK(g_audio_frames == VS_SMOKE_AUDIO_FRAMES);
    return 0;
}

/* The 66-chunk reference control: per-chunk drain produces exactly 526 frames
 * and a final zero-frame read, proving the FIFO is empty after the run. */
static int check_audio_pacing_control(void)
{
    vs_instance *throwaway = NULL;
    vs_advance_result result;
    size_t frames_total = 0U;
    size_t call_frames = 0U;
    int index;

    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_AUDIO, &throwaway) == VS_OK);
    CHECK(throwaway != NULL);
    CHECK(vs_instance_load_direct(throwaway, g_fixture, g_fixture_size,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS) == VS_OK);
    for (index = 0; index < 65; ++index) {
        CHECK(vs_instance_advance(throwaway, VS_DIRECT_LOAD_TICKS_PER_CALL, &result) == VS_OK);
        CHECK(reference_drain(throwaway, &call_frames) == 1);
        frames_total += call_frames;
    }
    CHECK(vs_instance_advance(throwaway,
                              VS_SMOKE_TICKS_PER_FRAME - 65U * VS_DIRECT_LOAD_TICKS_PER_CALL,
                              &result) == VS_OK);
    CHECK(reference_drain(throwaway, &call_frames) == 1);
    frames_total += call_frames;
    CHECK(frames_total == VS_SMOKE_AUDIO_FRAMES);
    call_frames = 99U;
    CHECK(reference_drain(throwaway, &call_frames) == 1);
    CHECK(call_frames == 0U);
    CHECK(vs_instance_destroy(&throwaway) == VS_OK);
    CHECK(throwaway == NULL);
    return 0;
}

/* Batch missing -> per-sample; both missing -> discard without a crash or a
 * message; restoring batch submits exactly 526 with no residual. */
static int check_audio_fallback(vs_instance *reference)
{
    const unsigned messages_before = g_message_count;

    p_retro_reset();
    CHECK(vs_instance_reset(reference) == VS_OK);
    CHECK(vs_instance_load_direct(reference, g_fixture, g_fixture_size,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS) == VS_OK);
    g_reference_tick = 0U;
    g_pad_mask = 0U;

    p_retro_set_audio_sample_batch(NULL);
    reset_run_counters();
    (void)memset(g_audio_capture, 0x5A, sizeof g_audio_capture);
    CHECK(reference_schedule(reference, 0U, g_reference_tick) == 0);
    p_retro_run();
    CHECK(g_audio_samples == VS_SMOKE_AUDIO_FRAMES);
    CHECK(g_audio_sample_frames == VS_SMOKE_AUDIO_FRAMES);
    CHECK(g_audio_batch_calls == 0U);
    /* Value check, not just a count: the per-sample path must deliver the same
     * interleaved S16 PCM as the batch path. The WAV data chunk's first 526
     * frames are this run's audio (mask 0 from a fresh machine), so a channel
     * swap, a wrong offset or a wrong frame fails here. */
    CHECK(memcmp(g_audio_capture, g_wav_data, VS_SMOKE_AUDIO_FRAMES * 4U) == 0);
    CHECK(reference_advance_frame(reference, NULL, NULL, NULL, &g_reference_tick, 1) == 0);

    p_retro_set_audio_sample(NULL);
    reset_run_counters();
    CHECK(reference_schedule(reference, 0U, g_reference_tick) == 0);
    p_retro_run();
    CHECK(g_audio_samples == 0U);
    CHECK(g_audio_batch_calls == 0U);
    CHECK(g_message_count == messages_before);
    CHECK(reference_advance_frame(reference, NULL, NULL, NULL, &g_reference_tick, 1) == 0);

    p_retro_set_audio_sample(audio_sample_callback);
    p_retro_set_audio_sample_batch(audio_sample_batch_callback);
    reset_run_counters();
    CHECK(reference_schedule(reference, 0U, g_reference_tick) == 0);
    p_retro_run();
    CHECK(g_audio_batch_calls == 1U);
    CHECK(g_audio_frames == VS_SMOKE_AUDIO_FRAMES);
    CHECK(g_audio_samples == 0U);
    CHECK(reference_advance_frame(reference, NULL, NULL, NULL, &g_reference_tick, 1) == 0);
    return 0;
}

/* A frontend that accepts fewer frames than offered must not lose the
 * remainder: the wrapper resubmits the unaccepted tail, bounded so a stalled
 * frontend cannot spin. Three calls (200 + 200 + 126) deliver all 526 frames
 * in order, byte-identical to the WAV data chunk's first run. */
static int check_audio_short_accept(vs_instance *reference)
{
    const unsigned messages_before = g_message_count;

    p_retro_reset();
    CHECK(vs_instance_reset(reference) == VS_OK);
    CHECK(vs_instance_load_direct(reference, g_fixture, g_fixture_size,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS) == VS_OK);
    g_reference_tick = 0U;
    g_pad_mask = 0U;

    reset_run_counters();
    g_capture_total = 1;
    g_audio_total_bytes = 0U;
    g_capture_overflow = 0U;
    g_batch_accept_limit = 200U;
    CHECK(reference_schedule(reference, 0U, g_reference_tick) == 0);
    p_retro_run();
    g_batch_accept_limit = 0U;
    g_capture_total = 0;

    CHECK(g_audio_samples == 0U);
    CHECK(g_audio_batch_calls == 3U);
    CHECK(g_batch_short_calls == 2U);
    CHECK(g_audio_frames == VS_SMOKE_AUDIO_FRAMES);
    CHECK(g_capture_overflow == 0U);
    CHECK(g_audio_total_bytes == VS_SMOKE_AUDIO_FRAMES * 4U);
    CHECK(memcmp(g_audio_total, g_wav_data, VS_SMOKE_AUDIO_FRAMES * 4U) == 0);
    CHECK(g_message_count == messages_before);
    CHECK(reference_advance_frame(reference, NULL, NULL, NULL, &g_reference_tick, 1) == 0);
    return 0;
}

/* 60-second synthetic soak: 3,590 consecutive runs with the demo loaded and the
 * deterministic 16-mask sequence cycled by run index. No reference instance is
 * advanced; the exact counts alone prove no underrun or A/V desync: 1,888,340
 * submitted frames in 3,590 batch calls with 3,590 video callbacks and no
 * message. */
static int check_soak(const struct retro_game_info *game)
{
    static const uint32_t masks[16] = {
        0U, 0U, 8U, 0U, 32U, 0U, 8U, 0U, 32U, 0U, 4U, 0U, 4U, 0U, 4U, 32U,
    };
    const unsigned messages_before = g_message_count;
    unsigned index;

    CHECK(p_retro_load_game(game));
    reset_run_counters();
    for (index = 0U; index < VS_SMOKE_SOAK_RUNS; ++index) {
        g_pad_mask = masks[index % 16U];
        p_retro_run();
    }
    g_pad_mask = 0U;
    CHECK(g_audio_frames == VS_SMOKE_SOAK_FRAMES);
    CHECK(g_audio_batch_calls == VS_SMOKE_SOAK_RUNS);
    CHECK(g_video_frames == VS_SMOKE_SOAK_RUNS);
    CHECK(g_video_shape_errors == 0U);
    CHECK(g_input_polls == VS_SMOKE_SOAK_RUNS);
    CHECK(g_input_state_calls == 13U * VS_SMOKE_SOAK_RUNS);
    CHECK(g_message_count == messages_before);
    return 0;
}

/* Capability honesty: every unsupported libretro call refuses exactly as the
 * committed .info declares, a serialize buffer is never written, every memory
 * id answers NULL/0, and cheat calls are no-ops. Called while the demo is
 * loaded; the caller then runs one healthy frame to prove the queries left the
 * machine untouched. */
static int check_capability_refusals(const struct retro_game_info *game)
{
    static const unsigned memory_ids[] = {
        RETRO_MEMORY_SAVE_RAM,
        RETRO_MEMORY_RTC,
        RETRO_MEMORY_SYSTEM_RAM,
        RETRO_MEMORY_VIDEO_RAM,
        RETRO_MEMORY_ROM,
        5U,
        0xFFFFFFFFU,
    };
    static uint8_t pattern[64];
    static uint8_t pattern_copy[64];
    size_t index;

    /* The declaration: the seven capability lines the runtime must match. */
    CHECK(info_has_line("savestate = \"false\""));
    CHECK(info_has_line("cheats = \"false\""));
    CHECK(info_has_line("memory_descriptors = \"false\""));
    CHECK(info_has_line("libretro_saves = \"false\""));
    CHECK(info_has_line("supports_no_game = \"false\""));
    CHECK(info_has_line("input_descriptors = \"true\""));
    CHECK(info_has_line("core_options = \"true\""));
    CHECK(info_has_line("core_options_version = \"2.0\""));
    CHECK(info_has_line("is_experimental = \"true\""));

    /* The runtime: no save-state claim. A real 64-byte buffer must come back
     * unchanged, proving serialize does not write a partial state. */
    CHECK(p_retro_serialize_size() == 0U);
    (void)memset(pattern, 0xA5, sizeof pattern);
    (void)memcpy(pattern_copy, pattern, sizeof pattern_copy);
    CHECK(!p_retro_serialize(pattern, sizeof pattern));
    CHECK(memcmp(pattern, pattern_copy, sizeof pattern) == 0);
    CHECK(!p_retro_unserialize(pattern, sizeof pattern));
    CHECK(memcmp(pattern, pattern_copy, sizeof pattern) == 0);

    /* The runtime: no memory block for any regular id, the next id, or the
     * mask-wrapped sentinel a frontend might probe. */
    for (index = 0U; index < sizeof memory_ids / sizeof memory_ids[0]; ++index) {
        CHECK(p_retro_get_memory_data(memory_ids[index]) == NULL);
        CHECK(p_retro_get_memory_size(memory_ids[index]) == 0U);
    }

    /* The runtime: cheat calls are no-ops that neither crash nor change state. */
    p_retro_cheat_reset();
    p_retro_cheat_set(0U, true, "deadbeef");
    p_retro_cheat_set(0U, false, NULL);

    /* The runtime: no special load path. */
    CHECK(!p_retro_load_game_special(0U, game, 1U));
    return 0;
}

/* Reload the demo and drive the documented cell/token/count/win progression
 * with a bounded wait-until-record predicate per press. */
static int drive_sequence(const struct retro_game_info *game, vs_instance *reference)
{
    const unsigned messages_before = g_message_count;

    CHECK(p_retro_load_game(game));
    CHECK(vs_instance_reset(reference) == VS_OK);
    CHECK(vs_instance_load_direct(reference, g_fixture, g_fixture_size,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS) == VS_OK);
    g_reference_tick = 0U;
    g_pad_mask = 0U;

    if (drive_until(reference, 0U, 1U, 0U, 0U, 0U, 6U) != 0) return 1;
    if (drive_until(reference, 8U, 2U, 0U, 0U, 0U, 6U) != 0) return 1;
    if (drive_hold(reference, 0U, 1U, 2U, 0U, 0U, 0U) != 0) return 1;
    if (drive_until(reference, 8U, 3U, 0U, 0U, 0U, 6U) != 0) return 1;
    if (drive_until(reference, 32U, 3U, 8U, 1U, 0U, 6U) != 0) return 1;
    if (drive_until(reference, 4U, 2U, 8U, 1U, 0U, 6U) != 0) return 1;
    if (drive_until(reference, 32U, 2U, 12U, 2U, 0U, 6U) != 0) return 1;
    if (drive_until(reference, 4U, 1U, 12U, 2U, 0U, 6U) != 0) return 1;
    if (drive_hold(reference, 32U, 3U, 1U, 12U, 2U, 0U) != 0) return 1;
    if (drive_until(reference, 4U, 0U, 12U, 2U, 0U, 6U) != 0) return 1;
    if (drive_until(reference, 32U, 0U, 13U, 3U, 1U, 6U) != 0) return 1;
    if (drive_until(reference, 16U, 1U, 0U, 0U, 0U, 6U) != 0) return 1;
    if (drive_until(reference, 8U, 2U, 0U, 0U, 0U, 6U) != 0) return 1;

    CHECK(g_message_count == messages_before);
    g_pad_mask = 0U;
    return 0;
}

/* Build a retro_game_info for an optional fixture. The path must carry the
 * .vsimg suffix (retro_load_game refuses anything else); the bytes are what
 * matter. */
static void make_fixture_game(struct retro_game_info *game, uint8_t *data, size_t size)
{
    (void)memset(game, 0, sizeof *game);
    game->path = "fixture.vsimg";
    game->data = data;
    game->size = size;
}

/* Assert the advertised V2 option: key, seven values in order, default "5",
 * non-empty labels, and the zeroed terminator the API requires. */
static int check_option_definitions(void)
{
    static const char *const expected_values[7] = {"5", "6", "7", "8", "9", "11", "12"};
    const struct retro_core_options_v2 *options = g_captured_options;
    const struct retro_core_option_v2_definition *definition;
    size_t index;

    CHECK(options != NULL);
    CHECK(options->definitions != NULL);
    definition = &options->definitions[0];
    CHECK(definition->key != NULL && strcmp(definition->key, "virtuasaturn_profile") == 0);
    CHECK(definition->desc != NULL && definition->desc[0] != '\0');
    CHECK(definition->info != NULL && definition->info[0] != '\0');
    CHECK(definition->default_value != NULL &&
          strcmp(definition->default_value, "5") == 0);
    for (index = 0U; index < 7U; ++index) {
        CHECK(definition->values[index].value != NULL);
        CHECK(strcmp(definition->values[index].value, expected_values[index]) == 0);
        CHECK(definition->values[index].label != NULL);
        CHECK(definition->values[index].label[0] != '\0');
    }
    CHECK(definition->values[7].value == NULL);
    CHECK(options->definitions[1].key == NULL);
    return 0;
}

/* Unset, unknown, malformed and explicit "5" all fall back to profile 5: the
 * load succeeds and one run submits exactly 526 frames in one batch call. */
static int check_profile_fallbacks(const struct retro_game_info *demo_game)
{
    static const struct {
        const char *value;
        int found;
    } cases[] = {
        {NULL, 0},
        {"99", 1},
        {"5x", 1},
        {"5", 1},
        {"11x", 1},
        {"011", 1},
        {"12x", 1},
        {"012", 1},
        {"120", 1},
    };
    size_t index;

    for (index = 0U; index < sizeof cases / sizeof cases[0]; ++index) {
        g_option_value = cases[index].value;
        g_option_found = cases[index].found;
        CHECK(p_retro_load_game(demo_game));
        reset_run_counters();
        g_pad_mask = 0U;
        p_retro_run();
        CHECK(g_video_frames == 1U);
        CHECK(g_video_shape_errors == 0U);
        CHECK(g_audio_batch_calls == 1U);
        CHECK(g_audio_frames == VS_SMOKE_AUDIO_FRAMES);
        CHECK(g_audio_samples == 0U);
    }
    g_option_found = 0;
    g_option_value = NULL;
    return 0;
}

/* The exact string "11" selects profile 11 through the real core. Profile 11
 * has no audio route, so one run presents a frame and submits zero audio; the
 * profile-5 fallback would submit exactly one 526-frame batch. The zero-audio
 * pair is the discriminator, independent of whether the loaded content faults. */
static int check_profile11_route(const struct retro_game_info *demo_game)
{
    g_option_found = 1;
    g_option_value = "11";
    CHECK(p_retro_load_game(demo_game));
    reset_run_counters();
    g_pad_mask = 0U;
    p_retro_run();
    CHECK(g_video_frames == 1U);
    CHECK(g_video_shape_errors == 0U);
    CHECK(g_audio_batch_calls == 0U);
    CHECK(g_audio_frames == 0U);
    g_option_found = 0;
    g_option_value = NULL;
    g_pad_mask = 0U;
    return 0;
}

/* The exact string "12" selects profile 12 through the real core. Profile 12
 * has no audio route, so one run presents a frame and submits zero audio; the
 * profile-5 fallback would submit exactly one 526-frame batch. The zero-audio
 * pair is the discriminator, independent of whether the loaded content faults. */
static int check_profile12_route(const struct retro_game_info *demo_game)
{
    g_option_found = 1;
    g_option_value = "12";
    CHECK(p_retro_load_game(demo_game));
    reset_run_counters();
    g_pad_mask = 0U;
    p_retro_run();
    CHECK(g_video_frames == 1U);
    CHECK(g_video_shape_errors == 0U);
    CHECK(g_audio_batch_calls == 0U);
    CHECK(g_audio_frames == 0U);
    g_option_found = 0;
    g_option_value = NULL;
    g_pad_mask = 0U;
    return 0;
}

/* Paired profile-11 run lengths and the demo_layout sample pixels from
 * tests/fixtures/dual-plane-demo/manifest.json: NBG0 at (200,40) and NBG1 at
 * (200,88) inside the opaque band. The demo's first frame composes during its
 * second run, so PAIRED_RUNS leaves the band on the NBG1 sample in the no-input
 * run and off it under Right. PROGRESS_RUNS (eight, one loop-count parity past
 * the paired run) advances NBG0 to scroll 23 and flips its checkerboard sample
 * to red. The exact RGB565 samples and both frame digests are the manifest's
 * observed_measurements; the C contract asserts the sample literals and the
 * digest relation, never a digest literal. */
#define VS_SMOKE_DEMO11_PAIRED_RUNS 4U
#define VS_SMOKE_DEMO11_PROGRESS_RUNS 8U
#define VS_SMOKE_DEMO11_NBG0_PIXEL (40U * VS_SMOKE_WIDTH + 200U)
#define VS_SMOKE_DEMO11_NBG1_PIXEL (88U * VS_SMOKE_WIDTH + 200U)
/* observed_measurements.*_sample_rgb565: the NBG0 checkerboard is green (2016)
 * in the paired run and red (63488) after the longer run; the NBG1 band is
 * opaque blue (31) with no input and transparent (revealing NBG0 green, 2016)
 * under Right. */
#define VS_SMOKE_DEMO11_NBG0_RGB565_NO_INPUT 2016U
#define VS_SMOKE_DEMO11_NBG0_RGB565_RIGHT 2016U
#define VS_SMOKE_DEMO11_NBG1_RGB565_NO_INPUT 31U
#define VS_SMOKE_DEMO11_NBG1_RGB565_RIGHT 2016U

/* Reload the demo into the wrapper and the lockstep reference at tick 0. The
 * reference is created once and reset on later calls. */
static int load_demo11(const struct retro_game_info *game, vs_instance **reference)
{
    CHECK(p_retro_load_game(game));
    if (*reference == NULL) {
        CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2_NBG1, reference) == VS_OK);
        CHECK(*reference != NULL);
    } else {
        CHECK(vs_instance_reset(*reference) == VS_OK);
    }
    CHECK(vs_instance_load_direct(*reference, g_demo11, g_demo11_size,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS) == VS_OK);
    g_reference_tick = 0U;
    g_pad_mask = 0U;
    return 0;
}

/* Profile 11 through the real core with the shipped dual-plane demo: load it
 * through the selector, then drive an independent lockstep reference until the
 * demo composes a non-all-zero frame (its first composition lands in its second
 * run), and assert the four-word record magic. */
static int check_demo11_route(void)
{
    struct retro_game_info fixture_game;
    vs_instance *reference = NULL;
    demo_record record;
    int found = 0;
    int run;

    if (!g_demo11_supplied) {
        (void)fprintf(stderr, "libretro_smoke: profile 11 demo not supplied; route skipped\n");
        return 0;
    }
    g_option_found = 1;
    g_option_value = "11";
    make_fixture_game(&fixture_game, g_demo11, g_demo11_size);
    if (load_demo11(&fixture_game, &reference) != 0) {
        return 1;
    }
    for (run = 0; run < 4 && found == 0; ++run) {
        CHECK(run_lockstep_silent(reference, 0U) == 0);
        if (frame_is_all_zero(g_video_snapshot) == 0) {
            found = 1;
        }
    }
    CHECK(found == 1);
    CHECK(read_record(reference, &record) == 0);
    CHECK(record.magic == UINT32_C(0x56534450));
    CHECK(vs_instance_destroy(&reference) == VS_OK);
    CHECK(reference == NULL);
    g_option_found = 0;
    g_option_value = NULL;
    g_pad_mask = 0U;
    return 0;
}

/* Reload the profile-12 demo into the wrapper and the lockstep reference at
 * tick 0. The reference is created once and reset on later calls. */
static int load_demo12(const struct retro_game_info *game, vs_instance **reference)
{
    CHECK(p_retro_load_game(game));
    if (*reference == NULL) {
        CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2_VDP1_BREADTH, reference) == VS_OK);
        CHECK(*reference != NULL);
    } else {
        CHECK(vs_instance_reset(*reference) == VS_OK);
    }
    CHECK(vs_instance_load_direct(*reference, g_demo12, g_demo12_size,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS) == VS_OK);
    g_reference_tick = 0U;
    g_pad_mask = 0U;
    return 0;
}

/* Profile 12 through the real core with the shipped VDP1 breadth demo: load it
 * through the selector, then drive an independent lockstep reference until the
 * demo composes a non-all-zero frame (its first composition lands in its second
 * run), and assert the four-word record magic. The sprite is reachable only
 * through the JP 2 call / JP 3 return list, so a non-zero frame is the visible
 * proof that the one-level call/return drew. */
static int check_demo12_route(void)
{
    struct retro_game_info fixture_game;
    vs_instance *reference = NULL;
    demo_record record;
    int found = 0;
    int run;

    if (!g_demo12_supplied) {
        (void)fprintf(stderr, "libretro_smoke: profile 12 demo not supplied; route skipped\n");
        return 0;
    }
    g_option_found = 1;
    g_option_value = "12";
    make_fixture_game(&fixture_game, g_demo12, g_demo12_size);
    if (load_demo12(&fixture_game, &reference) != 0) {
        return 1;
    }
    for (run = 0; run < 4 && found == 0; ++run) {
        CHECK(run_lockstep_silent(reference, 0U) == 0);
        if (frame_is_all_zero(g_video_snapshot) == 0) {
            found = 1;
        }
    }
    CHECK(found == 1);
    CHECK(read_record(reference, &record) == 0);
    CHECK(record.magic == UINT32_C(0x56534450));
    CHECK(vs_instance_destroy(&reference) == VS_OK);
    CHECK(reference == NULL);
    g_option_found = 0;
    g_option_value = NULL;
    g_pad_mask = 0U;
    return 0;
}

/* Prove the shipped profile-11 demo's independent plane scroll and NBG1-only
 * input response: a no-input baseline, the same run count with Right held, and
 * a longer no-input run. Under Right the NBG1 scroll, the NBG1 sample pixel and
 * the frame digest differ while the NBG0 scroll and the NBG0 sample pixel are
 * unchanged; the longer run advances NBG0 and changes its sample. */
static int check_demo11_paired_run(void)
{
    struct retro_game_info fixture_game;
    vs_instance *reference = NULL;
    static uint16_t no_input[VS_SMOKE_PIXELS];
    demo_record record;
    uint32_t no_input_nbg0, no_input_nbg1, right_nbg0, right_nbg1, later_nbg0;
    uint32_t no_input_digest, right_digest;
    unsigned run;
    int found = 0;

    if (!g_demo11_supplied) {
        (void)fprintf(stderr, "libretro_smoke: profile 11 demo not supplied; paired run skipped\n");
        return 0;
    }
    g_option_found = 1;
    g_option_value = "11";
    make_fixture_game(&fixture_game, g_demo11, g_demo11_size);

    if (load_demo11(&fixture_game, &reference) != 0) {
        return 1;
    }
    for (run = 0U; run < VS_SMOKE_DEMO11_PAIRED_RUNS; ++run) {
        CHECK(run_lockstep_silent(reference, 0U) == 0);
        if (found == 0 && frame_is_all_zero(g_video_snapshot) == 0) {
            found = 1;
        }
    }
    CHECK(found == 1);
    (void)memcpy(no_input, g_video_snapshot, sizeof no_input);
    no_input_digest = frame_digest_fnv1a(g_video_snapshot);
    CHECK(read_record(reference, &record) == 0);
    CHECK(record.magic == UINT32_C(0x56534450));
    no_input_nbg0 = record.one;
    no_input_nbg1 = record.cell;
    CHECK(no_input_nbg0 != 0U);
    CHECK(no_input_nbg1 != 0U);
    CHECK(no_input_nbg1 != no_input_nbg0);
    CHECK(no_input[VS_SMOKE_DEMO11_NBG0_PIXEL] ==
          VS_SMOKE_DEMO11_NBG0_RGB565_NO_INPUT);
    CHECK(no_input[VS_SMOKE_DEMO11_NBG1_PIXEL] ==
          VS_SMOKE_DEMO11_NBG1_RGB565_NO_INPUT);

    if (load_demo11(&fixture_game, &reference) != 0) {
        return 1;
    }
    for (run = 0U; run < VS_SMOKE_DEMO11_PAIRED_RUNS; ++run) {
        CHECK(run_lockstep_silent(reference, 8U) == 0);
    }
    right_digest = frame_digest_fnv1a(g_video_snapshot);
    CHECK(read_record(reference, &record) == 0);
    CHECK(record.magic == UINT32_C(0x56534450));
    right_nbg0 = record.one;
    right_nbg1 = record.cell;
    CHECK(right_nbg0 == no_input_nbg0);
    CHECK(right_nbg1 > no_input_nbg1);
    CHECK(g_video_snapshot[VS_SMOKE_DEMO11_NBG0_PIXEL] ==
          VS_SMOKE_DEMO11_NBG0_RGB565_RIGHT);
    CHECK(g_video_snapshot[VS_SMOKE_DEMO11_NBG0_PIXEL] ==
          no_input[VS_SMOKE_DEMO11_NBG0_PIXEL]);
    CHECK(g_video_snapshot[VS_SMOKE_DEMO11_NBG1_PIXEL] ==
          VS_SMOKE_DEMO11_NBG1_RGB565_RIGHT);
    CHECK(g_video_snapshot[VS_SMOKE_DEMO11_NBG1_PIXEL] !=
          no_input[VS_SMOKE_DEMO11_NBG1_PIXEL]);
    CHECK(right_digest != no_input_digest);

    if (load_demo11(&fixture_game, &reference) != 0) {
        return 1;
    }
    for (run = 0U; run < VS_SMOKE_DEMO11_PROGRESS_RUNS; ++run) {
        CHECK(run_lockstep_silent(reference, 0U) == 0);
    }
    CHECK(read_record(reference, &record) == 0);
    later_nbg0 = record.one;
    CHECK(later_nbg0 > no_input_nbg0);
    CHECK(g_video_snapshot[VS_SMOKE_DEMO11_NBG0_PIXEL] !=
          no_input[VS_SMOKE_DEMO11_NBG0_PIXEL]);

    CHECK(vs_instance_destroy(&reference) == VS_OK);
    CHECK(reference == NULL);
    g_option_found = 0;
    g_option_value = NULL;
    g_pad_mask = 0U;
    return 0;
}

/* Paired profile-12 run lengths and the demo_layout sample pixel from
 * tests/fixtures/vdp1-breadth-demo/manifest.json: the 8x8 mode-4 sprite sits at
 * (100,100) and its top-left dot composes to CRAM index 0x210, so the sample
 * pixel is the colour the live palette rotation holds there when the frame is
 * published. The record's palette phase leads the published frame by one loop
 * (the record is written before the composition completes), so the run counts
 * are chosen for three distinct observed samples, never for a phase literal.
 * The exact RGB565 samples are the manifest's observed_measurements; the C
 * contract asserts the sample literals, never a digest literal. */
#define VS_SMOKE_DEMO12_PAIRED_RUNS 4U
#define VS_SMOKE_DEMO12_PROGRESS_RUNS 12U
#define VS_SMOKE_DEMO12_SAMPLE_PIXEL (100U * VS_SMOKE_WIDTH + 100U)
#define VS_SMOKE_DEMO12_SAMPLE_DOT 0x0010U
/* observed_measurements.sample_rgb565: the rotated colour at CRAM[0x210] is
 * green (2016) with no input, blue (31) under Right and white (65535) after the
 * longer no-input run. */
#define VS_SMOKE_DEMO12_RGB565_NO_INPUT 2016U
#define VS_SMOKE_DEMO12_RGB565_RIGHT 31U
#define VS_SMOKE_DEMO12_RGB565_PROGRESS 65535U

/* Prove the shipped profile-12 demo's live palette rotation: a no-input
 * baseline, the same run count with Right held, and a longer no-input run. The
 * palette phase advances autonomously and advances faster under Right; the
 * sample pixel changes with the phase while the source dot in the record stays
 * constant. The demo's only draw path is the JP 2 call / JP 3 return list, so a
 * non-zero sample pixel also proves the one-level call/return drew. */
static int check_demo12_paired_run(void)
{
    struct retro_game_info fixture_game;
    vs_instance *reference = NULL;
    static uint8_t saved[VS_DIRECT_LOAD_IMAGE_CAPACITY];
    static uint16_t no_input[VS_SMOKE_PIXELS];
    demo_record record;
    uint32_t no_input_phase, right_phase, later_phase;
    unsigned run;
    int found = 0;

    if (!g_demo12_supplied) {
        (void)fprintf(stderr, "libretro_smoke: profile 12 demo not supplied; paired run skipped\n");
        return 0;
    }
    (void)memcpy(saved, g_demo12, g_demo12_size);
    g_option_found = 1;
    g_option_value = "12";
    make_fixture_game(&fixture_game, g_demo12, g_demo12_size);

    if (load_demo12(&fixture_game, &reference) != 0) {
        return 1;
    }
    for (run = 0U; run < VS_SMOKE_DEMO12_PAIRED_RUNS; ++run) {
        CHECK(run_lockstep_silent(reference, 0U) == 0);
        if (found == 0 && frame_is_all_zero(g_video_snapshot) == 0) {
            found = 1;
        }
    }
    CHECK(found == 1);
    (void)memcpy(no_input, g_video_snapshot, sizeof no_input);
    CHECK(read_record(reference, &record) == 0);
    CHECK(record.magic == UINT32_C(0x56534450));
    no_input_phase = record.one;
    CHECK(record.cell == VS_SMOKE_DEMO12_SAMPLE_DOT);
    CHECK(no_input_phase != 0U);
    CHECK(no_input[VS_SMOKE_DEMO12_SAMPLE_PIXEL] ==
          VS_SMOKE_DEMO12_RGB565_NO_INPUT);

    if (load_demo12(&fixture_game, &reference) != 0) {
        return 1;
    }
    for (run = 0U; run < VS_SMOKE_DEMO12_PAIRED_RUNS; ++run) {
        CHECK(run_lockstep_silent(reference, 8U) == 0);
    }
    CHECK(read_record(reference, &record) == 0);
    CHECK(record.magic == UINT32_C(0x56534450));
    right_phase = record.one;
    CHECK(record.cell == VS_SMOKE_DEMO12_SAMPLE_DOT);
    CHECK(right_phase > no_input_phase);
    CHECK(g_video_snapshot[VS_SMOKE_DEMO12_SAMPLE_PIXEL] ==
          VS_SMOKE_DEMO12_RGB565_RIGHT);
    CHECK(g_video_snapshot[VS_SMOKE_DEMO12_SAMPLE_PIXEL] !=
          no_input[VS_SMOKE_DEMO12_SAMPLE_PIXEL]);

    if (load_demo12(&fixture_game, &reference) != 0) {
        return 1;
    }
    for (run = 0U; run < VS_SMOKE_DEMO12_PROGRESS_RUNS; ++run) {
        CHECK(run_lockstep_silent(reference, 0U) == 0);
    }
    CHECK(read_record(reference, &record) == 0);
    CHECK(record.magic == UINT32_C(0x56534450));
    later_phase = record.one;
    CHECK(record.cell == VS_SMOKE_DEMO12_SAMPLE_DOT);
    CHECK(later_phase > no_input_phase);
    CHECK(g_video_snapshot[VS_SMOKE_DEMO12_SAMPLE_PIXEL] ==
          VS_SMOKE_DEMO12_RGB565_PROGRESS);
    CHECK(g_video_snapshot[VS_SMOKE_DEMO12_SAMPLE_PIXEL] !=
          no_input[VS_SMOKE_DEMO12_SAMPLE_PIXEL]);

    CHECK(memcmp(saved, g_demo12, g_demo12_size) == 0);
    CHECK(vs_instance_destroy(&reference) == VS_OK);
    CHECK(reference == NULL);
    g_option_found = 0;
    g_option_value = NULL;
    g_pad_mask = 0U;
    return 0;
}

/* Profile 7 through the real core: the tile fixture composes its first frame
 * after the first 269,312-tick run. Each silent run presents one frame and
 * zero audio; the presented frame must be non-black and byte-equal to the
 * lockstep reference's composed frame. */
static int check_profile7_fixture(void)
{
    struct retro_game_info fixture_game;
    vs_instance *reference = NULL;
    int found = 0;
    int run;

    if (!g_fixture7_supplied) {
        (void)fprintf(stderr,
                      "libretro_smoke: profile 7 fixture not supplied "
                      "(pass --fixture 7 <original-tile-game/program.bin>); skipped\n");
        return 0;
    }
    g_option_found = 1;
    g_option_value = "7";
    make_fixture_game(&fixture_game, g_fixture7, g_fixture7_size);
    CHECK(p_retro_load_game(&fixture_game));
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2_TILE, &reference) == VS_OK);
    CHECK(reference != NULL);
    CHECK(vs_instance_load_direct(reference, g_fixture7, g_fixture7_size,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS) == VS_OK);
    g_reference_tick = 0U;
    g_pad_mask = 0U;
    for (run = 0; run < 6 && found == 0; ++run) {
        vs_video_frame_info info;
        vs_status copy_status;

        CHECK(run_lockstep_silent(reference, 0U) == 0);
        copy_status = vs_instance_copy_video_frame(reference, g_reference_rgb555,
                                                   sizeof g_reference_rgb555, &info);
        if (copy_status == VS_OK) {
            reference_rgb555be_to_rgb565(g_reference_rgb555, g_reference_rgb565,
                                         VS_SMOKE_PIXELS);
            if (frame_is_all_zero(g_reference_rgb565) == 0) {
                CHECK(frame_is_all_zero(g_video_snapshot) == 0);
                CHECK(memcmp(g_video_snapshot, g_reference_rgb565,
                             sizeof g_video_snapshot) == 0);
                found = 1;
            }
        }
    }
    CHECK(found == 1);
    CHECK(vs_instance_destroy(&reference) == VS_OK);
    CHECK(reference == NULL);
    g_option_found = 0;
    g_option_value = NULL;
    g_pad_mask = 0U;
    return 0;
}

/* Profile 6 through the real core: the interrupt guest writes no VDP state, so
 * the wrapper keeps presenting its black frame. The reference's done word must
 * reach 1, proving the silent advance was not truncated after one chunk. */
static int check_profile6_fixture(void)
{
    struct retro_game_info fixture_game;
    vs_instance *reference = NULL;
    uint8_t done_bytes[4];
    uint32_t done = 0U;
    int run;

    if (!g_fixture6_supplied) {
        (void)fprintf(stderr,
                      "libretro_smoke: profile 6 fixture not supplied "
                      "(pass --fixture 6 <profile6_interrupt_c.bin>); skipped\n");
        return 0;
    }
    g_option_found = 1;
    g_option_value = "6";
    make_fixture_game(&fixture_game, g_fixture6, g_fixture6_size);
    CHECK(p_retro_load_game(&fixture_game));
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2, &reference) == VS_OK);
    CHECK(reference != NULL);
    CHECK(vs_instance_load_direct(reference, g_fixture6, g_fixture6_size,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS) == VS_OK);
    g_reference_tick = 0U;
    g_pad_mask = 0U;
    for (run = 0; run < 8; ++run) {
        CHECK(run_lockstep_silent(reference, 0U) == 0);
        CHECK(frame_is_all_zero(g_video_snapshot) == 1);
        done = 0U;
        if (vs_instance_read_memory(reference, UINT32_C(0x06020010), done_bytes,
                                    sizeof done_bytes) == VS_OK) {
            done = read_be32(done_bytes);
        }
        if (done == 1U) {
            break;
        }
    }
    CHECK(done == 1U);
    CHECK(vs_instance_destroy(&reference) == VS_OK);
    CHECK(reference == NULL);
    g_option_found = 0;
    g_option_value = NULL;
    g_pad_mask = 0U;
    return 0;
}

/* Profile 8 through the real core: the indexed guest composes, so the
 * presented frame is non-black and byte-equal to the lockstep reference. */
static int check_profile8_fixture(void)
{
    struct retro_game_info fixture_game;
    vs_instance *reference = NULL;
    int found = 0;
    int run;

    if (!g_fixture8_supplied) {
        (void)fprintf(stderr,
                      "libretro_smoke: profile 8 fixture not supplied "
                      "(pass --fixture 8 <original-indexed-game/program.bin>); skipped\n");
        return 0;
    }
    g_option_found = 1;
    g_option_value = "8";
    make_fixture_game(&fixture_game, g_fixture8, g_fixture8_size);
    CHECK(p_retro_load_game(&fixture_game));
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2_INDEXED, &reference) == VS_OK);
    CHECK(reference != NULL);
    CHECK(vs_instance_load_direct(reference, g_fixture8, g_fixture8_size,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS) == VS_OK);
    g_reference_tick = 0U;
    g_pad_mask = 0U;
    for (run = 0; run < 6 && found == 0; ++run) {
        vs_video_frame_info info;
        vs_status copy_status;

        CHECK(run_lockstep_silent(reference, 0U) == 0);
        copy_status = vs_instance_copy_video_frame(reference, g_reference_rgb555,
                                                   sizeof g_reference_rgb555, &info);
        if (copy_status == VS_OK) {
            reference_rgb555be_to_rgb565(g_reference_rgb555, g_reference_rgb565,
                                         VS_SMOKE_PIXELS);
            if (frame_is_all_zero(g_reference_rgb565) == 0) {
                CHECK(frame_is_all_zero(g_video_snapshot) == 0);
                CHECK(memcmp(g_video_snapshot, g_reference_rgb565,
                             sizeof g_video_snapshot) == 0);
                found = 1;
            }
        }
    }
    CHECK(found == 1);
    CHECK(vs_instance_destroy(&reference) == VS_OK);
    CHECK(reference == NULL);
    g_option_found = 0;
    g_option_value = NULL;
    g_pad_mask = 0U;
    return 0;
}

/* Paired profile-9 run lengths. The demo's first frame composes during its
 * second run and each later run adds about three 81,400-tick loop iterations,
 * so four runs leave the upper bar cells empty and ten runs fill the bar. */
#define VS_SMOKE_DEMO9_PAIRED_RUNS 4U
#define VS_SMOKE_DEMO9_PROGRESS_RUNS 10U
/* demo_layout samples from tests/fixtures/command-demo/manifest.json: the
 * sprite row at y=100, the background far from the sprite path, and the bar
 * column at cell x=38 (pixels 304-311). */
#define VS_SMOKE_DEMO9_SPRITE_PIXEL (100U * VS_SMOKE_WIDTH + 44U)
#define VS_SMOKE_DEMO9_BACKGROUND_PIXEL (200U * VS_SMOKE_WIDTH + 200U)
#define VS_SMOKE_DEMO9_BAR_PIXEL (128U * VS_SMOKE_WIDTH + 305U)
/* observed_measurements.sprite_sample_rgb565 pins these exact samples: the
 * no-input baseline is the bright sprite and the Right-shifted sprite reveals
 * the checkerboard cell beneath it. */
#define VS_SMOKE_DEMO9_SPRITE_RGB565_NO_INPUT 65504U
#define VS_SMOKE_DEMO9_SPRITE_RGB565_RIGHT 2016U

/* Reload the demo into the wrapper and the lockstep reference at tick 0. The
 * reference is created once and reset on later calls. */
static int load_demo9(const struct retro_game_info *game, vs_instance **reference,
                      vs_profile_id profile)
{
    CHECK(p_retro_load_game(game));
    if (*reference == NULL) {
        CHECK(vs_instance_create(profile, reference) == VS_OK);
        CHECK(*reference != NULL);
    } else {
        CHECK(vs_instance_reset(*reference) == VS_OK);
    }
    CHECK(vs_instance_load_direct(*reference, g_demo9, g_demo9_size,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS) == VS_OK);
    g_reference_tick = 0U;
    g_pad_mask = 0U;
    return 0;
}

/* Prove the shipped profile-9 demo's visible input response and progress: a
 * no-input baseline, the same run count with Right held, and a longer no-input
 * run. The sprite sample must differ under Right, the background sample must
 * be identical, and the bar sample must fill over the longer run. */
static int check_demo9_paired_run(void)
{
    struct retro_game_info fixture_game;
    vs_instance *reference = NULL;
    static uint16_t no_input[VS_SMOKE_PIXELS];
    demo_record record;
    uint32_t no_input_x;
    uint32_t no_input_progress;
    uint32_t right_x;
    uint32_t later_progress;
    unsigned run;
    int found = 0;

    if (!g_demo9_supplied) {
        (void)fprintf(stderr, "libretro_smoke: profile 9 demo not supplied; paired run skipped\n");
        return 0;
    }
    g_option_found = 1;
    g_option_value = "9";
    make_fixture_game(&fixture_game, g_demo9, g_demo9_size);

    if (load_demo9(&fixture_game, &reference,
                   VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY) != 0) {
        return 1;
    }
    for (run = 0U; run < VS_SMOKE_DEMO9_PAIRED_RUNS; ++run) {
        CHECK(run_lockstep_silent(reference, 0U) == 0);
        if (found == 0 && frame_is_all_zero(g_video_snapshot) == 0) {
            found = 1;
        }
    }
    CHECK(found == 1);
    (void)memcpy(no_input, g_video_snapshot, sizeof no_input);
    CHECK(read_record(reference, &record) == 0);
    CHECK(record.magic == UINT32_C(0x56534747));
    no_input_x = record.one;
    no_input_progress = record.cell;
    CHECK(no_input_x == 40U);

    if (load_demo9(&fixture_game, &reference,
                   VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY) != 0) {
        return 1;
    }
    for (run = 0U; run < VS_SMOKE_DEMO9_PAIRED_RUNS; ++run) {
        CHECK(run_lockstep_silent(reference, 8U) == 0);
    }
    CHECK(read_record(reference, &record) == 0);
    CHECK(record.magic == UINT32_C(0x56534747));
    right_x = record.one;
    CHECK(right_x > no_input_x);
    CHECK(no_input[VS_SMOKE_DEMO9_SPRITE_PIXEL] ==
          VS_SMOKE_DEMO9_SPRITE_RGB565_NO_INPUT);
    CHECK(g_video_snapshot[VS_SMOKE_DEMO9_SPRITE_PIXEL] ==
          VS_SMOKE_DEMO9_SPRITE_RGB565_RIGHT);
    CHECK(g_video_snapshot[VS_SMOKE_DEMO9_SPRITE_PIXEL] !=
          no_input[VS_SMOKE_DEMO9_SPRITE_PIXEL]);
    CHECK(g_video_snapshot[VS_SMOKE_DEMO9_BACKGROUND_PIXEL] ==
          no_input[VS_SMOKE_DEMO9_BACKGROUND_PIXEL]);

    if (load_demo9(&fixture_game, &reference,
                   VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY) != 0) {
        return 1;
    }
    for (run = 0U; run < VS_SMOKE_DEMO9_PROGRESS_RUNS; ++run) {
        CHECK(run_lockstep_silent(reference, 0U) == 0);
    }
    CHECK(read_record(reference, &record) == 0);
    CHECK(record.magic == UINT32_C(0x56534747));
    later_progress = record.cell;
    CHECK(later_progress > no_input_progress);
    CHECK(g_video_snapshot[VS_SMOKE_DEMO9_BAR_PIXEL] !=
          no_input[VS_SMOKE_DEMO9_BAR_PIXEL]);

    CHECK(vs_instance_destroy(&reference) == VS_OK);
    CHECK(reference == NULL);
    g_option_found = 0;
    g_option_value = NULL;
    g_pad_mask = 0U;
    return 0;
}

/* Mismatch control: the profile-9 demo loaded as profile 6 faults at the first
 * tile-only register store inside its first run. Assert the observable
 * contract (one "guest fault" message, one presented frame, zero audio, no
 * crash), then a raw second run adds no message because the wrapper skips the
 * pad query once faulted. */
static int check_demo9_mismatch(void)
{
    struct retro_game_info fixture_game;
    vs_instance *reference = NULL;
    unsigned before;

    if (!g_demo9_supplied) {
        (void)fprintf(stderr, "libretro_smoke: profile 9 demo not supplied; mismatch skipped\n");
        return 0;
    }
    g_option_found = 1;
    g_option_value = "6";
    make_fixture_game(&fixture_game, g_demo9, g_demo9_size);

    CHECK(p_retro_load_game(&fixture_game));
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2, &reference) == VS_OK);
    CHECK(reference != NULL);
    CHECK(vs_instance_load_direct(reference, g_demo9, g_demo9_size,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS) == VS_OK);
    g_reference_tick = 0U;
    g_pad_mask = 0U;

    before = g_message_count;
    CHECK(run_lockstep_silent(reference, 0U) == 0);
    CHECK(g_message_count == before + 1U);
    CHECK(strstr(g_last_message, "guest fault") != NULL);
    CHECK(g_video_frames == 1U);
    CHECK(g_audio_batch_calls == 0U);
    CHECK(g_audio_frames == 0U);

    /* Post-fault raw run: the wrapper no longer queries the pad, so the
     * lockstep wrapper is not used here. One frame, no new message. */
    reset_run_counters();
    p_retro_run();
    CHECK(g_video_frames == 1U);
    CHECK(g_video_shape_errors == 0U);
    CHECK(g_input_state_calls == 0U);   /* pad query skipped once faulted */
    CHECK(g_message_count == before + 1U);
    CHECK(g_audio_batch_calls == 0U);
    CHECK(g_audio_frames == 0U);

    CHECK(vs_instance_destroy(&reference) == VS_OK);
    CHECK(reference == NULL);
    g_option_found = 0;
    g_option_value = NULL;
    g_pad_mask = 0U;
    return 0;
}

/* Profile 9 registers only when its demo is supplied (committed in Plan
 * 51-02): one silent run presents one frame and submits zero audio. */
static int check_profile9_demo(void)
{
    struct retro_game_info fixture_game;
    vs_instance *reference = NULL;

    if (!g_demo9_supplied) {
        (void)fprintf(stderr, "libretro_smoke: profile 9 demo not supplied; skipped\n");
        return 0;
    }
    g_option_found = 1;
    g_option_value = "9";
    make_fixture_game(&fixture_game, g_demo9, g_demo9_size);
    CHECK(p_retro_load_game(&fixture_game));
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY, &reference) == VS_OK);
    CHECK(reference != NULL);
    CHECK(vs_instance_load_direct(reference, g_demo9, g_demo9_size,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS) == VS_OK);
    g_reference_tick = 0U;
    g_pad_mask = 0U;
    CHECK(run_lockstep_silent(reference, 0U) == 0);
    CHECK(vs_instance_destroy(&reference) == VS_OK);
    CHECK(reference == NULL);
    g_option_found = 0;
    g_option_value = NULL;
    g_pad_mask = 0U;
    return 0;
}

int main(int argc, char **argv)
{
    struct retro_game_info game;
    vs_instance *reference = NULL;
    void *handle;
    int run;
    int found = 0;
    int index;

    _Static_assert(sizeof(void *) == sizeof(p_retro_init),
                   "function and object pointers must be the same size");

    if (argc < 5) {
        (void)fprintf(stderr,
                      "usage: %s <path-to-virtuasaturn_libretro.so> <demo.vsimg> "
                      "<reference.wav> <virtuasaturn_libretro.info> "
                      "[--fixture <6|7|8> <path>]... [--demo9 <path>] [--demo11 <path>] "
                      "[--demo12 <path>]\n",
                      argv[0]);
        return 2;
    }

    if (load_fixture(argv[2]) != 0) {
        return 1;
    }
    if (load_wav(argv[3]) != 0) {
        return 1;
    }
    if (load_info(argv[4]) != 0) {
        return 1;
    }

    /* Bounded optional-argument parser: the base five arguments are fixed and
     * every extra flag consumes a fixed number of following arguments. A
     * supplied path that cannot be read fails the run; only an absent flag is
     * a printed skip. */
    for (index = 5; index < argc;) {
        if (strcmp(argv[index], "--fixture") == 0) {
            const char *profile;

            if (index + 2 >= argc) {
                (void)fprintf(stderr, "libretro_smoke: --fixture needs <profile> <path>\n");
                return 2;
            }
            profile = argv[index + 1];
            if (strcmp(profile, "6") == 0) {
                if (load_fixture_into(argv[index + 2], g_fixture6, sizeof g_fixture6,
                                      0U, &g_fixture6_size) != 0) {
                    return 1;
                }
                g_fixture6_supplied = 1;
            } else if (strcmp(profile, "7") == 0) {
                if (load_fixture_into(argv[index + 2], g_fixture7, sizeof g_fixture7,
                                      0U, &g_fixture7_size) != 0) {
                    return 1;
                }
                g_fixture7_supplied = 1;
            } else if (strcmp(profile, "8") == 0) {
                if (load_fixture_into(argv[index + 2], g_fixture8, sizeof g_fixture8,
                                      0U, &g_fixture8_size) != 0) {
                    return 1;
                }
                g_fixture8_supplied = 1;
            } else {
                (void)fprintf(stderr, "libretro_smoke: unknown fixture profile %s\n",
                              profile);
                return 2;
            }
            index += 3;
        } else if (strcmp(argv[index], "--demo9") == 0) {
            if (index + 1 >= argc) {
                (void)fprintf(stderr, "libretro_smoke: --demo9 needs <path>\n");
                return 2;
            }
            if (load_fixture_into(argv[index + 1], g_demo9, sizeof g_demo9,
                                  0U, &g_demo9_size) != 0) {
                return 1;
            }
            g_demo9_supplied = 1;
            index += 2;
        } else if (strcmp(argv[index], "--demo11") == 0) {
            if (index + 1 >= argc) {
                (void)fprintf(stderr, "libretro_smoke: --demo11 needs <path>\n");
                return 2;
            }
            if (load_fixture_into(argv[index + 1], g_demo11, sizeof g_demo11,
                                  0U, &g_demo11_size) != 0) {
                return 1;
            }
            g_demo11_supplied = 1;
            index += 2;
        } else if (strcmp(argv[index], "--demo12") == 0) {
            if (index + 1 >= argc) {
                (void)fprintf(stderr, "libretro_smoke: --demo12 needs <path>\n");
                return 2;
            }
            if (load_fixture_into(argv[index + 1], g_demo12, sizeof g_demo12,
                                  0U, &g_demo12_size) != 0) {
                return 1;
            }
            g_demo12_supplied = 1;
            index += 2;
        } else {
            (void)fprintf(stderr, "libretro_smoke: unknown argument %s\n", argv[index]);
            return 2;
        }
    }

    handle = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
    if (handle == NULL) {
        (void)fprintf(stderr, "libretro_smoke: dlopen failed: %s\n", dlerror());
        return 1;
    }

    RESOLVE(handle, p_retro_init, "retro_init");
    RESOLVE(handle, p_retro_deinit, "retro_deinit");
    RESOLVE(handle, p_retro_api_version, "retro_api_version");
    RESOLVE(handle, p_retro_get_system_info, "retro_get_system_info");
    RESOLVE(handle, p_retro_get_system_av_info, "retro_get_system_av_info");
    RESOLVE(handle, p_retro_set_environment, "retro_set_environment");
    RESOLVE(handle, p_retro_set_video_refresh, "retro_set_video_refresh");
    RESOLVE(handle, p_retro_set_audio_sample, "retro_set_audio_sample");
    RESOLVE(handle, p_retro_set_audio_sample_batch, "retro_set_audio_sample_batch");
    RESOLVE(handle, p_retro_set_input_poll, "retro_set_input_poll");
    RESOLVE(handle, p_retro_set_input_state, "retro_set_input_state");
    RESOLVE(handle, p_retro_set_controller_port_device, "retro_set_controller_port_device");
    RESOLVE(handle, p_retro_load_game, "retro_load_game");
    RESOLVE(handle, p_retro_load_game_special, "retro_load_game_special");
    RESOLVE(handle, p_retro_unload_game, "retro_unload_game");
    RESOLVE(handle, p_retro_run, "retro_run");
    RESOLVE(handle, p_retro_reset, "retro_reset");
    RESOLVE(handle, p_retro_get_region, "retro_get_region");
    RESOLVE(handle, p_retro_serialize_size, "retro_serialize_size");
    RESOLVE(handle, p_retro_serialize, "retro_serialize");
    RESOLVE(handle, p_retro_unserialize, "retro_unserialize");
    RESOLVE(handle, p_retro_get_memory_data, "retro_get_memory_data");
    RESOLVE(handle, p_retro_get_memory_size, "retro_get_memory_size");
    RESOLVE(handle, p_retro_cheat_reset, "retro_cheat_reset");
    RESOLVE(handle, p_retro_cheat_set, "retro_cheat_set");

    p_retro_set_environment(environment_callback);
    p_retro_set_video_refresh(video_refresh_callback);
    p_retro_set_audio_sample(audio_sample_callback);
    p_retro_set_audio_sample_batch(audio_sample_batch_callback);
    p_retro_set_input_poll(input_poll_callback);
    p_retro_set_input_state(input_state_callback);
    p_retro_init();

    CHECK(p_retro_api_version() == 1);
    if (check_system_info() != 0) {
        (void)dlclose(handle);
        return 1;
    }
    if (check_av_info() != 0) {
        (void)dlclose(handle);
        return 1;
    }
    if (check_reference_literals() != 0) {
        (void)dlclose(handle);
        return 1;
    }
    if (check_option_definitions() != 0) {
        (void)dlclose(handle);
        return 1;
    }

    if (check_admission_rejections() != 0) {
        (void)dlclose(handle);
        return 1;
    }
    if (check_drain_control() != 0) {
        (void)dlclose(handle);
        return 1;
    }

    (void)memset(&game, 0, sizeof game);
    game.path = argv[2];
    game.data = g_fixture;
    game.size = g_fixture_size;

    /* Phase 43 IN-09: a frontend that rejects RGB565 must fail the load with a
     * message and leave no loaded state; the following run presents black. */
    g_reject_pixel_format = true;
    {
        const unsigned before = g_message_count;

        CHECK(!p_retro_load_game(&game));
        CHECK(g_message_count == before + 1U);
        CHECK(strstr(g_last_message, "RGB565") != NULL);
    }
    reset_run_counters();
    (void)memset(g_video_snapshot, 0xFF, sizeof g_video_snapshot);
    p_retro_run();
    CHECK(g_video_frames == 1U);
    CHECK(g_video_shape_errors == 0U);
    if (check_black_frame(g_video_snapshot) != 0) {
        (void)dlclose(handle);
        return 1;
    }
    g_reject_pixel_format = false;

    CHECK(p_retro_load_game(&game));
    CHECK(g_pixel_format_calls == 2U);
    CHECK(g_pixel_format_rgb565);
    if (check_input_descriptors() != 0) {
        (void)dlclose(handle);
        return 1;
    }

    /* The 65,536-byte admission boundary is accepted; unload is safe. */
    (void)memset(g_boundary_image, 0, sizeof g_boundary_image);
    game.path = "boundary.vsimg";
    game.data = g_boundary_image;
    game.size = sizeof g_boundary_image;
    CHECK(p_retro_load_game(&game));
    p_retro_unload_game();

    /* Reload the demo for the frame tests. */
    game.path = argv[2];
    game.data = g_fixture;
    game.size = g_fixture_size;
    CHECK(p_retro_load_game(&game));

    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_AUDIO, &reference) == VS_OK);
    CHECK(reference != NULL);
    CHECK(vs_instance_load_direct(reference, g_fixture, g_fixture_size,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS) == VS_OK);

    p_retro_set_controller_port_device(0U, RETRO_DEVICE_JOYPAD);
    p_retro_set_controller_port_device(0U, RETRO_DEVICE_ANALOG);
    p_retro_set_controller_port_device(1U, RETRO_DEVICE_JOYPAD);

    /* Phase 45 tracer: a Right press moves the demo's cell from 1 to 2; every
     * healthy run polls once, queries 13 buttons and submits exactly 526 frames
     * in one batch call. The press is held until the record shows the move
     * (the demo's first publish lands in its second run). */
    {
        const unsigned messages_before = g_message_count;
        demo_record record;
        int record_seen = 0;

        g_reference_tick = 0U;
        g_pad_mask = 8U;
        found = 0;
        for (run = 1; run <= 6; ++run) {
            reset_run_counters();
            CHECK(reference_schedule(reference, g_pad_mask, g_reference_tick) == 0);
            p_retro_run();
            CHECK(g_video_frames == 1U);
            CHECK(g_video_shape_errors == 0U);
            CHECK(g_input_polls == 1U);
            CHECK(g_input_state_calls == 13U);
            CHECK(g_input_shape_errors == 0U);
            CHECK(g_audio_batch_calls == 1U);
            CHECK(g_audio_frames == VS_SMOKE_AUDIO_FRAMES);
            CHECK(g_audio_batch_frames == VS_SMOKE_AUDIO_FRAMES);
            CHECK(g_audio_samples == 0U);
            CHECK(reference_advance_frame(reference, NULL, NULL, NULL,
                                          &g_reference_tick, 1) == 0);
            CHECK(read_record(reference, &record) == 0);
            if (record.magic == UINT32_C(0x56534747) && record.cell == 2U) {
                record_seen = 1;
            }
            if (found == 0 && frame_is_all_zero(g_video_snapshot) == 0) {
                vs_video_frame_info info;
                const vs_status copy_status = vs_instance_copy_video_frame(
                    reference, g_reference_rgb555, sizeof g_reference_rgb555, &info);

                CHECK(copy_status == VS_OK);
                reference_rgb555be_to_rgb565(g_reference_rgb555, g_reference_rgb565,
                                             VS_SMOKE_PIXELS);
                CHECK(memcmp(g_video_snapshot, g_reference_rgb565,
                             sizeof g_video_snapshot) == 0);
                found = 1;
            }
        }
        CHECK(record_seen == 1);
        CHECK(found == 1);
        CHECK(g_message_count == messages_before);
        g_pad_mask = 0U;
    }

    /* Phase 45 WAV comparison: reload the demo and the reference to tick 0,
     * then drive the same 16-frame sequence the headless writer used (one event
     * per run at the current tick, masks 0,0,8,0,32,0,8,0,32,0,4,0,4,0,4,32).
     * The accumulated batch PCM must be byte-identical to the reference data
     * chunk; the 44.1 kHz header is a playback label, so no resampling is
     * performed. */
    {
        static const uint32_t wav_masks[16] = {
            0U, 0U, 8U, 0U, 32U, 0U, 8U, 0U, 32U, 0U, 4U, 0U, 4U, 0U, 4U, 32U,
        };
        unsigned index;
        unsigned video_total = 0U;

        CHECK(p_retro_load_game(&game));
        CHECK(vs_instance_reset(reference) == VS_OK);
        CHECK(vs_instance_load_direct(reference, g_fixture, g_fixture_size,
                                      VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                      VS_DIRECT_LOAD_DEFAULT_ADDRESS) == VS_OK);
        g_reference_tick = 0U;
        g_capture_total = 1;
        g_audio_total_bytes = 0U;
        g_capture_overflow = 0U;

        for (index = 0U; index < 16U; ++index) {
            reset_run_counters();
            g_pad_mask = wav_masks[index];
            CHECK(reference_schedule(reference, g_pad_mask, g_reference_tick) == 0);
            p_retro_run();
            CHECK(g_video_frames == 1U);
            CHECK(g_video_shape_errors == 0U);
            CHECK(g_audio_batch_calls == 1U);
            CHECK(g_audio_batch_frames == VS_SMOKE_AUDIO_FRAMES);
            video_total += g_video_frames;
            CHECK(reference_advance_frame(reference, NULL, NULL, NULL,
                                          &g_reference_tick, 1) == 0);
        }

        g_capture_total = 0;
        g_pad_mask = 0U;
        CHECK(g_capture_overflow == 0U);
        CHECK(g_audio_total_bytes == VS_SMOKE_PCM_BYTES);
        CHECK(g_audio_total_bytes == 16U * VS_SMOKE_AUDIO_FRAMES * 4U);
        CHECK(video_total == 16U);
        CHECK(memcmp(g_audio_total, g_wav_data, VS_SMOKE_PCM_BYTES) == 0);
    }

    /* Reset both sides so the retained Phase 44 blocks start from tick 0. */
    p_retro_reset();
    CHECK(vs_instance_reset(reference) == VS_OK);
    CHECK(vs_instance_load_direct(reference, g_fixture, g_fixture_size,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS) == VS_OK);
    g_reference_tick = 0U;
    found = 0;

    /* Run 1: no composition has completed yet, so the presented frame is black. */
    reset_run_counters();
    (void)memset(g_video_snapshot, 0, sizeof g_video_snapshot);
    p_retro_run();
    CHECK(g_video_frames == 1U);
    CHECK(g_video_shape_errors == 0U);
    CHECK(g_input_polls == 1U);
    CHECK(g_input_state_calls == 13U);
    CHECK(g_input_shape_errors == 0U);
    /* Phase 45 submits the run's audio once: one batch call with 526 frames and
     * no per-sample fallback. */
    CHECK(g_audio_samples == 0U);
    CHECK(g_audio_batch_calls == 1U);
    CHECK(g_audio_frames == VS_SMOKE_AUDIO_FRAMES);
    CHECK(g_audio_batch_frames == VS_SMOKE_AUDIO_FRAMES);
    if (check_black_frame(g_video_snapshot) != 0) {
        (void)dlclose(handle);
        return 1;
    }
    /* Reference pacing proof: the reference mirror's first healthy frame
     * consumes exactly 269,312 ticks in exactly 66 advance calls (65 x 4,096
     * plus one 3,072); the loaded core's internal advance calls are not
     * observable from the libretro API. */
    {
        uint64_t measured_ticks = 0U;        unsigned measured_calls = 0U;
        vs_advance_stop_reason measured_stop = VS_ADVANCE_STOP_BUDGET_EXHAUSTED;
        const int measured_rc = reference_advance_frame(reference, &measured_ticks,
                                                        &measured_calls, &measured_stop,
                                                        &g_reference_tick, 1);

        if (measured_rc != 0 || measured_stop != VS_ADVANCE_STOP_BUDGET_EXHAUSTED) {
            (void)fprintf(stderr,
                          "libretro_smoke: measured frame stopped early: rc=%d stop=%d "
                          "consumed=%llu calls=%u\n",
                          measured_rc, (int)measured_stop,
                          (unsigned long long)measured_ticks, measured_calls);
        }
        CHECK(measured_rc == 0);
        CHECK(measured_stop == VS_ADVANCE_STOP_BUDGET_EXHAUSTED);
        CHECK(measured_ticks == VS_SMOKE_TICKS_PER_FRAME);
        CHECK(measured_calls == 66U);
    }

    /* Runs 2 through 6: find the first non-black authored frame and compare it
     * pixel for pixel against the independent lockstep reference. */
    for (run = 2; run <= 6; ++run) {
        vs_video_frame_info info;
        vs_status copy_status;

        reset_run_counters();
        p_retro_run();
        CHECK(g_video_frames == 1U);
        CHECK(g_video_shape_errors == 0U);
        CHECK(g_input_polls == 1U);
        CHECK(g_input_state_calls == 13U);
        CHECK(g_input_shape_errors == 0U);
        CHECK(g_audio_batch_calls == 1U);
        CHECK(g_audio_frames == VS_SMOKE_AUDIO_FRAMES);

        CHECK(reference_advance_frame(reference, NULL, NULL, NULL, &g_reference_tick, 1) == 0);
        copy_status = vs_instance_copy_video_frame(reference, g_reference_rgb555,
                                                   sizeof g_reference_rgb555, &info);
        if (!found && frame_is_all_zero(g_video_snapshot) == 0) {
            /* The wrapper presented a non-black frame on this run. */
            CHECK(copy_status == VS_OK);
            reference_rgb555be_to_rgb565(g_reference_rgb555, g_reference_rgb565,
                                         VS_SMOKE_PIXELS);
            CHECK(memcmp(g_video_snapshot, g_reference_rgb565, sizeof g_video_snapshot) == 0);
            found = 1;
        }
    }
    CHECK(found == 1);

    /* Duplication: after the first composition, a run with no new composition
     * must re-present the previous frame byte for byte. */
    {
        int duplicate_seen = 0;

        for (run = 0; run < 4 && duplicate_seen == 0; ++run) {
            reset_run_counters();
            p_retro_run();
            CHECK(g_video_frames == 1U);
            CHECK(g_video_shape_errors == 0U);
            CHECK(g_input_polls == 1U);
            CHECK(g_input_state_calls == 13U);
            CHECK(g_input_shape_errors == 0U);
            CHECK(g_audio_batch_calls == 1U);
            CHECK(g_audio_frames == VS_SMOKE_AUDIO_FRAMES);
            CHECK(reference_advance_frame(reference, NULL, NULL, NULL, &g_reference_tick, 1) == 0);
            if (memcmp(g_video_snapshot, g_previous_video, sizeof g_video_snapshot) == 0) {
                duplicate_seen = 1;
            }
        }
        CHECK(duplicate_seen == 1);
    }

    /* Reset reloads the retained image and restarts the demo: the first run is
     * black again, then the authored frame reappears within six runs and still
     * matches the independently converted reference. */
    p_retro_reset();
    CHECK(vs_instance_reset(reference) == VS_OK);
    CHECK(vs_instance_load_direct(reference, g_fixture, g_fixture_size,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS) == VS_OK);

    reset_run_counters();
    (void)memset(g_video_snapshot, 0xFF, sizeof g_video_snapshot);
    p_retro_run();
    CHECK(g_video_frames == 1U);
    CHECK(g_video_shape_errors == 0U);
    CHECK(frame_is_all_zero(g_video_snapshot) == 1);
    CHECK(g_audio_batch_calls == 1U);
    CHECK(g_audio_frames == VS_SMOKE_AUDIO_FRAMES);
    CHECK(reference_advance_frame(reference, NULL, NULL, NULL, &g_reference_tick, 1) == 0);

    found = 0;
    for (run = 0; run < 6; ++run) {
        vs_video_frame_info info;
        vs_status copy_status;

        reset_run_counters();
        p_retro_run();
        CHECK(g_video_frames == 1U);
        CHECK(g_video_shape_errors == 0U);
        CHECK(g_audio_batch_calls == 1U);
        CHECK(g_audio_frames == VS_SMOKE_AUDIO_FRAMES);
        CHECK(reference_advance_frame(reference, NULL, NULL, NULL, &g_reference_tick, 1) == 0);
        copy_status = vs_instance_copy_video_frame(reference, g_reference_rgb555,
                                                   sizeof g_reference_rgb555, &info);
        if (found == 0 && frame_is_all_zero(g_video_snapshot) == 0) {
            CHECK(copy_status == VS_OK);
            reference_rgb555be_to_rgb565(g_reference_rgb555, g_reference_rgb565,
                                         VS_SMOKE_PIXELS);
            CHECK(memcmp(g_video_snapshot, g_reference_rgb565, sizeof g_video_snapshot) == 0);
            found = 1;
        }
    }
    CHECK(found == 1);

    /* Reset bookkeeping: a stale last_scheduled_tick would suppress the event
     * after reset and leave the cell at 1. Drive a Right press from tick 0 and
     * require the cell to reach 2. */
    p_retro_reset();
    CHECK(vs_instance_reset(reference) == VS_OK);
    CHECK(vs_instance_load_direct(reference, g_fixture, g_fixture_size,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                  VS_DIRECT_LOAD_DEFAULT_ADDRESS) == VS_OK);
    g_reference_tick = 0U;
    g_pad_mask = 0U;
    CHECK(drive_until(reference, 8U, 2U, 0U, 0U, 0U, 6U) == 0);
    g_pad_mask = 0U;

    /* Guest fault: a 2-byte zero image faults on its first instruction. The
     * first run presents one all-zero frame and one message; the second run
     * presents a frame and adds no message; reset clears the fault so the next
     * run reports again. The frontend is never aborted. */
    {
        static const uint8_t zero_image[2] = {0x00U, 0x00U};
        struct retro_game_info fault_game;
        unsigned before;

        (void)memset(&fault_game, 0, sizeof fault_game);
        fault_game.path = "smoke.vsimg";
        fault_game.data = zero_image;
        fault_game.size = sizeof zero_image;
        CHECK(p_retro_load_game(&fault_game));

        before = g_message_count;
        reset_run_counters();
        p_retro_run();
        CHECK(g_video_frames == 1U);
        CHECK(g_video_shape_errors == 0U);
        CHECK(frame_is_all_zero(g_video_snapshot) == 1);
        CHECK(g_message_count == before + 1U);
        CHECK(strstr(g_last_message, "guest fault") != NULL);
        CHECK(g_audio_frames == 0U);
        CHECK(g_audio_batch_calls == 0U);
        CHECK(g_audio_samples == 0U);

        reset_run_counters();
        p_retro_run();
        CHECK(g_video_frames == 1U);
        CHECK(g_video_shape_errors == 0U);
        CHECK(g_message_count == before + 1U);
        CHECK(g_audio_frames == 0U);
        CHECK(g_audio_batch_calls == 0U);

        before = g_message_count;
        p_retro_reset();
        reset_run_counters();
        p_retro_run();
        CHECK(g_video_frames == 1U);
        CHECK(g_video_shape_errors == 0U);
        CHECK(g_message_count == before + 1U);
        CHECK(strstr(g_last_message, "guest fault") != NULL);
        CHECK(g_audio_frames == 0U);
        CHECK(g_audio_batch_calls == 0U);
    }

    /* Full input behavior: the documented cell/token/count/win progression,
     * then the nine non-observed aliases (RetroPad A included) leave the record
     * unchanged, proving Saturn A is RetroPad B. */
    if (drive_sequence(&game, reference) != 0) {
        (void)dlclose(handle);
        return 1;
    }
    {
        static const unsigned alias_ids[] = {
            RETRO_DEVICE_ID_JOYPAD_UP, RETRO_DEVICE_ID_JOYPAD_DOWN,
            RETRO_DEVICE_ID_JOYPAD_A, RETRO_DEVICE_ID_JOYPAD_R,
            RETRO_DEVICE_ID_JOYPAD_Y, RETRO_DEVICE_ID_JOYPAD_X,
            RETRO_DEVICE_ID_JOYPAD_L, RETRO_DEVICE_ID_JOYPAD_L2,
            RETRO_DEVICE_ID_JOYPAD_R2,
        };
        size_t alias;

        for (alias = 0U; alias < sizeof alias_ids / sizeof alias_ids[0]; ++alias) {
            size_t entry;
            uint32_t bit = 0U;

            for (entry = 0U; entry < sizeof g_test_pad_map / sizeof g_test_pad_map[0]; ++entry) {
                if (g_test_pad_map[entry].retro_id == alias_ids[alias]) {
                    bit = UINT32_C(1) << g_test_pad_map[entry].saturn_bit;
                    break;
                }
            }
            CHECK(bit != 0U);
            /* drive_sequence ends at cell 2 with no tokens; each alias alone
             * must leave the record unchanged. */
            CHECK(drive_hold(reference, bit, 3U, 2U, 0U, 0U, 0U) == 0);
        }
        g_pad_mask = 0U;
    }

    if (check_scheduling_limits() != 0) {
        (void)dlclose(handle);
        return 1;
    }
    if (check_sleep_control(&game) != 0) {
        (void)dlclose(handle);
        return 1;
    }
    if (check_waiting_drain_control(&game) != 0) {
        (void)dlclose(handle);
        return 1;
    }
    if (check_audio_pacing_control() != 0) {
        (void)dlclose(handle);
        return 1;
    }
    if (check_audio_fallback(reference) != 0) {
        (void)dlclose(handle);
        return 1;
    }
    if (check_audio_short_accept(reference) != 0) {
        (void)dlclose(handle);
        return 1;
    }
    if (check_soak(&game) != 0) {
        (void)dlclose(handle);
        return 1;
    }

    /* The demo is loaded: assert the runtime capability refusals against the
     * committed .info declaration. The capability queries must not disturb the
     * machine, so the next healthy run still submits exactly 526 frames in one
     * batch call. */
    if (check_capability_refusals(&game) != 0) {
        (void)dlclose(handle);
        return 1;
    }
    reset_run_counters();
    g_pad_mask = 0U;
    p_retro_run();
    CHECK(g_video_frames == 1U);
    CHECK(g_video_shape_errors == 0U);
    CHECK(g_input_polls == 1U);
    CHECK(g_input_state_calls == 13U);
    CHECK(g_audio_batch_calls == 1U);
    CHECK(g_audio_frames == VS_SMOKE_AUDIO_FRAMES);
    CHECK(g_audio_batch_frames == VS_SMOKE_AUDIO_FRAMES);
    CHECK(g_audio_samples == 0U);

    /* Selector matrix: the default/fallback route, then each optional profile
     * fixture. A profile whose path was not supplied prints a skip; a supplied
     * path that fails to load already failed above. */
    if (check_profile_fallbacks(&game) != 0) {
        (void)dlclose(handle);
        return 1;
    }
    if (check_profile11_route(&game) != 0) {
        (void)dlclose(handle);
        return 1;
    }
    if (check_demo11_route() != 0) {
        (void)dlclose(handle);
        return 1;
    }
    if (check_demo11_paired_run() != 0) {
        (void)dlclose(handle);
        return 1;
    }
    if (check_profile12_route(&game) != 0) {
        (void)dlclose(handle);
        return 1;
    }
    if (check_demo12_route() != 0) {
        (void)dlclose(handle);
        return 1;
    }
    if (check_demo12_paired_run() != 0) {
        (void)dlclose(handle);
        return 1;
    }
    if (check_profile7_fixture() != 0) {
        (void)dlclose(handle);
        return 1;
    }
    if (check_profile6_fixture() != 0) {
        (void)dlclose(handle);
        return 1;
    }
    if (check_profile8_fixture() != 0) {
        (void)dlclose(handle);
        return 1;
    }
    if (check_profile9_demo() != 0) {
        (void)dlclose(handle);
        return 1;
    }
    if (check_demo9_paired_run() != 0) {
        (void)dlclose(handle);
        return 1;
    }
    if (check_demo9_mismatch() != 0) {
        (void)dlclose(handle);
        return 1;
    }

    p_retro_unload_game();

    CHECK(p_retro_get_region() == RETRO_REGION_NTSC);

    CHECK(vs_instance_destroy(&reference) == VS_OK);
    CHECK(reference == NULL);

    p_retro_unload_game();
    p_retro_unload_game();
    p_retro_deinit();
    p_retro_deinit();

    (void)dlclose(handle);
    (void)printf("libretro_smoke: PASS\n");
    return 0;
}
