#include "theron_v1_syscard_ad_trans.h"
#include "theron_v1_syscard_cd_context.h"
#include "theron_v1_syscard_cd_command.h"
#include "theron_v1_syscard_cd_hw_prefix.h"
#include "theron_v1_syscard_cd_select.h"
#include "theron_v1_syscard_cd_handshake.h"
#include "theron_v1_syscard_cd_finish.h"

static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v ? 0u : 2u)); }
static void cmp(TheronV1ColdCpu *c,uint8_t v)
{
    c->p=(uint8_t)((c->p&~1u)|(c->a>=v ? 1u : 0u));
    nz(c,(uint8_t)(c->a-v));
}
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
    if (!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false;
    --c->sp; return true;
}
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{
    if (!rd(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+1u)),v)) return false;
    ++c->sp; return true;
}
static bool call(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint16_t dest)
{
    uint16_t ret=(uint16_t)(c->pc+2u);
    if (!push(b,c,(uint8_t)(ret>>8)) || !push(b,c,(uint8_t)ret)) return false;
    c->pc=dest; return true;
}
static bool rts(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{
    uint8_t lo,hi;
    if (!pop(b,c,&lo) || !pop(b,c,&hi)) return false;
    c->pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); return true;
}
static bool rmw(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,bool set)
{
    uint8_t v;
    if (!rd(b,0x180d,&v)) return false;
    uint8_t result=set ? (uint8_t)(v|c->a) : (uint8_t)(v&~c->a);
    if (!wr(b,0x180d,result)) return false;
    c->p=(uint8_t)((c->p&~0xc2u)|(v&0xc0u)|(result ? 0u : 2u)); return true;
}
#define BAD THERON_AD_TRANS_INVALID
TheronV1AdTransResult theron_v1_syscard_ad_trans_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!b || !b->bound || !cpu || !cycles || b->mpr[0]!=0xff ||
        b->mpr[1]!=0xf8 || b->mpr[7]!=0 || (cpu->p&0x28u)) return BAD;
    TheronV1ColdCpu c=*cpu;
    uint16_t pc=c.pc;
    unsigned n=0;
    uint8_t v;
    /* The existing CD command encoder and CD selection/status owners
     * retain their individual instruction and bus timing. */
    if ((pc>=0xf104 && pc<=0xf123) || (pc>=0xf327 && pc<=0xf336)) {
        TheronV1CdCommandResult r=theron_v1_syscard_cd_command_step(b,&c,&n);
        if (r!=THERON_CD_COMMAND_STEP) return BAD;
    } else if ((pc>=0xe900 && pc<=0xe9c4) ||
               (pc>=0xea27 && pc<=0xea3a &&
                (theron_v1_syscard_ad_frame(b,c.sp,0,0xe935) ||
                 theron_v1_syscard_ad_frame(b,c.sp,0,0xe987) ||
                 (theron_v1_syscard_ad_frame(b,c.sp,0,0xea28) &&
                  (theron_v1_syscard_ad_frame(b,c.sp,2,0xe935) ||
                   theron_v1_syscard_ad_frame(b,c.sp,2,0xe987)))))) {
        if (pc==0xe933 || pc>=0xe985) {
            TheronV1CdHandshakeResult r=theron_v1_syscard_cd_handshake_step(b,&c,&n);
            if (r!=THERON_CD_HANDSHAKE_STEP) return BAD;
        } else if (pc==0xe913 || pc==0xe915 || pc==0xe918 ||
                   (pc>=0xe91b && pc<=0xe942) || pc==0xe94f ||
                   (pc>=0xe951 && pc<=0xe958) || pc==0xe95a ||
                   (pc>=0xe95d && pc<=0xe984)) {
            TheronV1CdSelectResult r=theron_v1_syscard_cd_select_step(b,&c,&n);
            if (r!=THERON_CD_SELECT_STEP) return BAD;
        } else {
            TheronV1CdHwPrefixResult r=theron_v1_syscard_cd_hw_prefix_step(b,&c,&n);
            if (r!=THERON_CD_HW_PREFIX_STEP) return BAD;
        }
    } else if (pc>=0xe9c5 && pc<=0xea3a) {
        TheronV1CdFinishResult r=theron_v1_syscard_cd_finish_step(b,&c,&n);
        if (r!=THERON_CD_FINISH_STEP) return BAD;
    } else if (pc>=0xf309 && pc<=0xf317) {
        unsigned off=(pc==0xf309 || pc==0xf317) ? 0u :
            (pc==0xf30a || pc==0xf316) ? 1u : 2u;
        if (!theron_v1_syscard_ad_child(b,c.sp,off,0xf3a2)) return BAD;
        switch (pc) {
        case 0xf309: if (!push(b,&c,c.x)) return BAD; ++c.pc; n=3; break;
        case 0xf30a: if (!push(b,&c,c.a)) return BAD; ++c.pc; n=3; break;
        case 0xf30b: c.x=7; nz(&c,c.x); c.pc=0xf30d; n=2; break;
        case 0xf30d:
            if (!rd(b,(uint16_t)(0x20f8u+c.x),&c.a)) return BAD;
            nz(&c,c.a); c.pc=0xf30f; n=4; break;
        case 0xf30f:
            if (!wr(b,(uint16_t)(0x2260u+c.x),c.a)) return BAD;
            c.pc=0xf312; n=5; break;
        case 0xf312: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
        case 0xf313: c.pc=(c.p&0x80u) ? 0xf315 : 0xf30d; n=(c.p&0x80u) ? 2 : 4; break;
        case 0xf315: if (!pop(b,&c,&c.a)) return BAD; nz(&c,c.a); ++c.pc; n=4; break;
        case 0xf316: if (!pop(b,&c,&c.x)) return BAD; nz(&c,c.x); ++c.pc; n=4; break;
        case 0xf317: if (!rts(b,&c)) return BAD; n=7; break;
        default: return BAD;
        }
    } else if (pc>=0xf0ee && pc<=0xf0f8) {
        unsigned off=(pc==0xf0ee || pc==0xf0f8) ? 0u : 1u;
        if (!theron_v1_syscard_ad_child(b,c.sp,off,0xf3b3)) return BAD;
        switch (pc) {
        case 0xf0ee: if (!push(b,&c,c.x)) return BAD; ++c.pc; n=3; break;
        case 0xf0ef: c.x=9; nz(&c,c.x); c.pc=0xf0f1; n=2; break;
        case 0xf0f1:
            if (!wr(b,(uint16_t)(0x224cu+c.x),0)) return BAD;
            c.pc=0xf0f4; n=5; break;
        case 0xf0f4: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
        case 0xf0f5: c.pc=(c.p&2u) ? 0xf0f7 : 0xf0f1; n=(c.p&2u) ? 2 : 4; break;
        case 0xf0f7: if (!pop(b,&c,&c.x)) return BAD; nz(&c,c.x); ++c.pc; n=4; break;
        case 0xf0f8: if (!rts(b,&c)) return BAD; n=7; break;
        default: return BAD;
        }
    } else if (pc>=0xf729 && pc<=0xf72f) {
        if (!theron_v1_syscard_ad_child(b,c.sp,0,0xf3ad)) return BAD;
        switch (pc) {
        case 0xf729: if (!wr(b,0x1808,c.x)) return BAD; c.pc=0xf72c; n=5; break;
        case 0xf72c: if (!wr(b,0x1809,c.y)) return BAD; c.pc=0xf72f; n=5; break;
        case 0xf72f: if (!rts(b,&c)) return BAD; n=7; break;
        default: return BAD;
        }
    } else if (pc>=0xf710 && pc<=0xf728) {
        if (!theron_v1_syscard_ad_child(b,c.sp,0,0xf3b0)) return BAD;
        switch (pc) {
        case 0xf710: c.a=3; nz(&c,c.a); c.pc=0xf712; n=2; break;
        case 0xf712: case 0xf725:
            if (!rmw(b,&c,pc==0xf712)) return BAD;
            c.pc=pc==0xf712 ? 0xf715 : 0xf728; n=7; break;
        case 0xf715: c.a=1; nz(&c,c.a); c.pc=0xf717; n=2; break;
        case 0xf717: if (!rmw(b,&c,false)) return BAD; c.pc=0xf71a; n=7; break;
        case 0xf71a: c.a=2; nz(&c,c.a); c.pc=0xf71c; n=2; break;
        case 0xf71c: c.pc=0xf725; n=4; break;
        case 0xf728: if (!rts(b,&c)) return BAD; n=7; break;
        default: return BAD;
        }
    } else {
        if (!theron_v1_syscard_ad_outer(b,c.sp,0)) return BAD;
        switch (pc) {
        case 0xe033: c.pc=0xf393; n=4; break;
        case 0xf393:
            if (!rd(b,0x180b,&v)) return BAD;
            c.p=(uint8_t)((c.p&~0xc2u)|(v&0xc0u)|((v&3u) ? 0u : 2u));
            c.pc=0xf397; n=8; break;
        case 0xf397: c.pc=(c.p&2u) ? 0xf39d : 0xf399; n=(c.p&2u) ? 4 : 2; break;
        case 0xf399: c.a=4; nz(&c,c.a); c.pc=0xf39b; n=2; break;
        case 0xf39b: c.pc=0xf3fd; n=4; break;
        case 0xf39d: if (!wr(b,0x2273,0)) return BAD; c.pc=0xf3a0; n=5; break;
        case 0xf3a0: if (!call(b,&c,0xf309)) return BAD; n=7; break;
        case 0xf3a3: if (!rd(b,0x20ff,&c.a)) return BAD; nz(&c,c.a); c.pc=0xf3a5; n=4; break;
        case 0xf3a5: c.pc=(c.p&2u) ? 0xf3a7 : 0xf3b1; n=(c.p&2u) ? 2 : 4; break;
        case 0xf3a7: if (!rd(b,0x20fa,&c.x)) return BAD; nz(&c,c.x); c.pc=0xf3a9; n=4; break;
        case 0xf3a9: if (!rd(b,0x20fb,&c.y)) return BAD; nz(&c,c.y); c.pc=0xf3ab; n=4; break;
        case 0xf3ab: if (!call(b,&c,0xf729)) return BAD; n=7; break;
        case 0xf3ae: if (!call(b,&c,0xf710)) return BAD; n=7; break;
        case 0xf3b1: if (!call(b,&c,0xf0ee)) return BAD; n=7; break;
        case 0xf3b4: c.a=8; nz(&c,c.a); c.pc=0xf3b6; n=2; break;
        case 0xf3b6: if (!wr(b,0x224c,c.a)) return BAD; c.pc=0xf3b9; n=5; break;
        case 0xf3b9: if (!call(b,&c,0xf104)) return BAD; n=7; break;
        case 0xf3bc: c.x=4; nz(&c,c.x); c.pc=0xf3be; n=2; break;
        case 0xf3be: c.y=1; nz(&c,c.y); c.pc=0xf3c0; n=2; break;
        case 0xf3c0: if (!call(b,&c,0xf327)) return BAD; n=7; break;
        case 0xf3c3: if (!rd(b,0x20f8,&c.a)) return BAD; nz(&c,c.a); c.pc=0xf3c5; n=4; break;
        case 0xf3c5: if (!wr(b,0x2250,c.a)) return BAD; c.pc=0xf3c8; n=5; break;
        case 0xf3c8: if (!call(b,&c,0xe900)) return BAD; n=7; break;
        case 0xf3cb: c.a=2; nz(&c,c.a); c.pc=0xf3cd; n=2; break;
        case 0xf3cd: if (!wr(b,0x180b,c.a)) return BAD; c.pc=0xf3d0; n=5; break;
        case 0xf3d0:
            if (!rd(b,0x180c,&v)) return BAD;
            c.p=(uint8_t)((c.p&~0xc2u)|(v&0xc0u)|((v&4u) ? 0u : 2u));
            c.pc=0xf3d4; n=8; break;
        case 0xf3d4: c.pc=(c.p&2u) ? 0xf3d6 : 0xf3d0; n=(c.p&2u) ? 2 : 4; break;
        case 0xf3d6: if (!rd(b,0x1803,&c.a)) return BAD; nz(&c,c.a); c.pc=0xf3d9; n=5; break;
        case 0xf3d9: c.a&=0x20u; nz(&c,c.a); c.pc=0xf3db; n=2; break;
        case 0xf3db: c.pc=(c.p&2u) ? 0xf3d0 : 0xf3dd; n=(c.p&2u) ? 4 : 2; break;
        case 0xf3dd: if (!wr(b,0x180b,0)) return BAD; c.pc=0xf3e0; n=5; break;
        case 0xf3e0: if (!call(b,&c,0xe9c5)) return BAD; n=7; break;
        case 0xf3e3: cmp(&c,0); c.pc=0xf3e5; n=2; break;
        case 0xf3e5:
            if (!(c.p&2u)) return BAD; /* E20B/F318 error recovery */
            c.pc=0xf3fd; n=4; break;
        case 0xf3fd:
            if (!rts(b,&c) || (c.pc!=0x36bf && c.pc!=0x383c && c.pc!=0x3857)) return BAD;
            *cpu=c; *cycles=7; return THERON_AD_TRANS_RETURN;
        case 0xf3fe: case 0xf403:
            if (!rd(b,pc==0xf3fe ? 0x180c : 0x180a,&c.a)) return BAD;
            nz(&c,c.a); c.pc=pc==0xf3fe ? 0xf401 : 0xf406; n=5; break;
        case 0xf401: c.pc=(c.p&0x80u) ? 0xf3fe : 0xf403; n=(c.p&0x80u) ? 4 : 2; break;
        case 0xf406:
            if (!rts(b,&c) || (c.pc!=0x36bf && c.pc!=0x383c && c.pc!=0x3857)) return BAD;
            *cpu=c; *cycles=7; return THERON_AD_TRANS_RETURN;
        default: return BAD;
        }
    }
    *cpu=c; *cycles=n; return THERON_AD_TRANS_STEP;
}
