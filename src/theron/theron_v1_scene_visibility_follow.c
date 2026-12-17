#include "theron_v1_scene_visibility_follow.h"
#include "theron_v1_scene_media_internal.h"

#define FOLLOW_TAG UINT32_C(0x56464c31)

bool theron_v1_scene_visibility_follow_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneVisibilityFollowSource *out)
{
    TheronV1SceneVisibilityFollowSource result={0};
    uint8_t actual[12];
    uint8_t expected[]={0x73,0xa6,0x20,0x36,0x20,0x02,0x00,0x20,0x79,0x51,0x80,0x95};
    if (!out || !theron_v1_scene_ground_scan_read(track,size,md5,&result.ground) ||
        !theron_v1_scene_visibility_sample_read(track,size,md5,&result.sample))
        return false;
    bool jp=result.ground.jp;
    if (!jp) expected[8]=0x7e;
    size_t off=(jp ? 0x81800u : 0x82000u)+6u*8192u+(0xc8c0u&8191u);
    if (!scene_media_copy_user(track,size,md5,off,actual,sizeof actual) ||
        memcmp(actual,expected,sizeof actual)) return false;
    result.tag=FOLLOW_TAG;
    *out=result;
    return true;
}

static bool bank_view(TheronV1SceneGroundBankView view,void *context,
    uint8_t bank,TheronV1SceneGroundBank *out)
{
    return view(context,bank,out) && out->bank==bank && out->bytes &&
        out->size<=8192u;
}

bool theron_v1_scene_visibility_follow(
    const TheronV1SceneVisibilityFollowSource *source,uint16_t saved_a6,
    uint8_t base_0000,TheronV1SceneGroundBankView view,void *context,
    TheronV1SceneVisibilityFollow *out)
{
    TheronV1SceneGroundBank tables,record;
    TheronV1SceneVisibilityFollow result={0};
    if (!source || source->tag!=FOLLOW_TAG || !view || !out ||
        saved_a6==0xfffeu || base_0000!=0x68u) return false;
    result.restored_handle=saved_a6;
    result.type=(uint8_t)((saved_a6>>10u)&15u);
    uint8_t table_bank=(uint8_t)(base_0000+12u);
    unsigned table=source->ground.jp ? 0x9e3u : 0x9b7u;
    if (!bank_view(view,context,table_bank,&tables) ||
        tables.size<=table+0x30u+result.type) return false;
    uint8_t stride=tables.bytes[table+result.type];
    uint16_t start=(uint16_t)(tables.bytes[table+0x10u+result.type] |
        (unsigned)tables.bytes[table+0x20u+result.type]<<8u);
    result.pointer_3a=(uint16_t)(start+(uint32_t)(saved_a6&0x3ffu)*stride);
    result.bank_3c=tables.bytes[table+0x30u+result.type];
    result.mpr3=(uint8_t)(base_0000+result.bank_3c);
    /* Both bytes must lie in the same mapped $6000..$7FFF window. */
    if (result.pointer_3a<0x6000u || result.pointer_3a>0x7ffeu ||
        !bank_view(view,context,result.mpr3,&record) ||
        (size_t)(result.pointer_3a-0x6000u)+1u>=record.size) return false;
    size_t offset=result.pointer_3a-0x6000u;
    result.next_handle=(uint16_t)(record.bytes[offset] |
        (unsigned)record.bytes[offset+1u]<<8u);
    *out=result;
    return true;
}

TheronV1SceneVisibilityStepRoute theron_v1_scene_visibility_step(
    const TheronV1SceneVisibilityFollowSource *source,uint16_t handle,
    uint8_t base_0000,TheronV1SceneGroundBankView view,void *context,
    TheronV1SceneVisibilityStep *out)
{
    TheronV1SceneVisibilityStep result={0};
    if (!source || source->tag!=FOLLOW_TAG || !out)
        return THERON_VIS_STEP_INVALID;
    TheronV1SceneSampleRoute route=theron_v1_scene_visibility_sample_handle(
        &source->sample,handle,&result.sample);
    if (route==THERON_VIS_SAMPLE_FINISH_C8CC) {
        *out=result;
        return THERON_VIS_STEP_FINISH;
    }
    if (route==THERON_VIS_SAMPLE_DESCRIPTOR_C87B) {
        *out=result;
        return THERON_VIS_STEP_DESCRIPTOR;
    }
    if (route!=THERON_VIS_SAMPLE_FOLLOW_C8C0 ||
        !theron_v1_scene_visibility_follow(source,result.sample.saved_a6,
            base_0000,view,context,&result.follow))
        return THERON_VIS_STEP_INVALID;
    *out=result;
    return THERON_VIS_STEP_REENTER;
}
