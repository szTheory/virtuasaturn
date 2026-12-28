/*
 * Types and prototypes shared by the source files of the internal retail
 * boot probe. Built only with VS_ENABLE_RETAIL_PROBE=ON; never installed.
 */
#ifndef VS_RETAIL_PROBE_H
#define VS_RETAIL_PROBE_H

#include "virtuasaturn/core.h"
#include "cd.h"
#include "onchip.h"
#include "retail.h"
#include "scu.h"
#include "sh2.h"
#include "smpc.h"

#include <errno.h>
#include <inttypes.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PROBE_DIGEST_CHARS 64U
#define PROBE_SCU_SENTINEL UINT32_C(0xDEADBEEF)

/* One discovery-only per-frame sample: the master CPU registers, the three
 * guest-order region digests and the semantic command state at one frame
 * boundary (or the frame containing the stop tick). The normal record never
 * carries this; only --trace-on-chip emits it after `cpus`. */
typedef struct {
    uint64_t index;
    uint64_t tick;
    uint32_t pc;
    uint32_t sp;
    uint32_t sr;
    char workram_low_sha256[65];
    char workram_high_sha256[65];
    char sound_ram_sha256[65];
    uint8_t smpc_last_command;
    uint8_t cd_last_command;
} probe_frame_sample;

typedef struct {
    int first_fault;
    int has_stall;
    char descriptor_sha256[PROBE_DIGEST_CHARS + 1U];
    uint32_t reset_pc;
    uint32_t reset_sp;
    vs_guest_fault_kind kind;
    vs_retail_stage stage;
    uint32_t pc;
    uint32_t pc_valid;
    uint32_t address;
    uint32_t address_valid;
    uint64_t tick;
    uint32_t stall_last_pc;
    const char *stall_pending_device;
    uint64_t stall_tick;
    char (*frame_sha256)[65];
    uint64_t frame_count;
    uint64_t frames_observed;
    uint64_t ticks_per_frame;
    uint64_t ticks;
    uint64_t instructions;
    int discovery;
    vs_retail_discovery_entry discovery_entries[VS_RETAIL_DISCOVERY_MAX];
    size_t discovery_count;
    vs_retail_discovery_entry scu_entries[VS_RETAIL_DISCOVERY_MAX];
    size_t scu_count;
    vs_retail_discovery_entry vdp2_entries[VS_RETAIL_DISCOVERY_MAX];
    size_t vdp2_count;
    vs_retail_discovery_entry smpc_entries[VS_RETAIL_DISCOVERY_MAX];
    size_t smpc_count;
    vs_retail_smpc_command_entry smpc_command_entries[VS_RETAIL_DISCOVERY_MAX];
    size_t smpc_command_count;
    vs_retail_discovery_entry cd_entries[VS_RETAIL_DISCOVERY_MAX];
    size_t cd_count;
    vs_retail_cd_command_entry cd_command_entries[VS_RETAIL_DISCOVERY_MAX];
    size_t cd_command_count;
    uint32_t cd_boot_fad;
    int cd_boot_valid;
    uint32_t cd_boot_load_pc;
    uint32_t cd_boot_entry_pc;
    uint8_t cd_boot_first_command;
    uint64_t cd_boot_first_command_tick;
    int first_game_owned_frame_valid;
    uint64_t first_game_owned_frame;
    vs_retail_cpu_reset_states cpu_states;
    probe_frame_sample *frame_samples;
    size_t frame_sample_count;
} probe_record;

/* The authored 512 KiB instance shared by the device self-tests. */
vs_instance *probe_authored_instance(void);

/* Boot-sector measurement of the record path, also driven by the CD cases. */
void measure_cd_boot(vs_instance *instance, uint32_t stop_pc,
                     probe_record *record);

/* Stage name of the record, also reported by the stage cases. */
const char *retail_stage_name(vs_retail_stage stage);

/* Self-test entry points that main dispatches across files. */
int map_self_test(void);
int stage_self_test(void);
int onchip_self_test(void);
int scu_self_test(void);
int vdp2_self_test(void);
int smpc_self_test(void);
int cd_self_test(void);

#endif
