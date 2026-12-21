/* G1 terrain classes must drive the existing source-material wall pass.
 * Source: skproject/SKWIN/DME.h::tileTypeIndex -> c_gui_vp.cpp DRAW_WALL. */

#include "dm2_v1_viewport_renderer.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_world_model.h"

#include <stdio.h>
#include <string.h>

static int fetch_material(void *user, int index, const uint8_t **pixels,
                          int *width, int *height, int *stride)
{
    static const uint8_t wall_pixels[4] = { 1u, 1u, 1u, 1u };
    int graphicsset;
    int field;
    (void)user;
    if (!dm2_v1_viewport_wall_graphic_address(index, &graphicsset, &field) ||
        graphicsset != 0x2a || field < DM2_V1_VIEWPORT_GFX_WALL_FIELD_FIRST) {
        return -1;
    }
    *pixels = wall_pixels;
    *width = 2;
    *height = 2;
    *stride = 2;
    return 0;
}

static int fetch_palette(void *user, int index, uint8_t palette[16],
                         uint32_t *hash)
{
    int graphicsset;
    int field;
    (void)user;
    if (!dm2_v1_viewport_wall_graphic_address(index, &graphicsset, &field) ||
        graphicsset != 0x2a || field < DM2_V1_VIEWPORT_GFX_WALL_FIELD_FIRST) {
        return -1;
    }
    memset(palette, 0, 16u);
    palette[1] = 0x4au;
    *hash = 0x47315449u ^ (uint32_t)index;
    return *hash != 0u ? 0 : -1;
}

static int test_megacd_stair_source_gate(void)
{
    static uint8_t map_bytes[4 + 0x3093 + 2] = { 0, 0, 0x30, 0x93 };
    DM2_V1_AssetLoader loader = { 0 };
    DM2_V1_DungeonData dungeon = { 0 };
    loader.data = map_bytes;
    loader.loaded = 1;
    loader.big_endian = 1;
    loader.gdat_version = 5;
    dungeon.raw_data = map_bytes;
    dungeon.raw_size = sizeof(map_bytes);
    dungeon.raw_map_data_base = 4;
    dungeon.raw_map_data_byte_count = 0x3093;
    dungeon.raw_map_data_source_bound = 1;
    dungeon.square_bytes = 1;
    dungeon.words_big_endian = dungeon.source_words_big_endian = 1;
#define MEGACD_GATE() dm2_v1_viewport_g1_stair_source_platform( \
    DM2_PLATFORM_MEGACD_JA, &loader, &dungeon)
    if (!MEGACD_GATE() ||
        dm2_v1_viewport_g1_stair_source_platform(DM2_PLATFORM_MEGACD_JA, NULL, &dungeon) ||
        dm2_v1_viewport_g1_stair_source_platform(DM2_PLATFORM_MEGACD_JA, &loader, NULL))
        return 0;
    loader.gdat_version = 4;
    if (MEGACD_GATE()) return 0;
    loader.gdat_version = 5;
    loader.big_endian = 0;
    if (MEGACD_GATE()) return 0;
    loader.big_endian = 1;
    loader.loaded = 0;
    if (MEGACD_GATE()) return 0;
    loader.loaded = 1;
    dungeon.raw_map_data_source_bound = 0;
    if (MEGACD_GATE()) return 0;
    dungeon.raw_map_data_source_bound = 1;
    dungeon.source_words_big_endian = 0;
    if (MEGACD_GATE()) return 0;
    dungeon.source_words_big_endian = 1;
    dungeon.square_bytes = 2;
    if (MEGACD_GATE()) return 0;
    dungeon.square_bytes = 1;
    map_bytes[3] = 0x94;
    if (MEGACD_GATE()) return 0;
    map_bytes[3] = 0x93;
    --dungeon.raw_size;
    if (MEGACD_GATE()) return 0;
#undef MEGACD_GATE
    return 1;
}

