#ifndef THERON_V1_STARTUP_GROUND_SECOND_RENDERER_H
#define THERON_V1_STARTUP_GROUND_SECOND_RENDERER_H
#include "theron_v1_startup_ground_second.h"
/* The second bitmap caller keeps two additional return bytes below
 * the inline helper's saved pointers. */
static inline bool gr_second_renderer_outer(TheronV1SceneColdMappedBus *b,bool jp)
{
 return b && b->bound && b->mpr[0]==0xffu && b->mpr[1]==0xf8u &&
  b->mpr[2]==0x68u && b->mpr[3]==0x6bu && b->mpr[6]==0x6bu &&
  b->mpr[7]==0 && gr_eq(b,0x4036,jp?0x4a:0x50) &&
  gr_word(b,0x21ec,jp?0x4577:0x457d) &&
  gr_word(b,0x21ee,jp?0x4621:0x4627) && gr_eq(b,0x21f0,0x6a) &&
  gr_word(b,0x21f1,jp?0xce0b:0xce1e) &&
  gr_word(b,0x21f3,jp?0x4577:0x457d) &&
  gr_word(b,0x21e8,jp?0x4577:0x457d) &&
  gr_word(b,0x21ea,jp?0xc81c:0xc82a) &&
  gr_word(b,0x21f5,jp?0xcca9:0xccbc) &&
  gr_word(b,0x21f7,jp?0x4577:0x457d) &&
  gr_word(b,0x21f9,jp?0x4621:0x4627) && gr_eq(b,0x21fb,0x69) &&
  gr_word(b,0x21fc,jp?0x4204:0x4207) && gr_word(b,0x21fe,0x403f);
}
static inline bool gr_second_renderer_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 static const uint8_t helper[]={0xfa,0x7a,0xe8,0xd0,0x01,0xc8,0x86,0x03,
  0x84,0x04,0xa6,0x01,0xa4,0x02,0x68,0x85,0x01,0x68,0x85,0x02,
  0x5a,0xda,0xa0,0x01,0xb1,0x01,0xaa,0xc8,0xb1,0x01,0xa8,0x6c,0x03,0x20};
 static const uint8_t map[]={0x08,0x48,0x18,0x65,0x00,0x53,0x20,0x68,0x28,0x60};
 const uint8_t wrapper[]={0x20,jp?0x81:0x83,0x59,0x43,0x20,0x48,0xa9,0x09,
  0x20,jp?0xfb:0x01,jp?0x44:0x45,0x43,0x10,0x48,0xad,0x73,0x28,
  0x48,0xa5,0x9f,0x48,0x20,jp?0x7d:0x0a,jp?0xa4:0xa3};
 uint16_t w=jp?0x5e3a:0x5e60,h=jp?0x5981:0x5983,m=jp?0x44fb:0x4501;
 uint16_t raw=jp?0xc893:0xc8a1;
 if(!cpu || !cycles || (cpu->p&0x28u) || !gr_second_renderer_outer(b,jp) ||
    !gr_code(b,w,wrapper,sizeof wrapper)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0;
 uint8_t lo,hi,v;
 if(c.pc>=h && c.pc<h+sizeof helper) {
  unsigned d=c.pc-h; uint8_t sp;
  switch(d) {
  case 0: sp=0xe3; break;
  case 1: sp=0xe4; break;
  case 2: case 3: case 5: case 6: case 8: case 10: case 12: case 14: sp=0xe5; break;
  case 15: case 17: case 21: sp=0xe6; break;
  case 18: case 20: sp=0xe7; break;
  case 22: case 24: case 26: case 27: case 28: case 30: case 31: sp=0xe5; break;
  default: return false;
  }
  if(c.sp!=sp || b->mpr[5]!=0x70 || !gr_code(b,h,helper,sizeof helper) ||
     (d==0 && !gr_word(b,0x21e4,h==0x5981?0x5e3c:0x5e62)) ||
     (d<=14 && !gr_word(b,0x21e6,raw)) ||
     ((d==15 || d==17) && !gr_eq(b,0x21e7,(uint8_t)(raw>>8))) ||
     (d>=18 && !gr_eq(b,0x2001,(uint8_t)raw)) ||
     (d>=20 && !gr_eq(b,0x2002,(uint8_t)(raw>>8))) ||
     (d>=22 && !gr_word(b,0x2003,w+3u))) return false;
  switch(d) {
  case 0: if(!gr_pop(b,&c,&c.x)) return false; gr_nz(&c,c.x); ++c.pc; n=4; break;
  case 1: if(!gr_pop(b,&c,&c.y)) return false; gr_nz(&c,c.y); ++c.pc; n=4; break;
  case 2: ++c.x; gr_nz(&c,c.x); ++c.pc; n=2; break;
  case 3: c.pc+=(c.p&2u)?2u:3u; n=(c.p&2u)?2u:4u; break;
  case 5: ++c.y; gr_nz(&c,c.y); ++c.pc; n=2; break;
  case 6: case 8:
   if(!theron_v1_scene_cold_bus_write(b,d==6?0x2003:0x2004,d==6?c.x:c.y)) return false;
   c.pc+=2; n=4; break;
  case 10: case 12:
   if(!theron_v1_scene_cold_bus_read(b,d==10?0x2001:0x2002,&v)) return false;
   if(d==10) c.x=v; else c.y=v; gr_nz(&c,v); c.pc+=2; n=4; break;
  case 14: case 17:
   if(!gr_pop(b,&c,&c.a)) return false;
   gr_nz(&c,c.a); ++c.pc; n=4; break;
  case 15: case 18:
   if(!theron_v1_scene_cold_bus_write(b,d==15?0x2001:0x2002,c.a)) return false;
   c.pc+=2; n=4; break;
  case 20: case 21: if(!gr_push(b,&c,d==20?c.y:c.x)) return false; ++c.pc; n=3; break;
  case 22: c.y=1; gr_nz(&c,c.y); c.pc+=2; n=2; break;
  case 24: case 28:
   if(!theron_v1_scene_cold_bus_read(b,0x2001,&lo) ||
      !theron_v1_scene_cold_bus_read(b,0x2002,&hi) ||
      !theron_v1_scene_cold_bus_read(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
   gr_nz(&c,c.a); c.pc+=2; n=7; break;
  case 26: c.x=c.a; gr_nz(&c,c.x); ++c.pc; n=2; break;
  case 27: ++c.y; gr_nz(&c,c.y); ++c.pc; n=2; break;
  case 30: c.y=c.a; gr_nz(&c,c.y); ++c.pc; n=2; break;
  case 31: c.pc=w+3u; n=7; break;
  default: return false;
  }
 } else if(c.pc>=m && c.pc<m+10u) {
  unsigned d=c.pc-m, pushed=d==0||d==9?0u:d==1||d==8?1u:2u;
  if(c.sp!=(uint8_t)(0xe2u-pushed) || !gr_word(b,0x21e3,(uint16_t)(w+10u)) ||
     !gr_code(b,m,map,sizeof map) || !gr_word(b,0x2001,raw) ||
     !gr_word(b,0x2003,w+3u) || b->mpr[5]!=(d>=7u?0x71u:0x70u)) return false;
  switch(d) {
  case 0: if(!gr_push(b,&c,(uint8_t)(c.p|0x10u))) return false; ++c.pc; n=3; break;
  case 1: if(!gr_push(b,&c,c.a)) return false;
   ++c.pc; n=3; break;
  case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 3: {
   if(!theron_v1_scene_cold_bus_read(b,0x2000,&v) || v!=0x68) return false;
   uint8_t old=c.a; unsigned sum=old+v+(c.p&1u); c.a=(uint8_t)sum;
   c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    ((~(old^v)&(old^c.a)&0x80u)?0x40u:0u)); gr_nz(&c,c.a); c.pc+=2; n=4; break;
  }
  case 5: if(c.a!=0x71u || !theron_v1_scene_cold_bus_set_mpr(b,5,c.a)) return false;
   c.pc+=2; n=5; break;
  case 7: if(!gr_pop(b,&c,&c.a)) return false;
   gr_nz(&c,c.a); ++c.pc; n=4; break;
  case 8: if(!gr_pop(b,&c,&c.p)) return false; c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
  case 9:
   if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi)) return false;
   c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
  default: return false;
  }
 } else if(c.pc>=w && c.pc<=w+21u) {
  unsigned d=c.pc-w;
  if(c.sp!=(d<=5u?0xe5u:d<=8u?0xe4u:d<=13u?0xe4u:d<=17u?0xe3u:d<=20u?0xe2u:0xe1u) ||
     b->mpr[5]!=(d<=8u?0x70u:0x71u)) return false;
  if(d==0) {
   if(!gr_word(b,0x21e6,raw)) return false;
  } else if(!gr_word(b,0x2001,raw) || !gr_word(b,0x2003,w+3u)) return false;
  switch(d) {
  case 0: if(!gr_jsr(b,&c,h)) return false; n=7; break;
  case 3: c.a=b->mpr[5]; c.pc+=2; n=4; break;
  case 5: case 13: case 17: case 20:
   if(!gr_push(b,&c,c.a)) return false;
   ++c.pc; n=3; break;
  case 6: c.a=9; gr_nz(&c,c.a); c.pc+=2; n=2; break;
  case 8: if(!gr_jsr(b,&c,m)) return false; n=7; break;
  case 11: c.a=b->mpr[4]; c.pc+=2; n=4; break;
  case 14: case 18:
   if(!theron_v1_scene_cold_bus_read(b,d==14?0x2873:0x209f,&c.a)) return false;
   gr_nz(&c,c.a); c.pc+=d==14?3u:2u; n=d==14?5u:4u; break;
  case 21: if(!gr_jsr(b,&c,jp?0xa47d:0xa30a)) return false; n=7; break;
  default: return false;
  }
 } else return false;
 *cpu=c; *cycles=n; return true;
}
#endif
