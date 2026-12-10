/* Public-API contract for provisional profile 9
 * (direct-load-sh2-command-priority-provisional): the command-record and
 * per-sprite priority capability query, the public identity and profile-8
 * inheritance, the profile-8-only sprite query refusal, and the required-pointer
 * first refusal contract. Every pinned value is asserted against the frozen gate
 * record (38-GATE.md); the command-list, JP and priority fields declare the
 * Phase 39-40 target contract, not behavior implemented in this phase. */
#include "virtuasaturn/core.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(c) do { if (!(c)) { fprintf(stderr, "command_profile_contract:%d: %s\n", __LINE__, #c); return 0; } } while (0)

/* Every pinned field, the unavailable mask, and the required-pointer/profile
 * refusal precedence with caller storage preserved. */
static int check_query_contract(void)
{
    vs_vdp1_command_profile_info info, before;

    CHECK(VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY == 9);
    CHECK(vs_vdp1_command_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY, &info) == VS_OK);

    CHECK(info.command_list_available == 1);
    CHECK(info.jp_next == 1);
    CHECK(info.jp_assign == 1);
    CHECK(info.jp_skip_next == 1);
    CHECK(info.jp_skip_assign == 1);
    CHECK(info.jp_call == 0);
    CHECK(info.jp_return == 0);
    CHECK(info.cmdctrl_jp_first_bit == 12);
    CHECK(info.cmdctrl_jp_last_bit == 14);
    CHECK(info.cmdlink_vram_divisor == 8);
    CHECK(info.cmdlink_alignment == 0x20);
    CHECK(info.cmdlink_max_target == 0x7ffe0);
    CHECK(info.fetched_word_cap == 4096);
    CHECK(info.command_record_bytes == 32);
    CHECK(info.sptype_type0_available == 1);
    CHECK(info.sptype_type1_available == 1);
    CHECK(info.pr_type0_first_bit == 15);
    CHECK(info.pr_type0_last_bit == 14);
    CHECK(info.pr_type1_first_bit == 15);
    CHECK(info.pr_type1_last_bit == 13);
    CHECK(info.priority_registers == 4);
    CHECK(info.priority_fields_per_register == 2);
    CHECK(info.priority_bits == 3);
    CHECK(info.priority_min == 0);
    CHECK(info.priority_max == 7);
    CHECK(info.priority_transparent == 0);
    CHECK(info.priority_larger_wins == 1);
    CHECK(info.priority_tie_sprite == 1);
    CHECK(info.surface_encoding == VS_VDP1_SURFACE_INDEXED_BANK_WORD);
    CHECK(info.cram_write_policy == VS_VDP1_CRAM_LIVE);
    CHECK(info.raster_sample_policy == VS_VDP1_SAMPLE_TILE_LATCHED_BITMAP_LIVE);
    CHECK(info.bits_per_pixel == 4);
    CHECK(info.cram_entries == 2048);
    CHECK(info.unavailable_features ==
          (VS_VDP1_COMMAND_UNAVAILABLE_8BPP |
           VS_VDP1_COMMAND_UNAVAILABLE_CALL_RETURN |
           VS_VDP1_COMMAND_UNAVAILABLE_HARDWARE_TIMING));
    CHECK(info.hardware_timing_qualified == 0);
    CHECK(info.time_model_version == VS_TIME_MODEL_VERSION);

    /* Required pointer first, then the profile check; output unchanged on refusal.
     * The wrong-profile NULL cases are what make the precedence observable: an
     * implementation that checked the profile first would return VS_UNSUPPORTED
     * instead of VS_INVALID_ARGUMENT. */
    CHECK(vs_vdp1_command_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY, NULL) ==
          VS_INVALID_ARGUMENT);
    CHECK(vs_vdp1_command_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_INDEXED, NULL) ==
          VS_INVALID_ARGUMENT);
    CHECK(vs_vdp1_command_profile_get((vs_profile_id)10, NULL) == VS_INVALID_ARGUMENT);

    memset(&info, 0xa5, sizeof info);
    memcpy(&before, &info, sizeof info);
    CHECK(vs_vdp1_command_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_INDEXED, &info) == VS_UNSUPPORTED);
    CHECK(memcmp(&info, &before, sizeof info) == 0);

    memset(&info, 0xa5, sizeof info);
    memcpy(&before, &info, sizeof info);
    CHECK(vs_vdp1_command_profile_get((vs_profile_id)10, &info) == VS_UNSUPPORTED);
    CHECK(memcmp(&info, &before, sizeof info) == 0);

    memset(&info, 0xa5, sizeof info);
    memcpy(&before, &info, sizeof info);
    CHECK(vs_vdp1_command_profile_get((vs_profile_id)99, &info) == VS_UNSUPPORTED);
    CHECK(memcmp(&info, &before, sizeof info) == 0);
    return 1;
}

