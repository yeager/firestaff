#include "theron_v1_syscard_cd_seek.h"
#include "theron_v1_syscard_cd_context.h"
#include "theron_v1_syscard_cd_recovery.h"
#include "theron_v1_syscard_cdda_play_prefix.h"
#include "theron_v1_syscard_cdda_pause_prefix.h"
#include "theron_v1_syscard_cd_select.h"

static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,uint8_t lo,uint8_t hi)
{
    uint8_t x,y;
    return rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+1u)),&x) &&
        rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+2u)),&y) && x==lo && y==hi;
}
static bool cd_frame(TheronV1SceneColdMappedBus *b,uint8_t sp)
{
    if ((frame(b,sp,0,0x50,0xec) || frame(b,sp,0,0xc8,0xec)) &&
        theron_v1_syscard_cd_service_context(b,sp,2)) return true;
    if (theron_v1_syscard_cd_seek_context(b,sp,0,0xedea)) return true;
    if (theron_v1_syscard_ad_child(b,sp,0,0xf3ca)) return true;
    if (theron_v1_syscard_cd_sense_frame(b,sp,0,0xf065)) return true;
    if (theron_v1_syscard_cdda_play_context(b,sp,0)) return true;
    if (frame(b,sp,0,0xd1,0xef) && theron_v1_syscard_cdda_pause_context(b,sp,2)) return true;
    if (frame(b,sp,0,0xb1,0xef) && theron_v1_syscard_cdda_pause_caller(b,sp,2)) return true;
    if (frame(b,sp,0,0x50,0xec) && frame(b,sp,2,0x42,0x38) &&
        (frame(b,sp,4,0x40,0x48) ||
         (theron_v1_syscard_cd_stage_bank(b) &&
          frame(b,sp,4,0xfa,0x32) && frame(b,sp,6,0x41,0x31)))) return true;
    /* $ECC6 calls $E900 on the $FE path of $EC05. */
    if (frame(b,sp,0,0xc8,0xec) && frame(b,sp,2,0x42,0x38) &&
        (frame(b,sp,4,0xf7,0x36) ||
         (theron_v1_syscard_cd_stage_bank(b) && frame(b,sp,4,0xfa,0x32))) &&
        frame(b,sp,6,0x41,0x31)) return true;

    /* $EC50 inside the descriptor's $3840/$36F5/$313F calls. */
    if (frame(b,sp,0,0x50,0xec) && frame(b,sp,2,0x42,0x38) &&
        (frame(b,sp,4,0xf7,0x36) ||
         (theron_v1_syscard_cd_stage_bank(b) && frame(b,sp,4,0xfa,0x32))) &&
        frame(b,sp,6,0x41,0x31)) return true;

    if (frame(b,sp,0,0x50,0xec) && frame(b,sp,2,0xc9,0x2c) &&
        frame(b,sp,4,0x08,0xe2) && frame(b,sp,6,0x1c,0xe1)) return true;

    if (frame(b,sp,0,0x50,0xec) && frame(b,sp,2,0xa3,0xe1) &&
        frame(b,sp,4,0x1c,0xe1)) return true;

    if (frame(b,sp,0,0x08,0xf0))
        return frame(b,sp,2,0xa8,0xeb) && frame(b,sp,4,0xe2,0x81) &&
            frame(b,sp,6,0x11,0x80) && frame(b,sp,8,0x13,0x40);
    return frame(b,sp,0,0x50,0xec) &&
        ((frame(b,sp,2,0xcf,0x40) && frame(b,sp,4,0x6b,0x40)) ||
         (frame(b,sp,2,0xf7,0xeb) && (frame(b,sp,4,0xa6,0x40) || theron_v1_syscard_cd_save_exec_frame(b,sp,4))) ||
         (frame(b,sp,2,0xe2,0x81) && frame(b,sp,4,0x11,0x80) &&
          frame(b,sp,6,0x13,0x40)));
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v==0 ? 2u : 0u)); }
static void compare(TheronV1ColdCpu *c,uint8_t v)
{
    c->p=(uint8_t)((c->p&~1u)|(c->a>=v ? 1u : 0u));
    nz(c,(uint8_t)(c->a-v));
}
static void bit_test(TheronV1ColdCpu *c,uint8_t v,uint8_t mask)
{
    c->p=(uint8_t)((c->p&~0xc2u)|(v&0xc0u)|((v&mask) ? 0u : 2u));
}
TheronV1CdSelectResult theron_v1_syscard_cd_select_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!b || !b->bound || !cpu || !cycles || b->mpr[0]!=0xff ||
        b->mpr[1]!=0xf8 || b->mpr[7]!=0 || (cpu->p&0x28u) ||
        !cd_frame(b,cpu->sp))
        return THERON_CD_SELECT_INVALID;
    TheronV1ColdCpu c=*cpu;
    uint8_t v;
    unsigned n;
    switch (c.pc) {
    case 0xe908: case 0xe933: case 0xe985: case 0xe98a:
        *cycles=0; return THERON_CD_SELECT_BOUNDARY;
    case 0xe913: c.a=0x60; nz(&c,c.a); c.pc=0xe915; n=2; break;
    case 0xe915:
        if (!rd(b,0x1802,&v) || !wr(b,0x1802,(uint8_t)(v&~c.a)))
            return THERON_CD_SELECT_INVALID;
        /* TRB sets Z from the cleared result and N/V from memory. */
        c.p=(uint8_t)((c.p&~0xc2u)|(v&0xc0u)|((v&~c.a) ? 0u : 2u));
        c.pc=0xe918; n=7; break;
    case 0xe918:
        if (!wr(b,0x1800,c.a)) return THERON_CD_SELECT_INVALID;
        c.pc=0xe91b; n=5; break;
    case 0xe91b: c.x=0x95; nz(&c,c.x); c.pc=0xe91d; n=2; break;
    case 0xe91d: c.a=0xed; nz(&c,c.a); c.pc=0xe91f; n=2; break;
    case 0xe91f: --c.a; nz(&c,c.a); c.pc=0xe920; n=2; break;
    case 0xe920: c.pc=(c.p&2u) ? 0xe922 : 0xe91f; n=(c.p&2u) ? 2 : 4; break;
    case 0xe922: case 0xe923: case 0xe924: case 0xe954:
        ++c.pc; n=2; break;
    case 0xe925: --c.x; nz(&c,c.x); c.pc=0xe926; n=2; break;
    case 0xe926: c.pc=(c.p&2u) ? 0xe928 : 0xe91d; n=(c.p&2u) ? 2 : 4; break;
    case 0xe928: c.a=0xff; nz(&c,c.a); c.pc=0xe92a; n=2; break;
    case 0xe92a:
        if (!wr(b,0x1801,c.a)) return THERON_CD_SELECT_INVALID;
        c.pc=0xe92d; n=5; break;
    case 0xe92d: case 0xe936: case 0xe93c:
        if (!rd(b,0x1800,&v)) return THERON_CD_SELECT_INVALID;
        bit_test(&c,v,c.pc==0xe93c ? 0x80 : 0x40);
        c.pc+=4; n=8; break;
    case 0xe931: c.pc=(c.p&2u) ? 0xe908 : 0xe933; n=(c.p&2u) ? 4 : 2; break;
    case 0xe93a: c.pc=(c.p&2u) ? 0xe93c : 0xe936; n=(c.p&2u) ? 2 : 4; break;
    case 0xe940: c.pc=(c.p&2u) ? 0xe942 : 0xe936; n=(c.p&2u) ? 2 : 4; break;
    case 0xe942: c.pc=0xe908; n=4; break;
    case 0xe94f: c.a=0x5a; nz(&c,c.a); c.pc=0xe951; n=2; break;
    case 0xe951: --c.a; nz(&c,c.a); c.pc=0xe952; n=2; break;
    case 0xe952: c.pc=(c.p&2u) ? 0xe954 : 0xe951; n=(c.p&2u) ? 2 : 4; break;
    case 0xe955: --c.x; nz(&c,c.x); c.pc=0xe956; n=2; break;
    case 0xe956: c.pc=(c.p&2u) ? 0xe958 : 0xe948; n=(c.p&2u) ? 2 : 4; break;
    case 0xe958: c.pc=0xe908; n=4; break;
    case 0xe948:
        if (!rd(b,0x1800,&c.a)) return THERON_CD_SELECT_INVALID;
        nz(&c,c.a); c.pc=0xe94b; n=5; break;
    case 0xe94b: c.a&=0x40; nz(&c,c.a); c.pc=0xe94d; n=2; break;
    case 0xe94d: c.pc=(c.p&2u) ? 0xe94f : 0xe95a; n=(c.p&2u) ? 2 : 4; break;
    case 0xe95a:
        if (!wr(b,0x227a,0)) return THERON_CD_SELECT_INVALID;
        c.pc=0xe95d; n=5; break;
    case 0xe95d: c.x=0; c.pc=0xe95e; n=2; break;
    case 0xe95e:
        if (!rd(b,0x1800,&c.a)) return THERON_CD_SELECT_INVALID;
        nz(&c,c.a); c.pc=0xe961; n=5; break;
    case 0xe961: c.a&=0xf8; nz(&c,c.a); c.pc=0xe963; n=2; break;
    case 0xe963:
        if (!wr(b,0x227a,c.a)) return THERON_CD_SELECT_INVALID;
        c.pc=0xe966; n=5; break;
    case 0xe966: compare(&c,0xd0); c.pc=0xe968; n=2; break;
    case 0xe968: c.pc=(c.p&2u) ? 0xe97a : 0xe96a; n=(c.p&2u) ? 4 : 2; break;
    case 0xe96a: c.a&=0xb8; nz(&c,c.a); c.pc=0xe96c; n=2; break;
    case 0xe96c: compare(&c,0x98); c.pc=0xe96e; n=2; break;
    case 0xe96e: c.pc=(c.p&2u) ? 0xe98a : 0xe970; n=(c.p&2u) ? 4 : 2; break;
    case 0xe970: compare(&c,0x88); c.pc=0xe972; n=2; break;
    case 0xe972: c.pc=(c.p&2u) ? 0xe98a : 0xe974; n=(c.p&2u) ? 4 : 2; break;
    case 0xe974: compare(&c,0x80); c.pc=0xe976; n=2; break;
    case 0xe976: c.pc=(c.p&2u) ? 0xe98a : 0xe978; n=(c.p&2u) ? 4 : 2; break;
    case 0xe978: c.pc=0xe95e; n=4; break;
    case 0xe97a:
        if (!rd(b,(uint16_t)(0x224cu+c.x),&c.a)) return THERON_CD_SELECT_INVALID;
        nz(&c,c.a); c.pc=0xe97d; n=5; break;
    case 0xe97d: ++c.x; nz(&c,c.x); c.pc=0xe97e; n=2; break;
    case 0xe97e:
        if (!wr(b,0x1801,c.a)) return THERON_CD_SELECT_INVALID;
        c.pc=0xe981; n=5; break;
    case 0xe981: case 0xe982: case 0xe983: case 0xe984:
        ++c.pc; n=2; break;
    default: return THERON_CD_SELECT_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_CD_SELECT_STEP;
}
