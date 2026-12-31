/* SKProject DRAW_MAP_CHIP teleporter source-material gate. */
#include "dm2_v1_viewport_renderer.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_skproject_core.h"
#include "dm2_v1_world_model.h"

#include <stdio.h>
#include <string.h>

static int withhold_material;

static int fetch_asset(void *user, int gdat_index, const uint8_t **pixels,
                       int *width, int *height, int *stride)
{
    static const uint8_t image[32] = {
        1, 1, 1, 1, 2, 2, 2, 2,
        1, 1, 1, 1, 2, 2, 2, 2,
        1, 1, 1, 1, 2, 2, 2, 2,
        1, 1, 1, 1, 2, 2, 2, 2
    };
    (void)user;
    if (withhold_material ||
        gdat_index != dm2_v1_viewport_teleporter_map_chip_graphic_index()) {
        return -1;
    }
    *pixels = image;
    *width = 8;
    *height = 4;
    *stride = 8;
    return 0;
}

static int fetch_palette(void *user, int gdat_index, uint8_t palette[16],
                         uint32_t *hash)
{
    (void)user;
    if (gdat_index != dm2_v1_viewport_teleporter_map_chip_graphic_index()) {
        return -1;
    }
    memset(palette, 0, 16u);
    palette[1] = 0x31u;
    palette[2] = 0x32u;
    *hash = 0x54454c50u;
    return 0;
}

/* Synthetic GDAT owner with a real RAW4 query graph and Towns IMG6 records.
 * Only the selected cell is mounted. No original game data is embedded. */
static int test_source_dispatch(void)
{
    uint8_t bytes[4200] = {0};
    uint32_t offsets[3] = {0, 16, 544};
    uint32_t sizes[3] = {16, 520, 3560};
    DM2_V1_GdatEntry entries[3] = {
        { DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 0, DM2_GDAT_ENTRY_TYPE_RAW4, 0, 0, 0, 0 },
        { DM2_GDAT_CATEGORY_TELEPORTERS, 0, DM2_GDAT_ENTRY_TYPE_IMAGE, 0x14, 0, 0, 1 },
        { DM2_GDAT_CATEGORY_TELEPORTERS, 0, DM2_GDAT_ENTRY_TYPE_IMAGE, 4, 0, 0, 2 }
    };
    DM2_V1_AssetLoader loader;
    DM2_V1_ViewportState viewport;
    uint8_t framebuffer[DM2_VP_WIDTH * DM2_VP_HEIGHT];
    uint32_t expected_seed;
    /* RAW4: one group, rect 0x2c3, mode 1, anchor (10,10). */
    const uint8_t raw4[16] = {
        0x0d, 0xfc, 1, 0, 0xc3, 2, 0xc3, 2,
        1, 0, 0, 0, 10, 0, 10, 0
    };
    memcpy(bytes, raw4, sizeof(raw4));
    /* IMG6 uses little-endian dimensions and 16-byte aligned packed rows. */
    bytes[16] = 32; bytes[18] = 32; bytes[19] = 0x80;
    memset(bytes + 24, 0x33, 512);
    bytes[544] = 60; bytes[546] = 111; bytes[547] = 0x80;
    for (int y = 0; y < 111; ++y) bytes[552 + y * 32 + 29] = 0x10;
    memset(&loader, 0, sizeof(loader));
    loader.data = bytes; loader.data_size = sizeof(bytes);
    loader.loaded = 1; loader.gdat_version = 4;
    loader.raw_data_count = 3; loader.raw_offsets = offsets;
    loader.raw_sizes = sizes; loader.entries = entries; loader.entry_count = 3;
    memset(framebuffer, 0x5a, sizeof(framebuffer));
    dm2_v1_viewport_init(&viewport, framebuffer, DM2_VP_WIDTH);
    dm2_v1_viewport_set_source_materials_required(&viewport, 1);
    dm2_v1_viewport_set_gdat_scene_control(&viewport, 1, 1, 0x54454c50u,
        0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u);
    dm2_v1_viewport_set_asset_loader(&viewport, &loader);
    viewport.squares[DM2_SQ_D1R].square_type = DM2_SQUARE_TELEPORTER;
    expected_seed = viewport.random_seed;
    (void)dm2_v1_viewport_cloud_flip_for_seed(&expected_seed);
    (void)dm2_v1_viewport_cloud_flip_for_seed(&expected_seed);
    dm2_v1_render_teleporter_fields(&viewport);
    if (viewport.asset_teleporter_drawn_count != 1 ||
        viewport.random_seed != expected_seed ||
        framebuffer[10 * DM2_VP_WIDTH + 10] != 3 ||
        framebuffer[10 * DM2_VP_WIDTH + 11] != 0x5a ||
        framebuffer[120 * DM2_VP_WIDTH + 10] != 3) return 0;

    /* Missing mask must block before consuming either random draw. */
    entries[2].cls4 = 0x7f;
    memset(framebuffer, 0x5a, sizeof(framebuffer));
    dm2_v1_viewport_init(&viewport, framebuffer, DM2_VP_WIDTH);
    dm2_v1_viewport_set_source_materials_required(&viewport, 1);
    dm2_v1_viewport_set_gdat_scene_control(&viewport, 1, 1, 0x54454c50u,
        0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u);
    dm2_v1_viewport_set_asset_loader(&viewport, &loader);
    viewport.squares[DM2_SQ_D1R].square_type = DM2_SQUARE_TELEPORTER;
    expected_seed = viewport.random_seed;
    dm2_v1_render_teleporter_fields(&viewport);
    return viewport.asset_teleporter_drawn_count == 0 &&
        viewport.random_seed == expected_seed &&
        (viewport.blocked_material_mask & DM2_V1_VIEWPORT_BLOCKED_MATERIAL_TELEPORTER) &&
        framebuffer[10 * DM2_VP_WIDTH + 10] == 0x5a;
}

