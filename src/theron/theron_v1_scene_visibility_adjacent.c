#include "theron_v1_scene_visibility_adjacent.h"
#include "theron_v1_scene_media_internal.h"

#define ADJACENT_TAG UINT32_C(0x56414431)

static bool check(const uint8_t *track,size_t size,const char *md5,bool jp,
                  unsigned bank,unsigned pc,const uint8_t *expected,size_t n)
{
    uint8_t actual[64];
    size_t off=(jp ? 0x81800u : 0x82000u)+(bank-0x68u)*8192u+(pc&8191u);
    return n<=sizeof actual && scene_media_copy_user(track,size,md5,off,actual,n) &&
        !memcmp(actual,expected,n);
}

bool theron_v1_scene_visibility_adjacent_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneVisibilityAdjacentSource *out)
{
    TheronV1SceneVisibilityAdjacentSource result={0};
    uint8_t first[]={0x73,0xb6,0x20,0x45,0x20,0x02,0x00,0xa6,0xba,0xa4,
        0xb8,0x20,0xdd,0x45,0x2b,0x8c,0x85,0xab,0x1a,0x29,0x03,0x85,
        0xac,0xf3,0x1d,0x41,0xb2,0x20,0x04,0x00,0xa6,0xab,0x8a,0x3a,
        0x29,0x03,0xa8,0xb5,0xae,0x99,0xb2,0x20,0xf0,0x02,0xe6,0xaa};
    static const uint8_t last[]={0xa6,0xac,0x8a,0x1a,0x29,0x03,0xa8,0xb5,
        0xae,0x99,0xb2,0x20,0xf0,0x02,0xe6,0xaa,0xa6,0xab,0xb5,0xae,
        0xd0,0x0a,0x8a,0x3a,0x29,0x03,0xa8,0xb9,0xae,0x20,0x95,0xae,
        0xa6,0xac,0xb5,0xae,0xd0,0x0a,0x8a,0x1a,0x29,0x03,0xa8,0xb9,
        0xae,0x20,0x95,0xae};
    static const uint8_t defaults[]={0,0};
    static const uint8_t target[]={0xe4,0x45,0xd0,0x1e};
    if (!out || !theron_v1_scene_visibility_read(track,size,md5,&result.visibility))
        return false;
    bool jp=scene_media_jp(md5);
    if (!jp) first[12]=0xe3;
    if (!check(track,size,md5,jp,0x6e,0xc7f4,first,sizeof first) ||
        !check(track,size,md5,jp,0x6e,0xc822,last,sizeof last) ||
        !check(track,size,md5,jp,0x68,0x411d,defaults,sizeof defaults) ||
        !check(track,size,md5,jp,0x6c,0xcc2b,target,sizeof target)) return false;
    result.tag=ADJACENT_TAG;
    memcpy(result.defaults,defaults,sizeof defaults);
    *out=result;
    return true;
}

bool theron_v1_scene_visibility_adjacent_call(
    const TheronV1SceneVisibilityAdjacentSource *source,uint8_t ba,uint8_t b8,
    uint8_t b6,uint8_t b7,TheronV1SceneVisibilityAdjacentCall *out)
{
    uint8_t ac=0;
    if (!source || source->tag!=ADJACENT_TAG || !out ||
        theron_v1_scene_visibility_neighbor(&source->visibility,ba,b8,b6,b7,&ac)
            !=THERON_VIS_ADJACENT_C7F4) return false;
    *out=(TheronV1SceneVisibilityAdjacentCall){b6,b7,1,ba,b8,0x8c2b};
    return true;
}

bool theron_v1_scene_visibility_adjacent_masks(
    const TheronV1SceneVisibilityAdjacentSource *source,uint8_t returned_a,
    uint8_t aa,const uint8_t ae[4],TheronV1SceneVisibilityAdjacentMasks *out)
{
    if (!source || source->tag!=ADJACENT_TAG || !ae || !out || returned_a>3u)
        return false;
    TheronV1SceneVisibilityAdjacentMasks r={0};
    r.ab=returned_a; r.ac=(uint8_t)((returned_a+1u)&3u); r.aa=aa;
    memcpy(r.ae,ae,sizeof r.ae);
    for (unsigned i=0;i<4u;++i) r.b2[i]=source->defaults[i&1u];
    unsigned prev=(r.ab+3u)&3u, next=(r.ac+1u)&3u;
    r.b2[prev]=r.ae[r.ab];
    if (r.b2[prev]) ++r.aa;
    r.b2[next]=r.ae[r.ac];
    if (r.b2[next]) ++r.aa;
    if (!r.ae[r.ab]) r.ae[r.ab]=r.ae[prev];
    if (!r.ae[r.ac]) r.ae[r.ac]=r.ae[next];
    *out=r;
    return true;
}
