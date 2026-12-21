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
static const uint8_t check_after_jp[]={0xc9,0x00,0xd0,0x50,0x44,0x13,0xa2,0x03,0x44,0x35};
static const uint16_t check_after_pc_jp[]={0x4a3a,0x4a3c,0x4a3e,0x4a40,0x4a42};
static const uint8_t check_setup_jp[]={0xad,0x6c,0x47,0x85,0x06,0xad,0x6d,0x47,0x85,0x07,0x18,0xad,0x6a,0x47,0x69,0x20,0x85,0x04,0x62,0x6d,0x6b,0x47,0x85,0x05,0xa9,0x10,0x85,0x15,0x1a,0x85,0x14,0x62,0x85,0x17,0x1a,0x85,0x16,0x60};
static const uint16_t check_setup_pc_jp[]={0x4a53,0x4a56,0x4a58,0x4a5b,0x4a5d,0x4a5e,0x4a61,0x4a63,0x4a65,0x4a66,0x4a69,0x4a6b,0x4a6d,0x4a6f,0x4a70,0x4a72,0x4a73,0x4a75,0x4a76,0x4a78};
static const uint8_t check_after_us[]={0x44,0x13,0xa2,0x03,0x44,0x35};
static const uint16_t check_after_pc_us[]={0x49de,0x49e0,0x49e2};
static const uint8_t check_setup_us[]={0xad,0x6c,0x47,0x85,0x06,0xad,0x6d,0x47,0x85,0x07,0x18,0xad,0x6a,0x47,0x69,0x20,0x85,0x04,0x62,0x6d,0x6b,0x47,0x85,0x05,0xa9,0x10,0x85,0x15,0x1a,0x85,0x14,0x62,0x85,0x17,0x1a,0x85,0x16,0x60};
static const uint16_t check_setup_pc_us[]={0x49f3,0x49f6,0x49f8,0x49fb,0x49fd,0x49fe,0x4a01,0x4a03,0x4a05,0x4a06,0x4a09,0x4a0b,0x4a0d,0x4a0f,0x4a10,0x4a12,0x4a13,0x4a15,0x4a16,0x4a18};
static const uint8_t check_save_caller_jp[]={0xce,0x51,0x47,0xd0,0x2,0x44,0x12,0xad,0x4f,0x47,0x85,0x4,0xee,0x49,0x47,0xee,0x49,0x47,0xad,0x4a,0x47,0x8d,0x48,0x47,0x60,0x20,0x37,0x4b,0x20,0x21,0x4b};
static const uint8_t check_save_caller_us[]={0xce,0x51,0x47,0xd0,0x2,0x44,0xf,0xad,0x4f,0x47,0x85,0x4,0xee,0x49,0x47,0xad,0x4a,0x47,0x8d,0x48,0x47,0x60,0x20,0xd2,0x4a,0x20,0xbc,0x4a};
static const uint8_t check_save_code[]={0xad,0x5b,0x47,0xa,0xaa,0xad,0x6c,0x47,0x9d,0x5c,0x47,0xe8,0xad,0x6d,0x47,0x9d,0x5c,0x47,0xee,0x5b,0x47,0x60,0xce,0x5b,0x47,0xad,0x5b,0x47,0xa,0xaa,0xbd,0x5c,0x47,0x8d,0x6c,0x47,0xe8,0xbd,0x5c,0x47,0x8d,0x6d,0x47,0x60};
static const uint8_t check_video_code[]={0x78,0x3,0x0,0xa5,0x6,0x8d,0x2,0x0,0xa5,0x7,0x8d,0x3,0x0,0x3,0x2,0xc2,0xa2,0x10,0x44,0x10,0x18,0xa5,0x6,0x69,0x10,0x85,0x6,0x90,0x2,0xe6,0x7,0x58,0x68,0x85,0x10,0x60,0xb1,0x4,0xc8,0x8d,0x2,0x0,0xb1,0x4,0xc8,0x8d,0x3,0x0,0xca,0xd0,0xf1,0x60};
static const uint8_t check_copy_prefix_jp[]={0xda,0xb5,0x14,0x18,0x6d,0x6a,0x47,0x85,0x0,0x62,0x6d,0x6b,0x47,0x85,0x1,0x44,0x28,0xfa,0xca,0x10,0xeb,0x60};
static const uint8_t check_copy_code[]={0xa5,0x11,0x48,0xa2,0x3,0xda,0xb5,0x14,0xa8,0x46,0x11,0x90,0x4,0xa9,0xff,0x80,0x1,0x62,0xa2,0x8,0x91,0x4,0xc8,0xc8,0xca,0xd0,0xf9,0xfa,0xca,0x10,0xe6,0x68,0x85,0x11,0x60,0xa5,0x10,0x48,0x44,0xd8,0xa2,0x3,0xda,0x46,0x10,0x90,0x6,0xa9,0xff,0x85,0xe,0x80,0x2,0x64,0xe,0xb5,0x14,0xaa,0xc2,0xa9,0x8,0x48,0xb1,0x0,0xc8,0xc8,0x2,0x46,0xe,0x90,0x6,0x11,0x4,0x91,0x4,0x80,0x6,0x49,0xff,0x31,0x4,0x91,0x4,0x2,0xe8,0xe8,0x68,0x3a,0xd0,0xe3,0xfa,0xca,0x10,0xcc};
static const uint8_t check_dispatch_us[]={0xb5,0x14,0x18,0x6d,0x6a,0x47,0x85,0x0,0x62,0x6d,0x6b,0x47,0x85,0x1,0x44,0x24,0x60};
static const uint16_t check_bios_pc[]={0xf1e3,0xf1e5,0xf1e6,0xf1e8,0xf1ea,0xf1ec,0xf1ee,0xf1f0,0xf1f2,0xf1f4,0xf1f6,0xf1f7,0xf1f9,0xf1fb,0xf1fd,0xf1fe,0xf200,0xf202,0xf204,0xf206,0xf208,0xf20a,0xf20b,0xf20d,0xf20f,0xf210,0xf212,0xf214,0xf215,0xf216,0xf218,0xf219,0xf21b,0xf21d,0xf21f,0xf221,0xf223,0xf225,0xf227,0xf229,0xf22b,0xf22d,0xf22f,0xf231,0xf233,0xf235,0xf237,0xf238,0xf23a,0xf23c,0xf23e,0xf240,0xf242,0xf244,0xf246,0xf248,0xf24a,0xf24b,0xf24d,0xf24f,0xf251,0xf253,0xf255,0xf257,0xf259,0xf25b,0xf25d,0xf25f,0xf261,0xf263,0xf265,0xf266,0xf268,0xf269,0xf26a,0xf26c,0xf26d,0xf26f,0xf270,0xf273,0xf275,0xf278,0xf27a,0xf27c,0xf27d};
static const uint16_t check_render_pc[]={0xf12c,0xf12e,0xf130,0xf132,0xf133,0xf135,0xf137,0xf139,0xf13c,0xf13e,0xf141,0xf143,0xf145,0xf147,0xf149,0xf14c,0xf14e,0xf151,0xf153,0xf155,0xf157,0xf159,0xf15b,0xf15e,0xf160,0xf161,0xf163,0xf165,0xf167,0xf169,0xf16b,0xf16d,0xf16e,0xf170,0xf172,0xf173,0xf175,0xf177,0xf179,0xf17b,0xf17d,0xf17f,0xf181,0xf183,0xf185,0xf186,0xf188,0xf18a,0xf18b,0xf18c,0xf18e,0xf190,0xf192,0xf194,0xf196,0xf197,0xf198,0xf19a,0xf19c,0xf19e,0xf1a0,0xf1a1,0xf1a3,0xf1a5,0xf1a7,0xf1aa,0xf1ac,0xf1ad,0xf1af,0xf1b1,0xf1b3,0xf1b4,0xf1b6,0xf1b9,0xf1ba,0xf1bc,0xf1be,0xf1bf,0xf1c1,0xf1c3,0xf1c5,0xf1c8,0xf1cb,0xf1ce,0xf1d0,0xf1d3,0xf1d5,0xf1d7,0xf1da,0xf1dc,0xf1df,0xf1e1,0xf1e2,0xf2cc,0xf2cd,0xf2cf,0xf2d0,0xf2d2,0xf2d4,0xf2d5,0xf2d6,0xf2d8,0xf2da,0xf2dc,0xf2dd,0xf2e0,0xf2e1,0xf2e3,0xf2e6,0xf2e7,0xf2e8,0xf2ea,0xf2ec,0xf2ef,0xf2f1,0xf2f3,0xf2f5,0xf2f7,0xf2f8,0xf2fa,0xf2fc,0xf2fd,0xf2ff,0xf300,0xf302,0xf304,0xf306,0xf308};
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
/* Both regions share the same two nested copy loops. */
static bool check_copy_pc(uint16_t pc,bool jp)
{
    static const uint8_t offsets[]={0x00,0x02,0x03,0x05,0x06,0x08,0x09,
      0x0b,0x0d,0x0f,0x11,0x12,0x14,0x16,0x17,0x18,0x19,0x1b,0x1c,
      0x1d,0x1f,0x20,0x22,0x23,0x25,0x26,0x28,0x2a,0x2b,0x2d,0x2f,
      0x31,0x33,0x35,0x37,0x39,0x3a,0x3b,0x3d,0x3e,0x40,0x41,0x42,
      0x43,0x45,0x47,0x49,0x4b,0x4d,0x4f,0x51,0x53,0x54,0x55,0x56,
      0x57,0x58,0x5a,0x5b,0x5c};
    unsigned off=(unsigned)(pc-(jp ? 0x4a8fu : 0x4a2au));
    if(off>=sizeof check_copy_code) return false;
    for(unsigned i=0;i<sizeof offsets;i++) if(off==offsets[i]) return true;
    return false;
}
static bool check_copy_base(TheronV1SceneColdMappedBus *b,uint8_t sp,
    unsigned off,bool jp)
{
    return frame(b,sp,off,jp ? 0x4a43 : 0x49e3) &&
        frame(b,sp,off+2u,jp ? 0x49b9 : 0x4991) &&
        frame(b,sp,off+6u,jp ? 0x48a5 : 0x4881) &&
        frame(b,sp,off+12u,0x4802) && check_frame(b,sp,off+14u);
}
static bool check_copy_outer(TheronV1SceneColdMappedBus *b,uint8_t sp,
    unsigned off,bool jp)
{
    return frame(b,sp,off,jp ? 0x4a89 : 0x4a28) &&
        check_copy_base(b,sp,off+(jp ? 3u : 2u),jp);
}
static bool check_video_pc(uint16_t pc,bool jp)
{
    static const uint8_t offsets[]={0,1,3,5,8,10,13,15,16,18,20,21,23,
        25,27,29,31,32,33,35,36,38,39,42,44,45,48,49,51};
    unsigned off=(unsigned)(pc-(jp ? 0x4aed : 0x4a88));
    if(off>=sizeof check_video_code) return false;
    for(unsigned i=0;i<sizeof offsets;i++) if(off==offsets[i]) return true;
    return false;
}
/* The save-list cursor can enter the same save/restore routines from
 * a nested character-check frame. */
