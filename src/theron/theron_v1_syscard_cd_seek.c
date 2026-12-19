#include "theron_v1_syscard_cdda_pause_continue.h"
#include "theron_v1_syscard_cd_recovery.h"
#include "theron_v1_syscard_cd_input.h"
#include "theron_v1_syscard_cd_finish.h"
#include "theron_v1_syscard_cd_handshake.h"
#include "theron_v1_syscard_cd_select.h"
#include "theron_v1_syscard_cd_hw_prefix.h"
#include "theron_v1_syscard_cd_seek.h"
#include "theron_v1_syscard_cd_command.h"
#include "theron_v1_native_boot_pointer.h"

static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v ? 0u : 2u)); }
static bool frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,uint16_t raw)
{
    uint8_t lo,hi;
    return rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+1u)),&lo) &&
        rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+2u)),&hi) &&
        (uint16_t)(lo|((uint16_t)hi<<8))==raw;
}
static bool outer(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off)
{
    static const uint8_t call[]={0x20,0x0c,0xe0};
    uint8_t v;
    if (b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[3]!=0x81 || b->mpr[4]!=0x69 || b->mpr[5]!=0x6a ||
        b->mpr[6]!=0x6b || b->mpr[7]!=0 || !frame(b,sp,off,0x402e) ||
        !frame(b,sp,off+2u,0x432a) ||
        !theron_v1_native_stage_root_frame(b,sp,off+6u)) return false;
    for (unsigned i=0;i<sizeof call;i++)
        if (!rd(b,(uint16_t)(0x402cu+i),&v) || v!=call[i]) return false;
    return true;
}
bool theron_v1_syscard_cd_seek_context(TheronV1SceneColdMappedBus *b,
    uint8_t sp,unsigned off,uint16_t raw)
{
    return b && b->bound && (raw==0xedd0u || raw==0xedd3u ||
        raw==0xeddbu || raw==0xede2u || raw==0xedeau ||
        raw==0xedf1u || raw==0xedf4u || raw==0xedfbu || raw==0xee01u) &&
        frame(b,sp,off,raw) && outer(b,sp,off+2u);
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
static bool call(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint16_t target)
{
    uint16_t ret=(uint16_t)(c->pc+2u);
    if (!push(b,c,(uint8_t)(ret>>8)) || !push(b,c,(uint8_t)ret)) return false;
    c->pc=target; return true;
}
static bool rts(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{
    uint8_t lo,hi;
    if (!pop(b,c,&lo) || !pop(b,c,&hi)) return false;
    c->pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); return true;
}
TheronV1CdSeekResult theron_v1_syscard_cd_seek_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u))
        return THERON_CD_SEEK_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n=0;
    uint8_t v;
    uint16_t pc=c.pc;
    if (pc>=0xf309u && pc<=0xf317u) {
        unsigned off=(pc==0xf309u || pc==0xf317u) ? 0u :
            (pc==0xf30au || pc==0xf316u) ? 1u : 2u;
        if (!theron_v1_syscard_cd_seek_context(b,c.sp,off,0xedd0))
            return THERON_CD_SEEK_INVALID;
    } else if (pc>=0xf0eeu && pc<=0xf0f8u) {
        unsigned off=(pc==0xf0eeu || pc==0xf0f8u) ? 0u : 1u;
        if (!theron_v1_syscard_cd_seek_context(b,c.sp,off,0xedd3))
            return THERON_CD_SEEK_INVALID;
    } else if ((pc>=0xf104u && pc<=0xf123u) ||
               (pc>=0xf327u && pc<=0xf336u)) {
        TheronV1CdCommandResult r=theron_v1_syscard_cd_command_step(b,&c,&n);
        if (r!=THERON_CD_COMMAND_STEP) return THERON_CD_SEEK_INVALID;
        *cpu=c; *cycles=n; return THERON_CD_SEEK_STEP;
    } else if (!outer(b,c.sp,0)) return THERON_CD_SEEK_INVALID;
    TheronV1CdSeekResult result=THERON_CD_SEEK_STEP;
    switch(pc) {
    case 0xe00c: c.pc=0xedcb; n=4; break;
    case 0xedcb: if (!wr(b,0x2273,0)) return THERON_CD_SEEK_INVALID;
        c.pc=0xedce; n=5; break;
    case 0xedce: case 0xedd1: case 0xedd9: case 0xede0: case 0xede8:
        if (!call(b,&c,pc==0xedce ? 0xf309 : pc==0xedd1 ? 0xf0ee :
            pc==0xedd9 ? 0xf104 : pc==0xede0 ? 0xf327 : 0xe900))
            return THERON_CD_SEEK_INVALID;
        n=7; if (pc==0xede8) result=THERON_CD_SEEK_HANDOFF; break;
    case 0xedd4: c.a=8; nz(&c,c.a); c.pc=0xedd6; n=2; break;
    case 0xedd6: if (!wr(b,0x224c,c.a)) return THERON_CD_SEEK_INVALID;
        c.pc=0xedd9; n=5; break;
    case 0xeddc: c.x=4; nz(&c,c.x); c.pc=0xedde; n=2; break;
    case 0xedde: c.y=1; nz(&c,c.y); c.pc=0xede0; n=2; break;
    case 0xede3: c.a=1; nz(&c,c.a); c.pc=0xede5; n=2; break;
    case 0xede5: if (!wr(b,0x2250,c.a)) return THERON_CD_SEEK_INVALID;
        c.pc=0xede8; n=5; break;
    case 0xf309: case 0xf30a: case 0xf0ee:
        if (!push(b,&c,pc==0xf30a ? c.a : c.x)) return THERON_CD_SEEK_INVALID;
        ++c.pc; n=3; break;
    case 0xf30b: c.x=7; nz(&c,c.x); c.pc=0xf30d; n=2; break;
    case 0xf30d: if (c.x>7 || !rd(b,(uint16_t)(0x20f8u+c.x),&c.a)) return THERON_CD_SEEK_INVALID;
        nz(&c,c.a); c.pc=0xf30f; n=4; break;
    case 0xf30f: if (c.x>7 || !wr(b,(uint16_t)(0x2260u+c.x),c.a)) return THERON_CD_SEEK_INVALID;
        c.pc=0xf312; n=5; break;
    case 0xf312: case 0xf0f4: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 0xf313: case 0xf0f5:
        if (c.p&2u) { c.pc+=2; n=2; }
        else { c.pc=pc==0xf313 ? 0xf30d : 0xf0f1; n=4; } break;
    case 0xf315: case 0xf316: case 0xf0f7:
        if (!pop(b,&c,&v)) return THERON_CD_SEEK_INVALID;
        if (pc==0xf315) c.a=v; else c.x=v;
        nz(&c,v); ++c.pc; n=4; break;
    case 0xf0ef: c.x=9; nz(&c,c.x); c.pc=0xf0f1; n=2; break;
    case 0xf0f1: if (c.x>9 || !wr(b,(uint16_t)(0x224cu+c.x),0)) return THERON_CD_SEEK_INVALID;
        c.pc=0xf0f4; n=5; break;
    case 0xf317: case 0xf0f8:
        if (!rts(b,&c)) return THERON_CD_SEEK_INVALID;
        n=7; break;
    default: return THERON_CD_SEEK_INVALID;
    }
    *cpu=c; *cycles=n; return result;
}

