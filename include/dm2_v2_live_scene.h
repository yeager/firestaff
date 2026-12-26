#ifndef FIRESTAFF_DM2_V2_LIVE_SCENE_H
#define FIRESTAFF_DM2_V2_LIVE_SCENE_H

#include "dm2_v1_boot.h"
#include "dm2_v1_runtime.h"
#include "dm2_v2_scene_doors.h"
#include "dm2_v2_scene_mesh.h"

/* A presentation-only snapshot. Special tiles and record overlays remain
 * explicitly unresolved in the mesh and door receipts. */
typedef struct DM2_V2_LiveScene {
    DM2_V2_SceneCells cells;
    DM2_V2_SceneMesh mesh;
    DM2_V2_SceneDoors doors;
    /* Mounted INTERFACE_GENERAL/0/RAW4/0 RECT_7 destination. No borrowed
     * pointer to the V1 graphics owner leaves this read-only snapshot. */
    DM2_V1_InterfaceRect viewport_rect;
    uint32_t viewport_raw4_hash;
    uint32_t viewport_receipt_hash;
    /* Empty when no accepted render matches this pose. */
    DM2_V1_RuntimeCreatureBlits creature_blits;
} DM2_V2_LiveScene;

/* Reads the committed V1 pose and the same boot owner's dungeon without
 * advancing a tick or mutating game state. Leaves out unchanged on failure. */
int dm2_v2_live_scene_capture(const DM2_V1_BootProfile *profile,
                              DM2_V2_LiveScene *out);

/* The current GPU preview has no creature composition pass. Reject frames
 * with creatures or an unrelated snapshot rather than hiding live actors. */
int dm2_v2_live_scene_has_no_creatures(const DM2_V2_LiveScene *scene,
    const DM2_V1_ViewportM11FrameReceipt *frame);

#endif
