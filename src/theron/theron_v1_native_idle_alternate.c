#include "theron_v1_native_idle_alternate.h"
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
static bool indirect(TheronV1SceneColdMappedBus *b,uint8_t y,uint8_t *v)
{
    uint8_t lo,hi;
    return rd(b,0x201c,&lo) && rd(b,0x201d,&hi) &&
        rd(b,(uint16_t)((lo|((uint16_t)hi<<8))+y),v);
}
bool theron_v1_native_idle_alternate_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xa5,0x1c,0x48,0xa5,0x1d,0x48,0x20,0xb9,
        0x41,0x20,0xcc,0x40,0x68,0x85,0x1d,0x68,0x85,0x1c,0x4c,0xf9,0x40};
    static const uint8_t helper[]={0xc8,0xb1,0x1c,0xaa,0xc8,0xb1,0x1c,0x85,
        0x1d,0x86,0x1c,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[3]!=0x81 || b->mpr[7]!=0) return false;
    uint16_t pc=cpu->pc;
    bool sub=pc>=0x41b9 && pc<=0x41c4;
    if (!sub && (pc<0x42be || pc>0x42d0)) return false;
    uint8_t v;
    for (unsigned i=0;i<sizeof code;i++)
        if (!rd(b,(uint16_t)(0x42beu+i),&v) || v!=code[i]) return false;
    for (unsigned i=0;i<sizeof helper;i++)
        if (!rd(b,(uint16_t)(0x41b9u+i),&v) || v!=helper[i]) return false;
    unsigned off=sub ? 4u :
        pc==0x42c1 || pc==0x42c3 || pc==0x42cb || pc==0x42cd ? 1u :
        pc>=0x42c4 && pc<=0x42ca ? 2u : 0u;
    if ((sub && !frame(b,cpu->sp,0,0xc6,0x42)) || !root(b,cpu->sp,off))
        return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch (pc) {
    case 0x42be: case 0x42c1:
        if (!rd(b,pc==0x42be ? 0x201c : 0x201d,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x42c0: case 0x42c3:
        if (!push(b,&c,c.a)) return false;
        ++c.pc; n=3; break;
    case 0x42c4: case 0x42c7: {
        uint16_t ret=(uint16_t)(pc+2u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return false;
        c.pc=pc==0x42c4 ? 0x41b9 : 0x40cc; n=7; break;
    }
    case 0x42ca: case 0x42cd:
        if (!pop(b,&c,&c.a)) return false;
        nz(&c,c.a); ++c.pc; n=4; break;
    case 0x42cb: case 0x42ce:
        if (!wr(b,pc==0x42cb ? 0x201d : 0x201c,c.a)) return false;
        c.pc+=2; n=4; break;
    case 0x42d0: c.pc=0x40f9; n=4; break;
    case 0x41b9: case 0x41bd: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x41ba: case 0x41be:
        if (!indirect(b,c.y,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x41bc: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x41c0: case 0x41c2:
        if (!wr(b,pc==0x41c0 ? 0x201d : 0x201c,pc==0x41c0 ? c.a : c.x))
            return false;
        c.pc+=2; n=4; break;
    case 0x41c4: {
        uint8_t lo,hi;
        if (!pop(b,&c,&lo) || !pop(b,&c,&hi) || lo!=0xc6 || hi!=0x42) return false;
        c.pc=0x42c7; n=7; break;
    }
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}
