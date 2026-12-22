#ifndef FIRESTAFF_DM2_V2_DOOR_MATERIAL_RGBA_H
#define FIRESTAFF_DM2_V2_DOOR_MATERIAL_RGBA_H

#include <stddef.h>
#include <stdint.h>
#include "dm2_v1_gdat_door_overlay_m11_command.h"

/* Expand a source-owned door image for an RGBA8 GPU texture. rgb8 is a
 * snapshot of the active M11 palette, not a new material palette. The full
 * image is expanded; source_x/y/width/height remain the sampling crop.
 * No allocation or game-state mutation occurs. */
int dm2_v2_door_material_expand_rgba(
    const DM2_V1_GdatDoorOverlayM11Command *command,
    const uint8_t rgb8[256][3], uint8_t *rgba,
    size_t rgba_size, size_t row_stride);

/* A bounded copy of one admitted V1 material. It owns the expanded pixels
 * and contains no pointer into the V1 runtime's short-lived command plan.
 * This is not a live-frame or visible-door receipt on its own. */
typedef struct DM2_V2_DoorMaterialSnapshot {
    uint8_t *rgba;
    size_t rgba_size;
    uint16_t width, height;
    uint16_t source_x, source_y, source_width, source_height;
    int16_t rect_x, rect_y;
    uint16_t rect_width, rect_height;
    uint8_t kind, field;
    int gdat_index;
    uint32_t decoded_hash, palette_hash, scene_rgb8_hash;
    uint32_t material_receipt_hash, geometry_hash, selection_hash;
} DM2_V2_DoorMaterialSnapshot;

DM2_V2_DoorMaterialSnapshot *dm2_v2_door_material_snapshot_create(
    const DM2_V1_GdatDoorOverlayM11Command *command,
    const uint8_t rgb8[256][3]);
void dm2_v2_door_material_snapshot_free(
    DM2_V2_DoorMaterialSnapshot *snapshot);

#endif
