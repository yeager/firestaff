#include "theron_v1_scene_pose_lookup.h"
#include "theron_v1_scene_media_internal.h"

#include <string.h>

#define LOOKUP_TAG UINT32_C(0x504c5531)

static bool check(const uint8_t *track,size_t size,const char *md5,bool jp,
    unsigned address,const uint8_t *expected,size_t n)
{
    uint8_t bytes[64];
    size_t off=(jp?0x81800u:0x82000u)+(address&8191u);
    return n<=sizeof bytes && scene_media_copy_user(track,size,md5,off,bytes,n) &&
        !memcmp(bytes,expected,n);
}

bool theron_v1_scene_pose_lookup_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1ScenePoseLookupSource *out)
{
    TheronV1ScenePoseLookupSource r;
    if (!out || !theron_v1_scene_pose_loop_read(track,size,md5,&r.loop)) return false;
    bool jp=r.loop.owner.jp;
    static const uint8_t bounds[]={
        0xe0,0x00,0x30,0x03,0xe4,0x2d,0x60,0x38,0x60,0xc0,0x00,0x30,0xfa,0xc4,0x2e,0x60
    };
    uint8_t ref[]={
        0x20,0xc2,0x4f,0xe0,0xff,0xd0,0x09,0xc0,0xff,0xd0,0x05,0xa2,0xfe,
        0xa0,0xff,0x60,0x8a,0x0a,0xaa,0x98,0x2a,0xa8,0x8a,0x18,0x69,
        0x5d,0x85,0x3a,0x98,0x69,0x70,0x85,0x3b,0xa9,0x0c,0x20,0xe7,
        0x44,0xc2,0xb1,0x3a,0xaa,0xc8,0xb1,0x3a,0xa8,0x60
    };
    if (!jp) { ref[1]=0xc7; ref[25]=0x31; ref[36]=0xed; }
    if (!check(track,size,md5,jp,jp?0x4fb2:0x4fb7,bounds,sizeof bounds) ||
        !check(track,size,md5,jp,jp?0x503b:0x5040,ref,sizeof ref))
        return false;
    r.tag=LOOKUP_TAG; *out=r;
    return true;
}

bool theron_v1_scene_pose_lookup(const TheronV1ScenePoseLookupSource *source,
    uint8_t base,uint8_t x,uint8_t y,uint8_t width,uint8_t height,
    const uint8_t *column,size_t column_size,uint16_t prefix,
    TheronV1SceneGroundBankView view,void *ctx,TheronV1ScenePoseLookup *out)
{
    if (!source || source->tag!=LOOKUP_TAG || base!=0x68u || !out || !view ||
        !column || (x&0x80u) || (y&0x80u) || x>=width || y>=height ||
        y>=column_size || !(column[y]&0x10u)) return false;
    uint16_t ordinal=prefix;
    for (unsigned row=0;row<y;++row)
        if (column[row]&0x10u) ordinal=(uint16_t)(ordinal+1u);
    unsigned start=source->loop.owner.jp ? 0x705du : 0x7031u;
    /* Reject crossings and arithmetic wrap outside the supported MPR3 view. */
    if (ordinal>(0x7ffeu-start)/2u) return false;
    uint16_t address=(uint16_t)(start+2u*ordinal);
    uint8_t bank=(uint8_t)(base+12u);
    TheronV1SceneGroundBank refs;
    if (!view(ctx,bank,&refs) || refs.bank!=bank || !refs.bytes ||
        refs.size>8192u || (size_t)(address-0x6000u)+2u>refs.size) return false;
    const uint8_t *word=refs.bytes+address-0x6000u;
    *out=(TheronV1ScenePoseLookup){ordinal,address,
        (uint16_t)(word[0]|(uint16_t)word[1]<<8u),bank};
    return true;
}
