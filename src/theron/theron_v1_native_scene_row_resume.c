#include "theron_v1_native_scene_row_resume.h"
#include "theron_v1_scene_bitmap.h"
#include "theron_v1_scene_media_internal.h"
#define TAG UINT32_C(0x52534d31)
bool theron_v1_native_scene_row_resume_read(const uint8_t *track,size_t n,
    const char *md5,TheronV1NativeSceneRowResumeSource *out)
{
    TheronV1SceneBitmapSource verified;
    if (!out || !theron_v1_scene_bitmap_source_read(track,n,md5,&verified)) return false;
    TheronV1NativeSceneRowResumeSource s={.tag=TAG};
    size_t base=(verified.jp ? 0x81800u : 0x82000u)+8192u;
    if (!scene_media_copy_user(track,n,md5,base+0x52eu,s.code,sizeof s.code))
        return false;
    *out=s; return true;
}
static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool fetch(const TheronV1NativeSceneRowResumeSource *s,
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{
    if (c->pc<0xc52eu || c->pc>=0xc52eu+sizeof s->code ||
        !rd(b,c->pc,v) || *v!=s->code[c->pc-0xc52eu]) return false;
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
TheronV1NativeRowResumeResult theron_v1_native_scene_row_resume_step(
    const TheronV1NativeSceneRowResumeSource *s,TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!s || s->tag!=TAG || !b || !b->bound || !cpu || !cycles ||
        (cpu->p&0x28u) || b->mpr[2]!=0x68 || b->mpr[6]!=0x69)
        return THERON_NATIVE_ROW_RESUME_INVALID;
#define REQ(x) do { if (!(x)) return THERON_NATIVE_ROW_RESUME_INVALID; } while (0)
#define F() REQ(fetch(s,b,&c,&l))
#define ZP() do { F(); a=(uint16_t)(0x2000u|l); } while (0)
#define READ() REQ(rd(b,a,&v))
    TheronV1ColdCpu c=*cpu; uint8_t op,l=0,h=0,v=0; uint16_t a=0;
    unsigned n=0; REQ(fetch(s,b,&c,&op));
    switch (op) {
    case 0x64: ZP(); REQ(wr(b,a,0)); n=4; break;
    case 0x68: REQ(pop(b,&c,&c.a)); nz(&c,c.a); n=4; break;
    case 0x18: c.p&=(uint8_t)~1u; n=2; break;
    case 0x65: ZP(); READ(); adc(&c,v); n=4; break;
    case 0x85: ZP(); REQ(wr(b,a,c.a)); n=4; break;
    case 0xa5: ZP(); READ(); c.a=v; nz(&c,v); n=4; break;
    case 0x20: {
        F(); h=l; F(); a=(uint16_t)(h|((unsigned)l<<8)); REQ(a==0xc597u);
        uint16_t ret=(uint16_t)(c.pc-1u);
        REQ(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=a; n=7; break;
    }
    case 0xc6: ZP(); READ(); --v; nz(&c,v); REQ(wr(b,a,v)); n=6; break;
    case 0xd0: F(); n=(c.p&2u) ? 2 : 4;
        if (!(c.p&2u)) c.pc=(uint16_t)(c.pc+(int8_t)l);
        break;
    case 0x60: REQ(pop(b,&c,&l) && pop(b,&c,&h));
        c.pc=(uint16_t)((l|((unsigned)h<<8))+1u); n=7; break;
    default: return THERON_NATIVE_ROW_RESUME_INVALID;
    }
#undef READ
#undef ZP
#undef F
#undef REQ
    *cpu=c; *cycles=n;
    if (op==0x60) return THERON_NATIVE_ROW_RESUME_RETURN;
    if (c.pc==0xc597u) return THERON_NATIVE_ROW_RESUME_SKIP;
    if (c.pc==0xc518u) return THERON_NATIVE_ROW_RESUME_ROW;
    return THERON_NATIVE_ROW_RESUME_STEP;
}
