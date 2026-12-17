#include "theron_v1_cold_stage2_prefix.h"
#include <string.h>

static bool read_at(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool write_at(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
    if (!write_at(b,(uint16_t)(0x2100u|c->sp),v)) return false;
    --c->sp; return true;
}
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{
    ++c->sp;
    return read_at(b,(uint16_t)(0x2100u|c->sp),v);
}
TheronStage2PrefixResult theron_v1_cold_stage2_prefix_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t prefix[]={
        0x73,0x00,0x20,0x01,0x20,0x0f,0x00,
        0x73,0x00,0x20,0x00,0x27,0x80,0x00,0x62,0x20,0x2d,0xe0
    };
    uint8_t code[sizeof prefix];
    if (!b || !b->bound || !cpu || !cycles || b->mpr[0]!=0xffu ||
        b->mpr[1]!=0xf8u || b->mpr[2]!=0x80u || (cpu->p&0x20u) ||
        (cpu->pc!=0x4002u && cpu->pc!=0x4009u &&
         cpu->pc!=0x4010u && cpu->pc!=0x4011u))
        return THERON_STAGE2_PREFIX_INVALID;
    for (unsigned i=0;i<sizeof code;i++)
        if (!read_at(b,(uint16_t)(0x4002u+i),&code[i]))
            return THERON_STAGE2_PREFIX_INVALID;
    if (memcmp(code,prefix,sizeof code)) return THERON_STAGE2_PREFIX_INVALID;
    if (cpu->pc==0x4011u) { *cycles=0; return THERON_STAGE2_PREFIX_BOUNDARY; }

    TheronV1ColdCpu c=*cpu;
    if (c.pc==0x4010u) {
        /* CLA does not change the flags. */
        c.a=0; c.pc=0x4011u; *cycles=2;
    } else {
        unsigned length=c.pc==0x4002u ? 15u : 128u;
        uint16_t dest=c.pc==0x4002u ? 0x2001u : 0x2700u;
        if (!push(b,&c,c.y) || !push(b,&c,c.a) || !push(b,&c,c.x))
            return THERON_STAGE2_PREFIX_INVALID;
        for (unsigned i=0;i<length;i++) {
            uint8_t v;
            if (!read_at(b,(uint16_t)(0x2000u+i),&v) ||
                !write_at(b,(uint16_t)(dest+i),v)) return THERON_STAGE2_PREFIX_INVALID;
        }
        if (!pop(b,&c,&c.x) || !pop(b,&c,&c.a) || !pop(b,&c,&c.y))
            return THERON_STAGE2_PREFIX_INVALID;
        c.pc=c.pc==0x4002u ? 0x4009u : 0x4010u;
        *cycles=17u+6u*length;
    }
    *cpu=c;
    return THERON_STAGE2_PREFIX_STEP;
}
