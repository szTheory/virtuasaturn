#include "virtuasaturn/core.h"

#include <stddef.h>
#include <stdlib.h>

struct vs_instance {
    vs_profile_id profile_id;
    uint64_t reset_generation;
};

static const vs_profile_info direct_diagnostic_profile = {
    "direct-diagnostic",
    "Sega Saturn target; no machine model implemented",
    "unqualified",
    "unqualified",
    "unqualified",
    "direct diagnostic injection (intended route; guest loading and execution unavailable)",
    "no media support implemented",
    "unqualified",
    UINT32_C(0),
    UINT32_C(0),
    UINT32_C(0)
};

static int profile_exists(vs_profile_id profile_id)
{
    return profile_id == VS_PROFILE_DIRECT_DIAGNOSTIC;
}

vs_status vs_instance_create(vs_profile_id profile_id, vs_instance **out_instance)
{
    vs_instance *instance;

    if (out_instance == NULL) {
        return VS_INVALID_ARGUMENT;
    }
    if (*out_instance != NULL) {
        return VS_INVALID_ARGUMENT;
    }
    if (!profile_exists(profile_id)) {
        return VS_UNSUPPORTED;
    }

    instance = malloc(sizeof(*instance));
    if (instance == NULL) {
        return VS_OUT_OF_MEMORY;
    }

    instance->profile_id = profile_id;
    instance->reset_generation = UINT64_C(0);
    *out_instance = instance;
    return VS_OK;
}

vs_status vs_profile_get(vs_profile_id profile_id, vs_profile_info *out_info)
{
    if (out_info == NULL) {
        return VS_INVALID_ARGUMENT;
    }
    if (!profile_exists(profile_id)) {
        return VS_UNSUPPORTED;
    }

    *out_info = direct_diagnostic_profile;
    return VS_OK;
}

vs_status vs_video_capability(vs_profile_id profile_id,
                              vs_video_capability_info *out_capability)
{
    const vs_video_capability_info unavailable = {
        UINT32_C(0),
        VS_VIDEO_FORMAT_NONE,
        UINT32_C(0),
        UINT32_C(0)
    };

    if (out_capability == NULL) {
        return VS_INVALID_ARGUMENT;
    }
    if (!profile_exists(profile_id)) {
        return VS_UNSUPPORTED;
    }

    *out_capability = unavailable;
    return VS_OK;
}

vs_status vs_audio_capability(vs_profile_id profile_id,
                              vs_audio_capability_info *out_capability)
{
    const vs_audio_capability_info unavailable = {
        UINT32_C(0),
        VS_AUDIO_FORMAT_NONE,
        UINT32_C(0),
        UINT32_C(0),
        UINT32_C(0)
    };

    if (out_capability == NULL) {
        return VS_INVALID_ARGUMENT;
    }
    if (!profile_exists(profile_id)) {
        return VS_UNSUPPORTED;
    }

    *out_capability = unavailable;
    return VS_OK;
}

vs_status vs_instance_reset(vs_instance *instance)
{
    if (instance == NULL) {
        return VS_INVALID_ARGUMENT;
    }

    instance->reset_generation += UINT64_C(1);
    return VS_OK;
}

vs_status vs_instance_get_state(const vs_instance *instance, vs_instance_state *out_state)
{
    vs_instance_state state;

    if (instance == NULL || out_state == NULL) {
        return VS_INVALID_ARGUMENT;
    }

    state.reset_generation = instance->reset_generation;
    *out_state = state;
    return VS_OK;
}

vs_status vs_instance_load(vs_instance *instance,
                           const uint8_t *bytes,
                           size_t size,
                           uint32_t load_address,
                           uint32_t entry_address)
{
    (void)instance;
    (void)bytes;
    (void)size;
    (void)load_address;
    (void)entry_address;
    return VS_UNSUPPORTED;
}

vs_status vs_instance_read_memory(const vs_instance *instance,
                                  uint32_t address,
                                  uint8_t *destination,
                                  size_t size)
{
    (void)instance;
    (void)address;
    (void)destination;
    (void)size;
    return VS_UNSUPPORTED;
}

vs_status vs_instance_advance(vs_instance *instance,
                              uint64_t tick_budget,
                              vs_advance_result *out_result)
{
    (void)instance;
    (void)tick_budget;
    (void)out_result;
    return VS_UNSUPPORTED;
}

vs_status vs_instance_destroy(vs_instance **instance_slot)
{
    if (instance_slot == NULL) {
        return VS_INVALID_ARGUMENT;
    }
    if (*instance_slot == NULL) {
        return VS_OK;
    }

    free(*instance_slot);
    *instance_slot = NULL;
    return VS_OK;
}
