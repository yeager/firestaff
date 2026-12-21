#ifndef THERON_V1_STARTUP_LOW_US_COLLISION_FRAME_H
#define THERON_V1_STARTUP_LOW_US_COLLISION_FRAME_H
#include "theron_v1_startup_far_entry.h"
#include "theron_v1_scene_cold_mapped_bus.h"

/* The low-US list saves Y immediately below its direct $A291 call.
 * The far mapper and trampoline push below this fixed outer frame. */
static const uint8_t lus_collision_outer[]={
 0x7a,0x5e,0x00,0x00,0x70,0x70,0x00,0x00,0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,
 0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
static inline bool lus_collision_host_frame(const TheronV1HostCpuIrqBus *b)
{
 if(!b || !b->peek || b->peek(b->context,0x4036)!=0x50 ||
    b->peek(b->context,0x21e5)!=0xa3) return false;
 uint8_t lo=b->peek(b->context,0x21e4);
 if(lo!=0x2b && lo!=0x3f) return false;
 uint16_t pc=lo==0x2b?0xa328:0xa33c;
 const uint8_t call[]={0x5a,0x20,0x91,0xa2};
 for(unsigned i=0;i<sizeof call;i++)
  if(b->peek(b->context,(uint16_t)(pc+i))!=call[i]) return false;
 for(unsigned i=0;i<sizeof lus_collision_outer;i++)
  if(b->peek(b->context,(uint16_t)(0x21e7u+i))!=lus_collision_outer[i]) return false;
 return true;
}
static inline bool lus_collision_cold_frame(TheronV1SceneColdMappedBus *b)
{
 uint8_t v,lo;
 if(!b || !b->bound || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
    b->mpr[2]!=0x68 || b->mpr[3]!=0x6f || b->mpr[5]!=0x71 ||
    b->mpr[7]!=0 || !theron_v1_scene_cold_bus_read(b,0x4036,&v) || v!=0x50 ||
    !theron_v1_scene_cold_bus_read(b,0x21e5,&v) || v!=0xa3 ||
    !theron_v1_scene_cold_bus_read(b,0x21e4,&lo) || (lo!=0x2b && lo!=0x3f))
  return false;
 uint16_t pc=lo==0x2b?0xa328:0xa33c;
 const uint8_t call[]={0x5a,0x20,0x91,0xa2};
 for(unsigned i=0;i<sizeof call;i++)
  if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(pc+i),&v) || v!=call[i]) return false;
 for(unsigned i=0;i<sizeof lus_collision_outer;i++)
  if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x21e7u+i),&v) ||
     v!=lus_collision_outer[i]) return false;
 return true;
}
#endif
