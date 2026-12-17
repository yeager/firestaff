#include "theron_v1_scene_ground_chain.h"
#include "theron_v1_map_chain_step.h"
#include "theron_v1_scene_media_internal.h"

#include <string.h>

#define CHAIN_TAG UINT32_C(0x47434831)
#define CHAIN_US_TAG UINT32_C(0x47434832)

static bool check(const uint8_t *track, size_t size, const char *md5,
                  unsigned bank, unsigned address, const uint8_t *code, size_t n)
{
    uint8_t bytes[64];
    size_t off=0x81800u+(bank-0x68u)*8192u+(address & 8191u);
    return n<=sizeof bytes && scene_media_copy_user(track,size,md5,off,bytes,n) &&
        !memcmp(bytes,code,n);
}

bool theron_v1_scene_ground_chain_read_jp(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneGroundChainSource *out)
{
    static const uint8_t loop[]={0xa5,0x36,0xc9,0xfe,0xd0,0x04,0xa5,0x37,
        0xc9,0xff,0xf0,0x19,0x20,0x0c,0x51,0xc9,0x03,0x90,0x0d,0x20,
        0x42,0x51,0xa0,0x02,0xb1,0x3a,0x29,0x80,0x91,0x3a,0x80,0x05,
        0x20,0x79,0x51,0x80,0xdb};
    static const uint8_t next[]={0xa5,0x36,0xc9,0xfe,0xd0,0x04,0xa5,0x37,
        0xc9,0xff,0xf0,0x0c,0x44,0xbb,0xc2,0xb1,0x3a,0x85,0x36,
        0xc8,0xb1,0x3a,0x85,0x37,0x60};
    TheronV1SceneGroundChainSource r;
    if (!out || !theron_v1_scene_ground_write_read_jp(track,size,md5,&r.write) ||
        !check(track,size,md5,0x6a,0xcdcf,loop,sizeof loop) ||
        !check(track,size,md5,0x68,0x5179,next,sizeof next)) return false;
    r.tag=CHAIN_TAG;
    *out=r;
    return true;
}

static bool check_us(const uint8_t *track, size_t size, const char *md5,
    unsigned bank, unsigned address, size_t n, uint32_t hash)
{
    uint8_t bytes[64];
    size_t off=0x82000u+(bank-0x68u)*8192u+(address & 8191u);
    if (n>sizeof bytes || !scene_media_copy_user(track,size,md5,off,bytes,n))
        return false;
    uint32_t h=UINT32_C(2166136261);
    for (size_t i=0;i<n;++i) h=(h^bytes[i])*UINT32_C(16777619);
    return h==hash;
}

bool theron_v1_scene_ground_chain_read_us(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneGroundChainSource *out)
{
    TheronV1SceneGroundChainSource r;
    if (!out || !theron_v1_scene_ground_write_read_us(track,size,md5,&r.write) ||
        !check_us(track,size,md5,0x6a,0xcde2,37,UINT32_C(0xe8411057)) ||
        !check_us(track,size,md5,0x68,0x517e,23,UINT32_C(0x41ab0824)))
        return false;
    r.tag=CHAIN_US_TAG;
    *out=r;
    return true;
}

static bool view(TheronV1SceneGroundBankView get, void *ctx, uint8_t bank,
                 TheronV1SceneGroundBank *out)
{
    return get(ctx,bank,out) && out->bank==bank && out->bytes &&
        out->size<=8192u;
}

