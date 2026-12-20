#include "theron_v1_syscard_cd_seek.h"
#include "theron_v1_syscard_cd_context.h"
#include "theron_v1_syscard_cd_recovery.h"
#include "theron_v1_syscard_cdda_play_prefix.h"
#include "theron_v1_syscard_cdda_pause_prefix.h"
#include "theron_v1_syscard_cd_finish.h"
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
    if (theron_v1_syscard_cd_seek_context(b,sp,off,0xedf1)) return true;
    if (theron_v1_syscard_cd_seek_context(b,sp,off,0xedea)) return true;
    if (theron_v1_syscard_cdda_play_caller(b,sp,off)) return true;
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
    return (frame(b,sp,off,0xa8,0xeb) && frame(b,sp,off+2u,0xe2,0x81) &&
            frame(b,sp,off+4u,0x11,0x80) && frame(b,sp,off+6u,0x13,0x40)) ||
        (frame(b,sp,off,0xcf,0x40) && frame(b,sp,off+2u,0x6b,0x40)) ||
        (frame(b,sp,off,0xf7,0xeb) && (frame(b,sp,off+2u,0xa6,0x40) || theron_v1_syscard_cd_save_exec_frame(b,sp,off+2u)));
}
static bool statusframe(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off)
{ return theron_v1_syscard_cd_seek_context(b,sp,off,0xedf4) || theron_v1_syscard_ad_child(b,sp,off,0xf3e2) || theron_v1_syscard_cd_sense_frame(b,sp,off,0xf07d) || (frame(b,sp,off,0xe1,0xef) && theron_v1_syscard_cdda_pause_context(b,sp,off+2u)) ||
    (frame(b,sp,off,0xb4,0xef) && theron_v1_syscard_cdda_pause_caller(b,sp,off+2u)) ||
    ((frame(b,sp,off,0x61,0xec) || frame(b,sp,off,0x45,0xee) || frame(b,sp,off,0xf1,0xee) || frame(b,sp,off,0xe6,0xec) ||
    frame(b,sp,off,0x18,0xf0)) && outer(b,sp,off+2u)); }
