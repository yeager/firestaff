#include "theron_v1_native_irq_scroll.h"
static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v?0u:2u)); }
bool theron_v1_native_irq_scroll_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t caller[]={0x20,0x0a,0x57};
    static const uint8_t code[]={0xad,0xdb,0x58,0xf0,0x0a,0x3a,0x3a,0xf0,
        0x43,0x3a,0xd0,0x03,0x4c,0xc2,0x57,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x82 || b->mpr[7]!=0)
        return false;
    uint8_t v,lo,hi;
    for (unsigned i=0;i<sizeof caller;i++)
        if (!rd(b,(uint16_t)(0x49cfu+i),&v) || v!=caller[i]) return false;
    for (unsigned i=0;i<sizeof code;i++)
        if (!rd(b,(uint16_t)(0x570au+i),&v) || v!=code[i]) return false;
    if (!rd(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+1u)),&lo) ||
        !rd(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+2u)),&hi) ||
        lo!=0xd1 || hi!=0x49) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch (c.pc) {
    case 0x570a:
        if (!rd(b,0x58db,&c.a)) return false;
        nz(&c,c.a); c.pc=0x570d; n=5; break;
    case 0x570d: case 0x5711: case 0x5714: {
        bool take=c.pc==0x5714 ? !(c.p&2u) : (c.p&2u)!=0;
        uint16_t target=c.pc==0x570d ? 0x5719 : c.pc==0x5711 ? 0x5756 : 0x5719;
        c.pc=take ? target : (uint16_t)(c.pc+2u); n=take ? 4 : 2; break;
    }
    case 0x570f: case 0x5710: case 0x5713:
        --c.a; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x5716: c.pc=0x57c2; n=4; break;
    case 0x5719:
        c.sp=(uint8_t)(c.sp+2u); c.pc=0x49d2; n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}
