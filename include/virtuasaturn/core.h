#ifndef VIRTUASATURN_CORE_H
#define VIRTUASATURN_CORE_H

#include <stdint.h>
#include <stddef.h>

#define VS_DIAGNOSTIC_MEMORY_CAPACITY ((size_t)4096)
#define VS_DIAGNOSTIC_IMAGE_CAPACITY ((size_t)4096)
#define VS_DIAGNOSTIC_TICKS_PER_CALL UINT64_C(4096)
#define VS_DIRECT_LOAD_RAM_CAPACITY ((size_t)1048576)
#define VS_DIRECT_LOAD_IMAGE_CAPACITY ((size_t)65536)
#define VS_DIRECT_LOAD_TICKS_PER_CALL UINT64_C(4096)
#define VS_DIRECT_LOAD_DEFAULT_ADDRESS UINT32_C(0x06004000)
#define VS_DIRECT_LOAD_STACK_BASE UINT32_C(0x060F0000)
#define VS_DIRECT_LOAD_STACK_TOP UINT32_C(0x06100000)
#define VS_SHARED_INPUT_CAPACITY ((size_t)16)
#define VS_SHARED_BUTTON_MASK UINT32_C(0x1fff)
#define VS_MEDIA_TRACK_CAPACITY ((size_t)4)
#define VS_MEDIA_SECTOR_CAPACITY UINT64_C(256)
#define VS_MEDIA_SECTOR_BYTES ((size_t)2048)
#define VS_MEDIA_REQUEST_SECTORS UINT64_C(4)

/* Version of the synthetic time model reported by every graphics, raster and
 * audio profile query. Bump only with a documented tick-to-frame change. */
#define VS_TIME_MODEL_VERSION UINT32_C(1)

/* Synthetic graphics-model quotas, not hardware capacities or cycle counts. */
#define VS_GRAPHICS_TICKS_PER_CALL UINT64_C(4096)
#define VS_GRAPHICS_CPU_ATTEMPTS_PER_TICK UINT64_C(1)
#define VS_GRAPHICS_DEVICE_UNITS_PER_TICK UINT64_C(1)
#define VS_GRAPHICS_DEVICE_UNITS_PER_CALL UINT64_C(4096)
#define VS_GRAPHICS_COMMAND_RECORDS_PER_LIST UINT64_C(256)
#define VS_GRAPHICS_COMMAND_WORDS_PER_LIST UINT64_C(4096)
#define VS_GRAPHICS_SOURCE_PIXELS_PER_SPRITE UINT64_C(65536)
#define VS_GRAPHICS_SOURCE_READS_PER_LIST UINT64_C(131072)
#define VS_GRAPHICS_DRAWING_WRITES_PER_LIST UINT64_C(131072)
#define VS_GRAPHICS_ERASE_PIXELS_PER_TRANSACTION UINT64_C(131072)
#define VS_GRAPHICS_COMPOSITION_PIXELS_PER_TRANSACTION UINT64_C(71680)
#define VS_GRAPHICS_UNITS_PER_TRANSACTION UINT64_C(468992)

/* Synthetic audio-model policy, not hardware timing or capacities. */
#define VS_AUDIO_TICKS_PER_FRAME UINT64_C(512)
#define VS_AUDIO_FIFO_FRAMES UINT64_C(256)
#define VS_AUDIO_READ_FRAMES_PER_CALL UINT64_C(256)
#define VS_AUDIO_FRAMES_PER_ADVANCE \
    ((VS_AUDIO_TICKS_PER_FRAME - 1 + VS_DIRECT_LOAD_TICKS_PER_CALL) / VS_AUDIO_TICKS_PER_FRAME)
#define VS_AUDIO_CHANNELS UINT32_C(2)
#define VS_AUDIO_BYTES_PER_FRAME ((size_t)4)

/* Audio features the profile-5 model does not provide (unavailable_features bits). */
#define VS_AUDIO_UNAVAILABLE_SLOT_PLAYBACK UINT32_C(0x0001)
#define VS_AUDIO_UNAVAILABLE_SOUND_CPU UINT32_C(0x0002)
#define VS_AUDIO_UNAVAILABLE_DSP UINT32_C(0x0004)
#define VS_AUDIO_UNAVAILABLE_FM UINT32_C(0x0008)
#define VS_AUDIO_UNAVAILABLE_LFO UINT32_C(0x0010)
#define VS_AUDIO_UNAVAILABLE_NOISE UINT32_C(0x0020)
#define VS_AUDIO_UNAVAILABLE_DMA UINT32_C(0x0040)
#define VS_AUDIO_UNAVAILABLE_TIMERS UINT32_C(0x0080)
#define VS_AUDIO_UNAVAILABLE_INTERRUPTS UINT32_C(0x0100)
#define VS_AUDIO_UNAVAILABLE_EXACT_ENVELOPE UINT32_C(0x0200)
#define VS_AUDIO_UNAVAILABLE_INTERPOLATION UINT32_C(0x0400)
#define VS_AUDIO_UNAVAILABLE_DAC_18BIT UINT32_C(0x0800)
#define VS_AUDIO_UNAVAILABLE_HARDWARE_TIMING UINT32_C(0x1000)
/* LPCTL reverse and alternating loop modes; only loop off or normal loop are modeled. */
#define VS_AUDIO_UNAVAILABLE_ALTERNATE_LOOP UINT32_C(0x2000)

