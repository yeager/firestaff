#ifndef THERON_V1_STARTUP_LOW_JP_SCENE_THRESHOLD_MAPPER_H
#define THERON_V1_STARTUP_LOW_JP_SCENE_THRESHOLD_MAPPER_H
#include "theron_v1_startup_low_jp_scene_threshold_tail.h"

/* The two threshold calls return through distinct words below the
 * scene caller. The mapper preserves A and P while changing MPR5. */
static inline bool gr_low_jp_scene_threshold_mapper_root(
 TheronV1SceneColdMappedBus *b, uint16_t *ret)
{
 static const uint8_t setup[]={0xa9,8,0x20,0xfb,0x44,0x4c,0x20,0xb9};
 static const uint8_t map[]={0x08,0x48,0x18,0x65,0,0x53,0x20,0x68,0x28,0x60};
 if(!b || !b->bound || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
    b->mpr[2]!=0x68 || b->mpr[3]!=0x6d || b->mpr[6]!=0x69 ||
    b->mpr[7]!=0 || !gr_low_jp_scene_caller_root(b) ||
    !gr_low_jp_scene_threshold_outer(b) ||
    !gr_code(b,0x4bf5u,(const uint8_t[]){0x20,0xa8,0x48},3) ||
    !gr_code(b,0x4c4eu,(const uint8_t[]){0x20,0xa8,0x48},3) ||
    !gr_code(b,0x48a8u,setup,sizeof setup) ||
    !gr_code(b,0x44fbu,map,sizeof map)) return false;
 if(gr_word(b,0x21e1u,0x4bf7u)) *ret=0x4bf7u;
 else if(gr_word(b,0x21e1u,0x4c50u)) *ret=0x4c50u;
 else return false;
 return true;
}
static inline bool gr_low_jp_scene_threshold_mapper_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 uint16_t ret; uint8_t v,lo,hi; unsigned n;
 if(!cpu || !cycles || (cpu->p&0x28u) ||
    !gr_low_jp_scene_threshold_mapper_root(b,&ret)) return false;
 TheronV1ColdCpu c=*cpu;
 if(c.pc==0x48a8u || c.pc==0x48aau || c.pc==0x48adu) {
  if(c.sp!=0xe0u) return false;
  switch(c.pc) {
  case 0x48a8: c.a=8; gr_nz(&c,c.a); c.pc+=2; n=2; break;
  case 0x48aa: if(!gr_jsr(b,&c,0x44fbu)) return false; n=7; break;
  default: if(b->mpr[5]!=0x70u) return false; c.pc=0xb920u; n=4; break;
  }
 } else {
  unsigned off=(uint16_t)(c.pc-0x44fbu);
  unsigned depth=off==0u || off==9u?0u:off==1u || off==8u?1u:2u;
  if(c.sp!=(uint8_t)(0xdeu-depth) || !gr_word(b,0x21dfu,0x48acu))
   return false;
  switch(off) {
  case 0: if(!gr_push(b,&c,(uint8_t)(c.p|0x10u))) return false;
   ++c.pc; n=3; break;
  case 1: if(!gr_push(b,&c,c.a)) return false; ++c.pc; n=3; break;
  case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 3: if(!lus_r(b,0x2000u,&v)) return false;
   gr_adc(&c,v); c.pc+=2; n=4; break;
  case 5: if(!theron_v1_scene_cold_bus_set_mpr(b,5,c.a)) return false;
   c.pc+=2; n=5; break;
  case 7: if(!gr_pop(b,&c,&c.a)) return false;
   gr_nz(&c,c.a); ++c.pc; n=4; break;
  case 8: if(!gr_pop(b,&c,&c.p)) return false;
   c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
  case 9: if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi) ||
   (lo|((unsigned)hi<<8))!=0x48acu) return false;
   c.pc=0x48adu; n=7; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}
#endif
