#ifndef THERON_V1_STARTUP_LOW_US_WAIT_ZERO_H
#define THERON_V1_STARTUP_LOW_US_WAIT_ZERO_H
#include "theron_v1_startup_low_us_wait_scan.h"

/* A zero bitmap dimension copies the packed bytes back to the working
 * buffer, then uses the inline pointer helper to advance the caller. */
static inline bool lub_wait_zero_frame(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 static const uint8_t outer[]={0x27,0x46,0x6a,0x97,0xdb,0x7d,0x45,
  0x6f,0xce,0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,
  0x07,0x42,0x3f,0x40};
 if(!b || !b->bound || !c || (c->p&0x28u) || b->mpr[0]!=0xff ||
    b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 || b->mpr[3]<0x68 ||
    b->mpr[3]>0x87 || b->mpr[5]!=0x70 || b->mpr[6]!=0x69 ||
    b->mpr[7]!=0) return false;
 for(unsigned i=0;i<sizeof outer;i++)
  if(!lub_eq(b,(uint16_t)(0x21eau+i),outer[i])) return false;
 return lub_wait_scan_hash(b,0x59a5,22,UINT32_C(0xf736c13b)) &&
        lub_eq(b,0xba08,0x73) && lub_word(b,0xba09,0x2f09) &&
        lub_word(b,0xba0b,0x20a7) && lub_word(b,0xba0d,0x0015) &&
        lub_eq(b,0xba0f,0xa9) && lub_eq(b,0xba10,6) &&
        lub_eq(b,0xba11,0x4c) && lub_word(b,0xba12,0x59a5);
}
static inline bool lub_wait_zero_tii(TheronV1NativeLoadedTia *t,
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 if(!t || t->active || (ratio!=3 && ratio!=12) || !lub_wait_zero_frame(b,c) ||
    c->pc!=0xba08 || c->sp!=0xe6 || !lub_word(b,0x2001,0x4904)) return false;
 *t=(TheronV1NativeLoadedTia){.src=0x2f09,.dst=0x20a7,.mode=3,
  .len=21,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
static inline bool lub_wait_zero_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cycles || !lub_wait_zero_frame(b,cpu)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi,v;
 if(c.pc==0xba0f || c.pc==0xba11) {
  if(c.sp!=0xe6 || !lub_word(b,0x2001,0x4904)) return false;
  if(c.pc==0xba0f) { c.a=6; lub_nz(&c,c.a); c.pc+=2; n=2; }
  else { c.pc=0x59a5; n=4; }
 } else {
  uint8_t sp=c.pc<=0x59b2?0xe6:c.pc<=0x59b5?0xe7:0xe8;
  if(c.pc<0x59a5 || c.pc>0x59b8 || c.sp!=sp) return false;
  if(c.pc<=0x59b2 && !lub_word(b,0x2001,0x4904)) return false;
  switch(c.pc) {
  case 0x59a5: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 0x59a6:
   if(!lub_r(b,0x2001,&v)) return false;
   lub_wait_scan_add(&c,v); c.pc+=2; n=4; break;
  case 0x59a8: if(!lub_w(b,0x2003,c.a)) return false; c.pc+=2; n=4; break;
  case 0x59aa:
   if(!(c.p&1u)) { c.pc=0x59ae; n=4; } else { c.pc+=2; n=2; } break;
  case 0x59ac:
   if(!lub_r(b,0x2002,&v)) return false;
   ++v; if(!lub_w(b,0x2002,v)) return false;
   lub_nz(&c,v); c.pc+=2; n=6; break;
  case 0x59ae: if(!lub_r(b,0x2002,&c.a)) return false;
   lub_nz(&c,c.a); c.pc+=2; n=4; break;
  case 0x59b0: if(!lub_w(b,0x2004,c.a)) return false; c.pc+=2; n=4; break;
  case 0x59b2: case 0x59b5:
   ++c.sp; if(!lub_r(b,(uint16_t)(0x2100u|c.sp),&c.a)) return false;
   lub_nz(&c,c.a); ++c.pc; n=4; break;
  case 0x59b3: case 0x59b6:
   if(!lub_w(b,c.pc==0x59b3?0x2001:0x2002,c.a)) return false;
   c.pc+=2; n=4; break;
  case 0x59b8:
   if(!lub_r(b,0x2003,&lo) || !lub_r(b,0x2004,&hi) ||
      (lo|((unsigned)hi<<8))!=0x490a) return false;
   c.pc=0x490a; n=7; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}
#endif