/* Profile-7 tile features the model does not provide (unavailable_features bits).
 * Low bits name missing features; hardware timing sits on the high bit, matching
 * the audio mask convention. */
#define VS_VDP2_TILE_UNAVAILABLE_RENDER UINT32_C(0x0001)
#define VS_VDP2_TILE_UNAVAILABLE_HARDWARE_TIMING UINT32_C(0x1000)

/* Profile-8 indexed-sprite features the model does not provide
 * (unavailable_features bits). Low bits name missing features; hardware timing
 * sits on the high bit, matching the audio and tile mask convention. */
#define VS_VDP1_SPRITE_UNAVAILABLE_PER_SPRITE_PRIORITY UINT32_C(0x0001)
#define VS_VDP1_SPRITE_UNAVAILABLE_8BPP UINT32_C(0x0002)
#define VS_VDP1_SPRITE_UNAVAILABLE_MIXED_MODE UINT32_C(0x0004)
#define VS_VDP1_SPRITE_UNAVAILABLE_CLIPPING UINT32_C(0x0008)
#define VS_VDP1_SPRITE_UNAVAILABLE_PRIORITY_COMPARATOR UINT32_C(0x0010)
#define VS_VDP1_SPRITE_UNAVAILABLE_COMMAND_LIST UINT32_C(0x0020)
#define VS_VDP1_SPRITE_UNAVAILABLE_HARDWARE_TIMING UINT32_C(0x1000)

/* Profile-9 command-record features the model does not provide
 * (unavailable_features bits). Low bits name missing features; hardware timing
 * sits on the high bit, matching the audio, tile and sprite mask convention. */
#define VS_VDP1_COMMAND_UNAVAILABLE_8BPP UINT32_C(0x0001)
#define VS_VDP1_COMMAND_UNAVAILABLE_CALL_RETURN UINT32_C(0x0002)
#define VS_VDP1_COMMAND_UNAVAILABLE_HARDWARE_TIMING UINT32_C(0x1000)

/* These diagnostic limits are model bounds, not Saturn memory or timing specs. */

/*
 * This is a source-level API; no stable binary ABI is promised. Callers own
 * successful handles, must pass live handles and valid writable storage, and
 * must serialize operations on each handle. The API does not validate forged,
 * dangling, or concurrently accessed pointers. State observations are copied
 * to caller-owned storage and contain lifecycle metadata, not guest time.
 */
typedef struct vs_instance vs_instance;

/* Profiles 6-12: copied architectural view of the master SH-2. Interrupt-wait
 * bookkeeping is intentionally private; delay fields expose the branch state
 * currently modeled by the CPU. */
typedef struct {
    uint32_t registers[16];
    uint32_t pc;
    uint32_t pr;
    uint32_t sr;
    uint32_t gbr;
    uint32_t vbr;
    uint32_t mach;
    uint32_t macl;
    uint32_t delay_pending;
    uint32_t delay_target;
} vs_cpu_state;

typedef enum {
    VS_OK = 0,
    VS_INVALID_ARGUMENT,
    VS_UNSUPPORTED,
    VS_OUT_OF_MEMORY,
    /* A valid request exceeds a named diagnostic profile limit. */
    VS_LIMIT_EXCEEDED,
    /* Full requested tick or shared instruction counter preflight overflow. */
    VS_OVERFLOW,
    VS_NOT_READY
} vs_status;

typedef enum {
    VS_ADVANCE_STOP_BUDGET_EXHAUSTED = 0,
    VS_ADVANCE_STOP_NO_IMAGE,
    /* Profile 5 reports this only while no SCSP slot is PLAYING, so a guest that
     * SLEEPs with a normal-loop slot playing never reports it (see advance). */
    VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT,
    VS_ADVANCE_STOP_GUEST_FAULT
} vs_advance_stop_reason;

