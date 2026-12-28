#ifndef THERON_V1_STARTUP_LOW_JP_SCENE_THRESHOLD_TAIL_H
#define THERON_V1_STARTUP_LOW_JP_SCENE_THRESHOLD_TAIL_H
#include "theron_v1_startup_low_jp_scene_threshold.h"
static inline bool gr_low_jp_scene_threshold_tail_frame(
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 if(!b || !c || (c->p&0x28u) || b->mpr[3]!=0x6du ||
    b->mpr[5]!=0x70u || b->mpr[6]!=0x69u ||
    !gr_low_jp_scene_caller_root(b) || !gr_low_jp_scene_threshold_outer(b) ||
    !gr_code(b,0x4bf5u,(const uint8_t[]){0x20,0xa8,0x48},3) ||
    !gr_code(b,0x4c3cu,(const uint8_t[]){0xda,0xa0,9,0x84,7,0xa8,
     0xb9,0x5c,0x4c,0x8d,0x51,0x4c,0xbd,0x58,0x4c,0x8d,0x52,0x4c},18))
  return false;
 if(c->pc==0x4bf5u) return c->sp==0xe2u;
 /* $4C3C saves X before the bitmap call. The enclosing return
  * must already be on top at entry for $4C56/$4C57 to unwind. */
 if(c->pc==0x4c3cu) return c->sp==0xe3u;
 if(c->sp!=0xe2u) return false;
 switch(c->pc) {
 case 0x4c3d: case 0x4c3f: case 0x4c41: case 0x4c42:
 case 0x4c45: case 0x4c48: case 0x4c4b: case 0x4c4e: return true;
 default: return false;
 }
}
static inline bool gr_low_jp_scene_threshold_tail_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cycles || !gr_low_jp_scene_threshold_tail_frame(b,cpu)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
 switch(c.pc) {
 case 0x4bf5: if(!gr_jsr(b,&c,0x48a8u)) return false; n=7; break;
 case 0x4c3c: if(!gr_push(b,&c,c.x)) return false; ++c.pc; n=3; break;
 case 0x4c3d: c.y=9; gr_nz(&c,c.y); c.pc+=2; n=2; break;
 case 0x4c3f: if(!lus_w(b,0x2007u,c.y)) return false; c.pc+=2; n=4; break;
 case 0x4c41: c.y=c.a; gr_nz(&c,c.y); ++c.pc; n=2; break;
 case 0x4c42: case 0x4c48:
  if(!lus_r(b,(uint16_t)((c.pc==0x4c42u?0x4c5cu:0x4c58u)+
        (c.pc==0x4c42u?c.y:c.x)),&v)) return false;
  c.a=v; gr_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0x4c45: case 0x4c4b:
  if(!lus_w(b,c.pc==0x4c45u?0x4c51u:0x4c52u,c.a)) return false;
  c.pc+=3; n=5; break;
 case 0x4c4e: if(!gr_jsr(b,&c,0x48a8u)) return false; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
