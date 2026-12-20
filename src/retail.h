#ifndef VIRTUASATURN_RETAIL_H
#define VIRTUASATURN_RETAIL_H

/*
 * Internal retail seam (Phase 69, BOOT-01/BOOT-02/BOOT-03).
 *
 * INTERNAL: this header is not installed and is not part of include/virtuasaturn/core.h.
 * Symbols are prefixed vs_retail_ (implemented in core.c) or live in the probe
 * translation unit. They are non-static only so the probe can construct a retail
 * instance and read internals; every function takes an instance pointer that
 * consumers cannot construct (vs_instance is opaque), and none is a supported
 * interface.
 *
 * There is deliberately no public vs_profile_id value for retail: the internal
 * value below is cast, not added to the public enum, so the public API stays
 * unchanged until the probe supplies evidence.
 */

#include "virtuasaturn/core.h"
#include "cd.h"
#include "onchip.h"

#include <stddef.h>
#include <stdint.h>

#define VS_RETAIL_PROFILE ((vs_profile_id)0x100)
#define VS_RETAIL_BIOS_CAPACITY ((size_t)524288)        /* 512 KiB */
#define VS_RETAIL_WORKRAM_CAPACITY ((size_t)1048576)   /* 1 MiB each */
#define VS_RETAIL_SOUND_RAM_CAPACITY ((size_t)524288)  /* 512 KiB */
#define VS_RETAIL_TICKS_PER_FRAME UINT64_C(320512)     /* 313 * 1024, PAL model policy, not a hardware timing claim */
#define VS_RETAIL_MAX_FRAMES UINT64_C(4096)            /* named probe run cap */

/* The discovery entry and its 256-entry bound have a single source in
 * onchip.h; deriving both here means a new entry field or a changed bound
 * cannot drift between the on-chip log and the probe record. */
#define VS_RETAIL_DISCOVERY_MAX VS_ONCHIP_DISCOVERY_MAX

/* One distinct in-window access observed under --trace-on-chip. The probe
 * serialises these; the list names modelled and unmodelled accesses alike. */
typedef vs_onchip_discovery_entry vs_retail_discovery_entry;

/* One distinct COMREG write observed under --trace-on-chip: the command byte
 * and the seven IREG bytes. Distinct from the access entry and the on-chip
 * command-log type is the single source for its shape. */
typedef vs_onchip_smpc_command_entry vs_retail_smpc_command_entry;

/* One distinct CR4-triggered CD command observed under --trace-on-chip: the
 * command byte and the four CR1-CR4 values. Distinct from the access entry. */
typedef vs_onchip_cd_command_entry vs_retail_cd_command_entry;

/* Boot stage the run stopped in. This is the probe record's own taxonomy, not
 * vs_fault_stage: the public stage is derived from a fault kind and must not be
 * extended. Plan 02 replaces the probe's minimal mapping with the full set. */
typedef enum {
    VS_RETAIL_STAGE_RESET = 0,
    VS_RETAIL_STAGE_FETCH,
    VS_RETAIL_STAGE_ON_CHIP,
    VS_RETAIL_STAGE_SCU,
    VS_RETAIL_STAGE_SMPC,
    VS_RETAIL_STAGE_VDP2,
    VS_RETAIL_STAGE_CD,
    VS_RETAIL_STAGE_UNMODELED
} vs_retail_stage;

/* Creates a retail instance outside profile_exists(). The four backing buffers
 * are allocated here; failure frees everything and returns VS_OUT_OF_MEMORY. */
vs_status vs_retail_create(vs_instance **out_instance);

/* Copies an exact 512 KiB BIOS. A size over capacity is VS_LIMIT_EXCEEDED and
 * any other size is VS_INVALID_ARGUMENT; refusal leaves the instance unchanged. */
vs_status vs_retail_load_bios(vs_instance *instance, const uint8_t *bytes, size_t size);

/* Installs the host-supplied sector reader and the 408-byte TOC on the retail
 * CD block. The probe owns the file descriptor; the core only calls the
 * callback. Non-retail is VS_UNSUPPORTED; a null reader/TOC or a TOC size other
 * than VS_CD_TOC_BYTES is VS_INVALID_ARGUMENT. A refusal changes nothing. */
vs_status vs_retail_set_sector_source(vs_instance *instance,
                                      vs_cd_sector_reader read, void *context);
vs_status vs_retail_set_toc(vs_instance *instance, const uint8_t *toc, size_t size);

/* Resets the machine, then reads PC from the big-endian word at 0x00000000 and
 * SP from 0x00000004, with SR I=15 and VBR 0. */
vs_status vs_retail_reset(vs_instance *instance);

/* Copies the master CPU's architectural state for a retail instance. The public
 * getter is gated on is_sh2_profile, so retail needs this internal view. */
