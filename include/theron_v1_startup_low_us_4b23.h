#ifndef THERON_V1_STARTUP_LOW_US_4B23_H
#define THERON_V1_STARTUP_LOW_US_4B23_H

#include "theron_v1_startup_low_us_c653.h"

/* $C656's far gateway calls $4B23 in MPR2. Its reverse return,
 * saved mapper and adjusted caller remain beneath the saved X. */
static inline bool theron_v1_startup_low_us_4b23_frame(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t code[]={0xda,0x20,0x2c,0x45,0x20,0xc2,0x43,
  0xad,0xfb,0x2e,0xd0,0x16,0x44,0xe1,0x44,0x5e,0x20,0xdf,0xc1};
 static const uint8_t type[]={0xad,0xa1,0x27,0x85,0x07,0x60};
 return lus_c12c_frame(b) && lus_c12c_word(b,0x21e6,0x4627) &&
  lus_c12c_word(b,0x21e9,0xc65a) &&
  lus_c12c_bytes(b,0x21e8,(const uint8_t[]){0x6a},1) &&
  lus_c12c_bytes(b,0x4b23,code,sizeof code) &&
  lus_c12c_bytes(b,0x43c2,type,sizeof type) &&
  lus_c12c_bytes(b,0xc656,(const uint8_t[]){0x20,0xe3,0x45,0x23,0x0b},5);
}

static inline bool theron_v1_startup_low_us_4b23_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) ||
    !theron_v1_startup_low_us_4b23_frame(b)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi;
 switch(c.pc) {
 case 0x4b23:
  if(c.sp!=0xe5 || !lus_c12c_write(b,lus_c12c_stack(c.sp,0),c.x)) return false;
  --c.sp; ++c.pc; n=3; break;
 case 0x4b24: case 0x4b27: {
  if(c.sp!=0xe4) return false;
  uint16_t ret=(uint16_t)(c.pc+2u);
  if(!lus_c12c_write(b,lus_c12c_stack(c.sp,0),(uint8_t)(ret>>8))) return false;
  --c.sp;
  if(!lus_c12c_write(b,lus_c12c_stack(c.sp,0),(uint8_t)ret)) return false;
  --c.sp; c.pc=c.pc==0x4b24?0x452c:0x43c2; n=7; break;
 }
 case 0x43c2:
  if(c.sp!=0xe2 || !lus_c12c_word(b,0x21e3,0x4b29) ||
     !lus_c12c_read(b,0x27a1,&c.a)) return false;
  lus_c12c_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0x43c5:
  if(c.sp!=0xe2 || !lus_c12c_word(b,0x21e3,0x4b29) ||
     !lus_c12c_write(b,0x2007,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0x43c7:
  if(c.sp!=0xe2 || !lus_c12c_read(b,0x21e3,&lo) ||
     !lus_c12c_read(b,0x21e4,&hi) || (lo|((unsigned)hi<<8))!=0x4b29)
   return false;
  c.sp+=2; c.pc=0x4b2a; n=7; break;
 case 0x4b2a:
  if(c.sp!=0xe4 || !lus_c12c_read(b,0x2efb,&c.a)) return false;
  lus_c12c_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0x4b2d:
  if(c.sp!=0xe4) return false;
  c.pc=(c.p&2u)?0x4b2f:0x4b45; n=(c.p&2u)?2:4; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