static bool check_save_pc(uint16_t pc,bool jp)
{
    static const uint8_t jp_off[]={0,3,5,7,10,12,15,18,21,24,25,28};
    static const uint8_t us_off[]={0,3,5,7,10,12,15,18,21,22,25};
    static const uint8_t sub_off[]={0,3,4,5,8,11,12,15,18,21,
                                    22,25,28,29,30,33,36,37,40,43};
    uint16_t base=jp ? 0x48b3 : 0x488f;
    const uint8_t *off=jp ? jp_off : us_off;
    unsigned n=jp ? sizeof jp_off : sizeof us_off;
    if(pc>=base) for(unsigned i=0;i<n;i++) if(pc-base==off[i]) return true;
    base=jp ? 0x4b21 : 0x4abc;
    if(pc>=base) for(unsigned i=0;i<sizeof sub_off;i++)
        if(pc-base==sub_off[i]) return true;
    return false;
}
static bool check_save_parent(TheronV1SceneColdMappedBus *b,uint8_t sp,
    unsigned off,bool jp)
{
    if(frame(b,sp,off,jp ? 0x482d : 0x482a))
        return check_frame(b,sp,off+2u);
    return frame(b,sp,off,jp ? 0x4852 : 0x4840) &&
        frame(b,sp,off+2u,0x47de) && check_frame(b,sp,off+4u);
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
    if(jp && (pc==0xf127 || pc==0xf129 || pc==0xf12b || check_contains(pc,check_bios_pc,sizeof check_bios_pc/sizeof(uint16_t)))) return 19;
    if(CHECK_IN(after)) return 20;
    if(CHECK_IN(setup)) return 21;
    if(jp && (pc==0x4a79 || pc==0x4a7a || pc==0x4a7c || pc==0x4a7d ||
        pc==0x4a80 || pc==0x4a82 || pc==0x4a83 || pc==0x4a86 || pc==0x4a88 ||
        pc==0x4a8a || pc==0x4a8b || pc==0x4a8c || pc==0x4a8e)) return 24;
    if(check_copy_pc(pc,jp)) return 25;
    if(check_video_pc(pc,jp)) return 26;
    if(check_save_pc(pc,jp)) return 27;
    if(!jp && (pc==0x4a19 || pc==0x4a1b || pc==0x4a1c || pc==0x4a1f ||
        pc==0x4a21 || pc==0x4a22 || pc==0x4a25 || pc==0x4a27 || pc==0x4a29)) return 23;
    if(jp && check_contains(pc,check_render_pc,sizeof check_render_pc/sizeof(uint16_t))) return 22;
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
    if(kind==27) {
        uint16_t sub=jp ? 0x4b21 : 0x4abc;
        uint16_t caller=jp ? 0x48cc : 0x48a5;
        if(c->pc>=sub) {
            uint16_t ret=c->pc<sub+22u ? (jp ? 0x48d1 : 0x48aa) :
                                         (jp ? 0x48ce : 0x48a7);
            return frame(b,c->sp,0,ret) &&
                frame(b,c->sp,2,jp ? 0x48b9 : 0x4895) &&
                check_save_parent(b,c->sp,4,jp);
        }
        if(c->pc>=caller)
            return frame(b,c->sp,0,jp ? 0x48b9 : 0x4895) &&
                check_save_parent(b,c->sp,2,jp);
        return check_save_parent(b,c->sp,0,jp);
    }
    if(kind==26) {
        unsigned off=(unsigned)(c->pc-(jp ? 0x4aed : 0x4a88));
        if(off>=0x24u)
            return frame(b,c->sp,0,jp ? 0x4b00 : 0x4a9b) &&
                check_copy_outer(b,c->sp,3u,jp);
        return check_copy_outer(b,c->sp,off<=0x20u ? 1u : 0u,jp);
    }
    if(kind==24) {
        unsigned depth=c->pc==0x4a79 || c->pc>=0x4a8b ? 0u : 1u;
        return check_copy_base(b,c->sp,depth,true);
    }
    if(kind==25) {
        unsigned off=(unsigned)(c->pc-(jp ? 0x4a8fu : 0x4a2au));
        unsigned depth;
        if(off<0x23u) {
            depth=off<=2u || off>=0x20u ? 0u : off<=5u || off>=0x1cu ? 1u : 2u;
            return frame(b,c->sp,depth,jp ? 0x4ab6 : 0x4a51) &&
                check_copy_outer(b,c->sp,depth+3u,jp);
        }
        depth=off<=0x25u ? 0u : off<=0x2au ? 1u :
              off<=0x3du ? 2u : off<=0x56u ? 3u : off<=0x5au ? 2u : 1u;
        return check_copy_outer(b,c->sp,depth,jp);
    }
    if(kind==23)
        return frame(b,c->sp,0,0x49e3) && frame(b,c->sp,2,0x4991) &&
            frame(b,c->sp,6,0x4881) && frame(b,c->sp,12,0x4802) &&
            check_frame(b,c->sp,14);
    if(kind==22) {
        unsigned depth=0;
        if(c->pc>=0xf2cc && c->pc<=0xf308) {
            if(c->pc>=0xf300) {
                unsigned retlo,rethi;
                uint8_t lo,hi;
                if(!rd(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+1u)),&lo) ||
                   !rd(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+2u)),&hi)) return false;
                retlo=lo;rethi=hi;
                unsigned ret=retlo|(rethi<<8);
                if(ret!=0xf2d1 && ret!=0xf2d9 && ret!=0xf2eb && ret!=0xf2f2)
                    return false;
                depth=ret==0xf2d9 ? 3u : 2u;
            } else if(c->pc>=0xf2d6 && c->pc<=0xf2e0) depth=1u;
            if(!frame(b,c->sp,depth,0xf1c7)) return false;
            depth+=2u;
        }
        return frame(b,c->sp,depth,0x4a39) && frame(b,c->sp,depth+2u,0x49b9) &&
            frame(b,c->sp,depth+6u,0x48a5) && frame(b,c->sp,depth+12u,0x4802) &&
            check_frame(b,c->sp,depth+14u);
    }
    if(kind==19 && (c->pc==0xf127 || c->pc==0xf129 || c->pc==0xf12b))
        return frame(b,c->sp,0,0x4a39) && frame(b,c->sp,2,0x49b9) &&
            frame(b,c->sp,6,0x48a5) && frame(b,c->sp,12,0x4802) &&
            check_frame(b,c->sp,14);
    if(kind==19)
        return frame(b,c->sp,0,0xf126) && frame(b,c->sp,2,0x4a39) &&
            frame(b,c->sp,4,0x49b9) && frame(b,c->sp,8,0x48a5) &&
            frame(b,c->sp,14,0x4802) && check_frame(b,c->sp,16);
    if(kind==20)
        return frame(b,c->sp,0,jp ? 0x49b9 : 0x4991) &&
            frame(b,c->sp,4,jp ? 0x48a5 : 0x4881) &&
            frame(b,c->sp,10,0x4802) && check_frame(b,c->sp,12);
    if(kind==21)
        return frame(b,c->sp,0,jp ? 0x4a3f : 0x49df) &&
            frame(b,c->sp,2,jp ? 0x49b9 : 0x4991) &&
            frame(b,c->sp,6,jp ? 0x48a5 : 0x4881) &&
            frame(b,c->sp,12,0x4802) && check_frame(b,c->sp,14);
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

