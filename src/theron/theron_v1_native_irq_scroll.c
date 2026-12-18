#include "theron_v1_native_irq_scroll.h"
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
    if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c->sp),v)) return false;
    --c->sp; return true;
}
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|++c->sp),v); }
static bool bytes(TheronV1SceneColdMappedBus *b,uint16_t a,const uint8_t *p,unsigned n)
{
    uint8_t v;
    for (unsigned i=0;i<n;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(a+i),&v) || v!=p[i]) return false;
    return true;
}
static bool frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,uint16_t raw)
{
    uint8_t lo,hi;
    return theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+1u)),&lo) &&
        theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+2u)),&hi) &&
        (uint16_t)(lo|((uint16_t)hi<<8))==raw;
}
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

/* $5732 requests eight VBlank transfers. The foreground polls the live
 * counter; $5756 runs under the separate $49CF IRQ call frame. */
bool theron_v1_native_vdc_wait_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t foreground[]={
        0xa9,0x08,0x8d,0xdd,0x58,0xa9,0x09,0x8d,0x98,0x57,
        0x8d,0x1e,0x57,0x9c,0xc7,0x27,0xa9,0x82,0x8d,0xdb,
        0x58,0xad,0xdd,0x58,0xd0,0xfb,0x60};
    static const uint8_t service[]={
        0x9c,0xc7,0x27,0xad,0xdc,0x58,0x3a,0x8d,0xdc,0x58,
        0xf0,0x23,0xad,0xde,0x58,0x85,0x42,0xad,0xdf,0x58,
        0x85,0x43,0x20,0x23,0x58};
    static const uint8_t caller[]={0x20,0x0a,0x57};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x82 ||
        b->mpr[7]!=0 || b->mpr[4]!=(uint8_t)(b->mpr[3]+1u) ||
        b->mpr[5]!=(uint8_t)(b->mpr[3]+2u) ||
        b->mpr[6]!=(uint8_t)(b->mpr[3]+3u)) return false;
    bool fg=cpu->pc>=0x5732u && cpu->pc<=0x574cu;
    bool irq=cpu->pc>=0x5756u && cpu->pc<=0x576cu;
    if (!fg && !irq) return false;
    if (fg) {
        static const uint8_t stack[]={0xd4,0x3a,0x6b,0x6a,0x69,0x81,0x80,
            0xd1,0x44,0xbc,0x42,0x9c,0x42,0x60,0x3e,0x1d,0x40};
        uint8_t v;
        if (b->mpr[3]!=0x68) return false;
        for (unsigned i=0;i<sizeof stack;i++)
            if (!rd(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+i+1u)),&v) ||
                v!=stack[i]) return false;
    } else {
        if (!frame(b,cpu->sp,0,0x49d1) ||
            !bytes(b,0x49cf,caller,sizeof caller)) return false;
    }
    if (!bytes(b,0x5732,foreground,sizeof foreground) ||
        (irq && !bytes(b,0x5756,service,sizeof service))) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    uint8_t lo,hi;
    switch(c.pc) {
    case 0x5732: case 0x5737: case 0x5742:
        c.a=c.pc==0x5732 ? 8u : c.pc==0x5737 ? 9u : 0x82u;
        nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x5734: case 0x5739: case 0x573c: case 0x5744: {
        uint16_t a=c.pc==0x5734 ? 0x58dd : c.pc==0x5739 ? 0x5798 :
            c.pc==0x573c ? 0x571e : 0x58db;
        if (!theron_v1_scene_cold_bus_write(b,a,c.a)) return false;
        c.pc+=3; n=5; break;
    }
    case 0x573f: case 0x5756:
        if (!theron_v1_scene_cold_bus_write(b,0x27c7,0)) return false;
        c.pc+=3; n=5; break;
    case 0x5747: case 0x5759: case 0x5762: case 0x5767:
        if (!rd(b,c.pc==0x5747 ? 0x58dd : c.pc==0x5759 ? 0x58dc :
            c.pc==0x5762 ? 0x58de : 0x58df,&c.a)) return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x574a: case 0x5760: {
        bool take=c.pc==0x574a ? !(c.p&2u) : (c.p&2u)!=0;
        c.pc=take ? (c.pc==0x574a ? 0x5747 : 0x5785) : (uint16_t)(c.pc+2u);
        n=take ? 4u : 2u; break;
    }
    case 0x574c:
        if (!pop(b,&c,&lo) || !pop(b,&c,&hi) || lo!=0xd4 || hi!=0x3a)
            return false;
        c.pc=0x3ad5; n=7; break;
    case 0x575c: --c.a; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x575d:
        if (!theron_v1_scene_cold_bus_write(b,0x58dc,c.a)) return false;
        c.pc+=3; n=5; break;
    case 0x5765: case 0x576a:
        if (!theron_v1_scene_cold_bus_write(b,c.pc==0x5765 ? 0x2042 : 0x2043,c.a))
            return false;
        c.pc+=2; n=4; break;
    case 0x576c:
        if (!push(b,&c,0x57) || !push(b,&c,0x6e)) return false;
        c.pc=0x5823; n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}
