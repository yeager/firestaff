#include "theron_v1_syscard_cdda_pause_prefix.h"
#include "theron_v1_native_boot_pointer.h"

static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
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
static bool call(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint16_t dest,unsigned len)
{
    uint16_t ret=(uint16_t)(c->pc+len-1u);
    if (!push(b,c,(uint8_t)(ret>>8)) || !push(b,c,(uint8_t)ret)) return false;
    c->pc=dest; return true;
}
static bool rts(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{
    uint8_t lo,hi;
    if (!pop(b,c,&lo) || !pop(b,c,&hi)) return false;
    c->pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); return true;
}
static bool frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,uint16_t raw)
{
    uint8_t lo,hi;
    return rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+1u)),&lo) &&
        rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+2u)),&hi) &&
        (uint16_t)(lo|((uint16_t)hi<<8))==raw;
}
bool theron_v1_syscard_cdda_pause_caller(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off)
{
    /* The regional bank $68 uses JSR. Bank $80 uses the $4328
     * indirect jump with a source-pushed $432A return word. */
    uint16_t raw;
    uint8_t lo,hi,op,l,h;
    if (!b || !b->bound ||
        !rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+1u)),&lo) ||
        !rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+2u)),&hi)) return false;
    raw=(uint16_t)(lo|((uint16_t)hi<<8));
    if ((raw==0x4876u || raw==0x488du) && b->mpr[2]==0x80u && b->mpr[3]==0x81u &&
        b->mpr[4]==0x69u && b->mpr[5]==0x6au && b->mpr[6]==0x6bu &&
        theron_v1_native_stage_root_frame(b,sp,off+2u)) {
        static const uint8_t subq[]={0x20,0x1e,0xe0}, pause[]={0x20,0x18,0xe0};
        const uint8_t *call=raw==0x4876u ? subq : pause;
        uint16_t at=raw==0x4876u ? 0x4874u : 0x488bu;
        for (unsigned i=0;i<3;i++)
            if (!rd(b,(uint16_t)(at+i),&op) || op!=call[i]) return false;
        return true;
    }
    if (b->mpr[2]==0x80u) {
        /* The bank-$81 $61C4 stub calls CD_PAUSE directly after
         * returning from CD_FADE. Its older $432A frame remains below. */
        if (raw==0x4028u && b->mpr[3]==0x81u && b->mpr[4]==0x69u &&
            b->mpr[5]==0x6au && b->mpr[6]==0x6bu &&
            frame(b,sp,off+2u,0x432au) &&
            theron_v1_native_stage_root_frame(b,sp,off+6u)) {
            static const uint8_t call[]={0x20,0x18,0xe0};
            for (unsigned i=0;i<sizeof call;i++)
                if (!rd(b,(uint16_t)(0x4026u+i),&op) || op!=call[i]) return false;
            return true;
        }
        static const uint8_t code[]={0xa5,0x1c,0x48,0xa5,0x1d,0x48,0x20,
            0xb9,0x41,0xa9,0x43,0x48,0xa9,0x2a,0x48,0x6c,0x1c,0x20};
        if (raw!=0x432au || b->mpr[3]!=0x81u || b->mpr[4]!=0x69u ||
            b->mpr[5]!=0x6au || b->mpr[6]!=0x6bu ||
            !theron_v1_native_stage_root_frame(b,sp,off+4u)) return false;
        for (unsigned i=0;i<sizeof code;i++)
            if (!rd(b,(uint16_t)(0x4319u+i),&op) || op!=code[i]) return false;
        return true;
    }
    if (b->mpr[2]!=0x68u) return false;
    if (raw!=0x4452u && raw!=0x44a8u && raw!=0x4458u && raw!=0x44aeu) return false;
    return rd(b,(uint16_t)(raw-2u),&op) && rd(b,(uint16_t)(raw-1u),&l) &&
        rd(b,raw,&h) && op==0x20 && l==0x18 && h==0xe0;
}
bool theron_v1_syscard_cdda_pause_context(TheronV1SceneColdMappedBus *b,
    uint8_t sp,unsigned off)
{
    return b && b->bound &&
        ((frame(b,sp,off,0xef9du) &&
          theron_v1_syscard_cdda_pause_caller(b,sp,off+2u)) ||
         (frame(b,sp,off,0x4876u) &&
          theron_v1_syscard_cdda_pause_caller(b,sp,off)));
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v==0 ? 2u : 0u)); }
TheronV1CddaPausePrefixResult theron_v1_syscard_cdda_pause_prefix_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!b || !b->bound || !cpu || !cycles || b->mpr[0]!=0xffu ||
        b->mpr[1]!=0xf8u || b->mpr[7]!=0 || (cpu->p&0x28u))
        return THERON_CDDA_PAUSE_PREFIX_INVALID;
    uint16_t pc=cpu->pc;
    bool valid;
    if (pc>=0xf309u && pc<=0xf317u) {
        unsigned off=(pc==0xf309u || pc==0xf317u) ? 0u :
            (pc==0xf30au || pc==0xf316u) ? 1u : 2u;
        valid=frame(b,cpu->sp,off,0xefc1u) &&
            theron_v1_syscard_cdda_pause_context(b,cpu->sp,off+2u);
    } else if (pc>=0xf0eeu && pc<=0xf0f8u) {
        unsigned off=(pc==0xf0eeu || pc==0xf0f8u) ? 0u : 1u;
        valid=frame(b,cpu->sp,off,0xefc4u) &&
            theron_v1_syscard_cdda_pause_context(b,cpu->sp,off+2u);
    } else if (pc>=0xefbfu && pc<=0xefcfu) {
        valid=theron_v1_syscard_cdda_pause_context(b,cpu->sp,0);
    } else if (pc==0xe01eu)
        valid=frame(b,cpu->sp,0,0x4876u) &&
            theron_v1_syscard_cdda_pause_caller(b,cpu->sp,0);
    else valid=!frame(b,cpu->sp,0,0x4876u) &&
        theron_v1_syscard_cdda_pause_caller(b,cpu->sp,0);
    if (!valid) return THERON_CDDA_PAUSE_PREFIX_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n=0;
    TheronV1CddaPausePrefixResult result=THERON_CDDA_PAUSE_PREFIX_STEP;
    switch(c.pc) {
    case 0xe018: c.pc=0xef94; n=4; break;
    case 0xe01e: c.pc=0xefbf; n=4; break;
    case 0xef94: c.a=0x56; nz(&c,c.a); c.pc=0xef96; n=2; break;
    case 0xef96: case 0xef9a:
        if (!wr(b,c.pc==0xef96 ? 0x20fa : 0x20fb,c.a)) return THERON_CDDA_PAUSE_PREFIX_INVALID;
        c.pc+=2; n=4; break;
    case 0xef98: c.a=0x22; nz(&c,c.a); c.pc=0xef9a; n=2; break;
    case 0xef9c: if (!call(b,&c,0xefbf,2)) return THERON_CDDA_PAUSE_PREFIX_INVALID; n=8; break;
    case 0xefbf: case 0xefc2:
        if (!call(b,&c,c.pc==0xefbf ? 0xf309 : 0xf0ee,3)) return THERON_CDDA_PAUSE_PREFIX_INVALID;
        n=7; break;
    case 0xefc5: case 0xefca:
        c.a=c.pc==0xefc5 ? 0xdd : 0x0a; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xefc7: case 0xefcc:
        if (!wr(b,c.pc==0xefc7 ? 0x224c : 0x224d,c.a)) return THERON_CDDA_PAUSE_PREFIX_INVALID;
        c.pc+=3; n=5; break;
    case 0xefcf:
        if (!call(b,&c,0xe900,3)) return THERON_CDDA_PAUSE_PREFIX_INVALID;
        n=7; result=THERON_CDDA_PAUSE_PREFIX_SUBQ; break;
    case 0xf309: if (!push(b,&c,c.x)) return THERON_CDDA_PAUSE_PREFIX_INVALID; ++c.pc; n=3; break;
    case 0xf30a: if (!push(b,&c,c.a)) return THERON_CDDA_PAUSE_PREFIX_INVALID; ++c.pc; n=3; break;
    case 0xf30b: c.x=7; nz(&c,c.x); c.pc=0xf30d; n=2; break;
    case 0xf30d:
        if (c.x>7 || !rd(b,(uint16_t)(0x20f8u+c.x),&c.a)) return THERON_CDDA_PAUSE_PREFIX_INVALID;
        nz(&c,c.a); c.pc=0xf30f; n=4; break;
    case 0xf30f:
        if (c.x>7 || !wr(b,(uint16_t)(0x2260u+c.x),c.a)) return THERON_CDDA_PAUSE_PREFIX_INVALID;
        c.pc=0xf312; n=5; break;
    case 0xf312: --c.x; nz(&c,c.x); c.pc=0xf313; n=2; break;
    case 0xf313: c.pc=(c.p&0x80u) ? 0xf315 : 0xf30d; n=(c.p&0x80u) ? 2 : 4; break;
    case 0xf315: case 0xf316:
        if (!pop(b,&c,c.pc==0xf315 ? &c.a : &c.x)) return THERON_CDDA_PAUSE_PREFIX_INVALID;
        nz(&c,c.pc==0xf315 ? c.a : c.x); ++c.pc; n=4; break;
    case 0xf317: if (!rts(b,&c)) return THERON_CDDA_PAUSE_PREFIX_INVALID; n=7; break;
    case 0xf0ee: if (!push(b,&c,c.x)) return THERON_CDDA_PAUSE_PREFIX_INVALID; ++c.pc; n=3; break;
    case 0xf0ef: c.x=9; nz(&c,c.x); c.pc=0xf0f1; n=2; break;
    case 0xf0f1:
        if (c.x>9 || !wr(b,(uint16_t)(0x224cu+c.x),0)) return THERON_CDDA_PAUSE_PREFIX_INVALID;
        c.pc=0xf0f4; n=5; break;
    case 0xf0f4: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 0xf0f5: c.pc=(c.p&2u) ? 0xf0f7 : 0xf0f1; n=(c.p&2u) ? 2 : 4; break;
    case 0xf0f7: if (!pop(b,&c,&c.x)) return THERON_CDDA_PAUSE_PREFIX_INVALID; nz(&c,c.x); ++c.pc; n=4; break;
    case 0xf0f8: if (!rts(b,&c)) return THERON_CDDA_PAUSE_PREFIX_INVALID; n=7; break;
    default: return THERON_CDDA_PAUSE_PREFIX_INVALID;
    }
    *cpu=c; *cycles=n; return result;
}
