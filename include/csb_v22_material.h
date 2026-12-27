#ifndef FIRESTAFF_CSB_V22_MATERIAL_H
#define FIRESTAFF_CSB_V22_MATERIAL_H

#include <stddef.h>
#include <stdint.h>

/* A bounded, source-palette material plane for the future CSB 3D renderer.
 * ReDMCSB DUNVIEW.C F0128 draws indexed source bitmaps; this conversion
 * preserves their colors and does not invent surface relief or metallicity. */
typedef struct CSB_V22_MaterialPixel {
    float albedo_linear[3];
    float normal[3];
    float roughness;
    float metallic;
} CSB_V22_MaterialPixel;

int csb_v22_material_from_indexed(const uint8_t *indices,
                                   size_t width, size_t height,
                                   const uint8_t palette_rgb6[256][3],
                                   CSB_V22_MaterialPixel *output,
                                   size_t output_count);

#endif
