#ifndef THERON_V1_STARTUP_LOW_US_C653_H
#define THERON_V1_STARTUP_LOW_US_C653_H

#include "theron_v1_startup_low_us_c12c.h"

/* $C653 follows the $C12C reverse transfer. The inline far call
 * at $C656 is handed to the gateway owner before its JSR executes. */
static inline bool theron_v1_startup_low_us_c653_frame(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t code[]={0x20,0x2c,0xc1,0xa6,0xdb,0xca,0x20,0xe3,
    0x45,0x23,0x0b,0xa9,0x01,0x8d,0xfb,0x2e,0x60};
 return lus_c12c_frame(b) && lus_c12c_word(b,0x21eb,0xc6c0) &&
     lus_c12c_bytes(b,0xc650,code,sizeof code);
}

/* $C656 belongs to the far gateway. Its adjusted return is $C65B.
 * After the gateway returns, $C660 consumes $C6C0 and resumes $C6C1. */
static inline bool theron_v1_startup_low_us_c653_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xeau ||
    !theron_v1_startup_low_us_c653_frame(b)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi;
 switch(c.pc) {
 case 0xc653:
  if(!lus_c12c_read(b,0x20db,&c.x)) return false;
  lus_c12c_nz(&c,c.x); c.pc+=2; n=4; break;
 case 0xc655:
  --c.x; lus_c12c_nz(&c,c.x); ++c.pc; n=2; break;
 case 0xc65b:
  c.a=1; lus_c12c_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xc65d:
  if(!lus_c12c_write(b,0x2efb,c.a)) return false;
  c.pc+=3; n=5; break;
 case 0xc660:
  if(!lus_c12c_read(b,lus_c12c_stack(c.sp,1),&lo) ||
     !lus_c12c_read(b,lus_c12c_stack(c.sp,2),&hi) ||
     (lo|((unsigned)hi<<8))!=0xc6c0u) return false;
  c.sp+=2; c.pc=0xc6c1; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
