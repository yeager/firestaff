#ifndef THERON_V1_STARTUP_SPRITE_FRAME_H
#define THERON_V1_STARTUP_SPRITE_FRAME_H
#include "theron_v1_startup_far_entry.h"
static inline bool startup_sprite_pair(const TheronV1HostCpuIrqBus *b,
    uint8_t sp,unsigned off,uint16_t v)
{
 return b->peek(b->context,(uint16_t)(0x2100u|(uint8_t)(sp+off)))==(uint8_t)v &&
        b->peek(b->context,(uint16_t)(0x2100u|(uint8_t)(sp+off+1u)))==(uint8_t)(v>>8);
}
static inline bool startup_sprite_byte(const TheronV1HostCpuIrqBus *b,
    uint8_t sp,unsigned off,uint8_t v)
{ return b->peek(b->context,(uint16_t)(0x2100u|(uint8_t)(sp+off)))==v; }
/* off points at the raw $CCD6/$CCE4 JSR frame, below the far wrapper. */
static inline bool startup_sprite_parent(const TheronV1HostCpuIrqBus *b,
    bool jp,uint8_t sp,unsigned off)
{
 return startup_sprite_pair(b,sp,off,jp?0xccd6:0xcce4) &&
  startup_sprite_pair(b,sp,off+2,jp?0x4577:0x457d) &&
  startup_sprite_pair(b,sp,off+4,jp?0x4621:0x4627) &&
  startup_sprite_byte(b,sp,off+6,0x6a) &&
  startup_sprite_pair(b,sp,off+7,jp?0xcc1c:0xcc2f) &&
  startup_sprite_pair(b,sp,off+9,jp?0x4577:0x457d) &&
  startup_sprite_pair(b,sp,off+11,jp?0x4621:0x4627) &&
  startup_sprite_byte(b,sp,off+13,0x69) &&
  startup_sprite_pair(b,sp,off+14,jp?0x4204:0x4207) &&
  startup_sprite_pair(b,sp,off+16,0x403f);
}
#endif
