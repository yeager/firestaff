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

#endif
