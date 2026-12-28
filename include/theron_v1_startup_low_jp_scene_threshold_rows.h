#ifndef THERON_V1_STARTUP_LOW_JP_SCENE_THRESHOLD_ROWS_H
#define THERON_V1_STARTUP_LOW_JP_SCENE_THRESHOLD_ROWS_H
#include "theron_v1_startup_low_jp_scene_threshold_next.h"

/* $4C05 patches the three inline bitmap descriptors. The instruction
 * bytes are checked separately from the mutable descriptor bytes. */
static inline bool gr_low_jp_scene_threshold_rows_code(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t first[]={0xad,3,0x4c,0x18,0x69,0x70,0x8d,0x1a,0x4c,
  0x8d,0x36,0x4c,0x69,2,0x8d,0x2e,0x4c,0x20,0xa8,0x48};
 static const uint8_t second[]={0xa9,0xd7,0x38,0xed,0x1a,0x4c,0x8d,0x30,0x4c,
  0x8d,0x38,0x4c,0x20,0xa8,0x48};
 static const uint8_t third[]={0x20,0xa8,0x48};
 static const uint8_t end[]={0xfa,0x60};
 return b && b->bound && b->mpr[3]==0x6d && b->mpr[6]==0x69 &&
  gr_low_jp_scene_caller_root(b) && gr_low_jp_scene_threshold_outer(b) &&
  gr_code(b,0x4c05u,first,sizeof first) &&
  gr_code(b,0x4c1eu,second,sizeof second) &&
  gr_code(b,0x4c32u,third,sizeof third) &&
  gr_code(b,0x4c3au,end,sizeof end);
}
static inline bool gr_low_jp_scene_threshold_rows_mapper_root(
 TheronV1SceneColdMappedBus *b,uint16_t *ret)
{
 static const uint8_t setup[]={0xa9,8,0x20,0xfb,0x44,0x4c,0x20,0xb9};
 static const uint8_t map[]={0x08,0x48,0x18,0x65,0,0x53,0x20,0x68,0x28,0x60};
 if(!ret || !gr_low_jp_scene_threshold_rows_code(b) ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[7]!=0 || !gr_code(b,0x48a8u,setup,sizeof setup) ||
    !gr_code(b,0x44fbu,map,sizeof map)) return false;
 if(gr_word(b,0x21e1u,0x4c18u)) *ret=0x4c18u;
 else if(gr_word(b,0x21e1u,0x4c2cu)) *ret=0x4c2cu;
 else if(gr_word(b,0x21e1u,0x4c34u)) *ret=0x4c34u;
 else return false;
 return true;
}
static inline bool gr_low_jp_scene_threshold_rows_mapper_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 uint16_t ret; uint8_t v,lo,hi; unsigned n;
 if(!cpu || !cycles || (cpu->p&0x28u) ||
    !gr_low_jp_scene_threshold_rows_mapper_root(b,&ret)) return false;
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


static inline bool gr_low_jp_scene_threshold_rows_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) ||
    !gr_low_jp_scene_threshold_rows_code(b) || b->mpr[5]!=0x70) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 if(c.pc==0x4c3au) {
  if(c.sp!=0xe2u || !gr_pop(b,&c,&c.x)) return false;
  gr_nz(&c,c.x); ++c.pc; n=4;
 } else if(c.pc==0x4c3bu) {
  if(c.sp!=0xe3u || !gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi)) return false;
  { uint16_t ret=(uint16_t)(lo|((unsigned)hi<<8));
    if(ret!=0x4b6eu && ret!=0x4b7eu) return false;
    c.pc=(uint16_t)(ret+1u); n=7; }
 } else {
  if(c.sp!=0xe2u) return false;
  switch(c.pc) {
  case 0x4c05: if(!lus_r(b,0x4c03u,&c.a)) return false;
   gr_nz(&c,c.a); c.pc+=3; n=5; break;
  case 0x4c08: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 0x4c09: gr_adc(&c,0x70u); c.pc+=2; n=2; break;
  case 0x4c0b: case 0x4c0e: case 0x4c13:
   if(!lus_w(b,c.pc==0x4c0bu?0x4c1au:c.pc==0x4c0eu?0x4c36u:0x4c2eu,c.a))
    return false;
   c.pc+=3; n=5; break;
  case 0x4c11: gr_adc(&c,2); c.pc+=2; n=2; break;
  case 0x4c16: case 0x4c2a: case 0x4c32:
   if(!gr_jsr(b,&c,0x48a8u)) return false;
   n=7; break;
  case 0x4c1e: c.a=0xd7; gr_nz(&c,c.a); c.pc+=2; n=2; break;
  case 0x4c20: c.p|=1u; ++c.pc; n=2; break;
  case 0x4c21: if(!lus_r(b,0x4c1au,&v)) return false;
   gr_adc(&c,(uint8_t)~v); c.pc+=3; n=5; break;
  case 0x4c24: case 0x4c27:
   if(!lus_w(b,c.pc==0x4c24u?0x4c30u:0x4c38u,c.a)) return false;
   c.pc+=3; n=5; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}
#endif
