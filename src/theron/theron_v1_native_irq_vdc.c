#include "theron_v1_native_irq_vdc.h"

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
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v ? 0u : 2u)); }
bool theron_v1_native_irq_vdc_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t caller[]={0x20,0xde,0x56};
    static const uint8_t code[]={
        0xad,0xdb,0x58,0xf0,0x26,0xaa,0x29,0x80,0xf0,0x03,0x4c,0x1a,0x57,
        0x8a,0x29,0x40,0xf0,0x19,0xa9,0x00,0x8d,0x02,0x04,0xa9,0x00,
        0x8d,0x03,0x04,0xe3,0xe0,0x58,0x04,0x04,0x00,0x04,
        0xad,0xdb,0x58,0x29,0xbf,0x8d,0xdb,0x58,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x82 ||
        b->mpr[4]!=(uint8_t)(b->mpr[3]+1u) ||
        b->mpr[5]!=(uint8_t)(b->mpr[3]+2u) ||
        b->mpr[6]!=(uint8_t)(b->mpr[3]+3u) || b->mpr[7]!=0 ||
        !bytes(b,0x49ba,caller,sizeof caller) || !bytes(b,0x56de,code,sizeof code))
        return false;
    uint8_t lo,hi,v;
    if (!rd(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+1u)),&lo) ||
        !rd(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+2u)),&hi) ||
        lo!=0xbc || hi!=0x49) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch (c.pc) {
    case 0x56de: case 0x5701:
        if (!rd(b,0x58db,&c.a)) return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x56e1: case 0x56e6: case 0x56ee: {
        bool take=(c.p&2u)!=0;
        c.pc=take ? (c.pc==0x56e1 || c.pc==0x56ee ? 0x5709 : 0x56eb) :
            (uint16_t)(c.pc+2u);
        n=take ? 4 : 2; break;
    }
    case 0x56e3: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x56e4: case 0x56ec: case 0x5704:
        c.a&=c.pc==0x56e4 ? 0x80u : c.pc==0x56ec ? 0x40u : 0xbfu;
        nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x56e8: c.pc=0x571a; n=4; break;
    case 0x56eb: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x56f0: case 0x56f5:
        c.a=0; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x56f2: case 0x56f7:
        if (!wr(b,c.pc==0x56f2 ? 0x0402 : 0x0403,c.a)) return false;
        c.pc+=3; n=6; break; /* VCE write steals one cycle. */
    case 0x56fa:
        /* TIA alternates the VCE data ports in source order. */
        if (!push(b,&c,c.y) || !push(b,&c,c.a) || !push(b,&c,c.x)) return false;
        for (unsigned i=0;i<0x400u;i++) {
            if (!rd(b,(uint16_t)(0x58e0u+i),&v) ||
                !wr(b,(uint16_t)(0x0404u+(i&1u)),v)) return false;
        }
        if (!pop(b,&c,&c.x) || !pop(b,&c,&c.a) || !pop(b,&c,&c.y)) return false;
        c.pc=0x5701; n=17u+7u*0x400u; break;
    case 0x5706:
        if (!wr(b,0x58db,c.a)) return false;
        c.pc=0x5709; n=5; break;
    case 0x5709:
        c.sp=(uint8_t)(c.sp+2u); c.pc=0x49bd; n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}