int main(void)
{
    DM2_V1_ViewportState viewport;
    uint8_t framebuffer[DM2_VP_WIDTH * DM2_VP_HEIGHT];

    if (!test_megacd_stair_source_gate()) {
        fputs("FAIL: Mega CD stair source gate\n", stderr);
        return 1;
    }

    if (dm2_v1_viewport_g1_tile_class_to_square_type(0u) != DM2_SQUARE_WALL ||
        dm2_v1_viewport_g1_tile_class_to_square_type(1u) != DM2_SQUARE_FLOOR ||
        dm2_v1_viewport_g1_tile_class_to_square_type(4u) != DM2_SQUARE_DOOR ||
        dm2_v1_viewport_g1_tile_class_to_square_type(5u) != DM2_SQUARE_TELEPORTER ||
        dm2_v1_viewport_g1_tile_class_to_square_type(7u) != DM2_SQUARE_WALL ||
        dm2_v1_viewport_g1_tile_class_to_square_type(2u) >= 0) {
        fputs("FAIL: G1 tileTypeIndex mapping widened or inverted\n", stderr);
        return 1;
    }

    for (int platform = 0; platform < DM2_PLATFORM_COUNT; ++platform) {
        if (dm2_v1_viewport_g1_stair_direct_platform(platform) !=
            (platform != DM2_PLATFORM_MEGACD_JA)) {
            fputs("FAIL: direct stair edition gate\n", stderr);
            return 1;
        }
    }
    if (dm2_v1_viewport_g1_stair_direct_platform(-1) ||
        dm2_v1_viewport_g1_stair_direct_platform(DM2_PLATFORM_COUNT)) {
        fputs("FAIL: invalid stair edition\n", stderr);
        return 1;
    }

    /* SKWINSPX SUMMARIZE_STONE_ROOM case 3 uses bit 2 for the
     * direction and retains bit 3 for the later axis selection. */
    if (dm2_v1_viewport_g1_stair_tile_type(1, 0x60) != DM2_SQUARE_STAIRS_UP ||
        dm2_v1_viewport_g1_stair_tile_type(1, 0x64) != DM2_SQUARE_STAIRS_DOWN ||
        dm2_v1_viewport_g1_stair_tile_type(1, 0x68) != DM2_SQUARE_STAIRS_UP ||
        dm2_v1_viewport_g1_stair_tile_type(1, 0x6c) != DM2_SQUARE_STAIRS_DOWN ||
        dm2_v1_viewport_g1_stair_tile_type(2, 0x68) >= 0 ||
        dm2_v1_viewport_g1_stair_tile_type(1, -1) >= 0 ||
        dm2_v1_viewport_g1_stair_tile_type(1, 0x100) >= 0 ||
        dm2_v1_viewport_g1_stair_tile_type(1, 0x48) >= 0) {
        fputs("FAIL: source byte stair classification\n", stderr);
        return 1;
    }

    memset(framebuffer, 0, sizeof(framebuffer));
    dm2_v1_viewport_init(&viewport, framebuffer, DM2_VP_WIDTH);
    dm2_v1_viewport_set_source_materials_required(&viewport, 1);
    dm2_v1_viewport_set_asset_provider(&viewport, fetch_material, NULL);
    dm2_v1_viewport_set_asset_palette_provider(&viewport, fetch_palette, NULL);
    dm2_v1_viewport_set_gdat_scene_control(
        &viewport, 1, 0x2a, 0x47315431u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u,
        0u);
    viewport.squares[DM2_SQ_D1C].square_type =
        (uint8_t)dm2_v1_viewport_g1_tile_class_to_square_type(0u);
    viewport.squares[DM2_SQ_D1C].flags = DM2_SQF_HAS_WALL;
    viewport.squares[DM2_SQ_D1R].square_type =
        (uint8_t)dm2_v1_viewport_g1_tile_class_to_square_type(0u);
    viewport.squares[DM2_SQ_D1R].flags = DM2_SQF_HAS_WALL;
    viewport.squares[DM2_SQ_D3L].square_type =
        (uint8_t)dm2_v1_viewport_g1_tile_class_to_square_type(0u);
    viewport.squares[DM2_SQ_D3L].flags = DM2_SQF_HAS_WALL;
    viewport.squares[DM2_SQ_D3R].square_type =
        (uint8_t)dm2_v1_viewport_g1_tile_class_to_square_type(0u);
    viewport.squares[DM2_SQ_D3R].flags = DM2_SQF_HAS_WALL;
    dm2_v1_render_walls(&viewport);
    if (viewport.asset_wall_drawn_count < 4 ||
        viewport.fallback_wall_drawn_count != 0 ||
        viewport.blocked_material_draw_count != 0) {
        fputs("FAIL: G1 center/side/deep wall classes did not consume source material\n", stderr);
        return 1;
    }

    puts("PASS: G1 center/side/deep-ray terrain reaches only source-backed wall material");
    return 0;
}
