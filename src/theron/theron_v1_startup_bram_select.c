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

static bool message_region(TheronV1SceneColdMappedBus *b,bool *jp)
{
    uint8_t lo,hi;
    if (!rd(b,0x45de,&lo) || !rd(b,0x45df,&hi)) return false;
    *jp=hi==0x4b && lo==0x21;
    return *jp || (hi==0x4a && lo==0xbc);
}
static bool message_main_pc(uint16_t pc)
{
    switch(pc) {
    case 0x45dd: case 0x45e0: case 0x45e2: case 0x45e5:
    case 0x45e8: case 0x45ea: case 0x45ed:
    case 0x45f0: case 0x45f2: case 0x45f5: return true;
    default: return false;
    }
}
static bool message_helper_pc(uint16_t pc,bool jp)
{
    uint16_t base=jp ? 0x4b21 : 0x4abc;
    if (pc>=base && pc<=base+21u) {
        switch(pc-base) {
        case 0: case 3: case 4: case 5: case 8: case 11:
        case 12: case 15: case 18: case 21: return true;
        default: break;
        }
    }
    switch(pc) {
    case 0x4619: case 0x461a: case 0x461b: case 0x461c:
    case 0x461e: case 0x4620: case 0x4622: case 0x4624:
    case 0x4626: case 0x4629: case 0x462a: case 0x462c:
    case 0x462f: case 0x4630: case 0x4632: case 0x4635:
    case 0x4636: case 0x4638: case 0x463b:
    case 0x465c: case 0x465e: case 0x4661: case 0x4663:
    case 0x4666: case 0x4668: case 0x466b: case 0x466d:
    case 0x4670: case 0x4673: return true;
    default: return false;
    }
}
static bool message_nested_frame(TheronV1SceneColdMappedBus *b,
    uint8_t sp,uint16_t pc,bool jp)
{
    uint16_t base=jp ? 0x4b21 : 0x4abc;
    unsigned off=0;
    if (!message_main_pc(pc)) {
        uint16_t ret=0;
        if (pc>=base && pc<=base+21u) ret=0x45df;
        else {
            static const uint16_t descriptor[]={0x45e4,0x45ec,0x45f4};
            static const uint16_t draw[]={0x45e7,0x45ef,0x45f7};
            const uint16_t *r=pc<0x465c ? descriptor : draw;
            bool found=false;
            for(unsigned i=0;i<3;i++) if(frame(b,sp,0,r[i])) found=true;
            if(!found) return false;
        }
        if(ret && !frame(b,sp,0,ret)) return false;
        off=2;
    }
    return frame(b,sp,off,0x42be) &&
        theron_v1_native_stage_root_frame(b,sp,off+2u);
}
static const uint8_t draw_jp[]={0xad,0x68,0x47,0x85,0x00,0xad,0x69,0x47,0x85,0x01,0xad,0x46,0x47,0x85,0x10,0xad,0x47,0x47,0x85,0x11,0xad,0x48,0x47,0x8d,0x4a,0x47,0xad,0x49,0x47,0x8d,0x4b,0x47,0xad,0x4c,0x47,0x4a,0x85,0x04,0x8d,0x4f,0x47,0xad,0x50,0x47,0x8d,0x51,0x47,0x9c,0x96,0x48,0x44,0xc1};
static const uint8_t draw_sub_jp[]={0xc2,0xb1,0x00,0x85,0xf9,0xc8,0xb1,0x00,0x85,0xf8,0x60};
static const uint16_t draw_pc_jp[]={0x479d,0x47a0,0x47a2,0x47a5,0x47a7,0x47aa,0x47ac,0x47af,0x47b1,0x47b4,0x47b7,0x47ba,0x47bd,0x47c0,0x47c1,0x47c3,0x47c6,0x47c9,0x47cc,0x47cf};
static const uint16_t draw_sub_pc_jp[]={0x4792,0x4793,0x4795,0x4797,0x4798,0x479a,0x479c};
static const uint8_t draw_us[]={0xad,0x68,0x47,0x85,0x00,0xad,0x69,0x47,0x85,0x01,0xad,0x46,0x47,0x85,0x10,0xad,0x47,0x47,0x85,0x11,0xad,0x48,0x47,0x8d,0x4a,0x47,0xad,0x49,0x47,0x8d,0x4b,0x47,0xad,0x4c,0x47,0x85,0x04,0x8d,0x4f,0x47,0xad,0x50,0x47,0x8d,0x51,0x47,0x9c,0x72,0x48,0x44,0xc8};
static const uint8_t draw_sub_us[]={0xb2,0x00,0x85,0xf8,0x60};
static const uint16_t draw_pc_us[]={0x479e,0x47a1,0x47a3,0x47a6,0x47a8,0x47ab,0x47ad,0x47b0,0x47b2,0x47b5,0x47b8,0x47bb,0x47be,0x47c1,0x47c3,0x47c6,0x47c9,0x47cc,0x47cf};
static const uint16_t draw_sub_pc_us[]={0x4799,0x479b,0x479d};

