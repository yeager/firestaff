#include "theron_v1_native_scene_draw_prefix.h"
#include "theron_v1_scene_media_internal.h"
#include <string.h>

#define TAG UINT32_C(0x44525031)
static const uint8_t caller[]={
    0x20,0xd2,0xc2,0x3f,0x98,0x09,0xa5,0xa3,0x0a,
    0x0a,0x0a,0x65,0x90,0x85,0x91,0x20,0xeb,0xc2
};
static const uint8_t clip[]={
    0x18,0xa5,0x91,0xae,0x23,0x27,0x10,0x07,0x6d,0x22,
    0x27,0x90,0x33,0x80,0x07,0x6d,0x22,0x27,0x90,0x02,
    0xa9,0xff,0x85,0x91,0x60
};
static const uint8_t reject[]={0x68,0x68,0xa9,0x00,0x60};
_Static_assert(sizeof caller==18 && sizeof clip==25 && sizeof reject==5,"source lengths");
bool theron_v1_native_scene_draw_prefix_read(const uint8_t *track,size_t n,
    const char *md5,TheronV1NativeSceneDrawPrefixSource *out)
{
    if (!track || !md5 || !out ||
        !theron_v1_track02_raw_bytes_match_md5(track,n,md5)) return false;
    bool jp=scene_media_jp(md5);
    bool us=!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5);
    if (!jp && !us) return false;
    size_t base=(jp ? 0x81800u : 0x82000u)+8192u;
    TheronV1NativeSceneDrawPrefixSource s={.tag=TAG};
    if (!scene_media_copy_user(track,n,md5,base+0x3f8u,s.caller,sizeof s.caller) ||
        !scene_media_copy_user(track,n,md5,base+0x2d2u,s.clip,sizeof s.clip) ||
        !scene_media_copy_user(track,n,md5,base+0x312u,s.reject,sizeof s.reject) ||
        memcmp(s.caller,caller,sizeof caller) || memcmp(s.clip,clip,sizeof clip) ||
        memcmp(s.reject,reject,sizeof reject)) return false;
    *out=s; return true;
}
static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool matches(TheronV1SceneColdMappedBus *b,uint16_t a,const uint8_t *p,size_t n)
{
    for (size_t i=0;i<n;++i) {
        uint8_t v; if (!rd(b,(uint16_t)(a+i),&v) || v!=p[i]) return false;
    }
    return true;
}
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
    if (!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false;
    --c->sp; return true;
}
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
TheronV1NativeDrawPrefixResult theron_v1_native_scene_draw_prefix_step(
    const TheronV1NativeSceneDrawPrefixSource *s,TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!s || s->tag!=TAG || !b || !b->bound || !cpu || !cycles ||
        (cpu->p&0x28u) || b->mpr[2]!=0x68 || b->mpr[6]!=0x69 ||
        !matches(b,0xc3f8,s->caller,sizeof s->caller) ||
        !matches(b,0xc2d2,s->clip,sizeof s->clip) ||
        !matches(b,0xc312,s->reject,sizeof s->reject)) return THERON_NATIVE_DRAW_PREFIX_INVALID;
    TheronV1ColdCpu c=*cpu;
    TheronV1NativeDrawPrefixResult result=THERON_NATIVE_DRAW_PREFIX_STEP;
    uint8_t v,lo,hi; unsigned n=0;
#define REQ(x) do { if (!(x)) return THERON_NATIVE_DRAW_PREFIX_INVALID; } while (0)
    switch (c.pc) {
    case 0xc3f8: case 0xc407: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        REQ(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=c.pc==0xc3f8 ? 0xc2d2u : 0xc2ebu;
        if (c.pc==0xc2ebu) result=THERON_NATIVE_DRAW_PREFIX_CLIP_CALL;
        n=7; break;
    }
    case 0xc2d2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0xc2d3: REQ(rd(b,0x2091,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xc2d5: REQ(rd(b,0x2723,&c.x)); nz(&c,c.x); c.pc+=3; n=5; break;
    case 0xc2d8: c.pc=(c.p&0x80u)?0xc2dau:0xc2e1u; n=(c.p&0x80u)?2:4; break;
    case 0xc2da: case 0xc2e1:
        REQ(rd(b,0x2722,&v)); adc(&c,v); c.pc+=3; n=5; break;
    case 0xc2dd: c.pc=(c.p&1u)?0xc2dfu:0xc312u; n=(c.p&1u)?2:4; break;
    case 0xc2df: c.pc=0xc2e8; n=4; break;
    case 0xc2e4: c.pc=(c.p&1u)?0xc2e6u:0xc2e8u; n=(c.p&1u)?2:4; break;
    case 0xc2e6: c.a=0xff; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xc2e8: REQ(wr(b,0x2091,c.a)); c.pc+=2; n=4; break;
    case 0xc2ea: case 0xc316:
        REQ(pop(b,&c,&lo) && pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7;
        if (cpu->pc==0xc316u) result=THERON_NATIVE_DRAW_PREFIX_RETURN;
        break;
    case 0xc312: case 0xc313: REQ(pop(b,&c,&v)); ++c.pc; n=4; break;
    case 0xc314: c.a=0; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xc3fb: REQ(rd(b,0x2098,&v));
        c.pc=(v&8u)?0xc3feu:0xc407u; n=(v&8u)?6:8; break;
    case 0xc3fe: REQ(rd(b,0x20a3,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xc400: case 0xc401: case 0xc402:
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; nz(&c,c.a); ++c.pc; n=2; break;
    case 0xc403: REQ(rd(b,0x2090,&v)); adc(&c,v); c.pc+=2; n=4; break;
    case 0xc405: REQ(wr(b,0x2091,c.a)); c.pc+=2; n=4; break;
    default: return THERON_NATIVE_DRAW_PREFIX_INVALID;
    }
#undef REQ
    *cpu=c; *cycles=n; return result;
}
