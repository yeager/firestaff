#include "theron_v1_syscard_cd_seek.h"
#include "theron_v1_syscard_cd_context.h"
#include "theron_v1_syscard_cd_recovery.h"
#include "theron_v1_syscard_cdda_pause_prefix.h"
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
static bool call(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint16_t dest,unsigned len)
{
    uint16_t ret=(uint16_t)(c->pc+len-1u);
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
static bool status(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off)
{ return theron_v1_syscard_cd_seek_context(b,sp,off,0xedf4) || theron_v1_syscard_cd_sense_frame(b,sp,off,0xf07d) ||
    (frame(b,sp,off,0xe1,0xef) && theron_v1_syscard_cdda_pause_context(b,sp,off+2u)) ||
    (frame(b,sp,off,0xb4,0xef) && theron_v1_syscard_cdda_pause_caller(b,sp,off+2u)) ||
    (frame(b,sp,off,0x61,0xec) && outer(b,sp,off+2u)); }
static bool pause_error(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off)
{
    return (frame(b,sp,off,0xbb,0xef) && theron_v1_syscard_cdda_pause_caller(b,sp,off+2u)) ||
        (frame(b,sp,off,0xe8,0xef) && theron_v1_syscard_cdda_pause_context(b,sp,off+2u));
}
/* $E213 saves the live command before calling $F053 for REQUEST SENSE.
 * Preserve the original recovery caller beneath the $E220 frame. */
static bool sense_caller(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off)
{
    return theron_v1_syscard_cd_seek_context(b,sp,off,0xedfb) ||
        pause_error(b,sp,off) ||
        ((frame(b,sp,off,0x68,0xec) || frame(b,sp,off,0xed,0xec)) &&
         outer(b,sp,off+2u));
}
static bool sense_command(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off)
{
    return frame(b,sp,off,0x20,0xe2) && sense_caller(b,sp,off+2u);
}
bool theron_v1_syscard_cd_sense_frame(TheronV1SceneColdMappedBus *b,
    uint8_t sp,unsigned off,uint16_t ret)
{
    return (ret==0xf065u || ret==0xf07au || ret==0xf07du) &&
        frame(b,sp,off,(uint8_t)ret,(uint8_t)(ret>>8)) &&
        sense_command(b,sp,off+2u);
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v==0 ? 2u : 0u)); }
static void cmp(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~1u)|(c->a>=v ? 1u : 0u)); nz(c,(uint8_t)(c->a-v)); }
TheronV1CdRecoveryResult theron_v1_syscard_cd_recovery_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!b || !b->bound || !cpu || !cycles || b->mpr[0]!=0xff ||
        b->mpr[1]!=0xf8 || b->mpr[7]!=0 || (cpu->p&0x28u))
        return THERON_CD_RECOVERY_INVALID;
    uint16_t pc=cpu->pc;
    bool valid;
    if (pc==0xe221u && sense_caller(b,cpu->sp,0)) {
        *cycles=0; return THERON_CD_RECOVERY_BOUNDARY;
    }
    if (pc>=0xf066u && pc<=0xf090u) {
        unsigned off=(pc>=0xf07fu && pc<=0xf08fu) ? 1u : 0u;
        valid=sense_command(b,cpu->sp,off);
    } else if (pc==0xe900u)
        valid=frame(b,cpu->sp,0,0x65,0xf0) && sense_command(b,cpu->sp,2);
    else if (pc>=0xf053u && pc<=0xf063u)
        valid=sense_command(b,cpu->sp,0);
    else if (pc>=0xf0eeu && pc<=0xf103u) {
        unsigned off=(pc==0xf0eeu || pc==0xf0f8u || pc==0xf0f9u || pc==0xf103u) ? 0u : 1u;
        uint8_t lo=pc<0xf0f9u ? 0x58u : 0x55u;
        valid=frame(b,cpu->sp,off,lo,0xf0) && sense_command(b,cpu->sp,off+2u);
    } else if (pc>=0xe8e3u && pc<=0xe8ffu)
        valid=frame(b,cpu->sp,0,0xcf,0xe9) && status(b,cpu->sp,2);
    else if (pc>=0xe9cau && pc<=0xe9d2u) valid=status(b,cpu->sp,0);
    else if (pc>=0xe20bu && pc<=0xe266u)
        valid=theron_v1_syscard_cd_seek_context(b,cpu->sp,0,0xedfb) ||
            pause_error(b,cpu->sp,0) ||
            ((frame(b,cpu->sp,0,0x68,0xec) || frame(b,cpu->sp,0,0xed,0xec)) &&
             outer(b,cpu->sp,2));
    else if (pc>=0xf318u && pc<=0xf326u) {
        unsigned off=pc==0xf318u ? 0u : pc==0xf319u || pc==0xf325u ? 1u : pc==0xf326u ? 0u : 2u;
        valid=theron_v1_syscard_cd_seek_context(b,cpu->sp,off,0xee01) ||
            (frame(b,cpu->sp,off,0xf3,0xec) && outer(b,cpu->sp,off+2u)) ||
            (frame(b,cpu->sp,off,0xed,0xef) && theron_v1_syscard_cdda_pause_context(b,cpu->sp,off+2u));
    } else valid=outer(b,cpu->sp,0);
    if (!valid) return THERON_CD_RECOVERY_INVALID;
    if (pc==0xec62u || pc==0xec6bu || pc==0xeceeu) {
        *cycles=0; return THERON_CD_RECOVERY_RESUME;
    }
    if (pc==0xe900u || pc==0xec0bu) {
        *cycles=0; return THERON_CD_RECOVERY_BOUNDARY;
    }
    TheronV1ColdCpu c=*cpu;
    uint8_t v;
    unsigned n;
    switch(c.pc) {
    /* $E213..$E220: copy all ten command bytes in descending order. */
    case 0xe213: c.y=9; nz(&c,c.y); c.pc=0xe215; n=2; break;
    case 0xe215:
        if (!rd(b,(uint16_t)(0x224cu+c.y),&c.a)) return THERON_CD_RECOVERY_INVALID;
        nz(&c,c.a); c.pc=0xe218; n=5; break;
    case 0xe218:
        if (!wr(b,(uint16_t)(0x2291u+c.y),c.a)) return THERON_CD_RECOVERY_INVALID;
        c.pc=0xe21b; n=5; break;
    case 0xe21b: --c.y; nz(&c,c.y); c.pc=0xe21c; n=2; break;
    case 0xe21c: c.pc=(c.p&0x80u) ? 0xe21e : 0xe215; n=(c.p&0x80u) ? 2 : 4; break;
    case 0xe21e: if (!call(b,&c,0xf053,3)) return THERON_CD_RECOVERY_INVALID; n=7; break;
    /* $F053 prepares the real $03 command. The caller routes $E900
     * through the live CD handshake and resumes at $F066. */
    case 0xf053: case 0xf056:
        if (!call(b,&c,pc==0xf053u ? 0xf0f9u : 0xf0eeu,3))
            return THERON_CD_RECOVERY_INVALID;
        n=7; break;
    /* $F066 resumes the live command exchange. Read data through $EA3B,
     * then obtain status through $E9C5. */
    case 0xf066: cmp(&c,0xc8); c.pc=0xf068; n=2; break;
    case 0xf068: c.pc=(c.p&2u) ? 0xf06a : 0xf07b; n=(c.p&2u) ? 2 : 4; break;
    case 0xf06a: case 0xf06e: case 0xf072:
        c.a=pc==0xf06a ? 0x56 : pc==0xf06e ? 0x22 : 0x0a;
        nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xf06c: case 0xf070: case 0xf074: case 0xf076:
        if (!wr(b,pc==0xf06c ? 0x20fa : pc==0xf070 ? 0x20fb :
                   pc==0xf074 ? 0x20f8 : 0x20f9,pc==0xf076 ? 0 : c.a))
            return THERON_CD_RECOVERY_INVALID;
        c.pc+=2; n=4; break;
    case 0xf078: case 0xf07b:
        if (!call(b,&c,pc==0xf078 ? 0xea3b : 0xe9c5,3)) return THERON_CD_RECOVERY_INVALID;
        n=7; break;
    case 0xf07e: if (!push(b,&c,c.a)) return THERON_CD_RECOVERY_INVALID;
        ++c.pc; n=3; break;
    case 0xf07f: cmp(&c,0); c.pc=0xf081; n=2; break;
    case 0xf081: c.pc=(c.p&2u) ? 0xf083 : 0xf08f; n=(c.p&2u) ? 2 : 4; break;
    case 0xf083: case 0xf089:
        if (!rd(b,pc==0xf083 ? 0x2258 : 0x225f,&c.a)) return THERON_CD_RECOVERY_INVALID;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0xf086: case 0xf08c:
        if (!wr(b,pc==0xf086 ? 0x227d : 0x227c,c.a)) return THERON_CD_RECOVERY_INVALID;
        c.pc+=3; n=5; break;
    case 0xf08f: if (!pull(b,&c,&c.a)) return THERON_CD_RECOVERY_INVALID;
        nz(&c,c.a); ++c.pc; n=4; break;
    case 0xf090: if (!rts(b,&c)) return THERON_CD_RECOVERY_INVALID;
        n=7; break;
    case 0xf059: case 0xf05e:
        c.a=pc==0xf059u ? 3u : 10u; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xf05b: case 0xf060:
        if (!wr(b,pc==0xf05bu ? 0x224cu : 0x2250u,c.a)) return THERON_CD_RECOVERY_INVALID;
        c.pc+=3; n=5; break;
    case 0xf063: if (!call(b,&c,0xe900,3)) return THERON_CD_RECOVERY_INVALID; n=7; break;
    case 0xf0ee: case 0xf0f9:
        if (!push(b,&c,c.x)) return THERON_CD_RECOVERY_INVALID;
        ++c.pc; n=3; break;
    case 0xf0ef: case 0xf0fa: c.x=9; nz(&c,c.x); c.pc+=2; n=2; break;
    case 0xf0f1: case 0xf0fc:
        if (!wr(b,(uint16_t)((pc==0xf0f1u ? 0x224cu : 0x2256u)+c.x),0))
            return THERON_CD_RECOVERY_INVALID;
        c.pc+=3; n=5; break;
    case 0xf0f4: case 0xf0ff: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 0xf0f5: case 0xf100:
        c.pc=(c.p&0x80u) ? (uint16_t)(pc+2u) : (uint16_t)(pc-4u);
        n=(c.p&0x80u) ? 2 : 4; break;
    case 0xf0f7: case 0xf102:
        if (!pull(b,&c,&c.x)) return THERON_CD_RECOVERY_INVALID;
        nz(&c,c.x); ++c.pc; n=4; break;
    case 0xf0f8: case 0xf103: if (!rts(b,&c)) return THERON_CD_RECOVERY_INVALID; n=7; break;
    case 0xe9ca:
        if (!wr(b,0x229b,0)) return THERON_CD_RECOVERY_INVALID;
        c.pc=0xe9cd; n=5; break;
    case 0xe9cd: if (!call(b,&c,0xe8e3,3)) return THERON_CD_RECOVERY_INVALID; n=7; break;
    case 0xe9d0: c.a=6; nz(&c,c.a); c.pc=0xe9d2; n=2; break;
    case 0xe9d2: if (!rts(b,&c)) return THERON_CD_RECOVERY_INVALID; n=7; break;
    case 0xe8e3: c.a=2; nz(&c,c.a); c.pc=0xe8e5; n=2; break;
    case 0xe8e5:
        if (!rd(b,0x1804,&v) || !wr(b,0x1804,(uint8_t)(v|c.a)))
            return THERON_CD_RECOVERY_INVALID;
        c.p=(uint8_t)((c.p&~0xc2u)|(v&0xc0u)|((v|c.a) ? 0u : 2u));
        c.pc=0xe8e8; n=7; break;
    case 0xe8e8: c.y=10; nz(&c,c.y); c.pc=0xe8ea; n=2; break;
    case 0xe8ea: c.x=0x3b; nz(&c,c.x); c.pc=0xe8ec; n=2; break;
    case 0xe8ec: case 0xe8fc: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 0xe8ed: c.pc=(c.p&2u) ? 0xe8ef : 0xe8ec; n=(c.p&2u) ? 2 : 4; break;
    case 0xe8ef: --c.y; nz(&c,c.y); c.pc=0xe8f0; n=2; break;
    case 0xe8f0: c.pc=(c.p&2u) ? 0xe8f2 : 0xe8ea; n=(c.p&2u) ? 2 : 4; break;
    case 0xe8f2:
        if (!rd(b,0x1804,&c.a)) return THERON_CD_RECOVERY_INVALID;
        nz(&c,c.a); c.pc=0xe8f5; n=5; break;
    case 0xe8f5: c.a&=0xfdu; nz(&c,c.a); c.pc=0xe8f7; n=2; break;
    case 0xe8f7:
        if (!wr(b,0x1804,c.a)) return THERON_CD_RECOVERY_INVALID;
        c.pc=0xe8fa; n=5; break;
    case 0xe8fa: c.x=0x77; nz(&c,c.x); c.pc=0xe8fc; n=2; break;
    case 0xe8fd: c.pc=(c.p&2u) ? 0xe8ff : 0xe8fc; n=(c.p&2u) ? 2 : 4; break;
    case 0xe8ff: if (!rts(b,&c)) return THERON_CD_RECOVERY_INVALID; n=7; break;
    case 0xec69: c.pc=(c.p&1u) ? 0xec6b : 0xec73; n=(c.p&1u) ? 2 : 4; break;
    case 0xec66: case 0xeceb:
        if (!call(b,&c,0xe20b,3)) return THERON_CD_RECOVERY_INVALID;
        n=7; break;
    case 0xe20b: cmp(&c,6); c.pc=0xe20d; n=2; break;
    case 0xe20d: c.pc=(c.p&2u) ? 0xe263 : 0xe20f; n=(c.p&2u) ? 4 : 2; break;
    case 0xe20f: cmp(&c,2); c.pc=0xe211; n=2; break;
    case 0xe211: c.pc=(c.p&2u) ? 0xe213 : 0xe263; n=(c.p&2u) ? 2 : 4; break;
    case 0xe263: c.p&=(uint8_t)~1u; c.pc=0xe264; n=2; break;
    case 0xe265: c.p|=1u; c.pc=0xe266; n=2; break;
    case 0xe264: case 0xe266:
        if (!rts(b,&c)) return THERON_CD_RECOVERY_INVALID;
        n=7; break;
    case 0xec73: c.pc=0xecf1; n=4; break;
    case 0xecf1: if (!call(b,&c,0xf318,3)) return THERON_CD_RECOVERY_INVALID; n=7; break;
    case 0xf318: if (!push(b,&c,c.x)) return THERON_CD_RECOVERY_INVALID; c.pc=0xf319; n=3; break;
    case 0xf319: if (!push(b,&c,c.a)) return THERON_CD_RECOVERY_INVALID; c.pc=0xf31a; n=3; break;
    case 0xf31a: c.x=7; nz(&c,c.x); c.pc=0xf31c; n=2; break;
    case 0xf31c:
        if (!rd(b,(uint16_t)(0x2260u+c.x),&c.a)) return THERON_CD_RECOVERY_INVALID;
        nz(&c,c.a); c.pc=0xf31f; n=5; break;
    case 0xf31f:
        if (!wr(b,(uint16_t)(0x20f8u+c.x),c.a)) return THERON_CD_RECOVERY_INVALID;
        c.pc=0xf321; n=4; break;
    case 0xf321: --c.x; nz(&c,c.x); c.pc=0xf322; n=2; break;
    case 0xf322: c.pc=(c.p&0x80u) ? 0xf324 : 0xf31c; n=(c.p&0x80u) ? 2 : 4; break;
    case 0xf324: if (!pull(b,&c,&c.a)) return THERON_CD_RECOVERY_INVALID; nz(&c,c.a); c.pc=0xf325; n=4; break;
    case 0xf325: if (!pull(b,&c,&c.x)) return THERON_CD_RECOVERY_INVALID; nz(&c,c.x); c.pc=0xf326; n=4; break;
    case 0xf326: if (!rts(b,&c)) return THERON_CD_RECOVERY_INVALID; n=7; break;
    case 0xecf4:
        if (!rd(b,0x227c,&c.a)) return THERON_CD_RECOVERY_INVALID;
        nz(&c,c.a); c.pc=0xecf7; n=5; break;
    case 0xecf7: cmp(&c,0x10); c.pc=0xecf9; n=2; break;
    case 0xecf9: c.pc=(c.p&1u) ? 0xecfb : 0xed00; n=(c.p&1u) ? 2 : 4; break;
    case 0xecfb: c.a=1; nz(&c,c.a); c.pc=0xecfd; n=2; break;
    case 0xecfd:
        if (!wr(b,0x2273,c.a)) return THERON_CD_RECOVERY_INVALID;
        c.pc=0xed00; n=5; break;
    case 0xed00: c.pc=0xec0b; n=4; break;
    default: return THERON_CD_RECOVERY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_CD_RECOVERY_STEP;
}
