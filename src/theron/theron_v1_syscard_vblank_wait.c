#include "theron_v1_syscard_vblank_wait.h"

static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v==0 ? 2u : 0u)); }
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
    if (!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false;
    --c->sp; return true;
}
static bool pull(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{
    ++c->sp;
    return rd(b,(uint16_t)(0x2100u|c->sp),v);
}
static bool source(TheronV1SceneColdMappedBus *b)
{
    static const uint8_t jump[]={0x4c,0xb5,0xe3};
    static const uint8_t body[]={
        0x9f,0xf5,0x0e,0x58,0xbf,0xf3,0x02,0x44,0x11,
        0xad,0x41,0x22,0xcd,0x41,0x22,0xf0,0xfb,0x60,
        0xa7,0xf3,0x80,0x0a,0x27,0xf3,0x80,0x06,0xb7,0xf3,
        0x80,0x02,0x37,0xf3,0xa9,0x05,0x85,0xf7,
        0x8d,0x00,0x00,0xa5,0xf3,0x8d,0x02,0x00,0x60};
    uint8_t v;
    if (!b || !b->bound || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[7]!=0)
        return false;
    for (unsigned i=0;i<sizeof jump;i++)
        if (!rd(b,(uint16_t)(0xe07bu+i),&v) || v!=jump[i]) return false;
    for (unsigned i=0;i<sizeof body;i++)
        if (!rd(b,(uint16_t)(0xe3b5u+i),&v) || v!=body[i]) return false;
    return true;
}

bool theron_v1_syscard_vblank_wait_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!cpu || !cycles || (cpu->p&0x28u) || !source(b)) return false;
    TheronV1ColdCpu c=*cpu;
    uint8_t v,lo,hi;
    unsigned n;
    switch (c.pc) {
    case 0xe07b: c.pc=0xe3b5; n=4; break;
    case 0xe3b5:
        if (!rd(b,0x20f5,&v)) return false;
        c.pc=(v&2u) ? 0xe3c6 : 0xe3b8; n=(v&2u) ? 8 : 6; break;
    case 0xe3b8: c.p&=(uint8_t)~4u; ++c.pc; n=2; break;
    case 0xe3b9:
        if (!rd(b,0x20f3,&v)) return false;
        c.pc=(v&8u) ? 0xe3be : 0xe3bc; n=(v&8u) ? 8 : 6; break;
    case 0xe3bc:
        if (!push(b,&c,0xe3) || !push(b,&c,0xbd)) return false;
        c.pc=0xe3cf; n=8; break;
    case 0xe3cf:
        if (!rd(b,0x20f3,&v) || !wr(b,0x20f3,(uint8_t)(v|8u))) return false;
        c.pc=0xe3d1; n=7; break;
    case 0xe3d1: c.pc=0xe3d5; n=4; break;
    case 0xe3d5: c.a=5; nz(&c,c.a); c.pc=0xe3d7; n=2; break;
    case 0xe3d7:
        if (!wr(b,0x20f7,c.a)) return false;
        c.pc=0xe3d9; n=4; break;
    case 0xe3d9:
        if (!wr(b,0,c.a)) return false;
        c.pc=0xe3dc; n=5; break;
    case 0xe3dc:
        if (!rd(b,0x20f3,&c.a)) return false;
        nz(&c,c.a); c.pc=0xe3de; n=4; break;
    case 0xe3de:
        if (!wr(b,2,c.a)) return false;
        c.pc=0xe3e1; n=5; break;
    case 0xe3be:
        if (!rd(b,0x2241,&c.a)) return false;
        nz(&c,c.a); c.pc=0xe3c1; n=5; break;
    case 0xe3c1: {
        if (!rd(b,0x2241,&v)) return false;
        uint8_t d=(uint8_t)(c.a-v);
        c.p=(uint8_t)((c.p&~0x83u)|(d&0x80u)|(d==0 ? 2u : 0u)|(c.a>=v ? 1u : 0u));
        c.pc=0xe3c4; n=5; break;
    }
    case 0xe3c4:
        c.pc=(c.p&2u) ? 0xe3be : 0xe3c6; n=(c.p&2u) ? 4 : 2; break;
    case 0xe3c6: case 0xe3e1:
        if (!pull(b,&c,&lo) || !pull(b,&c,&hi)) return false;
        c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}
