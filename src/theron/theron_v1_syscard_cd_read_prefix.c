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
    /* $383E calls $E009 after its local transfer returns to $3843.
     * The enclosing game JSR $383E returns to $4841. */
    if (frame(b,sp,off,0x42,0x38) && frame(b,sp,off+2u,0x40,0x48))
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
        (frame(b,sp,off,0xf7,0xeb) && frame(b,sp,off+2u,0xa6,0x40));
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
        !rd(b,0x20ff,&mode) || mode!=1) return THERON_CD_READ_PREFIX_INVALID;
    TheronV1ColdCpu c=*cpu;
    if (c.pc==0xe900u) {
        if (!frame(b,c.sp,0,0x50,0xec) || !outer(b,c.sp,2))
            return THERON_CD_READ_PREFIX_INVALID;
        *cycles=0; return THERON_CD_READ_PREFIX_HARDWARE;
    }
    if (!outer(b,c.sp,0)) return THERON_CD_READ_PREFIX_INVALID;
    unsigned n;
    switch(c.pc) {
    case 0xec1d: case 0xec31:
        c.a=mode; nz(&c,c.a); c.pc=c.pc==0xec1d ? 0xec1f : 0xec33; n=4; break;
    case 0xec1f: compare(&c,2); c.pc=0xec21; n=2; break;
    case 0xec21:
        if (!(c.p&1u)) { c.pc=0xec31; n=4; }
        else return THERON_CD_READ_PREFIX_INVALID;
        break;
    case 0xec33:
        if (c.p&2u) return THERON_CD_READ_PREFIX_INVALID;
        c.pc=0xec35; n=2; break;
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
