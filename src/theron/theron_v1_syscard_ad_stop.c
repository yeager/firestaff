#include "theron_v1_syscard_ad_stop.h"

static void nz(TheronV1ColdCpu *c)
{ c->p=(uint8_t)((c->p&~0x82u)|(c->a&0x80u)|(c->a ? 0u : 2u)); }

static bool caller(TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,
    uint16_t *ret)
{
    uint8_t lo,hi,op,l,h;
    if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+1u)),&lo) ||
        !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+2u)),&hi))
        return false;
    uint16_t a=(uint16_t)(lo|((uint16_t)hi<<8));
    if (a<0x2202u || a>0xdffeu ||
        !theron_v1_scene_cold_bus_read(b,(uint16_t)(a-2u),&op) ||
        !theron_v1_scene_cold_bus_read(b,(uint16_t)(a-1u),&l) ||
        !theron_v1_scene_cold_bus_read(b,a,&h) ||
        op!=0x20u || l!=0x42u || h!=0xe0u) return false;
    *ret=(uint16_t)(a+1u); return true;
}

/* TRB sets Z from the original A/operand intersection. The other
 * condition bits follow the same HuC6280 convention as the CD owners. */
static bool trb(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint16_t address)
{
    uint8_t v;
    if (!theron_v1_scene_cold_bus_read(b,address,&v) ||
        !theron_v1_scene_cold_bus_write(b,address,(uint8_t)(v&~c->a))) return false;
    c->p=(uint8_t)((c->p&~0xc2u)|(v&0xc0u)|((v&c->a) ? 0u : 2u));
    return true;
}

TheronV1AdStopResult theron_v1_syscard_ad_stop_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!b || !b->bound || !cpu || !cycles || b->mpr[0]!=0xffu ||
        b->mpr[1]!=0xf8u || b->mpr[7]!=0 || (cpu->p&0x28u))
        return THERON_AD_STOP_INVALID;
    uint16_t ret;
    if (!caller(b,cpu,&ret)) return THERON_AD_STOP_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    TheronV1AdStopResult result=THERON_AD_STOP_STEP;
    switch (c.pc) {
    case 0xe042: c.pc=0xf6c1; n=4; break;
    case 0xf6c1: c.a=0x0c; nz(&c); c.pc=0xf6c3; n=2; break;
    case 0xf6c3:
        if (!trb(b,&c,0x1802)) return THERON_AD_STOP_INVALID;
        c.pc=0xf6c6; n=7; break;
    case 0xf6c6: c.a=0x60; nz(&c); c.pc=0xf6c8; n=2; break;
    case 0xf6c8:
        if (!trb(b,&c,0x180d)) return THERON_AD_STOP_INVALID;
        c.pc=0xf6cb; n=7; break;
    case 0xf6cb: case 0xf6ce: case 0xf6d1: case 0xf6d4: case 0xf6d7: {
        uint16_t address=c.pc==0xf6cb ? 0x22a5 : c.pc==0xf6ce ? 0x229d :
            c.pc==0xf6d1 ? 0x229e : c.pc==0xf6d4 ? 0x229f : 0x22a0;
        if (!theron_v1_scene_cold_bus_write(b,address,0)) return THERON_AD_STOP_INVALID;
        c.pc+=3; n=5; break;
    }
    case 0xf6da:
        c.sp=(uint8_t)(c.sp+2u); c.pc=ret; n=7; result=THERON_AD_STOP_RETURN; break;
    default: return THERON_AD_STOP_INVALID;
    }
    *cpu=c; *cycles=n; return result;
}