static bool draw_pc(uint16_t pc,bool jp,bool *sub)
{
    const uint16_t *main_pc=jp ? draw_pc_jp : draw_pc_us;
    const uint16_t *sub_pc=jp ? draw_sub_pc_jp : draw_sub_pc_us;
    unsigned nm=jp ? sizeof draw_pc_jp/sizeof *main_pc : sizeof draw_pc_us/sizeof *main_pc;
    unsigned ns=jp ? sizeof draw_sub_pc_jp/sizeof *sub_pc : sizeof draw_sub_pc_us/sizeof *sub_pc;
    for(unsigned i=0;i<nm;i++) if(pc==main_pc[i]) { *sub=false;return true; }
    for(unsigned i=0;i<ns;i++) if(pc==sub_pc[i]) { *sub=true;return true; }
    return false;
}
static bool draw_owns(TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *cpu,bool jp)
{
    bool sub;
    if(!draw_pc(cpu->pc,jp,&sub)) return false;
    unsigned off=sub ? 2u : 0u;
    bool caller=frame(b,cpu->sp,off+2u,0x45e7) ||
        frame(b,cpu->sp,off+2u,0x45ef) || frame(b,cpu->sp,off+2u,0x45f7);
    return (!sub || frame(b,cpu->sp,0,0x47d0)) &&
        frame(b,cpu->sp,off,0x4672) && caller &&
        frame(b,cpu->sp,off+4u,0x42be) &&
        theron_v1_native_stage_root_frame(b,cpu->sp,off+6u);
}
static bool message_bytes(TheronV1SceneColdMappedBus *,uint16_t,const uint8_t *,unsigned);
static bool draw_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,
    unsigned *cycles,bool jp)
{
    const uint8_t *main=jp ? draw_jp : draw_us;
    const uint8_t *helper=jp ? draw_sub_jp : draw_sub_us;
    unsigned mlen=jp ? sizeof draw_jp : sizeof draw_us;
    unsigned hlen=jp ? sizeof draw_sub_jp : sizeof draw_sub_us;
    uint16_t start=jp ? 0x479d : 0x479e, hstart=jp ? 0x4792 : 0x4799;
    if(!message_bytes(b,start,main,mlen) || !message_bytes(b,hstart,helper,hlen))
        return false;
    TheronV1ColdCpu c=*cpu;
    uint8_t op=c.pc>=start ? main[c.pc-start] : helper[c.pc-hstart];
    const uint8_t *ins=c.pc>=start ? main+(c.pc-start) : helper+(c.pc-hstart);
    unsigned n=0;
    uint8_t lo,hi;
    switch(op) {
    case 0xad:
        if(!rd(b,(uint16_t)(ins[1]|((uint16_t)ins[2]<<8)),&c.a)) return false;
        select_nz(&c,c.a);c.pc+=3;n=5;break;
    case 0x85:
        if(!wr(b,(uint16_t)(0x2000u|ins[1]),c.a)) return false;
        c.pc+=2;n=4;break;
    case 0x8d: case 0x9c:
        if(!wr(b,(uint16_t)(ins[1]|((uint16_t)ins[2]<<8)),op==0x9c ? 0 : c.a))
            return false;
        c.pc+=3;n=5;break;
    case 0x4a:
        c.p=(uint8_t)((c.p&~1u)|(c.a&1u));c.a>>=1;select_nz(&c,c.a);
        ++c.pc;n=2;break;
    case 0xc2: c.y=0;++c.pc;n=2;break;
    case 0xc8: ++c.y;select_nz(&c,c.y);++c.pc;n=2;break;
    case 0xb1: case 0xb2:
        if(!rd(b,(uint16_t)(0x2000u|ins[1]),&lo) ||
           !rd(b,(uint16_t)(0x2000u|(uint8_t)(ins[1]+1u)),&hi) ||
           !rd(b,(uint16_t)((lo|((uint16_t)hi<<8))+(op==0xb1 ? c.y : 0)),&c.a))
            return false;
        select_nz(&c,c.a);c.pc+=2;n=7;break;
    case 0x44:
        if(!select_push(b,&c,0x47) || !select_push(b,&c,0xd0)) return false;
        c.pc=hstart;n=8;break;
    case 0x60:
        if(!select_pop(b,&c,&lo) || !select_pop(b,&c,&hi) ||
           (uint16_t)(lo|((uint16_t)hi<<8))!=0x47d0) return false;
        c.pc=0x47d1;n=7;break;
    default: return false;
    }
    *cpu=c;*cycles=n;return true;
}
static const uint8_t check_caller_jp[]={0x20,0x59,0x48,0x90,0xf9,0x20,0x3d,0x48,0xd0,0x01,0x60};
static const uint16_t check_caller_pc_jp[]={0x47d1,0x47d4,0x47d6,0x47d9,0x47db};
static const uint8_t check_first_jp[]={0xa5,0xf8,0xc9,0x4f,0xd0,0x0d,0xa5,0xf9,0xc9,0x81,0xd0,0x07,0x20,0x5d,0x49,0x44,0xc7,0x18,0x60,0x38,0x60};
static const uint16_t check_first_pc_jp[]={0x4859,0x485b,0x485d,0x485f,0x4861,0x4863,0x4865,0x4868,0x486a,0x486b,0x486c,0x486d};
static const uint8_t check_second_jp[]={0xa5,0xf8,0xd0,0x02,0xa5,0xf9,0x60};
static const uint16_t check_second_pc_jp[]={0x483d,0x483f,0x4841,0x4843};
static const uint8_t check_caller_us[]={0x20,0x47,0x48,0x90,0xf9,0x20,0x35,0x48,0xd0,0x01,0x60};
static const uint16_t check_caller_pc_us[]={0x47d1,0x47d4,0x47d6,0x47d9,0x47db};
static const uint8_t check_first_us[]={0xa5,0xf8,0xc9,0x04,0xd0,0x07,0x20,0x35,0x49,0x44,0xdc,0x18,0x60,0x38,0x60};
static const uint16_t check_first_pc_us[]={0x4847,0x4849,0x484b,0x484d,0x4850,0x4852,0x4853,0x4854,0x4855};
static const uint8_t check_second_us[]={0xa5,0xf8,0x60};
static const uint16_t check_second_pc_us[]={0x4835,0x4837};

