#include "theron_v1_native_transfer_37d8.h"
static const uint8_t code[]={
    0x20,0x06,0x38,0xa0,0x01,0x84,0x25,0x18,0xb2,0x00,0x6d,0xd4,0x37,
    0x85,0x24,0xb1,0x00,0x6d,0xd5,0x37,0x85,0x23,0x62,0x6d,0xd3,0x37,
    0x85,0x22,0xc8,0xb1,0x00,0x85,0x1e,0xc8,0xb1,0x00,0x8d,0xd0,0x37,
    0xc8,0xb1,0x00,0x8d,0xd1,0x37,0x60,
    0xad,0xd6,0x37,0x85,0x00,0xad,0xd7,0x37,0x85,0x01,0xad,0xcc,0x37,
    0x85,0x02,0x64,0x03,0xa9,0x06,0x85,0x04,0xa2,0x03,0x46,0x04,
    0x90,0x0d,0x18,0xa5,0x00,0x65,0x02,0x85,0x00,0xa5,0x01,0x65,0x03,
    0x85,0x01,0x06,0x02,0x26,0x03,0xca,0xd0,0xe8,0x60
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
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v ? 0u : 2u)); }
static void adc(TheronV1ColdCpu *c,uint8_t v)
{
    uint8_t old=c->a; unsigned sum=(unsigned)old+v+(c->p&1u);
    c->a=(uint8_t)sum;
    c->p=(uint8_t)((c->p&~0x41u)|(sum>255u ? 1u : 0u)|
        ((~(old^v)&(old^c->a)&0x80u) ? 0x40u : 0u));
    nz(c,c->a);
}
static bool indirect(TheronV1SceneColdMappedBus *b,uint8_t y,uint8_t *v)
{
    uint8_t lo,hi;
    return rd(b,0x2000,&lo) && rd(b,0x2001,&hi) &&
        rd(b,(uint16_t)((lo|((uint16_t)hi<<8))+y),v);
}
bool theron_v1_native_transfer_37d8_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[7]!=0 || cpu->pc<0x37d8 || cpu->pc>0x3835)
        return false;
    uint16_t pc=cpu->pc;
    bool sub=pc>=0x3806;
    /* The stage caller can select any CD RAM bank as the live source. */
    bool stage_call=b->mpr[3]>=0x68 && b->mpr[3]<=0x87 &&
        frame(b,cpu->sp,sub ? 2u : 0u,0xf3,0x32);
    bool indexed_call=b->mpr[3]==0x81 &&
        frame(b,cpu->sp,sub ? 2u : 0u,0xa7,0x36) &&
        frame(b,cpu->sp,sub ? 4u : 2u,0x41,0x31) &&
        frame(b,cpu->sp,sub ? 8u : 6u,0x17,0x31) &&
        frame(b,cpu->sp,sub ? 10u : 8u,0x64,0x4f) &&
        frame(b,cpu->sp,sub ? 12u : 10u,0xb1,0x49);
    if ((sub && !frame(b,cpu->sp,0,0xda,0x37)) ||
        (!stage_call && !indexed_call && (b->mpr[3]!=0x81 ||
            !frame(b,cpu->sp,sub ? 2u : 0u,0xd4,0x36))) ||
        !frame(b,cpu->sp,sub ? 4u : 2u,0x41,0x31)) return false;
    /* Both callers execute the same RAM transfer routine. */
    uint8_t v;
    uint16_t call=stage_call ? 0x32f1 : indexed_call ? 0x36a5 : 0x36d2;
    if (!rd(b,call,&v) || v!=0x20 || !rd(b,call+1u,&v) || v!=0xd8 ||
        !rd(b,call+2u,&v) || v!=0x37) return false;
    for (unsigned i=0;i<sizeof code;i++)
        if (!rd(b,(uint16_t)(0x37d8u+i),&v) || v!=code[i]) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch (pc) {
    case 0x37d8:
        if (!push(b,&c,0x37) || !push(b,&c,0xda)) return false;
        c.pc=0x3806; n=7; break;
    case 0x37db: c.y=1; nz(&c,c.y); c.pc=0x37dd; n=2; break;
    case 0x37dd:
        if (!wr(b,0x2025,c.y)) return false;
        c.pc=0x37df; n=4; break;
    case 0x37df: c.p&=~1u; ++c.pc; n=2; break;
    case 0x37e0: case 0x37e7: case 0x37f5: case 0x37fa: case 0x3800:
        if (!indirect(b,pc==0x37e0 ? 0 : c.y,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x37e2: case 0x37e9: case 0x37ef:
        if (!rd(b,pc==0x37e2 ? 0x37d4 : pc==0x37e9 ? 0x37d5 : 0x37d3,&v))
            return false;
        adc(&c,v); c.pc+=3; n=5; break;
    case 0x37e5: case 0x37ec: case 0x37f2: case 0x37f7:
        if (!wr(b,(uint16_t)(0x2000u|(pc==0x37e5 ? 0x24 : pc==0x37ec ? 0x23 :
            pc==0x37f2 ? 0x22 : 0x1e)),c.a)) return false;
        c.pc+=2; n=4; break;
    case 0x37ee: c.a=0; ++c.pc; n=2; break;
    case 0x37f4: case 0x37f9: case 0x37ff: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x37fc: case 0x3802:
        if (!wr(b,pc==0x37fc ? 0x37d0 : 0x37d1,c.a)) return false;
        c.pc+=3; n=5; break;
    case 0x3805: case 0x3835: {
        uint8_t lo,hi;
        if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    }
    case 0x3806: case 0x380b: case 0x3810:
        if (!rd(b,pc==0x3806 ? 0x37d6 : pc==0x380b ? 0x37d7 : 0x37cc,&c.a))
            return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x3809: case 0x380e: case 0x3813: case 0x3819:
        if (!wr(b,pc==0x3809 ? 0x2000 : pc==0x380e ? 0x2001 :
            pc==0x3813 ? 0x2002 : 0x2004,c.a)) return false;
        c.pc+=2; n=4; break;
    case 0x3815:
        if (!wr(b,0x2003,0)) return false;
        c.pc+=2; n=4; break;
    case 0x3817: c.a=6; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x381b: c.x=3; nz(&c,c.x); c.pc+=2; n=2; break;
    case 0x381d: case 0x382e: case 0x3830:
        if (!rd(b,(uint16_t)(0x2000u|(pc==0x381d ? 4 : pc==0x382e ? 2 : 3)),&v))
            return false;
        if (pc==0x381d) { c.p=(uint8_t)((c.p&~1u)|(v&1u)); v>>=1; }
        else { uint8_t carry=c.p&1u; c.p=(uint8_t)((c.p&~1u)|(v>>7)); v=(uint8_t)((v<<1)|carry); }
        if (!wr(b,(uint16_t)(0x2000u|(pc==0x381d ? 4 : pc==0x382e ? 2 : 3)),v))
            return false;
        nz(&c,v); c.pc+=2; n=6; break;
    case 0x381f: c.pc=(c.p&1u) ? 0x3821 : 0x382e; n=(c.p&1u) ? 2 : 4; break;
    case 0x3821: c.p&=~1u; ++c.pc; n=2; break;
    case 0x3822: case 0x3828:
        if (!rd(b,pc==0x3822 ? 0x2000 : 0x2001,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x3824: case 0x382a:
        if (!rd(b,pc==0x3824 ? 0x2002 : 0x2003,&v)) return false;
        adc(&c,v); c.pc+=2; n=4; break;
    case 0x3826: case 0x382c:
        if (!wr(b,pc==0x3826 ? 0x2000 : 0x2001,c.a)) return false;
        c.pc+=2; n=4; break;
    case 0x3832: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x3833: c.pc=(c.p&2u) ? 0x3835 : 0x381d; n=(c.p&2u) ? 2 : 4; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}
