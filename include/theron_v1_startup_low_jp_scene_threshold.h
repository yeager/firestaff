#ifndef THERON_V1_STARTUP_LOW_JP_SCENE_THRESHOLD_H
#define THERON_V1_STARTUP_LOW_JP_SCENE_THRESHOLD_H
#include "theron_v1_startup_low_jp_scene_bitmap.h"
static inline bool gr_low_jp_scene_threshold_frame(
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 static const uint8_t code[]={0x8d,0xfb,0x4b,0x8d,0x03,0x4c,
  0xc9,0x10,0xb0,0x07,0xa9,0x0c,0x8d,0xf8,0x4b,0x80,0x09,
  0xc9,0x20,0xb0,0x05,0xa9,0x0e,0x8d,0xf8,0x4b};
 if(!b || !c || (c->p&0x28u) || c->sp!=0xe2u ||
    b->mpr[3]!=0x6du || b->mpr[5]!=0x70u || b->mpr[6]!=0x69u ||
    !gr_low_jp_scene_caller_root(b) || !gr_low_jp_scene_threshold_outer(b) ||
    !gr_code(b,0x4bdbu,code,sizeof code)) return false;
 switch(c->pc) {
 case 0x4bdb: case 0x4bde: case 0x4be1: case 0x4be3:
 case 0x4be5: case 0x4be7: case 0x4bea: case 0x4bec:
 case 0x4bee: case 0x4bf0: case 0x4bf2: return true;
 default: return false;
 }
}
static inline bool gr_low_jp_scene_threshold_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cycles || !gr_low_jp_scene_threshold_frame(b,cpu)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
 switch(c.pc) {
 case 0x4bdb: case 0x4bde:
  if(!lus_w(b,c.pc==0x4bdbu?0x4bfbu:0x4c03u,c.a)) return false;
  c.pc+=3; n=5; break;
 case 0x4be1: case 0x4bec:
  v=(uint8_t)(c.a-(c.pc==0x4be1u?0x10u:0x20u));
  c.p=(uint8_t)((c.p&~1u)|(c.a>=(c.pc==0x4be1u?0x10u:0x20u)?1u:0u));
  gr_nz(&c,v); c.pc+=2; n=2; break;
 case 0x4be3: case 0x4bee:
  if(c.p&1u) { c.pc=c.pc==0x4be3u?0x4becu:0x4bf5u; n=4; }
  else { c.pc+=2; n=2; } break;
 case 0x4be5: case 0x4bf0:
  c.a=c.pc==0x4be5u?0x0cu:0x0eu; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0x4be7: case 0x4bf2:
  if(!lus_w(b,0x4bf8u,c.a)) return false; c.pc+=3; n=5; break;
 case 0x4bea: c.pc=0x4bf5u; n=4; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
