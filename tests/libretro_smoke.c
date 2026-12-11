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

/* Each presented frame is copied here; g_previous_video holds the frame that
 * was presented before it, so a run can be checked for duplication. */
static uint16_t g_video_snapshot[VS_SMOKE_PIXELS];
static uint16_t g_previous_video[VS_SMOKE_PIXELS];

static uint8_t g_fixture[VS_DIRECT_LOAD_IMAGE_CAPACITY];
static size_t g_fixture_size;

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

        if (descriptors == NULL) {
            return false;
        }
        while (descriptors[count].description != NULL) {
            ++count;
        }
        g_input_descriptor_count = count;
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
    (void)left;
    (void)right;
    ++g_audio_samples;
}

static size_t audio_sample_batch_callback(const int16_t *data, size_t frames)
{
    (void)data;
    ++g_audio_batch_calls;
    return frames;
}

static void input_poll_callback(void)
{
    ++g_input_polls;
}

static int16_t input_state_callback(unsigned port, unsigned device, unsigned index, unsigned id)
{
    (void)port;
    (void)device;
    (void)index;
    (void)id;
    return 0;
}

static int check_system_info(void)
{
    struct retro_system_info info;

    (void)memset(&info, 0, sizeof info);
    p_retro_get_system_info(&info);
    CHECK(info.library_name != NULL && strcmp(info.library_name, "VirtuaSaturn") == 0);
    CHECK(info.library_version != NULL && strcmp(info.library_version, "0.1.0") == 0);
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

static int load_fixture(const char *path)
{
    FILE *file;
    size_t read;

    file = fopen(path, "rb");
    if (file == NULL) {
        (void)fprintf(stderr, "libretro_smoke: could not open fixture %s\n", path);
        return 1;
    }
    read = fread(g_fixture, 1U, sizeof g_fixture, file);
    if (ferror(file) != 0 || fgetc(file) != EOF) {
        (void)fclose(file);
        (void)fprintf(stderr, "libretro_smoke: fixture read failed or is too large\n");
        return 1;
    }
    (void)fclose(file);
    g_fixture_size = read;
    CHECK(g_fixture_size == VS_SMOKE_FIXTURE_BYTES);
    CHECK((g_fixture_size % 2U) == 0U);
    return 0;
}

static int reference_drain(vs_instance *instance)
{
    static int16_t drain[VS_AUDIO_READ_FRAMES_PER_CALL * 2U];

    for (;;) {
        vs_audio_read_info info;

        if (vs_instance_audio_read(instance, drain, VS_AUDIO_READ_FRAMES_PER_CALL, &info) != VS_OK) {
            return 0;
        }
        if (info.frames == 0U) {
            return 1;
        }
        if (info.frames < VS_AUDIO_READ_FRAMES_PER_CALL) {
            return 1;
        }
    }
}

/* Mirror the wrapper's one-frame advance so the reference instance stays in
 * lockstep with the core under test. The optional outputs expose the call and
 * tick totals for the pacing proof; a guest stop ends the loop with that stop
 * reason recorded. Returns non-zero only on an API or drain failure. */
static int reference_advance_frame(vs_instance *instance,
                                   uint64_t *out_ticks,
                                   unsigned *out_calls,
                                   vs_advance_stop_reason *out_stop)
{
    uint64_t remaining = VS_SMOKE_TICKS_PER_FRAME;
    uint64_t consumed_total = 0U;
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
            if (!reference_drain(instance)) {
                return 1;
            }
            status = vs_instance_advance(instance, chunk, &result);
        }
        if (status != VS_OK) {
            return 1;
        }
        consumed_total += result.consumed_ticks;
        stop = result.stop_reason;
        if (result.consumed_ticks >= remaining) {
            remaining = 0U;
        } else {
            remaining -= result.consumed_ticks;
        }
        if (!reference_drain(instance)) {
            return 1;
        }
        if (stop != VS_ADVANCE_STOP_BUDGET_EXHAUSTED || result.consumed_ticks == 0U) {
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
    CHECK(reference_drain(throwaway) == 1);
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
    g_audio_samples = 0U;
    g_audio_batch_calls = 0U;
}

int main(int argc, char **argv)
{
    struct retro_game_info game;
    vs_instance *reference = NULL;
    void *handle;
    int run;
    int found = 0;

    _Static_assert(sizeof(void *) == sizeof(p_retro_init),
                   "function and object pointers must be the same size");

    if (argc != 3) {
        (void)fprintf(stderr,
                      "usage: %s <path-to-virtuasaturn_libretro.so> <demo.vsimg>\n",
                      argv[0]);
        return 2;
    }

    if (load_fixture(argv[2]) != 0) {
        return 1;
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
    CHECK(g_input_descriptor_count >= 13U);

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

    /* Run 1: no composition has completed yet, so the presented frame is black. */
    reset_run_counters();
    (void)memset(g_video_snapshot, 0, sizeof g_video_snapshot);
    p_retro_run();
    CHECK(g_video_frames == 1U);
    CHECK(g_video_shape_errors == 0U);
    CHECK(g_input_polls >= 1U);
    /* Phase 44 drains and discards the profile-5 audio FIFO: the wrapper must
     * not submit audio through either callback until Phase 45 wires it up. */
    CHECK(g_audio_samples == 0U);
    CHECK(g_audio_batch_calls == 0U);
    if (check_black_frame(g_video_snapshot) != 0) {
        (void)dlclose(handle);
        return 1;
    }
    /* Pacing proof: the first healthy frame consumes exactly 269,312 ticks in
     * exactly 66 advance calls (65 x 4,096 plus one 3,072). */
    {
        uint64_t measured_ticks = 0U;
        unsigned measured_calls = 0U;
        vs_advance_stop_reason measured_stop = VS_ADVANCE_STOP_BUDGET_EXHAUSTED;
        const int measured_rc = reference_advance_frame(reference, &measured_ticks,
                                                        &measured_calls, &measured_stop);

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
        CHECK(g_input_polls >= 1U);

        CHECK(reference_advance_frame(reference, NULL, NULL, NULL) == 0);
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
            CHECK(g_input_polls >= 1U);
            CHECK(reference_advance_frame(reference, NULL, NULL, NULL) == 0);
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
    CHECK(reference_advance_frame(reference, NULL, NULL, NULL) == 0);

    found = 0;
    for (run = 0; run < 6; ++run) {
        vs_video_frame_info info;
        vs_status copy_status;

        reset_run_counters();
        p_retro_run();
        CHECK(g_video_frames == 1U);
        CHECK(g_video_shape_errors == 0U);
        CHECK(reference_advance_frame(reference, NULL, NULL, NULL) == 0);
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

        reset_run_counters();
        p_retro_run();
        CHECK(g_video_frames == 1U);
        CHECK(g_video_shape_errors == 0U);
        CHECK(g_message_count == before + 1U);

        before = g_message_count;
        p_retro_reset();
        reset_run_counters();
        p_retro_run();
        CHECK(g_video_frames == 1U);
        CHECK(g_video_shape_errors == 0U);
        CHECK(g_message_count == before + 1U);
        CHECK(strstr(g_last_message, "guest fault") != NULL);
    }

    CHECK(p_retro_get_region() == RETRO_REGION_NTSC);
    CHECK(p_retro_serialize_size() == 0U);
    CHECK(!p_retro_serialize(NULL, 0U));
    CHECK(!p_retro_unserialize(NULL, 0U));
    CHECK(p_retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM) == NULL);
    CHECK(p_retro_get_memory_size(RETRO_MEMORY_SYSTEM_RAM) == 0U);
    CHECK(!p_retro_load_game_special(0U, &game, 1U));
    p_retro_cheat_reset();
    p_retro_cheat_set(0U, true, "deadbeef");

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