vs_status vs_retail_cpu_state_get(const vs_instance *instance, vs_cpu_state *out_state);

/* The last semantic command each command engine accepted, as the state a
 * per-frame discovery sample can carry: the SMPC's OREG31 code and the CD
 * block's last latched opcode. These are the documented state fields, not a
 * second model, so a sample cannot drift from the command engines. */
typedef struct {
    uint8_t smpc_last_command;
    uint8_t cd_last_command;
} vs_retail_command_state;

/* Copies the command-engine state for a retail instance. A null argument is
 * VS_INVALID_ARGUMENT and a non-retail profile is VS_UNSUPPORTED; a refusal
 * leaves *out_state unchanged (no partial write). */
vs_status vs_retail_command_state_get(const vs_instance *instance,
                                      vs_retail_command_state *out_state);

/* Typed reset state of each CPU in the retail machine. This is a view derived
 * from the existing SMPC model flags (`slave_on`, `sndres`), not a second
 * stored model: the master SH-2 is always running, the slave SH-2 follows
 * SSHON/SSHOFF and the 68000 follows SNDON/SNDOFF without executing. */
typedef enum {
    VS_RETAIL_CPU_HELD = 0,
    VS_RETAIL_CPU_RUNNING = 1
} vs_retail_cpu_reset_state;

typedef struct {
    vs_retail_cpu_reset_state master;
    vs_retail_cpu_reset_state slave;
    vs_retail_cpu_reset_state m68k;
} vs_retail_cpu_reset_states;

/* Copies the typed reset state of the three CPUs for a retail instance. The
 * state is derived at call time from instance->smpc.slave_on and
 * instance->smpc.sndres; it is not a second stored model. A null argument is
 * VS_INVALID_ARGUMENT and a non-retail profile is VS_UNSUPPORTED; a refusal
 * leaves *out_states unchanged (no partial write). */
vs_status vs_retail_cpu_reset_states_get(const vs_instance *instance,
                                         vs_retail_cpu_reset_states *out_states);

/* Reads retail bytes into caller storage. An out-of-map span is
 * VS_INVALID_ARGUMENT and writes no bytes; refusal preserves caller storage. */
vs_status vs_retail_read_memory(const vs_instance *instance, uint32_t address,
                                uint8_t *destination, size_t size);

/* Maps a typed fault to the probe record's boot stage. This is the record's own
 * taxonomy, never vs_fault_stage: it names where the run stopped, not how the
 * public fault kind is classified. `image_loaded` is nonzero once the reset
 * vector has been installed; a fetch/opcode fault at tick 0 is the reset fetch. */
vs_retail_stage vs_retail_stage_for_fault(uint32_t address, uint32_t address_valid,
                                          vs_guest_fault_kind kind, uint64_t tick,
                                          int image_loaded);

/* Enables the opt-in discovery log on a retail instance. A no-op for any other
 * profile; the log is cleared and bounded to VS_RETAIL_DISCOVERY_MAX entries. */
void vs_retail_discovery_enable(vs_instance *instance);

/* Copies the discovery log into caller storage. Returns 1 and sets out_count on
 * success, or 0 for a non-retail instance, a null argument or a capacity below
 * the current count (no partial copy). */
int vs_retail_discovery_get(const vs_instance *instance,
                            vs_retail_discovery_entry *out_entries,
                            size_t capacity, size_t *out_count);

/* The SCU and VDP2 discovery lists have the same contract as
 * vs_retail_discovery_get: retail-only, no partial copy. */
int vs_retail_discovery_get_scu(const vs_instance *instance,
                                vs_retail_discovery_entry *out_entries,
                                size_t capacity, size_t *out_count);
int vs_retail_discovery_get_vdp2(const vs_instance *instance,
                                 vs_retail_discovery_entry *out_entries,
                                 size_t capacity, size_t *out_count);

/* The SMPC access list reuses the shared entry type; the command log has its
 * own entry type. Both have the same retail-only, no-partial-copy contract. */
int vs_retail_discovery_get_smpc(const vs_instance *instance,
                                 vs_retail_discovery_entry *out_entries,
                                 size_t capacity, size_t *out_count);
int vs_retail_discovery_get_smpc_commands(const vs_instance *instance,
                                          vs_retail_smpc_command_entry *out_entries,
                                          size_t capacity, size_t *out_count);

/* The CD access list reuses the shared entry type; the command log has its own
 * entry type. Both have the same retail-only, no-partial-copy contract. */
int vs_retail_discovery_get_cd(const vs_instance *instance,
                               vs_retail_discovery_entry *out_entries,
                               size_t capacity, size_t *out_count);
int vs_retail_discovery_get_cd_commands(const vs_instance *instance,
                                        vs_retail_cd_command_entry *out_entries,
                                        size_t capacity, size_t *out_count);

#endif