typedef enum {
    VS_GUEST_FAULT_NONE = 0,
    VS_GUEST_FAULT_FETCH_ALIGNMENT,
    VS_GUEST_FAULT_FETCH_RANGE,
    VS_GUEST_FAULT_DATA_ALIGNMENT,
    VS_GUEST_FAULT_DATA_RANGE,
    VS_GUEST_FAULT_UNKNOWN_OPCODE,
    VS_GUEST_FAULT_ILLEGAL_DELAY_SLOT,
    VS_GUEST_FAULT_UNSUPPORTED_INSTRUCTION,
    VS_GUEST_FAULT_GRAPHICS_COMMAND,
    VS_GUEST_FAULT_GRAPHICS_CONFIGURATION,
    VS_GUEST_FAULT_GRAPHICS_RANGE,
    VS_GUEST_FAULT_GRAPHICS_TRANSITION,
    VS_GUEST_FAULT_GRAPHICS_LIMIT,
    /* Profile-5 SCSP access faults (sound RAM and register window), values 13-16. */
    VS_GUEST_FAULT_AUDIO_ACCESS_WIDTH,
    VS_GUEST_FAULT_AUDIO_UNADMITTED,
    VS_GUEST_FAULT_AUDIO_UNINITIALIZED,
    VS_GUEST_FAULT_AUDIO_UNSUPPORTED,
    /* Profile-6 SCU register-window faults, values 17-20. */
    VS_GUEST_FAULT_SCU_ACCESS_WIDTH,
    VS_GUEST_FAULT_SCU_UNADMITTED,
    VS_GUEST_FAULT_SCU_WRITE_PROTECTED,
    VS_GUEST_FAULT_SCU_UNIMPLEMENTED,
    /* Profile-7 colour-RAM window faults, values 21-22. */
    VS_GUEST_FAULT_CRAM_ACCESS_WIDTH,
    VS_GUEST_FAULT_CRAM_UNSUPPORTED,
    /* Profile-9 command-list faults, values 23-24. */
    VS_GUEST_FAULT_GRAPHICS_LINK_TARGET,
    VS_GUEST_FAULT_GRAPHICS_LIST_EXHAUSTED,
    /* Profile-11 NBG1 dual-plane faults, values 25-26. Append-only: the
     * unsupported-mode and display-conflict refusals are distinct kinds so a
     * consumer can tell them apart; no existing value is renumbered. */
    VS_GUEST_FAULT_GRAPHICS_NBG1_MODE,
    VS_GUEST_FAULT_GRAPHICS_NBG1_CONFLICT,
    /* Profile-12 call/return faults, values 27-28. Append-only: a nested call
     * and an empty-stack return are distinct kinds so a consumer can tell them
     * apart; no existing value is renumbered. */
    VS_GUEST_FAULT_GRAPHICS_CALL_NESTED,
    VS_GUEST_FAULT_GRAPHICS_RETURN_EMPTY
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
    /* Instruction counters are populated by shared and direct-load profiles.
     * SCU transfers and CPU attribution are shared-profile only; these fields
     * are zero for the legacy direct-diagnostic profile. */
    uint64_t consumed_instructions;
    uint64_t total_instructions;
    uint64_t consumed_scu_transfers;
    uint32_t fault_cpu;
    uint32_t fault_cpu_valid;
} vs_advance_result;

/* Stage a typed guest fault occurred in. The value is derived from the fault
 * kind; it is model metadata, not a hardware pipeline observation. */
typedef enum {
    VS_FAULT_STAGE_NONE = 0,
    VS_FAULT_STAGE_FETCH,
    VS_FAULT_STAGE_DATA,
    VS_FAULT_STAGE_EXCEPTION,
    VS_FAULT_STAGE_GRAPHICS,
    VS_FAULT_STAGE_AUDIO,
    VS_FAULT_STAGE_SCU,
    VS_FAULT_STAGE_CRAM,
    VS_FAULT_STAGE_INTERRUPT
} vs_fault_stage;

#define VS_FAULT_EVENT_RING_CAPACITY 8U

typedef struct {
    uint64_t tick;
    vs_guest_fault_kind kind;
    vs_fault_stage stage;
    uint32_t pc;
    uint32_t address;
    uint32_t pc_valid;
    uint32_t address_valid;
} vs_fault_event;

/* Fixed-size, oldest-overwritten history of typed guest faults. It carries
 * numeric machine state only: no host pointer, path or allocation. */
typedef struct {
    uint32_t count;
    vs_fault_event events[VS_FAULT_EVENT_RING_CAPACITY];
} vs_fault_history;

typedef enum {
    VS_PROFILE_DIRECT_DIAGNOSTIC = 1,
    VS_PROFILE_SHARED_DIAGNOSTIC = 2,
    VS_PROFILE_DIRECT_LOAD = 3,
    VS_PROFILE_DIRECT_LOAD_GRAPHICS = 4,
    VS_PROFILE_DIRECT_LOAD_AUDIO = 5,
    /* Provisional: built on profile 4 (graphics, no audio); modeled synthetic
     * interrupts are available, hardware timing is unavailable and the hardware
     * is unqualified. */
    VS_PROFILE_DIRECT_LOAD_SH2 = 6,
    /* Provisional: built on profile 6 (graphics, no audio, modeled interrupts);
     * adds the colour-RAM and tile capability seam; hardware timing unavailable
     * and the hardware unqualified. */
    VS_PROFILE_DIRECT_LOAD_SH2_TILE = 7,
    /* Provisional: built on profile 7; adds 4bpp indexed colour-bank sprites.
     * Hardware timing is unavailable and the hardware is unqualified. */
    VS_PROFILE_DIRECT_LOAD_SH2_INDEXED = 8,
    /* Provisional: built on profile 8; implements the Phase 39 VDP1 command-list
     * control, with per-sprite priority implemented in Phase 40.
     * Hardware timing is unavailable and the hardware is unqualified. */
    VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY = 9,
    /* Provisional: append-only identity built on profile 9. The SH-2
     * address-error contract is pinned (see docs/address-error-contract.md).
     * Phase 53 routes the four data/fetch alignment and range faults to
     * VBR+0x24 (vector 9); profiles 1-9 keep the typed terminal fault. Profile
     * 10 is admitted to --frame, and profile 10 stays out of the libretro selector.
     * Hardware timing is unavailable and the hardware is unqualified. */
    VS_PROFILE_DIRECT_LOAD_SH2_ADDRESS_ERROR = 10,
    /* Provisional: append-only identity built on profile 10. The NBG1
     * 16-colour cell-plane contract is pinned in docs/nbg1-profile.md before
     * any oracle exists. Profile 11 inherits the profile-10 vector-9
     * address-error routing and joins the four shared predicates. It is
     * admitted to --frame and selectable through the libretro selector.
     * Hardware timing is unavailable and the hardware is unqualified. */
    VS_PROFILE_DIRECT_LOAD_SH2_NBG1 = 11,
    /* Provisional: append-only identity built on profile 11. The VDP1 breadth
     * contract is pinned in docs/vdp1-breadth-profile.md before any oracle
     * exists. Profile 12 inherits the profile-10 vector-9 address-error routing
     * and joins the shared SH-2, tile, indexed and command predicates.
     * Hardware timing is unavailable and the hardware is unqualified. */
    VS_PROFILE_DIRECT_LOAD_SH2_VDP1_BREADTH = 12
} vs_profile_id;

