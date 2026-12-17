#include "theron_v1_native_scene_subwrap.h"
#include "theron_v1_scene_media_internal.h"
#define TAG UINT32_C(0x53575231)
bool theron_v1_native_scene_subwrap_read(const uint8_t *track,size_t n,
    const char *md5,TheronV1NativeSceneSubwrapSource *out)
{
    TheronV1NativeSceneSubentrySource entry;
    if (!out || !theron_v1_native_scene_subentry_read(track,n,md5,&entry)) return false;
    TheronV1NativeSceneSubwrapSource s={.pc=entry.wrapper_pc,.tag=TAG};
    size_t base=(scene_media_jp(md5) ? 0x81800u : 0x82000u)+8u*8192u;
    if (!scene_media_copy_user(track,n,md5,base+(s.pc&8191u)+12u,s.code,sizeof s.code))
        return false;
    *out=s; return true;
}
static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool fetch(const TheronV1NativeSceneSubwrapSource *s,
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{
    unsigned off=(uint16_t)(c->pc-s->pc);
    if (off<12u || off>=12u+sizeof s->code || !rd(b,c->pc,v)) return false;
    if (off!=0x3eu && off!=0x3fu && *v!=s->code[off-12u]) return false;
    ++c->pc; return true;
}
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{ if (!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false; --c->sp; return true; }
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v ? 0u : 2u)); }
TheronV1NativeSceneSubwrapResult theron_v1_native_scene_subwrap_step(
    const TheronV1NativeSceneSubwrapSource *s,TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!s || s->tag!=TAG || !b || !b->bound || !cpu || !cycles ||
        (cpu->p&0x28u) || b->mpr[2]!=0x68 || b->mpr[5]!=0x70 || b->mpr[6]!=0x69)
        return THERON_NATIVE_SUBWRAP_INVALID;
#define REQ(x) do { if (!(x)) return THERON_NATIVE_SUBWRAP_INVALID; } while (0)
#define F(v) REQ(fetch(s,b,&c,&(v)))
    TheronV1ColdCpu c=*cpu;
    uint8_t op,l=0,h=0,v=0; unsigned n=0;
    TheronV1NativeSceneSubwrapResult result=THERON_NATIVE_SUBWRAP_STEP;
    F(op);
    switch (op) {
    case 0xf0:
        F(l); n=(c.p&2u) ? 4u : 2u;
        if (c.p&2u) c.pc=(uint16_t)(c.pc+(int8_t)l);
        break;
    case 0xa0: F(c.y); nz(&c,c.y); n=2; break;
    case 0xa9: F(c.a); nz(&c,c.a); n=2; break;
    case 0xb1: {
        F(l); uint8_t lo,hi;
        REQ(rd(b,(uint16_t)(0x2000u|l),&lo) &&
            rd(b,(uint16_t)(0x2000u|(uint8_t)(l+1u)),&hi) &&
            rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a));
        nz(&c,c.a); n=7; break;
    }
    case 0xc8: ++c.y; nz(&c,c.y); n=2; break;
    case 0x85:
        F(l); REQ(wr(b,(uint16_t)(0x2000u|l),c.a)); n=4; break;
    case 0x8d: case 0x9c: case 0x8e: case 0x8c:
        F(l); F(h);
        REQ(wr(b,(uint16_t)(l|((unsigned)h<<8)),
            op==0x8d ? c.a : op==0x8e ? c.x : op==0x8c ? c.y : 0u));
        n=5; break;
    case 0xa6: case 0xa4: case 0xa5:
        F(l); REQ(rd(b,(uint16_t)(0x2000u|l),&v));
        if (op==0xa6) c.x=v; else if (op==0xa4) c.y=v; else c.a=v;
        nz(&c,v); n=4; break;
    case 0x86: case 0x84:
        F(l); REQ(wr(b,(uint16_t)(0x2000u|l),op==0x86 ? c.x : c.y));
        n=4; break;
    case 0x20: {
        F(l); F(h); uint16_t target=(uint16_t)(l|((unsigned)h<<8));
        unsigned off=(unsigned)(c.pc-3u-s->pc);
        if (off==0x33u) {
            REQ(target==(s->pc==0xafe8u ? 0x506au : 0x506fu));
            result=THERON_NATIVE_SUBWRAP_CAMERA;
        } else if (off==0x3au) {
            REQ(target==(s->pc==0xafe8u ? 0x5527u : 0x5529u));
            result=THERON_NATIVE_SUBWRAP_TILE;
        } else if (off==0x3du) result=THERON_NATIVE_SUBWRAP_DYNAMIC;
        else return THERON_NATIVE_SUBWRAP_INVALID;
        uint16_t ret=(uint16_t)(c.pc-1u);
        REQ(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=target; n=7; break;
    }
    case 0x4c:
        F(l); F(h);
        REQ((uint16_t)(l|((unsigned)h<<8))==(s->pc==0xafe8u ? 0x59a3u : 0x59a5u));
        c.pc=(uint16_t)(l|((unsigned)h<<8)); n=4;
        result=THERON_NATIVE_SUBWRAP_RESUME; break;
    default: return THERON_NATIVE_SUBWRAP_INVALID;
    }
#undef F
#undef REQ
    *cpu=c; *cycles=n; return result;
}
