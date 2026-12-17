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
    return (frame(b,sp,off,0xa8,0xeb) && frame(b,sp,off+2u,0xe2,0x81) &&
            frame(b,sp,off+4u,0x11,0x80) && frame(b,sp,off+6u,0x13,0x40)) ||
        (frame(b,sp,off,0xcf,0x40) && frame(b,sp,off+2u,0x6b,0x40)) ||
        (frame(b,sp,off,0xf7,0xeb) && frame(b,sp,off+2u,0xa6,0x40));
}
static bool statusframe(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off)
{ return (frame(b,sp,off,0x61,0xec) || frame(b,sp,off,0x18,0xf0)) &&
    outer(b,sp,off+2u); }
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
    if (pc>=0xeb5eu && pc<=0xeb8eu) {
        valid=frame(b,cpu->sp,0,0x5e,0xec) && outer(b,cpu->sp,2);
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