typedef enum { VS_GRAPHICS_STAGE_BASELINE = 0, VS_GRAPHICS_STAGE_DRAWING = 1,
    VS_GRAPHICS_STAGE_COMPOSITION = 2 } vs_graphics_stage;
typedef enum {
    VS_GRAPHICS_JOB_IDLE = 0, VS_GRAPHICS_JOB_FETCH, VS_GRAPHICS_JOB_READ,
    VS_GRAPHICS_JOB_WRITE, VS_GRAPHICS_JOB_DRAWN, VS_GRAPHICS_JOB_ERASE,
    VS_GRAPHICS_JOB_ERASED, VS_GRAPHICS_JOB_CHANGED, VS_GRAPHICS_JOB_COMPOSING
} vs_graphics_job;
typedef enum { VS_GRAPHICS_TIME_SYNTHETIC = 0 } vs_graphics_time_policy;
typedef enum { VS_GRAPHICS_ORDER_INPUT_SMPC_CPU_DEVICE = 0 } vs_graphics_order_policy;
typedef enum { VS_GRAPHICS_MEMORY_LIVE_AFTER_CPU = 0 } vs_graphics_memory_policy;
typedef enum { VS_GRAPHICS_REGISTERS_ALIGNED_WORD_ONLY = 0 } vs_graphics_register_policy;
typedef enum {
    VS_VIDEO_FORMAT_NONE = 0,
    /* Packed Saturn-layout RGB555 words in big-endian byte order. */
    VS_VIDEO_FORMAT_RGB555_BE = 1
} vs_video_format;

typedef struct {
    vs_graphics_stage stage;
    vs_graphics_time_policy time_policy;
    vs_graphics_order_policy order_policy;
    vs_graphics_memory_policy memory_policy;
    vs_graphics_register_policy register_policy;
    uint32_t drawing_implemented, composition_implemented;
    uint32_t audio_available, retail_ipl_available, firmware_boot_available;
    uint32_t disc_boot_available, interrupts_available, hardware_timing_qualified;
    vs_video_format eventual_video_format;
    uint32_t surface_width, surface_height, visible_width, visible_height;
    uint64_t ticks_per_call, cpu_attempts_per_tick, device_units_per_tick, device_units_per_call;
    /* command_records_per_list is reported work info derived from
     * command_words_per_list; it is not an independently enforced bound. */
    uint64_t command_records_per_list, command_words_per_list, source_pixels_per_sprite;
    uint64_t source_reads_per_list, drawing_writes_per_list, erase_pixels_per_transaction;
    uint64_t composition_pixels_per_transaction, units_per_transaction;
    uint32_t time_model_version; /* VS_TIME_MODEL_VERSION */
} vs_graphics_profile_info;

typedef struct {
    uint64_t last_cpu_attempts, last_device_units;
    uint64_t total_cpu_attempts, total_device_units;
    uint64_t command_records, command_words, source_reads, drawing_writes;
    uint64_t erase_pixels, composition_pixels, transaction_units;
    vs_graphics_job job;
    uint32_t front_surface, drawing_surface;
    uint32_t command_address, source_address, edsr;
} vs_graphics_work_info;

/* Profiles 4-12; required pointers first, copied outputs unchanged on refusal.
 * Work is last accepted advance and lifetime since reset/load, not reservation. */
vs_status vs_graphics_profile_get(vs_profile_id profile_id, vs_graphics_profile_info *out_info);
vs_status vs_instance_graphics_work_get(const vs_instance *instance, vs_graphics_work_info *out_info);

/* Profiles 6-12: the synthetic raster policy and the interrupt-source work
 * counters. The raster is a synthetic model, not hardware timing; the
 * not-modelled mask names the sources outside the modeled raster. */
typedef enum { VS_RASTER_TIME_SYNTHETIC = 0 } vs_raster_time_policy;
/* Profile 6 source-selection policy: among eligible sources in one tick the
 * highest interrupt level wins; equal levels fall back to the fixed vector
 * order V-Blank-IN, V-Blank-OUT, H-Blank-IN, Timer 0. */
typedef enum { VS_INTERRUPT_SOURCE_POLICY_HIGHEST_LEVEL_FIXED_ORDER = 0 } vs_interrupt_source_policy;

#define VS_RASTER_NOT_MODELLED_SLAVE_CPU  UINT32_C(0x0001)
#define VS_RASTER_NOT_MODELLED_NMI        UINT32_C(0x0002)
#define VS_RASTER_NOT_MODELLED_SMPC       UINT32_C(0x0004)
#define VS_RASTER_NOT_MODELLED_SCU_DMA    UINT32_C(0x0008)
#define VS_RASTER_NOT_MODELLED_SPRITE_END UINT32_C(0x0010)

