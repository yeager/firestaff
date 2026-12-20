#include "theron_v1_syscard_cd_recovery.h"
#include "theron_v1_syscard_cd_seek.h"
#include "theron_v1_syscard_cd_context.h"
#include "theron_v1_syscard_cd_input.h"
static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
    if (!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false;
    --c->sp; return true;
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
    if (theron_v1_syscard_cd_sense_frame(b,sp,off,0xf065)) return true;
    if (theron_v1_syscard_cd_seek_context(b,sp,off,0xedea)) return true;
    /* $ECC6 calls $E900 on the $FE path of $EC05. */
    if (frame(b,sp,off,0xc8,0xec) && frame(b,sp,off+2u,0x42,0x38) &&
        (frame(b,sp,off+4u,0xf7,0x36) ||
         (theron_v1_syscard_cd_stage_bank(b) && frame(b,sp,off+4u,0xfa,0x32))) &&
        frame(b,sp,off+6u,0x41,0x31))
        return true;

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
    return (frame(b,sp,off,0xcf,0x40) && frame(b,sp,off+2u,0x6b,0x40)) ||
        (frame(b,sp,off,0xf7,0xeb) && (frame(b,sp,off+2u,0xa6,0x40) || theron_v1_syscard_cd_save_exec_frame(b,sp,off+2u)));
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v==0 ? 2u : 0u)); }
static void cmp(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~1u)|(c->a>=v ? 1u : 0u)); nz(c,(uint8_t)(c->a-v)); }
TheronV1CdInputResult theron_v1_syscard_cd_input_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!b || !b->bound || !cpu || !cycles || b->mpr[0]!=0xff ||
        b->mpr[1]!=0xf8 || b->mpr[7]!=0 || (cpu->p&0x28u))
        return THERON_CD_INPUT_INVALID;
    bool sub=cpu->pc>=0xea79u && cpu->pc<=0xeabdu;
    if (sub ? !(frame(b,cpu->sp,0,0x57,0xec) && outer(b,cpu->sp,2)) :
        !outer(b,cpu->sp,0)) return THERON_CD_INPUT_INVALID;
    TheronV1ColdCpu c=*cpu;
    uint8_t v,lo,hi;
    unsigned n;
    switch(c.pc) {
    case 0xecc9: cmp(&c,0xc8); c.pc=0xeccb; n=2; break;
    case 0xeccb: c.pc=(c.p&2u) ? 0xeccd : 0xece4; n=(c.p&2u) ? 2 : 4; break;
    case 0xeccd: case 0xece4: case 0xec5c: case 0xec5f:
        *cycles=0; return THERON_CD_INPUT_BOUNDARY;
    case 0xec51: case 0xec58: cmp(&c,0xc8); c.pc+=2; n=2; break;
    case 0xec53: c.pc=(c.p&2u) ? 0xec55 : 0xec5f; n=(c.p&2u) ? 2 : 4; break;
    case 0xec55:
        if (!push(b,&c,0xec) || !push(b,&c,0x57)) return THERON_CD_INPUT_INVALID;
        c.pc=0xea79; n=7; break;
    case 0xec5a: c.pc=(c.p&2u) ? 0xec5c : 0xec5f; n=(c.p&2u) ? 2 : 4; break;
    case 0xea79: case 0xeab5:
        if (!rd(b,0x1800,&c.a)) return THERON_CD_INPUT_INVALID;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0xea7c: case 0xeab8: c.a&=0xf8; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xea7e: case 0xeaba:
        if (!wr(b,0x227a,c.a)) return THERON_CD_INPUT_INVALID;
        c.pc+=3; n=5; break;
    case 0xea81: cmp(&c,0xc8); c.pc=0xea83; n=2; break;
    case 0xea83: c.pc=(c.p&2u) ? 0xea8b : 0xea85; n=(c.p&2u) ? 4 : 2; break;
    case 0xea85: cmp(&c,0xd8); c.pc=0xea87; n=2; break;
    case 0xea87: c.pc=(c.p&2u) ? 0xeabd : 0xea89; n=(c.p&2u) ? 4 : 2; break;
    case 0xea89: c.pc=0xea79; n=4; break;
    case 0xea8b: case 0xeaa4:
        if (c.pc==0xea8b) {
            if (!rd(b,0x20f8,&c.a)) return THERON_CD_INPUT_INVALID;
            nz(&c,c.a); c.pc=0xea8d; n=4;
        } else { --c.a; nz(&c,c.a); c.pc=0xeaa5; n=2; }
        break;
    case 0xea8d: case 0xeaa7:
        if (!rd(b,0x20f9,&v)) return THERON_CD_INPUT_INVALID;
        c.a|=v; nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xea8f: c.pc=(c.p&2u) ? 0xeab5 : 0xea91; n=(c.p&2u) ? 4 : 2; break;
    case 0xea91: c.x=3; nz(&c,c.x); c.pc=0xea93; n=2; break;
    case 0xea93: --c.x; nz(&c,c.x); c.pc=0xea94; n=2; break;
    case 0xea94: c.pc=(c.p&2u) ? 0xea96 : 0xea93; n=(c.p&2u) ? 2 : 4; break;
    case 0xea96: c.y=0; c.pc=0xea97; n=2; break;
    case 0xea97: c.x=8; nz(&c,c.x); c.pc=0xea99; n=2; break;
    case 0xea99:
        if (!rd(b,0x1808,&c.a)) return THERON_CD_INPUT_INVALID;
        nz(&c,c.a); c.pc=0xea9c; n=5; break;
    case 0xea9c:
        if (!rd(b,0x20fa,&lo) || !rd(b,0x20fb,&hi) ||
            !wr(b,(uint16_t)((lo|((uint16_t)hi<<8))+c.y),c.a))
            return THERON_CD_INPUT_INVALID;
        c.pc=0xea9e; n=7; break;
    case 0xea9e:
        if (!rd(b,0x20f8,&c.a)) return THERON_CD_INPUT_INVALID;
        nz(&c,c.a); c.pc=0xeaa0; n=4; break;
    case 0xeaa0: c.pc=(c.p&2u) ? 0xeaa2 : 0xeaa4; n=(c.p&2u) ? 2 : 4; break;
    case 0xeaa2:
        if (!rd(b,0x20f9,&v) || !wr(b,0x20f9,(uint8_t)(v-1u))) return THERON_CD_INPUT_INVALID;
        nz(&c,(uint8_t)(v-1u)); c.pc=0xeaa4; n=6; break;
    case 0xeaa5:
        if (!wr(b,0x20f8,c.a)) return THERON_CD_INPUT_INVALID;
        c.pc=0xeaa7; n=4; break;
    case 0xeaa9: c.pc=(c.p&2u) ? 0xeab5 : 0xeaab; n=(c.p&2u) ? 4 : 2; break;
    case 0xeaab: ++c.y; nz(&c,c.y); c.pc=0xeaac; n=2; break;
    case 0xeaac: c.pc=(c.p&2u) ? 0xeaae : 0xea99; n=(c.p&2u) ? 2 : 4; break;
    case 0xeaae:
        if (!rd(b,0x20fb,&v) || !wr(b,0x20fb,(uint8_t)(v+1u))) return THERON_CD_INPUT_INVALID;
        nz(&c,(uint8_t)(v+1u)); c.pc=0xeab0; n=6; break;
    case 0xeab0: --c.x; nz(&c,c.x); c.pc=0xeab1; n=2; break;
    case 0xeab1: c.pc=(c.p&2u) ? 0xeab3 : 0xea99; n=(c.p&2u) ? 2 : 4; break;
    case 0xeab3: c.pc=0xea79; n=4; break;
    case 0xeabd:
        if (!rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
            !rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi))
            return THERON_CD_INPUT_INVALID;
        c.sp+=2u; c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return THERON_CD_INPUT_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_CD_INPUT_STEP;
}