/* Native Towns stair rows use the front/side GRAPHICSSET tables.
 * Synthetic IMG6 and RAW4 data exercise the production raster function. */
static int test_towns_stair_rows(void)
{
    /* skguivwp.cpp:468-570, dm2data.cpp table1d6f5c/9c/fdc/fee. */
    static const struct { uint8_t cell, tile, field; uint16_t rect; } cases[] = {
        { 3, 0x60, 0x4f, 0x336 }, { 3, 0x64, 0x3b, 0x329 },
        { 4, 0x60, 0x50, 0x335 }, { 6, 0x64, 0x3e, 0x326 },
        { 11, 0x60, 0x55, 0x330 }, { 14, 0x60, 0x58, 0x320 },
        { 15, 0x64, 0x45, 0x321 },
        { 1, 0x68, 0xcd, 0x340 }, { 2, 0x68, 0xce, 0x341 },
        { 4, 0x68, 0xcf, 0x33e }, { 5, 0x68, 0xd0, 0x33f },
        { 7, 0x68, 0xd1, 0x33a }, { 8, 0x6c, 0xcc, 0x33b }
    };
    uint8_t bytes[544] = {0};
    uint8_t framebuffer[DM2_VP_WIDTH * DM2_VP_HEIGHT];
    uint32_t offsets[] = {0, 16}, sizes[] = {16, 528};
    DM2_V1_GdatEntry entries[] = {
        { DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 0, DM2_GDAT_ENTRY_TYPE_RAW4, 0, 0, 0, 0 },
        { DM2_GDAT_CATEGORY_GRAPHICSSET, 1, DM2_GDAT_ENTRY_TYPE_IMAGE, 0, 0, 0, 1 },
        /* Header x of -32 takes the picture offset from this row: 0,0. */
        { DM2_GDAT_CATEGORY_GRAPHICSSET, 1, DM2_GDAT_ENTRY_TYPE_IMAGE_OFFSET, 0, 0, 0, 0 }
    };
    DM2_V1_AssetLoader loader;
    DM2_V1_ViewportState viewport;
    memset(&loader, 0, sizeof(loader));
    loader.data = bytes; loader.data_size = sizeof(bytes);
    loader.loaded = 1; loader.gdat_version = 4;
    loader.raw_data_count = 2; loader.raw_offsets = offsets;
    loader.raw_sizes = sizes; loader.entries = entries; loader.entry_count = 3;
    bytes[0] = 0x0d; bytes[1] = 0xfc; bytes[2] = 1;
    bytes[12] = 10; bytes[14] = 10;
    bytes[16] = 16; bytes[17] = 0x80; bytes[18] = 16; bytes[19] = 0x80;
    memset(bytes + 24, 0x12, 256);
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        DM2_V1_InterfaceRect rect;
        int16_t sx, sy;
        bytes[4] = bytes[6] = (uint8_t)cases[i].rect;
        bytes[5] = bytes[7] = (uint8_t)(cases[i].rect >> 8);
        /* RAW4 stores the rectangle ID twice, followed by mode and anchor. */
        bytes[8] = 1;
        entries[1].cls4 = entries[2].cls4 = cases[i].field;
        if (!dm2_v1_boot_query_blit_rect_from_loader(&loader, cases[i].rect,
                16, 16, &rect, &sx, &sy)) return 0;
        memset(framebuffer, 0x5a, sizeof(framebuffer));
        dm2_v1_viewport_init(&viewport, framebuffer, DM2_VP_WIDTH);
        dm2_v1_viewport_set_source_materials_required(&viewport, 1);
        dm2_v1_viewport_set_gdat_scene_control(&viewport, 1, 1, 1u,
            2u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u);
        dm2_v1_viewport_set_asset_loader(&viewport, &loader);
        viewport.party_dir = 1;
        DM2_ViewSquare *square = NULL;
        for (int j = 0; j < DM2_SQ_COUNT; ++j)
            if (dm2_v1_viewport_skproject_cell_for_square(j) == cases[i].cell)
                square = &viewport.squares[j];
        if (cases[i].cell == 14) square = &viewport.outer_wall_ornament_squares[2];
        if (cases[i].cell == 15) square = &viewport.outer_wall_ornament_squares[4];
        if (!square) return 0;
        square->towns_stair_source_bound = 1;
        square->g1_terrain_source_tile = cases[i].tile;
        if (dm2_v1_render_towns_stair(&viewport, cases[i].cell) != 1 ||
            framebuffer[rect.y * DM2_VP_WIDTH + rect.x] != 0x5a ||
            framebuffer[rect.y * DM2_VP_WIDTH + rect.x + 1] != 1)
            return 0;
        /* The normal indoor painter must reach the same source pass. */
        memset(framebuffer, 0x5a, sizeof(framebuffer));
        dm2_v1_render_indoor_items_and_creatures(&viewport);
        if (framebuffer[rect.y * DM2_VP_WIDTH + rect.x] != 0x5a ||
            framebuffer[rect.y * DM2_VP_WIDTH + rect.x + 1] != 1)
            return 0;
        viewport.squares[DM2_SQ_D0C].flags = DM2_SQF_HAS_DOOR;
        if (dm2_v1_render_towns_stair(&viewport, cases[i].cell) != -1) return 0;
        viewport.squares[DM2_SQ_D0C].flags = 0;
        viewport.blocked_material_mask = 0;
        entries[1].cls4 = 0xff;
        if (dm2_v1_render_towns_stair(&viewport, cases[i].cell) != -1 ||
            !(viewport.blocked_material_mask & DM2_V1_VIEWPORT_BLOCKED_MATERIAL_STAIRS))
            return 0;
    }
    return 1;
}