static const uint8_t check_caller2_jp[]={0x20,0x44,0x48,0x90,0xee};
static const uint16_t check_caller2_pc_jp[]={0x47dc,0x47df};
static const uint8_t check_first2_jp[]={0xa5,0xf8,0xc9,0x8f,0xd0,0x0d,0xa5,0xf9,0xc9,0x81,0xd0,0x07,0x20,0xb3,0x48,0x44,0xdc,0x18,0x60,0x38,0x60};
static const uint16_t check_first2_pc_jp[]={0x4844,0x4846,0x4848,0x484a,0x484c,0x484e,0x4850,0x4853,0x4855,0x4856,0x4857,0x4858};
static const uint8_t check_caller2_us[]={0x20,0x38,0x48,0x90,0xee};
static const uint16_t check_caller2_pc_us[]={0x47dc,0x47df};
static const uint8_t check_first2_us[]={0xa5,0xf8,0xc9,0x01,0xd0,0x07,0x20,0x8f,0x48,0x44,0xeb,0x18,0x60,0x38,0x60};
static const uint16_t check_first2_pc_us[]={0x4838,0x483a,0x483c,0x483e,0x4841,0x4843,0x4844,0x4845,0x4846};
static const uint8_t check_caller3_jp[]={0x20,0x6e,0x48,0x90,0xe9};
static const uint16_t check_caller3_pc_jp[]={0x47e1,0x47e4};
static const uint8_t check_first3_jp[]={0xa5,0xf8,0xc9,0x4e,0xd0,0xf8,0xa5,0xf9,0xc9,0x81,0xd0,0xf2,0x9c,0x96,0x48,0x44,0xb2,0x18,0x60};
static const uint16_t check_first3_pc_jp[]={0x486e,0x4870,0x4872,0x4874,0x4876,0x4878,0x487a,0x487d,0x487f,0x4880};
static const uint8_t check_advance_jp[]={0x18,0xa5,0x00,0x69,0x02,0x85,0x00,0x90,0x02,0xe6,0x01,0x60};
static const uint16_t check_advance_pc_jp[]={0x4831,0x4832,0x4834,0x4836,0x4838,0x483a,0x483c};
static const uint8_t check_caller3_us[]={0x20,0x56,0x48,0x90,0xe9};
static const uint16_t check_caller3_pc_us[]={0x47e1,0x47e4};
static const uint8_t check_first3_us[]={0xa5,0xf8,0xc9,0x02,0xd0,0xf8,0x9c,0x72,0x48,0x44,0xcd,0x18,0x60};
static const uint16_t check_first3_pc_us[]={0x4856,0x4858,0x485a,0x485c,0x485f,0x4861,0x4862};
static const uint8_t check_advance_us[]={0xe6,0x00,0xd0,0x02,0xe6,0x01,0x60};
static const uint16_t check_advance_pc_us[]={0x482e,0x4830,0x4832,0x4834};
static const uint8_t check_caller4_jp[]={0x20,0x81,0x48,0x90,0xe4};
static const uint16_t check_caller4_pc_jp[]={0x47e6,0x47e9};
static const uint8_t check_first4_jp[]={0xa5,0xf8,0xc9,0x50,0xd0,0xe5,0xa5,0xf9,0xc9,0x81,0xd0,0xdf,0xa9,0xff,0x8d,0x96,0x48,0x44,0x9d,0x18,0x60};
static const uint16_t check_first4_pc_jp[]={0x4881,0x4883,0x4885,0x4887,0x4889,0x488b,0x488d,0x488f,0x4892,0x4894,0x4895};
static const uint8_t check_status_jp[]={0xad,0x96,0x48,0xf0,0x10,0xad,0x57,0x47,0x48,0xa9,0x0a,0x8d,0x57,0x47};
static const uint16_t check_status_pc_jp[]={0x47eb,0x47ee,0x47f0,0x47f3,0x47f4,0x47f6};
static const uint8_t check_caller4_us[]={0x20,0x63,0x48,0x90,0xe4};
static const uint16_t check_caller4_pc_us[]={0x47e6,0x47e9};
static const uint8_t check_first4_us[]={0xa5,0xf8,0xc9,0x03,0xd0,0xeb,0xa9,0xff,0x8d,0x72,0x48,0x44,0xbe,0x18,0x60};
static const uint16_t check_first4_pc_us[]={0x4863,0x4865,0x4867,0x4869,0x486b,0x486e,0x4870,0x4871};
static const uint8_t check_status_us[]={0xad,0x72,0x48,0xf0,0x10,0xad,0x57,0x47,0x48,0xa9,0x0a,0x8d,0x57,0x47};
static const uint16_t check_status_pc_us[]={0x47eb,0x47ee,0x47f0,0x47f3,0x47f4,0x47f6};
static const uint8_t check_finish_jp[]={0x20,0x83,0x47,0x68,0x8d,0x57,0x47,0x20,0x97,0x48};
static const uint16_t check_finish_pc_jp[]={0x47f9,0x47fc,0x47fd,0x4800};
static const uint8_t check_delay_jp[]={0xda,0x5a,0xae,0x57,0x47,0xc2,0x88,0xd0,0xfd,0xca,0xd0,0xf9,0x7a,0xfa,0x60};
static const uint16_t check_delay_pc_jp[]={0x4783,0x4784,0x4785,0x4788,0x4789,0x478a,0x478c,0x478d,0x478f,0x4790,0x4791};
static const uint8_t check_point_jp[]={0xa5,0x00,0x48,0xa5,0x01,0x48,0xa5,0x04,0x48,0xa5,0x05,0x48,0x20,0x9b,0x49,0x68,0x85,0x05,0x68,0x85,0x04,0x68,0x85,0x01,0x68,0x85,0x00,0x60};
static const uint16_t check_point_pc_jp[]={0x4897,0x4899,0x489a,0x489c,0x489d,0x489f,0x48a0,0x48a2,0x48a3,0x48a6,0x48a7,0x48a9,0x48aa,0x48ac,0x48ad,0x48af,0x48b0,0x48b2};
static const uint8_t check_finish_us[]={0x20,0x83,0x47,0x68,0x8d,0x57,0x47,0x20,0x73,0x48};
static const uint16_t check_finish_pc_us[]={0x47f9,0x47fc,0x47fd,0x4800};
static const uint8_t check_delay_us[]={0x48,0xda,0x5a,0xa9,0x01,0xae,0x57,0x47,0xc2,0x88,0xd0,0xfd,0xca,0xd0,0xf9,0x3a,0xd0,0xf6,0x7a,0xfa,0x68,0x60};
static const uint16_t check_delay_pc_us[]={0x4783,0x4784,0x4785,0x4786,0x4788,0x478b,0x478c,0x478d,0x478f,0x4790,0x4792,0x4793,0x4795,0x4796,0x4797,0x4798};
static const uint8_t check_point_us[]={0xa5,0x00,0x48,0xa5,0x01,0x48,0xa5,0x04,0x48,0xa5,0x05,0x48,0x20,0x73,0x49,0x68,0x85,0x05,0x68,0x85,0x04,0x68,0x85,0x01,0x68,0x85,0x00,0x60};
static const uint16_t check_point_pc_us[]={0x4873,0x4875,0x4876,0x4878,0x4879,0x487b,0x487c,0x487e,0x487f,0x4882,0x4883,0x4885,0x4886,0x4888,0x4889,0x488b,0x488c,0x488e};
static const uint8_t check_pre_jp[]={0xad,0x6d,0x47,0xc9,0x7f,0x90,0x07,0xd0,0x05,0xad,0x6c,0x47,0xc9,0xc1,0xb0,0x2a,0xad,0x6c,0x47,0x48,0xad,0x6d,0x47,0x48,0xad,0x4e,0x47,0x85,0xff,0x44,0x5a};
static const uint16_t check_pre_pc_jp[]={0x499b,0x499e,0x49a0,0x49a2,0x49a4,0x49a7,0x49a9,0x49ab,0x49ae,0x49af,0x49b2,0x49b3,0x49b6,0x49b8,0x49d5};
static const uint8_t check_pre_us[]={0xad,0x6d,0x47,0xc9,0x7f,0x90,0x07,0xd0,0x05,0xad,0x6c,0x47,0xc9,0xc1,0xb0,0x1c,0xad,0x6c,0x47,0x48,0xad,0x6d,0x47,0x48,0xad,0x4e,0x47,0x85,0xff,0x44,0x3f};
static const uint16_t check_pre_pc_us[]={0x4973,0x4976,0x4978,0x497a,0x497c,0x497f,0x4981,0x4983,0x4986,0x4987,0x498a,0x498b,0x498e,0x4990,0x499f};
static const uint8_t check_clear_jp[]={0xad,0x6a,0x47,0x85,0xfa,0xad,0x6b,0x47,0x85,0xfb,0xa5,0xff,0xf0,0x15,0xa2,0x04,0xc2,0x62,0x91,0xfa,0xc8,0xca,0xd0,0xfa,0x18,0xa5,0xfa,0x69,0x04,0x85,0xfa,0x90,0x02,0xe6,0xfb};
static const uint16_t check_clear_pc_jp[]={0x4a14,0x4a17,0x4a19,0x4a1c,0x4a1e,0x4a20,0x4a22,0x4a24,0x4a25,0x4a26,0x4a28,0x4a29,0x4a2a,0x4a2c,0x4a2d,0x4a2f,0x4a31,0x4a33,0x4a35};
static const uint8_t check_clear_us[]={0xad,0x6a,0x47,0x85,0xfa,0xad,0x6b,0x47,0x85,0xfb};
static const uint16_t check_clear_pc_us[]={0x49d1,0x49d4,0x49d6,0x49d9};
static const uint8_t check_tile_us[]={0xda,0x5a,0xa5,0xf8,0x64,0xf8,0x64,0xf9,0x38,0xe9,0x20,0x0a,0x26,0xf9,0x0a,0x26,0xf9,0x0a,0x26,0xf9,0x18,0x69,0xa9,0x85,0xf8,0xa5,0xf9,0x69,0x4d,0x85,0xf9,0xa0,0x07,0xa2,0x0e,0xb1,0xf8,0x02,0x91,0xfa,0x02,0xca,0xca,0x88,0x10,0xf5,0x7a,0xfa,0x60};
static const uint16_t check_tile_pc_us[]={0x4bae,0x4baf,0x4bb0,0x4bb2,0x4bb4,0x4bb6,0x4bb7,0x4bb9,0x4bba,0x4bbc,0x4bbd,0x4bbf,0x4bc0,0x4bc2,0x4bc3,0x4bc5,0x4bc7,0x4bc9,0x4bcb,0x4bcd,0x4bcf,0x4bd1,0x4bd3,0x4bd4,0x4bd6,0x4bd7,0x4bd8,0x4bd9,0x4bda,0x4bdc,0x4bdd,0x4bde};
static bool check_contains(uint16_t pc,const uint16_t *list,unsigned n)
{
    for(unsigned i=0;i<n;i++) if(pc==list[i]) return true;
    return false;
}
static bool check_frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off)
{
    bool caller=frame(b,sp,off+2u,0x45e7) || frame(b,sp,off+2u,0x45ef) ||
        frame(b,sp,off+2u,0x45f7);
    return frame(b,sp,off,0x4672) && caller && frame(b,sp,off+4u,0x42be) &&
        theron_v1_native_stage_root_frame(b,sp,off+6u);
}
/* 0 is the drawing caller, 1 the character check, 2 the terminator check. */
static int check_kind(uint16_t pc,bool jp)
{
#define CHECK_IN(name) (jp ? check_contains(pc,check_##name##_pc_jp, sizeof check_##name##_pc_jp/sizeof(uint16_t)) : check_contains(pc,check_##name##_pc_us,sizeof check_##name##_pc_us/sizeof(uint16_t)))
    if(CHECK_IN(caller)) return 0;
    if(CHECK_IN(first)) return 1;
    if(CHECK_IN(second)) return 2;
    if(CHECK_IN(caller2)) return 3;
    if(CHECK_IN(first2)) return 4;
    if(CHECK_IN(caller3)) return 5;
    if(CHECK_IN(first3)) return 6;
    if(CHECK_IN(advance)) return 7;
    if(CHECK_IN(caller4)) return 8;
    if(CHECK_IN(first4)) return 9;
    if(CHECK_IN(status)) return 10;
    if(CHECK_IN(finish)) return 11;
    if(CHECK_IN(delay)) return 12;
    if(CHECK_IN(point)) return 13;
    if(CHECK_IN(pre)) return 14;
    if(CHECK_IN(clear)) return 15;
    if(!jp && check_contains(pc,check_tile_pc_us,sizeof check_tile_pc_us/sizeof(uint16_t))) return 16;
    if(jp && (pc==0xe060 || pc==0xf124)) return 17;
    if(pc==(jp ? 0x4a37 : 0x49db)) return 18;
#undef CHECK_IN
    return -1;
}
static bool check_owns(TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,bool jp)
{
    int kind=check_kind(c->pc,jp);
    if(kind==7)
        return ((frame(b,c->sp,0,jp ? 0x487e : 0x4860) &&
                 frame(b,c->sp,2,0x47e3)) ||
                (frame(b,c->sp,0,jp ? 0x4893 : 0x486f) &&
                 frame(b,c->sp,2,0x47e8))) && check_frame(b,c->sp,4);
    if(kind==10)
        return check_frame(b,c->sp,c->pc>=0x47f4 ? 1u : 0u);
    if(kind==11)
        return check_frame(b,c->sp,c->pc==0x47f9 || c->pc==0x47fc ? 1u : 0u);
    if(kind==12) {
        unsigned depth;
        if(jp) depth=c->pc==0x4783 || c->pc==0x4791 ? 0u :
            c->pc==0x4784 || c->pc==0x4790 ? 1u : 2u;
        else depth=c->pc==0x4783 || c->pc==0x4798 ? 0u :
            c->pc==0x4784 || c->pc==0x4797 ? 1u :
            c->pc==0x4785 || c->pc==0x4796 ? 2u : 3u;
        return frame(b,c->sp,depth,0x47fb) && check_frame(b,c->sp,depth+3u);
    }
    if(kind==13) {
        unsigned off=(unsigned)(c->pc-(jp ? 0x4897 : 0x4873));
        unsigned depth=off<=2 ? 0u : off<=5 ? 1u : off<=8 ? 2u :
            off<=11 ? 3u : off<=15 ? 4u : off<=18 ? 3u :
            off<=21 ? 2u : off<=24 ? 1u : 0u;
        return frame(b,c->sp,depth,0x4802) && check_frame(b,c->sp,depth+2u);
    }
    if(kind==16) {
        unsigned off=(unsigned)(c->pc-0x4bae);
        unsigned depth=off==0 || off==48 ? 0u : off==1 || off==47 ? 1u : 2u;
        return frame(b,c->sp,depth,0x49dd) &&
            frame(b,c->sp,depth+2u,0x4991) &&
            frame(b,c->sp,depth+6u,0x4881) &&
            frame(b,c->sp,depth+12u,0x4802) && check_frame(b,c->sp,depth+14u);
    }
    if(kind==17)
        return frame(b,c->sp,0,0x4a39) && frame(b,c->sp,2,0x49b9) &&
            frame(b,c->sp,6,0x48a5) && frame(b,c->sp,12,0x4802) &&
            check_frame(b,c->sp,14);
    if(kind==15 || kind==18)
        return frame(b,c->sp,0,jp ? 0x49b9 : 0x4991) &&
            frame(b,c->sp,4,jp ? 0x48a5 : 0x4881) &&
            frame(b,c->sp,10,0x4802) && check_frame(b,c->sp,12);
    if(kind==14) {
        uint16_t base=jp ? 0x499b : 0x4973;
        unsigned off=c->pc>=base && c->pc<base+31u ? c->pc-base : 0u;
        unsigned depth=off<=19 ? 0u : off<=23 ? 1u : 2u;
        return frame(b,c->sp,depth,jp ? 0x48a5 : 0x4881) &&
            frame(b,c->sp,depth+6u,0x4802) && check_frame(b,c->sp,depth+8u);
    }
    return kind>=0 &&
        (kind==0 || kind==3 || kind==5 || kind==8 ||
         (kind==1 ? (frame(b,c->sp,0,0x47d3) ||
              ((c->pc==(jp ? 0x486c : 0x4854) || c->pc==(jp ? 0x486d : 0x4855)) &&
               (frame(b,c->sp,0,0x47e3) || frame(b,c->sp,0,0x47e8)))) :
          frame(b,c->sp,0,kind==2 ? 0x47d8 : kind==4 ? 0x47de :
                kind==6 ? 0x47e3 : 0x47e8))) &&
        check_frame(b,c->sp,(kind==0 || kind==3 || kind==5 || kind==8) ? 0u : 2u);
}
static bool check_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,
    unsigned *cycles,bool jp)
{
    int kind=check_kind(cpu->pc,jp);
    if(kind==17) {
        const uint8_t *rom=b->storage.system_rom;
        if(rom && (rom[0x60]!=0x4c || rom[0x61]!=0x24 || rom[0x62]!=0xf1 ||
            rom[0x1124]!=0x20 || rom[0x1125]!=0xe3 || rom[0x1126]!=0xf1)) return false;
        TheronV1ColdCpu c=*cpu;
        if(c.pc==0xe060) { c.pc=0xf124;*cycles=4; }
        else {
            if(!select_push(b,&c,0xf1) || !select_push(b,&c,0x26)) return false;
            c.pc=0xf1e3;*cycles=7;
        }
        *cpu=c;return true;
    }
    if(kind==14 && cpu->pc==(jp ? 0x49d5 : 0x499f)) {
        uint8_t op,lo,hi;
        TheronV1ColdCpu c=*cpu;
        if(!rd(b,c.pc,&op) || op!=0x60 || !select_pop(b,&c,&lo) ||
           !select_pop(b,&c,&hi)) return false;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u);
        *cpu=c;*cycles=7;return true;
    }
    const uint8_t *code;
    uint16_t base;
    unsigned len;
    switch(kind) {
    case 0: code=jp ? check_caller_jp : check_caller_us; base=0x47d1;
        len=jp ? sizeof check_caller_jp : sizeof check_caller_us;break;
    case 1: code=jp ? check_first_jp : check_first_us; base=jp ? 0x4859 : 0x4847;
        len=jp ? sizeof check_first_jp : sizeof check_first_us;break;
    case 2: code=jp ? check_second_jp : check_second_us; base=jp ? 0x483d : 0x4835;
        len=jp ? sizeof check_second_jp : sizeof check_second_us;break;
    case 3: code=jp ? check_caller2_jp : check_caller2_us; base=0x47dc;
        len=jp ? sizeof check_caller2_jp : sizeof check_caller2_us;break;
    case 4: code=jp ? check_first2_jp : check_first2_us; base=jp ? 0x4844 : 0x4838;
        len=jp ? sizeof check_first2_jp : sizeof check_first2_us;break;
    case 5: code=jp ? check_caller3_jp : check_caller3_us; base=0x47e1;
        len=jp ? sizeof check_caller3_jp : sizeof check_caller3_us;break;
    case 6: code=jp ? check_first3_jp : check_first3_us; base=jp ? 0x486e : 0x4856;
        len=jp ? sizeof check_first3_jp : sizeof check_first3_us;break;
    case 7: code=jp ? check_advance_jp : check_advance_us; base=jp ? 0x4831 : 0x482e;
        len=jp ? sizeof check_advance_jp : sizeof check_advance_us;break;
    case 8: code=jp ? check_caller4_jp : check_caller4_us; base=0x47e6;
        len=jp ? sizeof check_caller4_jp : sizeof check_caller4_us;break;
    case 9: code=jp ? check_first4_jp : check_first4_us; base=jp ? 0x4881 : 0x4863;
        len=jp ? sizeof check_first4_jp : sizeof check_first4_us;break;
    case 10: code=jp ? check_status_jp : check_status_us; base=0x47eb;
        len=jp ? sizeof check_status_jp : sizeof check_status_us;break;
    case 11: code=jp ? check_finish_jp : check_finish_us; base=0x47f9;
        len=jp ? sizeof check_finish_jp : sizeof check_finish_us;break;
    case 12: code=jp ? check_delay_jp : check_delay_us; base=0x4783;
        len=jp ? sizeof check_delay_jp : sizeof check_delay_us;break;
    case 13: code=jp ? check_point_jp : check_point_us; base=jp ? 0x4897 : 0x4873;
        len=jp ? sizeof check_point_jp : sizeof check_point_us;break;
    case 14: code=jp ? check_pre_jp : check_pre_us; base=jp ? 0x499b : 0x4973;
        len=jp ? sizeof check_pre_jp : sizeof check_pre_us;break;
    case 15: code=jp ? check_clear_jp : check_clear_us; base=jp ? 0x4a14 : 0x49d1;
        len=jp ? sizeof check_clear_jp : sizeof check_clear_us;break;
    case 16: code=check_tile_us; base=0x4bae;len=sizeof check_tile_us;break;
    case 18: {
        static const uint8_t call_jp[]={0x20,0x60,0xe0},call_us[]={0x20,0xae,0x4b};
        code=jp ? call_jp : call_us; base=jp ? 0x4a37 : 0x49db;len=3;break;
    }
    default: return false;
    }
    if(kind<0 || !message_bytes(b,base,code,len)) return false;
    TheronV1ColdCpu c=*cpu;
    const uint8_t *ins=code+(c.pc-base);
    uint8_t lo,hi;
    unsigned n=0;
    switch(ins[0]) {
    case 0xa5:
        if(!rd(b,(uint16_t)(0x2000u|ins[1]),&c.a)) return false;
        select_nz(&c,c.a);c.pc+=2;n=4;break;
    case 0xc9: {
        uint8_t v=(uint8_t)(c.a-ins[1]);
        c.p=(uint8_t)((c.p&~1u)|(c.a>=ins[1] ? 1u : 0u));
        select_nz(&c,v);c.pc+=2;n=2;break;
    }
    case 0xd0: case 0x90: case 0xf0: case 0xb0: {
        bool take=ins[0]==0xd0 ? !(c.p&2u) : ins[0]==0xf0 ? !!(c.p&2u) :
            ins[0]==0xb0 ? !!(c.p&1u) : !(c.p&1u);
        c.pc=(uint16_t)(c.pc+2u+(take ? (int8_t)ins[1] : 0));
        n=take ? 4 : 2;break;
    }
    case 0x20: case 0x44: {
        uint16_t ret=(uint16_t)(c.pc+(ins[0]==0x20 ? 2u : 1u));
        if(!select_push(b,&c,(uint8_t)(ret>>8)) || !select_push(b,&c,(uint8_t)ret))
            return false;
        c.pc=ins[0]==0x20 ? (uint16_t)(ins[1]|((uint16_t)ins[2]<<8)) :
            (uint16_t)(ret+1u+(int8_t)ins[1]);
        n=ins[0]==0x20 ? 7 : 8;break;
    }
    case 0xad:
        if(!rd(b,(uint16_t)(ins[1]|((uint16_t)ins[2]<<8)),&c.a)) return false;
        select_nz(&c,c.a);c.pc+=3;n=5;break;
    case 0xa9:
        c.a=ins[1];select_nz(&c,c.a);c.pc+=2;n=2;break;
    case 0x48: case 0xda: case 0x5a:
        if(!select_push(b,&c,ins[0]==0x48 ? c.a : ins[0]==0xda ? c.x : c.y))
            return false;
        ++c.pc;n=3;break;
    case 0x68: case 0xfa: case 0x7a:
        if(!select_pop(b,&c,&lo)) return false;
        if(ins[0]==0x68) c.a=lo;
        else if(ins[0]==0xfa) c.x=lo;
        else c.y=lo;
        select_nz(&c,lo);++c.pc;n=4;break;
    case 0x64:
        if(!wr(b,(uint16_t)(0x2000u|ins[1]),0)) return false;
        c.pc+=2;n=4;break;
    case 0xe9: {
        uint8_t v=ins[1],old=c.a;
        unsigned sum=(unsigned)old+(uint8_t)~v+(c.p&1u);
        uint8_t r=(uint8_t)sum;
        c.p=(uint8_t)((c.p&~0x41u)|(sum>255u ? 1u : 0u)|
            (((old^v)&(old^r)&0x80u) ? 0x40u : 0u));
        c.a=r;select_nz(&c,r);c.pc+=2;n=2;break;
    }
    case 0x0a:
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7));c.a<<=1;
        select_nz(&c,c.a);++c.pc;n=2;break;
    case 0x26: {
        uint8_t v;
        if(!rd(b,(uint16_t)(0x2000u|ins[1]),&v)) return false;
        unsigned r=(unsigned)v*2u+(c.p&1u);
        c.p=(uint8_t)((c.p&~1u)|(r>255u ? 1u : 0u));v=(uint8_t)r;
        if(!wr(b,(uint16_t)(0x2000u|ins[1]),v)) return false;
        select_nz(&c,v);c.pc+=2;n=6;break;
    }
    case 0xa0: c.y=ins[1];select_nz(&c,c.y);c.pc+=2;n=2;break;
    case 0xb1: {
        uint8_t lo,hi;
        if(!rd(b,(uint16_t)(0x2000u|ins[1]),&lo) ||
           !rd(b,(uint16_t)(0x2000u|(uint8_t)(ins[1]+1u)),&hi) ||
           !rd(b,(uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a)) return false;
        select_nz(&c,c.a);c.pc+=2;n=7;break;
    }
    case 0x02: {
        uint8_t v=c.x;c.x=c.y;c.y=v;++c.pc;n=3;break;
    }
    case 0x10: {
        bool take=!(c.p&0x80u);
        c.pc=(uint16_t)(c.pc+2u+(take ? (int8_t)ins[1] : 0));
        n=take ? 4 : 2;break;
    }
    case 0xa2: c.x=ins[1];select_nz(&c,c.x);c.pc+=2;n=2;break;
    case 0x62: c.a=0;++c.pc;n=2;break;
    case 0x91: {
        uint8_t lo,hi;
        if(!rd(b,(uint16_t)(0x2000u|ins[1]),&lo) ||
           !rd(b,(uint16_t)(0x2000u|(uint8_t)(ins[1]+1u)),&hi) ||
           !wr(b,(uint16_t)((lo|((uint16_t)hi<<8))+c.y),c.a)) return false;
        c.pc+=2;n=7;break;
    }
    case 0xc8: ++c.y;select_nz(&c,c.y);++c.pc;n=2;break;
    case 0xae:
        if(!rd(b,(uint16_t)(ins[1]|((uint16_t)ins[2]<<8)),&c.x)) return false;
        select_nz(&c,c.x);c.pc+=3;n=5;break;
    case 0xc2: c.y=0;++c.pc;n=2;break;
    case 0x88: --c.y;select_nz(&c,c.y);++c.pc;n=2;break;
    case 0xca: --c.x;select_nz(&c,c.x);++c.pc;n=2;break;
    case 0x3a: --c.a;select_nz(&c,c.a);++c.pc;n=2;break;
    case 0x8d:
        if(!wr(b,(uint16_t)(ins[1]|((uint16_t)ins[2]<<8)),c.a)) return false;
        c.pc+=3;n=5;break;
    case 0x9c:
        if(!wr(b,(uint16_t)(ins[1]|((uint16_t)ins[2]<<8)),0)) return false;
        c.pc+=3;n=5;break;
    case 0x85:
        if(!wr(b,(uint16_t)(0x2000u|ins[1]),c.a)) return false;
        c.pc+=2;n=4;break;
    case 0xe6: {
        uint8_t v;
        if(!rd(b,(uint16_t)(0x2000u|ins[1]),&v)) return false;
        ++v;
        if(!wr(b,(uint16_t)(0x2000u|ins[1]),v)) return false;
        select_nz(&c,v);c.pc+=2;n=6;break;
    }
    case 0x69: {
        unsigned sum=(unsigned)c.a+ins[1]+(c.p&1u);
        uint8_t v=(uint8_t)sum;
        c.p=(uint8_t)((c.p&~0x41u)|(sum>255u ? 1u : 0u)|
            ((~(c.a^ins[1])&(c.a^v)&0x80u) ? 0x40u : 0u));
        c.a=v;select_nz(&c,v);c.pc+=2;n=2;break;
    }
    case 0x18: case 0x38:
        c.p=(uint8_t)((c.p&~1u)|(ins[0]==0x38 ? 1u : 0u));
        ++c.pc;n=2;break;
    case 0x60:
        if(!select_pop(b,&c,&lo) || !select_pop(b,&c,&hi)) return false;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u);n=7;break;
    default: return false;
    }
    *cpu=c;*cycles=n;return true;
}
bool theron_v1_startup_bram_message_owns(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *cpu)
{
    bool jp;
    return b && b->bound && cpu && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
        b->mpr[2]==0x80 && b->mpr[7]==0 && message_region(b,&jp) &&
        ((draw_owns(b,cpu,jp) || check_owns(b,cpu,jp)) ||
         ((message_main_pc(cpu->pc) || message_helper_pc(cpu->pc,jp)) &&
          message_nested_frame(b,cpu->sp,cpu->pc,jp)));
}
static bool message_bytes(TheronV1SceneColdMappedBus *b,uint16_t addr,
    const uint8_t *bytes,unsigned size)
{
    uint8_t v;
    for(unsigned i=0;i<size;i++)
        if (!rd(b,(uint16_t)(addr+i),&v) || v!=bytes[i]) return false;
    return true;
}
bool theron_v1_startup_bram_message_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t main_code[]={
        0x20,0xbc,0x4a,0xa9,3,0x20,0x19,0x46,0x20,0x5c,0x46,
        0xa9,4,0x20,0x19,0x46,0x20,0x5c,0x46,
        0xa9,5,0x20,0x19,0x46,0x20,0x5c,0x46,
        0x20,0xd2,0x4a,0x20,0xd2,0x4a};
    static const uint8_t save_code[]={
        0xad,0x5b,0x47,0x0a,0xaa,0xad,0x6c,0x47,0x9d,0x5c,0x47,
        0xe8,0xad,0x6d,0x47,0x9d,0x5c,0x47,0xee,0x5b,0x47,0x60};
    static const uint8_t descriptor[]={
        0x0a,0x0a,0xa8,0xa9,0x3c,0x85,0,0xa9,0x46,0x85,1,
        0xb1,0,0x8d,0x68,0x47,0xc8,0xb1,0,0x8d,0x69,0x47,
        0xc8,0xb1,0,0x8d,0x48,0x47,0xc8,0xb1,0,0x8d,0x49,0x47,0x60};
    static const uint8_t draw_code[]={
        0xa9,0x1e,0x8d,0x4c,0x47,0xa9,0x0f,0x8d,0x46,0x47,
        0xa9,0x0c,0x8d,0x47,0x47,0xa9,2,0x8d,0x50,0x47,0x20,0x9e,0x47,0x60};
    bool jp;
    if (!cpu || !cycles || (cpu->p&0x28u) ||
        !theron_v1_startup_bram_message_owns(b,cpu) || !message_region(b,&jp))
        return false;
    if(draw_owns(b,cpu,jp)) return draw_step(b,cpu,cycles,jp);
    if(check_owns(b,cpu,jp)) return check_step(b,cpu,cycles,jp);
    uint16_t base=jp ? 0x4b21 : 0x4abc;
    uint8_t main[sizeof main_code],draw[sizeof draw_code];
    for(unsigned i=0;i<sizeof main;i++) main[i]=main_code[i];
    for(unsigned i=0;i<sizeof draw;i++) draw[i]=draw_code[i];
    if(jp) {
        main[1]=0x21;main[2]=0x4b;
        main[28]=0x37;main[29]=0x4b;main[31]=0x37;main[32]=0x4b;
        draw[21]=0x9d;
    }
    if (!message_bytes(b,0x45dd,main,sizeof main) ||
        !message_bytes(b,base,save_code,sizeof save_code) ||
        !message_bytes(b,0x4619,descriptor,sizeof descriptor) ||
        !message_bytes(b,0x465c,draw,sizeof draw)) return false;
    TheronV1ColdCpu c=*cpu;
    uint16_t pc=c.pc;
    uint8_t lo,hi;
    unsigned n=0;
    if (pc==0x45dd || pc==0x45e2 || pc==0x45ea || pc==0x45f2 ||
        pc==0x45e5 || pc==0x45ed || pc==0x45f5 || pc==0x4670) {
        uint16_t target=pc==0x45dd ? base : pc==0x4670 ? (jp ? 0x479d : 0x479e) :
            (pc==0x45e2 || pc==0x45ea || pc==0x45f2) ? 0x4619 : 0x465c;
        uint16_t ret=(uint16_t)(pc+2u);
        if (!select_push(b,&c,(uint8_t)(ret>>8)) || !select_push(b,&c,(uint8_t)ret))
            return false;
        c.pc=target;n=7;
    } else if (pc==0x45e0 || pc==0x45e8 || pc==0x45f0) {
        c.a=pc==0x45e0 ? 3 : pc==0x45e8 ? 4 : 5;
        select_nz(&c,c.a);c.pc+=2;n=2;
    } else if (pc>=base && pc<=base+21u) {
        switch(pc-base) {
        case 0: if (!rd(b,0x475b,&c.a) || c.a>=8) return false;
            select_nz(&c,c.a);c.pc+=3;n=5;break;
        case 3: c.p=(uint8_t)((c.p&~1u)|(c.a>>7));c.a<<=1;
            select_nz(&c,c.a);++c.pc;n=2;break;
        case 4: c.x=c.a;select_nz(&c,c.x);++c.pc;n=2;break;
        case 5: case 12:
            if(!rd(b,pc-base==5 ? 0x476c : 0x476d,&c.a)) return false;
            select_nz(&c,c.a);c.pc+=3;n=5;break;
        case 8: case 15:
            if(!wr(b,(uint16_t)(0x475cu+c.x),c.a)) return false;
            c.pc+=3;n=5;break;
        case 11: ++c.x;select_nz(&c,c.x);++c.pc;n=2;break;
        case 18: if(!rd(b,0x475b,&c.a)) return false;
            /* INC does not modify A. */
            { uint8_t v=(uint8_t)(c.a+1u);
              if(!wr(b,0x475b,v)) return false;
              select_nz(&c,v); }
            c.a=cpu->a;c.pc+=3;n=7;break;
        case 21: goto ret;
        default: return false;
        }
    } else if (pc==0x4619 || pc==0x461a) {
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7));c.a<<=1;select_nz(&c,c.a);
        ++c.pc;n=2;
    } else if(pc==0x461b) { c.y=c.a;select_nz(&c,c.y);++c.pc;n=2; }
    else if(pc==0x461c || pc==0x4620 || pc==0x465c || pc==0x4661 ||
            pc==0x4666 || pc==0x466b) {
        c.a=pc==0x461c ? 0x3c : pc==0x4620 ? 0x46 : pc==0x465c ? 0x1e :
            pc==0x4661 ? 0x0f : pc==0x4666 ? 0x0c : 2;
        select_nz(&c,c.a);c.pc+=2;n=2;
    } else if(pc==0x461e || pc==0x4622) {
        if(!wr(b,pc==0x461e ? 0x2000 : 0x2001,c.a)) return false;
        c.pc+=2;n=4;
    } else if(pc==0x4624 || pc==0x462a || pc==0x4630 || pc==0x4636) {
        if(!rd(b,0x2000,&lo) || !rd(b,0x2001,&hi) ||
            !rd(b,(uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a)) return false;
        select_nz(&c,c.a);c.pc+=2;n=7;
    } else if(pc==0x4629 || pc==0x462f || pc==0x4635) {
        ++c.y;select_nz(&c,c.y);++c.pc;n=2;
    } else if(pc==0x4626 || pc==0x462c || pc==0x4632 || pc==0x4638 ||
        pc==0x465e || pc==0x4663 || pc==0x4668 || pc==0x466d) {
        uint16_t dest=pc==0x4626 ? 0x4768 : pc==0x462c ? 0x4769 :
            pc==0x4632 ? 0x4748 : pc==0x4638 ? 0x4749 :
            pc==0x465e ? 0x474c : pc==0x4663 ? 0x4746 :
            pc==0x4668 ? 0x4747 : 0x4750;
        if(!wr(b,dest,c.a)) return false;
        c.pc+=3;n=5;
    } else if(pc==0x463b || pc==0x4673) {
ret:
        if(!select_pop(b,&c,&lo) || !select_pop(b,&c,&hi)) return false;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u);n=7;
    } else return false;
    *cpu=c;*cycles=n;return true;
}
