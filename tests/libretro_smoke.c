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

int main(int argc, char **argv)
{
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

    p_retro_init();
    CHECK(p_retro_api_version() == 1);
    if (check_system_info() != 0) {
        (void)dlclose(handle);
        return 1;
    }
    p_retro_deinit();

    (void)dlclose(handle);
    (void)printf("libretro_smoke: PASS\n");
    return 0;
}
