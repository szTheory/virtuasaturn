/*
 * Libretro core wrapper for the VirtuaSaturn deterministic machine.
 *
 * Phase 44: retro_load_game admits and retains a .vsimg image, creates a
 * profile-5 instance and loads it; retro_run budgets one 269,312-tick synthetic
 * frame in at-most-4,096-tick chunks (a guest that sleeps with no playing audio
 * slot can stop the advance early), drains the profile-5 audio FIFO, converts
 * the machine's RGB555_BE frame to RGB565 and presents exactly one 320x224
 * frame per run. Input scheduling and audio submission are Phase 45. The
 * machine sources are not changed; this wrapper owns the host ABI.
 */

#include "libretro.h"

#include "virtuasaturn/core.h"

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define VS_LIBRETRO_WIDTH 320U
#define VS_LIBRETRO_HEIGHT 224U
#define VS_LIBRETRO_PITCH (VS_LIBRETRO_WIDTH * 2U)
#define VS_LIBRETRO_FPS 59.83
#define VS_LIBRETRO_SAMPLE_RATE (526.0 * VS_LIBRETRO_FPS)
/* One synthetic video frame budget: 65 * 4,096 + 3,072 ticks. */
#define VS_LIBRETRO_TICKS_PER_FRAME UINT64_C(269312)

static retro_environment_t g_environment;
static retro_video_refresh_t g_video_refresh;
static retro_audio_sample_t g_audio_sample;
static retro_audio_sample_batch_t g_audio_sample_batch;
static retro_input_poll_t g_input_poll;
static retro_input_state_t g_input_state;

static uint8_t g_image[VS_DIRECT_LOAD_IMAGE_CAPACITY];
static size_t g_image_size;
static int g_loaded;

static vs_instance *g_instance;
static uint8_t g_rgb555[VS_LIBRETRO_WIDTH * VS_LIBRETRO_HEIGHT * 2U];
static int g_faulted;
static int g_copy_reported;
static char g_message[96];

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

/* Destroy the owned instance and clear all content state. Safe to call twice. */
static void destroy_content(void)
{
    (void)vs_instance_destroy(&g_instance);
    g_image_size = 0U;
    g_loaded = 0;
    g_faulted = 0;
    g_copy_reported = 0;
    (void)memset(g_frame, 0, sizeof g_frame);
}

/* Convert packed big-endian RGB555 words (B[14:10] G[9:5] R[4:0]) to RGB565
 * with green bit replication. This is the wrapper's only converter. */
static void rgb555be_to_rgb565(const uint8_t *src, uint16_t *dst, size_t pixels)
{
    size_t index;

    for (index = 0U; index < pixels; ++index) {
        const uint16_t word = (uint16_t)(((uint16_t)src[2U * index] << 8U) |
                                         (uint16_t)src[2U * index + 1U]);
        const uint16_t r5 = (uint16_t)(word & 0x1FU);
        const uint16_t g5 = (uint16_t)((word >> 5U) & 0x1FU);
        const uint16_t b5 = (uint16_t)((word >> 10U) & 0x1FU);
        const uint16_t g6 = (uint16_t)((g5 << 1U) | (g5 >> 4U));

        dst[index] = (uint16_t)((r5 << 11U) | (g6 << 5U) | b5);
    }
}

/* Consume the profile-5 audio FIFO and discard the samples (Phase 45 submits
 * them instead). Returns 0 when a read fails; the caller ends the run. */
