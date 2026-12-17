#include "theron_v1_native_idle_call.h"
#include "theron_v1_native_boot_pointer.h"
static const uint8_t code[]={
    0xc8,0xb1,0x1c,0xa8,0xa5,0x1c,0x48,0xa5,0x1d,0x48,0x44,0x09,
    0x68,0x85,0x1d,0x68,0x85,0x1c,0x4c,0xf5,0x40,
    0xa9,0x00,0x85,0x00,0xa9,0x68,0x85,0x01,0x98,0x0a,0xa8,
    0xb1,0x00,0x85,0x1c,0xc8,0xb1,0x00,0x85,0x1d,0x20,0xcc,0x40,0x60
};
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
{ return rd(b,(uint16_t)(0x2100u|++c->sp),v); }
static bool frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,uint8_t lo,uint8_t hi)
{
    uint8_t x,y;
    return rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+1u)),&x) &&
        rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+2u)),&y) && x==lo && y==hi;
}
static bool root(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off)
{ return theron_v1_native_stage_root_frame(b,sp,off); }
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v ? 0u : 2u)); }
static bool indirect(TheronV1SceneColdMappedBus *b,uint8_t z,uint8_t y,uint8_t *v)
{
    uint8_t lo,hi;
    return rd(b,(uint16_t)(0x2000u|z),&lo) &&
        rd(b,(uint16_t)(0x2000u|(uint8_t)(z+1u)),&hi) &&
        rd(b,(uint16_t)((lo|((uint16_t)hi<<8))+y),v);
}
bool theron_v1_native_idle_call_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[3]!=0x81 || b->mpr[7]!=0 || cpu->pc<0x4291 || cpu->pc>=0x42be)
        return false;
    uint8_t v;
    for (unsigned i=0;i<sizeof code;i++)
        if (!rd(b,(uint16_t)(0x4291u+i),&v) || v!=code[i]) return false;
    uint16_t pc=cpu->pc;
    bool sub=pc>=0x42a6;
    unsigned off=sub ? 4u : pc==0x4298 || pc==0x429a || pc==0x429e || pc==0x42a0 ? 1u :
        pc==0x429b || pc==0x429d ? 2u : 0u;
    if (sub && !frame(b,cpu->sp,0,0x9c,0x42)) return false;
    if (!root(b,cpu->sp,off)) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch (pc) {
    case 0x4291: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x4292:
        if (!indirect(b,0x1c,c.y,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x4294: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x4295: case 0x4298:
        if (!rd(b,pc==0x4295 ? 0x201c : 0x201d,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x4297: case 0x429a:
        if (!push(b,&c,c.a)) return false;
        ++c.pc; n=3; break;
    case 0x429b:
        if (!push(b,&c,0x42) || !push(b,&c,0x9c)) return false;
        c.pc=0x42a6; n=8; break;
    case 0x429d: case 0x42a0:
        if (!pop(b,&c,&c.a)) return false;
        nz(&c,c.a); ++c.pc; n=4; break;
    case 0x429e: case 0x42a1:
        if (!wr(b,pc==0x429e ? 0x201d : 0x201c,c.a)) return false;
        c.pc+=2; n=4; break;
    case 0x42a3: c.pc=0x40f5; n=4; break;
    case 0x42a6: case 0x42aa:
        c.a=pc==0x42a6 ? 0 : 0x68; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x42a8: case 0x42ac:
        if (!wr(b,pc==0x42a8 ? 0x2000 : 0x2001,c.a)) return false;
        c.pc+=2; n=4; break;
    case 0x42ae: c.a=c.y; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x42af:
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
        nz(&c,c.a); ++c.pc; n=2; break;
    case 0x42b0: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x42b1: case 0x42b6:
        if (!indirect(b,0,c.y,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x42b3: case 0x42b8:
        if (!wr(b,pc==0x42b3 ? 0x201c : 0x201d,c.a)) return false;
        c.pc+=2; n=4; break;
    case 0x42b5: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x42ba:
        if (!push(b,&c,0x42) || !push(b,&c,0xbc)) return false;
        c.pc=0x40cc; n=7; break;
    case 0x42bd: {
        uint8_t lo,hi;
        if (!pop(b,&c,&lo) || !pop(b,&c,&hi) || lo!=0x9c || hi!=0x42) return false;
        c.pc=0x429d; n=7; break;
    }
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}
