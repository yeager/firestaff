#include "theron_v1_native_scene_clip_bounds.h"
#include "theron_v1_scene_clip_prefix.h"
#include "theron_v1_scene_media_internal.h"
#include <string.h>
#define TAG UINT32_C(0x43424e44)
bool theron_v1_native_scene_clip_bounds_read(const uint8_t *track,size_t n,
    const char *md5,TheronV1NativeSceneClipBoundsSource *out)
{
    TheronV1SceneClipSource verified;
    if (!out || !theron_v1_scene_clip_source_read(track,n,md5,&verified)) return false;
    size_t base=(scene_media_jp(md5) ? 0x81800u : 0x82000u)+8192u;
    TheronV1NativeSceneClipBoundsSource s={.tag=TAG};
    if (!scene_media_copy_user(track,n,md5,base+0x3a8u,s.bounds,sizeof s.bounds) ||
        !scene_media_copy_user(track,n,md5,base+0x2bfu,s.flip,sizeof s.flip)) return false;
    *out=s; return true;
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
static bool ret(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{
    uint8_t lo,hi;
    ++c->sp; if (!rd(b,(uint16_t)(0x2100u|c->sp),&lo)) return false;
    ++c->sp; if (!rd(b,(uint16_t)(0x2100u|c->sp),&hi)) return false;
    c->pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); return true;
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v ? 0u : 2u)); }
static void adc(TheronV1ColdCpu *c,uint8_t v)
{
    unsigned sum=c->a+v+(c->p&1u); uint8_t r=(uint8_t)sum;
    c->p=(uint8_t)((c->p&~0x41u)|(sum>255u ? 1u : 0u)|
        ((~(c->a^v)&(c->a^r)&0x80u) ? 0x40u : 0u));
    c->a=r; nz(c,r);
}
static bool matches(TheronV1SceneColdMappedBus *b,uint16_t a,const uint8_t *p,size_t n)
{
    for (size_t i=0;i<n;++i) {
        uint8_t v; if (!rd(b,(uint16_t)(a+i),&v) || v!=p[i]) return false;
    }
    return true;
}
TheronV1NativeClipBoundsResult theron_v1_native_scene_clip_bounds_step(
    const TheronV1NativeSceneClipBoundsSource *s,TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!s || s->tag!=TAG || !b || !b->bound || !cpu || !cycles ||
        (cpu->p&0x28u) || b->mpr[2]!=0x68 || b->mpr[6]!=0x69 ||
        !matches(b,0xc3a8,s->bounds,sizeof s->bounds) ||
        !matches(b,0xc2bf,s->flip,sizeof s->flip)) return THERON_NATIVE_CLIP_BOUNDS_INVALID;
