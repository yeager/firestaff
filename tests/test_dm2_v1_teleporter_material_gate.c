/* SKProject DRAW_MAP_CHIP teleporter source-material gate. */
#include "dm2_v1_viewport_renderer.h"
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
    puts("PASS: teleporter source geometry, masking and material gate");
    return 0;
}