typedef struct {
    uint32_t lines;                 /* 263 */
    uint32_t effective_lines;       /* 224 */
    uint32_t ticks_per_line;        /* 1024 */
    uint32_t hblank_tick;           /* 768 */
    uint32_t vblank_in_line;        /* 224 */
    uint32_t vblank_out_line;       /* 262, the anchor line whose end is tick 0 */
    uint64_t ticks_per_frame;       /* 269312 */
    vs_raster_time_policy time_policy;
    vs_interrupt_source_policy source_policy;
    uint32_t not_modelled_mask;
    uint32_t hardware_timing_qualified; /* 0 */
    uint32_t time_model_version;        /* VS_TIME_MODEL_VERSION */
} vs_raster_profile_info;

typedef struct {
    uint64_t raised[4];    /* V-Blank-IN, V-Blank-OUT, H-Blank-IN, Timer 0 */
    uint64_t accepted[4];  /* accepted per source (Phase 25+) */
    uint64_t sleep_ticks;  /* ticks spent waiting */
    uint32_t last_line;
    uint32_t last_tick_in_line;
    uint32_t ims;
    uint32_t ist;
} vs_interrupt_work_info;

/* Profiles 6-12; required pointers precede the profile check and output is
 * unchanged on refusal. */
vs_status vs_raster_profile_get(vs_profile_id profile_id, vs_raster_profile_info *out_info);
vs_status vs_instance_interrupt_work_get(const vs_instance *instance,
                                         vs_interrupt_work_info *out_info);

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
    VS_AUDIO_FORMAT_NONE = 0,
    /* Signed 16-bit native-endian samples, interleaved left then right. */
    VS_AUDIO_FORMAT_S16 = 1
} vs_audio_format;
typedef enum { VS_AUDIO_TIME_SYNTHETIC = 0 } vs_audio_time_policy;

typedef struct {
    uint32_t available;
    vs_video_format format;
    uint32_t width;
    uint32_t height;
} vs_video_capability_info;

typedef struct {
    uint32_t width;
    uint32_t height;
    uint32_t row_stride_bytes;
    uint64_t frame_id;
} vs_video_frame_info;

typedef struct {
    uint32_t available;
    vs_audio_format format;
    uint32_t channels;
    /* Synthetic ticks per audio frame as numerator/denominator, not a sample rate
     * or frames per tick. Profile 5 reports 512/1 (VS_AUDIO_TICKS_PER_FRAME), which
     * is synthetic model policy. Both are zero when audio is unavailable. */
    uint32_t cadence_numerator;
    uint32_t cadence_denominator;
} vs_audio_capability_info;

typedef struct {
    vs_audio_format format;
    uint32_t channels;
    vs_audio_time_policy time_policy;
    uint32_t unavailable_features;
    uint64_t ticks_per_frame;
    uint64_t fifo_capacity_frames;
    uint64_t read_frames_per_call;
    uint64_t frames_per_advance;
    uint32_t time_model_version; /* VS_TIME_MODEL_VERSION */
} vs_audio_profile_info;

typedef struct {
    uint64_t frames;
    uint64_t first_frame_id;
} vs_audio_read_info;

/* Profile 5 only: the required pointer precedes the profile check and output is
 * unchanged on refusal. One frame per 512 synthetic ticks and the 256-frame FIFO
 * are synthetic model policy, not 44.1 kHz hardware timing or SCSP capacities. */
vs_status vs_audio_profile_get(vs_profile_id profile_id, vs_audio_profile_info *out_info);

/* Profile 7 tile capability: the tile plane renders through the pinned
 * cell-plane path, and the colour-RAM window is available. The 8x8 cell,
 * 4-bit dot, 16-colour, 2048-entry CRAM and 64x64-cell plane values are the
 * pinned research contract recorded in docs/tile-profile.md, not hardware
 * timing. */
typedef struct {
    uint32_t tile_plane_available;      /* 1 */
    uint32_t color_ram_available;       /* 1 */
    uint32_t cell_width;                /* 8 */
    uint32_t cell_height;               /* 8 */
    uint32_t bits_per_dot;              /* 4 */
    uint32_t colors;                    /* 16 */
    uint32_t cram_entries;              /* 2048 */
    uint32_t palette_bits;              /* 7 */
    uint32_t dot_bits;                  /* 4 */
    uint32_t plane_width_cells;         /* 64 */
    uint32_t plane_height_cells;        /* 64 */
    uint32_t integer_scroll_available;  /* 1 */
    uint32_t priority_under_sprites;    /* 1 (PRINA=1/PRISA=2) */
    uint32_t unavailable_features;      /* HARDWARE_TIMING */
    uint32_t hardware_timing_qualified; /* 0 */
} vs_vdp2_tile_profile_info;

/* Profiles 7-12: the required pointer precedes the profile check and output is
 * unchanged on refusal. */
vs_status vs_vdp2_tile_profile_get(vs_profile_id profile_id, vs_vdp2_tile_profile_info *out_info);

/* Profile-8 indexed-sprite contract pinned by the frozen gate record
 * (34-GATE.md) and 34-RESEARCH.md. The drawing surface holds raw 16-bit
 * colour-bank words; composition decodes them through CRAM to RGB555. */
typedef enum {
    VS_VDP1_SURFACE_RGB555 = 0,
    VS_VDP1_SURFACE_INDEXED_BANK_WORD = 1
} vs_vdp1_surface_encoding;