#define REQ(x) do { if (!(x)) return THERON_NATIVE_CLIP_BOUNDS_INVALID; } while (0)
    TheronV1ColdCpu c=*cpu;
    uint8_t v,lo,hi; unsigned n=0;
    TheronV1NativeClipBoundsResult result=THERON_NATIVE_CLIP_BOUNDS_STEP;
    switch (c.pc) {
    case 0xc3a8: {
        uint8_t zp_lo,zp_hi;
        REQ(rd(b,0x20a0,&zp_lo) && rd(b,0x20a1,&zp_hi) &&
            rd(b,(uint16_t)((zp_lo|((unsigned)zp_hi<<8))+c.y),&c.a));
        nz(&c,c.a); c.pc+=2; n=7; break;
    }
    case 0xc3aa: REQ(wr(b,0x209d,c.a)); c.pc+=2; n=4; break;
    case 0xc3ac: case 0xc2bd: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0xc3ad: REQ(wr(b,0x2020,c.y)); c.pc+=2; n=4; break;
    case 0xc3af: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0xc3b0: c.a=0; ++c.pc; n=2; break; /* CLA leaves flags unchanged */
    case 0xc3b1: case 0xc3b6: case 0xc3bb: case 0xc3c0: case 0xc3c5: {
        unsigned bit=(c.pc-0xc3b1u)/5u;
        REQ(rd(b,0x209d,&v));
        c.pc+=(v&(1u<<bit)) ? 3u : 5u;
        n=(v&(1u<<bit)) ? 6u : 8u; break;
    }
    case 0xc3b4: case 0xc3b9: case 0xc3be: case 0xc3c3: case 0xc3c8:
        adc(&c,2); c.pc+=2; n=2; break;
    case 0xc3ca: case 0xc3cb: --c.a; nz(&c,c.a); ++c.pc; n=2; break;
    case 0xc3cc: REQ(wr(b,0x209c,c.a)); c.pc+=2; n=4; break;
    case 0xc3ce:
        REQ(push(b,&c,0xc3) && push(b,&c,0xd0)); c.pc=0xc2bf; n=7; break;
    case 0xc2bf:
        REQ(rd(b,0x2027,&v)); c.pc=(v&1u)?0xc2c2:0xc2d1; n=(v&1u)?6:8; break;
    case 0xc2c2: case 0xc2c8: c.a=0xdf; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xc2c4: case 0xc2ca: c.p|=1u; ++c.pc; n=2; break;
    case 0xc2c5: case 0xc2cb:
        REQ(rd(b,c.pc==0xc2c5 ? 0x2090 : 0x2091,&v));
        adc(&c,(uint8_t)~v); c.pc+=2; n=4; break;
    case 0xc2c7: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 0xc2cd: REQ(wr(b,0x2090,c.a)); c.pc+=2; n=4; break;
    case 0xc2cf: REQ(wr(b,0x2091,c.x)); c.pc+=2; n=4; break;
    case 0xc2d1: REQ(ret(b,&c)); n=7; break;
    case 0xc3d1: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0xc3d2: REQ(rd(b,0x2090,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xc3d4: REQ(rd(b,0x2723,&c.x)); nz(&c,c.x); c.pc+=3; n=5; break;
    case 0xc3d7: c.pc=(c.p&0x80u)?0xc3d9:0xc3e9; n=(c.p&0x80u)?2:4; break;
    case 0xc3d9: case 0xc3e9: REQ(rd(b,0x2722,&v)); adc(&c,v); c.pc+=3; n=5; break;
    case 0xc3dc: c.pc=(c.p&1u)?0xc3f6:0xc3de; n=(c.p&1u)?4:2; break;
    case 0xc3de: c.a^=0xffu; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xc3e0: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
    case 0xc3e1: case 0xc3e2: case 0xc3e3:
        c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a); ++c.pc; n=2; break;
    case 0xc3e4: REQ(wr(b,0x2023,c.a)); c.pc+=2; n=4; break;
    case 0xc3e6: c.a=0; ++c.pc; n=2; break;
    case 0xc3e7: c.pc=0xc3f6; n=4; break;
    case 0xc3ec: c.pc=(c.p&1u)?0xc3f3:0xc3ee; n=(c.p&1u)?4:2; break;
    case 0xc3ee:
        REQ(rd(b,0x271e,&v)); lo=(uint8_t)(c.a-v);
        c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); nz(&c,lo); c.pc+=3; n=5; break;
    case 0xc3f1: c.pc=(c.p&1u)?0xc3f3:0xc3f6; n=(c.p&1u)?2:4; break;
    case 0xc3f3: c.a=0; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xc3f5:
        REQ(ret(b,&c)); n=7; result=THERON_NATIVE_CLIP_BOUNDS_RETURN; break;
    case 0xc3f6:
        REQ(wr(b,0x2090,c.a)); c.pc+=2; n=4;
        result=THERON_NATIVE_CLIP_BOUNDS_CONTINUE; break;
    default: return THERON_NATIVE_CLIP_BOUNDS_INVALID;
    }
#undef REQ
    (void)v; (void)lo; (void)hi; (void)result;
    *cpu=c; *cycles=n; return result;
}
