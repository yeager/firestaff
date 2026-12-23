#ifndef FIRESTAFF_DM2_V2_LIVE_WALL_BATCH_H
#define FIRESTAFF_DM2_V2_LIVE_WALL_BATCH_H

#include "dm2_v1_runtime.h"
#include "dm2_v2_wall_material_rgba.h"

#define DM2_V2_LIVE_WALL_BATCH_MAX 20u

typedef struct DM2_V2_LiveWallBatch {
    uint64_t frame_generation;
    uint32_t map_load_token, palette_hash, wall_plan_hash, rgb8_hash;
    uint32_t mask;
    int16_t map, party_x, party_y;
    uint8_t party_dir, pose_valid;
    unsigned count;
    DM2_V2_WallMaterialSnapshot *panels[DM2_V2_LIVE_WALL_BATCH_MAX];
} DM2_V2_LiveWallBatch;

/* Capture owned materials during the accepted M11 render transaction.
 * Initialize out to zero before first use and destroy it before reuse.
 * Failure leaves out unchanged. The batch owns all panel allocations. */
int dm2_v2_live_wall_batch_capture(
    const DM2_V1_ViewportM11FrameReceipt *frame,
    const DM2_V1_RuntimeFrameOwnershipReceipt *ownership,
    const uint8_t rgb8[256][3], DM2_V2_LiveWallBatch *out);
void dm2_v2_live_wall_batch_destroy(DM2_V2_LiveWallBatch *batch);

#endif
