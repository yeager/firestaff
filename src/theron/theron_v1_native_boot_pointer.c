#include "theron_v1_native_boot_pointer.h"

static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v==0 ? 2u : 0u)); }
static bool frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,
    uint8_t lo,uint8_t hi)
{
    uint8_t l,h;
    return rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+1u)),&l) &&
        rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+2u)),&h) && l==lo && h==hi;
}
static bool jsr(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,
    uint16_t ret,uint16_t target)
{
    if (!wr(b,(uint16_t)(0x2100u|c->sp),(uint8_t)(ret>>8)) ||
        !wr(b,(uint16_t)(0x2100u|(uint8_t)(c->sp-1u)),(uint8_t)ret)) return false;
    c->sp=(uint8_t)(c->sp-2u); c->pc=target; return true;
}
static void adc(TheronV1ColdCpu *c,uint8_t v)
{
    unsigned sum=c->a+v+(c->p&1u);
    uint8_t r=(uint8_t)sum;
    c->p=(uint8_t)((c->p&~0x41u)|(sum>255u ? 1u : 0u)|
        ((~(c->a^v)&(c->a^r)&0x80u) ? 0x40u : 0u));
    c->a=r; nz(c,r);
}
static bool indirect(TheronV1SceneColdMappedBus *b,uint8_t zp,uint8_t y,uint8_t *v)
{
    uint8_t lo,hi;
    return rd(b,(uint16_t)(0x2000u|zp),&lo) &&
        rd(b,(uint16_t)(0x2000u|(uint8_t)(zp+1u)),&hi) &&
        rd(b,(uint16_t)((lo|((uint16_t)hi<<8))+y),v);
}

bool theron_v1_native_boot_pointer_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t caller[]={0x64,0x02,0x20,0x14,0x48};
    static const uint8_t code[]={
        0xa9,0xd3,0x85,0x00,0xa9,0x37,0x85,0x01,0x18,0xa0,0x01,
        0xa5,0x02,0x71,0x00,0x85,0x24,0xc8,0x62,0x71,0x00,0x85,0x23,
        0x62,0x72,0x00,0x85,0x22,0xa9,0x00,0x85,0x20,0xa9,0x28,
        0x85,0x21,0xa9,0x01,0x85,0x1e,0x85,0x25,0x20,0x3e,0x38};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[3]!=0x81 || b->mpr[4]!=0x84 || b->mpr[5]!=0x85 ||
        b->mpr[6]!=0x86 || b->mpr[7]!=0) return false;
    uint8_t v;
    for (unsigned i=0;i<sizeof caller;i++)
        if (!rd(b,(uint16_t)(0x40b7u+i),&v) || v!=caller[i]) return false;
    for (unsigned i=0;i<sizeof code;i++)
        if (!rd(b,(uint16_t)(0x4814u+i),&v) || v!=code[i]) return false;
    TheronV1ColdCpu c=*cpu;
    if (c.pc==0x40b7 || c.pc==0x40b9) {
        if (!frame(b,c.sp,0,0x1d,0x40)) return false;
    } else if (c.pc<0x4814 || c.pc>0x483e ||
        !frame(b,c.sp,0,0xbb,0x40) || !frame(b,c.sp,2,0x1d,0x40)) return false;
    unsigned n;
    switch (c.pc) {
    case 0x40b7:
        if (!wr(b,0x2002,0)) return false;
        c.pc=0x40b9; n=4; break;
    case 0x40b9:
        if (!jsr(b,&c,0x40bb,0x4814)) return false;
        n=7; break;
    case 0x4814: case 0x4818: case 0x4830: case 0x4834: case 0x4838:
        c.a=c.pc==0x4814 ? 0xd3 : c.pc==0x4818 ? 0x37 :
            c.pc==0x4830 ? 0 : c.pc==0x4834 ? 0x28 : 1;
        nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x4816: case 0x481a: case 0x4823: case 0x4829: case 0x482e:
    case 0x4832: case 0x4836: case 0x483a: case 0x483c: {
        uint8_t zp=c.pc==0x4816 ? 0 : c.pc==0x481a ? 1 : c.pc==0x4823 ? 0x24 :
            c.pc==0x4829 ? 0x23 : c.pc==0x482e ? 0x22 : c.pc==0x4832 ? 0x20 :
            c.pc==0x4836 ? 0x21 : c.pc==0x483a ? 0x1e : 0x25;
        if (!wr(b,(uint16_t)(0x2000u|zp),c.a)) return false;
        c.pc+=2; n=4; break;
    }
    case 0x481c: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x481d: c.y=1; nz(&c,c.y); c.pc+=2; n=2; break;
    case 0x481f:
        if (!rd(b,0x2002,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x4821: case 0x4827: case 0x482c:
        if (!indirect(b,0,c.pc==0x482c ? 0 : c.y,&v)) return false;
        adc(&c,v); c.pc+=2; n=7; break;
    case 0x4825: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x4826: case 0x482b: c.a=0; ++c.pc; n=2; break; /* CLA */
    case 0x483e:
        if (!jsr(b,&c,0x4840,0x383e)) return false;
        n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}
