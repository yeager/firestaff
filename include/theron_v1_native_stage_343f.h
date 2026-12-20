#ifndef THERON_V1_NATIVE_STAGE_343F_H
#define THERON_V1_NATIVE_STAGE_343F_H
#include "theron_v1_native_boot_pointer.h"
#include "theron_v1_native_loaded_entry.h"

static inline bool s343r(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static inline bool s343w(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static inline bool s343s(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,uint8_t *v)
{ return s343r(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+1u)),v); }
static inline bool s343f(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,uint16_t word)
{
    uint8_t l,h;
    return s343s(b,sp,off,&l) && s343s(b,sp,off+1u,&h) &&
        (uint16_t)(l|((uint16_t)h<<8))==word;
}
static inline void s343nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(!v?2u:0u)); }
static inline void s343adc(TheronV1ColdCpu *c,uint8_t v)
{
    unsigned sum=c->a+v+(c->p&1u); uint8_t r=(uint8_t)sum;
    c->p=(uint8_t)((c->p&~0x41u)|(sum>255u)|
        ((~(c->a^v)&(c->a^r)&0x80u)?0x40u:0u));
    c->a=r; s343nz(c,r);
}
static inline bool s343code(TheronV1SceneColdMappedBus *b)
{
    if (!b || !b->bound) return false;
    uint32_t hash=UINT32_C(2166136261); uint8_t v;
    for(unsigned i=0;i<62;i++) {
        if (!s343r(b,(uint16_t)(0x3402u+i),&v)) return false;
        hash=(hash^v)*UINT32_C(16777619);
    }
    return hash==UINT32_C(0xeedf4066) && s343r(b,0x3446,&v) && v==0x60u;
}
/* The instruction's six operands are written by the preceding clipping
 * code. Validate the live caller and saved banks before using them. */
