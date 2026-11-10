#ifndef VIRTUASATURN_CORE_H
#define VIRTUASATURN_CORE_H

#include <stdint.h>

/*
 * This is a source-level API; no stable binary ABI is promised. Callers own
 * successful handles, must pass live handles and valid writable storage, and
 * must serialize operations on each handle. The API does not validate forged,
 * dangling, or concurrently accessed pointers. State observations are copied
 * to caller-owned storage and contain lifecycle metadata, not guest time.
 */
typedef struct vs_instance vs_instance;

typedef enum {
    VS_OK = 0,
    VS_INVALID_ARGUMENT,
    VS_UNSUPPORTED,
    VS_OUT_OF_MEMORY
} vs_status;

typedef enum {
    VS_PROFILE_DIRECT_DIAGNOSTIC = 1
} vs_profile_id;

typedef struct {
    /* All strings are immutable and borrowed for the lifetime of the process. */
    const char *name;
    const char *machine;
    const char *revision;
    const char *area;
    const char *video_timing;
    const char *boot_route;
    const char *media;
    const char *peripherals;
    uint32_t retail_ipl_available;
    uint32_t firmware_boot_available;
    uint32_t disc_boot_available;
} vs_profile_info;

typedef enum {
    VS_VIDEO_FORMAT_NONE = 0
} vs_video_format;

typedef enum {
    VS_AUDIO_FORMAT_NONE = 0
} vs_audio_format;

typedef struct {
    uint32_t available;
    vs_video_format format;
    uint32_t width;
    uint32_t height;
} vs_video_capability_info;

typedef struct {
    uint32_t available;
    vs_audio_format format;
    uint32_t channels;
    uint32_t cadence_numerator;
    uint32_t cadence_denominator;
} vs_audio_capability_info;

typedef struct {
    uint64_t reset_generation;
} vs_instance_state;

/* `out_instance` must point to writable storage initialized to NULL. */
vs_status vs_instance_create(vs_profile_id profile_id, vs_instance **out_instance);
vs_status vs_instance_reset(vs_instance *instance);
vs_status vs_instance_get_state(const vs_instance *instance, vs_instance_state *out_state);
/* Frees an owned live handle and nulls its slot; a null handle is a no-op. */
vs_status vs_instance_destroy(vs_instance **instance_slot);

/* Query immutable profile metadata; output is unchanged on refusal. */
vs_status vs_profile_get(vs_profile_id profile_id, vs_profile_info *out_info);
/* These report available=0 and unknown numeric metadata as zero in this phase. */
vs_status vs_video_capability(vs_profile_id profile_id,
                              vs_video_capability_info *out_capability);
vs_status vs_audio_capability(vs_profile_id profile_id,
                              vs_audio_capability_info *out_capability);

#endif
