#ifndef THERON_V1_STARTUP_LOW_US_4B8B_H
#define THERON_V1_STARTUP_LOW_US_4B8B_H
#include "theron_v1_startup_low_us_4b88_bitmap.h"

/* A clipped bitmap can resume one byte into its inline descriptor.
 * The resident instructions there share bytes with the normal descriptor. */
static inline bool theron_v1_startup_low_us_4b8b_frame(TheronV1SceneColdMappedBus *b)
{
 return theron_v1_startup_low_us_4b88_bitmap_frame(b) &&
  lus_c12c_bytes(b,0x4b8b,(const uint8_t[]){1,0x51,0x34,0x13,0x0e,0x60,
    0xa9,8,0x20,1,0x45,0xa9,2,0x20,0xcd,0xba},16) &&
  lus_c12c_bytes(b,0x4501,(const uint8_t[]){8,0x48,0x18,0x65,0,0x53,0x20,
    0x68,0x28,0x60},10);
}
static inline bool theron_v1_startup_low_us_4b8b_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) ||
    !theron_v1_startup_low_us_4b8b_frame(b)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi,v;
 bool mapper=c.pc>=0x4501 && c.pc<=0x450a;
 if(!mapper && c.sp!=(c.pc==0x4b8bu || c.pc==0x4b8du ||
                       c.pc==0x4b8fu || c.pc==0x4b92u?0xe5:0xe4)) return false;
 if(mapper && !lub_word(b,0x21e3,0x4b95)) return false;
 switch(c.pc) {
 case 0x4b8b: {
  uint8_t zp=(uint8_t)(0x51u+c.x);
  if(!lub_r(b,(uint16_t)(0x2000u|zp),&lo) ||
     !lub_r(b,(uint16_t)(0x2000u|(uint8_t)(zp+1u)),&hi) ||
     !lub_r(b,(uint16_t)(lo|((unsigned)hi<<8)),&v)) return false;
  c.a|=v; lub_nz(&c,c.a); c.pc+=2; n=7; break;
 }
 case 0x4b8d:
  if(!lub_r(b,(uint16_t)(0x2000u|(uint8_t)(0x13u+c.x)),&v)) return false;
  c.p=(uint8_t)((c.p&~0xc2u)|(v&0xc0u)|((c.a&v)?0u:2u));
  c.pc+=2; n=4; break;
 case 0x4b8f:
  if(!lub_r(b,0xa960,&v)) return false;
  c.p=(uint8_t)((c.p&~1u)|(v>>7)); v<<=1;
  if(!lub_w(b,0xa960,v)) return false;
  lub_nz(&c,v); c.pc+=3; n=6; break;
 case 0x4b92: if(!lusdt_push(b,&c,(uint8_t)(c.p|0x10))) return false;
  ++c.pc; n=3; break;
 case 0x4b93: if(!lusdt_jsr(b,&c,0x4501)) return false; n=7; break;
 case 0x4501: if(c.sp!=0xe2 || !lusdt_push(b,&c,(uint8_t)(c.p|0x10))) return false;
  ++c.pc; n=3; break;
 case 0x4502: if(c.sp!=0xe1 || !lusdt_push(b,&c,c.a)) return false;
  ++c.pc; n=3; break;
 case 0x4503: if(c.sp!=0xe0) return false;
  c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0x4504: if(c.sp!=0xe0 || !lub_r(b,0x2000,&v)) return false;
  lub_wait_scan_add(&c,v); c.pc+=2; n=4; break;
 case 0x4506: if(c.sp!=0xe0 || !theron_v1_scene_cold_bus_set_mpr(b,5,c.a)) return false;
  c.pc+=2; n=5; break;
 case 0x4508: if(c.sp!=0xe0 || !lusdt_pop(b,&c,&c.a)) return false;
  lub_nz(&c,c.a); ++c.pc; n=4; break;
 case 0x4509: if(c.sp!=0xe1 || !lusdt_pop(b,&c,&c.p)) return false;
  ++c.pc; n=4; break;
 case 0x450a:
  if(c.sp!=0xe2 || !lusdt_pop(b,&c,&lo) || !lusdt_pop(b,&c,&hi) ||
     (lo|((unsigned)hi<<8))!=0x4b95) return false;
  c.pc=0x4b96; n=7; break;
 case 0x4b96: c.a=2; lub_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0x4b98: if(!lusdt_jsr(b,&c,0xbacd)) return false; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
