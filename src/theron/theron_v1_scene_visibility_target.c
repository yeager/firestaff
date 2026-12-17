#include "theron_v1_scene_visibility_target.h"
#include "theron_v1_scene_media_internal.h"

#define TARGET_TAG UINT32_C(0x56544731)

static uint32_t fingerprint(const uint8_t *bytes,size_t n)
{
    uint32_t h=UINT32_C(2166136261);
    for (size_t i=0;i<n;++i) h=(h^bytes[i])*UINT32_C(16777619);
    return h;
}

static bool check(const uint8_t *track,size_t size,const char *md5,bool jp,
                  unsigned bank,unsigned pc,size_t n,uint32_t expected)
{
    uint8_t bytes[166];
    size_t off=(jp ? 0x81800u : 0x82000u)+(bank-0x68u)*8192u+(pc&8191u);
    return n<=sizeof bytes && scene_media_copy_user(track,size,md5,off,bytes,n) &&
        fingerprint(bytes,n)==expected;
}

bool theron_v1_scene_visibility_target_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneVisibilityTargetSource *out)
{
    if (!track || !md5 || !out ||
        theron_v1_track02_variant_for_md5(md5)==THERON_TRACK02_VARIANT_UNKNOWN ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5)) return false;
    bool jp=scene_media_jp(md5);
    if (!check(track,size,md5,jp,0x6c,0xcc2b,166u,
               jp ? UINT32_C(0xcebb0d26) : UINT32_C(0x03daa88a)) ||
        !check(track,size,md5,jp,0x6c,0xcbd6,85u,UINT32_C(0xcd547eea)) ||
        !check(track,size,md5,jp,0x68,jp?0x4661:0x4667,24u,UINT32_C(0x6e36f445)) ||
        !check(track,size,md5,jp,0x68,jp?0x463e:0x4644,6u,
               jp ? UINT32_C(0x037fcfb6) : UINT32_C(0x516732f8))) return false;
    out->tag=TARGET_TAG;
    return true;
}

/* $CBD6 copies $45/$46 to $32/$33, then rotates the coordinate frame
 * according to A. Its final signed tests operate on wrapped bytes. */
static bool probe(uint8_t direction,uint8_t vx,uint8_t vy,uint8_t x,uint8_t y,
                  uint8_t *s32,uint8_t *s33)
{
    uint8_t a=vx,b=vy;
    if (direction==2u) {
        uint8_t old_x=x;
        x=b; b=old_x;
        uint8_t old_y=y;
        y=a; a=old_y;
    } else if (direction==1u) {
        uint8_t old_x=x,old_y=y;
        x=a; y=b; a=old_x; b=old_y;
    } else if (!direction) {
        uint8_t tmp=x; x=y; y=tmp;
        tmp=a; a=b; b=tmp;
    }
    uint8_t d=(uint8_t)(x+1u-a);
    if (!(d&0x80u) && d) {
        a=(uint8_t)(d+1u);
        uint8_t delta=(uint8_t)(y-b);
        if (delta&0x80u) delta=(uint8_t)(0u-delta);
        *s32=a; *s33=b;
        return delta<a;
    }
    *s32=a; *s33=b;
    return false;
}

bool theron_v1_scene_visibility_target(
    const TheronV1SceneVisibilityTargetSource *source,
    uint8_t vx,uint8_t vy,uint8_t x,uint8_t y,
    uint8_t s32,uint8_t s33,uint8_t c4,bool decimal_mode,
    Theron_V1_RngState *rng,TheronV1SceneVisibilityTarget *out)
{
    if (!source || source->tag!=TARGET_TAG || !rng || !out || decimal_mode)
        return false;
    Theron_V1_RngState next=*rng;
    TheronV1SceneVisibilityTarget r={0};
    r.scratch_32=s32; r.scratch_33=s33; r.scratch_c4=c4;
    if (x==vx) {
        r.direction_2877=(uint8_t)((theron_v1_rng_next(&next)&2u)+1u);
        r.returned_a=(uint8_t)(!(vy&0x80u) && y<=vy ? 2u : 0u);
    } else if (y==vy) {
        r.direction_2877=(uint8_t)(theron_v1_rng_next(&next)&2u);
        r.returned_a=(uint8_t)((vx&0x80u) || x>vx ? 3u : 1u);
    } else {
        unsigned d;
        for (d=0;d<4u;++d)
            if (probe((uint8_t)d,vx,vy,x,y,&r.scratch_32,&r.scratch_33)) break;
        if (d==4u) return false;
        r.wrote_32_33=true;
        r.direction_2877=(uint8_t)((d+1u)&3u);
        bool alternate=probe(r.direction_2877,vx,vy,x,y,
                             &r.scratch_32,&r.scratch_33);
        if (!alternate && d==0u) {
            r.direction_2877=3u;
            alternate=probe(3u,vx,vy,y,x,&r.scratch_32,&r.scratch_33);
        }
        if (alternate) {
            if (theron_v1_rng_next(&next)&1u) {
                r.returned_a=r.direction_2877;
                r.direction_2877=(uint8_t)d;
            } else r.returned_a=(uint8_t)d;
        } else {
            r.scratch_c4=(uint8_t)(theron_v1_rng_next(&next)&2u);
            r.wrote_c4=true;
            r.direction_2877=(uint8_t)((d+1u+r.scratch_c4)&3u);
            r.returned_a=(uint8_t)d;
        }
    }
    *rng=next; *out=r;
    return true;
}