typedef enum {
    VS_VDP1_CRAM_LIVE = 0
} vs_vdp1_cram_write_policy;

typedef enum {
    VS_VDP1_SAMPLE_TILE_LATCHED_BITMAP_LIVE = 0
} vs_vdp1_raster_sample_policy;

typedef enum {
    VS_VDP1_TIE_SPRITE_OVER_NBG0 = 0
} vs_vdp1_priority_tie_policy;

typedef struct {
    uint32_t indexed_mode_available;     /* 1 */
    uint32_t color_mode;                 /* 0 = 16-colour colour bank */
    uint32_t bits_per_pixel;             /* 4 */
    uint32_t colors;                     /* 16 */
    uint32_t palette_bits;               /* 7 */
    uint32_t code_bits;                  /* 4 */
    uint32_t transparent_code;           /* 0 */
    uint32_t end_code;                   /* 0x0F */
    uint32_t cram_entries;               /* 2048 */
    vs_vdp1_surface_encoding surface_encoding;       /* INDEXED_BANK_WORD */
    vs_vdp1_cram_write_policy cram_write_policy;     /* LIVE */
    vs_vdp1_raster_sample_policy raster_sample_policy; /* TILE_LATCHED_BITMAP_LIVE */
    vs_vdp1_priority_tie_policy priority_tie_policy; /* SPRITE_OVER_NBG0 */
    uint32_t priority_min;               /* 0 */
    uint32_t priority_max;               /* 7 */
    uint32_t priority_transparent;       /* 0 */
    uint32_t ecd_available;              /* 1 */
    uint32_t spd_available;              /* 0 */
    uint32_t cmdmod_mode0;               /* 1 */
    uint32_t cmdcolr_palette_bits;       /* 7 */
    uint32_t cmdcolr_low_bits_zero;      /* 1 */
    uint32_t unavailable_features;       /* see VS_VDP1_SPRITE_UNAVAILABLE_* */
    uint32_t hardware_timing_qualified;  /* 0 */
    uint32_t time_model_version;         /* VS_TIME_MODEL_VERSION */
} vs_vdp1_sprite_profile_info;

/* Profiles 8 and 12: the required pointer precedes the profile check and output is
 * unchanged on refusal. Profile 8 reports the 4bpp/16-colour mode-0 contract;
 * profile 12 reports the 8bpp/256-colour mode-4 contract, clears
 * VS_VDP1_SPRITE_UNAVAILABLE_8BPP, VS_VDP1_SPRITE_UNAVAILABLE_PER_SPRITE_PRIORITY
 * and VS_VDP1_SPRITE_UNAVAILABLE_COMMAND_LIST, and keeps mixed mode and hardware
 * timing unavailable. */
vs_status vs_vdp1_sprite_profile_get(vs_profile_id profile_id,
                                     vs_vdp1_sprite_profile_info *out_info);

/* Profile-9 command-record and priority contract pinned by the frozen gate record
 * (38-GATE.md). The command-list control (command_list_available and the JP
 * fields) is implemented in Phase 39 and the per-sprite priority fields are
 * implemented in Phase 40. The inherited profile-8 surface facts are the profile-8
 * values profile 9 builds on. */
typedef struct {
    /* Command-record control, pinned by 38-GATE.md. Implemented in Phase 39. */
    uint32_t command_list_available;     /* 1, implemented in Phase 39 */
    uint32_t jp_next;                    /* 1 */
    uint32_t jp_assign;                  /* 1 */
    uint32_t jp_skip_next;               /* 1 */
    uint32_t jp_skip_assign;             /* 1 */
    uint32_t jp_call;                    /* 0, deferred */
    uint32_t jp_return;                  /* 0, deferred */
    uint32_t cmdctrl_jp_first_bit;       /* 12 */
    uint32_t cmdctrl_jp_last_bit;        /* 14 */
    uint32_t cmdlink_vram_divisor;       /* 8 */
    uint32_t cmdlink_alignment;          /* 0x20 */
    uint32_t cmdlink_max_target;         /* 0x7FFE0, model policy */
    uint32_t fetched_word_cap;           /* 4096, model policy */
    uint32_t command_record_bytes;       /* 32 */
    /* Per-sprite priority, pinned by 38-GATE.md. */
    uint32_t sptype_type0_available;     /* 1 */
    uint32_t sptype_type1_available;     /* 1 */
    uint32_t pr_type0_first_bit;         /* 15 */
    uint32_t pr_type0_last_bit;          /* 14 */
    uint32_t pr_type1_first_bit;         /* 15 */
    uint32_t pr_type1_last_bit;          /* 13 */
    uint32_t priority_registers;         /* 4: PRISA-PRISD */
    uint32_t priority_fields_per_register; /* 2 */
    uint32_t priority_bits;              /* 3 */
    uint32_t priority_min;               /* 0 */
    uint32_t priority_max;               /* 7 */
    uint32_t priority_transparent;       /* 0 */
    uint32_t priority_larger_wins;       /* 1 */
    uint32_t priority_tie_sprite;        /* 1 */
    /* Inherited profile-8 surface facts. */
    vs_vdp1_surface_encoding surface_encoding;         /* INDEXED_BANK_WORD */
    vs_vdp1_cram_write_policy cram_write_policy;       /* LIVE */
    vs_vdp1_raster_sample_policy raster_sample_policy; /* TILE_LATCHED_BITMAP_LIVE */
    uint32_t bits_per_pixel;             /* 4 */
    uint32_t cram_entries;               /* 2048 */
    uint32_t unavailable_features;       /* see VS_VDP1_COMMAND_UNAVAILABLE_* */
    uint32_t hardware_timing_qualified;  /* 0 */
    uint32_t time_model_version;         /* VS_TIME_MODEL_VERSION */
} vs_vdp1_command_profile_info;

