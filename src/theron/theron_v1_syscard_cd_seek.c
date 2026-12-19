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
        raw==0xeddbu || raw==0xede2u || raw==0xedeau) &&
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

/* $E900 is shared by several CD commands. Route only the complete $EDEA
 * caller frame above, leaving the device and each instruction to its owner.
 * Phase changes execute no instruction and never consume clock debt. */
TheronV1CdSeekResult theron_v1_syscard_cd_seek_transport_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,unsigned *phase,unsigned *cycles)
{
    if (!b || !b->bound || !c || !phase || !cycles || *phase<1 || *phase>5)
        return THERON_CD_SEEK_INVALID;
    unsigned p=*phase, n=0;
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
        } else {
            TheronV1CdFinishResult r=theron_v1_syscard_cd_finish_step(b,c,&n);
            if (r==THERON_CD_FINISH_BOUNDARY) {
                *phase=p; *cycles=0; return THERON_CD_SEEK_HANDOFF;
            }
            if (r!=THERON_CD_FINISH_STEP && r!=THERON_CD_FINISH_RETURN)
                return THERON_CD_SEEK_INVALID;
            if (r==THERON_CD_FINISH_RETURN && c->pc==0xedebu) {
                *phase=0; *cycles=n; return THERON_CD_SEEK_HANDOFF;
            }
        }
        /* $E900 can RTS directly from the status handler as well as
         * through the data/status completion owner. */
        if (c->pc==0xedebu && outer(b,c->sp,0)) {
            *phase=0; *cycles=n; return THERON_CD_SEEK_HANDOFF;
        }
        *phase=p; *cycles=n; return THERON_CD_SEEK_STEP;
    }
    return THERON_CD_SEEK_INVALID;
}
