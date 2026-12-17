#include "theron_v1_cold_stage2_bank.h"
#include <string.h>

static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v==0 ? 2u : 0u)); }
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
    if (!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false;
    --c->sp; return true;
}
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{
    ++c->sp; return rd(b,(uint16_t)(0x2100u|c->sp),v);
}
static bool frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,uint8_t lo,uint8_t hi)
{
    uint8_t x,y;
    return rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+1)),&x) &&
        rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+2)),&y) && x==lo && y==hi;
}
TheronStage2BankResult theron_v1_cold_stage2_bank_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t setup[]={
        0xad,0xf5,0xff,0x53,0x08,0x73,0x00,0x40,0x00,0x60,0xe3,0x00,
        0x53,0x04,0x1a,0x53,0x08,0x1a,0x53,0x10,0x1a,0x53,0x20,0x1a,
        0x53,0x40,0x44,0x3d,0x80,0x12
    };
    static const uint8_t args[]={
        0x82,0xbd,0xdc,0x40,0x85,0xfc,0xe8,0xbd,0xdc,0x40,0x85,0xfe,
        0xe8,0xbd,0xdc,0x40,0x85,0xfd,0xe8,0xbd,0xdc,0x40,0x85,0xf8,
        0xa9,0x00,0x85,0xfa,0xa9,0x30,0x85,0xfb,0xa9,0x01,0x85,0xff,
        0x20,0x09,0xe0,0xc9,0x00,0xd0,0xd5,0x60
    };
    uint8_t live[sizeof args],v,x,y;
    if (!b || !b->bound || !cpu || !cycles || b->mpr[0]!=0xff ||
        b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 || b->mpr[7]!=0 ||
        (cpu->p&0x28u)) return THERON_STAGE2_BANK_INVALID;
    for (unsigned i=0;i<sizeof setup;i++)
        if (!rd(b,(uint16_t)(0x4050u+i),&v) || v!=setup[i]) return THERON_STAGE2_BANK_INVALID;
    for (unsigned i=0;i<sizeof live;i++)
        if (!rd(b,(uint16_t)(0x40a9u+i),&live[i])) return THERON_STAGE2_BANK_INVALID;
    if (memcmp(live,args,sizeof args)) return THERON_STAGE2_BANK_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    if (c.pc>=0x40a9u && c.pc<=0x40cd) {
        if (!frame(b,c.sp,0,0x6b,0x40)) return THERON_STAGE2_BANK_INVALID;
    }
    switch (c.pc) {
    case 0x4050:
        /* System Card 3's $FFF5 bank byte is $80. */
        c.a=0x80; nz(&c,c.a); c.pc=0x4053; n=5; break;
    case 0x4053:
        if (c.a!=0x80 || !theron_v1_scene_cold_bus_set_mpr(b,3,c.a))
            return THERON_STAGE2_BANK_INVALID;
        c.pc=0x4055; n=5; break;
    case 0x4055:
        if (b->mpr[3]!=0x80) return THERON_STAGE2_BANK_INVALID;
        if (!push(b,&c,c.y) || !push(b,&c,c.a) || !push(b,&c,c.x))
            return THERON_STAGE2_BANK_INVALID;
        for (unsigned i=0;i<0xe3u;i++)
            if (!rd(b,(uint16_t)(0x4000u+i),&v) ||
                !wr(b,(uint16_t)(0x6000u+i),v)) return THERON_STAGE2_BANK_INVALID;
        if (!pop(b,&c,&c.x) || !pop(b,&c,&c.a) || !pop(b,&c,&c.y))
            return THERON_STAGE2_BANK_INVALID;
        c.pc=0x405c; n=17+6*0xe3; break;
    case 0x405c: case 0x405f: case 0x4062: case 0x4065: case 0x4068: {
        unsigned page=c.pc==0x405c ? 2 : c.pc==0x405f ? 3 :
            c.pc==0x4062 ? 4 : c.pc==0x4065 ? 5 : 6;
        if (c.a!=(uint8_t)(0x80u+page-2u) ||
            !theron_v1_scene_cold_bus_set_mpr(b,page,c.a)) return THERON_STAGE2_BANK_INVALID;
        c.pc+=2; n=5; break;
    }
    case 0x405e: case 0x4061: case 0x4064: case 0x4067:
        ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x406a:
        if (!push(b,&c,0x40) || !push(b,&c,0x6b)) return THERON_STAGE2_BANK_INVALID;
        c.pc=0x40a9; n=8; break;
    case 0x40a9: c.x=0; ++c.pc; n=2; break;
    case 0x40aa: case 0x40b0: case 0x40b6: case 0x40bc:
        if (c.x>3 || !rd(b,(uint16_t)(0x40dcu+c.x),&c.a)) return THERON_STAGE2_BANK_INVALID;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x40ad: case 0x40b3: case 0x40b9: case 0x40bf:
    case 0x40c3: case 0x40c7: case 0x40cb: {
        uint8_t zp=c.pc==0x40ad ? 0xfc : c.pc==0x40b3 ? 0xfe :
            c.pc==0x40b9 ? 0xfd : c.pc==0x40bf ? 0xf8 :
            c.pc==0x40c3 ? 0xfa : c.pc==0x40c7 ? 0xfb : 0xff;
        if (!wr(b,(uint16_t)(0x2000u|zp),c.a)) return THERON_STAGE2_BANK_INVALID;
        c.pc+=2; n=4; break;
    }
    case 0x40af: case 0x40b5: case 0x40bb: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x40c1: case 0x40c5: case 0x40c9:
        c.a=c.pc==0x40c1 ? 0 : c.pc==0x40c5 ? 0x30 : 1;
        nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x40cd:
        if (!push(b,&c,0x40) || !push(b,&c,0xcf)) return THERON_STAGE2_BANK_INVALID;
        c.pc=0xe009; n=7; break;
    case 0xe009:
        if (!frame(b,c.sp,0,0xcf,0x40) || !frame(b,c.sp,2,0x6b,0x40))
            return THERON_STAGE2_BANK_INVALID;
        *cycles=0; return THERON_STAGE2_BANK_BOUNDARY;
    default: return THERON_STAGE2_BANK_INVALID;
    }
    (void)x; (void)y;
    *cpu=c; *cycles=n; return THERON_STAGE2_BANK_STEP;
}