static void check_adc(TheronV1ColdCpu *c,uint8_t v)
{
    unsigned sum=(unsigned)c->a+v+(c->p&1u);
    uint8_t r=(uint8_t)sum;
    c->p=(uint8_t)((c->p&~0x41u)|(sum>255u ? 1u : 0u)|
        ((~(c->a^v)&(c->a^r)&0x80u) ? 0x40u : 0u));
    c->a=r;select_nz(c,r);
}
static uint32_t check_rom_hash(const uint8_t *p,unsigned n)
{
    uint32_t h=2166136261u;
    for(unsigned i=0;i<n;i++) h=(h^p[i])*16777619u;
    return h;
}
/* Execute only instruction boundaries of the authenticated System Card
 * font-coordinate conversion. Its table is read from the live ROM. */
static bool check_bios_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,
    unsigned *cycles)
{
    const uint8_t *rom=b->storage.system_rom;
    if(!rom || b->storage.rom_size<0x12deu ||
       check_rom_hash(rom+0x11e3,155)!=0x853a69b4u ||
       check_rom_hash(rom+0x127e,96)!=0xf5442b20u) return false;
    if(rom[0x1127]!=0x90 || rom[0x1128]!=0x03 ||
       rom[0x1129]!=0xa9 || rom[0x112a]!=0x01 || rom[0x112b]!=0x60) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned off=c.pc&0x1fffu,n=0;
    uint8_t op=rom[off],v=rom[off+1],lo,hi;
    switch(op) {
    case 0xa9: c.a=v;select_nz(&c,c.a);c.pc+=2;n=2;break;
    case 0xa5:
        if(!rd(b,(uint16_t)(0x2000u|v),&c.a)) return false;
        select_nz(&c,c.a);c.pc+=2;n=4;break;
    case 0x85:
        if(!wr(b,(uint16_t)(0x2000u|v),c.a)) return false;
        c.pc+=2;n=4;break;
    case 0xe6:
        if(!rd(b,(uint16_t)(0x2000u|v),&lo)) return false;
        ++lo;
        if(!wr(b,(uint16_t)(0x2000u|v),lo)) return false;
        select_nz(&c,lo);c.pc+=2;n=6;break;
    case 0xc9:
        c.p=(uint8_t)((c.p&~1u)|(c.a>=v ? 1u : 0u));
        select_nz(&c,(uint8_t)(c.a-v));c.pc+=2;n=2;break;
    case 0xe9: check_adc(&c,(uint8_t)~v);c.pc+=2;n=2;break;
    case 0x69: check_adc(&c,v);c.pc+=2;n=2;break;
    case 0x79: case 0xb9: {
        uint16_t addr=(uint16_t)((rom[off+1]|((uint16_t)rom[off+2]<<8))+c.y);
        if(!rd(b,addr,&lo)) return false;
        if(op==0x79) check_adc(&c,lo);
        else {c.a=lo;select_nz(&c,c.a);}
        c.pc+=3;n=5;break;
    }
    case 0x90: case 0xb0: case 0xf0: case 0x80: {
        bool take=op==0x90 ? !(c.p&1u) : op==0xb0 ? !!(c.p&1u) :
            op==0xf0 ? !!(c.p&2u) : true;
        c.pc=(uint16_t)(c.pc+2u+(take ? (int8_t)v : 0));n=take ? 4 : 2;break;
    }
    case 0x18: case 0x38:
        c.p=(uint8_t)((c.p&~1u)|(op==0x38 ? 1u : 0u));++c.pc;n=2;break;
    case 0x0a:
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7));c.a<<=1;
        select_nz(&c,c.a);++c.pc;n=2;break;
    case 0x1a: ++c.a;select_nz(&c,c.a);++c.pc;n=2;break;
    case 0xa8: c.y=c.a;select_nz(&c,c.y);++c.pc;n=2;break;
    case 0x60:
        if(!select_pop(b,&c,&lo) || !select_pop(b,&c,&hi)) return false;
        {
            uint16_t ret=(uint16_t)(lo|((uint16_t)hi<<8));
            if(ret!=(cpu->pc==0xf12b ? 0x4a39 : 0xf126)) return false;
            c.pc=(uint16_t)(ret+1u);n=7;break;
        }
    default: return false;
    }
    *cpu=c;*cycles=n;return true;
}
/* System Card font transfer, entered only with the authenticated startup
 * renderer frame. Font bytes are read through the live mapped ROM windows. */
