#ifndef FIRESTAFF_DM2_V2_LIVE_DOOR_BATCH_H
#define FIRESTAFF_DM2_V2_LIVE_DOOR_BATCH_H

#include "dm2_v2_gpu_frame_owner.h"
#include "dm2_v1_runtime.h"
#include "dm2_v2_gpu_creature.h"
#include "dm2_v2_gpu_door_panel.h"

typedef struct DM2_V2_LiveDoorBatch {
    uint64_t generation;
    uint32_t plan_hash;
    unsigned count;
    unsigned char volume_panel[DM2_V1_GDAT_DOOR_OVERLAY_M11_COMMAND_MAX];
    unsigned char kind[DM2_V1_GDAT_DOOR_OVERLAY_M11_COMMAND_MAX];
    unsigned char view_square[DM2_V1_GDAT_DOOR_OVERLAY_M11_COMMAND_MAX];
    DM2_V2_WallMaterialSnapshot *panels[DM2_V1_GDAT_DOOR_OVERLAY_M11_COMMAND_MAX];
} DM2_V2_LiveDoorBatch;

/* Owns source-display panels in V1 painter order. Failure leaves out empty. */
int dm2_v2_live_door_batch_capture(const DM2_V1_ViewportM11FrameReceipt *frame,
    uint8_t scene_colorkey, const uint8_t rgb8[256][3],
    const uint8_t *viewport, size_t stride, DM2_V2_LiveDoorBatch *out);
void dm2_v2_live_door_batch_destroy(DM2_V2_LiveDoorBatch *batch);
int dm2_v2_gpu_draw_door_batch(DM2_V2_GPUFrameOwner *owner,
    const DM2_V2_LiveDoorBatch *batch);

/* Optional PBR extrusion for source-projected partial and closed panels. Other passes retain
 * their indexed appearance and painter order. */
int dm2_v2_gpu_draw_door_batch_with_volume(DM2_V2_GPUFrameOwner *owner,
    const DM2_V2_LiveDoorBatch *batch, DM2_V2_GPUCreature *volume,
    const DM2_V2_GPUSceneFrame *lighting);

/* Experimental world-space leaves. Other door overlays retain their V1
 * painter order. The panel must load the scene's D32 depth attachment.
 * Failure means the caller must present the original V1 frame. */
int dm2_v2_gpu_draw_door_batch_with_world_leaves(DM2_V2_GPUFrameOwner *owner,
    const DM2_V2_LiveDoorBatch *batch, DM2_V2_GPUDoorPanel *panel,
    const DM2_V1_AssetLoader *loader, const DM2_V2_SceneDoors *doors,
    const DM2_V1_ViewportM11FrameReceipt *frame, const uint8_t rgb8[256][3],
    const DM2_V2_GPUSceneFrame *projection);

#endif
