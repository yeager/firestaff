#include "theron_v1_scene_collision_probe.h"
#include "theron_v1_scene_media_internal.h"

#define PROBE_TAG UINT32_C(0x43505231)

static bool check(const uint8_t *track,size_t size,const char *md5,
    unsigned bank,unsigned address,const uint8_t *expected,size_t n)
{
    uint8_t actual[40];
    size_t off=(scene_media_jp(md5)?0x81800u:0x82000u)+bank*8192u+
        (address&8191u);
    return n<=sizeof actual && scene_media_copy_user(track,size,md5,off,actual,n) &&
        !memcmp(actual,expected,n);
}
bool theron_v1_scene_collision_probe_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneCollisionProbeSource *out)
{
    TheronV1SceneCollisionProbeSource s={0};
    uint8_t stub[]={0x20,0xdd,0x45,0xcc,0xea,0x60};
    uint8_t entry[]={0x20,0x34,0x50,0xa5,0x36,0xc9,0xfe,0xd0,0x04,0xa5,0x37,
        0xc9,0xff,0xf0,0x0f,0x20,0x0c,0x51,0xc9,0x04,0xf0,0x05,0x20,0x79,
        0x51,0x80,0xe8,0xa9,0x01,0x60,0xa9,0x00,0x60};
    static const uint8_t next[]={0xa5,0x36,0xc9,0xfe,0xd0,0x04,0xa5,0x37,
        0xc9,0xff,0xf0,0x0c,0x44,0xbb,0xc2,0xb1,0x3a,0x85,0x36,0xc8,
        0xb1,0x3a,0x85};
    if (!out || !theron_v1_scene_pose_owner_read(track,size,md5,&s.owner))
        return false;
    bool jp=s.owner.jp;
    if (!jp) {
        stub[1]=0xe3; entry[1]=0x39; entry[16]=0x11;
        entry[23]=0x7e;
    }
    if (!check(track,size,md5,0,jp?0x5d5c:0x5d5e,stub,sizeof stub) ||
        !check(track,size,md5,7,0xeacc,entry,sizeof entry) ||
        !check(track,size,md5,0,jp?0x5179:0x517e,next,sizeof next))
        return false;
    s.tag=PROBE_TAG; *out=s; return true;
}

static bool bank_view(TheronV1SceneGroundBankView view,void *ctx,uint8_t bank,
    TheronV1SceneGroundBank *out)
{
    return view(ctx,bank,out) && out->bank==bank && out->bytes && out->size<=8192u;
}

bool theron_v1_scene_collision_probe(const TheronV1SceneCollisionProbeSource *s,
    uint8_t base,const TheronV1SceneCollisionProbeLive *initial,
    TheronV1SceneGroundBankView view,void *ctx,TheronV1SceneCollisionProbeResult *out)
{
    uint16_t seen[64];
    if (!s || s->tag!=PROBE_TAG || base!=0x68u || !initial || !view || !out)
        return false;
    TheronV1SceneCollisionProbeResult r={.live=*initial};
    unsigned table=s->owner.jp?0x9e3u:0x9b7u;
    for (;;) {
        uint16_t h=r.live.handle_0036;
        if (h==0xfffeu) { r.returned_a=0; *out=r; return true; }
        unsigned type=(h>>10u)&15u;
        if (type==4u) { r.returned_a=1; *out=r; return true; }
        if (r.followed>=64u) return false;
        for (unsigned i=0;i<r.followed;++i) if (seen[i]==h) return false;
        seen[r.followed++]=h;
        TheronV1SceneGroundBank t,b;
        if (!bank_view(view,ctx,(uint8_t)(base+12u),&t) ||
            t.size<=table+0x30u+type) return false;
        uint8_t stride=t.bytes[table+type];
        uint16_t start=(uint16_t)(t.bytes[table+0x10u+type] |
            (uint16_t)t.bytes[table+0x20u+type]<<8u);
        uint16_t pointer=(uint16_t)(start+(uint32_t)(h&0x3ffu)*stride);
        uint8_t bank=(uint8_t)(base+t.bytes[table+0x30u+type]);
        if (pointer<0x6000u || pointer>0x7ffeu ||
            !bank_view(view,ctx,bank,&b) ||
            (size_t)(pointer-0x6000u)+2u>b.size) return false;
        size_t off=pointer-0x6000u;
        r.live.pointer_003a=pointer; r.live.mpr3=bank;
        r.live.handle_0036=(uint16_t)(b.bytes[off] | (uint16_t)b.bytes[off+1u]<<8u);
    }
}