/* Profile 9 is a first-class public profile that inherits profile 8. The
 * profile-8 sprite query stays exact-equality profile 8 and refuses profile 9. */
static int check_identity(void)
{
    vs_profile_info p9;
    vs_vdp1_sprite_profile_info sprite;
    vs_vdp2_tile_profile_info tile;
    vs_raster_profile_info raster;
    vs_graphics_profile_info graphics;
    vs_video_capability_info video;
    vs_instance *slot = NULL;

    CHECK(VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY == 9);
    CHECK(vs_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY, &p9) == VS_OK);
    CHECK(p9.name != NULL && strcmp(p9.name, "direct-load-sh2-command-priority-provisional") == 0);
    CHECK(p9.machine != NULL && strstr(p9.machine, "built on profile 8") != NULL);
    /* The machine string must present the command-record and priority fields as
     * the Phase 39-40 target contract, not as Phase 38 behavior. */
    CHECK(p9.machine != NULL && strstr(p9.machine, "not implemented in Phase 38") != NULL);
    CHECK(!p9.retail_ipl_available && !p9.firmware_boot_available && !p9.disc_boot_available);

    /* The profile-8 sprite query stays exact-equality 8. */
    CHECK(vs_vdp1_sprite_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY, &sprite) ==
          VS_UNSUPPORTED);

    /* Profile-8 inheritance through the shared predicates. */
    CHECK(vs_vdp2_tile_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY, &tile) == VS_OK);
    CHECK(tile.tile_plane_available == 1 && tile.color_ram_available == 1);

    CHECK(vs_raster_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY, &raster) == VS_OK);
    CHECK(raster.time_policy == VS_RASTER_TIME_SYNTHETIC);
    CHECK(raster.source_policy == VS_INTERRUPT_SOURCE_POLICY_HIGHEST_LEVEL_FIXED_ORDER);

    CHECK(vs_graphics_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY, &graphics) == VS_OK);
    CHECK(graphics.interrupts_available == 1);

    CHECK(vs_video_capability(VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY, &video) == VS_OK);
    CHECK(video.available == 1 && video.format == VS_VIDEO_FORMAT_RGB555_BE &&
          video.width == 320 && video.height == 224);

    /* The created instance is released before the test returns so ASan/UBSan is
     * clean. */
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY, &slot) == VS_OK);
    CHECK(vs_instance_destroy(&slot) == VS_OK);
    return 1;
}

/* A canonical byte stream over profiles 1-7 metadata plus the profile-7 tile and
 * profile-6/7 raster scalars, hashed with 32-bit FNV-1a. The exact string and
 * field assertions above are the independent anchors; this digest is a
 * regression guard over the same data and must stay 0x13d34bad. */
static void digest_append(uint8_t *stream, size_t *length, const void *data, size_t size)
{
    memcpy(stream + *length, data, size);
    *length += size;
}

static void digest_text(uint8_t *stream, size_t *length, const char *text)
{
    const size_t size = strlen(text);
    digest_append(stream, length, text, size);
    stream[(*length)++] = 0;
}

static void digest_scalar(uint8_t *stream, size_t *length, uint64_t value)
{
    char text[32];
    const int size = snprintf(text, sizeof text, "%llu", (unsigned long long)value);
    digest_append(stream, length, text, (size_t)size);
    stream[(*length)++] = 0;
}

