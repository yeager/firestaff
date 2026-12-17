#include "theron_v1_native_scene_tile_planes.h"
#include "theron_v1_scene_bitmap.h"
#include "theron_v1_scene_media_internal.h"
#include <string.h>
#define TAG UINT32_C(0x54504c31)
bool theron_v1_native_scene_tile_planes_read(const uint8_t *track,size_t n,
    const char *md5,TheronV1NativeSceneTilePlanesSource *out)
{
    TheronV1SceneBitmapSource verified;
    if (!out || !theron_v1_scene_bitmap_source_read(track,n,md5,&verified)) return false;
    size_t base=verified.jp ? 0x81800u : 0x82000u;
    TheronV1NativeSceneTilePlanesSource s={.map3_pc=verified.jp?0x44e7u:0x44edu,
        .map5_pc=verified.jp?0x44fbu:0x4501u,.tag=TAG};
    static const uint8_t map3[]={8,0x48,0x18,0x65,0,0x53,8,0x68,0x28,0x60};
    static const uint8_t map5[]={8,0x48,0x18,0x65,0,0x53,0x20,0x68,0x28,0x60};
    if (!scene_media_copy_user(track,n,md5,base+8192u+0x64du,s.planes,sizeof s.planes) ||
        !scene_media_copy_user(track,n,md5,base+8192u+0x5e1u,s.helper,sizeof s.helper) ||
        !scene_media_copy_user(track,n,md5,base+(s.map3_pc&0x1fffu),s.map3,sizeof s.map3) ||
        !scene_media_copy_user(track,n,md5,base+(s.map5_pc&0x1fffu),s.map5,sizeof s.map5) ||
        memcmp(s.map3,map3,sizeof map3) || memcmp(s.map5,map5,sizeof map5)) return false;
    *out=s; return true;
}
static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool code(const TheronV1NativeSceneTilePlanesSource *s,uint16_t pc,uint8_t *v)
{
    if (pc>=0xc64du && pc<0xc64du+sizeof s->planes) *v=s->planes[pc-0xc64du];
    else if (pc>=0xc5e1u && pc<0xc5e1u+sizeof s->helper) *v=s->helper[pc-0xc5e1u];
    else if (pc>=s->map3_pc && pc<s->map3_pc+sizeof s->map3) *v=s->map3[pc-s->map3_pc];
    else if (pc>=s->map5_pc && pc<s->map5_pc+sizeof s->map5) *v=s->map5[pc-s->map5_pc];
    else return false;
    return true;
}
static bool fetch(const TheronV1NativeSceneTilePlanesSource *s,
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{
    uint8_t expected;
    if (!code(s,c->pc,&expected) || !rd(b,c->pc,v)) return false;
    static const uint16_t patches[]={0xc65e,0xc673,0xc686,0xc699,0xc6ac};
    bool mutable=false;
    for (unsigned i=0;i<5;++i)
        if (c->pc==patches[i] || c->pc==patches[i]+1u) mutable=true;
    if (!mutable && *v!=expected) return false;
    ++c->pc; return true;
}
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{ if (!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false; --c->sp; return true; }
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ ++c->sp; return rd(b,(uint16_t)(0x2100u|c->sp),v); }
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v ? 0u : 2u)); }
static void adc(TheronV1ColdCpu *c,uint8_t v)
{
    unsigned sum=c->a+v+(c->p&1u); uint8_t r=(uint8_t)sum;
    c->p=(uint8_t)((c->p&~0x41u)|(sum>255u ? 1u : 0u)|
        ((~(c->a^v)&(c->a^r)&0x80u) ? 0x40u : 0u));
    c->a=r; nz(c,r);
}
TheronV1NativeTilePlanesResult theron_v1_native_scene_tile_planes_step(
    const TheronV1NativeSceneTilePlanesSource *s,TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!s || s->tag!=TAG || !b || !b->bound || !cpu || !cycles ||
        (cpu->p&0x28u) || b->mpr[2]!=0x68 || b->mpr[6]!=0x69)
        return THERON_NATIVE_TILE_PLANES_INVALID;
#define REQ(x) do { if (!(x)) return THERON_NATIVE_TILE_PLANES_INVALID; } while (0)
    TheronV1ColdCpu c=*cpu;
    uint8_t op,l=0,h=0,v=0; uint16_t a=0; unsigned n=0;