/* A missing f5c front image selects f7c with horizontal blitmode 1.
 * Both fields point to the same synthetic asymmetric image so the direct
 * and fallback raster can be compared pixel for pixel. */
static int test_stair_front_fallback(void)
{
    uint8_t bytes[544] = {0};
    uint8_t direct[DM2_VP_WIDTH * DM2_VP_HEIGHT];
    uint8_t mirrored[DM2_VP_WIDTH * DM2_VP_HEIGHT];
    uint32_t offsets[] = {0, 16}, sizes[] = {16, 528};
    DM2_V1_GdatEntry entries[] = {
        { DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 0, DM2_GDAT_ENTRY_TYPE_RAW4, 0, 0, 0, 0 },
        { DM2_GDAT_CATEGORY_GRAPHICSSET, 1, DM2_GDAT_ENTRY_TYPE_IMAGE, 0x51, 0, 0, 1 },
        { DM2_GDAT_CATEGORY_GRAPHICSSET, 1, DM2_GDAT_ENTRY_TYPE_IMAGE, 0x50, 0, 0, 1 },
        { DM2_GDAT_CATEGORY_GRAPHICSSET, 1, DM2_GDAT_ENTRY_TYPE_IMAGE_OFFSET, 0x51, 0, 0, 0 },
        { DM2_GDAT_CATEGORY_GRAPHICSSET, 1, DM2_GDAT_ENTRY_TYPE_IMAGE_OFFSET, 0x50, 0, 0, 0 }
    };
    DM2_V1_AssetLoader loader = {0};
    DM2_V1_ViewportState viewport;
    DM2_V1_InterfaceRect rect;
    int16_t sx, sy;
    DM2_ViewSquare *square = NULL;
    bytes[0] = 0x0d; bytes[1] = 0xfc; bytes[2] = 1;
    bytes[4] = bytes[6] = 0x37; bytes[5] = bytes[7] = 3;
    bytes[8] = 1; bytes[12] = 10; bytes[14] = 10;
    bytes[16] = 16; bytes[17] = 0x80; bytes[18] = 16; bytes[19] = 0x80;
    memset(bytes + 24, 0x12, 256);
    loader.data = bytes; loader.data_size = sizeof(bytes);
    loader.loaded = 1; loader.gdat_version = 4;
    loader.raw_data_count = 2; loader.raw_offsets = offsets;
    loader.raw_sizes = sizes; loader.entries = entries; loader.entry_count = 5;
    if (!dm2_v1_boot_query_blit_rect_from_loader(&loader, 0x337, 16, 16,
                                                  &rect, &sx, &sy) ||
        sx != 0 || sy != 0 || rect.w != 16 || rect.h != 16) return 0;
    memset(direct, 0x5a, sizeof(direct));
    dm2_v1_viewport_init(&viewport, direct, DM2_VP_WIDTH);
    dm2_v1_viewport_set_source_materials_required(&viewport, 1);
    dm2_v1_viewport_set_gdat_scene_control(&viewport, 1, 1, 1u,
        0xffu, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u);
    dm2_v1_viewport_set_asset_loader(&viewport, &loader);
    viewport.party_dir = 1;
    for (int i = 0; i < DM2_SQ_COUNT; ++i)
        if (dm2_v1_viewport_skproject_cell_for_square(i) == 5)
            square = &viewport.squares[i];
    if (!square) return 0;
    square->towns_stair_source_bound = 1;
    square->g1_terrain_source_tile = 0x60;
    if (dm2_v1_render_towns_stair(&viewport, 5) != 1) return 0;
    memset(mirrored, 0x5a, sizeof(mirrored));
    viewport.framebuffer = mirrored;
    entries[1].cls4 = 0xfe; /* Direct f5c field is absent. */
    if (dm2_v1_render_towns_stair(&viewport, 5) != 1) return 0;
    int first = rect.y * DM2_VP_WIDTH + rect.x;
    if (direct[first] == direct[first + 15]) return 0;
    for (int y = 0; y < rect.h; ++y)
        for (int x = 0; x < rect.w; ++x)
            if (mirrored[first + y * DM2_VP_WIDTH + x] !=
                direct[first + y * DM2_VP_WIDTH + rect.w - 1 - x]) return 0;
    entries[2].cls4 = 0xfd; /* Neither source image exists. */
    return dm2_v1_render_towns_stair(&viewport, 5) == -1 &&
        (viewport.blocked_material_mask & DM2_V1_VIEWPORT_BLOCKED_MATERIAL_STAIRS);
}

/* DRAW_PIT_TILE selects ca0/cb0 from the summarized tile bit, and
 * suppresses the nonzero branch at cells 11 and above. Exercise the painter. */
