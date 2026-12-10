/* Public-API contract for provisional profile 8
 * (direct-load-sh2-indexed-provisional): the indexed-sprite capability query.
 * It asserts every pinned field against the frozen gate record (34-GATE.md) and
 * the literal values in 34-RESEARCH.md. Profile identity, instance admission and
 * the deliberate profile-6 unknown-id update land in 34-02, so this test does not
 * call vs_instance_create(8) or vs_profile_get(8). */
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

typedef struct { const char *name; int (*run)(void); } check_case;

int main(void)
{
    static const check_case cases[] = {
        {"query_contract", check_query_contract},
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
