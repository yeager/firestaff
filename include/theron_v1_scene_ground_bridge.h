#ifndef THERON_V1_SCENE_GROUND_BRIDGE_H
#define THERON_V1_SCENE_GROUND_BRIDGE_H

#include "theron_v1_scene_ground_projection.h"
#include "theron_v1_scene_palette_selector.h"

typedef struct {
    TheronV1SceneGroundProjectionSource projection;
    uint32_t tag;
} TheronV1SceneGroundBridgeSource;

bool theron_v1_scene_ground_bridge_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneGroundBridgeSource *out);

/* Bounded $5678/$567A -> $568D/$568F. The selector holds live $29/$2D/$2E.
 * The bank view must represent the live $00+$0C window. The caller owns
 * the tile setup, $42/$43, source CPU/stack effects and subsequent scan.
 * The $453A/$4540 inline-$06 trampoline preserves incoming A and restores
 * $B6..$BB on the outer return. $5768/$576A therefore stores the sampled
 * byte at $BB for this route. Binary arithmetic is required. Failure
 * leaves out unchanged. This projects results, not every scratch write. */
bool theron_v1_scene_ground_bridge_project(const TheronV1SceneGroundBridgeSource *source,
    const TheronV1SceneTileSetup *setup,const Theron_V1_World *world,
    const TheronV1SceneDirectionPrefix *selector,uint8_t base,
    TheronV1SceneGroundBankView view,void *context,bool binary_mode,
    TheronV1SceneGroundProjection *out);

#endif
