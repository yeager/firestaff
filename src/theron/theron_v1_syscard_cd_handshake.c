#include "theron_v1_syscard_cd_seek.h"
#include "theron_v1_syscard_cd_context.h"
#include "theron_v1_syscard_cd_recovery.h"
#include "theron_v1_syscard_cdda_play_prefix.h"
#include "theron_v1_syscard_cdda_pause_prefix.h"
#include "theron_v1_syscard_cd_handshake.h"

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
    if ((frame(b,sp,off,0x50,0xec) || frame(b,sp,off,0xc8,0xec)) &&
        theron_v1_syscard_cd_service_context(b,sp,off+2u)) return true;
    if (theron_v1_syscard_cd_seek_context(b,sp,off,0xedea)) return true;
    if (theron_v1_syscard_ad_child(b,sp,off,0xf3ca)) return true;
    if (theron_v1_syscard_cd_sense_frame(b,sp,off,0xf065)) return true;
    if (theron_v1_syscard_cdda_play_context(b,sp,off)) return true;
    if (frame(b,sp,off,0xd1,0xef) && theron_v1_syscard_cdda_pause_context(b,sp,off+2u)) return true;
    if (frame(b,sp,off,0xb1,0xef) && theron_v1_syscard_cdda_pause_caller(b,sp,off+2u)) return true;
    if (frame(b,sp,off,0x50,0xec) && frame(b,sp,off+2u,0x42,0x38) &&
        (frame(b,sp,off+4u,0x40,0x48) ||
         (theron_v1_syscard_cd_stage_bank(b) &&
          frame(b,sp,off+4u,0xfa,0x32) && frame(b,sp,off+6u,0x41,0x31)))) return true;
    if (frame(b,sp,off,0x50,0xec) && frame(b,sp,off+2u,0x42,0x38) &&
        (frame(b,sp,off+4u,0xf7,0x36) ||
         (theron_v1_syscard_cd_stage_bank(b) && frame(b,sp,off+4u,0xfa,0x32))) &&
        frame(b,sp,off+6u,0x41,0x31)) return true;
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

    if (frame(b,sp,off,0x50,0xec) && frame(b,sp,off+2u,0xa3,0xe1) &&
        frame(b,sp,off+4u,0x1c,0xe1)) return true;
    if ((frame(b,sp,off,0x15,0xf0) || frame(b,sp,off,0x08,0xf0)) &&
        frame(b,sp,off+2u,0xa8,0xeb) && frame(b,sp,off+4u,0xe2,0x81) &&
        frame(b,sp,off+6u,0x11,0x80) && frame(b,sp,off+8u,0x13,0x40)) return true;
    if (frame(b,sp,off,0xa3,0xe1) && frame(b,sp,off+2u,0x1c,0xe1))
        return true;
    return frame(b,sp,off,0x50,0xec) &&
        ((frame(b,sp,off+2u,0xcf,0x40) && frame(b,sp,off+4u,0x6b,0x40)) ||
         (frame(b,sp,off+2u,0xf7,0xeb) && (frame(b,sp,off+4u,0xa6,0x40) || theron_v1_syscard_cd_save_exec_frame(b,sp,off+4u))));
}
static bool callframe(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off)
{
    return (frame(b,sp,off,0x35,0xe9) || frame(b,sp,off,0x87,0xe9) ||
         frame(b,sp,off,0x53,0xea)) &&
        outer(b,sp,off+2u);
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v==0 ? 2u : 0u)); }
static void cmp(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~1u)|(c->a>=v ? 1u : 0u)); nz(c,(uint8_t)(c->a-v)); }
static bool poppc(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{
    uint8_t lo,hi;
    if (!rd(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+1u)),&lo) ||
        !rd(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+2u)),&hi)) return false;
    c->sp+=2u; c->pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); return true;
}
static bool rmw80(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,bool set)
{
    uint8_t v;
    if (!rd(b,0x1802,&v) || !wr(b,0x1802,set ? (uint8_t)(v|c->a) : (uint8_t)(v&~c->a)))
        return false;
    c->p=(uint8_t)((c->p&~0xc2u)|(v&0xc0u)|
        ((set ? (v|c->a) : (v&~c->a)) ? 0u : 2u));
    return true;
}
TheronV1CdHandshakeResult theron_v1_syscard_cd_handshake_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!b || !b->bound || !cpu || !cycles || b->mpr[0]!=0xff ||
        b->mpr[1]!=0xf8 || b->mpr[7]!=0 || (cpu->p&0x28u))
        return THERON_CD_HANDSHAKE_INVALID;
    uint16_t pc=cpu->pc;
    if (pc==0xec51u || pc==0xecc9u) {
        if (!outer(b,cpu->sp,0) &&
            !(frame(b,cpu->sp,0,0x50,0xec) &&
              theron_v1_syscard_cd_save_boot_context(b,cpu->sp,2)) &&
            !(frame(b,cpu->sp,0,0xcf,0x40) && frame(b,cpu->sp,2,0x6b,0x40)) &&
            !(frame(b,cpu->sp,0,0xf7,0xeb) && (frame(b,cpu->sp,2,0xa6,0x40) || theron_v1_syscard_cd_save_exec_frame(b,cpu->sp,2))))
            return THERON_CD_HANDSHAKE_INVALID;
        *cycles=0; return THERON_CD_HANDSHAKE_BOUNDARY;
    }
    bool inner=pc>=0xea35u && pc<=0xea3au;
    bool sub=pc>=0xea27u && pc<=0xea34u;
    bool status=pc>=0xe98au && pc<=0xe9c4u;
    if (inner ? !(frame(b,cpu->sp,0,0x28,0xea) && callframe(b,cpu->sp,2)) :
        sub ? !callframe(b,cpu->sp,0) :
        (pc==0xe933u || pc==0xe985u || pc==0xe988u || status) ? !outer(b,cpu->sp,0) :
        (pc==0xe936u || pc==0xe95eu || pc==0xe908u) ? !outer(b,cpu->sp,0) : true)
        return THERON_CD_HANDSHAKE_INVALID;
    if (pc==0xe936u || pc==0xe95eu || pc==0xe908u) {
        *cycles=0; return THERON_CD_HANDSHAKE_BOUNDARY;
    }
    TheronV1ColdCpu c=*cpu;
    uint8_t v;
    unsigned n;
    switch (c.pc) {
    case 0xe933: case 0xe985:
        if (!push(b,&c,(uint8_t)(c.pc>>8)) || !push(b,&c,(uint8_t)(c.pc+2u)))
            return THERON_CD_HANDSHAKE_INVALID;
        c.pc=0xea27; n=7; break;
    case 0xea27:
        if (!push(b,&c,0xea) || !push(b,&c,0x28)) return THERON_CD_HANDSHAKE_INVALID;
        c.pc=0xea35; n=8; break;
    case 0xea35: case 0xea2f:
        c.a=0x80; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xea37: case 0xea31:
        if (!rmw80(b,&c,c.pc==0xea37)) return THERON_CD_HANDSHAKE_INVALID;
        c.pc+=3; n=7; break;
    case 0xea3a: case 0xea34:
        if (!poppc(b,&c)) return THERON_CD_HANDSHAKE_INVALID;
        n=7; break;
    case 0xea29:
        if (!rd(b,0x1800,&v)) return THERON_CD_HANDSHAKE_INVALID;
        c.p=(uint8_t)((c.p&~0xc2u)|(v&0xc0u)|((v&0x40u) ? 0u : 2u));
        c.pc=0xea2d; n=8; break;
    case 0xea2d: c.pc=(c.p&2u) ? 0xea2f : 0xea29; n=(c.p&2u) ? 2 : 4; break;
    case 0xe988: c.pc=0xe95e; n=4; break;
    case 0xe98a:
        if (!rd(b,0x22a4,&c.a)) return THERON_CD_HANDSHAKE_INVALID;
        nz(&c,c.a); c.pc=0xe98d; n=5; break;
    case 0xe98d:
        if (!rd(b,0x2248,&v)) return THERON_CD_HANDSHAKE_INVALID;
        c.a|=v; nz(&c,c.a); c.pc=0xe990; n=5; break;
    case 0xe990: c.pc=(c.p&2u) ? 0xe992 : 0xe9c4; n=(c.p&2u) ? 2 : 4; break;
    case 0xe992: case 0xe999:
        if (!rd(b,c.pc==0xe992 ? 0x224c : 0x224d,&c.a)) return THERON_CD_HANDSHAKE_INVALID;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0xe995: case 0xe99c: case 0xe9a0:
        cmp(&c,c.pc==0xe995 ? 0xd9 : c.pc==0xe99c ? 1 : 2);
        c.pc+=2; n=2; break;
    case 0xe997: c.pc=(c.p&2u) ? 0xe999 : 0xe9a4; n=(c.p&2u) ? 2 : 4; break;
    case 0xe99e: case 0xe9a2:
        c.pc=(c.p&2u) ? 0xe9c4 : (uint16_t)(c.pc+2u);
        n=(c.p&2u) ? 4 : 2; break;
    case 0xe9a4:
        if (!rd(b,0x2241,&c.x)) return THERON_CD_HANDSHAKE_INVALID;
        nz(&c,c.x); c.pc=0xe9a7; n=5; break;
    case 0xe9a7:
        if (!rd(b,0x1800,&c.a)) return THERON_CD_HANDSHAKE_INVALID;
        nz(&c,c.a); c.pc=0xe9aa; n=5; break;
    case 0xe9aa: c.a&=0xf8; nz(&c,c.a); c.pc=0xe9ac; n=2; break;
    case 0xe9ac:
        if (!wr(b,0x227a,c.a)) return THERON_CD_HANDSHAKE_INVALID;
        c.pc=0xe9af; n=5; break;
    case 0xe9af: c.p=(uint8_t)((c.p&~0xc2u)|0x40u|((c.a&0x40u) ? 0u : 2u)); c.pc=0xe9b1; n=2; break;
    case 0xe9b1: c.pc=(c.p&2u) ? 0xe9b3 : 0xe9c4; n=(c.p&2u) ? 2 : 4; break;
    case 0xe9b3: c.a=c.x; nz(&c,c.a); c.pc=0xe9b4; n=2; break;
    case 0xe9b4: c.p|=1u; c.pc=0xe9b5; n=2; break;
    case 0xe9b5: {
        if (!rd(b,0x2241,&v)) return THERON_CD_HANDSHAKE_INVALID;
        unsigned diff=(unsigned)c.a-v-((c.p&1u) ? 0u : 1u);
        uint8_t old=c.a; c.a=(uint8_t)diff;
        c.p=(uint8_t)((c.p&~0x41u)|(diff<=255u ? 1u : 0u)|
            (((old^c.a)&(old^v)&0x80u) ? 0x40u : 0u));
        nz(&c,c.a); c.pc=0xe9b8; n=5; break;
    }
    case 0xe9b8: c.a^=0xff; nz(&c,c.a); c.pc=0xe9ba; n=2; break;
    case 0xe9ba: ++c.a; nz(&c,c.a); c.pc=0xe9bb; n=2; break;
    case 0xe9bb: cmp(&c,0xfe); c.pc=0xe9bd; n=2; break;
    case 0xe9bd: c.pc=(c.p&1u) ? 0xe9bf : 0xe9a7; n=(c.p&1u) ? 2 : 4; break;
    case 0xe9bf: c.a=1; nz(&c,c.a); c.pc=0xe9c1; n=2; break;
    case 0xe9c1:
        if (!wr(b,0x229b,c.a)) return THERON_CD_HANDSHAKE_INVALID;
        c.pc=0xe9c4; n=5; break;
    case 0xe9c4:
        if (!poppc(b,&c)) return THERON_CD_HANDSHAKE_INVALID;
        n=7; break;
    default: return THERON_CD_HANDSHAKE_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_CD_HANDSHAKE_STEP;
}
