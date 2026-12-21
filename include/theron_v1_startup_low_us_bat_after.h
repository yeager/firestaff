#ifndef THERON_V1_STARTUP_LOW_US_BAT_AFTER_H
#define THERON_V1_STARTUP_LOW_US_BAT_AFTER_H
#include "theron_v1_startup_low_us_bat_next.h"
/* The selected inline gateway returns to LDX $BB / RTS. */
static inline bool lub_after_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xeau || !lub_frame(b,3) ||
    !lub_eq(b,0xd9d4u,0xa6u) || !lub_eq(b,0xd9d5u,0xbbu) || !lub_eq(b,0xd9d6u,0x60u))
  return false;
 TheronV1ColdCpu c=*cpu;
 if(c.pc==0xd9d4u) {
  if(!lub_r(b,0x20bb,&c.x)) return false;
  lub_nz(&c,c.x); c.pc+=2; *cycles=4;
 } else if(c.pc==0xd9d6u) {
  c.pc=0x457eu; c.sp=0xecu; *cycles=7;
 } else return false;
 *cpu=c; return true;
}
#endif
