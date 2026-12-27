#ifndef FIRESTAFF_DM2_V2_LIVE_DOOR_LEAF_MATERIAL_H
#define FIRESTAFF_DM2_V2_LIVE_DOOR_LEAF_MATERIAL_H

#include "dm2_v2_door_material_rgba.h"
#include "dm2_v2_scene_doors.h"
#include "dm2_v1_runtime.h"

/* Capture the complete decoded panel, including pixels outside the current
 * opening crop. The source command and scene door must identify the same
 * source square, GDAT image, opening direction and state. No screen-space
 * visibility mask is applied. The caller owns the returned snapshot. */
DM2_V2_DoorMaterialSnapshot *dm2_v2_door_leaf_material_from_command(
    const DM2_V2_SceneDoor *door,
    const DM2_V1_GdatDoorOverlayM11Command *command,
    const uint8_t rgb8[256][3]);

/* Read only from the accepted live V1 frame. Verify the scene's mounted
 * GDAT image receipt and require both matching halves for a split door.
 * Returns NULL for open, destroyed, stale or unresolved doors. */
DM2_V2_DoorMaterialSnapshot *dm2_v2_live_door_leaf_material_capture(
    const DM2_V1_AssetLoader *loader, const DM2_V2_SceneDoor *door,
    const DM2_V1_ViewportM11FrameReceipt *frame,
    const uint8_t rgb8[256][3]);

#endif
