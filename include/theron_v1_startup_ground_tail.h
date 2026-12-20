#ifndef THERON_V1_STARTUP_GROUND_TAIL_H
#define THERON_V1_STARTUP_GROUND_TAIL_H
#include "theron_v1_native_loaded_entry.h"

/* The ground band patches the inline renderer descriptor with TII before
 * calling the renderer. The caller's selected scene frame remains live. */
static inline bool theron_v1_startup_ground_tail_valid(
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,bool jp)
{
    uint8_t v;
    const uint8_t code[]={0x73,0x8a,0x20,jp?0x70:0x7e,0xc7,2,0,
                          0x20,jp?0x3a:0x60,0x5e};
    const uint8_t frame[]={jp?0x77:0x7d,0x45,jp?0x10:0x1e,0xc8,
        jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x6a,jp?0x0b:0x1e,0xce,jp?0x77:0x7d,0x45,
        jp?0xa9:0xbc,0xcc,jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,
        0x69,jp?0x04:0x07,0x42,0x3f,0x40};
    uint16_t pc=jp?0xc764u:0xc772u;
    if (!b || !b->bound || !c || c->sp!=0xe7u || (c->p&0x28u) ||
        (c->pc!=pc && c->pc!=pc+7u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
        b->mpr[3]!=0x6b || b->mpr[6]!=0x6b || b->mpr[7]!=0 ||
        !theron_v1_scene_cold_bus_read(b,0x4036,&v) || v!=(jp?0x4a:0x50))
        return false;
    for (unsigned i=0;i<sizeof code;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(pc+i),&v) || v!=code[i])
            return false;
    for (unsigned i=0;i<sizeof frame;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x21e8u+i),&v) || v!=frame[i])
            return false;
    return true;
}
static inline bool theron_v1_startup_ground_tail_transfer(
    TheronV1NativeLoadedTia *t,TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c,bool jp,unsigned ratio)
{
    if (!t || t->active || (ratio!=3u && ratio!=12u) ||
        !theron_v1_startup_ground_tail_valid(b,c,jp) ||
        c->pc!=(jp?0xc764u:0xc772u)) return false;
    *t=(TheronV1NativeLoadedTia){.src=0x208a,.dst=jp?0xc770:0xc77e,
        .mode=2,.len=2,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
    for (unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
    return true;
}
static inline bool theron_v1_startup_ground_tail_call(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,bool jp)
{
    if (!theron_v1_startup_ground_tail_valid(b,c,jp) ||
        c->pc!=(jp?0xc76bu:0xc779u)) return false;
    uint16_t raw=(uint16_t)(c->pc+2u);
    if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c->sp),(uint8_t)(raw>>8)) ||
        !theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|(uint8_t)(c->sp-1u)),(uint8_t)raw))
        return false;
    c->sp-=2; c->pc=jp?0x5e3au:0x5e60u;
    return true;
}
#endif
