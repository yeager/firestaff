#include "theron_v1_native_scene_tile_lookup.h"
#include "theron_v1_scene_media_internal.h"
#include <string.h>

#define TAG UINT32_C(0x544c4f4b)
static const uint8_t lookup[]={
    0xda,0x84,0x33,0x8a,0x0a,0xa8,0xa5,0x2c,0x20,0xe7,0x44,
    0xb1,0x2a,0xaa,0xc8,0xb1,0x2a,0xa8,0x8a,0x18,0x65,0x33,
    0xaa,0x90,0x01,0xc8,0xa5,0x2c,0x42,0x20,0xa7,0x4f,
    0x86,0x14,0x85,0x15,0x98,0x20,0xe7,0x44,0xfa,0x60
};
static const uint8_t normalize[]={0x29,0xff,0x10,0x06,0xc8,0x38,0xe9,0x20,0x80,0xf6,0x60};
static const uint8_t mapper[]={0x08,0x48,0x18,0x65,0x00,0x53,0x08,0x68,0x28,0x60};
_Static_assert(sizeof lookup==42,"lookup length");
bool theron_v1_native_scene_tile_lookup_read(const uint8_t *track,size_t n,
    const char *md5,TheronV1NativeSceneTileLookupSource *out)
{
    if (!track || !md5 || !out ||
        !theron_v1_track02_raw_bytes_match_md5(track,n,md5)) return false;
    bool jp=scene_media_jp(md5);
    bool us=!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5);
    if (!jp && !us) return false;
    size_t base=jp ? 0x81800u : 0x82000u;
    TheronV1NativeSceneTileLookupSource s={.lookup_pc=jp ? 0x50c7u : 0x50ccu,
        .normalize_pc=jp ? 0x4fa7u : 0x4facu,.mapper_pc=jp ? 0x44e7u : 0x44edu};
    uint8_t expected[sizeof lookup]; memcpy(expected,lookup,sizeof expected);
    expected[9]=expected[38]=(uint8_t)s.mapper_pc;
    expected[10]=expected[39]=(uint8_t)(s.mapper_pc>>8);
    expected[30]=(uint8_t)s.normalize_pc; expected[31]=(uint8_t)(s.normalize_pc>>8);
    if (!scene_media_copy_user(track,n,md5,base+(s.lookup_pc&0x1fffu),s.lookup,sizeof s.lookup) ||
        !scene_media_copy_user(track,n,md5,base+(s.normalize_pc&0x1fffu),s.normalize,sizeof s.normalize) ||
        !scene_media_copy_user(track,n,md5,base+(s.mapper_pc&0x1fffu),s.mapper,sizeof s.mapper) ||
        memcmp(s.lookup,expected,sizeof expected) || memcmp(s.normalize,normalize,sizeof normalize) ||
        memcmp(s.mapper,mapper,sizeof mapper)) return false;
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
static void arithmetic(TheronV1ColdCpu *c,uint8_t v,bool sub)
{
    uint8_t a=c->a, rhs=sub ? (uint8_t)~v : v;
    unsigned sum=a+rhs+(c->p&1u); uint8_t r=(uint8_t)sum;
    c->p=(uint8_t)((c->p&~0x41u)|(sum>255u ? 1u : 0u)|
        ((~(a^rhs)&(a^r)&0x80u) ? 0x40u : 0u));
    c->a=r; nz(c,r);
}
static bool matches(TheronV1SceneColdMappedBus *b,uint16_t a,const uint8_t *p,size_t n)
{
    for (size_t i=0;i<n;i++) {
        uint8_t v;
        if (!rd(b,(uint16_t)(a+i),&v) || v!=p[i]) return false;
    }
    return true;
}
static bool call(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint16_t dest)
{
    uint16_t ret=(uint16_t)(c->pc+2u);
    if (!push(b,c,(uint8_t)(ret>>8)) || !push(b,c,(uint8_t)ret)) return false;
    c->pc=dest; return true;
}
static bool ret(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{
    uint8_t lo,hi;
    if (!pop(b,c,&lo) || !pop(b,c,&hi)) return false;
    c->pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); return true;
}
TheronV1NativeSceneTileLookupResult theron_v1_native_scene_tile_lookup_step(
    const TheronV1NativeSceneTileLookupSource *s,TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!s || s->tag!=TAG || !b || !b->bound || !cpu || !cycles ||
        (cpu->p&0x28u) || b->mpr[2]!=0x68u ||
        !matches(b,s->lookup_pc,s->lookup,sizeof s->lookup) ||
        !matches(b,s->normalize_pc,s->normalize,sizeof s->normalize) ||
        !matches(b,s->mapper_pc,s->mapper,sizeof s->mapper))
        return THERON_NATIVE_TILE_LOOKUP_INVALID;
    TheronV1ColdCpu c=*cpu;
    int pc=c.pc;
    if (c.pc>=s->lookup_pc && c.pc<s->lookup_pc+sizeof s->lookup)
        pc=0x50c7+c.pc-s->lookup_pc;
    else if (c.pc>=s->normalize_pc && c.pc<s->normalize_pc+sizeof s->normalize)
        pc=0x4fa7+c.pc-s->normalize_pc;
    else if (c.pc>=s->mapper_pc && c.pc<s->mapper_pc+sizeof s->mapper)
        pc=0x44e7+c.pc-s->mapper_pc;
    else return THERON_NATIVE_TILE_LOOKUP_INVALID;
    int d=(int)s->lookup_pc-0x50c7, nd=(int)s->normalize_pc-0x4fa7;
    uint8_t lo,hi,v; unsigned n=0; bool done=false;
