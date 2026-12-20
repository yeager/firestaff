#ifndef THERON_V1_STARTUP_LOW_US_POST_DIVIDE_H
#define THERON_V1_STARTUP_LOW_US_POST_DIVIDE_H
#include "theron_v1_startup_low_us_post_product.h"
/* The $DA01 divide returns to $DA04 while the size routine's saved
 * BSR frame remains live. The final RTS resumes the BAT calculation. */
static inline bool lud_frame(TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 static const uint8_t code[]={0x8a,0xc9,0x1a,0x90,0x02,0xa9,0x19,0xa6,0xbb,0x60};
 if(!c || c->sp!=0xe8u || !lub_post_product_frame(b)) return false;
 for(unsigned i=0;i<sizeof code;i++) if(!lub_eq(b,(uint16_t)(0xda04u+i),code[i])) return false;
 return true;
}
static inline bool lud_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cycles || !lud_frame(b,cpu) || (cpu->p&0x28u)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi;
 switch(c.pc) {
 case 0xda04: c.a=c.x; lub_nz(&c,c.a); ++c.pc; n=2; break;
 case 0xda05:
  c.p=(uint8_t)((c.p&~1u)|(c.a>=0x1au?1u:0u));
  lub_nz(&c,(uint8_t)(c.a-0x1au)); c.pc+=2; n=2; break;
 case 0xda07: c.pc=(c.p&1u)?0xda09u:0xda0bu; n=(c.p&1u)?2:4; break;
 case 0xda09: c.a=0x19; lub_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xda0b:
  if(!lub_r(b,0x20bb,&c.x)) return false;
  lub_nz(&c,c.x); c.pc+=2; n=4; break;
 case 0xda0d:
  if(!lub_r(b,0x21e9,&lo) || !lub_r(b,0x21ea,&hi) ||
    !((lo==0x8bu && hi==0xd9u) || (lo==0xa1u && hi==0xd9u) ||
      (lo==0xc9u && hi==0xd9u))) return false;
  c.sp+=2; c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
