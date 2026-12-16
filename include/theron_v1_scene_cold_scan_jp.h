#ifndef THERON_V1_SCENE_COLD_SCAN_JP_H
#define THERON_V1_SCENE_COLD_SCAN_JP_H

#include "theron_v1_scene_scan_resume.h"
#include "theron_v1_scene_ground_lookup.h"
#include "theron_v1_scene_ground_chain.h"
#include "theron_v1_scene_cold_detach_jp.h"
#include "theron_v1_scene_post_ground.h"

typedef struct {
    TheronV1SceneScanResumeSource scan;
    TheronV1SceneGroundLookupSource lookup;
    TheronV1SceneGroundChainSource chain;
    TheronV1SceneColdDetachSource detach;
    TheronV1ScenePostGroundSource post;
    uint32_t tag;
} TheronV1SceneColdScanSource;

typedef enum {
    THERON_COLD_SCAN_INVALID,
    THERON_COLD_SCAN_HANDLER,
    THERON_COLD_SCAN_GROUND,
    THERON_COLD_SCAN_DRAW_C807
} TheronV1SceneColdScanRoute;

typedef struct {
    TheronV1SceneColdScanRoute route;
    uint16_t handle;
    uint8_t x, y, direction, cursor, index;
} TheronV1SceneColdScan;

bool theron_v1_scene_cold_scan_read_jp(const uint8_t *, size_t, const char *,
    TheronV1SceneColdScanSource *);

/* Start the $50AF/$CD9A scan for the cold DA=1, nonzero mode path.
 * Slot RAM is live at $2C0B. HANDLER stops before $5D8B; the caller
 * owns its execution. Only type 6 has a supported return projection.
 * GROUND stops before $5034. No handler or ground work is performed. */
bool theron_v1_scene_cold_scan_begin_jp(const TheronV1SceneColdScanSource *,
    uint8_t mode, uint8_t count, uint8_t x, uint8_t y, uint8_t facing,
    const uint8_t *ram, size_t ram_size, TheronV1SceneColdScan *out);

/* After the type-6 handler, supply the current $32 and live slot RAM.
 * The far frame restores $BA and the stacked Y restores $33. */
bool theron_v1_scene_cold_scan_resume_jp(const TheronV1SceneColdScanSource *,
    const TheronV1SceneColdScan *pending, uint8_t current_x,
    const uint8_t *ram, size_t ram_size, TheronV1SceneColdScan *out);

/* Execute the supported non-head type-6 detach and resume the scan.
 * ground is the live $504B result for the handler's candidate square.
 * current_x and ram are the caller-owned values at the far return.
 * Bank views must not alias ram or the output arguments. The callback
 * must not mutate memory. Failure leaves bank bytes and outputs unchanged. */
bool theron_v1_scene_cold_scan_detach_resume_jp(const TheronV1SceneColdScanSource *,
    const TheronV1SceneColdScan *pending, uint16_t ground, uint8_t current_x,
    const uint8_t *ram, size_t ram_size, TheronV1SceneGroundBankView, void *context,
    uint8_t *mpr3, TheronV1SceneColdScan *out);

/* At GROUND, bind live $5034 inputs for the returned coordinates. Resolve
 * the ground chain and apply the DA=1 $CDF4 copy. The result stops before
 * the $C7C6 draw; the caller owns the subsequent draw and timing. The
 * callback exposes live bank views as in ground_chain_jp. All source
 * shadows and inputs must belong to this JP image and active level.
 * Failure leaves output and bank bytes unchanged. */
bool theron_v1_scene_cold_scan_ground_jp(const TheronV1SceneColdScanSource *,
    const TheronV1SceneColdScan *pending, const Theron_V1_World *,
    int dungeon, int level, const uint8_t *column, size_t column_size,
    uint16_t prefix, const uint16_t *refs, size_t ref_count,
    TheronV1SceneGroundBankView, void *context, uint8_t *mpr3,
    TheronV1ScenePostGroundState *, TheronV1SceneColdScan *out);
#endif
