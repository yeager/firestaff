#include "theron_v1_scene_pose_postcopy.h"
#include "theron_v1_scene_media_internal.h"

#include <string.h>

#define POSTCOPY_TAG UINT32_C(0x50504331)

bool theron_v1_scene_pose_postcopy_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1ScenePosePostcopySource *out)
{
    TheronV1ScenePosePostcopySource result={0};
    uint8_t actual[16];
    /* $C2B6: LDA $AE, JSR $44E7, LDA $A5, BEQ $C2C4,
     * LDA #$11, JSR $C70C, STZ $A9. */
    uint8_t dispatch[]={
        0xa5,0xae,0x20,0xe7,0x44,0xa5,0xa5,0xf0,0x05,
        0xa9,0x11,0x20,0x0c,0xc7,0x64,0xa9
    };
    static const uint8_t map[]={
        0x08,0x48,0x18,0x65,0x00,0x53,0x08,0x68,0x28,0x60
    };
    if (!out || !theron_v1_scene_record_pose_source_read(track,size,md5,
                                                         &result.record))
        return false;
    bool jp=result.record.jp;
    if (!jp) dispatch[3]=0xedu;
    size_t base=jp ? 0x81800u : 0x82000u;
    if (!scene_media_copy_user(track,size,md5,base+6u*8192u+0x02b6u,
                                actual,sizeof dispatch) ||
        memcmp(actual,dispatch,sizeof dispatch) ||
        !scene_media_copy_user(track,size,md5,base+(jp ? 0x04e7u : 0x04edu),
                                actual,sizeof map) ||
        memcmp(actual,map,sizeof map))
        return false;
    result.tag=POSTCOPY_TAG;
    *out=result;
    return true;
}

TheronV1ScenePosePostcopyRoute theron_v1_scene_pose_postcopy(
    const TheronV1ScenePosePostcopySource *source,
    const TheronV1ScenePosePostcopyLive *live,TheronV1ScenePosePostcopyResult *out)
{
    TheronV1ScenePosePostcopyResult result={0};
    if (!source || source->tag!=POSTCOPY_TAG || !live || !out)
        return THERON_POSE_POSTCOPY_INVALID;
    TheronV1SceneRecordPoseCopy copy=theron_v1_scene_record_pose_copy(
        &source->record,&live->copy,&result.xy);
    if (copy==THERON_RECORD_POSE_INVALID) return THERON_POSE_POSTCOPY_INVALID;
    if (copy==THERON_RECORD_POSE_SKIPPED) {
        *out=result;
        return THERON_POSE_POSTCOPY_SKIP_C2DC;
    }
    if (live->base_0000!=0x68u || live->decimal_mode)
        return THERON_POSE_POSTCOPY_INVALID;
    result.mpr3=(uint8_t)(live->base_0000+live->bank_ae);
    if (live->status_a5) {
        result.call_argument=0x11u;
        *out=result;
        return THERON_POSE_POSTCOPY_CALL_C70C;
    }
    *out=result;
    return THERON_POSE_POSTCOPY_CONTINUE_C2C4;
}
