#ifndef FIRESTAFF_DM2_V2_WALL_MATERIAL_RGBA_H
#define FIRESTAFF_DM2_V2_WALL_MATERIAL_RGBA_H

#include "dm2_v1_gdat_wall_m11_command.h"
#include <stddef.h>
#include <stdint.h>

/* Owns an expanded accepted V1 wall image. The source crop and RECT_0x2be+
 * cell destination describe a screen-space panel, not a 3D face UV map. */
typedef struct DM2_V2_WallMaterialSnapshot {
    uint8_t *rgba;
    size_t rgba_size;
    uint16_t width, height;
    uint16_t source_x, source_y, source_width, source_height;
    uint16_t destination_x, destination_y, destination_width, destination_height;
    uint8_t skproject_cell, field, mirror_flip, color_key;
    uint32_t decoded_hash, palette_hash, geometry_hash, rgb8_hash;
} DM2_V2_WallMaterialSnapshot;

DM2_V2_WallMaterialSnapshot *dm2_v2_wall_material_snapshot_create(
    const DM2_V1_GdatWallM11Command *command, uint8_t color_key,
    const uint8_t rgb8[256][3]);
void dm2_v2_wall_material_snapshot_free(
    DM2_V2_WallMaterialSnapshot *snapshot);

#endif
