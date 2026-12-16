#include "theron_v1_scene_pose_loop.h"
#include "theron_v1_scene_media_internal.h"

#include <string.h>

#define LOOP_TAG UINT32_C(0x504c5031)

static bool check(const uint8_t *track,size_t size,const char *md5,bool jp,
    unsigned bank,unsigned address,const uint8_t *expected,size_t n)
{
    uint8_t bytes[64];
    size_t off=(jp?0x81800u:0x82000u)+(bank-0x68u)*8192u+(address&8191u);
    return n<=sizeof bytes && scene_media_copy_user(track,size,md5,off,bytes,n) &&
        !memcmp(bytes,expected,n);
}

bool theron_v1_scene_pose_loop_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1ScenePoseLoopSource *out)
{
    TheronV1ScenePoseLoopSource r;
    if (!out || !theron_v1_scene_pose_owner_read(track,size,md5,&r.owner))
        return false;
    bool jp=r.owner.jp;
    uint8_t gate[]={
        0xa6,0xb4,0xa4,0xb5,0x20,0xf1,0x50,0xaa,0x29,0xe0,0xc9,0xa0,
        0xf0,0x03,0x4c,0x32,0xc3,0x8a,0x29,0x08,0xd0,0x03,0x4c,0x46,0xc4,
        0xa6,0xb4,0xa4,0xb5,0x20,0x2f,0x50,0x85,0xae,0x20,0x91,0x53,0xc9,
        0x01,0xd0,0x09,0xa6,0xad,0xe0,0x04,0xf0,0x03,0x4c,0x46,0xc4,
        0xa6,0xb3,0xe0,0x03,0xf0,0x07,0x25,0xb3,0xd0,0x03,0x4c,0x46,0xc4
    };
    uint8_t tile[]={
        0x20,0xb2,0x4f,0xb0,0x0b,0x20,0xbb,0x4f,0xb0,0x06,0x44,0xca,
        0xc2,0xb1,0x14,0x60,0xa9,0x00,0x60
    };
    static const uint8_t type[]={
        0xa0,0x03,0xb1,0x3a,0x4a,0x4a,0x4a,0x4a,0x4a,0x29,0x03,0x60
    };
    uint8_t scan[]={
        0x84,0xb9,0x20,0xc7,0x50,0xc2,0xb1,0x14,0x29,0x10,0xd0,0x05,
        0xa2,0xff,0xa0,0xff,0x60
    };
    static const uint8_t count[]={
        0xa5,0xb9,0xf0,0x25,0xb1,0x14,0x29,0x10,0xf0,0x06,0xe6,0xba,
        0xd0,0x02,0xe6,0xbb,0xc6,0xb9,0xc8,0xd0,0xeb
    };
    static const uint8_t save_prefix[]={
        0x85,0xd8,0x84,0xd9,0x68,0x18,0x69,0x01,0x85,0xd4,0x68,0x69,0x00,0x85,0xd5
    };
    static const uint8_t save_bytes[]={0xc3,0xbb,0x20,0x00,0x23,0x00,0x00};
    static const uint8_t restore_bytes[]={
        0xc3,0x00,0x23,0xbb,0x20,0x00,0x00,0xa4,0xd9,0xa5,0xd8,0x60
    };
    uint8_t frame_call[]={0x20,0x3a,0x45,0x03,0x44,0xea};
    if (!jp) {
        frame_call[1]=0x40;
        gate[5]=0xf6; gate[30]=0x34; gate[35]=0x93;
        tile[1]=0xb7; tile[6]=0xc0; scan[3]=0xcc;
    }
    if (!check(track,size,md5,jp,0x6e,0xc23b,gate,sizeof gate) ||
        !check(track,size,md5,jp,0x68,jp?0x50f1:0x50f6,tile,sizeof tile) ||
        !check(track,size,md5,jp,0x68,jp?0x5391:0x5393,type,sizeof type) ||
        !check(track,size,md5,jp,0x68,jp?0x4fce:0x4fd3,scan,sizeof scan) ||
        !check(track,size,md5,jp,0x68,jp?0x4ff8:0x4ffd,count,sizeof count) ||
        !check(track,size,md5,jp,0x68,jp?0x4fc2:0x4fc7,frame_call,sizeof frame_call) ||
        !check(track,size,md5,jp,0x68,jp?0x453a:0x4540,save_prefix,sizeof save_prefix) ||
        !check(track,size,md5,jp,0x68,jp?0x456c:0x4572,save_bytes,sizeof save_bytes) ||
        !check(track,size,md5,jp,0x68,jp?0x4593:0x4599,restore_bytes,sizeof restore_bytes))
        return false;
    r.tag=LOOP_TAG; *out=r;
    return true;
}

TheronV1ScenePoseLoopRoute theron_v1_scene_pose_loop_tile(
    const TheronV1ScenePoseLoopSource *source,uint8_t tile)
{
    if (!source || source->tag!=LOOP_TAG) return THERON_POSE_LOOP_INVALID;
    if ((tile&0xe0u)!=0xa0u) return THERON_POSE_LOOP_OTHER_C332;
    if (!(tile&8u)) return THERON_POSE_LOOP_EXIT_C446;
    return THERON_POSE_LOOP_LOOKUP_502F;
}

TheronV1ScenePoseLoopRoute theron_v1_scene_pose_loop_after_lookup(
    const TheronV1ScenePoseLoopSource *source,uint8_t tile,uint8_t ad,uint8_t b3,
    uint8_t base,uint16_t handle,uint16_t counter,
    const TheronV1SceneRecordPoseState *before,TheronV1SceneGroundBankView view,
    void *ctx,TheronV1ScenePoseLoopResult *out)
{
    TheronV1ScenePoseSelection selected;
    TheronV1SceneGroundBank record;
    TheronV1ScenePoseLoopResult result={0};
    if (theron_v1_scene_pose_loop_tile(source,tile)!=THERON_POSE_LOOP_LOOKUP_502F ||
        !out || base!=0x68u ||
        !theron_v1_scene_pose_select(&source->owner,base,handle,before,view,ctx,&selected) ||
        !view(ctx,selected.mpr3,&record) || record.bank!=selected.mpr3 ||
        !record.bytes || record.size>8192u ||
        (size_t)(selected.pointer_003a-0x6000u)+6u>record.size)
        return THERON_POSE_LOOP_INVALID;
    uint8_t byte3=record.bytes[selected.pointer_003a-0x6000u+3u];
    uint8_t type=(uint8_t)((byte3>>5u)&3u);
    result.handle_36=handle; result.pointer_3a=selected.pointer_003a;
    result.mpr3=selected.mpr3; result.bank_ae=(uint8_t)(selected.mpr3-base);
    result.counter_after_lookup=counter;
    result.descriptor_type=type;
    if ((type==1u && ad!=4u) || (b3!=3u && !(type&b3))) {
        *out=result;
        return THERON_POSE_LOOP_EXIT_C446;
    }
    result.pose=selected.pose;
    *out=result;
    return THERON_POSE_LOOP_DECODE_C27A;
}
