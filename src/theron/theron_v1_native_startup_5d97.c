#include "theron_v1_native_startup_5d97.h"
#include "theron_v1_startup_ground_frame.h"

static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,uint16_t raw)
{
    uint8_t lo,hi;
    return rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+1u)),&lo) &&
        rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+2u)),&hi) &&
        (uint16_t)(lo|((uint16_t)hi<<8))==raw;
}
static bool byte(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{
    uint8_t live;
    return rd(b,a,&live) && live==v;
}
TheronV1StartupD55fResult theron_v1_startup_5d97_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    uint16_t start=jp?0x5d97u:0x5d99u, trampoline=jp?0x45ddu:0x45e3u;
    uint8_t region,saved,lo,hi;
    if (!b || !b->bound || !cpu || !cycles) return THERON_D55F_INVALID;
    uint16_t slot=jp?0x5d8bu:0x5d8du;
    if (cpu->pc==start+5u && cpu->sp==0xe5u && b->mpr[6]==0x6bu) {
        const uint8_t code[]={0x20,jp?0xdd:0xe3,0x45,0xb3,0xdd,0x60};
        if ((cpu->p&0x28u) || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
            b->mpr[2]!=0x68 || b->mpr[7]!=0 ||
            !theron_v1_startup_ground_frame(b,cpu->sp,0u,jp))
            return THERON_D55F_INVALID;
        for (unsigned i=0;i<sizeof code;i++)
            if (!byte(b,(uint16_t)(start+i),code[i])) return THERON_D55F_INVALID;
        if (!rd(b,0x21e6u,&lo) || !rd(b,0x21e7u,&hi)) return THERON_D55F_INVALID;
        cpu->sp+=2; cpu->pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u);
        *cycles=7; return THERON_D55F_RETURN;
    }
    if (cpu->pc==slot+5u) {
        uint8_t sp=cpu->sp,region,lo,hi;
        if ((cpu->p&0x28u) || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
            b->mpr[2]!=0x68 || b->mpr[3]<0x68 || b->mpr[3]>0x87 ||
            b->mpr[6]!=0x6a || b->mpr[7]!=0 || sp!=0xefu ||
            !rd(b,0x4036,&region) || region!=(jp?0x4a:0x50) ||
            !byte(b,slot,0x20) || !byte(b,slot+1u,(uint8_t)trampoline) ||
            !byte(b,slot+2u,(uint8_t)(trampoline>>8)) ||
            !byte(b,slot+3u,0x9a) || !byte(b,slot+4u,0xca) ||
            !byte(b,slot+5u,0x60) ||
            !frame(b,sp,0,jp?0xcdbc:0xcdcf) ||
            !frame(b,sp,3,jp?0x4577:0x457d) ||
            !frame(b,sp,5,jp?0xcca9:0xccbc) ||
            !frame(b,sp,7,jp?0x4577:0x457d) ||
            !frame(b,sp,9,jp?0x4621:0x4627) ||
            !byte(b,0x21fbu,0x69) ||
            !frame(b,sp,12,jp?0x4204:0x4207) || !frame(b,sp,14,0x403f) ||
            !rd(b,0x21f0u,&lo) || !rd(b,0x21f1u,&hi)) return THERON_D55F_INVALID;
        cpu->sp+=2; cpu->pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u);
        *cycles=7; return THERON_D55F_RETURN;
    }

    uint8_t base=frame(b,0xef,0,jp?0x4577:0x457d)?0xefu:0xf1u;
    unsigned shift=(unsigned)(0xf1u-base);
    if ((cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
        b->mpr[6]!=0x6c || b->mpr[7]!=0 ||
        !rd(b,0x4036,&region) || region!=(jp?0x4a:0x50) ||
        !byte(b,start,0x20) || !byte(b,start+1u,(uint8_t)trampoline) ||
        !byte(b,start+2u,(uint8_t)(trampoline>>8)) ||
        !byte(b,start+3u,0xb3) || !byte(b,start+4u,0xdd) ||
        !byte(b,start+5u,0x60) ||
        !frame(b,(uint8_t)(base-2u),0,0xd569) ||
        !frame(b,base,0,jp?0x4577:0x457d) ||
        !frame(b,base,2,jp?0x4621:0x4627) ||
        !rd(b,(uint16_t)(0x21f6u-shift),&saved) || saved!=0x6a || !frame(b,base,5,jp?(shift?0xcbf1:0xcbef):0xcc04) ||
        !frame(b,base,7,jp?0x4577:0x457d) ||
        !frame(b,base,9,jp?0x4621:0x4627) ||
        !rd(b,(uint16_t)(0x21fdu-shift),&saved) || saved!=0x69 ||
        !frame(b,base,12,jp?0x4204:0x4207) || !frame(b,base,14,0x403f) ||
        cpu->sp!=(uint8_t)(base-2u)) return THERON_D55F_INVALID;
    TheronV1ColdCpu c=*cpu;
    if (c.pc==start) {
        uint16_t raw=(uint16_t)(start+2u);
        if (!wr(b,(uint16_t)(0x2100u|(uint8_t)(base-2u)),(uint8_t)(raw>>8)) ||
            !wr(b,(uint16_t)(0x2100u|(uint8_t)(base-3u)),(uint8_t)raw)) return THERON_D55F_INVALID;
        c.sp-=2; c.pc=trampoline; *cpu=c; *cycles=7;
        return THERON_D55F_CALL;
    }
    if (c.pc!=start+5u) return THERON_D55F_INVALID;
    if (!rd(b,(uint16_t)(0x2100u|(uint8_t)(base-1u)),&lo) || !rd(b,(uint16_t)(0x2100u|base),&hi)) return THERON_D55F_INVALID;
    c.sp+=2; c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u);
    *cpu=c; *cycles=7;
    return THERON_D55F_RETURN;
}