bool theron_v1_scene_ground_chain_jp(const TheronV1SceneGroundChainSource *source,
    uint8_t base, uint16_t handle, TheronV1SceneGroundBankView get, void *ctx,
    uint8_t *mpr3, TheronV1SceneGroundChainResult *out)
{
    uint16_t seen[64];
    unsigned n=0;
    uint8_t mapping;
    TheronV1SceneGroundChainResult r={0};
    if (!source || source->tag!=CHAIN_TAG || !get || !mpr3 || !out) return false;
    mapping=*mpr3;
    while (true) {
        if (handle==0xfffeu) {
            r.handle=handle; r.followed=n; r.end=true;
            *mpr3=mapping; *out=r; return true;
        }
        if (n==64u) return false;
        for (unsigned i=0;i<n;++i) if (seen[i]==handle) return false;
        seen[n++]=handle;
        unsigned type=(handle>>10)&15u;
        if (type>=4u) return false;
        TheronV1SceneGroundBank t,b;
        if (!view(get,ctx,(uint8_t)(base+12u),&t) || t.size<=0xa13u+type)
            return false;
        uint8_t stride=t.bytes[0x9e3u+type];
        uint16_t start=(uint16_t)(t.bytes[0x9f3u+type] |
            (uint16_t)t.bytes[0xa03u+type]<<8);
        uint16_t ptr=(uint16_t)(start+(uint32_t)(handle&0x3ffu)*stride);
        mapping=(uint8_t)(base+t.bytes[0xa13u+type]);
        unsigned last_byte=type==3u?2u:1u;
        if (ptr<0x6000u || ptr>0x7fffu-last_byte || !view(get,ctx,mapping,&b) ||
            (size_t)(ptr-0x6000u)+last_byte>=b.size) return false;
        if (type==3u) {
            TheronV1SceneGroundTables tables={t.bank,t.bytes,t.size};
            if (!theron_v1_scene_ground_attribute_write_jp(&source->write,base,
                    handle,&tables,&b,&mapping,&r.write)) return false;
            r.handle=handle; r.followed=n-1u;
            *mpr3=mapping; *out=r; return true;
        }
        size_t off=ptr-0x6000u;
        handle=(uint16_t)(b.bytes[off] | (uint16_t)b.bytes[off+1u]<<8);
    }
}

bool theron_v1_scene_ground_chain_us(const TheronV1SceneGroundChainSource *source,
    uint8_t base, uint16_t handle, TheronV1SceneGroundBankView get, void *ctx,
    uint8_t *mpr3, TheronV1SceneGroundChainResult *out)
{
    uint16_t seen[64];
    unsigned n=0;
    uint8_t mapping;
    TheronV1SceneGroundChainResult r={0};
    if (!source || source->tag!=CHAIN_US_TAG || !get || !mpr3 || !out) return false;
    mapping=*mpr3;
    while (true) {
        if (handle==0xfffeu) {
            r.handle=handle; r.followed=n; r.end=true;
            *mpr3=mapping; *out=r; return true;
        }
        if (n==64u) return false;
        for (unsigned i=0;i<n;++i) if (seen[i]==handle) return false;
        seen[n++]=handle;
        unsigned type=(handle>>10)&15u;
        if (type>=4u) return false;
        TheronV1SceneGroundBank t,b;
        if (!view(get,ctx,(uint8_t)(base+12u),&t) || t.size<=0x9e7u+type)
            return false;
        uint8_t stride=t.bytes[0x9b7u+type];
        uint16_t start=(uint16_t)(t.bytes[0x9c7u+type] |
            (uint16_t)t.bytes[0x9d7u+type]<<8);
        uint16_t ptr=(uint16_t)(start+(uint32_t)(handle&0x3ffu)*stride);
        mapping=(uint8_t)(base+t.bytes[0x9e7u+type]);
        unsigned last_byte=type==3u?2u:1u;
        if (ptr<0x6000u || ptr>0x7fffu-last_byte || !view(get,ctx,mapping,&b) ||
            (size_t)(ptr-0x6000u)+last_byte>=b.size) return false;
        if (type==3u) {
            TheronV1SceneGroundTables tables={t.bank,t.bytes,t.size};
            if (!theron_v1_scene_ground_attribute_write_us(&source->write,base,
                    handle,&tables,&b,&mapping,&r.write)) return false;
            r.handle=handle; r.followed=n-1u;
            *mpr3=mapping; *out=r; return true;
        }
        size_t off=ptr-0x6000u;
        handle=(uint16_t)(b.bytes[off] | (uint16_t)b.bytes[off+1u]<<8);
    }
}