/* $E221 classifies the sense byte. Each compare and branch is a
 * separate instruction so IRQs and clock debt retain their real order. */
static bool sense_result(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const struct { uint16_t pc; uint8_t value; bool carry; } compares[]={
        {0xe22f,0x0b,true},{0xe233,0x0d,true},{0xe237,0x11,false},
        {0xe23b,0x15,false},{0xe23f,0x16,false},{0xe243,0x1c,true},
        {0xe247,0x1d,true},{0xe24b,0x20,true},{0xe24f,0x21,true},
        {0xe253,0x22,true},{0xe257,0x25,true},{0xe25b,0x2a,true},
        {0xe25f,0x2c,true}
    };
    if (!theron_v1_syscard_cd_seek_context(b,cpu->sp,0,0xedfb)) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(c.pc) {
    case 0xe221:
        if (!rd(b,0x227c,&c.a)) return false;
        nz(&c,c.a); c.pc=0xe224; n=5; break;
    case 0xe224: c.pc=(c.p&2u) ? 0xe263 : 0xe226; n=(c.p&2u) ? 4 : 2; break;
    case 0xe226:
        c.p=(uint8_t)((c.p&~1u)|(c.a>=4 ? 1u : 0u));
        nz(&c,(uint8_t)(c.a-4u)); c.pc=0xe228; n=2; break;
    case 0xe228: c.pc=(c.p&2u) ? 0xe22a : 0xe22f; n=(c.p&2u) ? 2 : 4; break;
    case 0xe22a:
        if (!wr(b,0x2247,c.a)) return false;
        c.pc=0xe22d; n=5; break;
    case 0xe22d: c.pc=0xe263; n=4; break;
    default: {
        bool found=false; n=0;
        for (unsigned i=0;i<sizeof compares/sizeof compares[0];i++) {
            if (c.pc==compares[i].pc) {
                uint8_t v=compares[i].value;
                c.p=(uint8_t)((c.p&~1u)|(c.a>=v ? 1u : 0u));
                nz(&c,(uint8_t)(c.a-v)); c.pc+=2u; n=2; found=true; break;
            }
            if (c.pc==compares[i].pc+2u) {
                c.pc=(c.p&2u) ? (compares[i].carry ? 0xe265 : 0xe263) :
                    (uint16_t)(c.pc+2u);
                n=(c.p&2u) ? 4 : 2; found=true; break;
            }
        }
        if (!found) return false;
    }}
    *cpu=c; *cycles=n; return true;
}
/* $E900 is shared by several CD commands. Route only the complete $EDEA
 * caller frame above, leaving the device and each instruction to its owner.
 * Phase changes execute no instruction and never consume clock debt. */
