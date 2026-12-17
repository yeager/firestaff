#include "theron_v1_scene_visibility_sample.h"
#include "theron_v1_scene_media_internal.h"

#define SAMPLE_TAG UINT32_C(0x56534d31)

static bool check(const uint8_t *track,size_t size,const char *md5,bool jp,
                  unsigned bank,unsigned pc,const uint8_t *expected,size_t n)
{
    uint8_t bytes[64];
    size_t off=(jp ? 0x81800u : 0x82000u)+(bank-0x68u)*8192u+(pc&8191u);
    return n<=sizeof bytes && scene_media_copy_user(track,size,md5,off,bytes,n) &&
        !memcmp(bytes,expected,n);
}

bool theron_v1_scene_visibility_sample_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneVisibilitySampleSource *out)
{
    uint8_t begin[]={0xa5,0xba,0x85,0xa9,0xa5,0xb8,0x85,0xa8,
                     0xa6,0xa9,0xa4,0xa8,0x20,0x34,0x50};
    uint8_t loop[]={0xa5,0x36,0xc9,0xfe,0xd0,0x04,0xa5,0x37,0xc9,
        0xff,0xf0,0x5f,0x73,0x36,0x20,0xa6,0x20,0x02,0x00,
        0x20,0x0c,0x51,0xc9,0x0e,0xd0,0x45,0x20,0x2c,0x53};
    uint8_t descriptor[]={0x20,0x91,0x5d,0xa0,0x04,0xb1,0xbc,0xc9,
        0x0e,0xf0,0x36,0x20,0x04,0x51,0xaa,0xb5,0xae,0xf0,0x2e,
        0x3a,0x85,0x8a,0xa5,0xbb,0x85,0x8c,0xa5,0xb9,0x85,0x8d,
        0xa5,0xad,0xa6,0xba,0xa4,0xb8,0x20,0xdd,0x45,0x9a,0x82,
        0xf0,0x16};
    uint8_t follow[]={0x73,0xa6,0x20,0x36,0x20,0x02,0x00,0x20,0x79,0x51,0x80,0x95};
    static const uint8_t type[]={0xa5,0x37,0x29,0x3c,0x4a,0x4a,0x60};
    bool jp=scene_media_jp(md5);
    if (!track || !md5 || !out ||
        theron_v1_track02_variant_for_md5(md5)==THERON_TRACK02_VARIANT_UNKNOWN ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5)) return false;
    if (!jp) {
        begin[13]=0x39; loop[20]=0x11; loop[27]=0x31;
        descriptor[1]=0x93; descriptor[12]=0x09;
        descriptor[37]=0xe3; follow[8]=0x7e;
    }
    if (!check(track,size,md5,jp,0x6e,0xc852,begin,sizeof begin) ||
        !check(track,size,md5,jp,0x6e,0xc861,loop,sizeof loop) ||
        !check(track,size,md5,jp,0x6e,0xc87f,descriptor,sizeof descriptor) ||
        !check(track,size,md5,jp,0x6e,0xc8c0,follow,sizeof follow) ||
        !check(track,size,md5,jp,0x68,jp?0x510c:0x5111,type,sizeof type))
        return false;
    out->tag=SAMPLE_TAG;
    return true;
}

TheronV1SceneSampleRoute theron_v1_scene_visibility_sample_handle(
    const TheronV1SceneVisibilitySampleSource *source,uint16_t handle,
    TheronV1SceneVisibilitySample *out)
{
    if (!source || source->tag!=SAMPLE_TAG || !out) return THERON_VIS_SAMPLE_INVALID;
    TheronV1SceneVisibilitySample result={0};
    result.handle_36=handle;
    if (handle==0xfffeu) {
        *out=result;
        return THERON_VIS_SAMPLE_FINISH_C8CC;
    }
    result.saved_valid=true;
    result.saved_a6=handle;
    result.type=(uint8_t)((handle>>10u)&15u);
    *out=result;
    return result.type==14u ? THERON_VIS_SAMPLE_DESCRIPTOR_C87B :
                               THERON_VIS_SAMPLE_FOLLOW_C8C0;
}

TheronV1SceneSampleRoute theron_v1_scene_visibility_sample_begin(
    const TheronV1SceneVisibilitySampleSource *source,uint8_t ba,uint8_t b8,
    TheronV1SceneVisibilityLookup lookup,void *context,TheronV1SceneVisibilitySample *out)
{
    uint16_t handle;
    TheronV1SceneVisibilitySample result;
    if (!source || source->tag!=SAMPLE_TAG || !lookup || !out ||
        !lookup(context,ba,b8,&handle)) return THERON_VIS_SAMPLE_INVALID;
    TheronV1SceneSampleRoute route=theron_v1_scene_visibility_sample_handle(
        source,handle,&result);
    if (route==THERON_VIS_SAMPLE_INVALID) return route;
    result.a9=ba; result.a8=b8;
    *out=result;
    return route;
}
