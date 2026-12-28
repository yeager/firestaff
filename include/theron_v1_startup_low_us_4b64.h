#ifndef THERON_V1_STARTUP_LOW_US_4B64_H
#define THERON_V1_STARTUP_LOW_US_4B64_H
#include "theron_v1_startup_low_us_4b45.h"

/* The bitmap's zero-size continuation enters the sprite loop at $4B64
 * or $4B5F. Its saved X and outer return are still on the stack. */
static inline bool theron_v1_startup_low_us_4b64_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={1,0x70,0x6a,0x64,0x0f,0xfa,0xbd,0xb0,0x29,
   0x85,0x8a,0xbd,0xb4,0x29,0x85,0x8b,0xa0,0x4a,0xa9,7,0x44,0x32};
 if(!cpu || !cycles || (cpu->p&0x28u) ||
    !theron_v1_startup_low_us_4b45_bank_frame(b) ||
    !lus_c12c_bytes(b,0x4b5f,code,sizeof code) ||
    !lub_eq(b,0x21e5,0xff)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi,v;
 bool pre=c.pc==0x4b5f || c.pc==0x4b61 || c.pc==0x4b62 || c.pc==0x4b64;
 if(c.sp!=(pre?0xe4:0xe5)) return false;
 switch(c.pc) {
 case 0x4b5f: {
  uint8_t zp=(uint8_t)(0x70u+c.x);
  if(!lub_r(b,(uint16_t)(0x2000u|zp),&lo) ||
     !lub_r(b,(uint16_t)(0x2000u|(uint8_t)(zp+1u)),&hi) ||
     !lub_r(b,(uint16_t)(lo|((unsigned)hi<<8)),&v)) return false;
  c.a|=v; lub_nz(&c,c.a); c.pc+=2; n=7; break;
 }
 case 0x4b61:
  v=(uint8_t)((c.a>>1)|((c.p&1u)<<7));
  c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a=v; lub_nz(&c,c.a);
  ++c.pc; n=2; break;
 case 0x4b62: if(!lub_w(b,0x200f,0)) return false; c.pc+=2; n=4; break;
 case 0x4b64: if(!lusdt_pop(b,&c,&c.x)) return false;
  lub_nz(&c,c.x); ++c.pc; n=4; break;
 case 0x4b65: case 0x4b6a:
  if(!lub_r(b,(uint16_t)((c.pc==0x4b65?0x29b0u:0x29b4u)+c.x),&c.a)) return false;
  lub_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0x4b68: case 0x4b6d:
  if(!lub_w(b,c.pc==0x4b68?0x208a:0x208b,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0x4b6f: c.y=0x4a; lub_nz(&c,c.y); c.pc+=2; n=2; break;
 case 0x4b71: c.a=7; lub_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0x4b73:
  if(!lub_w(b,(uint16_t)(0x2100u|c.sp),0x4b)) return false;
  --c.sp; if(!lub_w(b,(uint16_t)(0x2100u|c.sp),0x74)) return false;
  --c.sp; c.pc=0x4ba7; n=8; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