TheronV1CdSeekResult theron_v1_syscard_cd_seek_transport_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,unsigned *phase,unsigned *cycles)
{
    if (!b || !b->bound || !c || !phase || !cycles || *phase<1 || *phase>21)
        return THERON_CD_SEEK_INVALID;
    unsigned p=*phase, n=0;
    /* REQUEST SENSE uses the same $E900 transport with its own complete
     * $F065 caller frame. Preserve the outer classifier phase. */
    if (p>=13u && p<=17u) {
        unsigned nested=p-12u;
        TheronV1CdSeekResult r=theron_v1_syscard_cd_seek_transport_step(b,c,&nested,cycles);
        if (r==THERON_CD_SEEK_STEP)
            *phase=c->pc==0xf066u ? 18u : nested+12u;
        else *phase=p;
        return r;
    }
    for (unsigned transitions=0;transitions<8;transitions++) {
        if (p==1) {
            TheronV1CdHwPrefixResult r=theron_v1_syscard_cd_hw_prefix_step(b,c,&n);
            if (r==THERON_CD_HW_PREFIX_BOUNDARY) { p=2; continue; }
            if (r!=THERON_CD_HW_PREFIX_STEP) return THERON_CD_SEEK_INVALID;
        } else if (p==2) {
            TheronV1CdSelectResult r=theron_v1_syscard_cd_select_step(b,c,&n);
            if (r==THERON_CD_SELECT_BOUNDARY) { p=c->pc==0xe908u ? 1 : 3; continue; }
            if (r!=THERON_CD_SELECT_STEP) return THERON_CD_SEEK_INVALID;
        } else if (p==3) {
            TheronV1CdHandshakeResult r=theron_v1_syscard_cd_handshake_step(b,c,&n);
            if (r==THERON_CD_HANDSHAKE_BOUNDARY) {
                p=(c->pc==0xec51u || c->pc==0xecc9u) ? 4 : 2; continue;
            }
            if (r!=THERON_CD_HANDSHAKE_STEP) return THERON_CD_SEEK_INVALID;
        } else if (p==4) {
            TheronV1CdInputResult r=theron_v1_syscard_cd_input_step(b,c,&n);
            if (r==THERON_CD_INPUT_BOUNDARY) { p=5; continue; }
            if (r!=THERON_CD_INPUT_STEP) return THERON_CD_SEEK_INVALID;
        } else if (p==6) {
            /* $EDEB resumes after $E900. The two nested BIOS calls retain
             * their real return words for the existing completion owner. */
            if (!outer(b,c->sp,0)) return THERON_CD_SEEK_INVALID;
            TheronV1ColdCpu t=*c;
            switch (t.pc) {
            case 0xedeb: case 0xedf5:
                t.p=(uint8_t)((t.p&~1u)|(t.a>=(t.pc==0xedeb ? 0xc8 : 0) ? 1u : 0u));
                nz(&t,(uint8_t)(t.a-(t.pc==0xedeb ? 0xc8 : 0)));
                t.pc+=2; n=2; break;
            case 0xeded: t.pc=(t.p&2u) ? 0xedef : 0xedf2; n=(t.p&2u) ? 2 : 4; break;
            case 0xedef: case 0xedf2: case 0xedf9:
                if (!call(b,&t,t.pc==0xedef ? 0xeb5e : t.pc==0xedf2 ? 0xe9c5 : 0xe20b))
                    return THERON_CD_SEEK_INVALID;
                n=7;
                if (c->pc==0xedef) p=7;
                else if (c->pc==0xedf2) p=8;
                else p=10;
                break;
            case 0xedf7: t.pc=(t.p&2u) ? 0xedfe : 0xedf9; n=(t.p&2u) ? 4 : 2; break;
            case 0xedfc: t.pc=(t.p&1u) ? 0xedfe : 0xedff; n=(t.p&1u) ? 2 : 4; break;
            case 0xedfe:
                if (!rts(b,&t)) return THERON_CD_SEEK_INVALID;
                n=7; *c=t; *phase=0; *cycles=n; return THERON_CD_SEEK_HANDOFF;
            case 0xedff:
                if (!call(b,&t,0xf318)) return THERON_CD_SEEK_INVALID;
                p=10; n=7; break;
            default: return THERON_CD_SEEK_INVALID;
            }
            *c=t;
        } else if (p==7 || p==8) {
            TheronV1CdFinishResult r=theron_v1_syscard_cd_finish_step(b,c,&n);
            if (r==THERON_CD_FINISH_BOUNDARY && p==8 && c->pc==0xe9cau) {
                p=9; continue;
            }
            if (r!=THERON_CD_FINISH_STEP && r!=THERON_CD_FINISH_RETURN)
                return THERON_CD_SEEK_INVALID;
            if ((p==7 && c->pc==0xedf2u) || (p==8 && c->pc==0xedf5u)) p=6;
        } else if (p==9 || p==10) {
            TheronV1CdRecoveryResult r=theron_v1_syscard_cd_recovery_step(b,c,&n);
            if (r!=THERON_CD_RECOVERY_STEP) return THERON_CD_SEEK_INVALID;
            if (c->pc==0xedf5u || c->pc==0xedfcu) p=6;
            else if (c->pc==0xee02u) p=11;
            else if (p==10 && c->pc==0xe900u) p=13;
        } else if (p==11) {
            /* Retry after restoring the registers saved at $EDFF. */
            if (!outer(b,c->sp,0)) return THERON_CD_SEEK_INVALID;
            TheronV1ColdCpu t=*c;
            uint8_t v;
            switch (t.pc) {
            case 0xee02:
                if (!rd(b,0x227c,&t.a)) return THERON_CD_SEEK_INVALID;
                nz(&t,t.a); t.pc=0xee05; n=5; break;
            case 0xee05:
                t.p=(uint8_t)((t.p&~1u)|(t.a>=0x10 ? 1u : 0u));
                nz(&t,(uint8_t)(t.a-0x10)); t.pc=0xee07; n=2; break;
            case 0xee07: t.pc=(t.p&1u) ? 0xee09 : 0xedd1; n=(t.p&1u) ? 2 : 4; break;
            case 0xee09: t.a=1; nz(&t,t.a); t.pc=0xee0b; n=2; break;
            case 0xee0b:
                v=t.a; if (!wr(b,0x2273,v)) return THERON_CD_SEEK_INVALID;
                t.pc=0xee0e; n=5; break;
            case 0xee0e: t.pc=0xedd1; n=4; break;
            default: return THERON_CD_SEEK_INVALID;
            }
            *c=t;
            if (c->pc==0xedd1u) p=12;
        } else if (p==12) {
            TheronV1CdSeekResult r=theron_v1_syscard_cd_seek_step(b,c,&n);
            if (r==THERON_CD_SEEK_HANDOFF) p=1;
            else if (r!=THERON_CD_SEEK_STEP) return THERON_CD_SEEK_INVALID;
        } else if (p==18) {
            if (c->pc>=0xe221u && c->pc<=0xe262u) {
                if (!sense_result(b,c,&n)) return THERON_CD_SEEK_INVALID;
                if (c->pc==0xe263u || c->pc==0xe265u) p=10;
            } else {
                TheronV1CdRecoveryResult r=theron_v1_syscard_cd_recovery_step(b,c,&n);
                if (r!=THERON_CD_RECOVERY_STEP) return THERON_CD_SEEK_INVALID;
                if (c->pc==0xea3bu) p=19;
                else if (c->pc==0xe9c5u) p=20;
                else if (c->pc==0xe221u) p=18;
            }
        } else if (p==19) {
            TheronV1CddaPauseContinueResult r=
                theron_v1_syscard_cdda_pause_continue_step(b,c,&n);
            if (r!=THERON_CDDA_PAUSE_CONTINUE_STEP) return THERON_CD_SEEK_INVALID;
            if (c->pc==0xf07bu) p=18;
        } else if (p==20) {
            TheronV1CdFinishResult r=theron_v1_syscard_cd_finish_step(b,c,&n);
            if (r==THERON_CD_FINISH_BOUNDARY && c->pc==0xe9cau) { p=21; continue; }
            if (r!=THERON_CD_FINISH_STEP && r!=THERON_CD_FINISH_RETURN)
                return THERON_CD_SEEK_INVALID;
            if (c->pc==0xf07eu) p=18;
        } else if (p==21) {
            TheronV1CdRecoveryResult r=theron_v1_syscard_cd_recovery_step(b,c,&n);
            if (r!=THERON_CD_RECOVERY_STEP) return THERON_CD_SEEK_INVALID;
            if (c->pc==0xf07eu) p=18;
        } else {
            TheronV1CdFinishResult r=theron_v1_syscard_cd_finish_step(b,c,&n);
            if (r==THERON_CD_FINISH_BOUNDARY) {
                *phase=p; *cycles=0; return THERON_CD_SEEK_HANDOFF;
            }
            if (r!=THERON_CD_FINISH_STEP && r!=THERON_CD_FINISH_RETURN)
                return THERON_CD_SEEK_INVALID;
        }
        /* $E900 can RTS directly from the status handler as well as
         * through the data/status completion owner. */
        if (c->pc==0xedebu && outer(b,c->sp,0)) {
            p=6;
        }
        *phase=p; *cycles=n; return THERON_CD_SEEK_STEP;
    }
    return THERON_CD_SEEK_INVALID;
}
