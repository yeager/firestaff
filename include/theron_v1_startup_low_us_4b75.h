#ifndef THERON_V1_STARTUP_LOW_US_4B75_H
#define THERON_V1_STARTUP_LOW_US_4B75_H
#include "theron_v1_startup_low_us_4ba7.h"

/* The sprite helper returns to the second descriptor setup at $4B75.
 * The outer caller remains at $21E6 throughout both passes. */
static inline bool theron_v1_startup_low_us_4b75_frame(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t code[]={0xbd,0xb8,0x29,0x85,0x8a,0xbd,0xbc,0x29,
   0x85,0x8b,0xa0,0x62,0xa9,0x0d,0x44,0x22,0x20,0xc2,0x43,0x20,0xae,0x48};
 return theron_v1_startup_low_us_4b45_bank_frame(b) && b->mpr[6]==0x69 &&
  lus_c12c_bytes(b,0x4b75,code,sizeof code) &&
  lus_c12c_bytes(b,0x43c2,(const uint8_t[]){0xad,0xa1,0x27,0x85,7,0x60},6);
}
static inline bool theron_v1_startup_low_us_4b75_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) ||
    !theron_v1_startup_low_us_4b75_frame(b)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi;
 bool child=c.pc==0x43c2 || c.pc==0x43c5 || c.pc==0x43c7;
 if(c.sp!=(child?0xe3:0xe5) ||
    (child && !lub_word(b,0x21e4,0x4b87))) return false;
 switch(c.pc) {
 case 0x4b75: case 0x4b7a:
  if(!lub_r(b,(uint16_t)((c.pc==0x4b75?0x29b8u:0x29bcu)+c.x),&c.a)) return false;
  lub_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0x4b78: case 0x4b7d:
  if(!lub_w(b,c.pc==0x4b78?0x208a:0x208b,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0x4b7f: c.y=0x62; lub_nz(&c,c.y); c.pc+=2; n=2; break;
 case 0x4b81: c.a=0x0d; lub_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0x4b83:
  if(!lub_w(b,(uint16_t)(0x2100u|c.sp),0x4b)) return false;
  --c.sp; if(!lub_w(b,(uint16_t)(0x2100u|c.sp),0x84)) return false;
  --c.sp; c.pc=0x4ba7; n=8; break;
 case 0x4b85: if(!lusdt_jsr(b,&c,0x43c2)) return false; n=7; break;
 case 0x43c2:
  if(!lub_r(b,0x27a1,&c.a)) return false;
  lub_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0x43c5: if(!lub_w(b,0x2007,c.a)) return false; c.pc+=2; n=4; break;
 case 0x43c7:
  if(!lusdt_pop(b,&c,&lo) || !lusdt_pop(b,&c,&hi) ||
     (lo|((unsigned)hi<<8))!=0x4b87) return false;
  c.pc=0x4b88; n=7; break;
 case 0x4b88: if(!lusdt_jsr(b,&c,0x48ae)) return false; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
