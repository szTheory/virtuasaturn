#include "libretro.h"

#include <dlfcn.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
        return true;
    }
    return false;
}

static void video_refresh_callback(const void *data, unsigned width, unsigned height, size_t pitch)
{
    ++g_video_frames;
    if (data == NULL || width != 320U || height != 224U || pitch != 640U) {
        ++g_video_shape_errors;
    }
    g_last_video_data = data;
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

static int check_black_frame(const void *data)
{
    const uint16_t *pixels = (const uint16_t *)data;
    size_t index;

    if (pixels == NULL) {
        return 1;
    }
    for (index = 0U; index < (size_t)320U * 224U; ++index) {
        if (pixels[index] != 0U) {
            (void)fprintf(stderr, "libretro_smoke: non-black pixel at %zu\n", index);
            return 1;
        }
    }
    return 0;
}

static int check_admission_rejections(const struct retro_game_info *valid_game)
{
    static const uint8_t image[2] = {0x00U, 0x00U};
    static uint8_t oversized[65537];
    struct retro_game_info game;

    CHECK(!p_retro_load_game(NULL));

    (void)memset(&game, 0, sizeof game);
    game.path = "smoke.vsimg";
    game.data = NULL;
    game.size = 2U;
    CHECK(!p_retro_load_game(&game));

    game.data = image;
    game.size = 0U;
    CHECK(!p_retro_load_game(&game));

    game.data = oversized;
    game.size = sizeof oversized;
    CHECK(!p_retro_load_game(&game));

    game.data = image;
    game.size = 3U;
    CHECK(!p_retro_load_game(&game));

    game.data = image;
    game.size = 2U;
    game.path = "smoke.bin";
    CHECK(!p_retro_load_game(&game));

    CHECK(p_retro_load_game(valid_game));
    return 0;
}

int main(int argc, char **argv)
{
    static const uint8_t image[2] = {0x00U, 0x00U};
    struct retro_game_info game;
    void *handle;

    _Static_assert(sizeof(void *) == sizeof(p_retro_init),
                   "function and object pointers must be the same size");

    if (argc != 2) {
        (void)fprintf(stderr, "usage: %s <path-to-virtuasaturn_libretro.so>\n", argv[0]);
        return 2;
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

    (void)memset(&game, 0, sizeof game);
    game.path = "smoke.vsimg";
    game.data = image;
    game.size = sizeof image;
    if (check_admission_rejections(&game) != 0) {
        (void)dlclose(handle);
        return 1;
    }

    CHECK(g_pixel_format_calls == 1U);
    CHECK(g_pixel_format_rgb565);
    CHECK(g_input_descriptor_count >= 13U);

    if (check_av_info() != 0) {
        (void)dlclose(handle);
        return 1;
    }

    p_retro_set_controller_port_device(0U, RETRO_DEVICE_JOYPAD);
    p_retro_set_controller_port_device(0U, RETRO_DEVICE_ANALOG);
    p_retro_set_controller_port_device(1U, RETRO_DEVICE_JOYPAD);
    p_retro_run();
    CHECK(g_video_frames == 1U);

    g_video_frames = 0U;
    g_video_shape_errors = 0U;
    g_input_polls = 0U;
    g_audio_samples = 0U;
    g_audio_batch_calls = 0U;
    p_retro_run();
    p_retro_run();
    CHECK(g_video_frames == 2U);
    CHECK(g_video_shape_errors == 0U);
    CHECK(g_input_polls >= 2U);
    CHECK(g_audio_samples == 0U);
    CHECK(g_audio_batch_calls == 0U);
    if (check_black_frame(g_last_video_data) != 0) {
        (void)dlclose(handle);
        return 1;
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

    p_retro_unload_game();
    p_retro_unload_game();
    p_retro_deinit();
    p_retro_deinit();

    (void)dlclose(handle);
    (void)printf("libretro_smoke: PASS\n");
    return 0;
}