#define F() REQ(fetch(s,b,&c,&l))
#define ABS() do { F(); REQ(fetch(s,b,&c,&h)); a=(uint16_t)(l|((unsigned)h<<8)); } while (0)
#define ZP() do { F(); a=(uint16_t)(0x2000u|l); } while (0)
#define READ() REQ(rd(b,a,&v))
#define BR(cond) do { F(); bool take=(cond); if (take) c.pc=(uint16_t)(c.pc+(int8_t)l); n=take?4:2; } while (0)
    REQ(fetch(s,b,&c,&op));
    if ((op&15u)==15u) {
        F(); a=(uint16_t)(0x2000u|l); READ(); REQ(fetch(s,b,&c,&l));
        bool take=!!(v&(1u<<((op>>4)&7u)))==!!(op&0x80u);
        if (take) c.pc=(uint16_t)(c.pc+(int8_t)l);
        n=take?8:6;
    } else if ((op&15u)==7u) {
        ZP(); READ(); unsigned bit=(op>>4)&7u;
        v=(uint8_t)((op&0x80u) ? v|(1u<<bit) : v&~(1u<<bit));
        REQ(wr(b,a,v)); n=7;
    } else switch (op) {
    case 0x20: {
        ABS(); uint8_t ignored; REQ(code(s,a,&ignored));
        uint16_t ret=(uint16_t)(c.pc-1u);
        REQ(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret)); c.pc=a; n=7; break;
    }
    case 0x60: REQ(pop(b,&c,&l) && pop(b,&c,&h)); c.pc=(uint16_t)((l|((unsigned)h<<8))+1u); n=7; break;
    case 0x08: REQ(push(b,&c,(uint8_t)(c.p|0x10u))); n=3; break;
    case 0x48: REQ(push(b,&c,c.a)); n=3; break;
    case 0x68: REQ(pop(b,&c,&c.a)); nz(&c,c.a); n=4; break;
    case 0x28: REQ(pop(b,&c,&c.p)); c.p&=(uint8_t)~0x10u; n=4; break;
    case 0xb0: BR(c.p&1u); break;
    case 0x18: c.p&=(uint8_t)~1u; n=2; break;
    case 0xaa: c.x=c.a; nz(&c,c.x); n=2; break;
    case 0x8a: c.a=c.x; nz(&c,c.a); n=2; break;
    case 0xa8: c.y=c.a; nz(&c,c.y); n=2; break;
    case 0x98: c.a=c.y; nz(&c,c.a); n=2; break;
    case 0xc8: ++c.y; nz(&c,c.y); n=2; break;
    case 0x29: F(); c.a&=l; nz(&c,c.a); n=2; break;
    case 0x69: F(); adc(&c,l); n=2; break;
    case 0xa5: ZP(); READ(); c.a=v; nz(&c,v); n=4; break;
    case 0x85: ZP(); REQ(wr(b,a,c.a)); n=4; break;
    case 0x8d: ABS(); REQ(wr(b,a,c.a)); n=5; break;
    case 0x8e: ABS(); REQ(wr(b,a,c.x)); n=5; break;
    case 0x65: ZP(); READ(); adc(&c,v); n=4; break;
    case 0x46:
        ZP(); READ(); c.p=(uint8_t)((c.p&~1u)|(v&1u)); v>>=1; nz(&c,v);
        REQ(wr(b,a,v)); n=6; break;
    case 0x53: F(); REQ(l==8 || l==0x20);
        REQ(theron_v1_scene_cold_bus_set_mpr(b,l==8 ? 3u : 5u,c.a)); n=5; break;
    case 0xb1: {
        F(); uint8_t lo,hi;
        REQ(rd(b,(uint16_t)(0x2000u|l),&lo) &&
            rd(b,(uint16_t)(0x2000u|(uint8_t)(l+1u)),&hi) &&
            rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a));
        nz(&c,c.a); n=7; break;
    }
    case 0x73: {
        uint16_t src,dst,len;
        ABS(); src=a; ABS(); dst=a; ABS(); len=a; REQ(len==8);
        REQ(push(b,&c,c.y) && push(b,&c,c.a) && push(b,&c,c.x));
        for (unsigned i=0;i<len;++i) {
            REQ(rd(b,(uint16_t)(src+i),&v)); REQ(wr(b,(uint16_t)(dst+i),v));
        }
        REQ(pop(b,&c,&c.x) && pop(b,&c,&c.a) && pop(b,&c,&c.y));
        n=17+6*len; break;
    }
    default: return THERON_NATIVE_TILE_PLANES_INVALID;
    }
#undef BR
#undef READ
#undef ZP
#undef ABS
#undef F
#undef REQ
    *cpu=c; *cycles=n;
    return c.pc==0xc6b2 ? THERON_NATIVE_TILE_PLANES_READY : THERON_NATIVE_TILE_PLANES_STEP;
}