static bool check_render_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,
    unsigned *cycles)
{
    const uint8_t *rom=b->storage.system_rom;
    if(!rom || b->storage.rom_size<0x1309u ||
       check_rom_hash(rom+0x112cu,183u)!=0xb915cfbcu ||
       check_rom_hash(rom+0x12ccu,61u)!=0xa83eac37u) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n=0;
    uint8_t v,lo,hi;
#define READ(a,out) rd(b,(a),(out))
#define WRITE(a,val) wr(b,(a),(val))
#define CHECK(x) do { if(!(x)) return false; } while(0)
    if(c.pc>=0xf2ccu) {
    switch (c.pc) {
    case 0xf2cc: c.y=0; ++c.pc; n=2; break;
    case 0xf2cd: case 0xf2d2: case 0xf2da:
        CHECK(READ(0x20ec,&lo) && READ(0x20ed,&hi) &&
            READ((uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a)); select_nz(&c,c.a); c.pc+=2; n=7; break;
    case 0xf2cf: case 0xf2d4: case 0xf2dc: ++c.y; select_nz(&c,c.y); ++c.pc; n=2; break;
    case 0xf2d0: case 0xf2d8: case 0xf2ea: case 0xf2f1: {
        uint16_t ret=(uint16_t)(c.pc+1u);
        CHECK(select_push(b,&c,(uint8_t)(ret>>8)) && select_push(b,&c,(uint8_t)ret));
        c.pc=0xf300; n=8; break;
    }
    case 0xf2d5: CHECK(select_push(b,&c,c.a)); ++c.pc; n=3; break;
    case 0xf2d6: case 0xf2ef: c.a&=0xf0u; select_nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xf2dd: CHECK(WRITE(0x22bd,c.a)); c.pc+=3; n=5; break;
    case 0xf2e0: CHECK(select_pop(b,&c,&c.a)); select_nz(&c,c.a); ++c.pc; n=4; break;
    case 0xf2e1: c.x=4; select_nz(&c,c.x); c.pc+=2; n=2; break;
    case 0xf2e3:
        CHECK(READ(0x22bd,&v)); c.p=(uint8_t)((c.p&~1u)|(v>>7));
        v=(uint8_t)(v<<1); CHECK(WRITE(0x22bd,v)); select_nz(&c,v); c.pc+=3; n=7; break;
    case 0xf2e6: {
        uint8_t carry=c.a>>7; c.a=(uint8_t)((c.a<<1)|(c.p&1u));
        c.p=(uint8_t)((c.p&~1u)|carry); select_nz(&c,c.a); ++c.pc; n=2; break;
    }
    case 0xf2e7: --c.x; select_nz(&c,c.x); ++c.pc; n=2; break;
    case 0xf2e8: c.pc=(c.p&2u) ? 0xf2ea : 0xf2e3; n=(c.p&2u) ? 2 : 4; break;
    case 0xf2ec: CHECK(READ(0x22bd,&c.a)); select_nz(&c,c.a); c.pc+=3; n=5; break;
    case 0xf2f3: c.p=(uint8_t)((c.p&~1u)|(c.y>=0x12u ? 1u : 0u));
        select_nz(&c,(uint8_t)(c.y-0x12u)); c.pc+=2; n=2; break;
    case 0xf2f5: c.pc=(c.p&1u) ? 0xf2f7 : 0xf2cd; n=(c.p&1u) ? 2 : 4; break;
    case 0xf2f7: c.a=0; ++c.pc; n=2; break;
    case 0xf2f8: c.y=7; select_nz(&c,c.y); c.pc+=2; n=2; break;
    case 0xf2fa:
        CHECK(READ(0x20fa,&lo) && READ(0x20fb,&hi) &&
            WRITE((uint16_t)((lo|((uint16_t)hi<<8))+c.y),c.a));
        c.pc+=2; n=7; break;
    case 0xf2fc: --c.y; select_nz(&c,c.y); ++c.pc; n=2; break;
    case 0xf2fd: c.pc=(c.p&0x80u) ? 0xf2ff : 0xf2fa; n=(c.p&0x80u) ? 2 : 4; break;
    case 0xf2ff: case 0xf308:
        CHECK(select_pop(b,&c,&lo) && select_pop(b,&c,&hi));
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    case 0xf300:
        CHECK(READ(0x20fa,&lo) && READ(0x20fb,&hi) &&
            WRITE((uint16_t)(lo|((uint16_t)hi<<8)),c.a));
        c.pc+=2; n=7; break;
    case 0xf302: CHECK(READ(0x20fa,&v)); ++v; CHECK(WRITE(0x20fa,v)); select_nz(&c,v); c.pc+=2; n=6; break;
    case 0xf304: c.pc=(c.p&2u) ? 0xf306 : 0xf308; n=(c.p&2u) ? 2 : 4; break;
    case 0xf306: CHECK(READ(0x20fb,&v)); ++v; CHECK(WRITE(0x20fb,v)); select_nz(&c,v); c.pc+=2; n=6; break;
    default: return false;
    }
    } else {
    switch (c.pc) {
    case 0xf12c: c.a=0xa0; select_nz(&c,c.a); n=2; c.pc=0xf12e; break;
    case 0xf12e: CHECK(WRITE(0x20fc,c.a)); n=4; c.pc=0xf130; break;
    case 0xf130: CHECK(READ(0x20fb,&c.a)); select_nz(&c,c.a); n=4; c.pc=0xf132; break;
    case 0xf132: c.p|=1u; n=2; c.pc=0xf133; break;
    case 0xf133: check_adc(&c,(uint8_t)~0xa0u); n=2; c.pc=0xf135; break;
    case 0xf135: if (!(c.p&0x80u)) { c.pc=0xf143; n=4; } else { c.pc=0xf137; n=2; } break;
    case 0xf137: c.a=b->mpr[5]; n=4; c.pc=0xf139; break;
    case 0xf139: CHECK(WRITE(0x22ba,c.a)); n=5; c.pc=0xf13c; break;
    case 0xf13c: c.a=b->mpr[6]; n=4; c.pc=0xf13e; break;
    case 0xf13e: CHECK(WRITE(0x22bb,c.a)); n=5; c.pc=0xf141; break;
    case 0xf141: c.pc=0xf151; n=4; break;
    case 0xf143: c.a=0x60; select_nz(&c,c.a); n=2; c.pc=0xf145; break;
    case 0xf145: CHECK(WRITE(0x20fc,c.a)); n=4; c.pc=0xf147; break;
    case 0xf147: c.a=b->mpr[3]; n=4; c.pc=0xf149; break;
    case 0xf149: CHECK(WRITE(0x22b8,c.a)); n=5; c.pc=0xf14c; break;
    case 0xf14c: c.a=b->mpr[4]; n=4; c.pc=0xf14e; break;
    case 0xf14e: CHECK(WRITE(0x22b9,c.a)); n=5; c.pc=0xf151; break;
    case 0xf151: CHECK(READ(0x20f8,&c.a)); select_nz(&c,c.a); n=4; c.pc=0xf153; break;
    case 0xf153: CHECK(WRITE(0x20ec,c.a)); n=4; c.pc=0xf155; break;
    case 0xf155: CHECK(READ(0x20f9,&c.a)); select_nz(&c,c.a); n=4; c.pc=0xf157; break;
    case 0xf157: CHECK(WRITE(0x20ed,c.a)); n=4; c.pc=0xf159; break;
    case 0xf159: CHECK(WRITE(0x20ee,0)); n=4; c.pc=0xf15b; break;
    case 0xf15b: CHECK(READ(0x20ff,&v)); c.pc=(v&1u) ? 0xf15e : 0xf17d; n=(v&1u) ? 6 : 8; break;
    case 0xf15e: c.x=0x08; select_nz(&c,c.x); n=2; c.pc=0xf160; break;
    case 0xf160: c.p&=(uint8_t)~1u; n=2; c.pc=0xf161; break;
    case 0xf161: CHECK(READ(0x20ec,&c.a)); select_nz(&c,c.a); n=4; c.pc=0xf163; break;
    case 0xf163: CHECK(READ(0x20f8,&v)); check_adc(&c,v); n=4; c.pc=0xf165; break;
    case 0xf165: CHECK(WRITE(0x20ec,c.a)); n=4; c.pc=0xf167; break;
    case 0xf167: CHECK(READ(0x20ed,&c.a)); select_nz(&c,c.a); n=4; c.pc=0xf169; break;
    case 0xf169: CHECK(READ(0x20f9,&v)); check_adc(&c,v); n=4; c.pc=0xf16b; break;
    case 0xf16b: CHECK(WRITE(0x20ed,c.a)); n=4; c.pc=0xf16d; break;
    case 0xf16d: c.a=0; n=2; c.pc=0xf16e; break;
    case 0xf16e: CHECK(READ(0x20ee,&v)); check_adc(&c,v); n=4; c.pc=0xf170; break;
    case 0xf170: CHECK(WRITE(0x20ee,c.a)); n=4; c.pc=0xf172; break;
    case 0xf172: --c.x; select_nz(&c,c.x); n=2; c.pc=0xf173; break;
    case 0xf173: if (!(c.p&2u)) { c.pc=0xf160; n=4; } else { c.pc=0xf175; n=2; } break;
    case 0xf175: CHECK(READ(0x20ec,&v)); c.p=(uint8_t)((c.p&~1u)|(v>>7)); v=(uint8_t)(v<<1); CHECK(WRITE(0x20ec,v)); select_nz(&c,v); n=6; c.pc=0xf177; break;
    case 0xf177: CHECK(READ(0x20ed,&v)); { uint8_t carry=v>>7; v=(uint8_t)((v<<1)|(c.p&1u)); c.p=(uint8_t)((c.p&~1u)|carry); } CHECK(WRITE(0x20ed,v)); select_nz(&c,v); n=6; c.pc=0xf179; break;
    case 0xf179: CHECK(READ(0x20ee,&v)); { uint8_t carry=v>>7; v=(uint8_t)((v<<1)|(c.p&1u)); c.p=(uint8_t)((c.p&~1u)|carry); } CHECK(WRITE(0x20ee,v)); select_nz(&c,v); n=6; c.pc=0xf17b; break;
    case 0xf17b: c.pc=0xf188; n=4; break;
    case 0xf17d: c.x=0x05; select_nz(&c,c.x); n=2; c.pc=0xf17f; break;
    case 0xf17f: CHECK(READ(0x20ec,&v)); c.p=(uint8_t)((c.p&~1u)|(v>>7)); v=(uint8_t)(v<<1); CHECK(WRITE(0x20ec,v)); select_nz(&c,v); n=6; c.pc=0xf181; break;
    case 0xf181: CHECK(READ(0x20ed,&v)); { uint8_t carry=v>>7; v=(uint8_t)((v<<1)|(c.p&1u)); c.p=(uint8_t)((c.p&~1u)|carry); } CHECK(WRITE(0x20ed,v)); select_nz(&c,v); n=6; c.pc=0xf183; break;
    case 0xf183: CHECK(READ(0x20ee,&v)); { uint8_t carry=v>>7; v=(uint8_t)((v<<1)|(c.p&1u)); c.p=(uint8_t)((c.p&~1u)|carry); } CHECK(WRITE(0x20ee,v)); select_nz(&c,v); n=6; c.pc=0xf185; break;
    case 0xf185: --c.x; select_nz(&c,c.x); n=2; c.pc=0xf186; break;
    case 0xf186: if (!(c.p&2u)) { c.pc=0xf17f; n=4; } else { c.pc=0xf188; n=2; } break;
    case 0xf188: CHECK(READ(0x20ff,&c.a)); select_nz(&c,c.a); n=4; c.pc=0xf18a; break;
    case 0xf18a: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a=(uint8_t)(c.a<<1); select_nz(&c,c.a); n=2; c.pc=0xf18b; break;
    case 0xf18b: ++c.a; select_nz(&c,c.a); n=2; c.pc=0xf18c; break;
    case 0xf18c: CHECK(READ(0x20ee,&v)); check_adc(&c,v); n=4; c.pc=0xf18e; break;
    case 0xf18e: CHECK(WRITE(0x20ee,c.a)); n=4; c.pc=0xf190; break;
    case 0xf190: CHECK(READ(0x20ed,&c.a)); select_nz(&c,c.a); n=4; c.pc=0xf192; break;
    case 0xf192: c.x=0x05; select_nz(&c,c.x); n=2; c.pc=0xf194; break;
    case 0xf194: CHECK(READ(0x20ee,&v)); c.p=(uint8_t)((c.p&~1u)|(v&1u)); v>>=1; CHECK(WRITE(0x20ee,v)); select_nz(&c,v); n=6; c.pc=0xf196; break;
    case 0xf196: { uint8_t carry=c.a&1u; c.a=(uint8_t)((c.a>>1)|((c.p&1u)<<7)); c.p=(uint8_t)((c.p&~1u)|carry); select_nz(&c,c.a); } n=2; c.pc=0xf197; break;
    case 0xf197: --c.x; select_nz(&c,c.x); n=2; c.pc=0xf198; break;
    case 0xf198: if (!(c.p&2u)) { c.pc=0xf194; n=4; } else { c.pc=0xf19a; n=2; } break;
    case 0xf19a: CHECK(WRITE(0x20ee,c.a)); n=4; c.pc=0xf19c; break;
    case 0xf19c: CHECK(READ(0x20ed,&c.a)); select_nz(&c,c.a); n=4; c.pc=0xf19e; break;
    case 0xf19e: c.a&=0x1f; select_nz(&c,c.a); n=2; c.pc=0xf1a0; break;
    case 0xf1a0: c.p&=(uint8_t)~1u; n=2; c.pc=0xf1a1; break;
    case 0xf1a1: CHECK(READ(0x20fc,&v)); check_adc(&c,v); n=4; c.pc=0xf1a3; break;
    case 0xf1a3: CHECK(WRITE(0x20ed,c.a)); n=4; c.pc=0xf1a5; break;
    case 0xf1a5: CHECK(READ(0x20ee,&c.a)); select_nz(&c,c.a); n=4; c.pc=0xf1a7; break;
    case 0xf1a7: CHECK(READ(0x20fc,&v)); if ((v&0x80u)!=0) { c.pc=0xf1b1; n=8; } else { c.pc=0xf1aa; n=6; } break;
    case 0xf1aa: if (!theron_v1_scene_cold_bus_set_mpr(b,3,c.a)) return false; n=5; c.pc=0xf1ac; break;
    case 0xf1ac: ++c.a; select_nz(&c,c.a); n=2; c.pc=0xf1ad; break;
    case 0xf1ad: if (!theron_v1_scene_cold_bus_set_mpr(b,4,c.a)) return false; n=5; c.pc=0xf1af; break;
    case 0xf1af: if (true) { c.pc=0xf1b6; n=4; } else { c.pc=0xf1b1; n=2; } break;
    case 0xf1b1: if (!theron_v1_scene_cold_bus_set_mpr(b,5,c.a)) return false; n=5; c.pc=0xf1b3; break;
    case 0xf1b3: ++c.a; select_nz(&c,c.a); n=2; c.pc=0xf1b4; break;
    case 0xf1b4: if (!theron_v1_scene_cold_bus_set_mpr(b,6,c.a)) return false; n=5; c.pc=0xf1b6; break;
    case 0xf1b6: CHECK(READ(0x20ff,&v)); c.pc=(v&1u) ? 0xf1c5 : 0xf1b9; n=(v&1u) ? 8 : 6; break;
    case 0xf1b9: c.y=0; n=2; c.pc=0xf1ba; break;
    case 0xf1ba: { uint8_t lo,hi; CHECK(READ(0x20ec,&lo)); CHECK(READ(0x20ed,&hi));
        CHECK(READ((uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a));
        select_nz(&c,c.a); n=7; } c.pc=0xf1bc; break;
    case 0xf1bc: { uint8_t lo,hi; CHECK(READ(0x20fa,&lo)); CHECK(READ(0x20fb,&hi));
        CHECK(WRITE((uint16_t)((lo|((uint16_t)hi<<8))+c.y),c.a)); n=7; } c.pc=0xf1be; break;
    case 0xf1be: ++c.y; select_nz(&c,c.y); n=2; c.pc=0xf1bf; break;
    case 0xf1bf: c.p=(uint8_t)((c.p&~1u)|(c.y>=0x20 ? 1u : 0u)); select_nz(&c,(uint8_t)(c.y-0x20)); n=2; c.pc=0xf1c1; break;
    case 0xf1c1: if (!(c.p&2u)) { c.pc=0xf1ba; n=4; } else { c.pc=0xf1c3; n=2; } break;
    case 0xf1c3: c.pc=0xf1c8; n=4; break;
    case 0xf1c5:
        if (!select_push(b,&c,0xf1) || !select_push(b,&c,0xc7)) return false;
        c.pc=0xf2cc; n=7; break;
    case 0xf1c8: CHECK(READ(0x20fc,&v)); if ((v&0x80u)!=0) { c.pc=0xf1d7; n=8; } else { c.pc=0xf1cb; n=6; } break;
    case 0xf1cb: CHECK(READ(0x22b8,&c.a)); select_nz(&c,c.a); n=5; c.pc=0xf1ce; break;
    case 0xf1ce: if (!theron_v1_scene_cold_bus_set_mpr(b,3,c.a)) return false; n=5; c.pc=0xf1d0; break;
    case 0xf1d0: CHECK(READ(0x22b9,&c.a)); select_nz(&c,c.a); n=5; c.pc=0xf1d3; break;
    case 0xf1d3: if (!theron_v1_scene_cold_bus_set_mpr(b,4,c.a)) return false; n=5; c.pc=0xf1d5; break;
    case 0xf1d5: c.pc=0xf1e1; n=4; break;
    case 0xf1d7: CHECK(READ(0x22ba,&c.a)); select_nz(&c,c.a); n=5; c.pc=0xf1da; break;
    case 0xf1da: if (!theron_v1_scene_cold_bus_set_mpr(b,5,c.a)) return false; n=5; c.pc=0xf1dc; break;
    case 0xf1dc: CHECK(READ(0x22bb,&c.a)); select_nz(&c,c.a); n=5; c.pc=0xf1df; break;
    case 0xf1df: if (!theron_v1_scene_cold_bus_set_mpr(b,6,c.a)) return false; n=5; c.pc=0xf1e1; break;
    case 0xf1e1: c.a=0; n=2; c.pc=0xf1e2; break;
    case 0xf1e2: if (!select_pop(b,&c,&lo) || !select_pop(b,&c,&hi)) return false; c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return false;
    }
    }
#undef CHECK
#undef WRITE
#undef READ
    *cpu=c;*cycles=n;return true;
}
/* Execute the regional caller and shared nested copy loops through the
 * source's interrupt-masked video handoff. */
static bool check_copy_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,
    unsigned *cycles,bool jp)
{
    uint16_t base=jp ? 0x4a8f : 0x4a2a;
    const uint8_t *code;
    if(jp && cpu->pc<base) {
        if(!message_bytes(b,0x4a79,check_copy_prefix_jp,sizeof check_copy_prefix_jp))
            return false;
        code=check_copy_prefix_jp+(cpu->pc-0x4a79u);
    } else {
        if(!message_bytes(b,base,check_copy_code,sizeof check_copy_code)) return false;
        code=check_copy_code+(cpu->pc-base);
    }
    TheronV1ColdCpu c=*cpu;
    uint8_t op=code[0],v,lo,hi;
    unsigned n=0;
    switch(op) {
    case 0xa5:
        if(!rd(b,(uint16_t)(0x2000u|code[1]),&c.a)) return false;
        select_nz(&c,c.a);c.pc+=2;n=4;break;
    case 0xb5:
        if(!rd(b,(uint16_t)(0x2000u|(uint8_t)(code[1]+c.x)),&c.a)) return false;
        select_nz(&c,c.a);c.pc+=2;n=4;break;
    case 0xa9: c.a=code[1];select_nz(&c,c.a);c.pc+=2;n=2;break;
    case 0xa2: c.x=code[1];select_nz(&c,c.x);c.pc+=2;n=2;break;
    case 0x85: case 0x64:
        if(!wr(b,(uint16_t)(0x2000u|code[1]),op==0x85 ? c.a : 0)) return false;
        c.pc+=2;n=4;break;
    case 0x18: c.p&=(uint8_t)~1u;++c.pc;n=2;break;
    case 0x6d:
        if(!rd(b,(uint16_t)(code[1]|((uint16_t)code[2]<<8)),&v)) return false;
        check_adc(&c,v);c.pc+=3;n=5;break;
    case 0x62: c.a=0;++c.pc;n=2;break;
    case 0x46:
        if(!rd(b,(uint16_t)(0x2000u|code[1]),&v)) return false;
        c.p=(uint8_t)((c.p&~1u)|(v&1u));v>>=1;
        if(!wr(b,(uint16_t)(0x2000u|code[1]),v)) return false;
        select_nz(&c,v);c.pc+=2;n=6;break;
    case 0x48: case 0xda:
        if(!select_push(b,&c,op==0x48 ? c.a : c.x)) return false;
        ++c.pc;n=3;break;
    case 0x68: case 0xfa:
        if(!select_pop(b,&c,&v)) return false;
        if(op==0x68) c.a=v;else c.x=v;
        select_nz(&c,v);++c.pc;n=4;break;
    case 0x44: {
        uint16_t ret=(uint16_t)(c.pc+1u);
        if(!select_push(b,&c,(uint8_t)(ret>>8)) ||
           !select_push(b,&c,(uint8_t)ret)) return false;
        c.pc=(uint16_t)(ret+1u+(int8_t)code[1]);n=8;break;
    }
    case 0x60:
        if(!select_pop(b,&c,&lo) || !select_pop(b,&c,&hi)) return false;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u);n=7;break;
    case 0x90: case 0x80: case 0xd0: case 0x10: {
        bool take=op==0x90 ? !(c.p&1u) : op==0xd0 ? !(c.p&2u) :
                  op==0x10 ? !(c.p&0x80u) : true;
        c.pc=(uint16_t)(c.pc+2u+(take ? (int8_t)code[1] : 0));
        n=take ? 4 : 2;break;
    }
    case 0x02: v=c.x;c.x=c.y;c.y=v;++c.pc;n=3;break;
    case 0xaa: c.x=c.a;select_nz(&c,c.x);++c.pc;n=2;break;
    case 0xa8: c.y=c.a;select_nz(&c,c.y);++c.pc;n=2;break;
    case 0xc2: c.y=0;++c.pc;n=2;break;
    case 0xc8: ++c.y;select_nz(&c,c.y);++c.pc;n=2;break;
    case 0xca: --c.x;select_nz(&c,c.x);++c.pc;n=2;break;
    case 0xe8: ++c.x;select_nz(&c,c.x);++c.pc;n=2;break;
    case 0x3a: --c.a;select_nz(&c,c.a);++c.pc;n=2;break;
    case 0x49: c.a^=code[1];select_nz(&c,c.a);c.pc+=2;n=2;break;
    case 0xb1: case 0x11: case 0x31: case 0x91: {
        if(!rd(b,(uint16_t)(0x2000u|code[1]),&lo) ||
           !rd(b,(uint16_t)(0x2000u|(uint8_t)(code[1]+1u)),&hi)) return false;
        uint16_t addr=(uint16_t)((lo|((uint16_t)hi<<8))+c.y);
        if(op==0x91) {
            if(!wr(b,addr,c.a)) return false;
        } else {
            if(!rd(b,addr,&v)) return false;
            c.a=op==0xb1 ? v : op==0x11 ? (uint8_t)(c.a|v) : (uint8_t)(c.a&v);
            select_nz(&c,c.a);
        }
        c.pc+=2;n=7;break;
    }
    default: return false;
    }
    *cpu=c;*cycles=n;return true;
}
/* Transfer the source words to the VDC in instruction order. The
 * interrupt flag and the nested loop frame remain live across steps. */
