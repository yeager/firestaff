#include "theron_v1_cold_startup_tiles.h"

static bool read_byte(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool write_byte(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v==0 ? 2u : 0u)); }
static bool stack_push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
    if (!write_byte(b,(uint16_t)(0x2100u|c->sp),v)) return false;
    --c->sp; return true;
}
static bool stack_at(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,uint8_t *v)
{ return read_byte(b,(uint16_t)(0x2100u|(uint8_t)(sp+1u+off)),v); }
static bool frame_at(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,uint8_t lo,uint8_t hi)
{
    uint8_t x,y;
    return stack_at(b,sp,off,&x) && stack_at(b,sp,off+1u,&y) && x==lo && y==hi;
}

TheronStage2EntryResult theron_v1_cold_startup_tiles_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t caller[]={0x20,0x38,0x44,0x20,0xb2,0x4b};
    static const uint8_t code[]={
        0xa9,0x95,0x85,0x00,0xa9,0x4c,0x85,0x01,0x78,0x03,0x00,0x13,0x00,
        0x23,0x20,0x03,0x02,0xa2,0x29,0xda,0x44,0x11,0x18,0xa5,0x00,0x69,
        0x08,0x85,0x00,0x90,0x02,0xe6,0x01,0xfa,0xca,0xd0,0xee,0x58,0x60,
        0xc2,0xa2,0x08,0xb1,0x00,0x8d,0x02,0x00,0x8d,0x03,0x00,0xc8,0xca,
        0xd0,0xf4,0xa2,0x08,0xa9,0xff,0x8d,0x02,0x00,0x8d,0x03,0x00,0xca,
        0xd0,0xf7,0x60};
    uint8_t v;
    if (!b || !b->bound || !cpu || !cycles || b->mpr[0]!=0xff ||
        b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 || b->mpr[7]!=0 || (cpu->p&0x28u))
        return THERON_STAGE2_ENTRY_INVALID;
    uint8_t low, tile_low;
    if (!read_byte(b,0x40f8,&low) || !read_byte(b,0x4439,&tile_low))
        return THERON_STAGE2_ENTRY_INVALID;
    bool jp=low==0xb2 && tile_low==0x95;
    bool us=low==0x4d && tile_low==0x61;
    if (!jp && !us) return THERON_STAGE2_ENTRY_INVALID;
    for (unsigned i=0;i<sizeof caller;i++)
        if (!read_byte(b,(uint16_t)(0x40f4u+i),&v) || v!=(us && i==4 ? 0x4d : caller[i]))
            return THERON_STAGE2_ENTRY_INVALID;
    for (unsigned i=0;i<sizeof code;i++)
        if (!read_byte(b,(uint16_t)(0x4438u+i),&v) || v!=(us && i==1 ? 0x61 : code[i]))
            return THERON_STAGE2_ENTRY_INVALID;
    if (cpu->pc==0x40f7) {
        if (!frame_at(b,cpu->sp,0,0x4f,0x40)) return THERON_STAGE2_ENTRY_INVALID;
        *cycles=0; return THERON_STAGE2_ENTRY_BOUNDARY;
    }
    TheronV1ColdCpu c=*cpu;
    if (c.pc==0x40f4) {
        if (!frame_at(b,c.sp,0,0x4f,0x40) ||
            !stack_push(b,&c,0x40) || !stack_push(b,&c,0xf6))
            return THERON_STAGE2_ENTRY_INVALID;
        c.pc=0x4438; *cpu=c; *cycles=7; return THERON_STAGE2_ENTRY_STEP;
    }
    bool row=c.pc>=0x445f && c.pc<=0x447b;
    if (row) {
        if (!frame_at(b,c.sp,0,0x4d,0x44) || !frame_at(b,c.sp,3,0xf6,0x40) ||
            !frame_at(b,c.sp,5,0x4f,0x40)) return THERON_STAGE2_ENTRY_INVALID;
    } else if (c.pc>=0x444c && c.pc<=0x4459) {
        if (!frame_at(b,c.sp,1,0xf6,0x40) || !frame_at(b,c.sp,3,0x4f,0x40))
            return THERON_STAGE2_ENTRY_INVALID;
    } else if (!frame_at(b,c.sp,0,0xf6,0x40) || !frame_at(b,c.sp,2,0x4f,0x40))
        return THERON_STAGE2_ENTRY_INVALID;
    unsigned n;
    switch (c.pc) {
    case 0x4438: case 0x443c: case 0x4449: case 0x4460: case 0x446e: case 0x4470:
        if (c.pc==0x4449 || c.pc==0x4460 || c.pc==0x446e) {
            c.x=code[c.pc-0x4438+1]; nz(&c,c.x);
        } else { c.a=c.pc==0x4438 ? tile_low : code[c.pc-0x4438+1]; nz(&c,c.a); }
        c.pc+=2; n=2; break;
    case 0x443a: case 0x443e:
        if (!write_byte(b,(uint16_t)(0x2000u|code[c.pc-0x4438+1]),c.a))
            return THERON_STAGE2_ENTRY_INVALID;
        c.pc+=2; n=4; break;
    case 0x4440: c.p|=4u; ++c.pc; n=2; break;
    case 0x4441: case 0x4443: case 0x4445: case 0x4447:
        if (!write_byte(b,c.pc==0x4443 ? 2 : c.pc==0x4445 ? 3 : 0,code[c.pc-0x4438+1]))
            return THERON_STAGE2_ENTRY_INVALID;
        c.pc+=2; n=4; break;
    case 0x444b:
        if (!stack_push(b,&c,c.x)) return THERON_STAGE2_ENTRY_INVALID;
        ++c.pc; n=3; break;
    case 0x444c:
        if (!stack_push(b,&c,0x44) || !stack_push(b,&c,0x4d))
            return THERON_STAGE2_ENTRY_INVALID;
        c.pc=0x445f; n=8; break;
    case 0x444e: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x444f:
        if (!read_byte(b,0x2000,&c.a)) return THERON_STAGE2_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x4457: {
        uint8_t high;
        if (!read_byte(b,0x2001,&high)) return THERON_STAGE2_ENTRY_INVALID;
        ++high;
        if (!write_byte(b,0x2001,high)) return THERON_STAGE2_ENTRY_INVALID;
        nz(&c,high); c.pc+=2; n=6; break;
    }
    case 0x4451: {
        uint16_t sum=(uint16_t)c.a+8u+(c.p&1u);
        uint8_t result=(uint8_t)sum;
        c.p=(uint8_t)((c.p&~0x41u)|(sum>255u ? 1u : 0u)|
            ((~(c.a^8u)&(c.a^result)&0x80u) ? 0x40u : 0u));
        c.a=result; nz(&c,c.a); c.pc+=2; n=2; break;
    }
    case 0x4453:
        if (!write_byte(b,0x2000,c.a)) return THERON_STAGE2_ENTRY_INVALID;
        c.pc+=2; n=4; break;
    case 0x4455:
        if (!(c.p&1u)) { c.pc=0x4459; n=4; } else { c.pc=0x4457; n=2; } break;
    case 0x4459:
        if (!stack_at(b,c.sp,0,&c.x)) return THERON_STAGE2_ENTRY_INVALID;
        ++c.sp; nz(&c,c.x); ++c.pc; n=4; break;
    case 0x445a: case 0x446b: case 0x4478:
        --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x445b: case 0x446c: case 0x4479:
        if (c.x) {
            c.pc=c.pc==0x445b ? 0x444b : c.pc==0x446c ? 0x4462 : 0x4472; n=4;
        } else { c.pc+=2; n=2; } break;
    case 0x445d: c.p&=(uint8_t)~4u; ++c.pc; n=2; break;
    case 0x445e: case 0x447b:
        c.sp=(uint8_t)(c.sp+2u); c.pc=c.pc==0x445e ? 0x40f7 : 0x444e; n=7; break;
    case 0x445f: c.y=0; nz(&c,c.y); ++c.pc; n=2; break; /* CLY */
    case 0x4462: {
        uint8_t lo,hi;
        if (!read_byte(b,0x2000,&lo) || !read_byte(b,0x2001,&hi) ||
            !read_byte(b,(uint16_t)(((uint16_t)hi<<8|lo)+c.y),&c.a))
            return THERON_STAGE2_ENTRY_INVALID;
        nz(&c,c.a); c.pc+=2; n=7; break;
    }
    case 0x4464: case 0x4467: case 0x4472: case 0x4475:
        if (!write_byte(b,(c.pc==0x4464 || c.pc==0x4472) ? 2 : 3,c.a))
            return THERON_STAGE2_ENTRY_INVALID;
        c.pc+=3; n=5; break;
    case 0x446a: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    default: return THERON_STAGE2_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_STAGE2_ENTRY_STEP;
}
