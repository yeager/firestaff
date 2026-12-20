#include "theron_v1_startup_bram_select.h"
#include "theron_v1_native_boot_pointer.h"
static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,uint16_t w)
{
    uint8_t lo,hi;
    return rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+1u)),&lo) &&
        rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+2u)),&hi) &&
        lo==(uint8_t)w && hi==(uint8_t)(w>>8);
}
bool theron_v1_startup_bram_select_owns(TheronV1SceneColdMappedBus *b,uint16_t pc)
{
    uint8_t op;
    switch (pc) {
    case 0x42cd: case 0x42d0: case 0x426a: case 0x426c: case 0x426f: case 0x4272:
        return rd(b,pc,&op) && op==(pc==0x42cd ? 0x20 : pc==0x426a ? 0xa9 :
            pc==0x426c ? 0x8d : pc==0x426f ? 0x9c : 0x60);
    default: return false;
    }
}
bool theron_v1_startup_bram_select_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t entry[]={0x20,0xc7,0x42};
    static const uint8_t caller[]={0x20,0x6a,0x42,0x60};
    static const uint8_t code[]={0xa9,0x08,0x8d,0xc2,0x45,0x9c,0xc3,0x45,0x60};
    uint8_t v,lo,hi;
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 || b->mpr[7]!=0 ||
        !theron_v1_startup_bram_select_owns(b,cpu->pc)) return false;
    for (unsigned i=0;i<sizeof entry;i++)
        if (!rd(b,(uint16_t)(0x42aeu+i),&v) || v!=entry[i]) return false;
    for (unsigned i=0;i<sizeof caller;i++)
        if (!rd(b,(uint16_t)(0x42cdu+i),&v) || v!=caller[i]) return false;
    for (unsigned i=0;i<sizeof code;i++)
        if (!rd(b,(uint16_t)(0x426au+i),&v) || v!=code[i]) return false;
    bool sub=cpu->pc>=0x426a && cpu->pc<=0x4272;
    unsigned outer=sub ? 2u : 0u;
    if ((sub && !frame(b,cpu->sp,0,0x42cf)) ||
        !frame(b,cpu->sp,outer,0x42b0) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,outer+2u)) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch (c.pc) {
    case 0x42cd:
        if (!wr(b,(uint16_t)(0x2100u|c.sp),0x42)) return false;
        --c.sp;
        if (!wr(b,(uint16_t)(0x2100u|c.sp),0xcf)) return false;
        --c.sp;c.pc=0x426a;n=7;break;
    case 0x426a: c.a=8;c.p=(uint8_t)((c.p&~0x82u)|0u);c.pc+=2;n=2;break;
    case 0x426c: case 0x426f:
        if (!wr(b,c.pc==0x426c ? 0x45c2 : 0x45c3,c.pc==0x426c ? c.a : 0))
            return false;
        c.pc+=3;n=5;break;
    case 0x4272: case 0x42d0: {
        uint16_t ret=c.pc==0x4272 ? 0x42cf : 0x42b0;
        ++c.sp;if (!rd(b,(uint16_t)(0x2100u|c.sp),&lo)) return false;
        ++c.sp;if (!rd(b,(uint16_t)(0x2100u|c.sp),&hi) ||
            (uint16_t)(lo|((uint16_t)hi<<8))!=ret) return false;
        c.pc=(uint16_t)(ret+1u);n=7;break;
    }
    default: return false;
    }
    *cpu=c;*cycles=n;return true;
}
