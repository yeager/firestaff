#include "csb_v22_live_material_f31.h"

#include "csb_v1_boot.h"

#include <stdlib.h>
#include <string.h>

int csb_v22_live_material_build_f31(
    const CSB_V1_BootProfile *profile,
    const uint8_t active_palette_rgb6[16][3],
    CSB_V22_LiveMaterialF31 **output)
{
    CSB_V22_LiveMaterialF31 *next;
    uint8_t palette[256][3] = {{0}};
    const uint8_t *graphics;
    size_t graphics_size;
    int color, channel;
    if (!profile || !active_palette_rgb6 || !output) return 0;
    graphics = profile->fmtowns_graphics_bytes
        ? profile->fmtowns_graphics_bytes : profile->media_graphics_bytes;
    graphics_size = profile->fmtowns_graphics_bytes
        ? profile->fmtowns_graphics_size : profile->media_graphics_size;
    if (!graphics) return 0;
    /* ReDMCSB DUNVIEW.C F0093:1996-2035 changes replacement colors 9/10,
     * while dungeon-view light selects a G8151 palette row. M11 retains the
     * resulting active F31 RGB6 registers for this frame; use those rather
     * than the executable's fixed base row. */
    for (color = 0; color < 16; ++color) {
        for (channel = 0; channel < 3; ++channel) {
            if (active_palette_rgb6[color][channel] > 63u) return 0;
            palette[color][channel] = active_palette_rgb6[color][channel];
        }
    }
    next = (CSB_V22_LiveMaterialF31 *)malloc(sizeof(*next));
    if (!next) return 0;
    if (!csb_v22_fmtowns_build_albedo_atlas(
            graphics, graphics_size, palette, next->albedo_rgba,
            sizeof(next->albedo_rgba), next->rects) ||
        !csb_v22_fmtowns_estimate_detail_atlas(
            next->albedo_rgba, sizeof(next->albedo_rgba), next->rects,
            next->detail_rgba, sizeof(next->detail_rgba))) {
        free(next);
        return 0;
    }
    *output = next;
    return 1;
}

void csb_v22_live_material_free_f31(CSB_V22_LiveMaterialF31 *material)
{
    free(material);
}