static int test_pit_source_dispatch(void)
{
    uint8_t bytes[544] = {0};
    uint8_t framebuffer[DM2_VP_WIDTH * DM2_VP_HEIGHT];
    uint32_t offsets[] = {0, 16}, sizes[] = {16, 528};
    DM2_V1_GdatEntry entries[] = {
        { DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 0, DM2_GDAT_ENTRY_TYPE_RAW4, 0, 0, 0, 0 },
        { DM2_GDAT_CATEGORY_GRAPHICSSET, 1, DM2_GDAT_ENTRY_TYPE_IMAGE, 0, 0, 0, 1 },
        /* Header x of -32 takes the picture offset from this row: 0,0. */
        { DM2_GDAT_CATEGORY_GRAPHICSSET, 1, DM2_GDAT_ENTRY_TYPE_IMAGE_OFFSET, 0, 0, 0, 0 }
    };
    DM2_V1_AssetLoader loader;
    DM2_V1_ViewportState viewport;
    static const struct {
        int cell; uint8_t tile; uint16_t rect; uint8_t field; int draws;
    } cases[] = {
        { 2, 0x4c, 0x35f, 0x83, 1 }, { 2, 0x48, 0x35f, 0x6c, 1 },
        { 3, 0x4c, 0x35b, 0x85, 1 }, { 3, 0x48, 0x35b, 0x6e, 1 },
        { 6, 0x4c, 0x358, 0x88, 1 }, { 6, 0x48, 0x358, 0x71, 1 },
        { 11, 0x48, 0x355, 0x76, 1 }, { 11, 0x4c, 0x355, 0x76, 0 },
        { 14, 0x48, 0x352, 0x79, 1 }, { 14, 0x4c, 0x352, 0x79, 0 }
    };
    memset(&loader, 0, sizeof(loader));
    loader.data = bytes; loader.data_size = sizeof(bytes);
    loader.loaded = 1; loader.gdat_version = 4;
    loader.raw_data_count = 2; loader.raw_offsets = offsets;
    loader.raw_sizes = sizes; loader.entries = entries; loader.entry_count = 3;
    bytes[0] = 0x0d; bytes[1] = 0xfc; bytes[2] = 1;
    bytes[8] = 1; bytes[12] = 10; bytes[14] = 10;
    bytes[16] = 16; bytes[17] = 0x80; bytes[18] = 16; bytes[19] = 0x80;
    memset(bytes + 24, 0x11, 256);
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        DM2_V1_InterfaceRect rect;
        int16_t sx, sy;
        DM2_ViewSquare *square = NULL;
        int admitted = cases[i].cell < 11 || !(cases[i].tile & 4u);
        bytes[4] = bytes[6] = (uint8_t)cases[i].rect;
        bytes[5] = bytes[7] = (uint8_t)(cases[i].rect >> 8);
        entries[1].cls4 = entries[2].cls4 = cases[i].field;
        if (!dm2_v1_boot_query_blit_rect_from_loader(&loader, cases[i].rect,
                16, 16, &rect, &sx, &sy)) return 0;
        memset(framebuffer, 0x5a, sizeof(framebuffer));
        dm2_v1_viewport_init(&viewport, framebuffer, DM2_VP_WIDTH);
        dm2_v1_viewport_set_source_materials_required(&viewport, 1);
        dm2_v1_viewport_set_gdat_scene_control(&viewport, 1, 1, 1u,
            2u, 2u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u);
        dm2_v1_viewport_set_asset_loader(&viewport, &loader);
        for (int j = 0; j < DM2_SQ_COUNT; ++j)
            if (dm2_v1_viewport_skproject_cell_for_square(j) == cases[i].cell)
                square = &viewport.squares[j];
        if (cases[i].cell == 14) square = &viewport.outer_wall_ornament_squares[2];
        if (!square) return 0;
        square->square_type = DM2_SQUARE_PIT;
        square->g1_terrain_source_tile = cases[i].tile;
        dm2_v1_render_indoor_items_and_creatures(&viewport);
        if (viewport.blocked_material_mask & DM2_V1_VIEWPORT_BLOCKED_MATERIAL_PIT)
            return 0;
        /* GRAPHICSSET/0x64 is the alpha index; c90 is the blit mode. */
        if (framebuffer[rect.y * DM2_VP_WIDTH + rect.x + 1] !=
            (cases[i].draws ? 1 : 0x5a)) return 0;
        if (i == 0) {
            /* Cell 2 uses BLITMODE1. Distinct nibble endpoints prove the
             * horizontal mirror and the scene key independently. */
            for (int row = 0; row < 16; ++row) {
                bytes[24 + row * 16] = 0x21;
                bytes[24 + row * 16 + 7] = 0x43;
            }
            memset(framebuffer, 0x5a, sizeof(framebuffer));
            dm2_v1_render_indoor_items_and_creatures(&viewport);
            if (sx != 0 || rect.w != 16 ||
                framebuffer[rect.y * DM2_VP_WIDTH + rect.x] != 4 ||
                framebuffer[rect.y * DM2_VP_WIDTH + rect.x + 14] != 0x5a ||
                framebuffer[rect.y * DM2_VP_WIDTH + rect.x + 15] != 1) return 0;
            memset(bytes + 24, 0x11, 256);
            memset(framebuffer, 0x5a, sizeof(framebuffer));
        }
        memset(framebuffer, 0x5a, sizeof(framebuffer));
        viewport.squares[DM2_SQ_D0C].flags = DM2_SQF_HAS_DOOR;
        dm2_v1_render_indoor_items_and_creatures(&viewport);
        if (((viewport.blocked_material_mask & DM2_V1_VIEWPORT_BLOCKED_MATERIAL_PIT) != 0) != admitted ||
            framebuffer[rect.y * DM2_VP_WIDTH + rect.x + 1] != 0x5a) return 0;
        viewport.squares[DM2_SQ_D0C].flags = 0;
        viewport.blocked_material_mask = 0;
        entries[1].cls4 = 0xff;
        dm2_v1_render_indoor_items_and_creatures(&viewport);
        if (((viewport.blocked_material_mask & DM2_V1_VIEWPORT_BLOCKED_MATERIAL_PIT) != 0) != admitted ||
            framebuffer[rect.y * DM2_VP_WIDTH + rect.x + 1] != 0x5a) return 0;
        viewport.blocked_material_mask = 0;
        square->square_type = DM2_SQUARE_FLOOR;
        dm2_v1_render_indoor_items_and_creatures(&viewport);
        if (viewport.blocked_material_mask & DM2_V1_VIEWPORT_BLOCKED_MATERIAL_PIT)
            return 0;
    }
    return 1;
}

