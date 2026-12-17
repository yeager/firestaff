#include "theron_v1_cold_stage2_fade.h"
#include <string.h>

static bool read_at(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool write_at(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static void nz(TheronV1ColdCpu *c)
{ c->p=(uint8_t)((c->p&~0x82u)|(c->a&0x80u)|(c->a==0 ? 2u : 0u)); }
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
    if (!write_at(b,(uint16_t)(0x2100u|c->sp),v)) return false;
    --c->sp; return true;
}
static bool return_frame(TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
    uint8_t lo,hi;
    return read_at(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+1u)),&lo) &&
        read_at(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+2u)),&hi) &&
        lo==0x13 && hi==0x40;
}

TheronStage2FadeResult theron_v1_cold_stage2_fade_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0x20,0x2d,0xe0,0xa9,0x01,0x85,0xff,0x20,0xd8,0xe0};
    uint8_t live[sizeof code];
    if (!b || !b->bound || !cpu || !cycles || b->mpr[0]!=0xff ||
        b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 || (cpu->p&0x20u))
        return THERON_STAGE2_FADE_INVALID;
    for (unsigned i=0;i<sizeof live;i++)
        if (!read_at(b,(uint16_t)(0x4011u+i),&live[i])) return THERON_STAGE2_FADE_INVALID;
    if (memcmp(code,live,sizeof code)) return THERON_STAGE2_FADE_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    if (c.pc>=0xe02du && c.pc<=0xf37eu &&
        (c.pc==0xe02du || c.pc==0xf379u || c.pc==0xf37bu || c.pc==0xf37eu)) {
        if (!return_frame(b,&c)) return THERON_STAGE2_FADE_INVALID;
    }
    switch (c.pc) {
    case 0x4011:
        if (c.a!=0) return THERON_STAGE2_FADE_INVALID; /* prior CLA */
        if (!push(b,&c,0x40) || !push(b,&c,0x13)) return THERON_STAGE2_FADE_INVALID;
        c.pc=0xe02d; n=7; break;
    case 0xe02d: c.pc=0xf379; n=4; break;
    case 0xf379: c.a&=15u; nz(&c); c.pc=0xf37b; n=2; break;
    case 0xf37b:
        /* CD fade register. The live bus owns the device write. */
        if (!write_at(b,0x180fu,c.a)) return THERON_STAGE2_FADE_INVALID;
        c.pc=0xf37e; n=5; break;
    case 0xf37e:
        c.sp=(uint8_t)(c.sp+2u); c.pc=0x4014; n=7; break;
    case 0x4014: c.a=1; nz(&c); c.pc=0x4016; n=2; break;
    case 0x4016:
        if (!write_at(b,0x20ffu,c.a)) return THERON_STAGE2_FADE_INVALID;
        c.pc=0x4018; n=4; break;
    case 0x4018: *cycles=0; return THERON_STAGE2_FADE_BOUNDARY;
    default: return THERON_STAGE2_FADE_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_STAGE2_FADE_STEP;
}
