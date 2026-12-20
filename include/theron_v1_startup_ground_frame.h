#ifndef THERON_V1_STARTUP_GROUND_FRAME_H
#define THERON_V1_STARTUP_GROUND_FRAME_H
#include "theron_v1_scene_cold_mapped_bus.h"

/* First byte is the raw return from the ground band's $5D97 call.
 * The far wrapper's synthetic return and the selected scene follow. */
static inline bool theron_v1_startup_ground_frame(
    TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned depth,bool jp)
{
    const uint8_t expected[]={
        jp?0x63:0x71,0xc7,jp?0x77:0x7d,0x45,jp?0x10:0x1e,0xc8,
        jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x6a,jp?0x0b:0x1e,0xce,
        jp?0x77:0x7d,0x45,jp?0xa9:0xbc,0xcc,jp?0x77:0x7d,0x45,
        jp?0x21:0x27,0x46,0x69,jp?0x04:0x07,0x42,0x3f,0x40};
    uint8_t v;
    if (!b || !b->bound || b->mpr[3]!=0x6bu ||
        !theron_v1_scene_cold_bus_read(b,0x4036u,&v) || v!=(jp?0x4au:0x50u))
        return false;
    for (unsigned i=0;i<sizeof expected;i++)
        if (!theron_v1_scene_cold_bus_read(b,
            (uint16_t)(0x2100u|(uint8_t)(sp+depth+1u+i)),&v) || v!=expected[i])
            return false;
    return true;
}

/* Raw $DA7D and the enclosing selected JP bitmap's mapper frame. */
static inline bool theron_v1_startup_low_jp_frame(
    TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned depth)
{
 static const uint8_t expected[]={0x7d,0xda,0x77,0x45,0x5c,0xce,0x77,0x45,
  0xa9,0xcc,0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
 uint8_t v;
 if(!b || !b->bound || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
    b->mpr[2]!=0x68 || b->mpr[7]!=0 ||
    !theron_v1_scene_cold_bus_read(b,0x4036,&v) || v!=0x4a) return false;
 for(unsigned i=0;i<sizeof expected;i++)
  if(!theron_v1_scene_cold_bus_read(b,
   (uint16_t)(0x2100u|(uint8_t)(sp+depth+i+1u)),&v) || v!=expected[i]) return false;
 return true;
}
/* Raw $DA90 and the selected US low-bitmap caller frame. */
static inline bool theron_v1_startup_low_us_frame(
    TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned depth)
{
 static const uint8_t expected[]={0x90,0xda,0x7d,0x45,0x6f,0xce,0x7d,0x45,
  0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
 uint8_t v;
 if(!b || !b->bound || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
    b->mpr[2]!=0x68 || b->mpr[7]!=0 ||
    !theron_v1_scene_cold_bus_read(b,0x4036,&v) || v!=0x50) return false;
 for(unsigned i=0;i<sizeof expected;i++)
  if(!theron_v1_scene_cold_bus_read(b,
   (uint16_t)(0x2100u|(uint8_t)(sp+depth+i+1u)),&v) || v!=expected[i]) return false;
 return true;
}
#endif
