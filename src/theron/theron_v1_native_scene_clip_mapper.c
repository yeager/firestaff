#include "theron_v1_native_scene_clip_mapper.h"
#include "theron_v1_scene_media_internal.h"
#include <string.h>
#define TAG UINT32_C(0x434d4150)
static const uint8_t mapper[]={0x08,0x48,0x18,0x65,0x00,0x53,0x08,0x68,0x28,0x60,
    0x08,0x48,0x18,0x65,0x00,0x53,0x10,0x68,0x28,0x60};
bool theron_v1_native_scene_clip_mapper_read(const uint8_t *track,size_t n,
    const char *md5,TheronV1NativeSceneClipMapperSource *out)
{
    if (!out || !md5 || !theron_v1_track02_raw_bytes_match_md5(track,n,md5))
        return false;
    bool jp=scene_media_jp(md5);
    bool us=!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5);
    if (!jp && !us) return false;
    size_t base=jp ? 0x81800u : 0x82000u;
    TheronV1NativeSceneClipMapperSource s={.mapper_pc=jp ? 0x44e7u : 0x44edu};
    uint16_t next=(uint16_t)(s.mapper_pc+10u);
    uint8_t expected[]={0x20,(uint8_t)s.mapper_pc,(uint8_t)(s.mapper_pc>>8),
        0x1a,0x20,(uint8_t)next,(uint8_t)(next>>8)};
    if (!scene_media_copy_user(track,n,md5,base+8192u+0x240u,s.calls,sizeof s.calls) ||
        !scene_media_copy_user(track,n,md5,base+(s.mapper_pc&0x1fffu),s.mapper,sizeof s.mapper) ||
        memcmp(s.calls,expected,sizeof expected) || memcmp(s.mapper,mapper,sizeof mapper))
        return false;
    s.tag=TAG; *out=s; return true;
}
static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
    if (!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false;
    --c->sp; return true;
}
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ ++c->sp; return rd(b,(uint16_t)(0x2100u|c->sp),v); }
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v ? 0u : 2u)); }
static bool matches(TheronV1SceneColdMappedBus *b,uint16_t a,const uint8_t *p,size_t n)
{
    for (size_t i=0;i<n;++i) {
        uint8_t v;
        if (!rd(b,(uint16_t)(a+i),&v) || v!=p[i]) return false;
    }
    return true;
}
TheronV1NativeClipMapperResult theron_v1_native_scene_clip_mapper_step(
    const TheronV1NativeSceneClipMapperSource *s,TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!s || s->tag!=TAG || !b || !b->bound || !cpu || !cycles ||
        (cpu->p&0x28u) || b->mpr[2]!=0x68 || b->mpr[6]!=0x69 ||
        !matches(b,0xc240,s->calls,sizeof s->calls) ||
        !matches(b,s->mapper_pc,s->mapper,sizeof s->mapper))
        return THERON_NATIVE_CLIP_MAPPER_INVALID;
#define REQ(x) do { if (!(x)) return THERON_NATIVE_CLIP_MAPPER_INVALID; } while (0)
    TheronV1ColdCpu c=*cpu;
    uint8_t lo,hi,v; unsigned n=0;
    if (c.pc==0xc240 || c.pc==0xc244) {
        uint16_t ret=(uint16_t)(c.pc+2u);
        REQ(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=c.pc==0xc240 ? s->mapper_pc : (uint16_t)(s->mapper_pc+10u); n=7;
    } else if (c.pc==0xc243) {
        ++c.a; nz(&c,c.a); ++c.pc; n=2;
    } else {
        unsigned off=(unsigned)c.pc-(unsigned)s->mapper_pc;
        if (off>=20u) return THERON_NATIVE_CLIP_MAPPER_INVALID;
        switch (off%10u) {
        case 0: REQ(push(b,&c,(uint8_t)(c.p|0x10u))); ++c.pc; n=3; break;
        case 1: REQ(push(b,&c,c.a)); ++c.pc; n=3; break;
        case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 3: {
            REQ(rd(b,0x2000,&v));
            unsigned sum=c.a+v+(c.p&1u); uint8_t r=(uint8_t)sum;
            c.p=(uint8_t)((c.p&~0x41u)|(sum>255u ? 1u : 0u)|
                ((~(c.a^v)&(c.a^r)&0x80u) ? 0x40u : 0u));
            c.a=r; nz(&c,r); c.pc+=2; n=4; break;
        }
        case 5: REQ(theron_v1_scene_cold_bus_set_mpr(b,off<10 ? 3u : 4u,c.a));
            c.pc+=2; n=5; break;
        case 7: REQ(pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
        case 8: REQ(pop(b,&c,&c.p)); c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
        case 9: REQ(pop(b,&c,&lo) && pop(b,&c,&hi));
            c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
        default: return THERON_NATIVE_CLIP_MAPPER_INVALID;
        }
    }
#undef REQ
    *cpu=c; *cycles=n;
    return c.pc==0xc247 ? THERON_NATIVE_CLIP_MAPPER_DONE : THERON_NATIVE_CLIP_MAPPER_STEP;
}