#define REQ(x) do { if (!(x)) return THERON_NATIVE_TILE_LOOKUP_INVALID; } while (0)
#define ZR(z,dst) do { REQ(rd(b,(uint16_t)(0x2000u|(z)),&(dst))); nz(&c,(dst)); } while (0)
#define ZW(z,src) REQ(wr(b,(uint16_t)(0x2000u|(z)),(src)))
#define IND(dst) do { REQ(rd(b,0x202a,&lo) && rd(b,0x202b,&hi) && \
        rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&(dst))); nz(&c,(dst)); } while (0)
    switch (pc) {
    case 0x50c7: REQ(push(b,&c,c.x)); ++c.pc; n=3; break;
    case 0x50c8: ZW(0x33,c.y); c.pc+=2; n=4; break;
    case 0x50ca: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x50cb: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x50cc: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x50cd: ZR(0x2c,c.a); c.pc+=2; n=4; break;
    case 0x50cf: case 0x50ec:
        REQ(call(b,&c,s->mapper_pc)); n=7; break;
    case 0x50d2: case 0x50d6:
        IND(c.a); c.pc+=2; n=7; break;
    case 0x50d4: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x50d5: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x50d8: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x50d9: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x50da: case 0x4fae: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x50db: REQ(rd(b,0x2033,&v)); arithmetic(&c,v,false); c.pc+=2; n=4; break;
    case 0x50dd: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x50de: c.pc=(uint16_t)((c.p&1u) ? c.pc+2u : (unsigned)(0x50e1+d)); n=(c.p&1u) ? 2u : 4u; break;
    case 0x50e0: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x50e1: ZR(0x2c,c.a); c.pc+=2; n=4; break;
    case 0x50e3: v=c.a; c.a=c.y; c.y=v; ++c.pc; n=3; break; /* SAY */
    case 0x50e4: REQ(call(b,&c,s->normalize_pc)); n=7; break;
    case 0x50e7: ZW(0x14,c.x); c.pc+=2; n=4; break;
    case 0x50e9: ZW(0x15,c.a); c.pc+=2; n=4; break;
    case 0x50eb: c.a=c.y; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x50ef: REQ(pop(b,&c,&c.x)); nz(&c,c.x); ++c.pc; n=4; break;
    case 0x50f0:
        REQ(ret(b,&c)); n=7; done=true; break;
    case 0x4fa7: c.a&=0xffu; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x4fa9:
        c.pc=(uint16_t)((c.p&0x80u) ? c.pc+2u : (unsigned)(0x4fb1+nd));
        n=(c.p&0x80u) ? 2u : 4u; break;
    case 0x4fab: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x4fac: c.p|=1u; ++c.pc; n=2; break;
    case 0x4fad: arithmetic(&c,0x20,true); c.pc+=2; n=2; break;
    case 0x4faf: c.pc=s->normalize_pc; n=4; break;
    case 0x4fb1: REQ(ret(b,&c)); n=7; break;
    case 0x44e7: REQ(push(b,&c,(uint8_t)(c.p|0x10u))); ++c.pc; n=3; break;
    case 0x44e8: REQ(push(b,&c,c.a)); ++c.pc; n=3; break;
    case 0x44e9: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x44ea: REQ(rd(b,0x2000,&v)); arithmetic(&c,v,false); c.pc+=2; n=4; break;
    case 0x44ec: REQ(theron_v1_scene_cold_bus_set_mpr(b,3,c.a)); c.pc+=2; n=5; break;
    case 0x44ee: REQ(pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
    case 0x44ef: REQ(pop(b,&c,&c.p)); c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
    case 0x44f0: REQ(ret(b,&c)); n=7; break;
    default: return THERON_NATIVE_TILE_LOOKUP_INVALID;
    }
#undef IND
#undef ZW
#undef ZR
#undef REQ
    (void)v;
    *cpu=c; *cycles=n;
    return done ? THERON_NATIVE_TILE_LOOKUP_RETURN : THERON_NATIVE_TILE_LOOKUP_STEP;
}