static int drain_audio_fifo(void)
{
    static int16_t drain[VS_AUDIO_READ_FRAMES_PER_CALL * 2U];

    for (;;) {
        vs_audio_read_info info;

        if (vs_instance_audio_read(g_instance, drain, VS_AUDIO_READ_FRAMES_PER_CALL, &info) != VS_OK) {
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

/* Advance up to one synthetic video frame (269,312 ticks) in <=4,096-tick
 * chunks, draining the FIFO after every chunk. A guest that waits for an
 * interrupt while no audio slot is playing stops the advance early and the
 * unconsumed remainder is not carried. Never sleeps or reads wall-clock time. */
static void advance_frame(void)
{
    uint64_t remaining = VS_LIBRETRO_TICKS_PER_FRAME;

    while (remaining > 0U) {
        const uint64_t chunk = remaining < VS_DIRECT_LOAD_TICKS_PER_CALL ?
            remaining : VS_DIRECT_LOAD_TICKS_PER_CALL;
        vs_advance_result result;
        vs_status status = vs_instance_advance(g_instance, chunk, &result);

        if (status == VS_NOT_READY) {
            if (!drain_audio_fifo()) {
                return;
            }
            status = vs_instance_advance(g_instance, chunk, &result);
        }
        if (status != VS_OK) {
            return;
        }

        if (result.consumed_ticks >= remaining) {
            remaining = 0U;
        } else {
            remaining -= result.consumed_ticks;
        }
        if (!drain_audio_fifo()) {
            return;
        }
        if (result.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT) {
            if (!g_faulted) {
                (void)snprintf(g_message, sizeof g_message,
                               "VirtuaSaturn: guest fault %u at pc=%08x; stopped",
                               (unsigned)result.fault_kind, (unsigned)result.fault_pc);
                send_message(g_message);
                g_faulted = 1;
            }
            return;
        }
        if (result.stop_reason == VS_ADVANCE_STOP_NO_IMAGE) {
            return;
        }
        if (result.consumed_ticks == 0U) {
            return;
        }
    }
}

RETRO_API void retro_init(void)
{
    destroy_content();
}

RETRO_API void retro_deinit(void)
{
    g_environment = NULL;
    g_video_refresh = NULL;
    g_audio_sample = NULL;
    g_audio_sample_batch = NULL;
    g_input_poll = NULL;
    g_input_state = NULL;
    destroy_content();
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
    /* Refuse before copying bytes or creating an instance so a rejected load
     * leaves no partial state. */
    if (!negotiate_environment()) {
        send_message("VirtuaSaturn: frontend rejected the RGB565 pixel format");
        return false;
    }

    destroy_content();
    (void)memcpy(g_image, game->data, game->size);
    g_image_size = game->size;
    if (vs_instance_create(VS_PROFILE_DIRECT_LOAD_AUDIO, &g_instance) != VS_OK ||
        g_instance == NULL ||
        vs_instance_load_direct(g_instance, g_image, g_image_size,
                                VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                VS_DIRECT_LOAD_DEFAULT_ADDRESS) != VS_OK) {
        destroy_content();
        send_message("VirtuaSaturn: profile-5 content load refused");
        return false;
    }
    g_loaded = 1;
    g_faulted = 0;
    g_copy_reported = 0;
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
    destroy_content();
}

RETRO_API void retro_run(void)
{
    if (g_input_poll != NULL) {
        g_input_poll();
    }
    if (g_instance != NULL && !g_faulted) {
        vs_video_frame_info info;
        vs_status copy_status;

        advance_frame();
        copy_status = vs_instance_copy_video_frame(g_instance, g_rgb555, sizeof g_rgb555, &info);
        if (copy_status == VS_OK) {
            rgb555be_to_rgb565(g_rgb555, g_frame, VS_LIBRETRO_WIDTH * VS_LIBRETRO_HEIGHT);
        } else if (copy_status != VS_NOT_READY && !g_copy_reported) {
            /* VS_NOT_READY means no completed composition yet: keep the
             * previous (black first) frame. Any other status keeps the frame
             * and is reported once. */
            send_message("VirtuaSaturn: video frame copy failed");
            g_copy_reported = 1;
        }
    }
    if (g_video_refresh != NULL) {
        g_video_refresh(g_frame, VS_LIBRETRO_WIDTH, VS_LIBRETRO_HEIGHT, VS_LIBRETRO_PITCH);
    }
}

RETRO_API void retro_reset(void)
{
    g_copy_reported = 0;
    if (g_instance != NULL && g_image_size > 0U) {
        (void)vs_instance_reset(g_instance);
        if (vs_instance_load_direct(g_instance, g_image, g_image_size,
                                    VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                    VS_DIRECT_LOAD_DEFAULT_ADDRESS) != VS_OK) {
            send_message("VirtuaSaturn: reset reload refused");
            (void)memset(g_frame, 0, sizeof g_frame);
            g_faulted = 1;
            return;
        }
        (void)memset(g_frame, 0, sizeof g_frame);
        g_faulted = 0;
        return;
    }
    send_message("VirtuaSaturn: reset has no image to reload");
    (void)memset(g_frame, 0, sizeof g_frame);
    g_faulted = 1;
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