static bool check_video_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,
    unsigned *cycles,bool jp)
{
    uint16_t base=jp ? 0x4aed : 0x4a88;
    if(!message_bytes(b,base,check_video_code,sizeof check_video_code)) return false;
    const uint8_t *code=check_video_code+(cpu->pc-base);
    TheronV1ColdCpu c=*cpu;
    uint8_t op=code[0],lo,hi,v;
    unsigned n=0;
    switch(op) {
    case 0x78: c.p|=4u;++c.pc;n=2;break;
    case 0x58: c.p&=(uint8_t)~4u;++c.pc;n=2;break;
    case 0x03:
        if(!wr(b,0,code[1])) return false;
        c.pc+=2;n=4;break;
    case 0xa5:
        if(!rd(b,(uint16_t)(0x2000u|code[1]),&c.a)) return false;
        select_nz(&c,c.a);c.pc+=2;n=4;break;
    case 0x8d:
        if(!wr(b,(uint16_t)(code[1]|((uint16_t)code[2]<<8)),c.a)) return false;
        c.pc+=3;n=5;break;
    case 0xc2: c.y=0;++c.pc;n=2;break;
    case 0xa2: c.x=code[1];select_nz(&c,c.x);c.pc+=2;n=2;break;
    case 0x44: {
        uint16_t ret=(uint16_t)(c.pc+1u);
        if(!select_push(b,&c,(uint8_t)(ret>>8)) ||
           !select_push(b,&c,(uint8_t)ret)) return false;
        c.pc=(uint16_t)(ret+1u+(int8_t)code[1]);n=8;break;
    }
    case 0x18: c.p&=(uint8_t)~1u;++c.pc;n=2;break;
    case 0x69: check_adc(&c,code[1]);c.pc+=2;n=2;break;
    case 0x85:
        if(!wr(b,(uint16_t)(0x2000u|code[1]),c.a)) return false;
        c.pc+=2;n=4;break;
    case 0x90: case 0xd0: {
        bool take=op==0x90 ? !(c.p&1u) : !(c.p&2u);
        c.pc=(uint16_t)(c.pc+2u+(take ? (int8_t)code[1] : 0));
        n=take ? 4 : 2;break;
    }
    case 0xe6:
        if(!rd(b,(uint16_t)(0x2000u|code[1]),&v)) return false;
        ++v;
        if(!wr(b,(uint16_t)(0x2000u|code[1]),v)) return false;
        select_nz(&c,v);c.pc+=2;n=6;break;
    case 0x68:
        if(!select_pop(b,&c,&c.a)) return false;
        select_nz(&c,c.a);++c.pc;n=4;break;
    case 0x60:
        if(!select_pop(b,&c,&lo) || !select_pop(b,&c,&hi)) return false;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u);n=7;break;
    case 0xb1:
        if(!rd(b,(uint16_t)(0x2000u|code[1]),&lo) ||
           !rd(b,(uint16_t)(0x2000u|(uint8_t)(code[1]+1u)),&hi) ||
           !rd(b,(uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a)) return false;
        select_nz(&c,c.a);c.pc+=2;n=7;break;
    case 0xc8: ++c.y;select_nz(&c,c.y);++c.pc;n=2;break;
    case 0xca: --c.x;select_nz(&c,c.x);++c.pc;n=2;break;
    default: return false;
    }
    *cpu=c;*cycles=n;return true;
}
static bool check_save_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,
    unsigned *cycles,bool jp)
{
    uint16_t start=jp ? 0x48b3 : 0x488f,sub=jp ? 0x4b21 : 0x4abc;
    const uint8_t *caller=jp ? check_save_caller_jp : check_save_caller_us;
    unsigned len=jp ? sizeof check_save_caller_jp : sizeof check_save_caller_us;
    if(!message_bytes(b,start,caller,len) ||
       !message_bytes(b,sub,check_save_code,sizeof check_save_code)) return false;
    const uint8_t *code=cpu->pc>=sub ? check_save_code+(cpu->pc-sub) :
                                          caller+(cpu->pc-start);
    TheronV1ColdCpu c=*cpu;
    uint8_t op=code[0],v,lo,hi;
    unsigned n=0;
    uint16_t addr=0;
    if(op==0xad || op==0xbd || op==0x8d || op==0x9d ||
       op==0xce || op==0xee || op==0x20)
        addr=(uint16_t)(code[1]|((uint16_t)code[2]<<8));
    switch(op) {
    case 0xad: case 0xbd:
        if(!rd(b,(uint16_t)(addr+(op==0xbd ? c.x : 0)),&c.a)) return false;
        select_nz(&c,c.a);c.pc+=3;n=op==0xbd ? 5 : 5;break;
    case 0x8d: case 0x9d:
        if(!wr(b,(uint16_t)(addr+(op==0x9d ? c.x : 0)),c.a)) return false;
        c.pc+=3;n=5;break;
    case 0xce: case 0xee:
        if(!rd(b,addr,&v)) return false;
        v=(uint8_t)(v+(op==0xee ? 1u : 255u));
        if(!wr(b,addr,v)) return false;
        select_nz(&c,v);c.pc+=3;n=7;break;
    case 0x0a:
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7));c.a<<=1;
        select_nz(&c,c.a);++c.pc;n=2;break;
    case 0xaa: c.x=c.a;select_nz(&c,c.x);++c.pc;n=2;break;
    case 0xe8: ++c.x;select_nz(&c,c.x);++c.pc;n=2;break;
    case 0xd0: {
        bool take=!(c.p&2u);
        c.pc=(uint16_t)(c.pc+2u+(take ? (int8_t)code[1] : 0));
        n=take ? 4 : 2;break;
    }
    case 0x20: case 0x44: {
        uint16_t ret=(uint16_t)(c.pc+(op==0x20 ? 2u : 1u));
        if(!select_push(b,&c,(uint8_t)(ret>>8)) ||
           !select_push(b,&c,(uint8_t)ret)) return false;
        c.pc=op==0x20 ? addr : (uint16_t)(ret+1u+(int8_t)code[1]);
        n=op==0x20 ? 7 : 8;break;
    }
    case 0x60:
        if(!select_pop(b,&c,&lo) || !select_pop(b,&c,&hi)) return false;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u);n=7;break;
    default: return false;
    }
    *cpu=c;*cycles=n;return true;
}
static bool check_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,
    unsigned *cycles,bool jp)
{
    int kind=check_kind(cpu->pc,jp);
    if(kind==27) return check_save_step(b,cpu,cycles,jp);
    if(kind==26) return check_video_step(b,cpu,cycles,jp);
    if(kind==24 || kind==25) return check_copy_step(b,cpu,cycles,jp);
    if(kind==19) return check_bios_step(b,cpu,cycles);
    if(kind==22) return check_render_step(b,cpu,cycles);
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
    case 23: code=check_dispatch_us;base=0x4a19;len=sizeof check_dispatch_us;break;
    case 20: code=jp ? check_after_jp : check_after_us; base=jp ? 0x4a3a : 0x49de;
        len=jp ? sizeof check_after_jp : sizeof check_after_us;break;
    case 21: code=jp ? check_setup_jp : check_setup_us; base=jp ? 0x4a53 : 0x49f3;
        len=jp ? sizeof check_setup_jp : sizeof check_setup_us;break;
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
    case 0xb5:
        if(!rd(b,(uint16_t)(0x2000u|(uint8_t)(ins[1]+c.x)),&c.a)) return false;
        select_nz(&c,c.a);c.pc+=2;n=4;break;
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
    case 0x6d: {
        uint8_t v;
        if(!rd(b,(uint16_t)(ins[1]|((uint16_t)ins[2]<<8)),&v)) return false;
        check_adc(&c,v);c.pc+=3;n=5;break;
    }
    case 0x1a: ++c.a;select_nz(&c,c.a);++c.pc;n=2;break;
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
