#include "theron_v1_native_irq_533d.h"
static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool zp(TheronV1SceneColdMappedBus *b,uint8_t a,uint8_t *v)
{ return rd(b,(uint16_t)(0x2000u|a),v); }
static bool put(TheronV1SceneColdMappedBus *b,uint8_t a,uint8_t v)
{ return wr(b,(uint16_t)(0x2000u|a),v); }
static bool indirect(TheronV1SceneColdMappedBus *b,uint8_t a,uint8_t y,uint16_t *out)
{
    uint8_t lo,hi;
    if (!zp(b,a,&lo) || !zp(b,(uint8_t)(a+1u),&hi)) return false;
    *out=(uint16_t)((lo|((uint16_t)hi<<8))+y); return true;
}
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
    if (!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false;
    --c->sp; return true;
}
static bool frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,uint8_t lo,uint8_t hi)
{
    uint8_t x,y;
    return rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+1u)),&x) &&
        rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+2u)),&y) && x==lo && y==hi;
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v ? 0u : 2u)); }
static const uint8_t source[]={
    0xb2,0x48,0x29,0x01,0xf0,0x42,0xa0,0x14,0xb1,0x48,0x85,0x4a,
    0xc8,0xb1,0x48,0x85,0x4b,0xa0,0x10,0xb1,0x48,0xf0,0x05,0x3a,
    0x91,0x48,0xd0,0x2c,0x64,0x3e,0x64,0x3f,0xa4,0x3e,0xb1,0x4a,
    0xe6,0x3e,0x0a,0xa8,0xa9,0x86,0x85,0x38,0xa9,0x53,0x85,0x39,
    0xc8,0xb1,0x38,0x48,0x88,0xb1,0x38,0x48,0x60,0xa0,0x14,0xa5,
    0x4a,0x18,0x65,0x3e,0x91,0x48,0xc8,0x62,0x65,0x4b,0x91,0x48,
    0x60,0xa7,0x53,0xcc,0x53,0x24,0x54,0x27,0x54,0x6d,0x54,0x99,
    0x54,0xa7,0x54,0xb5,0x54,0xdc,0x54,0x00,0x55,0x19,0x55,0x35,
    0x55,0x3f,0x55,0x48,0x55,0x4b,0x55,0x54,0x55,
};
static bool matches(TheronV1SceneColdMappedBus *b,uint16_t a,const uint8_t *p,unsigned n)
{
    uint8_t v;
    for (unsigned i=0;i<n;i++) if (!rd(b,(uint16_t)(a+i),&v) || v!=p[i]) return false;
    return true;
}
bool theron_v1_native_irq_533d_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t caller[]={0x20,0x3d,0x53};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x82 || b->mpr[7]!=0 ||
        !matches(b,0x5163,caller,sizeof caller) || !matches(b,0x533d,source,sizeof source))
        return false;
    unsigned off=cpu->pc==0x5371 || cpu->pc==0x5372 || cpu->pc==0x5374 ? 1u :
        cpu->pc==0x5375 ? 2u : 0u;
    if (!frame(b,cpu->sp,off,0x65,0x51) || !frame(b,cpu->sp,off+3u,0xce,0x49))
        return false;
    TheronV1ColdCpu c=*cpu;
    uint8_t v,lo,hi;
    uint16_t a;
    unsigned n;
    switch (c.pc) {
    case 0x533d:
        if (!indirect(b,0x48,0,&a) || !rd(b,a,&c.a)) return false;
        nz(&c,c.a); c.pc=0x533f; n=7; break;
    case 0x533f: c.a&=1u; nz(&c,c.a); c.pc=0x5341; n=2; break;
    case 0x5341: c.pc=(c.p&2u) ? 0x5385 : 0x5343; n=(c.p&2u) ? 4 : 2; break;
    case 0x5343: c.y=0x14; nz(&c,c.y); c.pc=0x5345; n=2; break;
    case 0x5345: case 0x534a: case 0x5350: case 0x535f: case 0x536e: case 0x5372:
        if (!indirect(b,(c.pc==0x535f ? 0x4a : (c.pc==0x536e || c.pc==0x5372) ? 0x38 : 0x48),
                c.y,&a) || !rd(b,a,&c.a)) return false;
        nz(&c,c.a); n=7;
        c.pc=c.pc==0x5345 ? 0x5347 : c.pc==0x534a ? 0x534c :
            c.pc==0x5350 ? 0x5352 : c.pc==0x535f ? 0x5361 :
            c.pc==0x536e ? 0x5370 : 0x5374; break;
    case 0x5347: case 0x534c:
        if (!put(b,c.pc==0x5347 ? 0x4a : 0x4b,c.a)) return false;
        c.pc+=2; n=4; break;
    case 0x5349: ++c.y; nz(&c,c.y); c.pc=0x534a; n=2; break;
    case 0x534e: c.y=0x10; nz(&c,c.y); c.pc=0x5350; n=2; break;
    case 0x5352: c.pc=(c.p&2u) ? 0x5359 : 0x5354; n=(c.p&2u) ? 4 : 2; break;
    case 0x5354: --c.a; nz(&c,c.a); c.pc=0x5355; n=2; break;
    case 0x5355:
        if (!indirect(b,0x48,c.y,&a) || !wr(b,a,c.a)) return false;
        c.pc=0x5357; n=7; break;
    case 0x5357: c.pc=(c.p&2u) ? 0x5359 : 0x5385; n=(c.p&2u) ? 2 : 4; break;
    case 0x5359: case 0x535b:
        if (!put(b,c.pc==0x5359 ? 0x3e : 0x3f,0)) return false;
        c.pc+=2; n=4; break;
    case 0x535d:
        if (!zp(b,0x3e,&c.y)) return false;
        nz(&c,c.y); c.pc=0x535f; n=4; break;
    case 0x5361:
        if (!zp(b,0x3e,&v) || !put(b,0x3e,(uint8_t)(v+1u))) return false;
        nz(&c,(uint8_t)(v+1u)); c.pc=0x5363; n=6; break;
    case 0x5363:
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; nz(&c,c.a);
        c.pc=0x5364; n=2; break;
    case 0x5364: c.y=c.a; nz(&c,c.y); c.pc=0x5365; n=2; break;
    case 0x5365: case 0x5369:
        c.a=c.pc==0x5365 ? 0x86 : 0x53; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x5367: case 0x536b:
        if (!put(b,c.pc==0x5367 ? 0x38 : 0x39,c.a)) return false;
        c.pc+=2; n=4; break;
    case 0x536d: ++c.y; nz(&c,c.y); c.pc=0x536e; n=2; break;
    case 0x5370: case 0x5374:
        if (!push(b,&c,c.a)) return false;
        ++c.pc; n=3; break;
    case 0x5371: --c.y; nz(&c,c.y); c.pc=0x5372; n=2; break;
    case 0x5375: case 0x5385:
        if (!rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
            !rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi)) return false;
        c.sp+=2u; c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    case 0x5376: c.y=0x14; nz(&c,c.y); c.pc=0x5378; n=2; break;
    case 0x5378:
        if (!zp(b,0x4a,&c.a)) return false;
        nz(&c,c.a); c.pc=0x537a; n=4; break;
    case 0x537a: c.p&=~1u; c.pc=0x537b; n=2; break;
    case 0x537b: case 0x5381: {
        if (!zp(b,c.pc==0x537b ? 0x3e : 0x4b,&v)) return false;
        unsigned sum=(unsigned)c.a+v+(c.p&1u); uint8_t old=c.a;
        c.a=(uint8_t)sum;
        c.p=(uint8_t)((c.p&~0x41u)|(sum>255u ? 1u : 0u)|
            ((~(old^v)&(old^c.a)&0x80u) ? 0x40u : 0u));
        nz(&c,c.a); c.pc+=2; n=4; break;
    }
    case 0x537d: case 0x5383:
        if (!indirect(b,0x48,c.y,&a) || !wr(b,a,c.a)) return false;
        c.pc+=2; n=7; break;
    case 0x537f: ++c.y; nz(&c,c.y); c.pc=0x5380; n=2; break;
    case 0x5380: c.a=0; c.pc=0x5381; n=2; break; /* CLA preserves flags. */
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}
