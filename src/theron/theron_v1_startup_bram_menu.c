#include "theron_v1_startup_bram_menu.h"
#include "theron_v1_native_boot_pointer.h"
static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{ if (!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false; --c->sp; return true; }
static bool frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,uint16_t w)
{
    uint8_t lo,hi;
    return rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+1u)),&lo) &&
        rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+2u)),&hi) &&
        lo==(uint8_t)w && hi==(uint8_t)(w>>8);
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v ? 0u : 2u)); }
bool theron_v1_startup_bram_menu_owns(TheronV1SceneColdMappedBus *b,uint16_t pc)
{
    uint8_t v;
    if (pc==0x42ca) return rd(b,pc,&v) && v==0x20;
    switch (pc) {
    case 0x4378: case 0x437a: case 0x437d: case 0x4380: case 0x4383:
    case 0x4385: case 0x438b: case 0x438c: case 0x438e: return true;
    default: return false;
    }
}
bool theron_v1_startup_bram_menu_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t caller[]={0x20,0x78,0x43,0x20,0x6a,0x42};
    static const uint8_t code[]={0xa9,0x09,0x8d,0x7f,0x51,0x8d,0x7d,0x51,0x9c,0x7c,0x51,0xa2,0x09,0x44,0x04,0x9c,0x7c,0x51,0x60,0xda,0xa9,0x08,0x8d,0x7e,0x51,0x20,0xa5,0x43,0x18,0xad,0x7f,0x51,0x69,0x02,0x8d,0x7f,0x51,0xee,0x7c,0x51,0xfa,0xca,0xd0,0xe1,0x60};
    static const uint16_t operands[]={0x437b,0x437e,0x4381,0x4388,
        0x438f,0x4396,0x439b,0x439e};
    static const unsigned offsets[]={3,1,0,0,2,3,3,0};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[7]!=0 || !theron_v1_startup_bram_menu_owns(b,cpu->pc)) return false;
    uint8_t v,lo,hi;
    if (!rd(b,0x437b,&lo) || !rd(b,0x437c,&hi)) return false;
    uint16_t base=(uint16_t)(lo|((uint16_t)hi<<8));
    bool jp=base==0x4ec4;
    if (!jp && base!=0x517f) return false;
    base=(uint16_t)(base-3u);
    for (unsigned i=0;i<sizeof caller;i++)
        if (!rd(b,(uint16_t)(0x42cau+i),&v) || v!=caller[i]) return false;
    for (unsigned i=0;i<sizeof code;i++) {
        uint16_t a=(uint16_t)(0x4378u+i);
        uint8_t expect=code[i];
        for (unsigned j=0;j<sizeof operands/sizeof operands[0];j++) {
            if (a==operands[j] || a==operands[j]+1u) {
                uint16_t w=(uint16_t)(base+offsets[j]);
                expect=(uint8_t)(w>>(a==operands[j] ? 0 : 8));
            }
        }
        if (!rd(b,a,&v) || v!=expect) return false;
    }
    uint16_t pc=cpu->pc;
    unsigned outer=pc==0x42ca ? 2u : pc<=0x4385 ? 4u :
        pc==0x438b ? 6u : 7u;
    if ((pc>=0x4378 && !frame(b,cpu->sp,pc==0x438b ? 2u :
            pc>=0x438c ? 3u : 0u,0x42cc)) ||
        (pc>=0x438b && !frame(b,cpu->sp,pc==0x438b ? 0u : 1u,0x4386)) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,outer)) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n=0;
    switch (pc) {
    case 0x42ca:
        if (!push(b,&c,0x42) || !push(b,&c,0xcc)) return false;
        c.pc=0x4378;n=7;break;
    case 0x4378: case 0x4383: case 0x438c:
        if (pc==0x4383) { c.x=9;nz(&c,c.x); }
        else { c.a=pc==0x4378 ? 9 : 8;nz(&c,c.a); }
        c.pc+=2;n=2;break;
    case 0x437a: case 0x437d: case 0x4380: case 0x438e:
        if (!wr(b,(uint16_t)(base+(pc==0x437a ? 3u : pc==0x437d ? 1u :
            pc==0x4380 ? 0u : 2u)),pc==0x4380 ? 0 : c.a)) return false;
        c.pc+=3;n=5;break;
    case 0x4385:
        if (!push(b,&c,0x43) || !push(b,&c,0x86)) return false;
        c.pc=0x438b;n=8;break;
    case 0x438b: if (!push(b,&c,c.x)) return false; ++c.pc;n=3;break;
    default: return false;
    }
    *cpu=c;*cycles=n;return true;
}