/* Profiles 9 and 12: the required pointer precedes the profile check and output is
 * unchanged on refusal. The command-list control is implemented in Phase 39 and
 * per-sprite priority is implemented in Phase 40. Profile 9 reports call/return
 * deferred; profile 12 reports jp_call=1, jp_return=1, bits_per_pixel=8 and clears
 * VS_VDP1_COMMAND_UNAVAILABLE_CALL_RETURN. */
vs_status vs_vdp1_command_profile_get(vs_profile_id profile_id,
                                      vs_vdp1_command_profile_info *out_info);

typedef struct {
    uint64_t reset_generation;
} vs_instance_state;

typedef enum { VS_MEDIA_AUTHORED_BLOCKS = 1 } vs_media_kind;
typedef struct {
    uint64_t first_sector;
    uint64_t sector_count;
} vs_media_track;
typedef struct {
    vs_media_kind kind;
    uint8_t media_id[16];
    const vs_media_track *tracks;
    size_t track_count;
} vs_media_descriptor;
typedef struct {
    uint32_t mounted;
    uint8_t media_id[16];
    uint64_t mount_generation;
    size_t track_count;
    uint64_t total_sectors;
    vs_media_track tracks[VS_MEDIA_TRACK_CAPACITY];
} vs_media_info;
typedef struct {
    uint8_t media_id[16];
    uint64_t mount_generation;
    uint64_t request_id;
    uint64_t first_sector;
    uint64_t sector_count;
} vs_media_ticket;

/* Shared-profile native copied authored blocks; no guest device or guest time.
 * Required pointers (including tracks and nonempty buffers) precede profile
 * checks. Refusals preserve machine and all output storage. Tickets correlate
 * exact instance-local work; they authenticate neither caller nor bytes. */
vs_status vs_instance_media_replace(vs_instance *instance, const vs_media_descriptor *descriptor);
vs_status vs_instance_media_eject(vs_instance *instance);
vs_status vs_instance_media_get(const vs_instance *instance, vs_media_info *out_info);
vs_status vs_instance_media_request(vs_instance *instance, uint64_t first_sector,
                                    uint64_t sector_count, vs_media_ticket *out_ticket);
vs_status vs_instance_media_supply(vs_instance *instance, const vs_media_ticket *ticket,
                                   const uint8_t *bytes, size_t size);
/* Valid read calls require the out_size object and the entire destination
 * buffer storage to be disjoint, so both payload and size can be published. */
vs_status vs_instance_media_read(const vs_instance *instance, const vs_media_ticket *ticket,
                                 uint8_t *destination, size_t capacity, size_t *out_size);

/* Distinct durable backup and whole-machine snapshot intent; no format exists.
 * Valid calls return VS_UNSUPPORTED without inspecting content or writing any
 * bytes/size/state. Required instance/out_size pointers precede unsupported;
 * data/destination may be NULL only for zero size/capacity. No size negotiation. */
vs_status vs_instance_backup_import(vs_instance *instance, const uint8_t *bytes, size_t size);
vs_status vs_instance_backup_export(const vs_instance *instance, uint8_t *destination,
                                    size_t capacity, size_t *out_size);
vs_status vs_instance_snapshot_capture(const vs_instance *instance, uint8_t *destination,
                                       size_t capacity, size_t *out_size);
vs_status vs_instance_snapshot_restore(vs_instance *instance, const uint8_t *bytes, size_t size);

/* `out_instance` must point to writable storage initialized to NULL. */
vs_status vs_instance_create(vs_profile_id profile_id, vs_instance **out_instance);
vs_status vs_instance_reset(vs_instance *instance);
vs_status vs_instance_get_state(const vs_instance *instance, vs_instance_state *out_state);
/* Profiles 6-12: copies the master CPU's architectural state without
 * advancing or mutating the machine. Refusal preserves out_state. Caller
 * storage must be writable and operations on each instance remain serialized.
 */
vs_status vs_instance_get_cpu_state(const vs_instance *instance, vs_cpu_state *out_state);
/* Copies the bounded typed-fault history in chronological order. The oldest
 * event is overwritten once the ring is full. No allocation and no pointer
 * field is returned; a refusal preserves the caller storage. */
vs_status vs_instance_fault_history_get(const vs_instance *instance,
                                        vs_fault_history *out_history);
/* Copies an even-sized diagnostic image after validating its full range and entry.
 * Success clears execution state and preserves reset_generation; refusal is atomic.
 */
vs_status vs_instance_load(vs_instance *instance,
                           const uint8_t *bytes,
                           size_t size,
                           uint32_t load_address,
                           uint32_t entry_address);
/* Direct-load profiles 3-12: copies a nonempty even image into canonical
 * WorkRAM-H, below the reserved stack, then starts at an aligned in-image
 * entry. Success resets guest execution state but preserves reset_generation;
 * refusals leave the instance unchanged. Caller operations remain serialized.
 */
