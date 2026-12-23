#ifndef FIRESTAFF_DM2_V2_SCENE_MATERIAL_RGBA_H
#define FIRESTAFF_DM2_V2_SCENE_MATERIAL_RGBA_H

#include "dm2_v1_gdat_scene_m11_command.h"
#include <stddef.h>
#include <stdint.h>

/* A read-only expansion of one admitted V1 floor or ceiling command.
 * Pixel indices are resolved through the command's lit map when present;
 * otherwise its IMG3 local palette is used, as in the V1 plane blit. */
typedef struct DM2_V2_SceneMaterialSnapshot {
    uint8_t *rgba;
    size_t rgba_size;
    uint16_t width, height;
    uint8_t field;
    uint32_t decoded_hash, palette_hash, geometry_hash;
    uint32_t lit_palette256_hash, rgb8_hash;
} DM2_V2_SceneMaterialSnapshot;

DM2_V2_SceneMaterialSnapshot *dm2_v2_scene_material_snapshot_create(
    const DM2_V1_GdatSceneM11Command *command,
    const uint8_t rgb8[256][3]);
void dm2_v2_scene_material_snapshot_free(
    DM2_V2_SceneMaterialSnapshot *snapshot);

#endif
