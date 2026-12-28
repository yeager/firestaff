#ifndef THERON_V1_STARTUP_LOW_US_4B2F_H
#define THERON_V1_STARTUP_LOW_US_4B2F_H

#include "theron_v1_startup_low_us_4b23.h"

/* The zero flag selects $4B2F's two BSRs. The saved X and the far
 * gateway remain beneath the local calls. */
static inline bool theron_v1_startup_low_us_4b2f_frame(TheronV1SceneColdMappedBus *b)
{
 if(!b || !b->bound || b->mpr[5]!=0x70 ||
    (b->mpr[6]!=0x6a && b->mpr[6]!=0x69)) return false;
 TheronV1SceneColdMappedBus anchor=*b;
 anchor.mpr[6]=0x6a;
 return theron_v1_startup_low_us_4b23_frame(&anchor) &&
  lus_c12c_bytes(b,0x4b12,(const uint8_t[]){0xa9,1,0x20,0x0b,0x45,
      0x20,0xc2,0x43,0x20,0xae,0x48,1,0x60},13) &&
  lus_c12c_bytes(b,0x450b,(const uint8_t[]){0x08,0x48,0x18,0x65,0,
      0x53,0x40,0x68,0x28,0x60},10) &&
  lus_c12c_bytes(b,0x4b2f,(const uint8_t[]){0x44,0xe1,0x44,0x5e},4) &&
  lus_c12c_bytes(b,0x4b91,(const uint8_t[]){0xa9,8,0x20,1,0x45,0xa9,2,
      0x20,0xcd,0xba},10);
}

static inline bool theron_v1_startup_low_us_4b2f_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) ||
    !theron_v1_startup_low_us_4b2f_frame(b)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi,v;
 switch(c.pc) {
 case 0x4b2f: case 0x4b31: {
  if(c.sp!=0xe4) return false;
  uint16_t ret=c.pc+1u, dest=c.pc==0x4b2f?0x4b12u:0x4b91u;
  if(!lus_c12c_write(b,lus_c12c_stack(c.sp,0),(uint8_t)(ret>>8))) return false;
  --c.sp;
  if(!lus_c12c_write(b,lus_c12c_stack(c.sp,0),(uint8_t)ret)) return false;
  --c.sp; c.pc=dest; n=8; break;
 }
 case 0x4b12: if(c.sp!=0xe2 || !lus_c12c_word(b,0x21e3,0x4b30))
   return false;
  c.a=1; lus_c12c_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0x4b14:
  if(c.sp!=0xe2 || !lus_c12c_word(b,0x21e3,0x4b30)) return false;
  if(!lus_c12c_write(b,lus_c12c_stack(c.sp,0),0x4b)) return false;
  --c.sp; if(!lus_c12c_write(b,lus_c12c_stack(c.sp,0),0x16)) return false;
  --c.sp; c.pc=0x450b; n=7; break;
 case 0x4b17:
  if(c.sp!=0xe2 || !lus_c12c_word(b,0x21e3,0x4b30)) return false;
  if(!lus_c12c_write(b,lus_c12c_stack(c.sp,0),0x4b)) return false;
  --c.sp; if(!lus_c12c_write(b,lus_c12c_stack(c.sp,0),0x19)) return false;
  --c.sp; c.pc=0x43c2; n=7; break;
 case 0x43c2:
  if(c.sp!=0xe0 || !lus_c12c_word(b,0x21e1,0x4b19) ||
     !lus_c12c_read(b,0x27a1,&c.a)) return false;
  lus_c12c_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0x43c5:
  if(c.sp!=0xe0 || !lus_c12c_word(b,0x21e1,0x4b19) ||
     !lus_c12c_write(b,0x2007,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0x43c7:
  if(c.sp!=0xe0 || !lus_c12c_read(b,0x21e1,&lo) ||
     !lus_c12c_read(b,0x21e2,&hi) || (lo|((unsigned)hi<<8))!=0x4b19)
   return false;
  c.sp+=2; c.pc=0x4b1a; n=7; break;
 case 0x450b:
  if(c.sp!=0xe0 || !lus_c12c_word(b,0x21e1,0x4b16) ||
     !lus_c12c_write(b,lus_c12c_stack(c.sp,0),(uint8_t)(c.p|0x10))) return false;
  --c.sp; ++c.pc; n=3; break;
 case 0x450c:
  if(c.sp!=0xdf || !lus_c12c_write(b,lus_c12c_stack(c.sp,0),c.a)) return false;
  --c.sp; ++c.pc; n=3; break;
 case 0x450d: if(c.sp!=0xde) return false;
  c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0x450e: {
  if(c.sp!=0xde || !lus_c12c_read(b,0x2000,&v)) return false;
  unsigned sum=c.a+v+(c.p&1u); uint8_t old=c.a; c.a=(uint8_t)sum;
  c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    ((~(old^v)&(old^c.a)&0x80u)?0x40u:0u));
  lus_c12c_nz(&c,c.a); c.pc+=2; n=4; break;
 }
 case 0x4510:
  if(c.sp!=0xde || !theron_v1_scene_cold_bus_set_mpr(b,6,c.a)) return false;
  c.pc+=2; n=5; break;
 case 0x4512:
  if(c.sp!=0xde || !lus_c12c_read(b,0x21de,&c.a)) return false;
  ++c.sp; lus_c12c_nz(&c,c.a); ++c.pc; n=4; break;
 case 0x4513:
  if(c.sp!=0xdf || !lus_c12c_read(b,0x21df,&c.p)) return false;
  ++c.sp; ++c.pc; n=4; break;
 case 0x4514:
  if(c.sp!=0xe0 || !lus_c12c_read(b,0x21e1,&lo) ||
     !lus_c12c_read(b,0x21e2,&hi) || (lo|((unsigned)hi<<8))!=0x4b16)
   return false;
  c.sp+=2; c.pc=0x4b17; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
