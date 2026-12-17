#include "theron_v1_native_scene_bitmap_setup.h"
#include "theron_v1_scene_bitmap.h"
#include "theron_v1_scene_media_internal.h"
#include <string.h>
#define TAG UINT32_C(0x42535431)
bool theron_v1_native_scene_bitmap_setup_read(const uint8_t *track,size_t n,
    const char *md5,TheronV1NativeSceneBitmapSetupSource *out)
{
    TheronV1SceneBitmapSource verified;
    if (!out || !theron_v1_scene_bitmap_source_read(track,n,md5,&verified)) return false;
    size_t base=(verified.jp ? 0x81800u : 0x82000u)+8192u;
    TheronV1NativeSceneBitmapSetupSource s={.tag=TAG};
    if (!scene_media_copy_user(track,n,md5,base+0x4abu,s.setup,sizeof s.setup) ||
        !scene_media_copy_user(track,n,md5,base+0x547u,s.skip,sizeof s.skip) ||
        !scene_media_copy_user(track,n,md5,base+0x515u,s.entry,sizeof s.entry)) return false;
    *out=s; return true;
}
static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool code(const TheronV1NativeSceneBitmapSetupSource *s,uint16_t pc,uint8_t *v)
{
    if (pc>=0xc4abu && pc<0xc4abu+sizeof s->setup) *v=s->setup[pc-0xc4abu];
    else if (pc>=0xc547u && pc<0xc547u+sizeof s->skip) *v=s->skip[pc-0xc547u];
    else if (pc>=0xc515u && pc<0xc515u+sizeof s->entry) *v=s->entry[pc-0xc515u];
    else return false;
    return true;
}
static bool fetch(const TheronV1NativeSceneBitmapSetupSource *s,
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{
    uint8_t expected;
    if (!code(s,c->pc,&expected) || !rd(b,c->pc,v) || *v!=expected) return false;
    ++c->pc; return true;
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
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{ if (!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false; --c->sp; return true; }
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ ++c->sp; return rd(b,(uint16_t)(0x2100u|c->sp),v); }
TheronV1NativeBitmapSetupResult theron_v1_native_scene_bitmap_setup_step(
    const TheronV1NativeSceneBitmapSetupSource *s,TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!s || s->tag!=TAG || !b || !b->bound || !cpu || !cycles ||
        (cpu->p&0x28u) || b->mpr[2]!=0x68 || b->mpr[6]!=0x69)
        return THERON_NATIVE_BITMAP_SETUP_INVALID;
#define REQ(x) do { if (!(x)) return THERON_NATIVE_BITMAP_SETUP_INVALID; } while (0)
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
        unsigned bit=(op>>4)&7u;
        bool take=!!(v&(1u<<bit))==!!(op&0x80u);
        if (take) c.pc=(uint16_t)(c.pc+(int8_t)l);
        n=take?8:6;
    } else switch (op) {
    case 0x20: {
        ABS(); uint16_t ret=(uint16_t)(c.pc-1u); uint8_t ignored;
        REQ(code(s,a,&ignored));
        REQ(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=a; n=7; break;
    }
    case 0x60:
        REQ(pop(b,&c,&l) && pop(b,&c,&h));
        c.pc=(uint16_t)((l|((unsigned)h<<8))+1u); n=7; break;
    case 0x48: REQ(push(b,&c,c.a)); n=3; break;
    case 0x68: REQ(pop(b,&c,&c.a)); nz(&c,c.a); n=4; break;
    case 0xf0: BR(c.p&2u); break;
    case 0xd0: BR(!(c.p&2u)); break;
    case 0x90: BR(!(c.p&1u)); break;
    case 0x80: BR(true); break;
    case 0x18: c.p&=(uint8_t)~1u; n=2; break;
    case 0x38: c.p|=1u; n=2; break;
    case 0x62: c.a=0; n=2; break;
    case 0xc2: c.y=0; n=2; break;
    case 0x42: v=c.a; c.a=c.y; c.y=v; n=3; break; /* SAY */
    case 0x1a: ++c.a; nz(&c,c.a); n=2; break;
    case 0x3a: --c.a; nz(&c,c.a); n=2; break;
    case 0xca: --c.x; nz(&c,c.x); n=2; break;
    case 0xc8: ++c.y; nz(&c,c.y); n=2; break;
    case 0xaa: c.x=c.a; nz(&c,c.x); n=2; break;
    case 0xa8: c.y=c.a; nz(&c,c.y); n=2; break;
    case 0x98: c.a=c.y; nz(&c,c.a); n=2; break;
    case 0x4a: c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a); n=2; break;
    case 0x29: F(); c.a&=l; nz(&c,c.a); n=2; break;
    case 0xa5: ZP(); READ(); c.a=v; nz(&c,v); n=4; break;
    case 0xa4: ZP(); READ(); c.y=v; nz(&c,v); n=4; break;
    case 0xbd: ABS(); a=(uint16_t)(a+c.x); READ(); c.a=v; nz(&c,v); n=5; break;
    case 0xb1: {
        F(); uint8_t lo,hi;
        REQ(rd(b,(uint16_t)(0x2000u|l),&lo) &&
            rd(b,(uint16_t)(0x2000u|(uint8_t)(l+1u)),&hi) &&
            rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a));
        nz(&c,c.a); n=7; break;
    }
    case 0x85: ZP(); REQ(wr(b,a,c.a)); n=4; break;
    case 0x84: ZP(); REQ(wr(b,a,c.y)); n=4; break;
    case 0x8d: ABS(); REQ(wr(b,a,c.a)); n=5; break;
    case 0xe6: ZP(); READ(); ++v; nz(&c,v); REQ(wr(b,a,v)); n=6; break;
    case 0x65: ZP(); READ(); adc(&c,v); n=4; break;
    case 0x79: ABS(); a=(uint16_t)(a+c.y); READ(); adc(&c,v); n=5; break;
    case 0xe5: ZP(); READ(); adc(&c,(uint8_t)~v); n=4; break;
    case 0xc0:
        F(); c.p=(uint8_t)((c.p&~1u)|(c.y>=l));
        nz(&c,(uint8_t)(c.y-l)); n=2; break;
    default: return THERON_NATIVE_BITMAP_SETUP_INVALID;
    }
#undef BR
#undef READ
#undef ZP
#undef ABS
#undef F
#undef REQ
    *cpu=c; *cycles=n;
    return c.pc==0xc522 ? THERON_NATIVE_BITMAP_SETUP_TILE : THERON_NATIVE_BITMAP_SETUP_STEP;
}
