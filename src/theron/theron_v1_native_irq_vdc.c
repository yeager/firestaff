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
static bool frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,uint16_t raw)
{
    uint8_t lo,hi;
    return rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+1u)),&lo) &&
        rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+2u)),&hi) &&
        (uint16_t)(lo|((uint16_t)hi<<8))==raw;
}
bool theron_v1_native_irq_vdc_tail_owns(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{
    if (!b || !b->bound || !c || (c->p&0x28u) || b->mpr[0]!=0xff ||
        b->mpr[1]!=0xf8 || b->mpr[2]!=0x82 || b->mpr[7]!=0 ||
        b->mpr[4]!=(uint8_t)(b->mpr[3]+1u) || b->mpr[5]!=(uint8_t)(b->mpr[3]+2u) ||
        b->mpr[6]!=(uint8_t)(b->mpr[3]+3u)) return false;
    if (c->pc>=0x571a && c->pc<=0x5731) return frame(b,c->sp,0,0x49bc);
    if (c->pc>=0x58c5 && c->pc<=0x58da)
        return frame(b,c->sp,0,0x571c) && frame(b,c->sp,2,0x49bc);
    return false;
}
/* $571A is reached by JMP from $56E8. $58C5 reads the live
 * VCE palette into the source's RAM buffer using an atomic TAI. */
static bool vdc_tail_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t tail[]={0x20,0xc5,0x58,0xa9,0x09,0x8d,0xdc,0x58,
        0xa9,0x10,0x8d,0xdd,0x58,0xa9,0xe0,0x8d,0xde,0x58,0xa9,0x58,0x8d,0xdf,0x58,0x60};
    static const uint8_t readback[]={0x9c,0x02,0x04,0x9c,0x03,0x04,0xf3,0x04,0x04,
        0xe0,0x58,0x00,0x04,0xad,0xdb,0x58,0x29,0x7f,0x8d,0xdb,0x58,0x60};
    if (!theron_v1_native_irq_vdc_tail_owns(b,cpu) || !cycles ||
        !bytes(b,0x571a,tail,sizeof tail) || !bytes(b,0x58c5,readback,sizeof readback) ||
        !bytes(b,0x49ba,(const uint8_t[]){0x20,0xde,0x56},3)) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    uint8_t v,lo,hi;
    switch(c.pc) {
    case 0x571a:
        if (!push(b,&c,0x57) || !push(b,&c,0x1c)) return false;
        c.pc=0x58c5; n=7; break;
    case 0x571d: case 0x5722: case 0x5727: case 0x572c:
        c.a=c.pc==0x571d ? 9 : c.pc==0x5722 ? 0x10 : c.pc==0x5727 ? 0xe0 : 0x58;
        nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x571f: case 0x5724: case 0x5729: case 0x572e:
        if (!wr(b,(uint16_t)(0x58dc+(c.pc==0x571f ? 0 : c.pc==0x5724 ? 1 :
                c.pc==0x5729 ? 2 : 3)),c.a)) return false;
        c.pc+=3; n=5; break;
    case 0x58c5: case 0x58c8:
        if (!wr(b,c.pc==0x58c5 ? 0x0402 : 0x0403,0)) return false;
        c.pc+=3; n=6; break;
    case 0x58cb:
        if (!push(b,&c,c.y) || !push(b,&c,c.a) || !push(b,&c,c.x)) return false;
        for (unsigned i=0;i<0x400u;i++)
            if (!rd(b,(uint16_t)(0x0404u+(i&1u)),&v) ||
                !wr(b,(uint16_t)(0x58e0u+i),v)) return false;
        if (!pop(b,&c,&c.x) || !pop(b,&c,&c.a) || !pop(b,&c,&c.y)) return false;
        c.pc=0x58d2; n=17u+7u*0x400u; break;
    case 0x58d2:
        if (!rd(b,0x58db,&c.a)) return false;
        nz(&c,c.a); c.pc=0x58d5; n=5; break;
    case 0x58d5: c.a&=0x7f; nz(&c,c.a); c.pc=0x58d7; n=2; break;
    case 0x58d7:
        if (!wr(b,0x58db,c.a)) return false;
        c.pc=0x58da; n=5; break;
    case 0x58da: case 0x5731:
        if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}
bool theron_v1_native_irq_vdc_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (theron_v1_native_irq_vdc_tail_owns(b,cpu)) return vdc_tail_step(b,cpu,cycles);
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
