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

static void select_nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v ? 0u : 2u)); }
static bool select_push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{ if (!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false; --c->sp; return true; }
static bool select_pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ ++c->sp; return rd(b,(uint16_t)(0x2100u|c->sp),v); }

/* BM_FREE remains a separate System Card handoff at $E04B. */
bool theron_v1_startup_bram_space_owns(TheronV1SceneColdMappedBus *b,uint16_t pc)
{
    uint8_t v;
    switch (pc) {
    case 0x42b1: case 0x42b4: case 0x42b6: case 0x42b9:
    case 0x42bc: case 0x42bf: case 0x4512: case 0x4515:
    case 0x4517: case 0x4519: case 0x451b: case 0x451d:
        return rd(b,pc,&v) && v== (pc==0x42b1 || pc==0x42b6 ||
            pc==0x42bc || pc==0x4512 ? 0x20u :
            pc==0x42b4 ? 0x10u : pc==0x42b9 ? 0x4cu :
            pc==0x42bf || pc==0x451d ? 0x60u :
            pc==0x4517 ? 0xc9u : pc==0x451b ? 0xe9u : 0xa5u);
    default: return false;
    }
}

bool theron_v1_startup_bram_space_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t caller[]={0x20,0x12,0x45,0x10,0x06,0x20,
        0xce,0x45,0x4c,0xb9,0x41,0x20,0xdd,0x45,0x60};
    static const uint8_t callee[]={0x20,0x4b,0xe0,0xa5,0xfc,0xc9,
        0x9b,0xa5,0xfd,0xe9,0x01,0x60};
    uint8_t v,lo,hi;
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[7]!=0 || !theron_v1_startup_bram_space_owns(b,cpu->pc)) return false;
    for (unsigned i=0;i<sizeof caller;i++)
        if (!rd(b,(uint16_t)(0x42b1u+i),&v) || v!=caller[i]) return false;
    for (unsigned i=0;i<sizeof callee;i++)
        if (!rd(b,(uint16_t)(0x4512u+i),&v) || v!=callee[i]) return false;
    bool sub=cpu->pc>=0x4512 && cpu->pc<=0x451d;
    if ((sub && !frame(b,cpu->sp,0,0x42b3)) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,sub ? 2u : 0u)) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n=0;
    switch (c.pc) {
    case 0x42b1: case 0x4512: case 0x42b6: case 0x42bc: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        uint16_t target=c.pc==0x42b1 ? 0x4512 : c.pc==0x4512 ? 0xe04b :
            c.pc==0x42b6 ? 0x45ce : 0x45dd;
        if (!select_push(b,&c,(uint8_t)(ret>>8)) ||
            !select_push(b,&c,(uint8_t)ret)) return false;
        c.pc=target;n=7;break;
    }
    case 0x4515: case 0x4519:
        if (!rd(b,c.pc==0x4515 ? 0x20fc : 0x20fd,&c.a)) return false;
        select_nz(&c,c.a);c.pc+=2;n=4;break;
    case 0x4517: {
        uint8_t d=(uint8_t)(c.a-0x9bu);
        c.p=(uint8_t)((c.p&~1u)|(c.a>=0x9b ? 1u : 0u));
        select_nz(&c,d);c.pc+=2;n=2;break;
    }
    case 0x451b: {
        uint8_t a=c.a,borrow=(c.p&1u) ? 0u : 1u;
        uint8_t d=(uint8_t)(a-1u-borrow);
        c.p=(uint8_t)((c.p&~0x41u)|(a>=1u+borrow ? 1u : 0u)|
            (((a^d)&(a^1u)&0x80u) ? 0x40u : 0u));
        c.a=d;select_nz(&c,d);c.pc+=2;n=2;break;
    }
    case 0x451d: case 0x42bf:
        if (!select_pop(b,&c,&lo) || !select_pop(b,&c,&hi)) return false;
        if (c.pc==0x451d && (lo!=0xb3 || hi!=0x42)) return false;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u);n=7;break;
    case 0x42b4:
        c.pc=(c.p&0x80u) ? 0x42b6 : 0x42bc;n=(c.p&0x80u) ? 2 : 4;break;
    case 0x42b9: c.pc=0x41b9;n=4;break;
    default: return false;
    }
    *cpu=c;*cycles=n;return true;
}