static uint32_t preservation_digest(void)
{
    static const vs_profile_id profiles[] = {
        VS_PROFILE_DIRECT_DIAGNOSTIC, VS_PROFILE_SHARED_DIAGNOSTIC, VS_PROFILE_DIRECT_LOAD,
        VS_PROFILE_DIRECT_LOAD_GRAPHICS, VS_PROFILE_DIRECT_LOAD_AUDIO,
        VS_PROFILE_DIRECT_LOAD_SH2, VS_PROFILE_DIRECT_LOAD_SH2_TILE
    };
    uint8_t stream[8192];
    size_t length = 0;
    uint32_t hash = UINT32_C(2166136261);
    vs_vdp2_tile_profile_info tile;
    vs_raster_profile_info raster6, raster7;

    for (size_t i = 0; i < sizeof profiles / sizeof profiles[0]; ++i) {
        vs_profile_info info;
        if (vs_profile_get(profiles[i], &info) != VS_OK) return 0;
        digest_text(stream, &length, info.name);
        digest_text(stream, &length, info.machine);
        digest_text(stream, &length, info.revision);
        digest_text(stream, &length, info.area);
        digest_text(stream, &length, info.video_timing);
        digest_text(stream, &length, info.boot_route);
        digest_text(stream, &length, info.media);
        digest_text(stream, &length, info.peripherals);
    }

    if (vs_vdp2_tile_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_TILE, &tile) != VS_OK) return 0;
    digest_scalar(stream, &length, tile.tile_plane_available);
    digest_scalar(stream, &length, tile.color_ram_available);
    digest_scalar(stream, &length, tile.cell_width);
    digest_scalar(stream, &length, tile.cell_height);
    digest_scalar(stream, &length, tile.bits_per_dot);
    digest_scalar(stream, &length, tile.colors);
    digest_scalar(stream, &length, tile.cram_entries);
    digest_scalar(stream, &length, tile.palette_bits);
    digest_scalar(stream, &length, tile.dot_bits);
    digest_scalar(stream, &length, tile.plane_width_cells);
    digest_scalar(stream, &length, tile.plane_height_cells);
    digest_scalar(stream, &length, tile.integer_scroll_available);
    digest_scalar(stream, &length, tile.priority_under_sprites);
    digest_scalar(stream, &length, tile.unavailable_features);
    digest_scalar(stream, &length, tile.hardware_timing_qualified);

    if (vs_raster_profile_get(VS_PROFILE_DIRECT_LOAD_SH2, &raster6) != VS_OK) return 0;
    if (vs_raster_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_TILE, &raster7) != VS_OK) return 0;
    digest_scalar(stream, &length, raster6.lines);
    digest_scalar(stream, &length, raster6.effective_lines);
    digest_scalar(stream, &length, raster6.ticks_per_line);
    digest_scalar(stream, &length, raster6.hblank_tick);
    digest_scalar(stream, &length, raster6.vblank_in_line);
    digest_scalar(stream, &length, raster6.vblank_out_line);
    digest_scalar(stream, &length, raster6.ticks_per_frame);
    digest_scalar(stream, &length, (uint64_t)raster6.time_policy);
    digest_scalar(stream, &length, (uint64_t)raster6.source_policy);
    digest_scalar(stream, &length, raster6.not_modelled_mask);
    digest_scalar(stream, &length, raster6.hardware_timing_qualified);
    digest_scalar(stream, &length, raster6.time_model_version);
    digest_scalar(stream, &length, raster7.lines);
    digest_scalar(stream, &length, raster7.effective_lines);
    digest_scalar(stream, &length, raster7.ticks_per_line);
    digest_scalar(stream, &length, raster7.hblank_tick);
    digest_scalar(stream, &length, raster7.vblank_in_line);
    digest_scalar(stream, &length, raster7.vblank_out_line);
    digest_scalar(stream, &length, raster7.ticks_per_frame);
    digest_scalar(stream, &length, (uint64_t)raster7.time_policy);
    digest_scalar(stream, &length, (uint64_t)raster7.source_policy);
    digest_scalar(stream, &length, raster7.not_modelled_mask);
    digest_scalar(stream, &length, raster7.hardware_timing_qualified);
    digest_scalar(stream, &length, raster7.time_model_version);

    for (size_t i = 0; i < length; ++i) {
        hash ^= stream[i];
        hash *= UINT32_C(16777619);
    }
    return hash;
}

static int check_preservation_digest(void)
{
    const uint32_t first = preservation_digest();
    const uint32_t second = preservation_digest();

    CHECK(first == UINT32_C(0x13d34bad));
    CHECK(second == first);
    return 1;
}

typedef struct { const char *name; int (*run)(void); } check_case;

int main(void)
{
    static const check_case cases[] = {
        {"query_contract", check_query_contract},
        {"identity", check_identity},
        {"preservation_digest", check_preservation_digest},
    };
    const size_t count = sizeof cases / sizeof cases[0];
    int passed = 1;

    printf("1..%zu\n", count);
    for (size_t i = 0; i < count; ++i) {
        const int ok = cases[i].run();
        printf("%sok %zu - %s\n", ok ? "" : "not ", i + 1, cases[i].name);
        passed = passed && ok;
    }
    if (passed) puts("command_profile_contract: PASS");
    return passed ? 0 : 1;
}
