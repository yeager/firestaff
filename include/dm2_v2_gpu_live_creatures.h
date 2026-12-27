#ifndef FIRESTAFF_DM2_V2_GPU_LIVE_CREATURES_H
#define FIRESTAFF_DM2_V2_GPU_LIVE_CREATURES_H

#include "dm2_v2_gpu_frame_owner.h"
#include "dm2_v2_live_scene.h"

/* Opaque renderer-owned cache. Clear before the GPU device is destroyed. */
typedef struct DM2_V2_GPULiveCreatures DM2_V2_GPULiveCreatures;
struct DM2_V2_LiveDoorBatch;

/* Intersecting walls require a proven source pass for ordered replay.
 * Unresolved overlays leave the frame to V1. */
int dm2_v2_gpu_live_creatures_eligible(const DM2_V2_LiveScene *scene,
    const DM2_V1_ViewportM11FrameReceipt *frame,
    const DM2_V1_RuntimeFrameOwnershipReceipt *ownership,
    const DM2_V2_LiveWallBatch *walls);
int dm2_v2_gpu_live_scene_eligible_with_doors(const DM2_V2_LiveScene *scene,
    const DM2_V1_ViewportM11FrameReceipt *frame,
    const DM2_V1_RuntimeFrameOwnershipReceipt *ownership,
    const DM2_V2_LiveWallBatch *walls, const struct DM2_V2_LiveDoorBatch *doors);
int dm2_v2_gpu_live_creatures_draw(DM2_V2_GPULiveCreatures **cache,
    DM2_V2_GPUFrameOwner *owner, DM2_V1_BootProfile *profile,
    const DM2_V2_LiveScene *scene, const DM2_V2_LiveWallBatch *walls,
    const uint8_t rgb8[256][3],
    const DM2_V2_GPUSceneFrame *lighting,
    const void *vertex, size_t vertex_size,
    const void *fragment, size_t fragment_size);
void dm2_v2_gpu_live_creatures_destroy(DM2_V2_GPULiveCreatures **cache);

#endif
