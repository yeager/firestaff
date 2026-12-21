/* Source weather pixels require the complete c_weather DistantEnvironment
 * receipt: c_weather.cpp DM2_UPDATE_WEATHER:221-266, c_querydb.cpp
 * DM2_RETRIEVE_ENVIRONMENT_CMD_CD_FW:2144 and DM2_QUERY_TEMP_PICST:2381. */

#include "dm2_v1_viewport_renderer.h"

#include <stdio.h>
#include <string.h>

static int omit_rain;
static int corrupt_rain;

static uint32_t hash_pixels(const uint8_t *pixels, size_t count)
{
    uint32_t hash = 2166136261u;
    size_t i;
    for (i = 0u; i < count; ++i) {
        hash ^= pixels[i];
        hash *= 16777619u;
    }
    return hash;
}

static int fetch_asset(void *user, int gdat_index, const uint8_t **pixels,
                       int *width, int *height, int *stride)
{
    static const uint8_t cloud[2] = { 1, 2 };
    static const uint8_t rain[2] = { 3, 4 };
    static const uint8_t corrupt_rain_pixels[2] = { 3, 5 };
    int graphicsset;
    int field;
    (void)user;
    if (!dm2_v1_viewport_weather_environment_graphic_address(
            gdat_index, &graphicsset, &field) || graphicsset != 3 ||
        (field != DM2_V1_WEATHER_CLOUD_HEAVY_CMD &&
         field != DM2_V1_WEATHER_RAIN_HEAVY_CMD) ||
        (omit_rain && field == DM2_V1_WEATHER_RAIN_HEAVY_CMD)) return -1;
    *pixels = field == DM2_V1_WEATHER_CLOUD_HEAVY_CMD ? cloud :
        (corrupt_rain ? corrupt_rain_pixels : rain);
    *width = 2;
    *height = 1;
    *stride = 2;
    return 0;
}

static int fetch_palette(void *user, int gdat_index, uint8_t palette[16],
                         uint32_t *hash)
{
    int graphicsset;
    int field;
    (void)user;
    if (!dm2_v1_viewport_weather_environment_graphic_address(
            gdat_index, &graphicsset, &field) || graphicsset != 3) return -1;
    memset(palette, 0, 16u);
    palette[1] = 0x41u;
    palette[2] = 0x42u;
    palette[3] = 0x43u;
    palette[4] = 0x44u;
    *hash = field == DM2_V1_WEATHER_CLOUD_HEAVY_CMD ? 0xc10du : 0xa11eu;
    return 0;
}

static void setup_receipt(DM2_V1_WeatherRendererReceipt *receipt)
{
    memset(receipt, 0, sizeof(*receipt));
    receipt->valid = 1;
    receipt->renderer_hash = 0x57454154u;
    receipt->command_count = 2u;
    receipt->draws[0].valid = 1;
    receipt->draws[0].image_field = DM2_V1_WEATHER_CLOUD_HEAVY_CMD;
    receipt->draws[0].source_right = 2;
    receipt->draws[0].source_bottom = 1;
    receipt->draws[0].scale_x = 0x40u;
    receipt->draws[0].scale_y = 0x40u;
    receipt->draws[0].decoded_pixels_hash = hash_pixels(
        (const uint8_t[]){ 1, 2 }, 2u);
    receipt->draws[0].decoded_pixel_count = 2u;
    receipt->draws[0].local_palette_hash = 0xc10du;
    receipt->draws[0].material_hash = 0x6801u;
    receipt->clips[0].valid = 1;
    receipt->clips[0].x = 10;
    receipt->clips[0].y = 30;
    receipt->clips[0].w = 2;
    receipt->clips[0].h = 1;
    receipt->draws[1].valid = 1;
    receipt->draws[1].image_field = DM2_V1_WEATHER_RAIN_HEAVY_CMD;
    receipt->draws[1].source_right = 2;
    receipt->draws[1].source_bottom = 1;
    receipt->draws[1].scale_x = 0x40u;
    receipt->draws[1].scale_y = 0x40u;
    receipt->draws[1].decoded_pixels_hash = hash_pixels(
        (const uint8_t[]){ 3, 4 }, 2u);
    receipt->draws[1].decoded_pixel_count = 2u;
    receipt->draws[1].local_palette_hash = 0xa11eu;
    receipt->draws[1].material_hash = 0x6b01u;
    receipt->clips[1].valid = 1;
    receipt->clips[1].x = 10;
    receipt->clips[1].y = 31;
    receipt->clips[1].w = 2;
    receipt->clips[1].h = 1;
}

