#ifndef THERON_V1_SCENE_VISIBILITY_ADJACENT_BRIDGE_H
#define THERON_V1_SCENE_VISIBILITY_ADJACENT_BRIDGE_H

#include "theron_v1_scene_visibility_adjacent.h"
#include "theron_v1_scene_visibility_target.h"

typedef struct {
    uint32_t tag;
    TheronV1SceneVisibilityAdjacentSource adjacent;
    TheronV1SceneVisibilityTargetSource target;
} TheronV1SceneVisibilityAdjacentBridgeSource;

typedef struct {
    TheronV1SceneVisibilityAdjacentCall call;
    TheronV1SceneVisibilityTarget target;
    TheronV1SceneVisibilityAdjacentMasks masks;
} TheronV1SceneVisibilityAdjacentBridge;

bool theron_v1_scene_visibility_adjacent_bridge_read(const uint8_t *track,
    size_t size,const char *md5,TheronV1SceneVisibilityAdjacentBridgeSource *out);

/* Enter at $C7D4 with live coordinates, scratch and RNG. Compose the
 * $C7F4 call, $CC2B target and $C804..$C851 mask continuation. The target
 * leaves $AA and $AE..$B1 unchanged. On any failure neither RNG nor out
 * changes. Stops before $C852. */
bool theron_v1_scene_visibility_adjacent_bridge(
    const TheronV1SceneVisibilityAdjacentBridgeSource *source,
    uint8_t ba,uint8_t b8,uint8_t b6,uint8_t b7,uint8_t aa,
    const uint8_t ae[4],uint8_t s32,uint8_t s33,uint8_t c4,
    bool decimal_mode,Theron_V1_RngState *rng,
    TheronV1SceneVisibilityAdjacentBridge *out);
#endif
