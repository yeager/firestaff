#include "theron_v1_scene_record_pose.h"
#include "theron_v1_scene_media_internal.h"

#include <string.h>

#define RECORD_POSE_TAG UINT32_C(0x52504f31)

bool theron_v1_scene_record_pose_source_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneRecordPoseSource *out)
{
    /* Regional operands are checked in the complete $C27A–$C2B5 span. */
    uint8_t path[] = {
        0x20,0xa4,0x53,0x48,0x20,0x72,0x53,0xaa,0x20,0x79,0x53,0xa8,
        0x68,0xe4,0xb4,0xd0,0x0a,0xc4,0xb5,0xd0,0x06,0xc5,0xb0,0xd0,
        0x02,0xe6,0xa6,0x86,0xb4,0x84,0xb5,0x85,0xb0,0x20,0x2f,0xc7,
        0x20,0x9d,0x53,0x85,0xa5,0xa5,0xba,0xc9,0xff,0xd0,0x04,0xa5,
        0xbb,0xc9,0xff,0xd0,0x2d,0x73,0xb4,0x20,0x40,0x20,0x02,0x00
    };
    static const uint8_t decode[] = {
        0xa0,0x02,0xb1,0x3a,0x29,0x1f,0x60,0xa0,0x02,0xb1,0x3a,
        0x4a,0x4a,0x4a,0x4a,0x4a,0x29,0x07,0x85,0xc4,0xc8,0xb1,0x3a,
        0x29,0x03,0x0a,0x0a,0x0a,0x05,0xc4,0x60
    };
    static const uint8_t status[] = {0xa0,0x05,0xb1,0x3a,0x60};
    static const uint8_t high_bit[] = {0xa0,0x03,0xb1,0x3a,0x29,0x80,0x60};
    uint8_t call[] = {0xa6,0xb0,0x4c,0x6e,0x4f,0xa6,0xaf,0x4c,0x6e,0x4f};
    uint8_t actual[sizeof path];
    bool jp = scene_media_jp(md5);
    bool us = md5 && (!strcmp(md5, THERON_TRACK02_MD5_US_BIN) ||
                      !strcmp(md5, THERON_TRACK02_MD5_US_ISO));
    if (!track || !md5 || !out || (!jp && !us) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5)) return false;
    if (us) {
        path[1]=0xa6; path[5]=0x74; path[9]=0x7b; path[37]=0x9f;
        call[3]=0x73; call[8]=0x73;
    }
    const size_t base=jp ? 0x81800u : 0x82000u;
    if (!scene_media_copy_user(track,size,md5,base+6u*8192u+0x027au,
            actual,sizeof path) || memcmp(actual,path,sizeof path) ||
        !scene_media_copy_user(track,size,md5,base+(jp ? 0x1372u : 0x1374u),
            actual,sizeof decode) || memcmp(actual,decode,sizeof decode) ||
        !scene_media_copy_user(track,size,md5,base+(jp ? 0x13a4u : 0x13a6u),
            actual,sizeof status) || memcmp(actual,status,sizeof status) ||
        !scene_media_copy_user(track,size,md5,base+(jp ? 0x139du : 0x139fu),
            actual,sizeof high_bit) || memcmp(actual,high_bit,sizeof high_bit) ||
        !scene_media_copy_user(track,size,md5,base+6u*8192u+0x072fu,
            actual,sizeof call) || memcmp(actual,call,sizeof call)) return false;
    *out=(TheronV1SceneRecordPoseSource){RECORD_POSE_TAG,jp};
    return true;
}

bool theron_v1_scene_record_pose_decode(const TheronV1SceneRecordPoseSource *source,
    const uint8_t *record, size_t size, const TheronV1SceneRecordPoseState *before,
    TheronV1SceneRecordPoseState *after)
{
    if (!source || source->tag!=RECORD_POSE_TAG || !record || size<6u ||
        !before || !after) return false;
    TheronV1SceneRecordPoseState next=*before;
    uint8_t x=record[2]&31u;
    uint8_t y=(uint8_t)((record[2]>>5u)|((record[3]&3u)<<3u));
    uint8_t value=record[5];
    if (x==before->x_00b4 && y==before->y_00b5 && value==before->value_00b0)
        next.repeat_00a6=(uint8_t)(next.repeat_00a6+1u);
    next.x_00b4=x; next.y_00b5=y; next.value_00b0=value;
    *after=next;
    return true;
}

TheronV1SceneRecordPoseCopy theron_v1_scene_record_pose_copy(
    const TheronV1SceneRecordPoseSource *source,
    const TheronV1SceneRecordPoseAfterCalls *live, TheronV1SceneRecordPoseXY *pose)
{
    if (!source || source->tag!=RECORD_POSE_TAG || !live || !pose)
        return THERON_RECORD_POSE_INVALID;
    if (live->gate_00ba!=0xffu || live->gate_00bb!=0xffu)
        return THERON_RECORD_POSE_SKIPPED;
    *pose=(TheronV1SceneRecordPoseXY){live->x_00b4,live->y_00b5};
    return THERON_RECORD_POSE_COPIED;
}
