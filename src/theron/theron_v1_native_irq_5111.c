#include "theron_v1_native_irq_5111.h"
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
static bool bytes(TheronV1SceneColdMappedBus *b,uint16_t a,const uint8_t *p,unsigned n)
{
    uint8_t v;
    for (unsigned i=0;i<n;i++) if (!rd(b,(uint16_t)(a+i),&v) || v!=p[i]) return false;
    return true;
}
bool theron_v1_native_irq_5111_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t caller[]={0x20,0x11,0x51};
    static const uint8_t code[]={0x9c,0xf1,0x4e,0x73,0xf1,0x4e,0xf2,
        0x4e,0xff,0x01,0xad,0xda,0x4d,0xf0,0xf0};
    static const uint8_t rts[]={0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x82 || b->mpr[7]!=0 ||
        (!bytes(b,0x49cc,caller,sizeof caller) && !bytes(b,0x4ce8,caller,sizeof caller)) ||
        !bytes(b,0x5111,code,sizeof code) ||
        !bytes(b,0x5110,rts,sizeof rts)) return false;
    uint8_t lo,hi,v;
    if (!rd(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+1u)),&lo) ||
        !rd(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+2u)),&hi) ||
        !((lo==0xce && hi==0x49) || (lo==0xea && hi==0x4c))) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch (c.pc) {
    case 0x5111:
        if (!wr(b,0x4ef1,0)) return false;
        c.pc=0x5114; n=5; break;
    case 0x5114:
        /* TII copies forward, including overlap with its first write. */
        if (!push(b,&c,c.y) || !push(b,&c,c.a) || !push(b,&c,c.x)) return false;
        for (unsigned i=0;i<0x1ffu;i++)
            if (!rd(b,(uint16_t)(0x4ef1u+i),&v) ||
                !wr(b,(uint16_t)(0x4ef2u+i),v)) return false;
        if (!pop(b,&c,&c.x) || !pop(b,&c,&c.a) || !pop(b,&c,&c.y)) return false;
        c.pc=0x511b; n=17u+6u*0x1ffu; break;
    case 0x511b:
        if (!rd(b,0x4dda,&c.a)) return false;
        c.p=(uint8_t)((c.p&~0x82u)|(c.a&0x80u)|(c.a ? 0u : 2u));
        c.pc=0x511e; n=5; break;
    case 0x511e:
        c.pc=(c.p&2u) ? 0x5110 : 0x5120;
        n=(c.p&2u) ? 4 : 2; break;
    case 0x5110:
        c.sp=(uint8_t)(c.sp+2u);
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}
