#ifndef THERON_V1_STARTUP_SELECTED_MAP_H
#define THERON_V1_STARTUP_SELECTED_MAP_H
#include "theron_v1_startup_selected_slot.h"

/* Direct $5DEF/$5DFB selected-slot caller. The $5981/$5983 helper
 * consumes its JSR frame and returns through an indirect jump. */
static inline bool theron_v1_startup_selected_map_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,bool jp,unsigned *cycles)
{
 static const uint8_t helper[]={0xfa,0x7a,0xe8,0xd0,0x01,0xc8,0x86,0x03,
  0x84,0x04,0xa6,0x01,0xa4,0x02,0x68,0x85,0x01,0x68,0x85,0x02,
  0x5a,0xda,0xa0,0x01,0xb1,0x01,0xaa,0xc8,0xb1,0x01,0xa8,0x6c,0x03,0x20};
 if(!cpu || !cycles || (cpu->p&0x28u) || !sc_frame(b,jp) || !sc_region(b,jp))
  return false;
 uint16_t caller=jp?0x5defu:0x5dfbu, entry=jp?0x5981u:0x5983u;
 uint16_t mapper=jp?0x44fbu:0x4501u, ret=jp?0xce45u:0xce58u;
 const uint8_t code[]={0x20,(uint8_t)entry,(uint8_t)(entry>>8),0x84,0x09,
  0x8a,0x0a,0x0a,0x0a,0x0a,0x05,0x09,0x85,0x09,0x43,0x20,0x48,
  0xa9,0x09,0x20,(uint8_t)mapper,(uint8_t)(mapper>>8)};
 if(!sc_code(b,caller,code,sizeof code) || !sc_code(b,entry,helper,sizeof helper))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi;
 if(c.pc>=entry && c.pc<entry+sizeof helper) {
  unsigned d=c.pc-entry;
  int delta=d==0?-2:d==1?-1:d<=14?0:d<=17?1:d<=20?2:d==21?1:0;
  if(c.sp!=(uint8_t)(0xf0+delta) ||
     (d<=14u && !sc_word(b,0xf1,ret)) ||
     (d>=20u && (!dc_r(b,0x2001,&lo) || !dc_r(b,0x2002,&hi) ||
        (uint16_t)(lo|((unsigned)hi<<8))!=ret))) return false;
  switch(d) {
  case 0:
   if(!sc_word(b,0xef,caller+2u) || !dc_pop(b,&c,&c.x)) return false;
   dc_nz(&c,c.x); ++c.pc; n=4; break;
  case 1: if(!dc_pop(b,&c,&c.y)) return false;
   dc_nz(&c,c.y); ++c.pc; n=4; break;
  case 2: ++c.x; dc_nz(&c,c.x); ++c.pc; n=2; break;
  case 3: c.pc+=(c.p&2u)?2u:3u; n=(c.p&2u)?2u:4u; break;
  case 5: ++c.y; dc_nz(&c,c.y); ++c.pc; n=2; break;
  case 6: case 8:
   if(!dc_w(b,d==6?0x2003:0x2004,d==6?c.x:c.y)) return false;
   c.pc+=2; n=4; break;
  case 10: case 12:
   if(!dc_r(b,d==10?0x2001:0x2002,d==10?&c.x:&c.y)) return false;
   dc_nz(&c,d==10?c.x:c.y); c.pc+=2; n=4; break;
  case 14: case 17:
   if(!dc_pop(b,&c,&c.a)) return false;
   dc_nz(&c,c.a); ++c.pc; n=4; break;
  case 15: case 18:
   if(!dc_w(b,d==15?0x2001:0x2002,c.a)) return false;
   c.pc+=2; n=4; break;
  case 20: case 21:
   if(!dc_push(b,&c,d==20?c.y:c.x)) return false;
   ++c.pc; n=3; break;
  case 22: c.y=1; dc_nz(&c,c.y); c.pc+=2; n=2; break;
  case 24: case 28:
   if(!dc_r(b,0x2001,&lo) || !dc_r(b,0x2002,&hi) ||
      !dc_r(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
   dc_nz(&c,c.a); c.pc+=2; n=7; break;
  case 26: c.x=c.a; dc_nz(&c,c.x); ++c.pc; n=2; break;
  case 27: ++c.y; dc_nz(&c,c.y); ++c.pc; n=2; break;
  case 30: c.y=c.a; dc_nz(&c,c.y); ++c.pc; n=2; break;
  case 31:
   if(!dc_r(b,0x2003,&lo) || !dc_r(b,0x2004,&hi) ||
      (uint16_t)(lo|((unsigned)hi<<8))!=caller+3u) return false;
   c.pc=(uint16_t)(lo|((unsigned)hi<<8)); n=7; break;
  default: return false;
  }
 } else {
  if(c.sp!=(c.pc>=caller+17u?0xefu:0xf0u)) return false;
  if(c.pc==caller) { if(!sc_word(b,0xf1,ret)) return false; }
  else if(!dc_r(b,0x2001,&lo) || !dc_r(b,0x2002,&hi) ||
          (uint16_t)(lo|((unsigned)hi<<8))!=ret) return false;
  switch((uint16_t)(c.pc-caller)) {
  case 0: if(!sc_jsr(b,&c,entry)) return false; n=7; break;
  case 3: if(!dc_w(b,0x2009,c.y)) return false; c.pc+=2; n=4; break;
  case 5: c.a=c.x; dc_nz(&c,c.a); ++c.pc; n=2; break;
  case 6: case 7: case 8: case 9:
   c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
   dc_nz(&c,c.a); ++c.pc; n=2; break;
  case 10: if(!dc_r(b,0x2009,&lo)) return false;
   c.a|=lo; dc_nz(&c,c.a); c.pc+=2; n=4; break;
  case 12: if(!dc_w(b,0x2009,c.a)) return false; c.pc+=2; n=4; break;
  case 14: c.a=b->mpr[5]; dc_nz(&c,c.a); c.pc+=2; n=4; break;
  case 16: if(!dc_push(b,&c,c.a)) return false; ++c.pc; n=3; break;
  case 17:
   if(c.sp!=0xefu) return false;
   c.a=9; dc_nz(&c,c.a); c.pc+=2; n=2; break;
  case 19: if(!sc_jsr(b,&c,mapper)) return false; n=7; break;
  default: return false;
  }
  /* PHA leaves the saved MPR5 above the selected caller's return. */
 }
 *cpu=c; *cycles=n; return true;
}
/* The mapper saves P and A, maps MPR5, and restores both registers
 * before returning to the selected caller. The caller saves MPR4 before
 * setting up the next surface call. */
static inline bool theron_v1_startup_selected_map_finish(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,bool jp,unsigned *cycles)
{
 uint16_t mapper=jp?0x44fbu:0x4501u, caller=jp?0x5defu:0x5dfbu;
 uint16_t next=jp?0xa418u:0xa299u;
 const uint8_t mapcode[]={0x08,0x48,0x18,0x65,0x00,0x53,0x20,0x68,0x28,0x60};
 const uint8_t tail[]={0x43,0x10,0x48,0xa9,0x0b,0x85,0x07,0x20,
                       (uint8_t)next,(uint8_t)(next>>8)};
 if(!cpu || !cycles || (cpu->p&0x28u) || !sc_frame(b,jp) || !sc_region(b,jp) ||
    !sc_code(b,mapper,mapcode,sizeof mapcode) ||
    !sc_code(b,(uint16_t)(caller+22u),tail,sizeof tail)) return false;
 uint8_t lo,hi,base;
 if(!dc_r(b,0x2001,&lo) || !dc_r(b,0x2002,&hi) ||
    (uint16_t)(lo|((unsigned)hi<<8))!=(jp?0xce45u:0xce58u) ||
    !dc_r(b,0x2000,&base)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 if(c.pc>=mapper && c.pc<mapper+sizeof mapcode) {
  unsigned d=c.pc-mapper;
  unsigned sp=d==0||d==9?0xedu:d==1||d==8?0xecu:0xebu;
  if(c.sp!=sp || !sc_word(b,0xee,(uint16_t)(caller+21u))) return false;
  switch(d) {
  case 0: if(!dc_push(b,&c,c.p|0x10u)) return false; ++c.pc; n=3; break;
  case 1: if(!dc_push(b,&c,c.a)) return false; ++c.pc; n=3; break;
  case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 3: {
   unsigned sum=c.a+base+(c.p&1u); uint8_t v=(uint8_t)sum;
   c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
      ((~(c.a^base)&(c.a^v)&0x80u)?0x40u:0u));
   c.a=v; dc_nz(&c,v); c.pc+=2; n=4; break;
  }
  case 5: if(c.a<0x68u || c.a>0x87u || !theron_v1_scene_cold_bus_set_mpr(b,5,c.a))
    return false;
   c.pc+=2; n=5; break;
  case 7: if(!dc_pop(b,&c,&c.a)) return false;
   dc_nz(&c,c.a); ++c.pc; n=4; break;
  case 8: if(!dc_pop(b,&c,&c.p)) return false;
   c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
  case 9:
   if(!dc_pop(b,&c,&lo)||!dc_pop(b,&c,&hi) ||
      (uint16_t)(lo|((unsigned)hi<<8))!=(uint16_t)(caller+21u)) return false;
   c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
  default: return false;
  }
 } else {
  uint16_t start=(uint16_t)(caller+22u);
  unsigned d=(uint16_t)(c.pc-start);
  if(c.sp!=(d>=3u?0xeeu:0xefu) || b->mpr[5]!=(uint8_t)(base+9u))
   return false;
  switch(d) {
  case 0: c.a=b->mpr[4]; dc_nz(&c,c.a); c.pc+=2; n=4; break;
  case 2: if(!dc_push(b,&c,c.a)) return false; ++c.pc; n=3; break;
  case 3: c.a=0x0b; dc_nz(&c,c.a); c.pc+=2; n=2; break;
  case 5: if(!dc_w(b,0x2007,c.a)) return false; c.pc+=2; n=4; break;
  case 7: if(!sc_jsr(b,&c,next)) return false; n=7; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}
/* After the surface RTS, the saved MPR4/MPR5 values remain on
 * the stack. The JP caller initializes its next drawing parameters;
 * the US caller enters its next drawing routine immediately. */
static inline bool theron_v1_startup_selected_surface_return(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,bool jp,unsigned *cycles)
{
 uint16_t start=jp?0x5e0fu:0x5e1bu, target=jp?0xa48cu:0xa2feu;
 const uint8_t jp_code[]={0xa9,0x10,0x85,0xa0,0x87,0xa3,0xa9,0x14,
                          0x85,0x9f,0x20,0x8c,0xa4};
 const uint8_t us_code[]={0x20,0xfe,0xa2};
 uint8_t m4,m5,lo,hi;
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xeeu ||
    !sc_frame(b,jp) || !sc_region(b,jp) || b->mpr[5]!=0x71u ||
    !dc_r(b,0x21ef,&m4) || m4!=b->mpr[4] ||
    !dc_r(b,0x21f0,&m5) || m5<0x68u || m5>0x87u ||
    !dc_r(b,0x2001,&lo) || !dc_r(b,0x2002,&hi) ||
    (uint16_t)(lo|((unsigned)hi<<8))!=(jp?0xce45u:0xce58u) ||
    !sc_code(b,start,jp?jp_code:us_code,jp?sizeof jp_code:sizeof us_code))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 switch((uint16_t)(c.pc-start)) {
 case 0:
  if(!jp) { if(!sc_jsr(b,&c,target)) return false; n=7; break; }
  c.a=0x10; dc_nz(&c,c.a); c.pc+=2; n=2; break;
 case 2: if(!jp || !dc_w(b,0x20a0,c.a)) return false;
  c.pc+=2; n=4; break;
 case 4: {
  uint8_t v;
  if(!jp || !dc_r(b,0x20a3,&v) || !dc_w(b,0x20a3,v|1u)) return false;
  c.pc+=2; n=7; break;
 }
 case 6: if(!jp) return false;
  c.a=0x14; dc_nz(&c,c.a); c.pc+=2; n=2; break;
 case 8: if(!jp || !dc_w(b,0x209f,c.a)) return false;
  c.pc+=2; n=4; break;
 case 10: if(!jp || !sc_jsr(b,&c,target)) return false;
  n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
/* Regional surface callees. JP begins a list traversal; US returns after
 * loading the initial pair. Stop at the next drawing call or list exit. */
static inline bool theron_v1_startup_selected_surface_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,bool jp,unsigned *cycles)
{
 const uint8_t jc[]={0xb1,0x01,0x85,0x99,0xc8,0xb1,0x01,0x85,0x9a,
  0xc2,0x82,0xb1,0x99,0xf0,0x16,0xc9,0x0a,0xf0,0x16,0x29,0xff,
  0x10,0x04,0xaa,0xc8,0xb1,0x99,0x5a};
 const uint8_t uc[]={0xa0,0x03,0xb1,0x01,0x85,0x99,0xc8,0xb1,0x01,0x85,0x9a,0x60};
 uint8_t v,lo,hi,m4,m5;
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xecu ||
    !sc_frame(b,jp) || !sc_region(b,jp) ||
    !sc_word(b,0xedu,jp?0x5e1bu:0x5e1du) ||
    !dc_r(b,0x21ef,&m4) || m4!=b->mpr[4] ||
    !dc_r(b,0x21f0,&m5) || m5<0x68u || m5>0x87u ||
    !sc_code(b,jp?0xa48cu:0xa2feu,jp?jc:uc,jp?sizeof jc:sizeof uc))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 unsigned d=(uint16_t)(c.pc-(jp?0xa48cu:0xa2feu));
 if(!jp) {
  switch(d) {
  case 0: c.y=3; dc_nz(&c,c.y); c.pc+=2; n=2; break;
  case 2: case 7:
   if(!dc_r(b,0x2001,&lo) || !dc_r(b,0x2002,&hi) ||
      !dc_r(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
   dc_nz(&c,c.a); c.pc+=2; n=7; break;
  case 4: case 9:
   if(!dc_w(b,d==4?0x2099:0x209a,c.a)) return false;
   c.pc+=2; n=4; break;
  case 6: ++c.y; dc_nz(&c,c.y); ++c.pc; n=2; break;
  case 11:
   if(!dc_pop(b,&c,&lo) || !dc_pop(b,&c,&hi)) return false;
   c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
  default: return false;
  }
 } else {
  switch(d) {
  case 0: case 5: case 11: case 25:
   if(!dc_r(b,d<11?0x2001:0x2099,&lo) ||
      !dc_r(b,d<11?0x2002:0x209a,&hi) ||
      !dc_r(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
   dc_nz(&c,c.a); c.pc+=2; n=7; break;
  case 2: case 7:
   if(!dc_w(b,d==2?0x2099:0x209a,c.a)) return false;
   c.pc+=2; n=4; break;
  case 4: case 24: ++c.y; dc_nz(&c,c.y); ++c.pc; n=2; break;
  case 9: c.y=0; ++c.pc; n=2; break; /* CLY preserves flags */
  case 10: c.x=0; ++c.pc; n=2; break; /* CLX preserves flags */
  case 13: case 17: {
   bool take=(c.p&2u)!=0; c.pc=(uint16_t)(c.pc+2u+(take?0x16u:0u));
   n=take?4:2; break;
  }
  case 15: {
   uint8_t v=(uint8_t)(c.a-10u);
   c.p=(uint8_t)((c.p&~1u)|(c.a>=10u)); dc_nz(&c,v); c.pc+=2; n=2; break;
  }
  case 19: dc_nz(&c,c.a); c.pc+=2; n=2; break;
  case 21: { bool take=!(c.p&0x80u); c.pc+=take?6u:2u; n=take?4:2; break; }
  case 23: c.x=c.a; dc_nz(&c,c.x); ++c.pc; n=2; break;
  case 27: if(!dc_push(b,&c,c.y)) return false; ++c.pc; n=3; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}
#endif
