#include "theron_v1_cold_stage2_cd_return.h"
#include <string.h>
static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool frame(TheronV1SceneColdMappedBus *b,uint8_t sp,uint8_t lo,uint8_t hi)
{
    uint8_t x,y;
    return rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+1u)),&x) &&
        rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+2u)),&y) && x==lo && y==hi;
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v==0 ? 2u : 0u)); }
static bool match(TheronV1SceneColdMappedBus *b,uint16_t a,const uint8_t *p,size_t n)
{
    uint8_t v;
    for (size_t i=0;i<n;i++) if (!rd(b,(uint16_t)(a+i),&v) || v!=p[i]) return false;
    return true;
}
TheronStage2CdReturnResult theron_v1_cold_stage2_cd_return_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t branch[]={0x80,0x12};
    static const uint8_t read_return[]={0xc9,0x00,0xd0,0xd5,0x60};
    static const uint8_t exec[]={0x82,0xbd,0xd5,0x40,0x85,0xfc,0xe8,
        0xbd,0xd5,0x40,0x85,0xfe,0xe8,0xbd,0xd5,0x40,0x85,0xfd,0xe8,
        0xbd,0xd5,0x40,0x85,0xf8,0xa9,0,0x85,0xfa,0xa9,0x40,0x85,
        0xfb,0xa9,1,0x85,0xff,0x20,0x0f,0xe0,0x80,0xd7};
    if (!b || !b->bound || !cpu || !cycles || b->mpr[0]!=0xff ||
        b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 || b->mpr[7]!=0 ||
        (cpu->p&0x28u) || !match(b,0x406c,branch,sizeof branch) ||
        !match(b,0x4080,exec,sizeof exec) ||
        !match(b,0x40d0,read_return,sizeof read_return))
        return THERON_STAGE2_CD_RETURN_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n=0;
    switch(c.pc) {
    case 0x40d0:
        if (!frame(b,c.sp,0x6b,0x40)) return THERON_STAGE2_CD_RETURN_INVALID;
        c.p|=1u; nz(&c,c.a); c.pc=0x40d2; n=2; break;
    case 0x40d2:
        if (!frame(b,c.sp,0x6b,0x40)) return THERON_STAGE2_CD_RETURN_INVALID;
        if (!(c.p&2u)) { c.pc=0x40a9; n=4; }
        else { c.pc=0x40d4; n=2; }
        break;
    case 0x40d4:
        if (!frame(b,c.sp,0x6b,0x40)) return THERON_STAGE2_CD_RETURN_INVALID;
        c.sp=(uint8_t)(c.sp+2u); c.pc=0x406c; n=7; break;
    case 0x406c: c.pc=0x4080; n=4; break;
    case 0x4080: c.x=0; c.pc=0x4081; n=2; break;
    case 0x4081: case 0x4087: case 0x408d: case 0x4093:
        if (c.x>3 || !rd(b,(uint16_t)(0x40d5u+c.x),&c.a))
            return THERON_STAGE2_CD_RETURN_INVALID;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x4084: case 0x408a: case 0x4090: case 0x4096: case 0x409a:
    case 0x409e: case 0x40a2: {
        uint8_t zp=c.pc==0x4084 ? 0xfc : c.pc==0x408a ? 0xfe :
            c.pc==0x4090 ? 0xfd : c.pc==0x4096 ? 0xf8 :
            c.pc==0x409a ? 0xfa : c.pc==0x409e ? 0xfb : 0xff;
        if (!wr(b,(uint16_t)(0x2000u|zp),c.a)) return THERON_STAGE2_CD_RETURN_INVALID;
        c.pc+=2; n=4; break;
    }
    case 0x4086: case 0x408c: case 0x4092:
        ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x4098: case 0x409c: case 0x40a0:
        c.a=c.pc==0x4098 ? 0 : c.pc==0x409c ? 0x40 : 1;
        nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x40a4:
        if (!wr(b,(uint16_t)(0x2100u|c.sp),0x40)) return THERON_STAGE2_CD_RETURN_INVALID;
        --c.sp;
        if (!wr(b,(uint16_t)(0x2100u|c.sp),0xa6)) return THERON_STAGE2_CD_RETURN_INVALID;
        --c.sp; c.pc=0xe00f; n=7; break;
    case 0xe00f:
        if (!frame(b,c.sp,0xa6,0x40)) return THERON_STAGE2_CD_RETURN_INVALID;
        *cycles=0; return THERON_STAGE2_CD_RETURN_SERVICE;
    case 0x40a7: c.pc=0x4080; n=4; break;
    default: return THERON_STAGE2_CD_RETURN_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_STAGE2_CD_RETURN_STEP;
}

bool theron_v1_cold_stage2_cd_resume(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,const TheronV1ColdCpu *returned)
{
    if (!b || !b->bound || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
        b->mpr[2]!=0x80 || b->mpr[7]!=0 || !cpu || !returned ||
        (returned->p&0x28u) || returned->sp!=(uint8_t)(cpu->sp+2u))
        return false;
    bool valid=cpu->pc==0xe009 ?
        returned->pc==0x40d0 && frame(b,cpu->sp,0xcf,0x40) &&
            frame(b,(uint8_t)(cpu->sp+2u),0x6b,0x40) :
        cpu->pc==0xe00f && returned->pc==0x40a7 && frame(b,cpu->sp,0xa6,0x40);
    if (!valid) return false;
    *cpu=*returned;
    return true;
}
