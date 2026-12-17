#include "theron_v1_cold_startup_colors.h"

static bool read_byte(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool write_byte(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v==0 ? 2u : 0u)); }
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
    if (!write_byte(b,(uint16_t)(0x2100u|c->sp),v)) return false;
    --c->sp; return true;
}
static bool peek(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,uint8_t *v)
{ return read_byte(b,(uint16_t)(0x2100u|(uint8_t)(sp+1u+off)),v); }
static bool frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,uint16_t ret)
{
    uint8_t lo,hi;
    return peek(b,sp,off,&lo) && peek(b,sp,off+1,&hi) &&
        lo==(uint8_t)ret && hi==(uint8_t)(ret>>8);
}
static bool source(TheronV1SceneColdMappedBus *b,uint16_t *base)
{
    static const uint8_t code[]={0x48,0xda,0x5a,0x20,0x7b,0xe0,0xc2,
        0xb9,0,0,0x8d,0x02,0x04,0xc8,0xb9,0,0,0x8d,0x03,0x04,
        0xe3,0,0,0x04,0x04,0x40,0x00,0x7a,0xfa,0x68,0x60};
    uint8_t lo,v;
    if (!b || !b->bound || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
        b->mpr[2]!=0x80 || b->mpr[7]!=0 || !read_byte(b,0x40f8,&lo))
        return false;
    if (lo==0xb2) *base=0x4bb2;
    else if (lo==0x4d) *base=0x4b4d;
    else return false;
    uint16_t table=(uint16_t)(*base+31u), tia=(uint16_t)(table+2u);
    for (unsigned i=0;i<3;i++) {
        static const uint8_t op[]={0x20,0,0};
        uint8_t want=i==1 ? (uint8_t)*base : i==2 ? (uint8_t)(*base>>8) : op[0];
        if (!read_byte(b,(uint16_t)(0x40f7u+i),&v) || v!=want) return false;
    }
    for (unsigned i=0;i<sizeof code;i++) {
        uint8_t want=code[i];
        if (i==8 || i==15) want=(uint8_t)table;
        if (i==9 || i==16) want=(uint8_t)(table>>8);
        if (i==21) want=(uint8_t)tia;
        if (i==22) want=(uint8_t)(tia>>8);
        if (!read_byte(b,(uint16_t)(*base+i),&v) || v!=want) return false;
    }
    return true;
}

TheronStage2EntryResult theron_v1_cold_startup_colors_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    uint16_t base;
    if (!cpu || !cycles || (cpu->p&0x28u) || !source(b,&base))
        return THERON_STAGE2_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    if (c.pc==0x40fa) {
        if (!frame(b,c.sp,0,0x404f)) return THERON_STAGE2_ENTRY_INVALID;
        *cycles=0; return THERON_STAGE2_ENTRY_BOUNDARY;
    }
    if (c.pc==0xe07b) {
        if (!frame(b,c.sp,0,(uint16_t)(base+5u)) ||
            !frame(b,c.sp,5,0x40f9) || !frame(b,c.sp,7,0x404f))
            return THERON_STAGE2_ENTRY_INVALID;
        *cycles=0; return THERON_STAGE2_ENTRY_BOUNDARY;
    }
    if (c.pc==0x40f7) {
        if (!frame(b,c.sp,0,0x404f) || !push(b,&c,0x40) || !push(b,&c,0xf9))
            return THERON_STAGE2_ENTRY_INVALID;
        c.pc=base; *cpu=c; *cycles=7; return THERON_STAGE2_ENTRY_STEP;
    }
    unsigned off=(uint16_t)(c.pc-base), n;
    if (off>30) return THERON_STAGE2_ENTRY_INVALID;
    /* Saved Y, X, A follow the wait return frame while in the firmware.
     * After RTS the game call frame remains below the three saved registers. */
    unsigned saved=off<1 ? 0 : off<2 ? 1 : off<3 ? 2 : off<=27 ? 3 : off==28 ? 2 : off==29 ? 1 : 0;
    if (!frame(b,c.sp,saved,0x40f9) || !frame(b,c.sp,saved+2,0x404f))
        return THERON_STAGE2_ENTRY_INVALID;
    switch (off) {
    case 0: if (!push(b,&c,c.a)) return THERON_STAGE2_ENTRY_INVALID; ++c.pc; n=3; break;
    case 1: if (!push(b,&c,c.x)) return THERON_STAGE2_ENTRY_INVALID; ++c.pc; n=3; break;
    case 2: if (!push(b,&c,c.y)) return THERON_STAGE2_ENTRY_INVALID; ++c.pc; n=3; break;
    case 3:
        if (!push(b,&c,(uint8_t)((base+5u)>>8)) || !push(b,&c,(uint8_t)(base+5u)))
            return THERON_STAGE2_ENTRY_INVALID;
        c.pc=0xe07b; n=7; break;
    case 6: c.y=0; nz(&c,c.y); ++c.pc; n=2; break;
    case 7: case 14:
        if (!read_byte(b,(uint16_t)(base+31u+c.y),&c.a)) return THERON_STAGE2_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 10: case 17:
        if (!write_byte(b,off==10 ? 0x0402 : 0x0403,c.a)) return THERON_STAGE2_ENTRY_INVALID;
        c.pc+=3; n=5; break;
    case 13: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 20:
        for (unsigned i=0;i<64;i++) {
            uint8_t v;
            if (!read_byte(b,(uint16_t)(base+33u+i),&v) ||
                !write_byte(b,(uint16_t)(0x0404u+(i&1u)),v))
                return THERON_STAGE2_ENTRY_INVALID;
        }
        c.pc+=7; n=17+6*64; break;
    case 27: case 28: case 29: {
        uint8_t value;
        if (!peek(b,c.sp,0,&value)) return THERON_STAGE2_ENTRY_INVALID;
        if (off==27) c.y=value;
        else if (off==28) c.x=value;
        else c.a=value;
        ++c.sp; nz(&c,value); ++c.pc; n=4; break;
    }
    case 30: c.sp=(uint8_t)(c.sp+2u); c.pc=0x40fa; n=7; break;
    default: return THERON_STAGE2_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_STAGE2_ENTRY_STEP;
}

bool theron_v1_cold_startup_colors_resume(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,const TheronV1ColdCpu *returned)
{
    uint16_t base;
    unsigned cycles;
    if (!cpu || !returned || !source(b,&base) || cpu->pc!=0xe07b ||
        theron_v1_cold_startup_colors_step(b,cpu,&cycles)!=THERON_STAGE2_ENTRY_BOUNDARY ||
        returned->pc!=base+6u || returned->sp!=(uint8_t)(cpu->sp+2u) ||
        (returned->p&0x28u)) return false;
    *cpu=*returned; return true;
}