static int test_player_tile_stair_source_dispatch(void)
{
    uint8_t bytes[1080] = {0};
    uint8_t framebuffer[DM2_VP_WIDTH * DM2_VP_HEIGHT];
    uint32_t offsets[] = {0, 24, 552}, sizes[] = {24, 528, 528};
    DM2_V1_GdatEntry entries[] = {
        { DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 0, DM2_GDAT_ENTRY_TYPE_RAW4, 0, 0, 0, 0 },
        { DM2_GDAT_CATEGORY_GRAPHICSSET, 1, DM2_GDAT_ENTRY_TYPE_IMAGE, 0, 0, 0, 1 },
        { DM2_GDAT_CATEGORY_GRAPHICSSET, 1, DM2_GDAT_ENTRY_TYPE_IMAGE, 0, 0, 0, 2 },
        { DM2_GDAT_CATEGORY_GRAPHICSSET, 1, DM2_GDAT_ENTRY_TYPE_IMAGE_OFFSET, 0, 0, 0, 0 },
        { DM2_GDAT_CATEGORY_GRAPHICSSET, 1, DM2_GDAT_ENTRY_TYPE_IMAGE_OFFSET, 0, 0, 0, 0 }
    };
    DM2_V1_AssetLoader loader;
    DM2_V1_ViewportState viewport;
    DM2_V1_InterfaceRect rect;
    int16_t sx, sy;
    static const struct {
        uint8_t tile, direction, draws;
        uint16_t rect;
        uint8_t first, second;
    } cases[] = {
        { 0x60, 1, 1, 0x338, 0x4d, 0x4e },
        { 0x64, 1, 1, 0x32b, 0x39, 0x3a },
        { 0x68, 0, 1, 0x338, 0x4d, 0x4e },
        { 0x6c, 1, 0, 0x32b, 0x39, 0x3a }
    };
    memset(&loader, 0, sizeof(loader));
    loader.data = bytes; loader.data_size = sizeof(bytes);
    loader.loaded = 1; loader.gdat_version = 4;
    loader.raw_data_count = 3; loader.raw_offsets = offsets;
    loader.raw_sizes = sizes; loader.entries = entries; loader.entry_count = 5;
    bytes[0] = 0x0d; bytes[1] = 0xfc; bytes[2] = 1;
    bytes[8] = bytes[16] = 1;
    bytes[12] = bytes[14] = bytes[20] = bytes[22] = 10;
    for (int i = 1; i <= 2; ++i) {
        uint8_t *image = bytes + offsets[i];
        image[0] = 16; image[1] = 0x80; image[2] = 16; image[3] = 0x80;
        memset(image + 8, i == 1 ? 0x11 : 0x33, 256);
        if (i == 2) image[8] = 0x23;
    }
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        uint16_t id = cases[i].rect;
        bytes[4] = (uint8_t)id; bytes[5] = (uint8_t)(id >> 8);
        bytes[6] = (uint8_t)(id + 1); bytes[7] = (uint8_t)(id >> 8);
        entries[1].cls4 = entries[3].cls4 = cases[i].first;
        entries[2].cls4 = entries[4].cls4 = cases[i].second;
        if (!dm2_v1_boot_query_blit_rect_from_loader(&loader, id, 16, 16,
                &rect, &sx, &sy)) return 0;
        memset(framebuffer, 0x5a, sizeof(framebuffer));
        dm2_v1_viewport_init(&viewport, framebuffer, DM2_VP_WIDTH);
        dm2_v1_viewport_set_source_materials_required(&viewport, 1);
        dm2_v1_viewport_set_gdat_scene_control(&viewport, 1, 1, 1u,
            2u, 2u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u);
        dm2_v1_viewport_set_asset_loader(&viewport, &loader);
        viewport.party_dir = cases[i].direction;
        viewport.squares[DM2_SQ_D0C].square_type = DM2_SQUARE_STAIRS_UP;
        viewport.squares[DM2_SQ_D0C].towns_stair_source_bound = 1;
        viewport.squares[DM2_SQ_D0C].g1_terrain_source_tile = cases[i].tile;
        dm2_v1_render_indoor_items_and_creatures(&viewport);
        if (viewport.blocked_material_mask & DM2_V1_VIEWPORT_BLOCKED_MATERIAL_STAIRS)
            return 0;
        if (framebuffer[rect.y * DM2_VP_WIDTH + rect.x] != (cases[i].draws ? 3 : 0x5a) ||
            framebuffer[rect.y * DM2_VP_WIDTH + rect.x + 1] != (cases[i].draws ? 1 : 0x5a))
            return 0;
        if (cases[i].draws) {
            memset(framebuffer, 0x5a, sizeof(framebuffer));
            entries[2].cls4 = 0xff;
            dm2_v1_render_indoor_items_and_creatures(&viewport);
            if (!(viewport.blocked_material_mask & DM2_V1_VIEWPORT_BLOCKED_MATERIAL_STAIRS) ||
                framebuffer[rect.y * DM2_VP_WIDTH + rect.x] != 0x5a) return 0;
        }
    }
    return 1;
}

