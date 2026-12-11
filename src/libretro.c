/*
 * Libretro core wrapper for the VirtuaSaturn deterministic machine.
 *
 * Phase 43 skeleton: every retro_* export exists, system/AV metadata is
 * reported, and retro_run presents a static black RGB565 frame. Content,
 * RGB555 conversion, input scheduling and audio land in later phases. The
 * machine sources are not changed; this wrapper owns the host-facing ABI.
 */

#include "libretro.h"

#include "virtuasaturn/core.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define VS_LIBRETRO_WIDTH 320U
#define VS_LIBRETRO_HEIGHT 224U
#define VS_LIBRETRO_PITCH (VS_LIBRETRO_WIDTH * 2U)
#define VS_LIBRETRO_FPS 59.83
#define VS_LIBRETRO_SAMPLE_RATE (526.0 * VS_LIBRETRO_FPS)

static retro_environment_t g_environment;
static retro_video_refresh_t g_video_refresh;
static retro_audio_sample_t g_audio_sample;
static retro_audio_sample_batch_t g_audio_sample_batch;
static retro_input_poll_t g_input_poll;
static retro_input_state_t g_input_state;

static uint8_t g_image[VS_DIRECT_LOAD_IMAGE_CAPACITY];
static size_t g_image_size;
static int g_loaded;

static uint16_t g_frame[VS_LIBRETRO_WIDTH * VS_LIBRETRO_HEIGHT];

static enum retro_pixel_format g_pixel_format = RETRO_PIXEL_FORMAT_RGB565;

static struct retro_input_descriptor g_input_descriptors[] = {
    {0U, RETRO_DEVICE_JOYPAD, 0U, RETRO_DEVICE_ID_JOYPAD_UP, "Up"},
    {0U, RETRO_DEVICE_JOYPAD, 0U, RETRO_DEVICE_ID_JOYPAD_DOWN, "Down"},
    {0U, RETRO_DEVICE_JOYPAD, 0U, RETRO_DEVICE_ID_JOYPAD_LEFT, "Left"},
    {0U, RETRO_DEVICE_JOYPAD, 0U, RETRO_DEVICE_ID_JOYPAD_RIGHT, "Right"},
    {0U, RETRO_DEVICE_JOYPAD, 0U, RETRO_DEVICE_ID_JOYPAD_START, "Start"},
    {0U, RETRO_DEVICE_JOYPAD, 0U, RETRO_DEVICE_ID_JOYPAD_B, "A"},
    {0U, RETRO_DEVICE_JOYPAD, 0U, RETRO_DEVICE_ID_JOYPAD_A, "B"},
    {0U, RETRO_DEVICE_JOYPAD, 0U, RETRO_DEVICE_ID_JOYPAD_R, "C"},
    {0U, RETRO_DEVICE_JOYPAD, 0U, RETRO_DEVICE_ID_JOYPAD_Y, "X"},
    {0U, RETRO_DEVICE_JOYPAD, 0U, RETRO_DEVICE_ID_JOYPAD_X, "Y"},
    {0U, RETRO_DEVICE_JOYPAD, 0U, RETRO_DEVICE_ID_JOYPAD_L, "Z"},
    {0U, RETRO_DEVICE_JOYPAD, 0U, RETRO_DEVICE_ID_JOYPAD_L2, "L"},
    {0U, RETRO_DEVICE_JOYPAD, 0U, RETRO_DEVICE_ID_JOYPAD_R2, "R"},
    {0U, 0U, 0U, 0U, NULL}
};

static bool negotiate_environment(void)
{
    if (g_environment == NULL) {
        return true;
    }
    /* The frontend may reject RGB565; presenting RGB565 bytes as 0RGB1555
     * would miscolor the frame, so refuse the load instead of ignoring it. */
    if (!g_environment(RETRO_ENVIRONMENT_SET_PIXEL_FORMAT, &g_pixel_format)) {
        return false;
    }
    (void)g_environment(RETRO_ENVIRONMENT_SET_INPUT_DESCRIPTORS, g_input_descriptors);
    return true;
}

static void send_message(const char *text)
{
    struct retro_message message;

    if (g_environment == NULL) {
        return;
    }
    message.msg = text;
    message.frames = 180U;
    (void)g_environment(RETRO_ENVIRONMENT_SET_MESSAGE, &message);
}

RETRO_API void retro_init(void)
{
    g_image_size = 0U;
    g_loaded = 0;
    (void)memset(g_frame, 0, sizeof g_frame);
}

RETRO_API void retro_deinit(void)
{
    g_environment = NULL;
    g_video_refresh = NULL;
    g_audio_sample = NULL;
    g_audio_sample_batch = NULL;
    g_input_poll = NULL;
    g_input_state = NULL;
    g_image_size = 0U;
    g_loaded = 0;
    (void)memset(g_frame, 0, sizeof g_frame);
}

RETRO_API unsigned retro_api_version(void)
{
    return RETRO_API_VERSION;
}

RETRO_API void retro_get_system_info(struct retro_system_info *info)
{
    if (info == NULL) {
        return;
    }
    (void)memset(info, 0, sizeof *info);
    info->library_name = "VirtuaSaturn";
    info->library_version = "0.1.0";
    info->valid_extensions = "vsimg";
    info->need_fullpath = false;
    info->block_extract = false;
}

