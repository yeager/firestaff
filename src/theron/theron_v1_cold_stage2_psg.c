#include "theron_v1_cold_stage2_psg.h"
#include <string.h>

static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
    if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c->sp),v)) return false;
    --c->sp; return true;
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v==0 ? 2u : 0u)); }
static bool frame(TheronV1SceneColdMappedBus *b,uint8_t sp,uint8_t lo,uint8_t hi)
{
    uint8_t x,y;
    return rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+1u)),&x) &&
        rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+2u)),&y) && x==lo && y==hi;
}
TheronStage2PsgResult theron_v1_cold_stage2_psg_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xa9,1,0x85,0xff,0x20,0xd8,0xe0};
    uint8_t live[sizeof code],v;
    if (!b || !b->bound || !cpu || !cycles || b->mpr[0]!=0xff ||
        b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 || b->mpr[7]!=0 ||
        (cpu->p&0x20u)) return THERON_STAGE2_PSG_INVALID;
    for (unsigned i=0;i<sizeof live;i++)
        if (!rd(b,(uint16_t)(0x4014u+i),&live[i])) return THERON_STAGE2_PSG_INVALID;
    if (memcmp(code,live,sizeof code)) return THERON_STAGE2_PSG_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    if ((c.pc>=0xfe0cu && c.pc<=0xfe2au) || c.pc==0xc019u) {
        unsigned offset=c.pc==0xc019u ? 5u : c.pc==0xfe0cu ? 0u : c.pc==0xfe0du ? 1u :
            c.pc<=0xfe10u ? 2u : c.pc<=0xfe1fu ? 3u : 5u;
        uint8_t expected_bank=c.pc!=0xc019u && c.pc<=0xfe13u ? 0x84u : 2u;
        if (b->mpr[6]!=expected_bank ||
            !frame(b,(uint8_t)(c.sp+offset),0x1a,0x40))
            return THERON_STAGE2_PSG_INVALID;
    }
    /* Before TAM the original MPR6 is $84. After it, bank $02 is
     * needed for the indirect target. Stack frames remain live. */
    switch (c.pc) {
    case 0x4018:
        if (b->mpr[6]!=0x84 || !rd(b,0x20ff,&v) || v!=1)
            return THERON_STAGE2_PSG_INVALID;
        if (!push(b,&c,0x40) || !push(b,&c,0x1a)) return THERON_STAGE2_PSG_INVALID;
        c.pc=0xe0d8; n=7; break;
    case 0xe0d8:
        if (b->mpr[6]!=0x84 || !frame(b,c.sp,0x1a,0x40)) return THERON_STAGE2_PSG_INVALID;
        c.pc=0xfe0c; n=4; break;
    case 0xfe0c:
        if (b->mpr[6]!=0x84 || !frame(b,c.sp,0x1a,0x40) || !push(b,&c,c.x))
            return THERON_STAGE2_PSG_INVALID;
        ++c.pc; n=3; break;
    case 0xfe0d:
        if (b->mpr[6]!=0x84 || !push(b,&c,c.y)) return THERON_STAGE2_PSG_INVALID;
        ++c.pc; n=3; break;
    case 0xfe0e: c.a=b->mpr[6]; c.pc=0xfe10; n=4; break; /* TMA */
    case 0xfe10:
        if (!push(b,&c,c.a)) return THERON_STAGE2_PSG_INVALID;
        ++c.pc; n=3; break;
    case 0xfe11: c.a=2; nz(&c,c.a); c.pc=0xfe13; n=2; break;
    case 0xfe13:
        if (c.a!=2 || !theron_v1_scene_cold_bus_set_mpr(b,6,c.a))
            return THERON_STAGE2_PSG_INVALID;
        c.pc=0xfe15; n=5; break;
    case 0xfe15:
        if (b->mpr[6]!=2 || !rd(b,0x20ff,&v) || v!=1)
            return THERON_STAGE2_PSG_INVALID;
        c.a=v; nz(&c,c.a); c.pc=0xfe17; n=4; break;
    case 0xfe17:
        if (c.a!=1) return THERON_STAGE2_PSG_INVALID;
        c.p&=(uint8_t)~1u; nz(&c,(uint8_t)(c.a-0x15u));
        c.pc=0xfe19; n=2; break;
    case 0xfe19:
        if ((c.p&1u) || !(c.p&0x80u)) return THERON_STAGE2_PSG_INVALID;
        c.pc=0xfe1b; n=2; break; /* BCS not taken */
    case 0xfe1b:
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a=(uint8_t)(c.a<<1);
        nz(&c,c.a); ++c.pc; n=2; break;
    case 0xfe1c: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 0xfe1d:
        if (!rd(b,0x20f8,&v)) return THERON_STAGE2_PSG_INVALID;
        c.a=v; nz(&c,c.a); c.pc=0xfe1f; n=4; break;
    case 0xfe1f:
        if (c.x!=2 || !push(b,&c,0xfe) || !push(b,&c,0x21))
            return THERON_STAGE2_PSG_INVALID;
        c.pc=0xfe2a; n=7; break;
    case 0xfe2a:
        if (b->mpr[6]!=2 || c.x!=2 || !frame(b,c.sp,0x21,0xfe))
            return THERON_STAGE2_PSG_INVALID;
        /* System Card table at $FE2D + X selects $C019. */
        c.pc=0xc019; n=7; break;
    case 0xc019: *cycles=0; return THERON_STAGE2_PSG_BOUNDARY;
    default: return THERON_STAGE2_PSG_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_STAGE2_PSG_STEP;
}
