#include "theron_v1_scene_pose_continue.h"
#include "theron_v1_scene_media_internal.h"

#include <string.h>

#define CONTINUE_TAG UINT32_C(0x50434e31)

static bool check(const uint8_t *track,size_t size,const char *md5,bool jp,
    unsigned bank,unsigned address,const uint8_t *expected,size_t n)
{
    uint8_t bytes[64];
    size_t off=(jp?0x81800u:0x82000u)+(bank-0x68u)*8192u+(address&8191u);
    return n<=sizeof bytes && scene_media_copy_user(track,size,md5,off,bytes,n) &&
        !memcmp(bytes,expected,n);
}

bool theron_v1_scene_pose_continue_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1ScenePoseContinueSource *out)
{
    bool jp=scene_media_jp(md5);
    bool us=md5 && (!strcmp(md5,THERON_TRACK02_MD5_US_BIN) ||
                      !strcmp(md5,THERON_TRACK02_MD5_US_ISO));
    if (!out || (!jp && !us) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5)) return false;
    uint8_t continuation[]={
        0xa5,0xae,0x20,0xe7,0x44,0xa5,0xa5,0xf0,0x05,0xa9,0x11,0x20,
        0x0c,0xc7,0x64,0xa9,0x20,0xa9,0x53,0x08,0x20,0xb0,0x53,0x28,
        0xd0,0x05,0x18,0x65,0x3f,0x29,0x03,0x20,0xdd,0x45,0xec,0x58,0x80,0x4c
    };
    static const uint8_t extract[]={
        0xa0,0x03,0xb1,0x3a,0x29,0x10,0x60,0xa0,0x03,0xb1,0x3a,0x4a,0x4a,0x29,0x03,0x60
    };
    static const uint8_t far_start[]={
        0x85,0xd8,0x84,0xd9,0x68,0x7a,0x85,0xd4,0x84,0xd5,0x18,0x69,
        0x02,0x42,0x69,0x00,0x48,0x5a,0x43,0x40,0x48,0xa0,0x01,0xb1,0xd4
    };
    static const uint8_t far_call[]={
        0xa4,0xd9,0xa5,0xd8,0x20,0xff,0xff,0x85,0xd8,0x68,0x53,0x40,0xa5,0xd8,0x60
    };
    uint8_t direction[]={
        0xc5,0x3f,0xf0,0x2b,0x48,0x38,0xe5,0x3f,0x10,0x03,0x18,0x69,0x04,
        0x85,0x8a,0x68,0x85,0x3f,0x82,0xe4,0xda,0xb0,0x18,0xbd,0x47,0x29,
        0x18,0x65,0x8a,0x29,0x03,0x9d,0x47,0x29,0xbd,0x43,0x29,0x65,0x8a,
        0x29,0x03,0x9d,0x43,0x29,0xe8,0x80,0xe4,0x20,0xfa,0xdb,0x60
    };
    static const uint8_t returned[]={0xa5,0xa6,0xf0,0x03,0x4c,0x46,0xc4,0x4c,0x35,0xc4};
    static const uint8_t counter[]={0xc6,0xb8,0xa5,0xb8,0xc9,0xff,0xd0,0x02,
        0xc6,0xb9,0x05,0xb9,0xf0,0x03,0x4c,0x3b,0xc2};
    if (us) {
        continuation[3]=0xed; continuation[17]=0xab; continuation[21]=0xb2;
        continuation[32]=0xe3; continuation[34]=0xff;
        direction[24]=0x48; direction[32]=0x48; direction[35]=0x44;
        direction[42]=0x44; direction[48]=0x0d; direction[49]=0xdc;
    }
    if (!check(track,size,md5,jp,0x6e,0xc2b6,continuation,sizeof continuation) ||
        !check(track,size,md5,jp,0x68,jp?0x53a9:0x53ab,extract,sizeof extract) ||
        !check(track,size,md5,jp,0x68,jp?0x45dd:0x45e3,far_start,sizeof far_start) ||
        !check(track,size,md5,jp,0x68,jp?0x461b:0x4621,far_call,sizeof far_call) ||
        !check(track,size,md5,jp,0x6a,jp?0xd8ec:0xd8ff,direction,sizeof direction) ||
        !check(track,size,md5,jp,0x6e,0xc328,returned,sizeof returned) ||
        !check(track,size,md5,jp,0x6e,0xc435,counter,sizeof counter)) return false;
    *out=(TheronV1ScenePoseContinueSource){CONTINUE_TAG,jp};
    return true;
}

bool theron_v1_scene_pose_continue_direction(const TheronV1ScenePoseContinueSource *source,
    uint8_t byte3,uint8_t count,uint8_t base,bool decimal,TheronV1ScenePoseDirections *state,
    uint16_t *draw_target)
{
    if (!source || source->tag!=CONTINUE_TAG || !state || !draw_target ||
        base!=0x68u || decimal || count>4u || state->facing_3f>3u) return false;
    uint8_t facing=(uint8_t)((byte3>>2u)&3u);
    if (!(byte3&0x10u)) facing=(uint8_t)((facing+state->facing_3f)&3u);
    state->zero_a9=0;
    if (facing!=state->facing_3f) {
        uint8_t delta=(uint8_t)((facing+4u-state->facing_3f)&3u);
        state->delta_8a=delta;
        state->facing_3f=facing;
        for (unsigned i=0;i<count;++i) {
            unsigned sum=state->current[i]+delta;
            state->current[i]=(uint8_t)(sum&3u);
            /* The second ADC retains the carry from the first ADC. */
            state->previous[i]=(uint8_t)((state->previous[i]+delta+(sum>>8u))&3u);
        }
    }
    *draw_target=source->jp ? 0xdbfau : 0xdc0du;
    return true;
}

TheronV1ScenePoseContinueRoute theron_v1_scene_pose_continue_resume(
    const TheronV1ScenePoseContinueSource *source,uint8_t repeat,uint16_t *counter)
{
    if (!source || source->tag!=CONTINUE_TAG || !counter)
        return THERON_POSE_CONTINUE_INVALID;
    if (repeat) return THERON_POSE_CONTINUE_EXIT;
    *counter=(uint16_t)(*counter-1u);
    return *counter ? THERON_POSE_CONTINUE_SCAN : THERON_POSE_CONTINUE_EXIT;
}
