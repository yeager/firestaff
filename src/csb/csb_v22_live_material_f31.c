#include "csb_v22_live_material_f31.h"

#include "csb_v1_boot.h"
#include "csb_v22_fmtowns_material.h"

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
            sizeof(next->albedo_rgba), next->rects)) {
        free(next);
        return 0;
    }
    {
        uint8_t reference_palette[256][3];
        uint8_t *reference_atlas = NULL;
        const uint8_t *detail_source = next->albedo_rgba;
        /* VIDEODRV.C G8151 is the brightest original F31 dungeon row.
         * Use its fixed gradients for the Modern normal/roughness estimate.
         * F0337 changes the active palette with light, which must not change
         * apparent physical surface shape. Loose profiles without an original
         * executable retain the previous active-palette estimate. */
        if (csb_v22_fmtowns_base_palette_rgb6(
                profile->fmtowns_executable_bytes,
                profile->fmtowns_executable_size, 0, reference_palette) &&
            memcmp(palette, reference_palette, 16u * 3u) != 0) {
            CSB_V22_AtlasRect reference_rects[CSB_V22_F31_SURFACE_COUNT];
            reference_atlas = (uint8_t *)malloc(sizeof(next->albedo_rgba));
            if (!reference_atlas || !csb_v22_fmtowns_build_albedo_atlas(
                    graphics, graphics_size, reference_palette,
                    reference_atlas, sizeof(next->albedo_rgba),
                    reference_rects)) {
                free(reference_atlas);
                free(next);
                return 0;
            }
            detail_source = reference_atlas;
        }
        int estimated = csb_v22_fmtowns_estimate_detail_atlas(
            detail_source, sizeof(next->albedo_rgba), next->rects,
            next->detail_rgba, sizeof(next->detail_rgba));
        free(reference_atlas);
        if (!estimated) {
            free(next);
            return 0;
        }
    }
    *output = next;
    return 1;
}

void csb_v22_live_material_free_f31(CSB_V22_LiveMaterialF31 *material)
{
    free(material);
}
