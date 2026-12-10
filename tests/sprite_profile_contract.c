/* Public-API contract for provisional profile 8
 * (direct-load-sh2-indexed-provisional): the indexed-sprite capability query,
 * the public identity and profile-7 inheritance, and a preservation digest over
 * profiles 1-7. It asserts every pinned field against the frozen gate record
 * (34-GATE.md) and the literal values in 34-RESEARCH.md. */
#include "virtuasaturn/core.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define CHECK(c) do { if (!(c)) { fprintf(stderr, "sprite_profile_contract:%d: %s\n", __LINE__, #c); return 0; } } while (0)

/* Every pinned field, the unavailable mask, and the required-pointer/profile
 * refusal precedence with caller storage preserved. */
static int check_query_contract(void)
{
    vs_vdp1_sprite_profile_info info, before;

    CHECK(VS_PROFILE_DIRECT_LOAD_SH2_INDEXED == 8);
    CHECK(vs_vdp1_sprite_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_INDEXED, &info) == VS_OK);

    CHECK(info.indexed_mode_available == 1);
    CHECK(info.color_mode == 0);
    CHECK(info.bits_per_pixel == 4);
    CHECK(info.colors == 16);
    CHECK(info.palette_bits == 7);
    CHECK(info.code_bits == 4);
    CHECK(info.transparent_code == 0);
    CHECK(info.end_code == 0x0f);
    CHECK(info.cram_entries == 2048);
    CHECK(info.surface_encoding == VS_VDP1_SURFACE_INDEXED_BANK_WORD);
    CHECK(info.cram_write_policy == VS_VDP1_CRAM_LIVE);
    CHECK(info.raster_sample_policy == VS_VDP1_SAMPLE_TILE_LATCHED_BITMAP_LIVE);
    CHECK(info.priority_tie_policy == VS_VDP1_TIE_SPRITE_OVER_NBG0);
    CHECK(info.priority_min == 0);
    CHECK(info.priority_max == 7);
    CHECK(info.priority_transparent == 0);
    CHECK(info.ecd_available == 1);
    CHECK(info.spd_available == 0);
    CHECK(info.cmdmod_mode0 == 1);
    CHECK(info.cmdcolr_palette_bits == 7);
    CHECK(info.cmdcolr_low_bits_zero == 1);
    CHECK(info.unavailable_features ==
          (VS_VDP1_SPRITE_UNAVAILABLE_PER_SPRITE_PRIORITY |
           VS_VDP1_SPRITE_UNAVAILABLE_8BPP |
           VS_VDP1_SPRITE_UNAVAILABLE_MIXED_MODE |
           VS_VDP1_SPRITE_UNAVAILABLE_CLIPPING |
           VS_VDP1_SPRITE_UNAVAILABLE_PRIORITY_COMPARATOR |
           VS_VDP1_SPRITE_UNAVAILABLE_COMMAND_LIST |
           VS_VDP1_SPRITE_UNAVAILABLE_HARDWARE_TIMING));
    CHECK(info.hardware_timing_qualified == 0);
    CHECK(info.time_model_version == VS_TIME_MODEL_VERSION);

    /* Required pointer first, then the profile check; output unchanged on refusal. */
    CHECK(vs_vdp1_sprite_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_INDEXED, NULL) ==
          VS_INVALID_ARGUMENT);

    memset(&info, 0xa5, sizeof info);
    memcpy(&before, &info, sizeof info);
    CHECK(vs_vdp1_sprite_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_TILE, &info) == VS_UNSUPPORTED);
    CHECK(memcmp(&info, &before, sizeof info) == 0);

    memset(&info, 0xa5, sizeof info);
    memcpy(&before, &info, sizeof info);
    CHECK(vs_vdp1_sprite_profile_get((vs_profile_id)99, &info) == VS_UNSUPPORTED);
    CHECK(memcmp(&info, &before, sizeof info) == 0);
    return 1;
}

/* Profile 8 is a first-class public profile that inherits profile 7. The
 * profile-6 and profile-7 strings are asserted exactly so the new branch did
 * not shift them. */
#define FRAME_CAPACITY ((size_t)320U * (size_t)224U * 2U)

