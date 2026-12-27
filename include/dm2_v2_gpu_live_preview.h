#ifndef FIRESTAFF_DM2_V2_GPU_LIVE_PREVIEW_H
#define FIRESTAFF_DM2_V2_GPU_LIVE_PREVIEW_H

#include "dm2_v1_runtime.h"
#include "dm2_v2_live_scene.h"

/* Experimental M11 renderer entry point. The renderer owns the cached wall
 * snapshots and clears them on shutdown or when the preview is disabled. */
int M11_Render_QueueDm2V2GpuSceneWithLiveWalls(
    const DM2_V2_LiveScene *scene,
    DM2_V1_BootProfile *profile,
    const DM2_V1_ViewportM11FrameReceipt *frame,
    const DM2_V1_RuntimeFrameOwnershipReceipt *ownership,
    const uint8_t rgb8[256][3], const uint8_t *viewport, size_t stride);
void M11_Render_ClearDm2V2LiveWallCache(void);

#endif
