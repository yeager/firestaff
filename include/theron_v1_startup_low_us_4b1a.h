#ifndef THERON_V1_STARTUP_LOW_US_4B1A_H
#define THERON_V1_STARTUP_LOW_US_4B1A_H

#include "theron_v1_startup_low_us_4b2f.h"

/* The first bitmap call retains the $4B30 BSR return and saved X.
 * $48AE maps MPR5 before jumping to the bitmap body at $B9A3. */
static inline bool theron_v1_startup_low_us_4b1a_frame(TheronV1SceneColdMappedBus *b)
{
 return theron_v1_startup_low_us_4b2f_frame(b) &&
  b->mpr[6]==0x69 && b->mpr[5]==0x70 &&
  lus_c12c_word(b,0x21e3,0x4b30) &&
  lus_c12c_bytes(b,0x4b1a,(const uint8_t[]){0x20,0xae,0x48,1,0x60},5) &&
  lus_c12c_bytes(b,0x48ae,(const uint8_t[]){0xa9,8,0x20,1,0x45,0x4c,0xa3,0xb9},8) &&
  lus_c12c_bytes(b,0x4501,(const uint8_t[]){0x08,0x48,0x18,0x65,0,0x53,0x20,
      0x68,0x28,0x60},10) &&
  lus_c12c_bytes(b,0xb9a3,(const uint8_t[]){0x73,0xa7,0x20,0x09,0x2f,0x15,0,0x20,0x83,0x59},10);
}

static inline bool theron_v1_startup_low_us_4b1a_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) ||
    !theron_v1_startup_low_us_4b1a_frame(b)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi,v;
 switch(c.pc) {
 case 0x4b1a:
  if(c.sp!=0xe2 || !lus_c12c_write(b,lus_c12c_stack(c.sp,0),0x4b)) return false;
  --c.sp; if(!lus_c12c_write(b,lus_c12c_stack(c.sp,0),0x1c)) return false;
  --c.sp; c.pc=0x48ae; n=7; break;
 case 0x48ae:
  if(c.sp!=0xe0 || !lus_c12c_word(b,0x21e1,0x4b1c)) return false;
  c.a=8; lus_c12c_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0x48b0:
  if(c.sp!=0xe0 || !lus_c12c_word(b,0x21e1,0x4b1c) ||
     !lus_c12c_write(b,lus_c12c_stack(c.sp,0),0x48)) return false;
  --c.sp; if(!lus_c12c_write(b,lus_c12c_stack(c.sp,0),0xb2)) return false;
  --c.sp; c.pc=0x4501; n=7; break;
 case 0x4501:
  if(c.sp!=0xde || !lus_c12c_word(b,0x21df,0x48b2) ||
     !lus_c12c_write(b,lus_c12c_stack(c.sp,0),(uint8_t)(c.p|0x10))) return false;
  --c.sp; ++c.pc; n=3; break;
 case 0x4502:
  if(c.sp!=0xdd || !lus_c12c_write(b,lus_c12c_stack(c.sp,0),c.a)) return false;
  --c.sp; ++c.pc; n=3; break;
 case 0x4503: if(c.sp!=0xdc) return false;
  c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0x4504: {
  if(c.sp!=0xdc || !lus_c12c_read(b,0x2000,&v)) return false;
  unsigned sum=c.a+v+(c.p&1u); uint8_t old=c.a; c.a=(uint8_t)sum;
  c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    ((~(old^v)&(old^c.a)&0x80u)?0x40u:0u));
  lus_c12c_nz(&c,c.a); c.pc+=2; n=4; break;
 }
 case 0x4506:
  if(c.sp!=0xdc || !theron_v1_scene_cold_bus_set_mpr(b,5,c.a)) return false;
  c.pc+=2; n=5; break;
 case 0x4508:
  if(c.sp!=0xdc || !lus_c12c_read(b,0x21dd,&c.a)) return false;
  ++c.sp; lus_c12c_nz(&c,c.a); ++c.pc; n=4; break;
 case 0x4509:
  if(c.sp!=0xdd || !lus_c12c_read(b,0x21de,&c.p)) return false;
  ++c.sp; ++c.pc; n=4; break;
 case 0x450a:
  if(c.sp!=0xde || !lus_c12c_read(b,0x21df,&lo) ||
     !lus_c12c_read(b,0x21e0,&hi) || (lo|((unsigned)hi<<8))!=0x48b2)
   return false;
  c.sp+=2; c.pc=0x48b3; n=7; break;
 case 0x48b3:
  if(c.sp!=0xe0 || !lus_c12c_word(b,0x21e1,0x4b1c)) return false;
  c.pc=0xb9a3; n=4; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
