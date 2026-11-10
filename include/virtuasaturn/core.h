#ifndef VIRTUASATURN_CORE_H
#define VIRTUASATURN_CORE_H

#include <stdint.h>
#include <stddef.h>

#define VS_DIAGNOSTIC_MEMORY_CAPACITY ((size_t)4096)
#define VS_DIAGNOSTIC_IMAGE_CAPACITY ((size_t)4096)
#define VS_DIAGNOSTIC_TICKS_PER_CALL UINT64_C(4096)
#define VS_SHARED_INPUT_CAPACITY ((size_t)16)
#define VS_SHARED_BUTTON_MASK UINT32_C(0x1fff)

/* These diagnostic limits are model bounds, not Saturn memory or timing specs. */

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
    VS_OUT_OF_MEMORY,
    /* A valid request exceeds a named diagnostic profile limit. */
    VS_LIMIT_EXCEEDED,
    /* Full requested tick or shared instruction counter preflight overflow. */
    VS_OVERFLOW
} vs_status;

typedef enum {
    VS_ADVANCE_STOP_BUDGET_EXHAUSTED = 0,
    VS_ADVANCE_STOP_NO_IMAGE,
    VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT,
    VS_ADVANCE_STOP_GUEST_FAULT
} vs_advance_stop_reason;

typedef enum {
    VS_GUEST_FAULT_NONE = 0,
    VS_GUEST_FAULT_FETCH_ALIGNMENT,
    VS_GUEST_FAULT_FETCH_RANGE,
    VS_GUEST_FAULT_DATA_ALIGNMENT,
    VS_GUEST_FAULT_DATA_RANGE,
    VS_GUEST_FAULT_UNKNOWN_OPCODE
} vs_guest_fault_kind;

typedef struct {
    uint64_t requested_ticks;
    uint64_t consumed_ticks;
    uint64_t total_ticks;
    vs_advance_stop_reason stop_reason;
    vs_guest_fault_kind fault_kind;
    uint32_t fault_pc;
    uint32_t fault_opcode;
    uint32_t fault_address;
    uint32_t fault_pc_valid;
    uint32_t fault_opcode_valid;
    uint32_t fault_address_valid;
    /* Shared profile only. CPU attribution: master 0, slave 1 when valid.
     * All appended fields are zero for the direct profile. */
    uint64_t consumed_instructions;
    uint64_t total_instructions;
    uint64_t consumed_scu_transfers;
    uint32_t fault_cpu;
    uint32_t fault_cpu_valid;
} vs_advance_result;

typedef enum {
    VS_PROFILE_DIRECT_DIAGNOSTIC = 1,
    VS_PROFILE_SHARED_DIAGNOSTIC = 2
} vs_profile_id;

typedef struct {
    uint64_t timestamp;
    uint32_t buttons;
} vs_input_event;

typedef struct {
    uint64_t timestamp;
    uint32_t source_address;
    uint32_t destination_address;
    uint32_t byte_count;
} vs_scu_transfer;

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
/* Copies an even-sized diagnostic image after validating its full range and entry.
 * Success clears execution state and preserves reset_generation; refusal is atomic.
 */
vs_status vs_instance_load(vs_instance *instance,
                           const uint8_t *bytes,
                           size_t size,
                           uint32_t load_address,
                           uint32_t entry_address);
/* Shared profile only: copied image at zero, two aligned entries in that image. */
vs_status vs_instance_load_shared(vs_instance *instance, const uint8_t *bytes,
                                  size_t size, uint32_t master_entry, uint32_t slave_entry);
/* Copied atomic admission; absolute synthetic timestamps, before same-time CPU work.
 * Logical active-high bits: Up,Down,Left,Right,Start,A,B,C,X,Y,Z,L,R (bits 0..12).
 * This latch is diagnostic policy, not SMPC encoding. */
vs_status vs_instance_schedule_input(vs_instance *instance,
                                     const vs_input_event *events, size_t count);
/* One pending aligned four-byte WorkRAM-H -> VDP1 VRAM copy; reads source when due. */
vs_status vs_instance_schedule_scu_transfer(vs_instance *instance,
                                            const vs_scu_transfer *transfer);
/* Reads private big-endian guest bytes into caller-owned storage. A null destination
 * is valid only for a valid zero-length read; refusal writes no partial bytes.
 */
vs_status vs_instance_read_memory(const vs_instance *instance,
                                  uint32_t address,
                                  uint8_t *destination,
                                  size_t size);
/* Advances by at most 4096 synthetic ticks: one attempted instruction for direct,
 * or input/SCU/master/slave timestamp for shared. These are not hardware cycles.
 * Shared preflight reserves two instruction attempts per requested timestamp.
 * API refusals preserve instance and result; guest stops are reported in out_result.
 */
vs_status vs_instance_advance(vs_instance *instance,
                              uint64_t tick_budget,
                              vs_advance_result *out_result);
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
