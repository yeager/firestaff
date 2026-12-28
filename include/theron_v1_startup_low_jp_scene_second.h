#ifndef THERON_V1_STARTUP_LOW_JP_SCENE_SECOND_H
#define THERON_V1_STARTUP_LOW_JP_SCENE_SECOND_H
#include "theron_v1_startup_low_jp_scene_bitmap.h"

/* The threshold rows return to $4B6F with X restored. This second
 * setup reads the adjacent coordinate tables and calls $4BA1. */
static inline bool gr_low_jp_scene_second_frame(
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 static const uint8_t code[]={0xbd,0xb7,0x29,0x85,0x8a,0xbd,0xbb,0x29,
  0x85,0x8b,0xa0,0x5e,0xa9,0x0d,0x44,0x22,0x20,0xbf,0x43,0x20,0xa8,0x48};
 static const uint8_t latch[]={0xad,0xa1,0x27,0x85,0x07,0x60};
 if(!b || !c || (c->p&0x28u) || b->mpr[3]!=0x6d ||
    b->mpr[5]!=0x70 || b->mpr[6]!=0x69 ||
    !gr_low_jp_scene_caller_root(b) ||
    !gr_code(b,0x4b6fu,code,sizeof code) ||
    !gr_code(b,0x43bfu,latch,sizeof latch)) return false;
 if(c->pc==0x43bfu || c->pc==0x43c2u || c->pc==0x43c4u)
  return c->sp==0xe3u && gr_word(b,0x21e4u,0x4b81u) &&
   gr_word(b,0x21e6u,0x4621u);
 if(c->sp!=0xe5u) return false;
 if(c->pc==0x4b8au) return gr_word(b,0x21e6u,0x4621u) &&
  lus_eq(b,0x4b8au,0x60u);
 if(c->pc==0x4b7fu || c->pc==0x4b82u) return gr_word(b,0x21e6u,0x4621u);
 if(!gr_word(b,0x21e4u,0x4b6eu)) return false;
 switch(c->pc) {
 case 0x4b6f: case 0x4b72: case 0x4b74: case 0x4b77:
 case 0x4b79: case 0x4b7b: case 0x4b7d: return true;
 default: return false;
 }
}
static inline bool gr_low_jp_scene_second_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cycles || !gr_low_jp_scene_second_frame(b,cpu)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 switch(c.pc) {
 case 0x4b6f: case 0x4b74:
  if(!lus_r(b,(uint16_t)((c.pc==0x4b6fu?0x29b7u:0x29bbu)+c.x),&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0x4b72: case 0x4b77:
  if(!lus_w(b,c.pc==0x4b72u?0x208au:0x208bu,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0x4b79: c.y=0x5e; gr_nz(&c,c.y); c.pc+=2; n=2; break;
 case 0x4b7b: c.a=0x0d; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0x4b7d:
  if(!gr_push(b,&c,0x4b) || !gr_push(b,&c,0x7e)) return false;
  c.pc=0x4ba1; n=8; break;
 case 0x4b7f: if(!gr_jsr(b,&c,0x43bfu)) return false;
  n=7; break;
 case 0x43bf: if(!lus_r(b,0x27a1u,&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0x43c2: if(!lus_w(b,0x2007u,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0x43c4: {
  uint8_t lo,hi;
  if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi) ||
     (lo|((unsigned)hi<<8))!=0x4b81u) return false;
  c.pc=0x4b82; n=7; break;
 }
 case 0x4b82: if(!gr_jsr(b,&c,0x48a8u)) return false;
  n=7; break;
 case 0x4b8a: {
  uint8_t lo,hi;
  if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi) ||
     (lo|((unsigned)hi<<8))!=0x4621u) return false;
  c.pc=0x4622; n=7; break;
 }
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
/* The third bitmap has a direct $4B85 inline descriptor. */
static inline bool gr_low_jp_scene_second_mapper_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t setup[]={0xa9,8,0x20,0xfb,0x44,0x4c,0x20,0xb9};
 static const uint8_t map[]={0x08,0x48,0x18,0x65,0,0x53,0x20,0x68,0x28,0x60};
 if(!b || !cpu || !cycles || (cpu->p&0x28u) || b->mpr[3]!=0x6d ||
    b->mpr[5]!=0x70 || b->mpr[6]!=0x69 ||
    !gr_low_jp_scene_caller_root(b) || !gr_word(b,0x21e4u,0x4b84u) ||
    !gr_code(b,0x4b82u,(const uint8_t[]){0x20,0xa8,0x48},3) ||
    !gr_code(b,0x48a8u,setup,sizeof setup) ||
    !gr_code(b,0x44fbu,map,sizeof map)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 if(c.pc==0x48a8u || c.pc==0x48aau || c.pc==0x48adu) {
  if(c.sp!=0xe3u) return false;
  if(c.pc==0x48a8u) { c.a=8; gr_nz(&c,c.a); c.pc+=2; n=2; }
  else if(c.pc==0x48aau) { if(!gr_jsr(b,&c,0x44fbu)) return false; n=7; }
  else { c.pc=0xb920; n=4; }
 } else {
  unsigned off=(uint16_t)(c.pc-0x44fbu);
  unsigned depth=off==0u || off==9u?0u:off==1u || off==8u?1u:2u;
  if(c.sp!=(uint8_t)(0xe1u-depth) || !gr_word(b,0x21e2u,0x48acu))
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
   c.pc=0x48ad; n=7; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}
#endif
