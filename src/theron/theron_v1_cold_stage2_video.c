#include "theron_v1_cold_stage2_video.h"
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
static bool frame(TheronV1SceneColdMappedBus *b,uint8_t sp,uint8_t lo,uint8_t hi)
{
    uint8_t x,y;
    return rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+1u)),&x) &&
        rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+2u)),&y) && x==lo && y==hi;
}
TheronStage2VideoResult theron_v1_cold_stage2_video_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={
        0x78,0x64,0xf5,0x58,0x78,0xa5,0xf3,0x29,
        0x3f,0x85,0xf3,0x03,0x05,0x8d,0x02,0x00,
        0xa5,0xf4,0x8d,0x03,0x00,0x58,0x82,0xa0,
        0x02,0x9c,0x02,0x04,0x9c,0x03,0x04,0x9c,
        0x04,0x04,0x9c,0x05,0x04,0xca,0xd0,0xf7,
        0x88,0xd0,0xf4,0x20,0x5a,0xe0,0xe0,0x03,
        0x90,0x03,0x20,0xe3,0x40
    };
    uint8_t live[sizeof code],v;
    if (!b || !b->bound || !cpu || !cycles || b->mpr[0]!=0xff ||
        b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 || b->mpr[7]!=0 ||
        (cpu->p&0x28u)) return THERON_STAGE2_VIDEO_INVALID;
    for (unsigned i=0;i<sizeof live;i++)
        if (!rd(b,(uint16_t)(0x401bu+i),&live[i])) return THERON_STAGE2_VIDEO_INVALID;
    if (memcmp(code,live,sizeof code)) return THERON_STAGE2_VIDEO_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch (c.pc) {
    case 0x401b: c.p|=4u; ++c.pc; n=2; break;
    case 0x401c: if (!wr(b,0x20f5,0)) return THERON_STAGE2_VIDEO_INVALID; c.pc=0x401e; n=4; break;
    case 0x401e: c.p&=(uint8_t)~4u; ++c.pc; n=2; break;
    case 0x401f: c.p|=4u; ++c.pc; n=2; break;
    case 0x4020:
        if (!rd(b,0x20f3,&c.a)) return THERON_STAGE2_VIDEO_INVALID;
        nz(&c,c.a); c.pc=0x4022; n=4; break;
    case 0x4022: c.a&=0x3fu; nz(&c,c.a); c.pc=0x4024; n=2; break;
    case 0x4024: if (!wr(b,0x20f3,c.a)) return THERON_STAGE2_VIDEO_INVALID; c.pc=0x4026; n=4; break;
    case 0x4026: if (!wr(b,0x0000,5)) return THERON_STAGE2_VIDEO_INVALID; c.pc=0x4028; n=4; break;
    case 0x4028: if (!wr(b,0x0002,c.a)) return THERON_STAGE2_VIDEO_INVALID; c.pc=0x402b; n=5; break;
    case 0x402b:
        if (!rd(b,0x20f4,&c.a)) return THERON_STAGE2_VIDEO_INVALID;
        nz(&c,c.a); c.pc=0x402d; n=4; break;
    case 0x402d: if (!wr(b,0x0003,c.a)) return THERON_STAGE2_VIDEO_INVALID; c.pc=0x4030; n=5; break;
    case 0x4030: c.p&=(uint8_t)~4u; ++c.pc; n=2; break;
    case 0x4031: c.x=0; ++c.pc; n=2; break; /* CLX preserves flags */
    case 0x4032: c.y=2; nz(&c,c.y); c.pc=0x4034; n=2; break;
    case 0x4034: case 0x4037: case 0x403a: case 0x403d: {
        static const uint16_t addresses[]={0x0402,0x0403,0x0404,0x0405};
        unsigned index=c.pc==0x4034 ? 0u : c.pc==0x4037 ? 1u : c.pc==0x403a ? 2u : 3u;
        if (!wr(b,addresses[index],0)) return THERON_STAGE2_VIDEO_INVALID;
        c.pc+=3; n=5; break;
    }
    case 0x4040: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x4041: c.pc=(c.p&2u) ? 0x4043 : 0x403a; n=(c.p&2u) ? 2 : 4; break;
    case 0x4043: --c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x4044: c.pc=(c.p&2u) ? 0x4046 : 0x403a; n=(c.p&2u) ? 2 : 4; break;
    case 0x4046:
        if (!push(b,&c,0x40) || !push(b,&c,0x48)) return THERON_STAGE2_VIDEO_INVALID;
        c.pc=0xe05a; n=7; break;
    case 0xe05a: case 0xf02d: case 0xf030: case 0xf033:
        if (!frame(b,c.sp,0x48,0x40)) return THERON_STAGE2_VIDEO_INVALID;
        if (c.pc==0xe05a) { c.pc=0xf02d; n=4; }
        else if (c.pc==0xf02d) { c.x=3; nz(&c,c.x); c.pc=0xf030; n=5; }
        else if (c.pc==0xf030) { c.y=0; nz(&c,c.y); c.pc=0xf033; n=5; }
        else { c.sp=(uint8_t)(c.sp+2u); c.pc=0x4049; n=7; }
        break;
    case 0x4049:
        if (c.x!=3) return THERON_STAGE2_VIDEO_INVALID;
        c.p|=1u; nz(&c,0); c.pc=0x404b; n=2; break;
    case 0x404b:
        if (!(c.p&1u)) return THERON_STAGE2_VIDEO_INVALID;
        c.pc=0x404d; n=2; break;
    case 0x404d: {
        static const uint8_t entry[]={0x20,0x43,0x41,0xb0,0x01,0x60};
        for (unsigned i=0;i<sizeof entry;i++)
            if (!rd(b,(uint16_t)(0x40e3u+i),&v) || v!=entry[i])
                return THERON_STAGE2_VIDEO_INVALID;
        if (!push(b,&c,0x40) || !push(b,&c,0x4f)) return THERON_STAGE2_VIDEO_INVALID;
        c.pc=0x40e3; n=7; break;
    }
    case 0x40e3:
        if (!frame(b,c.sp,0x4f,0x40)) return THERON_STAGE2_VIDEO_INVALID;
        *cycles=0; return THERON_STAGE2_VIDEO_BOUNDARY;
    default: return THERON_STAGE2_VIDEO_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_STAGE2_VIDEO_STEP;
}
