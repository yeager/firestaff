#ifndef THERON_V1_STARTUP_LOW_US_COLLISION_FRAME_H
#define THERON_V1_STARTUP_LOW_US_COLLISION_FRAME_H
#include "theron_v1_startup_far_entry.h"
#include "theron_v1_scene_cold_mapped_bus.h"

/* The low-US list saves Y immediately below its direct $A291 call.
 * The far mapper and trampoline push below this fixed outer frame. */
static const uint8_t lus_collision_outer[]={
 0x7a,0x5e,0x00,0x00,0x70,0x70,0x00,0x00,0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,
 0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
/* The second display wrapper retains the nested glyph and its enclosing
 * inline caller. Slots below $21D3 may be reused by the far gateway. */
static inline bool lus_display_glyph_host_frame(const TheronV1HostCpuIrqBus *b)
{
 static const uint8_t outer[]={0x7a,0x5e,0x00,0x00,0x70,0x70,0x00,0x00,
  0xcd,0xd1,0x7d,0x45,0x5c,0xd1,0x7d,0x45,0x27,0x46,0x6a,
  0x43,0xdb,0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,0x7d,0x45,
  0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
 static const uint8_t mapper[]={0x9c,0x73,0x28,0x20,0xe3,0x45,0x67,0xba};
 static const uint8_t call[]={0x20,0x91,0xa2};
 static const uint8_t list[]={0x5a,0x20,0x10,0xa1};
 if(!b || !b->peek || b->peek(b->context,0x4036)!=0x50 ||
    b->peek(b->context,0x2001)!=0xea || b->peek(b->context,0x2002)!=0xd1 ||
    b->peek(b->context,0x2003)!=0x63 || b->peek(b->context,0x2004)!=0x5e)
  return false;
 bool nested=b->peek(b->context,0x21d2)==0x93 &&
  b->peek(b->context,0x21d3)==0xa2 && b->peek(b->context,0x21d4)==0x1d &&
  b->peek(b->context,0x21d5)==0xa1 && b->peek(b->context,0x21d7)==0x31 &&
  b->peek(b->context,0x21d8)==0xa3;
 bool direct=b->peek(b->context,0x21d5)==0x93 &&
  b->peek(b->context,0x21d6)==0xa2 && b->peek(b->context,0x21d8)==0xa3 &&
  (b->peek(b->context,0x21d7)==0x2b || b->peek(b->context,0x21d7)==0x3f);
 if(!nested && !direct) return false;
 uint16_t list_pc=nested?0xa32eu:b->peek(b->context,0x21d7)==0x2b?0xa328u:0xa33cu;
 for(unsigned i=0;i<sizeof outer;i++) {
  if(i>=2 && i<=7) continue; /* saved values */
  /* The selected display can retain either later local BSR return. */
  if((i==12 || i==13) &&
     b->peek(b->context,0x21e7)==0xd1 &&
     (b->peek(b->context,0x21e6)==0x84 || b->peek(b->context,0x21e6)==0x9e))
   continue;
  if(b->peek(b->context,(uint16_t)(0x21dau+i))!=outer[i]) return false;
 }
 for(unsigned i=0;i<sizeof mapper;i++)
  if(b->peek(b->context,(uint16_t)(0x5de8u+i))!=mapper[i]) return false;
 for(unsigned i=0;i<sizeof call;i++)
  if(b->peek(b->context,(uint16_t)(0xa11bu+i))!=call[i]) return false;
 for(unsigned i=0;i<sizeof list;i++)
  if(b->peek(b->context,(uint16_t)(list_pc+i))!=
     (direct && i==2?0x91:direct && i==3?0xa2:list[i])) return false;
 return true;
}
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
