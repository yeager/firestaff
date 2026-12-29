#ifndef THERON_V1_NATIVE_SCENE_ACTOR_BUILDER_FRAME_H
#define THERON_V1_NATIVE_SCENE_ACTOR_BUILDER_FRAME_H
#include "theron_v1_native_scene_tile_helper.h"

/* The scene scan flag can be clear while the actor still owns this call.
 * The caller frame is checked separately before switching owners. */
static inline bool theron_v1_native_scene_actor_builder_route(bool jp,
    bool reference_enabled,TheronV1NativeSceneTileHelperResult result,uint16_t pc)
{
    return reference_enabled && result==THERON_NATIVE_TILE_HELPER_FAMILY_CALL &&
        pc==(jp?0x5142u:0x5147u);
}

/* $55DA calls the builder with the actor's saved Y/X above its
 * enclosing trampoline frame. The return preserves those registers. */
static inline bool theron_v1_native_scene_actor_builder_frame(
    TheronV1SceneColdMappedBus *b,uint8_t sp,bool entering)
{
    static const uint8_t call[]={0x20,0x42,0x51,0x7a,0xfa,0xc0,0x02,0xd0,0x12};
    static const uint8_t outer[]={0x77,0x45,0x24,0xb0,0x00,0x00,0x29,0x42,0x76,0x40};
    uint8_t v;
    if (!b || b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[6]!=0x69u)
        return false;
    for (unsigned i=0;i<sizeof call;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x55dau+i),&v) ||
            v!=call[i]) return false;
    unsigned depth=entering?5u:3u;
    if (entering &&
        (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(sp+1u)),&v) ||
         v!=0xdcu ||
         !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(sp+2u)),&v) ||
         v!=0x55u)) return false;
    for (unsigned i=0;i<sizeof outer;i++)
        if (!theron_v1_scene_cold_bus_read(b,
            (uint16_t)(0x2100u|(uint8_t)(sp+depth+i)),&v) || v!=outer[i])
            return false;
    return true;
}

/* The US actor has the same saved Y/X pair and a different caller frame. */
static inline bool theron_v1_native_scene_us_actor_builder_frame(
    TheronV1SceneColdMappedBus *b,uint8_t sp,bool entering)
{
    static const uint8_t call[]={0x20,0x47,0x51,0x7a,0xfa,0xc0,0x02,0xd0,0x12};
    static const uint8_t outer[]={0x7d,0x45,0xa7,0xb0,0x00,0x00,0x2c,0x42,0x76,0x40};
    uint8_t v;
    if (!b || b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[6]!=0x69u)
        return false;
    for (unsigned i=0;i<sizeof call;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x55dcu+i),&v) || v!=call[i])
            return false;
    if (entering &&
        (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(sp+1u)),&v) ||
         v!=0xdeu ||
         !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(sp+2u)),&v) ||
         v!=0x55u)) return false;
    unsigned depth=entering?5u:3u;
    for (unsigned i=0;i<sizeof outer;i++)
        if (!theron_v1_scene_cold_bus_read(b,
            (uint16_t)(0x2100u|(uint8_t)(sp+depth+i)),&v) || v!=outer[i])
            return false;
    return true;
}

/* The US actor jumps to the projection with the trampoline return
 * and its enclosing frame still on the stack. */
static inline bool theron_v1_native_scene_us_actor_project_frame(
    TheronV1SceneColdMappedBus *b,uint8_t sp)
{
    static const uint8_t jump[]={0x4c,0x07,0x57};
    static const uint8_t frame[]={0x7d,0x45,0xa7,0xb0,0x00,0x00,0x2c,0x42,0x76,0x40};
    uint8_t v;
    if (!b || b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[6]!=0x69u)
        return false;
    for (unsigned i=0;i<sizeof jump;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x5628u+i),&v) || v!=jump[i])
            return false;
    for (unsigned i=0;i<sizeof frame;i++)
        if (!theron_v1_scene_cold_bus_read(b,
            (uint16_t)(0x2100u|(uint8_t)(sp+1u+i)),&v) || v!=frame[i])
            return false;
    return true;
}

#endif