RETRO_API void retro_get_system_av_info(struct retro_system_av_info *info)
{
    if (info == NULL) {
        return;
    }
    (void)memset(info, 0, sizeof *info);
    info->geometry.base_width = VS_LIBRETRO_WIDTH;
    info->geometry.base_height = VS_LIBRETRO_HEIGHT;
    info->geometry.max_width = VS_LIBRETRO_WIDTH;
    info->geometry.max_height = VS_LIBRETRO_HEIGHT;
    info->geometry.aspect_ratio = 0.0f;
    info->timing.fps = VS_LIBRETRO_FPS;
    info->timing.sample_rate = VS_LIBRETRO_SAMPLE_RATE;
}

RETRO_API void retro_set_environment(retro_environment_t cb)
{
    g_environment = cb;
}

RETRO_API void retro_set_video_refresh(retro_video_refresh_t cb)
{
    g_video_refresh = cb;
}

RETRO_API void retro_set_audio_sample(retro_audio_sample_t cb)
{
    g_audio_sample = cb;
}

RETRO_API void retro_set_audio_sample_batch(retro_audio_sample_batch_t cb)
{
    g_audio_sample_batch = cb;
}

RETRO_API void retro_set_input_poll(retro_input_poll_t cb)
{
    g_input_poll = cb;
}

RETRO_API void retro_set_input_state(retro_input_state_t cb)
{
    g_input_state = cb;
}

RETRO_API void retro_set_controller_port_device(unsigned port, unsigned device)
{
    /* One digital pad on port 0; every other port or device is a no-op. */
    if (port != 0U || device != RETRO_DEVICE_JOYPAD) {
        return;
    }
}

static bool has_vsimg_suffix(const char *path)
{
    static const char suffix[] = ".vsimg";
    const size_t suffix_length = sizeof suffix - 1U;
    size_t length;
    size_t index;

    if (path == NULL) {
        return true;
    }
    length = strlen(path);
    if (length < suffix_length) {
        return false;
    }
    for (index = 0U; index < suffix_length; ++index) {
        char c = path[length - suffix_length + index];

        if (c >= 'A' && c <= 'Z') {
            c = (char)(c - 'A' + 'a');
        }
        if (c != suffix[index]) {
            return false;
        }
    }
    return true;
}

RETRO_API bool retro_load_game(const struct retro_game_info *game)
{
    if (game == NULL || game->data == NULL) {
        send_message("VirtuaSaturn: no .vsimg data supplied");
        return false;
    }
    if (game->size == 0U || game->size > VS_DIRECT_LOAD_IMAGE_CAPACITY) {
        send_message("VirtuaSaturn: .vsimg size is outside the admitted range");
        return false;
    }
    if ((game->size % 2U) != 0U) {
        send_message("VirtuaSaturn: .vsimg size must be even");
        return false;
    }
    if (!has_vsimg_suffix(game->path)) {
        send_message("VirtuaSaturn: only .vsimg content is supported");
        return false;
    }
    if (!negotiate_environment()) {
        send_message("VirtuaSaturn: frontend rejected the RGB565 pixel format");
        return false;
    }
    (void)memcpy(g_image, game->data, game->size);
    g_image_size = game->size;
    g_loaded = 1;
    (void)memset(g_frame, 0, sizeof g_frame);
    return true;
}

RETRO_API bool retro_load_game_special(unsigned type, const struct retro_game_info *info,
                                       size_t num_info)
{
    (void)type;
    (void)info;
    (void)num_info;
    return false;
}

RETRO_API void retro_unload_game(void)
{
    g_image_size = 0U;
    g_loaded = 0;
    (void)memset(g_frame, 0, sizeof g_frame);
}

RETRO_API void retro_run(void)
{
    if (g_input_poll != NULL) {
        g_input_poll();
    }
    if (g_video_refresh != NULL) {
        g_video_refresh(g_frame, VS_LIBRETRO_WIDTH, VS_LIBRETRO_HEIGHT, VS_LIBRETRO_PITCH);
    }
}

RETRO_API void retro_reset(void)
{
    g_image_size = 0U;
    g_loaded = 0;
    (void)memset(g_frame, 0, sizeof g_frame);
}

RETRO_API unsigned retro_get_region(void)
{
    return RETRO_REGION_NTSC;
}

RETRO_API size_t retro_serialize_size(void)
{
    return 0U;
}

RETRO_API bool retro_serialize(void *data, size_t size)
{
    (void)data;
    (void)size;
    return false;
}

RETRO_API bool retro_unserialize(const void *data, size_t size)
{
    (void)data;
    (void)size;
    return false;
}

RETRO_API void *retro_get_memory_data(unsigned id)
{
    (void)id;
    return NULL;
}

RETRO_API size_t retro_get_memory_size(unsigned id)
{
    (void)id;
    return 0U;
}

RETRO_API void retro_cheat_reset(void)
{
}

RETRO_API void retro_cheat_set(unsigned index, bool enabled, const char *code)
{
    (void)index;
    (void)enabled;
    (void)code;
}