static bool waitframe(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off)
{ return frame(b,sp,off,0xd5,0xe9) && statusframe(b,sp,off+2u); }
static bool poppc(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{
    uint8_t lo,hi;
    if (!rd(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+1u)),&lo) ||
        !rd(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+2u)),&hi)) return false;
    c->sp+=2u; c->pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); return true;
}
static bool call(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint16_t dest,unsigned len)
{
    uint16_t ret=(uint16_t)(c->pc+len-1u);
    if (!push(b,c,(uint8_t)(ret>>8)) || !push(b,c,(uint8_t)ret)) return false;
    c->pc=dest; return true;
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v==0 ? 2u : 0u)); }
static void cmp(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~1u)|(c->a>=v ? 1u : 0u)); nz(c,(uint8_t)(c->a-v)); }
static bool tst(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t mask)
{
    uint8_t v;
    if (!rd(b,0x1800,&v)) return false;
    c->p=(uint8_t)((c->p&~0xc2u)|(v&0xc0u)|((v&mask) ? 0u : 2u)); return true;
}
static bool rmw(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,bool set)
{
    uint8_t v;
    if (!rd(b,0x1802,&v) || !wr(b,0x1802,set ? (uint8_t)(v|c->a) : (uint8_t)(v&~c->a)))
        return false;
    c->p=(uint8_t)((c->p&~0xc2u)|(v&0xc0u)|((set ? (v|c->a) : (v&~c->a)) ? 0u : 2u));
    return true;
}
TheronV1CdFinishResult theron_v1_syscard_cd_finish_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!b || !b->bound || !cpu || !cycles || b->mpr[0]!=0xff ||
        b->mpr[1]!=0xf8 || b->mpr[7]!=0 || (cpu->p&0x28u))
        return THERON_CD_FINISH_INVALID;
    uint16_t pc=cpu->pc;
    bool valid;
    if (pc>=0xf337u && pc<=0xf346u) {
        valid=frame(b,cpu->sp,0,0xd6,0xec) && outer(b,cpu->sp,2);
    } else if (pc>=0xea27u && pc<=0xea3au &&
        (frame(b,cpu->sp,0,0x37,0xeb) ||
         (frame(b,cpu->sp,0,0x28,0xea) && frame(b,cpu->sp,2,0x37,0xeb)))) {
        unsigned off=frame(b,cpu->sp,0,0x28,0xea) ? 2u : 0u;
        valid=frame(b,cpu->sp,off,0x37,0xeb) &&
            frame(b,cpu->sp,off+2u,0xe0,0xec) && outer(b,cpu->sp,off+4u);
    } else if (pc>=0xeb16u && pc<=0xeb5du) {
        valid=frame(b,cpu->sp,0,0xe0,0xec) && outer(b,cpu->sp,2);
    } else if (pc>=0xeb5eu && pc<=0xeb8eu) {
        valid=theron_v1_syscard_cd_seek_context(b,cpu->sp,0,0xedf1) ||
            theron_v1_syscard_cd_sense_frame(b,cpu->sp,0,0xf07a) ||
            ((frame(b,cpu->sp,0,0x5e,0xec) || frame(b,cpu->sp,0,0xe0,0xec)) &&
             outer(b,cpu->sp,2));
    } else if (pc>=0xea2fu && pc<=0xea3au) {
        valid=(frame(b,cpu->sp,0,0xf2,0xe9) || frame(b,cpu->sp,0,0xfa,0xe9) ||
            frame(b,cpu->sp,0,0x14,0xea) || frame(b,cpu->sp,0,0x1c,0xea)) &&
            waitframe(b,cpu->sp,2);
    } else if (pc>=0xe9dcu && pc<=0xea26u) valid=waitframe(b,cpu->sp,0);
    else if (pc>=0xe9c5u && pc<=0xe9dbu) valid=statusframe(b,cpu->sp,0);
    else valid=outer(b,cpu->sp,0);
    if (!valid) return THERON_CD_FINISH_INVALID;
    if (pc==0xec66u || pc==0xec73u || pc==0xe9cau) {
        *cycles=0; return THERON_CD_FINISH_BOUNDARY;
    }
    TheronV1ColdCpu c=*cpu;
    uint8_t v;
    unsigned n;
    bool returned=false;
    switch(c.pc) {
    case 0xeccd: c.a=0; nz(&c,c.a); c.pc=0xeccf; n=2; break;
    case 0xeccf: case 0xecd9:
        if (!wr(b,0x20f7,c.a)) return THERON_CD_FINISH_INVALID;
        c.pc+=2; n=4; break;
    case 0xecd1: case 0xecdb:
        if (!wr(b,0x0000,c.a)) return THERON_CD_FINISH_INVALID;
        c.pc+=3; n=5; break;
    case 0xecd4: if (!call(b,&c,0xf337,3)) return THERON_CD_FINISH_INVALID; n=7; break;
    case 0xf337: c.a=1; nz(&c,c.a); c.pc=0xf339; n=2; break;
    case 0xf339:
        if (!wr(b,0x2272,c.a)) return THERON_CD_FINISH_INVALID;
        c.pc=0xf33c; n=5; break;
    case 0xf33c: case 0xf341:
        if (!rd(b,c.pc==0xf33c ? 0x20fa : 0x20fb,&c.a)) return THERON_CD_FINISH_INVALID;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xf33e: case 0xf343:
        if (!wr(b,c.pc==0xf33e ? 0x0002 : 0x0003,c.a)) return THERON_CD_FINISH_INVALID;
        c.pc+=3; n=5; break;
    case 0xf346: if (!poppc(b,&c)) return THERON_CD_FINISH_INVALID; n=7; break;
    case 0xecd7: c.a=2; nz(&c,c.a); c.pc=0xecd9; n=2; break;
    case 0xecde: if (!call(b,&c,0xeb16,3)) return THERON_CD_FINISH_INVALID; n=7; break;
    case 0xece1:
        if (!wr(b,0x2272,0)) return THERON_CD_FINISH_INVALID;
        c.pc=0xece4; n=5; break;
    case 0xece4: if (!call(b,&c,0xe9c5,3)) return THERON_CD_FINISH_INVALID; n=7; break;
    case 0xece7: cmp(&c,0); c.pc=0xece9; n=2; break;
    case 0xece9: c.pc=(c.p&2u) ? 0xecb4 : 0xeceb; n=(c.p&2u) ? 4 : 2; break;
    case 0xecb4: if (!poppc(b,&c)) return THERON_CD_FINISH_INVALID; n=7; returned=true; break;
    /* $ECEB calls the shared error classifier. $ECEE tests its carry. */
    case 0xeceb: case 0xecf1:
        *cycles=0; return THERON_CD_FINISH_BOUNDARY;
    case 0xecee: c.pc=(c.p&1u) ? 0xecf0 : 0xecf1; n=(c.p&1u) ? 2 : 4; break;
    case 0xecf0:
        if (!poppc(b,&c)) return THERON_CD_FINISH_INVALID;
        n=7; returned=true; break;
    case 0xeb16: c.a=2; nz(&c,c.a); c.pc=0xeb18; n=2; break;
    case 0xeb18: case 0xeb1c:
        if (!wr(b,c.pc==0xeb18 ? 0x20fa : 0x20fb,c.a)) return THERON_CD_FINISH_INVALID;
        c.pc+=2; n=4; break;
    case 0xeb1a: c.a=0; nz(&c,c.a); c.pc=0xeb1c; n=2; break;
    case 0xeb1e: case 0xeb4f:
        if (!rd(b,0x1800,&c.a)) return THERON_CD_FINISH_INVALID;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0xeb21: case 0xeb52: c.a&=0xf8; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xeb23: case 0xeb54:
        if (!wr(b,0x227a,c.a)) return THERON_CD_FINISH_INVALID;
        c.pc+=3; n=5; break;
    case 0xeb26: cmp(&c,0xc8); c.pc=0xeb28; n=2; break;
    case 0xeb28: c.pc=(c.p&2u) ? 0xeb30 : 0xeb2a; n=(c.p&2u) ? 4 : 2; break;
    case 0xeb2a: cmp(&c,0xd8); c.pc=0xeb2c; n=2; break;
    case 0xeb2c: c.pc=(c.p&2u) ? 0xeb5d : 0xeb2e; n=(c.p&2u) ? 4 : 2; break;
    case 0xeb2e: c.pc=0xeb1e; n=4; break;
    case 0xeb30:
        if (!rd(b,0x1801,&c.a)) return THERON_CD_FINISH_INVALID;
        nz(&c,c.a); c.pc=0xeb33; n=5; break;
    case 0xeb33: {
        uint8_t lo,hi;
        if (!rd(b,0x20fa,&lo) || !rd(b,0x20fb,&hi) ||
            !wr(b,(uint16_t)(lo|((uint16_t)hi<<8)),c.a)) return THERON_CD_FINISH_INVALID;
        c.pc=0xeb35; n=7; break;
    }
    case 0xeb35: if (!call(b,&c,0xea27,3)) return THERON_CD_FINISH_INVALID; n=7; break;
    case 0xea27: if (!call(b,&c,0xea35,2)) return THERON_CD_FINISH_INVALID; n=8; break;
    case 0xea29: case 0xea2d:
        if (c.pc==0xea29) {
            if (!tst(b,&c,0x40)) return THERON_CD_FINISH_INVALID;
            c.pc=0xea2d; n=8;
        } else { c.pc=(c.p&2u) ? 0xea2f : 0xea29; n=(c.p&2u) ? 2 : 4; }
        break;
    case 0xeb38: case 0xeb3e: case 0xeb45:
        if (!rd(b,c.pc==0xeb38 ? 0x20fa : c.pc==0xeb3e ? 0x20f8 : 0x20f9,&c.a))
            return THERON_CD_FINISH_INVALID;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xeb3a: c.a^=1; nz(&c,c.a); c.pc=0xeb3c; n=2; break;
    case 0xeb3c: case 0xeb43: case 0xeb49:
        if (!wr(b,c.pc==0xeb3c ? 0x20fa : c.pc==0xeb43 ? 0x20f8 : 0x20f9,c.a))
            return THERON_CD_FINISH_INVALID;
        c.pc+=2; n=4; break;
    case 0xeb40: c.p|=1u; ++c.pc; n=2; break;
    case 0xeb41: case 0xeb47: {
        unsigned sub=c.pc==0xeb41 ? 1u : 0u;
        unsigned diff=(unsigned)c.a-sub-((c.p&1u) ? 0u : 1u);
        uint8_t old=c.a; c.a=(uint8_t)diff;
        c.p=(uint8_t)((c.p&~0x41u)|(diff<256u ? 1u : 0u)|
            (((old^sub)&(old^c.a)&0x80u) ? 0x40u : 0u));
        nz(&c,c.a); c.pc+=2; n=2; break;
    }
    case 0xeb4b: {
        uint8_t v8;
        if (!rd(b,0x20f8,&v8)) return THERON_CD_FINISH_INVALID;
        c.a|=v8; nz(&c,c.a); c.pc=0xeb4d; n=4; break;
    }
    case 0xeb4d: c.pc=(c.p&2u) ? 0xeb4f : 0xeb1e; n=(c.p&2u) ? 2 : 4; break;
    case 0xeb57: c.a&=0xb8; nz(&c,c.a); c.pc=0xeb59; n=2; break;
    case 0xeb59: cmp(&c,0x88); c.pc=0xeb5b; n=2; break;
    case 0xeb5b: c.pc=(c.p&2u) ? 0xeb5e : 0xeb5d; n=(c.p&2u) ? 4 : 2; break;
    case 0xeb5d: if (!poppc(b,&c)) return THERON_CD_FINISH_INVALID; n=7; break;
    case 0xec5c: if (!call(b,&c,0xeb5e,3)) return THERON_CD_FINISH_INVALID; n=7; break;
    case 0xeb5e:
        if (!rd(b,0x1800,&c.a)) return THERON_CD_FINISH_INVALID;
        nz(&c,c.a); c.pc=0xeb61; n=5; break;
    case 0xeb61: c.a&=0xf8; nz(&c,c.a); c.pc=0xeb63; n=2; break;
    case 0xeb63:
        if (!wr(b,0x227a,c.a)) return THERON_CD_FINISH_INVALID;
        c.pc=0xeb66; n=5; break;
    case 0xeb66: cmp(&c,0xc8); c.pc=0xeb68; n=2; break;
    case 0xeb68: c.pc=(c.p&2u) ? 0xeb70 : 0xeb6a; n=(c.p&2u) ? 4 : 2; break;
    case 0xeb6a: cmp(&c,0xd8); c.pc=0xeb6c; n=2; break;
    case 0xeb6c: c.pc=(c.p&2u) ? 0xeb8b : 0xeb6e; n=(c.p&2u) ? 4 : 2; break;
    case 0xeb6e: c.pc=0xeb5e; n=4; break;
    case 0xeb70: c.x=5; nz(&c,c.x); c.pc=0xeb72; n=2; break;
    case 0xeb72: --c.x; nz(&c,c.x); c.pc=0xeb73; n=2; break;
    case 0xeb73: c.pc=(c.p&2u) ? 0xeb75 : 0xeb72; n=(c.p&2u) ? 2 : 4; break;
    case 0xeb75: c.y=0; c.pc=0xeb76; n=2; break;
    case 0xeb76: c.x=8; nz(&c,c.x); c.pc=0xeb78; n=2; break;
    case 0xeb78:
        if (!rd(b,0x1808,&c.a)) return THERON_CD_FINISH_INVALID;
        nz(&c,c.a); c.pc=0xeb7b; n=5; break;
    case 0xeb7b: case 0xeb7c: case 0xeb7d: case 0xeb7e:
    case 0xeb7f: case 0xeb80: case 0xeb81: case 0xeb82:
        ++c.pc; n=2; break;
    case 0xeb83: ++c.y; nz(&c,c.y); c.pc=0xeb84; n=2; break;
    case 0xeb84: c.pc=(c.p&2u) ? 0xeb86 : 0xeb78; n=(c.p&2u) ? 2 : 4; break;
    case 0xeb86: --c.x; nz(&c,c.x); c.pc=0xeb87; n=2; break;
    case 0xeb87: c.pc=(c.p&2u) ? 0xeb89 : 0xeb78; n=(c.p&2u) ? 2 : 4; break;
    case 0xeb89: c.pc=0xeb5e; n=4; break;
    case 0xeb8b:
        if (!rd(b,0x227a,&c.a)) return THERON_CD_FINISH_INVALID;
        nz(&c,c.a); c.pc=0xeb8e; n=5; break;
    case 0xeb8e: if (!poppc(b,&c)) return THERON_CD_FINISH_INVALID; n=7; break;
    case 0xec5f: if (!call(b,&c,0xe9c5,3)) return THERON_CD_FINISH_INVALID; n=7; break;
    case 0xec62: cmp(&c,0); c.pc=0xec64; n=2; break;
    case 0xec64: c.pc=(c.p&2u) ? 0xec6c : 0xec66; n=(c.p&2u) ? 4 : 2; break;
    case 0xec6b:
        if (!poppc(b,&c)) return THERON_CD_FINISH_INVALID;
        n=7; returned=true; break;
    case 0xec6c:
        if (!rd(b,0x20f8,&c.a)) return THERON_CD_FINISH_INVALID;
        nz(&c,c.a); c.pc=0xec6e; n=4; break;
    case 0xec6e:
        if (!rd(b,0x20f9,&v)) return THERON_CD_FINISH_INVALID;
        c.a|=v; nz(&c,c.a); c.pc=0xec70; n=4; break;
    case 0xec70: c.pc=(c.p&2u) ? 0xec72 : 0xec73; n=(c.p&2u) ? 2 : 4; break;
    case 0xec72:
        if (!poppc(b,&c)) return THERON_CD_FINISH_INVALID;
        n=7; returned=true; break;
    case 0xe9c5:
        if (!rd(b,0x229b,&c.a)) return THERON_CD_FINISH_INVALID;
        nz(&c,c.a); c.pc=0xe9c8; n=5; break;
    case 0xe9c8: c.pc=(c.p&2u) ? 0xe9d3 : 0xe9ca; n=(c.p&2u) ? 4 : 2; break;
    case 0xe9d3: if (!call(b,&c,0xe9dc,3)) return THERON_CD_FINISH_INVALID; n=7; break;
    case 0xe9d6: c.pc=(c.p&2u) ? 0xe9d8 : 0xe9db; n=(c.p&2u) ? 2 : 4; break;
    case 0xe9d8:
        if (!wr(b,0x227c,0)) return THERON_CD_FINISH_INVALID;
        c.pc=0xe9db; n=5; break;
    case 0xe9db:
        if (!poppc(b,&c)) return THERON_CD_FINISH_INVALID;
        n=7; break;
    case 0xe9dc:
        if (!wr(b,0x227b,0)) return THERON_CD_FINISH_INVALID;
        c.pc=0xe9df; n=5; break;
    case 0xe9df: case 0xe9fb:
        if (!rd(b,0x1800,&c.a)) return THERON_CD_FINISH_INVALID;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0xe9e2: case 0xe9fe: case 0xe9aa:
        c.a&=0xf8; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xe9e4: case 0xea00: case 0xea10:
        if (!wr(b,0x227a,c.a)) return THERON_CD_FINISH_INVALID;
        c.pc+=3; n=5; break;
    case 0xe9e7: cmp(&c,0xd8); c.pc=0xe9e9; n=2; break;
    case 0xe9e9: c.pc=(c.p&2u) ? 0xe9eb : 0xe9df; n=(c.p&2u) ? 2 : 4; break;
    case 0xe9eb: case 0xea0d:
        if (!rd(b,0x1801,&c.a)) return THERON_CD_FINISH_INVALID;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0xe9ee:
        if (!wr(b,0x227b,c.a)) return THERON_CD_FINISH_INVALID;
        c.pc=0xe9f1; n=5; break;
    case 0xe9f1: case 0xea13:
        if (!call(b,&c,0xea35,2)) return THERON_CD_FINISH_INVALID;
        n=8; break;
    case 0xe9f3: case 0xea15:
        if (!tst(b,&c,0x40)) return THERON_CD_FINISH_INVALID;
        c.pc+=4; n=8; break;
    case 0xe9f7: case 0xea19:
        c.pc=(c.p&2u) ? (uint16_t)(c.pc+2u) : (uint16_t)(c.pc-4u);
        n=(c.p&2u) ? 2 : 4; break;
    case 0xe9f9: case 0xea1b:
        if (!call(b,&c,0xea2f,2)) return THERON_CD_FINISH_INVALID;
        n=8; break;
    case 0xea03: cmp(&c,0xf8); c.pc=0xea05; n=2; break;
    case 0xea05: c.pc=(c.p&2u) ? 0xea0d : 0xea07; n=(c.p&2u) ? 4 : 2; break;
    case 0xea07: cmp(&c,0xd8); c.pc=0xea09; n=2; break;
    case 0xea09: c.pc=(c.p&2u) ? 0xea0b : 0xe9fb; n=(c.p&2u) ? 2 : 4; break;
    case 0xea0b: c.pc=0xe9df; n=4; break;
    case 0xea23:
        if (!rd(b,0x227b,&c.a)) return THERON_CD_FINISH_INVALID;
        nz(&c,c.a); c.pc=0xea26; n=5; break;
    case 0xea26: case 0xea34: case 0xea3a:
        if (!poppc(b,&c)) return THERON_CD_FINISH_INVALID;
        n=7; break;
    case 0xea2f: case 0xea35: c.a=0x80; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xea31: case 0xea37:
        if (!rmw(b,&c,c.pc==0xea37)) return THERON_CD_FINISH_INVALID;
        c.pc+=3; n=7; break;
    case 0xea1d:
        if (!tst(b,&c,0x80)) return THERON_CD_FINISH_INVALID;
        c.pc=0xea21; n=8; break;
    case 0xea21: c.pc=(c.p&2u) ? 0xea23 : 0xea1d; n=(c.p&2u) ? 2 : 4; break;
    default: return THERON_CD_FINISH_INVALID;
    }
    *cpu=c; *cycles=n;
    return returned ? THERON_CD_FINISH_RETURN : THERON_CD_FINISH_STEP;
}
