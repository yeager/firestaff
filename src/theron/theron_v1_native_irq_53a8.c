#include "theron_v1_native_irq_53a8.h"
static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool zp(TheronV1SceneColdMappedBus *b,uint8_t a,uint8_t *v)
{ return rd(b,(uint16_t)(0x2000u|a),v); }
static bool put(TheronV1SceneColdMappedBus *b,uint8_t a,uint8_t v)
{ return wr(b,(uint16_t)(0x2000u|a),v); }
static bool indirect(TheronV1SceneColdMappedBus *b,uint8_t z,uint8_t y,uint16_t *out)
{
    uint8_t lo,hi;
    if (!zp(b,z,&lo) || !zp(b,(uint8_t)(z+1u),&hi)) return false;
    *out=(uint16_t)((lo|((uint16_t)hi<<8))+y); return true;
}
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
static bool matches(TheronV1SceneColdMappedBus *b,uint16_t a,const uint8_t *p,unsigned n)
{
    uint8_t v;
    for (unsigned i=0;i<n;i++) if (!rd(b,(uint16_t)(a+i),&v) || v!=p[i]) return false;
    return true;
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v ? 0u : 2u)); }
static bool add(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t z)
{
    uint8_t v,old=c->a;
    if (!zp(b,z,&v)) return false;
    unsigned sum=(unsigned)old+v+(c->p&1u); c->a=(uint8_t)sum;
    c->p=(uint8_t)((c->p&~0x41u)|(sum>255u ? 1u : 0u)|
        ((~(old^v)&(old^c->a)&0x80u) ? 0x40u : 0u));
    nz(c,c->a); return true;
}
bool theron_v1_native_irq_53a8_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t command[]={0xa4,0x3e,0xb1,0x4a,0x85,0x38,0xc8,0xb1,0x4a,
        0x85,0x39,0x5a,0x20,0x17,0x56,0x7a,0xc8,0xb1,0x4a,0x85,0x38,0xc8,
        0xb1,0x4a,0x85,0x39,0x5a,0x20,0x2a,0x56,0x7a,0xc8,0x84,0x3e,0x4c,0x5d,0x53};
    static const uint8_t helper[]={0x5a,0xa0,0x01,0xb1,0x48,0x18,0x65,0x38,0x91,
        0x48,0xc8,0xb1,0x48,0x65,0x39,0x91,0x48,0x7a,0x60,
        0x5a,0xa0,0x03,0xb1,0x48,0x18,0x65,0x38,0x91,0x48,0xc8,0xb1,
        0x48,0x65,0x39,0x91,0x48,0x7a,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x82 || b->mpr[7]!=0 ||
        !matches(b,0x53a8,command,sizeof command) || !matches(b,0x5617,helper,sizeof helper))
        return false;
    uint16_t pc=cpu->pc;
    bool sub1=pc>=0x5617 && pc<=0x5629, sub2=pc>=0x562a && pc<=0x563c;
    if (sub1 || sub2) {
        uint16_t base=sub1 ? 0x5617 : 0x562a;
        unsigned pushed=pc>base && pc<=base+17u ? 1u : 0u;
        if (!frame(b,cpu->sp,pushed,sub1 ? 0xb6 : 0xc5,0x53) ||
            !frame(b,cpu->sp,pushed+3u,0x65,0x51) ||
            !frame(b,cpu->sp,pushed+6u,0xce,0x49)) return false;
        /* Between PHY and PLY the saved helper Y is above the JSR frame.
         * The PLY instruction itself is at base+17. */
    } else {
        unsigned pushed=(pc==0x53b4 || pc==0x53c3 || pc==0x53b7 || pc==0x53c6) ? 1u : 0u;
        if (!frame(b,cpu->sp,pushed,0x65,0x51) ||
            !frame(b,cpu->sp,pushed+3u,0xce,0x49)) return false;
    }
    TheronV1ColdCpu c=*cpu;
    uint8_t v,lo,hi;
    uint16_t a;
    unsigned n;
    if (sub1 || sub2) {
        uint16_t base=sub1 ? 0x5617 : 0x562a;
        switch (pc-base) {
        case 0: if (!push(b,&c,c.y)) return false; c.pc++; n=3; break;
        case 1: c.y=sub1 ? 1 : 3; nz(&c,c.y); c.pc+=2; n=2; break;
        case 3: case 11:
            if (!indirect(b,0x48,c.y,&a) || !rd(b,a,&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=7; break;
        case 5: c.p&=~1u; c.pc++; n=2; break;
        case 6: case 13:
            if (!add(b,&c,pc-base==6 ? 0x38 : 0x39)) return false;
            c.pc+=2; n=4; break;
        case 8: case 15:
            if (!indirect(b,0x48,c.y,&a) || !wr(b,a,c.a)) return false;
            c.pc+=2; n=7; break;
        case 10: c.y++; nz(&c,c.y); c.pc++; n=2; break;
        case 17:
            if (!pop(b,&c,&c.y)) return false;
            nz(&c,c.y); c.pc++; n=4; break;
        case 18:
            if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
            c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
        default: return false;
        }
    } else switch (pc) {
    case 0x53a8:
        if (!zp(b,0x3e,&c.y)) return false;
        nz(&c,c.y); c.pc+=2; n=4; break;
    case 0x53aa: case 0x53af: case 0x53b9: case 0x53be:
        if (!indirect(b,0x4a,c.y,&a) || !rd(b,a,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x53ac: case 0x53b1: case 0x53bb: case 0x53c0:
        if (!put(b,(pc==0x53ac || pc==0x53bb) ? 0x38 : 0x39,c.a)) return false;
        c.pc+=2; n=4; break;
    case 0x53ae: case 0x53b8: case 0x53bd: case 0x53c7:
        ++c.y; nz(&c,c.y); c.pc++; n=2; break;
    case 0x53b3: case 0x53c2:
        if (!push(b,&c,c.y)) return false;
        c.pc++; n=3; break;
    case 0x53b4: case 0x53c3: {
        uint16_t ret=(uint16_t)(pc+2u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return false;
        c.pc=pc==0x53b4 ? 0x5617 : 0x562a; n=7; break;
    }
    case 0x53b7: case 0x53c6:
        if (!pop(b,&c,&c.y)) return false;
        nz(&c,c.y); c.pc++; n=4; break;
    case 0x53c8:
        v=c.y; if (!put(b,0x3e,v)) return false;
        c.pc+=2; n=4; break;
    case 0x53ca: c.pc=0x535d; n=4; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}
