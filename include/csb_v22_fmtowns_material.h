#ifndef FIRESTAFF_CSB_V22_FMTOWNS_MATERIAL_H
#define FIRESTAFF_CSB_V22_FMTOWNS_MATERIAL_H

#include "csb_v22_material.h"

#include <stddef.h>
#include <stdint.h>

typedef enum CSB_V22_F31Surface {
    CSB_V22_F31_FLOOR_SET0 = 0,
    CSB_V22_F31_CEILING_SET0 = 1,
    CSB_V22_F31_WALL_D1C_SET0 = 2,
    CSB_V22_F31_DOOR_D1C_SET0 = 3,
    CSB_V22_F31_PIT_VISIBLE_D1C = 4,
    CSB_V22_F31_PIT_INVISIBLE_D1C = 5,
    CSB_V22_F31_TELEPORTER_FIELD = 6,
    CSB_V22_F31_DOOR_DESTROYED_D1C_SET0 = 7,
    CSB_V22_F31_DOOR_D1C_SET1 = 8,
    CSB_V22_F31_DOOR_D1C_SET2 = 9,
    CSB_V22_F31_DOOR_D1C_SET3 = 10,
    CSB_V22_F31_DOOR_DESTROYED_D1C_SET1 = 11,
    CSB_V22_F31_DOOR_DESTROYED_D1C_SET2 = 12,
    CSB_V22_F31_DOOR_DESTROYED_D1C_SET3 = 13,
    CSB_V22_F31_SURFACE_COUNT = 14
} CSB_V22_F31Surface;

/* Read ReDMCSB G8151..G8156 LIGHT rows from a bounded original F31 executable
 * image. F0093's dynamic color-9/10 replacements are caller-owned and are
 * not applied by this base-row helper. */
int csb_v22_fmtowns_base_palette_rgb6(const uint8_t *executable,
                                        size_t executable_size, int light,
                                        uint8_t output[256][3]);

/* Decode selected original F31 GRAPHICS.DAT items into caller-owned linear
 * albedo materials. Source: DEFS.H MEDIA720 indices 78,79,97,55,61,76
 * and D1 door items 248,251,254,257. Destroyed doors reuse the corresponding
 * item before mask item 439 is applied in the atlas builder.
 * IMAGE2.C F0689 through csb_v1_fmtowns_graphics_decode_item. */
int csb_v22_fmtowns_material_from_graphics(
    const uint8_t *graphics, size_t graphics_size, CSB_V22_F31Surface surface,
    const uint8_t palette_rgb6[256][3], CSB_V22_MaterialPixel *output,
    size_t output_count, int *out_width, int *out_height);

#endif
