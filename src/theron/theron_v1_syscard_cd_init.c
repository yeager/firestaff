#include "theron_v1_syscard_cd_context.h"
#include "theron_v1_syscard_cd_init.h"
static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
    if (!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false;
    --c->sp; return true;
}
static bool pull(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{
    if (!rd(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+1u)),v)) return false;
    ++c->sp; return true;
}
static bool rts(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{
    uint8_t lo,hi;
    if (!pull(b,c,&lo) || !pull(b,c,&hi)) return false;
    c->pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); return true;
}
static bool call(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint16_t dest)
{
    uint16_t ret=(uint16_t)(c->pc+2u);
    if (!push(b,c,(uint8_t)(ret>>8)) || !push(b,c,(uint8_t)ret)) return false;
    c->pc=dest; return true;
}
static bool frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,uint8_t lo,uint8_t hi)
{
    uint8_t x,y;
    return rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+1u)),&x) &&
        rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+2u)),&y) && x==lo && y==hi;
}
static bool outer(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off)
{
    if (theron_v1_syscard_cd_save_boot_context(b,sp,off)) return true;
    if (theron_v1_syscard_cd_service_context(b,sp,off)) return true;
    /* $3840 calls $E009. The descriptor caller is $36F5 ->
     * $383E, itself called by $313F -> $36CC. Check every frame. */
    if (frame(b,sp,off,0x42,0x38) && frame(b,sp,off+2u,0xf7,0x36) &&
        frame(b,sp,off+4u,0x41,0x31)) return true;

    /* $383E called by $483E or the banked $32F8 path. */
    if (frame(b,sp,off,0x42,0x38) && (frame(b,sp,off+2u,0x40,0x48) ||
         (theron_v1_syscard_cd_stage_bank(b) &&
          frame(b,sp,off+2u,0xfa,0x32) && frame(b,sp,off+4u,0x41,0x31))))
        return true;

    /* Cold game loader: JSR $E009, inside $2B26, inside $E11D. */
    if (frame(b,sp,off,0x50,0xec) && frame(b,sp,off+2u,0xc9,0x2c) &&
        frame(b,sp,off+4u,0x08,0xe2) && frame(b,sp,off+6u,0x1c,0xe1)) return true;

    if (frame(b,sp,off,0xc9,0x2c) && frame(b,sp,off+2u,0x08,0xe2) &&
        frame(b,sp,off+4u,0x1c,0xe1)) return true;

    if (frame(b,sp,off,0xa3,0xe1) && frame(b,sp,off+2u,0x1c,0xe1))
        return true;
    return (frame(b,sp,off,0xa8,0xeb) && frame(b,sp,off+2u,0xe2,0x81) &&
            frame(b,sp,off+4u,0x11,0x80) && frame(b,sp,off+6u,0x13,0x40)) ||
        (frame(b,sp,off,0xe2,0x81) && frame(b,sp,off+2u,0x11,0x80) &&
            frame(b,sp,off+4u,0x13,0x40)) ||
        (frame(b,sp,off,0xcf,0x40) && frame(b,sp,off+2u,0x6b,0x40)) ||
        (frame(b,sp,off,0xf7,0xeb) && (frame(b,sp,off+2u,0xa6,0x40) || theron_v1_syscard_cd_save_exec_frame(b,sp,off+2u)));
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v==0 ? 2u : 0u)); }
TheronV1CdInitResult theron_v1_syscard_cd_init_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!b || !b->bound || !cpu || !cycles || b->mpr[0]!=0xff ||
        b->mpr[1]!=0xf8 || b->mpr[7]!=0 || (cpu->p&0x28u))
        return THERON_CD_INIT_INVALID;
    uint16_t pc=cpu->pc;
    bool valid;
    if (pc==0xf104u) valid=frame(b,cpu->sp,0,0x15,0xec) && outer(b,cpu->sp,2);
    else if (pc>=0xf309u && pc<=0xf317u) {
        unsigned off=pc==0xf309u || pc==0xf317u ? 0u :
            pc==0xf30au || pc==0xf316u ? 1u : 2u;
        valid=(frame(b,cpu->sp,off,0x0a,0xec) || frame(b,cpu->sp,off,0xf3,0xef)) &&
            outer(b,cpu->sp,off+2u);
    } else if (pc>=0xf0eeu && pc<=0xf0f8u) {
        unsigned off=pc==0xf0eeu || pc==0xf0f8u ? 0u : 1u;
        valid=(frame(b,cpu->sp,off,0x0d,0xec) || frame(b,cpu->sp,off,0xf6,0xef)) &&
            outer(b,cpu->sp,off+2u);
    } else valid=outer(b,cpu->sp,0);
    if (!valid) return THERON_CD_INIT_INVALID;
    if (pc==0xf104u) {
        if (!frame(b,cpu->sp,0,0x15,0xec) || !outer(b,cpu->sp,2))
            return THERON_CD_INIT_INVALID;
        *cycles=0; return THERON_CD_INIT_READY;
    }
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(c.pc) {
    case 0xe009: c.pc=0xec05; n=4; break;
    case 0xec05:
        if (!wr(b,0x2273,0)) return THERON_CD_INIT_INVALID;
        c.pc=0xec08; n=5; break;
    case 0xec08: if (!call(b,&c,0xf309)) return THERON_CD_INIT_INVALID; n=7; break;
    case 0xec0b: if (!call(b,&c,0xf0ee)) return THERON_CD_INIT_INVALID; n=7; break;
    case 0xec0e: c.a=8; nz(&c,c.a); c.pc=0xec10; n=2; break;
    case 0xec10:
        if (!wr(b,0x224c,c.a)) return THERON_CD_INIT_INVALID;
        c.pc=0xec13; n=5; break;
    case 0xec13: if (!call(b,&c,0xf104)) return THERON_CD_INIT_INVALID; n=7; break;
    case 0xf309: if (!push(b,&c,c.x)) return THERON_CD_INIT_INVALID; c.pc=0xf30a; n=3; break;
    case 0xf30a: if (!push(b,&c,c.a)) return THERON_CD_INIT_INVALID; c.pc=0xf30b; n=3; break;
    case 0xf30b: c.x=7; nz(&c,c.x); c.pc=0xf30d; n=2; break;
    case 0xf30d:
        if (!rd(b,(uint16_t)(0x20f8u+c.x),&c.a)) return THERON_CD_INIT_INVALID;
        nz(&c,c.a); c.pc=0xf30f; n=4; break;
    case 0xf30f:
        if (!wr(b,(uint16_t)(0x2260u+c.x),c.a)) return THERON_CD_INIT_INVALID;
        c.pc=0xf312; n=5; break;
    case 0xf312: --c.x; nz(&c,c.x); c.pc=0xf313; n=2; break;
    case 0xf313: c.pc=(c.p&0x80u) ? 0xf315 : 0xf30d; n=(c.p&0x80u) ? 2 : 4; break;
    case 0xf315: if (!pull(b,&c,&c.a)) return THERON_CD_INIT_INVALID; nz(&c,c.a); c.pc=0xf316; n=4; break;
    case 0xf316: if (!pull(b,&c,&c.x)) return THERON_CD_INIT_INVALID; nz(&c,c.x); c.pc=0xf317; n=4; break;
    case 0xf317: if (!rts(b,&c)) return THERON_CD_INIT_INVALID; n=7; break;
    case 0xf0ee: if (!push(b,&c,c.x)) return THERON_CD_INIT_INVALID; c.pc=0xf0ef; n=3; break;
    case 0xf0ef: c.x=9; nz(&c,c.x); c.pc=0xf0f1; n=2; break;
    case 0xf0f1:
        if (!wr(b,(uint16_t)(0x224cu+c.x),0)) return THERON_CD_INIT_INVALID;
        c.pc=0xf0f4; n=5; break;
    case 0xf0f4: --c.x; nz(&c,c.x); c.pc=0xf0f5; n=2; break;
    case 0xf0f5: c.pc=(c.p&2u) ? 0xf0f7 : 0xf0f1; n=(c.p&2u) ? 2 : 4; break;
    case 0xf0f7: if (!pull(b,&c,&c.x)) return THERON_CD_INIT_INVALID; nz(&c,c.x); c.pc=0xf0f8; n=4; break;
    case 0xf0f8: if (!rts(b,&c)) return THERON_CD_INIT_INVALID; n=7; break;
    default: return THERON_CD_INIT_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_CD_INIT_STEP;
}
