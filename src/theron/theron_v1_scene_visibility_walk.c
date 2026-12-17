#include "theron_v1_scene_visibility_walk.h"

#define WALK_TAG UINT32_C(0x56574c31)

bool theron_v1_scene_visibility_walk_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneVisibilityWalkSource *out)
{
    TheronV1SceneVisibilityWalkSource source={0};
    if (!out || !theron_v1_scene_visibility_descriptor_read(track,size,md5,
            &source.descriptor) ||
        !theron_v1_scene_visibility_follow_read(track,size,md5,&source.follow))
        return false;
    source.tag=WALK_TAG;
    *out=source;
    return true;
}

TheronV1SceneVisibilityWalkRoute theron_v1_scene_visibility_walk(
    const TheronV1SceneVisibilityWalkSource *source,uint16_t handle,uint8_t base,
    const uint8_t masks[4],uint8_t ad,uint8_t bb,uint8_t b9,uint8_t ba,uint8_t b8,
    TheronV1SceneGroundBankView view,void *context,unsigned max_steps,
    TheronV1SceneVisibilityWalk *out)
{
    TheronV1SceneVisibilityWalk result={0};
    if (!source || source->tag!=WALK_TAG || base!=0x68u || !masks ||
        !view || !out) return THERON_VIS_WALK_INVALID;
    result.handle=handle;
    while (result.steps<max_steps) {
        TheronV1SceneVisibilitySample sample;
        TheronV1SceneSampleRoute route=theron_v1_scene_visibility_sample_handle(
            &source->follow.sample,result.handle,&sample);
        ++result.steps;
        if (route==THERON_VIS_SAMPLE_FINISH_C8CC) {
            *out=result;
            return THERON_VIS_WALK_FINISH;
        }
        if (route==THERON_VIS_SAMPLE_INVALID) return THERON_VIS_WALK_INVALID;
        result.saved_handle=sample.saved_a6;
        result.saved_valid=true;
        if (route==THERON_VIS_SAMPLE_DESCRIPTOR_C87B) {
            TheronV1SceneVisibilityDescriptorRoute descriptor=
                theron_v1_scene_visibility_descriptor_resolve(&source->descriptor,
                    result.handle,base,masks,ad,bb,b9,ba,b8,view,context,
                    &result.descriptor);
            if (descriptor==THERON_VIS_DESC_INVALID) return THERON_VIS_WALK_INVALID;
            result.descriptor_valid=true;
            result.mpr3=result.descriptor.descriptor.bank;
            result.mapping_valid=true;
            if (descriptor==THERON_VIS_DESC_TRAMPOLINE) {
                *out=result;
                return THERON_VIS_WALK_TRAMPOLINE;
            }
        }
        if (!theron_v1_scene_visibility_follow(&source->follow,result.saved_handle,
                base,view,context,&result.follow))
            return THERON_VIS_WALK_INVALID;
        result.follow_valid=true;
        result.mpr3=result.follow.mpr3;
        result.mapping_valid=true;
        result.handle=result.follow.next_handle;
    }
    *out=result;
    return THERON_VIS_WALK_YIELD;
}