static int test_player_tile_pit_source_dispatch(void)
{
    uint8_t bytes[544] = {0};
    uint8_t framebuffer[DM2_VP_WIDTH * DM2_VP_HEIGHT];
    uint32_t offsets[] = {0, 16}, sizes[] = {16, 528};
    DM2_V1_GdatEntry entries[] = {
        { DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 0, DM2_GDAT_ENTRY_TYPE_RAW4, 0, 0, 0, 0 },
        { DM2_GDAT_CATEGORY_GRAPHICSSET, 1, DM2_GDAT_ENTRY_TYPE_IMAGE, 0, 0, 0, 1 },
        { DM2_GDAT_CATEGORY_GRAPHICSSET, 1, DM2_GDAT_ENTRY_TYPE_IMAGE_OFFSET, 0, 0, 0, 0 }
    };
    DM2_V1_AssetLoader loader;
    DM2_V1_ViewportState viewport;
    DM2_V1_InterfaceRect rect;
    int16_t sx, sy;
    static const struct {
        uint8_t tile, flags, direction, tick, flip, field;
    } cases[] = {
        { 0x48, 0, 1, 0, 0, 0x6b },
        { 0x4c, 0x40, 1, 0, 1, 0x82 },
        { 0x48, 8, 1, 0, 1, 0x6b },
        { 0x48, 0x18, 0, 3, 0, 0x6b },
        { 0x4c, 0x18, 0, 4, 1, 0x82 }
    };
    memset(&loader, 0, sizeof(loader));
    loader.data = bytes; loader.data_size = sizeof(bytes);
    loader.loaded = 1; loader.gdat_version = 4;
    loader.raw_data_count = 2; loader.raw_offsets = offsets;
    loader.raw_sizes = sizes; loader.entries = entries; loader.entry_count = 3;
    bytes[0] = 0x0d; bytes[1] = 0xfc; bytes[2] = 1;
    bytes[4] = bytes[6] = 0x5e; bytes[5] = bytes[7] = 3;
    bytes[8] = 1; bytes[12] = 10; bytes[14] = 10;
    bytes[16] = 16; bytes[17] = 0x80; bytes[18] = 16; bytes[19] = 0x80;
    memset(bytes + 24, 0x11, 256);
    for (int row = 0; row < 16; ++row) {
        bytes[24 + row * 16] = 0x21;
        bytes[24 + row * 16 + 7] = 0x43;
    }
    if (!dm2_v1_boot_query_blit_rect_from_loader(&loader, 0x35e,
            16, 16, &rect, &sx, &sy) || sx != 0 || rect.w != 16) return 0;
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        entries[1].cls4 = entries[2].cls4 = cases[i].field;
        memset(framebuffer, 0x5a, sizeof(framebuffer));
        dm2_v1_viewport_init(&viewport, framebuffer, DM2_VP_WIDTH);
        dm2_v1_viewport_set_source_materials_required(&viewport, 1);
        dm2_v1_viewport_set_gdat_scene_control(&viewport, 1, 1, 1u,
            2u, 2u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u);
        dm2_v1_viewport_set_asset_loader(&viewport, &loader);
        viewport.gdat_scene_flags = cases[i].flags;
        viewport.party_dir = cases[i].direction;
        viewport.tick_count = cases[i].tick;
        viewport.squares[DM2_SQ_D0C].square_type = DM2_SQUARE_PIT;
        viewport.squares[DM2_SQ_D0C].g1_terrain_source_tile = cases[i].tile;
        dm2_v1_render_indoor_items_and_creatures(&viewport);
        if (viewport.blocked_material_mask & DM2_V1_VIEWPORT_BLOCKED_MATERIAL_PIT)
            return 0;
        if (framebuffer[rect.y * DM2_VP_WIDTH + rect.x] != (cases[i].flip ? 4 : 1) ||
            framebuffer[rect.y * DM2_VP_WIDTH + rect.x + 15] != (cases[i].flip ? 1 : 4) ||
            framebuffer[rect.y * DM2_VP_WIDTH + rect.x + (cases[i].flip ? 14 : 1)] != 0x5a)
            return 0;
    }
    return 1;
}