vs_status vs_instance_load_direct(vs_instance *instance,
                                  const uint8_t *bytes,
                                  size_t size,
                                  uint32_t load_address,
                                  uint32_t entry_address);
/* Shared profile only: copied image at zero, two aligned entries in that image. */
vs_status vs_instance_load_shared(vs_instance *instance, const uint8_t *bytes,
                                  size_t size, uint32_t master_entry, uint32_t slave_entry);
/* Copied atomic admission for profiles 2-12; absolute synthetic timestamps,
 * before same-time CPU work. Profiles 3-12 snapshot at SMPC COMREG issue and
 * completes before next-tick CPU work, after its input. One tick and no IRQ
 * are model policy, not hardware timing.
 * Logical active-high bits: Up,Down,Left,Right,Start,A,B,C,X,Y,Z,L,R (bits 0..12).
 * Profile 2 retains its diagnostic latch; profiles 3-12 use active-low SMPC reports. */
vs_status vs_instance_schedule_input(vs_instance *instance,
                                     const vs_input_event *events, size_t count);
/* One pending aligned four-byte WorkRAM-H -> VDP1 VRAM copy; reads source when due. */
vs_status vs_instance_schedule_scu_transfer(vs_instance *instance,
                                            const vs_scu_transfer *transfer);
/* Reads private big-endian guest bytes into caller-owned storage. A null destination
 * is valid only for a valid zero-length read; refusal writes no partial bytes.
 * Profile 5 also serves sound RAM and the guest view of the SCSP registers at any
 * alignment and without the init gate: slot words read as stored (KYONEX reads 0),
 * and slot holes, +400 and the common words read 0. A span crossing a window end
 * is VS_INVALID_ARGUMENT, a zero-length read at a window end is admitted, and a
 * host read changes no machine state.
 */
vs_status vs_instance_read_memory(const vs_instance *instance,
                                  uint32_t address,
                                  uint8_t *destination,
                                  size_t size);
/* Advances by at most 4096 synthetic ticks: one attempted instruction for direct,
 * or input/SCU/master/slave timestamp for shared. These are not hardware cycles.
 * Shared preflight reserves two instruction attempts per requested timestamp.
 * API refusals preserve instance and result; guest stops are reported in out_result.
 * VS_LIMIT_EXCEEDED means a budget over the tick cap. Profile 5 returns
 * VS_NOT_READY before any mutation when pending audio frames plus the request's
 * worst-case new frames would exceed the FIFO; drain, then retry.
 * Profile 5: while any SCSP slot is PLAYING, a sleeping guest keeps consuming
 * ticks and producing frames, and WAITING_FOR_INTERRUPT is reported only once no
 * slot plays. A normal-loop slot never ends, so with one playing an advance ends
 * only at its tick budget or a guest fault; bound every host loop by ticks.
 */
vs_status vs_instance_advance(vs_instance *instance,
                              uint64_t tick_budget,
                              vs_advance_result *out_result);
/*
 * Copies the latest completed profile-3 through profile-12 frame into caller storage.
 * RGB555 uses Saturn bit fields B[14:10], G[9:5], R[4:0], with bit 15 clear,
 * packed big-endian at 320x224 and 640 bytes per row. frame_id counts each
 * 1024 cumulative attempted dispatches for profile 3; profiles 4-12 increment
 * it once after a complete charged composition. These synthetic boundaries are
 * not Saturn cycles, V blank, or calibrated display timing. The destination's
 * first 143360 bytes and out_info must be disjoint. Invalid/unavailable/
 * unsupported requests preserve both outputs and machine state.
 */
vs_status vs_instance_copy_video_frame(const vs_instance *instance,
                                       uint8_t *destination,
                                       size_t capacity,
                                       vs_video_frame_info *out_info);
/*
 * Profile 5 consuming drain of S16 frames (interleaved left, right). Refusal
 * order: NULL instance, destination or out_info (a NULL destination is always
 * refused) is VS_INVALID_ARGUMENT; another profile is VS_UNSUPPORTED; overlap of
 * the destination's first min(capacity_frames, 256) * 4 bytes with out_info is
 * VS_INVALID_ARGUMENT; capacity_frames below the pending count is
 * VS_LIMIT_EXCEEDED. Consumption is all-or-nothing: success removes every
 * pending frame and writes frames * 4 bytes plus out_info, whose first_frame_id
 * counts frames since reset or load. An empty FIFO is VS_OK with frames=0 and
 * the destination untouched. Refusals preserve the FIFO, machine state and both
 * outputs. Samples are the mixed slot output; idle slots give counted zero
 * frames. The cadence and FIFO are synthetic policy, not 44.1 kHz hardware
 * timing.
 */
vs_status vs_instance_audio_read(vs_instance *instance,
                                 int16_t *destination,
                                 size_t capacity_frames,
                                 vs_audio_read_info *out_info);
/* Frees an owned live handle and nulls its slot; a null handle is a no-op. */
vs_status vs_instance_destroy(vs_instance **instance_slot);

/* Query immutable profile metadata; output is unchanged on refusal. */
vs_status vs_profile_get(vs_profile_id profile_id, vs_profile_info *out_info);
/* Unavailable routes report available=0 and zero numeric format metadata. */
vs_status vs_video_capability(vs_profile_id profile_id,
                              vs_video_capability_info *out_capability);
vs_status vs_audio_capability(vs_profile_id profile_id,
                              vs_audio_capability_info *out_capability);

#endif
