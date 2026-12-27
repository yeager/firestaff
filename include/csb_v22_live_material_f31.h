#ifndef FIRESTAFF_CSB_V22_LIVE_MATERIAL_F31_H
#define FIRESTAFF_CSB_V22_LIVE_MATERIAL_F31_H

#include "csb_v22_fmtowns_atlas.h"

typedef struct CSB_V1_BootProfile CSB_V1_BootProfile;

typedef struct CSB_V22_LiveMaterialF31 {
    uint8_t albedo_rgba[CSB_V22_F31_ATLAS_RGBA_BYTES];
    uint8_t detail_rgba[CSB_V22_F31_ATLAS_RGBA_BYTES];
    CSB_V22_AtlasRect rects[CSB_V22_F31_SURFACE_COUNT];
} CSB_V22_LiveMaterialF31;

/* Build a source-image material set from the current F31 palette registers
 * and the boot profile's already loaded original GRAPHICS.DAT bytes. The
 * caller can swap a new pointer into its render state only after success. */
int csb_v22_live_material_build_f31(
    const CSB_V1_BootProfile *profile,
    const uint8_t active_palette_rgb6[16][3],
    CSB_V22_LiveMaterialF31 **output);

void csb_v22_live_material_free_f31(CSB_V22_LiveMaterialF31 *material);

#endif
