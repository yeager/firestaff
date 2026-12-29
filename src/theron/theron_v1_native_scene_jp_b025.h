#ifndef THERON_V1_NATIVE_SCENE_JP_B025_H
#define THERON_V1_NATIVE_SCENE_JP_B025_H

#include "theron_v1_scene_cold_mapped_bus.h"
#include "theron_v1_scene_cold_host.h"

/* Bank $70 patches the JSR operand at $B026/$B027 from the descriptor
 * pointer at $01/$02. The actor returns here after the $B022 JSR. */
static inline bool theron_v1_native_scene_jp_b025_owns(
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
    if (!b || !b->bound || !c || c->pc!=0xb025u || c->sp!=0xf9u ||
        (c->p&0x28u) || b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u ||
        b->mpr[3]!=0x74u || (b->mpr[4]!=0x78u && b->mpr[4]!=0x81u) || b->mpr[5]!=0x70u ||
        b->mpr[6]!=0x69u) return false;
    static const struct { uint16_t address; uint8_t value; } bytes[]={
        {0xa213,0x9f},{0xa214,0xb2},
        {0xb002,0xb1},{0xb003,0x01},{0xb004,0x8d},{0xb005,0x26},{0xb006,0xb0},
        {0xb007,0xc8},{0xb008,0xb1},{0xb009,0x01},{0xb00a,0x8d},
        {0xb00b,0x27},{0xb00c,0xb0},
        {0xb022,0x20},{0xb023,0x27},{0xb024,0x55},
        {0xb025,0x20},{0xb026,0x9f},{0xb027,0xb2},{0xb028,0xa9},
        {0xb029,0x07},{0xb02a,0x4c},{0xb02b,0xa3},{0xb02c,0x59},
        {0xb29f,0xad},{0xb2a0,0x10},{0xb2a1,0x27},
        {0x21fa,0x00},{0x21fb,0x00},{0x21fc,0x29},
        {0x21fd,0x42},{0x21fe,0x76},{0x21ff,0x40}
    };
    /* The later live call has advanced the descriptor cursor to $A217.
     * Its patched $B29F operand still comes from $A213/$A214. */
    uint8_t lo,hi;
    if (!theron_v1_scene_cold_bus_read(b,0x2001,&lo) ||
        !theron_v1_scene_cold_bus_read(b,0x2002,&hi) || hi!=0xa2u ||
        lo!=(b->mpr[4]==0x78u?0x0eu:0x17u)) return false;
    if (b->mpr[4]==0x81u) {
        static const uint8_t next[]={0x20,0xe8,0xaf,0x73,0xa0,0x02,0x01,0x68,0xb3};
        uint8_t v;
        for (unsigned i=0;i<sizeof next;i++)
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0xa215u+i),&v) || v!=next[i])
                return false;
    }
    uint8_t v;
    for (unsigned i=0;i<sizeof bytes/sizeof bytes[0];i++)
        if (!theron_v1_scene_cold_bus_read(b,bytes[i].address,&v) || v!=bytes[i].value)
            return false;
    return true;
}

static inline bool theron_v1_native_scene_jp_b025_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!cycles || !theron_v1_native_scene_jp_b025_owns(b,cpu)) return false;
    TheronV1ColdCpu c=*cpu;
    if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c.sp),0xb0u))
        return false;
    --c.sp;
    if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c.sp),0x27u))
        return false;
    --c.sp; c.pc=0xb29fu;
    *cpu=c; *cycles=7u; return true;
}
#endif
