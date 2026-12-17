#include "theron_v1_cold_stage2_psg_return.h"
#include <string.h>

static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool stack_at(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned offset,uint8_t *v)
{ return rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+offset)),v); }
static bool frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned offset,uint8_t lo,uint8_t hi)
{
    uint8_t x,y;
    return stack_at(b,sp,offset+1,&x) && stack_at(b,sp,offset+2,&y) && x==lo && y==hi;
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v==0 ? 2u : 0u)); }
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{
    if (!stack_at(b,c->sp,1,v)) return false;
    ++c->sp; return true;
}
TheronStage2PsgReturnResult theron_v1_cold_stage2_psg_return_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t game[]={0x20,0xd8,0xe0,0x78};
    uint8_t live[sizeof game],v;
    if (!b || !b->bound || !cpu || !cycles || b->mpr[0]!=0xff ||
        b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 || b->mpr[7]!=0 ||
        (cpu->p&0x20u)) return THERON_STAGE2_PSG_RETURN_INVALID;
    for (unsigned i=0;i<sizeof live;i++)
        if (!rd(b,(uint16_t)(0x4018u+i),&live[i])) return THERON_STAGE2_PSG_RETURN_INVALID;
    if (memcmp(game,live,sizeof game)) return THERON_STAGE2_PSG_RETURN_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned outer,bank;
    switch (c.pc) {
    case 0xc019: case 0xc01b: case 0xc01d: case 0xc020: case 0xc022:
    case 0xc024: case 0xc026: case 0xc029:
        outer=5; bank=2;
        if (!frame(b,c.sp,0,0x21,0xfe) ||
            !stack_at(b,c.sp,3,&v) || v!=0x84) return THERON_STAGE2_PSG_RETURN_INVALID;
        break;
    case 0xfe22: case 0xfe23:
        outer=3; bank=2;
        if (!stack_at(b,c.sp,1,&v) || v!=0x84) return THERON_STAGE2_PSG_RETURN_INVALID;
        break;
    case 0xfe24: outer=2; bank=2; break;
    case 0xfe26: case 0xfe27: outer=2; bank=0x84; break;
    case 0xfe28: outer=1; bank=0x84; break;
    case 0xfe29: outer=0; bank=0x84; break;
    case 0x401b:
        if (b->mpr[6]!=0x84) return THERON_STAGE2_PSG_RETURN_INVALID;
        *cycles=0; return THERON_STAGE2_PSG_RETURN_BOUNDARY;
    default: return THERON_STAGE2_PSG_RETURN_INVALID;
    }
    if (b->mpr[6]!=bank || !frame(b,c.sp,outer,0x1a,0x40))
        return THERON_STAGE2_PSG_RETURN_INVALID;
    unsigned n;
    switch (c.pc) {
    case 0xc019: case 0xc020:
        if (!rd(b,0x20e7,&v)) return THERON_STAGE2_PSG_RETURN_INVALID;
        c.a=v; nz(&c,v); c.pc=c.pc==0xc019 ? 0xc01b : 0xc022; n=4; break;
    case 0xc01b:
        c.pc=(c.p&0x80u) ? 0xc020 : 0xc01d; n=(c.p&0x80u) ? 4 : 2; break;
    case 0xc01d:
        *cycles=0; return THERON_STAGE2_PSG_RETURN_BOUNDARY; /* JSR $C221 */
    case 0xc022: c.a&=1u; nz(&c,c.a); c.pc=0xc024; n=2; break;
    case 0xc024:
        c.pc=(c.p&2u) ? 0xc026 : 0xc029; n=(c.p&2u) ? 2 : 4; break;
    case 0xc026:
        if (!theron_v1_scene_cold_bus_write(b,0x0c01,0))
            return THERON_STAGE2_PSG_RETURN_INVALID;
        c.pc=0xc029; n=5; break;
    case 0xc029: c.sp=(uint8_t)(c.sp+2u); c.pc=0xfe22; n=7; break;
    case 0xfe22: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    case 0xfe23:
        if (!pop(b,&c,&c.a)) return THERON_STAGE2_PSG_RETURN_INVALID;
        nz(&c,c.a); ++c.pc; n=4; break;
    case 0xfe24:
        if (c.a!=0x84 || !theron_v1_scene_cold_bus_set_mpr(b,6,c.a))
            return THERON_STAGE2_PSG_RETURN_INVALID;
        c.pc=0xfe26; n=5; break;
    case 0xfe26: c.a=c.y; nz(&c,c.a); ++c.pc; n=2; break;
    case 0xfe27:
        if (!pop(b,&c,&c.y)) return THERON_STAGE2_PSG_RETURN_INVALID;
        nz(&c,c.y); ++c.pc; n=4; break;
    case 0xfe28:
        if (!pop(b,&c,&c.x)) return THERON_STAGE2_PSG_RETURN_INVALID;
        nz(&c,c.x); ++c.pc; n=4; break;
    case 0xfe29: c.sp=(uint8_t)(c.sp+2u); c.pc=0x401b; n=7; break;
    default: return THERON_STAGE2_PSG_RETURN_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_STAGE2_PSG_RETURN_STEP;
}