static int test_pit_roof_source_dispatch(void)
{
    /* LOCATE_OTHER_LEVEL resolves the previous level before testing its
     * tile. An overlapping non-pit must not be bypassed for a later pit. */
    DM2_V1_SkprojectMapDescriptor maps[3] = {
        { 0, 3, 10, 10, 9, 9, 1, 0 },
        { 1, 2, 11, 12, 9, 9, 2, 0 },
        { 2, 2, 11, 12, 9, 9, 2, 0 }
    };
    static const uint16_t rects[9] = {
        0x367, 0x366, 0x368, 0x364, 0x363, 0x365, 0x361, 0x360, 0x362
    };
    static const uint8_t fields[9] = {
        0x99, 0x9a, 0x9a, 0x9c, 0x9d, 0x9d, 0x9f, 0xa0, 0xa0
    };
    static const uint8_t modes[9] = { 0, 0, 1, 0, 0, 1, 0, 0, 1 };
    uint8_t bytes[280] = {0}, framebuffer[DM2_VP_WIDTH * DM2_VP_HEIGHT];
    uint32_t offsets[] = {0, 16}, sizes[] = {16, 264};
    DM2_V1_GdatEntry entries[] = {
        { DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 0, DM2_GDAT_ENTRY_TYPE_RAW4, 0, 0, 0, 0 },
        { DM2_GDAT_CATEGORY_GRAPHICSSET, 1, DM2_GDAT_ENTRY_TYPE_IMAGE, 0, 0, 0, 1 },
        { DM2_GDAT_CATEGORY_GRAPHICSSET, 1, DM2_GDAT_ENTRY_TYPE_IMAGE_OFFSET, 0, 0, 0, 0 }
    };
    DM2_V1_AssetLoader loader;
    DM2_V1_ViewportState viewport;
    int16_t x = 4, y = 5;
    if (dm2_v1_skproject_locate_pit_roof(maps, 3, 0, &x, &y) != 1 ||
        x != 3 || y != 3) return 0;
    maps[1].tile_type_at_local = 1;
    x = 4; y = 5;
    if (dm2_v1_skproject_locate_pit_roof(maps, 3, 0, &x, &y) != -1) return 0;
    maps[1].tile_type_at_local = 5;
    maps[1].teleporter_record_active = 1;
    x = 4; y = 5;
    if (dm2_v1_skproject_locate_pit_roof(maps, 3, 0, &x, &y) != 2 ||
        x != 3 || y != 3) return 0;
    x = 0; y = 0;
    if (dm2_v1_skproject_locate_pit_roof(maps, 3, 1, &x, &y) != -1) return 0;

    memset(&loader, 0, sizeof(loader));
    loader.data = bytes; loader.data_size = sizeof(bytes);
    loader.loaded = 1; loader.gdat_version = 4;
    loader.raw_data_count = 2; loader.raw_offsets = offsets;
    loader.raw_sizes = sizes; loader.entries = entries; loader.entry_count = 3;
    bytes[0] = 0x0d; bytes[1] = 0xfc; bytes[2] = 1; bytes[8] = 1;
    bytes[12] = 10; bytes[14] = 10;
    bytes[16] = 16; bytes[17] = 0x80; bytes[18] = 16; bytes[19] = 0x80;
    memset(bytes + 24, 0x11, 256);
    for (int row = 0; row < 16; ++row) {
        bytes[24 + row * 16] = 0x21;
        bytes[24 + row * 16 + 7] = 0x43;
    }
    for (int cell = 0; cell < 9; ++cell) {
        DM2_V1_InterfaceRect rect;
        int16_t sx, sy;
        bytes[4] = bytes[6] = (uint8_t)rects[cell];
        bytes[5] = bytes[7] = (uint8_t)(rects[cell] >> 8);
        entries[1].cls4 = entries[2].cls4 = fields[cell];
        if (!dm2_v1_boot_query_blit_rect_from_loader(&loader, rects[cell],
                16, 16, &rect, &sx, &sy) || sx != 0 || rect.w != 16) return 0;
        memset(framebuffer, 0x5a, sizeof(framebuffer));
        dm2_v1_viewport_init(&viewport, framebuffer, DM2_VP_WIDTH);
        dm2_v1_viewport_set_source_materials_required(&viewport, 1);
        dm2_v1_viewport_set_gdat_scene_control(&viewport, 1, 1, 1u,
            2u, 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u);
        dm2_v1_viewport_set_asset_loader(&viewport, &loader);
        viewport.g1_pit_roof_mask = (uint16_t)(1u << cell);
        dm2_v1_render_indoor_items_and_creatures(&viewport);
        if (viewport.g1_pit_roof_drawn_mask != (1u << cell) ||
            (viewport.blocked_material_mask & DM2_V1_VIEWPORT_BLOCKED_MATERIAL_PIT) ||
            framebuffer[rect.y * DM2_VP_WIDTH + rect.x] != (modes[cell] ? 4 : 1) ||
            framebuffer[rect.y * DM2_VP_WIDTH + rect.x + (modes[cell] ? 14 : 1)] != 0x5a)
            return 0;
        if (cell == 2) {
            memset(framebuffer, 0x5a, sizeof(framebuffer));
            viewport.squares[DM2_SQ_D0C].flags = DM2_SQF_HAS_DOOR;
            dm2_v1_render_indoor_items_and_creatures(&viewport);
            if (viewport.g1_pit_roof_drawn_mask ||
                !(viewport.blocked_material_mask & DM2_V1_VIEWPORT_BLOCKED_MATERIAL_PIT) ||
                framebuffer[rect.y * DM2_VP_WIDTH + rect.x] != 0x5a) return 0;
        }
    }
    return 1;
}

