#include "theron_v1_syscard_cd_context.h"
#include "theron_v1_syscard_cd_read_prefix.h"
static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,
    uint8_t lo,uint8_t hi)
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
    return (frame(b,sp,off,0xe2,0x81) && frame(b,sp,off+2u,0x11,0x80) &&
            frame(b,sp,off+4u,0x13,0x40)) ||
        (frame(b,sp,off,0xcf,0x40) && frame(b,sp,off+2u,0x6b,0x40)) ||
        (frame(b,sp,off,0xf7,0xeb) && (frame(b,sp,off+2u,0xa6,0x40) || theron_v1_syscard_cd_save_exec_frame(b,sp,off+2u)));
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v==0 ? 2u : 0u)); }
static void compare(TheronV1ColdCpu *c,uint8_t v)
{
    uint8_t d=(uint8_t)(c->a-v);
    c->p=(uint8_t)((c->p&~1u)|(c->a>=v ? 1u : 0u)); nz(c,d);
}
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
    if (!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false;
    --c->sp; return true;
}
TheronV1CdReadPrefixResult theron_v1_syscard_cd_read_prefix_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    uint8_t mode,v;
    if (!b || !b->bound || !cpu || !cycles || b->mpr[0]!=0xff ||
        b->mpr[1]!=0xf8 || b->mpr[7]!=0 || (cpu->p&0x28u) ||
        !rd(b,0x20ff,&mode)) return THERON_CD_READ_PREFIX_INVALID;
    if (mode>1 && mode!=0xfe) return THERON_CD_READ_PREFIX_INVALID;
    TheronV1ColdCpu c=*cpu;
    if (c.pc==0xe900u) {
        if (!(frame(b,c.sp,0,0x50,0xec) || frame(b,c.sp,0,0xc8,0xec)) ||
            !outer(b,c.sp,2))
            return THERON_CD_READ_PREFIX_INVALID;
        *cycles=0; return THERON_CD_READ_PREFIX_HARDWARE;
    }
    /* $EC43 calls $ED9F for mode zero; preserve the real JSR frame. */
    bool size_sub=c.pc>=0xed9fu && c.pc<=0xedcau;
    if (size_sub ? (!(frame(b,c.sp,0,0x45,0xec) || frame(b,c.sp,0,0xbd,0xec)) ||
        !outer(b,c.sp,2)) :
        !outer(b,c.sp,0)) return THERON_CD_READ_PREFIX_INVALID;
    unsigned n;
    switch(c.pc) {
    case 0xec1d: case 0xec31:
        c.a=mode; nz(&c,c.a); c.pc=c.pc==0xec1d ? 0xec1f : 0xec33; n=4; break;
    case 0xec1f: compare(&c,2); c.pc=0xec21; n=2; break;
    case 0xec21:
        if (!(c.p&1u)) { c.pc=0xec31; n=4; }
        else { c.pc=0xec23; n=2; }
        break;
    case 0xec23: compare(&c,0xff); c.pc=0xec25; n=2; break;
    case 0xec25:
        if (c.p&2u) return THERON_CD_READ_PREFIX_INVALID;
        c.pc=0xec27; n=2; break;
    case 0xec27: compare(&c,0xfe); c.pc=0xec29; n=2; break;
    case 0xec29:
        if (!(c.p&2u)) return THERON_CD_READ_PREFIX_INVALID;
        c.pc=0xec2b; n=2; break;
    case 0xec2b: c.pc=0xecbb; n=4; break;
    case 0xecbb:
        if (!push(b,&c,0xec) || !push(b,&c,0xbd))
            return THERON_CD_READ_PREFIX_INVALID;
        c.pc=0xed9f; n=7; break;
    case 0xecbe:
        if (!rd(b,0x2280,&c.a)) return THERON_CD_READ_PREFIX_INVALID;
        nz(&c,c.a); c.pc=0xecc1; n=5; break;
    case 0xecc1:
        if (c.p&2u) return THERON_CD_READ_PREFIX_INVALID;
        c.pc=0xecc3; n=2; break;
    case 0xecc3:
        if (!wr(b,0x2250,c.a)) return THERON_CD_READ_PREFIX_INVALID;
        c.pc=0xecc6; n=5; break;
    case 0xecc6:
        if (!push(b,&c,0xec) || !push(b,&c,0xc8))
            return THERON_CD_READ_PREFIX_INVALID;
        c.pc=0xe900; n=7; break;
    case 0xec33:
        c.pc=(c.p&2u) ? 0xec43 : 0xec35; n=(c.p&2u) ? 4 : 2; break;
    case 0xec43:
        if (!push(b,&c,0xec) || !push(b,&c,0x45))
            return THERON_CD_READ_PREFIX_INVALID;
        c.pc=0xed9f; n=7; break;
    /* System Card $ED9F computes the sector count from $F8/$F9. */
    case 0xed9f: c.a=1; nz(&c,c.a); c.pc=0xeda1; n=2; break;
    case 0xeda1: case 0xedb8:
        if (!wr(b,c.pc==0xeda1 ? 0x2281 : 0x2280,c.a))
            return THERON_CD_READ_PREFIX_INVALID;
        c.pc+=3; n=5; break;
    case 0xeda4: case 0xedbb:
        if (!rd(b,c.pc==0xeda4 ? 0x20f9 : 0x20f8,&c.a))
            return THERON_CD_READ_PREFIX_INVALID;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xeda6: case 0xedac: case 0xedb2:
        c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1;
        nz(&c,c.a); ++c.pc; n=2; break;
    case 0xeda7: case 0xedad: case 0xedb3:
        if (c.p&1u) { ++c.pc; ++c.pc; n=2; }
        else { c.pc+=5; n=4; }
        break;
    case 0xeda9: case 0xedaf: case 0xedb5: case 0xedbf:
        if (!wr(b,0x2281,0)) return THERON_CD_READ_PREFIX_INVALID;
        c.pc+=3; n=5; break;
    case 0xedbd:
        c.pc=(c.p&2u) ? 0xedc2 : 0xedbf; n=(c.p&2u) ? 4 : 2; break;
    case 0xedc2:
        if (!rd(b,0x2281,&c.a)) return THERON_CD_READ_PREFIX_INVALID;
        nz(&c,c.a); c.pc=0xedc5; n=5; break;
    case 0xedc5:
        c.pc=(c.p&2u) ? 0xedc7 : 0xedca; n=(c.p&2u) ? 2 : 4; break;
    case 0xedc7: {
        uint8_t count;
        if (!rd(b,0x2280,&count) || !wr(b,0x2280,(uint8_t)(count+1u)))
            return THERON_CD_READ_PREFIX_INVALID;
        nz(&c,(uint8_t)(count+1u)); c.pc=0xedca; n=7; break;
    }
    case 0xedca: {
        uint8_t lo,hi;
        if (!rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
            !rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi))
            return THERON_CD_READ_PREFIX_INVALID;
        c.sp=(uint8_t)(c.sp+2u); c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u);
        n=7; break;
    }
    case 0xec35:
        if (!rd(b,0x20f8,&v) || !v || v>31u) return THERON_CD_READ_PREFIX_INVALID;
        c.a=v; nz(&c,v); c.pc=0xec37; n=4; break;
    case 0xec37:
        if (!wr(b,0x2280,c.a)) return THERON_CD_READ_PREFIX_INVALID;
        c.pc=0xec3a; n=5; break;
    case 0xec3a: case 0xec3b: case 0xec3c:
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a=(uint8_t)(c.a<<1);
        nz(&c,c.a); ++c.pc; n=2; break;
    case 0xec3d:
        if (!wr(b,0x20f9,c.a)) return THERON_CD_READ_PREFIX_INVALID;
        c.pc=0xec3f; n=4; break;
    case 0xec3f:
        if (!wr(b,0x20f8,0)) return THERON_CD_READ_PREFIX_INVALID;
        c.pc=0xec41; n=4; break;
    case 0xec41: c.pc=0xec46; n=4; break;
    case 0xec46:
        if (!rd(b,0x2280,&c.a)) return THERON_CD_READ_PREFIX_INVALID;
        nz(&c,c.a); c.pc=0xec49; n=5; break;
    case 0xec49:
        if (c.p&2u) return THERON_CD_READ_PREFIX_INVALID;
        c.pc=0xec4b; n=2; break;
    case 0xec4b:
        if (!wr(b,0x2250,c.a)) return THERON_CD_READ_PREFIX_INVALID;
        c.pc=0xec4e; n=5; break;
    case 0xec4e:
        if (!push(b,&c,0xec) || !push(b,&c,0x50))
            return THERON_CD_READ_PREFIX_INVALID;
        c.pc=0xe900; n=7; break;
    default: return THERON_CD_READ_PREFIX_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_CD_READ_PREFIX_STEP;
}