int main(void)
{
    uint8_t framebuffer[DM2_VP_WIDTH * DM2_VP_HEIGHT];
    DM2_V1_ViewportState viewport;
    DM2_V1_WeatherRendererReceipt receipt;

    setup_receipt(&receipt);
    memset(framebuffer, 0, sizeof(framebuffer));
    dm2_v1_viewport_init(&viewport, framebuffer, DM2_VP_WIDTH);
    /* Indoor maps also consume authenticated source weather. */
    dm2_v1_viewport_set_outdoor(&viewport, 0);
    dm2_v1_viewport_set_source_materials_required(&viewport, 1);
    dm2_v1_viewport_set_asset_provider(&viewport, fetch_asset, NULL);
    dm2_v1_viewport_set_asset_palette_provider(&viewport, fetch_palette, NULL);
    dm2_v1_viewport_set_gdat_weather_renderer_receipt(&viewport, 3u, &receipt);
    omit_rain = 0;
    corrupt_rain = 0;
    dm2_v1_render_weather_overlay(&viewport);
    if (viewport.asset_weather_drawn_count != 2 ||
        viewport.gdat_weather_renderer_consumed_hash != receipt.renderer_hash ||
        viewport.gdat_weather_renderer_consumed_command_count != 2u ||
        viewport.gdat_scene_weather_consumed_count != 4 ||
        framebuffer[30 * DM2_VP_WIDTH + 10] != 0x41u ||
        framebuffer[30 * DM2_VP_WIDTH + 11] != 0x42u ||
        framebuffer[31 * DM2_VP_WIDTH + 10] != 0x43u ||
        framebuffer[31 * DM2_VP_WIDTH + 11] != 0x44u) {
        fputs("FAIL: complete source weather receipt did not consume GDAT pixels\n", stderr);
        return 1;
    }

    /* ENVIRONMENT_DRAW_DISTANT_ELEMENT forwards movement offsets, 0x40/0x34
     * scale and FW-selected mirroring into DRAW_TEMP_PICST.  Ensure the
     * source receipt is consumed rather than flattened to the old 1:1 path. */
    receipt.draws[0].mirror_flip = 1u;
    receipt.draws[0].draw_offset_x = 3;
    receipt.draws[0].draw_offset_y = 2;
    receipt.draws[0].scale_x = 0x20u;
    receipt.clips[0].w = 4;
    memset(framebuffer, 0, sizeof(framebuffer));
    dm2_v1_viewport_init(&viewport, framebuffer, DM2_VP_WIDTH);
    dm2_v1_viewport_set_outdoor(&viewport, 1);
    dm2_v1_viewport_set_source_materials_required(&viewport, 1);
    dm2_v1_viewport_set_asset_provider(&viewport, fetch_asset, NULL);
    dm2_v1_viewport_set_asset_palette_provider(&viewport, fetch_palette, NULL);
    dm2_v1_viewport_set_gdat_weather_renderer_receipt(&viewport, 3u, &receipt);
    dm2_v1_render_weather_overlay(&viewport);
    if (viewport.asset_weather_drawn_count != 2 ||
        framebuffer[32 * DM2_VP_WIDTH + 13] != 0x42u ||
        framebuffer[32 * DM2_VP_WIDTH + 14] != 0x41u) {
        fputs("FAIL: weather receipt did not consume source transform fields\n", stderr);
        return 1;
    }

    setup_receipt(&receipt);

    memset(framebuffer, 0x5a, sizeof(framebuffer));
    dm2_v1_viewport_init(&viewport, framebuffer, DM2_VP_WIDTH);
    dm2_v1_viewport_set_outdoor(&viewport, 1);
    dm2_v1_viewport_set_source_materials_required(&viewport, 1);
    dm2_v1_viewport_set_asset_provider(&viewport, fetch_asset, NULL);
    dm2_v1_viewport_set_asset_palette_provider(&viewport, fetch_palette, NULL);
    dm2_v1_viewport_set_gdat_weather_renderer_receipt(&viewport, 3u, &receipt);
    omit_rain = 1;
    corrupt_rain = 0;
    dm2_v1_render_weather_overlay(&viewport);
    if (viewport.asset_weather_drawn_count != 0 ||
        viewport.gdat_weather_renderer_consumed_hash != 0u ||
        viewport.gdat_weather_renderer_consumed_command_count != 0u ||
        framebuffer[30 * DM2_VP_WIDTH + 10] != 0x5a ||
        framebuffer[31 * DM2_VP_WIDTH + 10] != 0x5a ||
        (viewport.blocked_material_mask & DM2_V1_VIEWPORT_BLOCKED_MATERIAL_WEATHER) == 0u) {
        fputs("FAIL: incomplete weather receipt leaked a partial source layer\n", stderr);
        return 1;
    }

    setup_receipt(&receipt);
    memset(framebuffer, 0x5a, sizeof(framebuffer));
    dm2_v1_viewport_init(&viewport, framebuffer, DM2_VP_WIDTH);
    dm2_v1_viewport_set_outdoor(&viewport, 1);
    dm2_v1_viewport_set_source_materials_required(&viewport, 1);
    dm2_v1_viewport_set_asset_provider(&viewport, fetch_asset, NULL);
    dm2_v1_viewport_set_asset_palette_provider(&viewport, fetch_palette, NULL);
    dm2_v1_viewport_set_gdat_weather_renderer_receipt(&viewport, 3u, &receipt);
    omit_rain = 0;
    corrupt_rain = 1;
    dm2_v1_render_weather_overlay(&viewport);
    if (viewport.asset_weather_drawn_count != 0 ||
        viewport.gdat_weather_renderer_consumed_hash != 0u ||
        framebuffer[30 * DM2_VP_WIDTH + 10] != 0x5a ||
        framebuffer[31 * DM2_VP_WIDTH + 10] != 0x5a ||
        (viewport.blocked_material_mask & DM2_V1_VIEWPORT_BLOCKED_MATERIAL_WEATHER) == 0u) {
        fputs("FAIL: altered GDAT weather pixels leaked a source layer\n", stderr);
        return 1;
    }

    puts("PASS: source weather receipt atomically owns ENVIRONMENT pixels");
    return 0;
}
