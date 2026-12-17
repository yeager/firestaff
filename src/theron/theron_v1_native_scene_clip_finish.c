#include "theron_v1_native_scene_clip_finish.h"
#include "theron_v1_scene_clip_finish.h"
#include "theron_v1_scene_media_internal.h"
#include <string.h>
#define TAG UINT32_C(0x43465431)
bool theron_v1_native_scene_clip_finish_read(const uint8_t *track,size_t n,
    const char *md5,TheronV1NativeSceneClipFinishSource *out)
{
    TheronV1SceneClipFinishSource verified;
    if (!out || !theron_v1_scene_clip_finish_source_read(track,n,md5,&verified)) return false;
    size_t base=verified.jp ? 0x81800u : 0x82000u;
    TheronV1NativeSceneClipFinishSource s={.multiply_pc=verified.jp ? 0x5b0du : 0x5b0fu,.tag=TAG};
    if (!scene_media_copy_user(track,n,md5,base+8192u+0x2d2u,s.clip,sizeof s.clip) ||
        !scene_media_copy_user(track,n,md5,base+8192u+0x3f8u,s.continuation,sizeof s.continuation) ||
        !scene_media_copy_user(track,n,md5,base+(s.multiply_pc&0x1fffu),s.multiply,sizeof s.multiply))
        return false;
    *out=s; return true;
}
static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v ? 0u : 2u)); }
static void adc(TheronV1ColdCpu *c,uint8_t v)
{
    unsigned sum=c->a+v+(c->p&1u); uint8_t r=(uint8_t)sum;
    c->p=(uint8_t)((c->p&~0x41u)|(sum>255u ? 1u : 0u)|
        ((~(c->a^v)&(c->a^r)&0x80u) ? 0x40u : 0u));
    c->a=r; nz(c,r);
}
static void cmp(TheronV1ColdCpu *c,uint8_t a,uint8_t v)
{ c->p=(uint8_t)((c->p&~1u)|(a>=v)); nz(c,(uint8_t)(a-v)); }
static bool code_byte(const TheronV1NativeSceneClipFinishSource *s,uint16_t pc,uint8_t *v)
{
    if (pc>=0xc2d2u && pc<0xc2d2u+sizeof s->clip) *v=s->clip[pc-0xc2d2u];
    else if (pc>=0xc3f8u && pc<0xc3f8u+sizeof s->continuation) *v=s->continuation[pc-0xc3f8u];
    else if (pc>=s->multiply_pc && pc<s->multiply_pc+sizeof s->multiply) *v=s->multiply[pc-s->multiply_pc];
    else return false;
    return true;
}
static bool fetch(const TheronV1NativeSceneClipFinishSource *s,
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{
    uint8_t expected;
    if (!code_byte(s,c->pc,&expected) || !rd(b,c->pc,v) || *v!=expected) return false;
    ++c->pc; return true;
}
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{ if (!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false; --c->sp; return true; }
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ ++c->sp; return rd(b,(uint16_t)(0x2100u|c->sp),v); }
static void shift(TheronV1ColdCpu *c,uint8_t *v,bool rotate)
{
    uint8_t carry=(uint8_t)(*v>>7);
    *v=(uint8_t)((*v<<1)|(rotate ? (c->p&1u) : 0u));
    c->p=(uint8_t)((c->p&~1u)|carry); nz(c,*v);
}
TheronV1NativeSceneClipFinishResult theron_v1_native_scene_clip_finish_step(
    const TheronV1NativeSceneClipFinishSource *s,TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!s || s->tag!=TAG || !b || !b->bound || !cpu || !cycles ||
        (cpu->p&0x28u) || b->mpr[2]!=0x68 || b->mpr[6]!=0x69)
        return THERON_NATIVE_CLIP_FINISH_INVALID;
#define REQ(x) do { if (!(x)) return THERON_NATIVE_CLIP_FINISH_INVALID; } while (0)
    TheronV1ColdCpu c=*cpu;
    uint8_t op,l=0,h=0,v=0; unsigned n=0;
    uint16_t a=0;
#define F() REQ(fetch(s,b,&c,&l))
#define ABS() do { F(); REQ(fetch(s,b,&c,&h)); a=(uint16_t)(l|((unsigned)h<<8)); } while (0)
#define ZP() do { F(); a=(uint16_t)(0x2000u|l); } while (0)
#define READ() REQ(rd(b,a,&v))
#define BR(cond) do { F(); bool take=(cond); if (take) c.pc=(uint16_t)(c.pc+(int8_t)l); n=take?4:2; } while (0)
    REQ(fetch(s,b,&c,&op));
    if ((op&15u)==15u) {
        F(); a=(uint16_t)(0x2000u|l); READ();
        REQ(fetch(s,b,&c,&l));
        unsigned bit=(op>>4)&7u;
        bool take=!!(v&(1u<<bit))==!!(op&0x80u);
        if (take) c.pc=(uint16_t)(c.pc+(int8_t)l);
        n=take?8:6;
    } else switch (op) {
    case 0x20: {
        ABS(); uint16_t ret=(uint16_t)(c.pc-1u); uint8_t ignored;
        REQ(code_byte(s,a,&ignored));
        REQ(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=a; n=7; break;
    }
    case 0x60: {
        REQ(pop(b,&c,&l) && pop(b,&c,&h));
        c.pc=(uint16_t)((l|((unsigned)h<<8))+1u); n=7; break;
    }
    case 0x68: REQ(pop(b,&c,&c.a)); nz(&c,c.a); n=4; break;
    case 0x10: BR(!(c.p&0x80u)); break;
    case 0x90: BR(!(c.p&1u)); break;
    case 0xb0: BR(c.p&1u); break;
    case 0xf0: BR(c.p&2u); break;
    case 0xd0: BR(!(c.p&2u)); break;
    case 0x80: BR(true); break;
    case 0x18: c.p&=(uint8_t)~1u; n=2; break;
    case 0x38: c.p|=1u; n=2; break;
    case 0x62: c.a=0; n=2; break;
    case 0x82: c.x=0; n=2; break;
    case 0xc2: c.y=0; n=2; break;
    case 0x1a: ++c.a; nz(&c,c.a); n=2; break;
    case 0x88: --c.y; nz(&c,c.y); n=2; break;
    case 0x0a: shift(&c,&c.a,false); n=2; break;
    case 0x4a:
        c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a); n=2; break;
    case 0xaa: c.x=c.a; nz(&c,c.x); n=2; break;
    case 0x8a: c.a=c.x; nz(&c,c.a); n=2; break;
    case 0xa8: c.y=c.a; nz(&c,c.y); n=2; break;
    case 0x98: c.a=c.y; nz(&c,c.a); n=2; break;
    case 0xa9: F(); c.a=l; nz(&c,c.a); n=2; break;
    case 0xa2: F(); c.x=l; nz(&c,c.x); n=2; break;
    case 0x29: F(); c.a&=l; nz(&c,c.a); n=2; break;
    case 0x49: F(); c.a^=l; nz(&c,c.a); n=2; break;
    case 0x69: F(); adc(&c,l); n=2; break;
    case 0xe9: F(); adc(&c,(uint8_t)~l); n=2; break;
    case 0xa5: ZP(); READ(); c.a=v; nz(&c,v); n=4; break;
    case 0xa6: ZP(); READ(); c.x=v; nz(&c,v); n=4; break;
    case 0xad: ABS(); READ(); c.a=v; nz(&c,v); n=5; break;
    case 0xae: ABS(); READ(); c.x=v; nz(&c,v); n=5; break;
    case 0x85: ZP(); REQ(wr(b,a,c.a)); n=4; break;
    case 0x86: ZP(); REQ(wr(b,a,c.x)); n=4; break;
    case 0x84: ZP(); REQ(wr(b,a,c.y)); n=4; break;
    case 0x64: ZP(); REQ(wr(b,a,0)); n=4; break;
    case 0x9c: ABS(); REQ(wr(b,a,0)); n=5; break;
    case 0x8d: ABS(); REQ(wr(b,a,c.a)); n=5; break;
    case 0x8c: ABS(); REQ(wr(b,a,c.y)); n=5; break;
    case 0x65: ZP(); READ(); adc(&c,v); n=4; break;
    case 0x6d: ABS(); READ(); adc(&c,v); n=5; break;
    case 0x7d: ABS(); a=(uint16_t)(a+c.x); READ(); adc(&c,v); n=5; break;
    case 0xe5: ZP(); READ(); adc(&c,(uint8_t)~v); n=4; break;
    case 0xed: ABS(); READ(); adc(&c,(uint8_t)~v); n=5; break;
    case 0xc5: ZP(); READ(); cmp(&c,c.a,v); n=4; break;
    case 0xcd: ABS(); READ(); cmp(&c,c.a,v); n=5; break;
    case 0x06: case 0x26:
        ZP(); READ(); shift(&c,&v,op==0x26); REQ(wr(b,a,v)); n=6; break;
    case 0x0e: case 0x2e:
        ABS(); READ(); shift(&c,&v,op==0x2e); REQ(wr(b,a,v)); n=7; break;
    case 0x83:
        F(); v=l; REQ(fetch(s,b,&c,&l) && rd(b,(uint16_t)(0x2000u|l),&l));
        c.p=(uint8_t)((c.p&~0xc2u)|(l&0xc0u)|((l&v)?0u:2u)); n=7; break;
    default: return THERON_NATIVE_CLIP_FINISH_INVALID;
    }
#undef BR
#undef READ
#undef ZP
#undef ABS
#undef F
#undef REQ
    *cpu=c; *cycles=n;
    if (op==0x60 && c.pc==0xc1e5u)
        return c.a ? THERON_NATIVE_CLIP_FINISH_DRAW : THERON_NATIVE_CLIP_FINISH_REJECT;
    return THERON_NATIVE_CLIP_FINISH_STEP;
}