int main(void)
{
    uint8_t framebuffer[DM2_VP_WIDTH * DM2_VP_HEIGHT];
    DM2_V1_ViewportState viewport;

    memset(framebuffer, 0, sizeof(framebuffer));
    dm2_v1_viewport_init(&viewport, framebuffer, DM2_VP_WIDTH);
    dm2_v1_viewport_set_source_materials_required(&viewport, 1);
    dm2_v1_viewport_set_asset_provider(&viewport, fetch_asset, NULL);
    dm2_v1_viewport_set_asset_palette_provider(&viewport, fetch_palette, NULL);
    viewport.squares[DM2_SQ_D1C].square_type = DM2_SQUARE_TELEPORTER;
    viewport.tick_count = 1;
    withhold_material = 0;
    dm2_v1_render_teleporter_fields(&viewport);
    if (viewport.asset_teleporter_drawn_count != 1 ||
        viewport.gdat_local_palette_consumed_count == 0 ||
        framebuffer[78 * DM2_VP_WIDTH + 74] != 0x32u) {
        fputs("FAIL: teleporter did not consume its tick-selected local-palette GDAT frame\n", stderr);
        return 1;
    }

    memset(framebuffer, 0x5a, sizeof(framebuffer));
    dm2_v1_viewport_init(&viewport, framebuffer, DM2_VP_WIDTH);
    dm2_v1_viewport_set_source_materials_required(&viewport, 1);
    dm2_v1_viewport_set_asset_provider(&viewport, fetch_asset, NULL);
    dm2_v1_viewport_set_asset_palette_provider(&viewport, fetch_palette, NULL);
    viewport.squares[DM2_SQ_D1C].square_type = DM2_SQUARE_TELEPORTER;
    withhold_material = 1;
    dm2_v1_render_teleporter_fields(&viewport);
    if (viewport.asset_teleporter_drawn_count != 0 ||
        framebuffer[78 * DM2_VP_WIDTH + 74] != 0x5au ||
        (viewport.blocked_material_mask &
         DM2_V1_VIEWPORT_BLOCKED_MATERIAL_TELEPORTER) == 0u) {
        fputs("FAIL: missing teleporter material produced a visual fallback\n", stderr);
        return 1;
    }

    /* The source path must not use the legacy map chip when its
     * RAW4/GDAT profile is absent. */
    memset(framebuffer, 0x5a, sizeof(framebuffer));
    dm2_v1_viewport_init(&viewport, framebuffer, DM2_VP_WIDTH);
    dm2_v1_viewport_set_source_materials_required(&viewport, 1);
    dm2_v1_viewport_set_gdat_scene_control(
        &viewport, 1, 1, 0x54454c50u,
        0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u);
    dm2_v1_viewport_set_asset_provider(&viewport, fetch_asset, NULL);
    dm2_v1_viewport_set_asset_palette_provider(&viewport, fetch_palette, NULL);
    viewport.squares[DM2_SQ_D1C].square_type = DM2_SQUARE_TELEPORTER;
    withhold_material = 0;
    dm2_v1_render_teleporter_fields(&viewport);
    if (viewport.asset_teleporter_drawn_count != 0 ||
        framebuffer[78 * DM2_VP_WIDTH + 74] != 0x5au ||
        (viewport.blocked_material_mask &
         DM2_V1_VIEWPORT_BLOCKED_MATERIAL_TELEPORTER) == 0u) {
        fputs("FAIL: missing source profile accepted a map-chip fallback\n", stderr);
        return 1;
    }

    {
        DM2_V1_TeleporterSource source;
        DM2_V1_InterfaceRect rect = { 10, 10, 4, 2 };
        const uint8_t haze[] = { 1, 2, 3 };
        const uint8_t mask[] = { 1, 0, 0, 1, 0, 1, 0, 0 };
        if (!dm2_v1_viewport_teleporter_source_for_square(DM2_SQ_D0C, &source) ||
            source.rect_id != 0x2be || source.mask_field != -1 ||
            source.width != 224 || source.height != 136 ||
            !dm2_v1_viewport_teleporter_source_for_square(DM2_SQ_D1R, &source) ||
            source.rect_id != 0x2c3 || source.mask_field != 4 ||
            !source.flip_mask || source.width != 60 || source.height != 111) {
            fputs("FAIL: incorrect source teleporter cell geometry\n", stderr);
            return 1;
        }
        memset(framebuffer, 0x5a, sizeof(framebuffer));
        dm2_v1_viewport_init(&viewport, framebuffer, DM2_VP_WIDTH);
        if (dm2_v1_viewport_blit_teleporter_haze(&viewport, &rect,
                haze, 3, 1, mask, 4, 2, 1, 2) != 3 ||
            framebuffer[10 * DM2_VP_WIDTH + 10] != 3 ||
            framebuffer[10 * DM2_VP_WIDTH + 11] != 0x5a ||
            framebuffer[10 * DM2_VP_WIDTH + 13] != 3 ||
            framebuffer[11 * DM2_VP_WIDTH + 12] != 3) {
            fputs("FAIL: masked flipped wrapping teleporter haze\n", stderr);
            return 1;
        }
    }
    if (!test_source_dispatch()) {
        fputs("FAIL: source teleporter dispatch, mask or RNG ownership\n", stderr);
        return 1;
    }
    if (!test_pit_source_dispatch()) {
        fputs("FAIL: native pit source dispatch or material gate\n", stderr);
        return 1;
    }
    if (!test_player_tile_stair_source_dispatch()) {
        fputs("FAIL: player tile stair source dispatch or ordering\n", stderr);
        return 1;
    }
    if (!test_player_tile_pit_source_dispatch()) {
        fputs("FAIL: player tile pit source dispatch or flip\n", stderr);
        return 1;
    }
    if (!test_pit_roof_source_dispatch()) {
        fputs("FAIL: native pit roof source selection or raster\n", stderr);
        return 1;
    }
    if (!test_stair_front_fallback()) {
        fputs("FAIL: stair front source fallback or horizontal mirror\n", stderr);
        return 1;
    }
    if (!test_towns_stair_rows()) {
        fputs("FAIL: Towns stair source rows or material gate\n", stderr);
        return 1;
    }
    puts("PASS: teleporter source geometry, masking and material gate");
    return 0;
}
