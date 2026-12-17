#include "theron_v1_scene_visibility_adjacent_bridge.h"

#define BRIDGE_TAG UINT32_C(0x56414231)

bool theron_v1_scene_visibility_adjacent_bridge_read(const uint8_t *track,
    size_t size,const char *md5,TheronV1SceneVisibilityAdjacentBridgeSource *out)
{
    TheronV1SceneVisibilityAdjacentBridgeSource r={0};
    if (!out ||
        !theron_v1_scene_visibility_adjacent_read(track,size,md5,&r.adjacent) ||
        !theron_v1_scene_visibility_target_read(track,size,md5,&r.target))
        return false;
    r.tag=BRIDGE_TAG;
    *out=r;
    return true;
}

bool theron_v1_scene_visibility_adjacent_bridge(
    const TheronV1SceneVisibilityAdjacentBridgeSource *source,
    uint8_t ba,uint8_t b8,uint8_t b6,uint8_t b7,uint8_t aa,
    const uint8_t ae[4],uint8_t s32,uint8_t s33,uint8_t c4,
    bool decimal_mode,Theron_V1_RngState *rng,
    TheronV1SceneVisibilityAdjacentBridge *out)
{
    if (!source || source->tag!=BRIDGE_TAG || !ae || !rng || !out ||
        decimal_mode) return false;
    TheronV1SceneVisibilityAdjacentBridge r={0};
    Theron_V1_RngState next=*rng;
    if (!theron_v1_scene_visibility_adjacent_call(&source->adjacent,
            ba,b8,b6,b7,&r.call) ||
        !theron_v1_scene_visibility_target(&source->target,
            r.call.view_x_45,r.call.view_y_46,r.call.x,r.call.y,
            s32,s33,c4,false,&next,&r.target) ||
        !theron_v1_scene_visibility_adjacent_masks(&source->adjacent,
            r.target.returned_a,aa,ae,&r.masks)) return false;
    *rng=next;
    *out=r;
    return true;
}
