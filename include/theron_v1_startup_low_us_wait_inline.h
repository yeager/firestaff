#ifndef THERON_V1_STARTUP_LOW_US_WAIT_INLINE_H
#define THERON_V1_STARTUP_LOW_US_WAIT_INLINE_H
#include "theron_v1_startup_low_us_wait_zero.h"

/* After the zero-size helper restores the old ZP pointer, $490A
 * consumes and replaces the saved X before testing its sign. */
static inline bool lub_wait_inline_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t outer[]={0x27,0x46,0x6a,0x97,0xdb,0x7d,0x45,
  0x6f,0xce,0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,
  0x07,0x42,0x3f,0x40};
 static const uint8_t code[]={0xfa,0xda,0x30,0x09,0x20,0xdf,0xc1};
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[3]<0x68 || b->mpr[3]>0x87 || b->mpr[5]!=0x70 ||
    b->mpr[6]!=0x69 || b->mpr[7]!=0) return false;
 for(unsigned i=0;i<sizeof outer;i++)
  if(!lub_eq(b,(uint16_t)(0x21eau+i),outer[i])) return false;
 for(unsigned i=0;i<sizeof code;i++)
  if(!lub_eq(b,(uint16_t)(0x490au+i),code[i])) return false;
 if(!lub_eq(b,0x4917,0xfa) || !lub_eq(b,0x4918,0x60) ||
    !lub_eq(b,0xc1df,0x20) || !lub_word(b,0xc1e0,0x5983)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi;
 if((c.pc==0x490bu || c.pc==0x4918u) ? c.sp!=0xe9 : c.sp!=0xe8)
  return false;
 switch(c.pc) {
 case 0x490a: case 0x4917:
  ++c.sp; if(!lub_r(b,(uint16_t)(0x2100u|c.sp),&c.x)) return false;
  lub_nz(&c,c.x); ++c.pc; n=4; break;
 case 0x490b:
  if(!lub_wait_scan_push(b,&c,c.x)) return false;
  ++c.pc; n=3; break;
 case 0x490c:
  if(c.p&0x80u) { c.pc=0x4917; n=4; }
  else { c.pc+=2; n=2; } break;
 case 0x490e:
  if(!lub_wait_scan_push(b,&c,0x49) || !lub_wait_scan_push(b,&c,0x10))
   return false;
  c.pc=0xc1df; n=7; break;
 case 0x4918:
  if(!lub_r(b,0x21eau,&lo) || !lub_r(b,0x21ebu,&hi) ||
     (lo|((unsigned)hi<<8))!=0x4627u) return false;
  c.sp+=2; c.pc=0x4628; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