static int check_identity(void)
{
    vs_profile_info p6, p7, p8;
    vs_vdp2_tile_profile_info tile;
    vs_raster_profile_info raster, raster7;
    vs_graphics_profile_info graphics;
    vs_video_capability_info video;
    vs_instance *m = NULL;
    vs_cpu_state state;
    vs_video_frame_info frame_info;
    static uint8_t frame[FRAME_CAPACITY];

    CHECK(VS_PROFILE_DIRECT_LOAD_SH2_INDEXED == 8);
    CHECK(vs_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_INDEXED, &p8) == VS_OK);
    CHECK(p8.name != NULL && strcmp(p8.name, "direct-load-sh2-indexed-provisional") == 0);
    CHECK(p8.machine != NULL && strstr(p8.machine, "built on profile 7") != NULL);
    CHECK(!p8.retail_ipl_available && !p8.firmware_boot_available && !p8.disc_boot_available);

    CHECK(vs_vdp2_tile_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_INDEXED, &tile) == VS_OK);
    CHECK(tile.tile_plane_available == 1 && tile.color_ram_available == 1);
    CHECK(tile.cell_width == 8 && tile.cell_height == 8);
    CHECK(tile.bits_per_dot == 4 && tile.colors == 16 && tile.cram_entries == 2048);
    CHECK(tile.palette_bits == 7 && tile.dot_bits == 4);
    CHECK(tile.plane_width_cells == 64 && tile.plane_height_cells == 64);
    CHECK(tile.integer_scroll_available == 1 && tile.priority_under_sprites == 1);
    CHECK(tile.unavailable_features == VS_VDP2_TILE_UNAVAILABLE_HARDWARE_TIMING);
    CHECK(tile.hardware_timing_qualified == 0);

    CHECK(vs_raster_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_INDEXED, &raster) == VS_OK);
    CHECK(vs_raster_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_TILE, &raster7) == VS_OK);
    CHECK(raster.lines == raster7.lines && raster.effective_lines == raster7.effective_lines &&
          raster.ticks_per_line == raster7.ticks_per_line &&
          raster.hblank_tick == raster7.hblank_tick &&
          raster.vblank_in_line == raster7.vblank_in_line &&
          raster.vblank_out_line == raster7.vblank_out_line &&
          raster.ticks_per_frame == raster7.ticks_per_frame &&
          raster.time_policy == raster7.time_policy &&
          raster.source_policy == raster7.source_policy &&
          raster.not_modelled_mask == raster7.not_modelled_mask &&
          raster.hardware_timing_qualified == raster7.hardware_timing_qualified &&
          raster.time_model_version == VS_TIME_MODEL_VERSION);
    CHECK(raster.time_policy == VS_RASTER_TIME_SYNTHETIC);
    CHECK(raster.source_policy == VS_INTERRUPT_SOURCE_POLICY_HIGHEST_LEVEL_FIXED_ORDER);
    CHECK(raster.not_modelled_mask == UINT32_C(0x1f));
    CHECK(raster.hardware_timing_qualified == UINT32_C(0));

    CHECK(vs_graphics_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_INDEXED, &graphics) == VS_OK);
    CHECK(graphics.interrupts_available == 1);

    CHECK(vs_video_capability(VS_PROFILE_DIRECT_LOAD_SH2_INDEXED, &video) == VS_OK);
    CHECK(video.available == 1 && video.format == VS_VIDEO_FORMAT_RGB555_BE &&
          video.width == 320 && video.height == 224);

    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2_INDEXED, &m) == VS_OK);
    CHECK(vs_instance_get_cpu_state(m, &state) == VS_OK);
    CHECK(vs_instance_copy_video_frame(m, frame, sizeof frame, &frame_info) == VS_NOT_READY);
    CHECK(vs_instance_destroy(&m) == VS_OK);

    CHECK(vs_profile_get(VS_PROFILE_DIRECT_LOAD_SH2, &p6) == VS_OK);
    CHECK(p6.name != NULL && strcmp(p6.name, "direct-load-sh2-provisional") == 0);
    CHECK(p6.machine != NULL && strcmp(p6.machine,
        "Sega Saturn target; provisional master SH-2 profile built on profile 4; graphics, no audio; "
        "interrupts available; hardware timing unavailable; hardware unqualified") == 0);
    CHECK(vs_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_TILE, &p7) == VS_OK);
    CHECK(p7.name != NULL && strcmp(p7.name, "direct-load-sh2-tile-provisional") == 0);
    CHECK(p7.machine != NULL && strcmp(p7.machine,
        "Sega Saturn target; provisional master SH-2 profile built on profile 6; graphics, no audio; "
        "interrupts available; colour RAM and the tile plane render available; hardware timing "
        "unavailable; hardware unqualified") == 0);
    return 1;
}

/* A canonical byte stream over profiles 1-7 metadata plus the profile-7 tile and
 * profile-6/7 raster scalars, hashed with 32-bit FNV-1a. The exact string and
 * field assertions above are the independent anchors; this digest is a
 * regression guard over the same data. */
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
    if (passed) puts("sprite_profile_contract: PASS");
    return passed ? 0 : 1;
}