static inline bool s343frame(TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,
    unsigned depth,bool saved_bank)
{
    uint8_t bank,v;
    static const uint8_t saved[]={0x6f,0x6e,0x6d,0x81};
    if (!b || !b->bound || !c || (c->p&0x28u) || b->mpr[0]!=0xff ||
        b->mpr[1]!=0xf8 || b->mpr[7]!=0 || !s343r(b,0x3009,&bank) ||
        !s343f(b,c->sp,depth,0x4c9f) || !s343f(b,c->sp,depth+6u,0x4a11) ||
        !s343f(b,c->sp,depth+8u,0x42bc) || !s343f(b,c->sp,depth+10u,0x429c) ||
        !theron_v1_native_stage_root_frame(b,c->sp,depth+8u)) return false;
    for(unsigned j=0;j<4;j++)
        if (b->mpr[3u+j]!=(uint8_t)(bank+j) ||
            !s343s(b,c->sp,depth+2u+j,&v) || v!=saved[j]) return false;
    return !saved_bank || (s343s(b,c->sp,depth-1u,&v) && v==0x80);
}
static inline bool theron_v1_native_stage_343f_begin(TheronV1NativeLoadedTia *t,
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
    uint8_t l,h,v,delta;
    if (!t || t->active || !c || c->pc!=0x343fu || (ratio!=3 && ratio!=12) ||
        !s343code(b) || !s343f(b,c->sp,0,0x3403) || !s343frame(b,c,3,true) ||
        !s343r(b,0x3447u+c->y,&v) || !s343r(b,0x3008,&delta) ||
        b->mpr[2]!=(uint8_t)(v+delta) || b->mpr[2]<0x68 || b->mpr[2]>0x87)
        return false;
    if (!s343r(b,0x3440,&l) || !s343r(b,0x3441,&h)) return false;
    uint16_t src=(uint16_t)(l|((uint16_t)h<<8));
    if (!s343r(b,0x3442,&l) || !s343r(b,0x3443,&h)) return false;
    uint16_t dst=(uint16_t)(l|((uint16_t)h<<8));
    if (!s343r(b,0x3444,&l) || !s343r(b,0x3445,&h)) return false;
    unsigned len=l|((unsigned)h<<8);
    /* This path writes one mapped CD bank. A zero length is the CPU's
     * 65536-byte transfer and cannot fit that window. */
    if (!len || dst<0x4000u || (unsigned)dst+len>0x6000u ||
        (unsigned)src+len>0x10000u) return false;
    for(unsigned j=0;j<len;j++) {
        uint16_t a=(uint16_t)(src+j); unsigned m=b->mpr[a>>13];
        if (!(m<0x40u || m==0xf8u || (m>=0x68u && m<=0x87u)) ||
            !s343r(b,a,&v)) return false;
    }
    *t=(TheronV1NativeLoadedTia){.src=src,.dst=dst,.mode=2,.len=len,.ratio=ratio,
        .left=17u*ratio,.cpu=*c,.active=true};
    memcpy(t->mpr,b->mpr,sizeof t->mpr);
    return true;
}
/* Resume after the clocked TII. Stop at the next row or the caller. */
static inline bool theron_v1_native_stage_343f_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!cpu || !cycles || !s343code(b)) return false;
    uint16_t pc=cpu->pc;
    bool popped=pc==0x343cu || pc==0x343eu;
    bool returned=pc==0x3446u;
    if (!(returned || (pc>=0x3404u && pc<=0x343eu))) return false;
    unsigned depth=returned?3u:popped?0u:1u;
    if ((returned && !s343f(b,cpu->sp,0,0x3403)) ||
        !s343frame(b,cpu,depth,!popped) ||
        (pc==0x343cu && cpu->a!=0x80u) ||
        (pc==0x343eu && b->mpr[2]!=0x80u)) return false;
    TheronV1ColdCpu c=*cpu; uint8_t v,l,h; unsigned n;
    switch(pc) {
    case 0x3446:
        if (!s343s(b,c.sp,0,&l) || !s343s(b,c.sp,1,&h) || l!=3 || h!=0x34)
            return false;
        c.sp=(uint8_t)(c.sp+2u); c.pc=0x3404; n=7; break;
    case 0x3404: c.p|=1u; ++c.pc; n=2; break;
    case 0x3405: case 0x340c: case 0x3413: case 0x341a: case 0x3421:
    case 0x3429: case 0x3430: {
        uint8_t zp=pc==0x3405||pc==0x3413?0x12:pc==0x340c?0x13:
            pc==0x341a?0x0e:pc==0x3421?0x0f:pc==0x3429?0x10:0x11;
        if (!s343r(b,(uint16_t)(0x2000u|zp),&c.a)) return false;
        s343nz(&c,c.a); c.pc+=2; n=4; break;
    }
    case 0x3407: case 0x340e: case 0x341c: case 0x3423: case 0x342b: case 0x3432:
        if (!s343r(b,(pc==0x3407||pc==0x341c||pc==0x342b)?0x3444:0x3445,&v))
            return false;
        s343adc(&c,pc==0x3407||pc==0x340e?(uint8_t)~v:v); c.pc+=3; n=5; break;
    case 0x340a: case 0x3411: case 0x341f: case 0x3426: case 0x342e: case 0x3435: {
        uint8_t zp=pc==0x340a?0x12:pc==0x3411?0x13:pc==0x341f?0x0e:
            pc==0x3426?0x0f:pc==0x342e?0x10:0x11;
        if (!s343w(b,(uint16_t)(0x2000u|zp),c.a)) return false;
        c.pc+=2; n=4; break;
    }
    case 0x3415:
        if (!s343r(b,0x2013,&v)) return false;
        c.a|=v; s343nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x3417: c.pc=(c.p&2u)?0x343b:0x3419; n=(c.p&2u)?4:2; break;
    case 0x3419: case 0x3428: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x3437: ++c.y; s343nz(&c,c.y); ++c.pc; n=2; break;
    case 0x3438: c.pc=0x33b7; n=4; break;
    case 0x343b:
        if (!s343s(b,c.sp,0,&c.a)) return false;
        ++c.sp; s343nz(&c,c.a); ++c.pc; n=4; break;
    case 0x343c:
        if (!theron_v1_scene_cold_bus_set_mpr(b,2,c.a)) return false;
        c.pc+=2; n=5; break;
    case 0x343e:
        if (!s343s(b,c.sp,0,&l) || !s343s(b,c.sp,1,&h) || l!=0x9f || h!=0x4c)
            return false;
        c.sp=(uint8_t)(c.sp+2u); c.pc=0x4ca0; n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}
#endif
