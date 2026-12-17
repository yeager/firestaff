#include "theron_v1_startup_far_return.h"
static uint16_t stack(uint8_t sp,unsigned n)
{ return (uint16_t)(0x2100u|(uint8_t)(sp+n)); }
static bool pair(const TheronV1HostCpuIrqBus *b,uint8_t sp,unsigned n,uint16_t v)
{
    return b->peek(b->context,stack(sp,n))==(uint8_t)v &&
        b->peek(b->context,stack(sp,n+1u))==(uint8_t)(v>>8u);
}
static uint8_t pull(TheronV1SystemIrq1Cpu *c,const TheronV1HostCpuIrqBus *b)
{ ++c->core.sp; return b->read(b->context,stack(c->core.sp,0)); }
static void nz(TheronV1SystemIrq1Cpu *c)
{ c->core.p=(uint8_t)((c->core.p&~0x82u)|(c->a&0x80u)|(c->a?0u:2u)); }
TheronV1StartupFarReturn theron_v1_startup_far_return_step(
    const TheronV1StartupFarSource *s,uint8_t saved,TheronV1SystemIrq1Cpu *c,
    uint8_t mpr[8],const TheronV1HostCpuIrqBus *b)
{
    static const uint8_t code[]={0x85,0xd8,0x68,0x53,0x40,0xa5,0xd8,0x60};
    if(!s || s->tag!=UINT32_C(0x46524152) || !c || !mpr || mpr[2]!=0x68u ||
       (c->core.p&0x20u) || !b || !b->peek || !b->read || !b->write)
        return THERON_START_FRET_INVALID;
    uint16_t base=s->jp?0x4622u:0x4628u, caller=s->jp?0x41e2u:0x41e5u;
    unsigned off=(uint16_t)(c->core.pc-base);
    if(off!=0 && off!=2 && off!=3 && off!=5 && off!=7) return THERON_START_FRET_INVALID;
    if(mpr[6]!=(off<=3?0x6du:saved)) return THERON_START_FRET_INVALID;
    for(unsigned i=0;i<sizeof code;++i)
        if(s->wrapper[0x45u+i]!=code[i] || b->peek(b->context,(uint16_t)(base+i))!=code[i])
            return THERON_START_FRET_INVALID;
    uint8_t sp=c->core.sp;
    if(off<=2) {
        if(b->peek(b->context,stack(sp,1))!=saved || !pair(b,sp,2,caller))
            return THERON_START_FRET_INVALID;
    } else if(!pair(b,sp,1,caller)) return THERON_START_FRET_INVALID;
    switch(off) {
    case 0: b->write(b->context,0x20d8u,c->a); c->core.pc+=2; break;
    case 2: c->a=pull(c,b); nz(c); c->core.pc++; break;
    case 3:
        if(c->a!=saved) return THERON_START_FRET_INVALID;
        mpr[6]=c->a; c->core.pc+=2; break;
    case 5: c->a=b->read(b->context,0x20d8u); nz(c); c->core.pc+=2; break;
    case 7: {
        uint16_t ret=pull(c,b); ret|=(uint16_t)pull(c,b)<<8u;
        c->core.pc=(uint16_t)(ret+1u); return THERON_START_FRET_CALLER;
    }
    default: return THERON_START_FRET_INVALID;
    }
    return THERON_START_FRET_STEP;
}
