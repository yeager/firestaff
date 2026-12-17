#include "theron_v1_startup_transfer.h"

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
{ return rd(b,(uint16_t)(0x2100u|++c->sp),v); }
static bool call(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,
    uint16_t target,uint16_t ret)
{
    if (!push(b,c,(uint8_t)(ret>>8)) || !push(b,c,(uint8_t)ret)) return false;
    c->pc=target; return true;
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v?0u:2u)); }

/* JP Track02 raw sector $4C4 / US $4C5, user +$36..+$54.
 * The $3837/$3838 operand is writable and is patched by $384A/$384F. */
TheronV1StartupTransferResult theron_v1_startup_transfer_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={
        0x73,0x1e,0x20,0xf8,0x20,0x08,0x00,0x60,
        0x44,0x08,0x20,0x09,0xe0,0xc9,0x00,0xd0,0xf7,0x60,
        0xa9,0x1e,0x8d,0x37,0x38,0xa9,0x20,0x8d,0x38,0x38,0x44,0xe2,0x60
    };
    if (!b || !b->bound || !cpu || !cycles || b->mpr[1]!=0xf8u)
        return THERON_STARTUP_TRANSFER_INVALID;
    *cycles=0;
    if (cpu->pc==0xe009u) return THERON_STARTUP_TRANSFER_CD;
    if (cpu->pc<0x3836u || cpu->pc>0x3854u)
        return THERON_STARTUP_TRANSFER_INVALID;
    for (unsigned i=0;i<sizeof code;i++) {
        uint8_t v;
        if (!rd(b,(uint16_t)(0x3836u+i),&v) ||
            (i==1 ? (v!=0x1eu && v!=0x26u) : v!=code[i]))
            return THERON_STARTUP_TRANSFER_INVALID;
    }
    TheronV1ColdCpu c=*cpu;
    unsigned n=0;
    uint8_t lo,hi,v,source;
    switch (c.pc) {
    case 0x3836:
        if (!rd(b,0x3837,&source) || !push(b,&c,c.y) ||
            !push(b,&c,c.a) || !push(b,&c,c.x))
            return THERON_STARTUP_TRANSFER_INVALID;
        for (unsigned i=0;i<8;i++)
            if (!rd(b,(uint16_t)(0x2000u+source+i),&v) ||
                !wr(b,(uint16_t)(0x20f8u+i),v))
                return THERON_STARTUP_TRANSFER_INVALID;
        if (!pop(b,&c,&c.x) || !pop(b,&c,&c.a) || !pop(b,&c,&c.y))
            return THERON_STARTUP_TRANSFER_INVALID;
        c.pc=0x383d; n=65; break;
    case 0x383e:
        if (!call(b,&c,0x3848,0x383f)) return THERON_STARTUP_TRANSFER_INVALID;
        n=8; break;
    case 0x3840:
        if (!call(b,&c,0xe009,0x3842)) return THERON_STARTUP_TRANSFER_INVALID;
        n=7; break;
    case 0x3843:
        c.p=(uint8_t)(c.p|1u); nz(&c,c.a); c.pc=0x3845; n=2; break;
    case 0x3845:
        if (!(c.p&2u)) { c.pc=0x383e; n=4; }
        else { c.pc=0x3847; n=2; }
        break;
    case 0x3848: c.a=0x1e; nz(&c,c.a); c.pc=0x384a; n=2; break;
    case 0x384a:
        if (!wr(b,0x3837,c.a)) return THERON_STARTUP_TRANSFER_INVALID;
        c.pc=0x384d; n=5; break;
    case 0x384d: c.a=0x20; nz(&c,c.a); c.pc=0x384f; n=2; break;
    case 0x384f:
        if (!wr(b,0x3838,c.a)) return THERON_STARTUP_TRANSFER_INVALID;
        c.pc=0x3852; n=5; break;
    case 0x3852:
        if (!call(b,&c,0x3836,0x3853)) return THERON_STARTUP_TRANSFER_INVALID;
        n=8; break;
    case 0x383d: case 0x3847: case 0x3854:
        if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return THERON_STARTUP_TRANSFER_INVALID;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7;
        *cpu=c; *cycles=n;
        return cpu->pc==0x3840 && lo==0x3f && hi==0x38 ?
            THERON_STARTUP_TRANSFER_STEP :
            (lo==0x3f && hi==0x38) ? THERON_STARTUP_TRANSFER_STEP :
            /* Only the outer RTS transfers ownership to its caller. */
            (cpu->pc==0x3854 || cpu->pc==0x383d) ? THERON_STARTUP_TRANSFER_STEP :
            THERON_STARTUP_TRANSFER_RETURN;
    default: return THERON_STARTUP_TRANSFER_INVALID;
    }
    *cpu=c; *cycles=n;
    return THERON_STARTUP_TRANSFER_STEP;
}
