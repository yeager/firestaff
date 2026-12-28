#ifndef THERON_V1_STARTUP_LOW_US_4B45_H
#define THERON_V1_STARTUP_LOW_US_4B45_H
#include "theron_v1_startup_low_us_4b33.h"

/* The sprite loop can remap MPR6 while retaining the same low-US caller. */
static inline bool theron_v1_startup_low_us_4b45_bank_frame(
 TheronV1SceneColdMappedBus *b)
{
 if(!b || !b->bound || !lub_word(b,0x21e6,0x4627)) return false;
 TheronV1SceneColdMappedBus view=*b;
 view.mpr[6]=0x69;
 return theron_v1_startup_low_us_4b33_frame(&view) &&
  lus_c12c_bytes(b,0x4b45,(const uint8_t[]){0xfa,0xda,0xbd,0x64,0x29,0xf0,
    0x10,0xa9,1,0x20,0x0b,0x45,0x20,0xdf,0xc1,0xc3,0x74,9,0xa2,0x70,
    0x6a,0x80,8,0x20,0xae,0x48},26) &&
  lus_c12c_bytes(b,0x450b,(const uint8_t[]){8,0x48,0x18,0x65,0,0x53,0x40,
    0x68,0x28,0x60},10) &&
  lus_c12c_bytes(b,0x48ae,(const uint8_t[]){0xa9,8,0x20,1,0x45,0x4c,0xa3,0xb9},8) &&
  lus_c12c_bytes(b,0x4501,(const uint8_t[]){8,0x48,0x18,0x65,0,0x53,0x20,
    0x68,0x28,0x60},10);
}
/* Fallthrough after the bank change and the zero-sprite bitmap branch. */
static inline bool theron_v1_startup_low_us_4b45_tail_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) ||
    !theron_v1_startup_low_us_4b45_bank_frame(b) || cpu->sp!=0xe4)
  return false;
 TheronV1ColdCpu c=*cpu;
 if(c.pc==0x4b51) {
  uint8_t base;
  if(!lub_r(b,0x2000,&base) || b->mpr[6]!=(uint8_t)(base+1u) ||
     !lusdt_jsr(b,&c,0xc1df)) return false;
 } else if(c.pc==0x4b5c) {
  if(!lusdt_jsr(b,&c,0x48ae)) return false;
 } else return false;
 *cpu=c; *cycles=7; return true;
}
/* Handles the bank subroutine and the alternate bitmap wrapper through its
 * jump to $B9A3. The bitmap body needs the $4B5E caller frame. */
static inline bool theron_v1_startup_low_us_4b45_bank_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) ||
    !theron_v1_startup_low_us_4b45_bank_frame(b)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 bool sprite=c.pc>=0x450b && c.pc<=0x4514;
 bool bitmap=(c.pc>=0x4501 && c.pc<=0x450a) ||
             c.pc==0x48ae || c.pc==0x48b0 || c.pc==0x48b3;
 if(!sprite && !bitmap) return false;
 if(sprite && !lub_word(b,0x21e3,0x4b50)) return false;
 if(bitmap && !lub_word(b,0x21e3,0x4b5e)) return false;
 uint8_t base;
 if(!lub_r(b,0x2000,&base)) return false;
 uint8_t mapped=(uint8_t)(base+(sprite?1u:8u));
 if(c.pc==0x48ae || c.pc==0x48b0 || c.pc==0x4501 || c.pc==0x4502 ||
    c.pc==0x4503 || c.pc==0x4504 || c.pc==0x4506 ||
    c.pc==0x450b || c.pc==0x450c || c.pc==0x450d || c.pc==0x450e || c.pc==0x4510) {
  if(b->mpr[sprite?6:5]!=(sprite?0x69:0x70)) return false;
 } else if(b->mpr[sprite?6:5]!=mapped) return false;
 switch(c.pc) {
 case 0x48ae: if(c.sp!=0xe2) return false;
  c.a=8; lub_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0x48b0: if(c.sp!=0xe2 || !lusdt_jsr(b,&c,0x4501)) return false;
  n=7; break;
 case 0x48b3: if(c.sp!=0xe2 || !lub_word(b,0x21e1,0x48b2)) return false;
  c.pc=0xb9a3; n=4; break;
 case 0x4501: case 0x450b: {
  uint8_t sp=sprite?0xe2:0xe0;
  if(c.sp!=sp || !lusdt_push(b,&c,(uint8_t)(c.p|0x10))) return false;
  ++c.pc; n=3; break;
 }
 case 0x4502: case 0x450c:
  if(c.sp!=(sprite?0xe1:0xdf) || !lusdt_push(b,&c,c.a)) return false;
  ++c.pc; n=3; break;
 case 0x4503: case 0x450d:
  if(c.sp!=(sprite?0xe0:0xde)) return false;
  c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0x4504: case 0x450e: {
  if(c.sp!=(sprite?0xe0:0xde)) return false;
  v=base; uint8_t old=c.a; unsigned sum=c.a+v+(c.p&1u); c.a=(uint8_t)sum;
  c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    ((~(old^v)&(old^c.a)&0x80u)?0x40u:0u));
  lub_nz(&c,c.a); c.pc+=2; n=4; break;
 }
 case 0x4506: case 0x4510:
  if(c.sp!=(sprite?0xe0:0xde) || c.a!=mapped ||
     !theron_v1_scene_cold_bus_set_mpr(b,sprite?6:5,c.a)) return false;
  c.pc+=2; n=5; break;
 case 0x4508: case 0x4512:
  if(c.sp!=(sprite?0xe0:0xde) || !lusdt_pop(b,&c,&c.a)) return false;
  lub_nz(&c,c.a); ++c.pc; n=4; break;
 case 0x4509: case 0x4513:
  if(c.sp!=(sprite?0xe1:0xdf) || !lusdt_pop(b,&c,&c.p)) return false;
  ++c.pc; n=4; break;
 case 0x450a: case 0x4514:
  if(c.sp!=(sprite?0xe2:0xe0) || !lusdt_pop(b,&c,&lo) ||
     !lusdt_pop(b,&c,&hi) ||
     (lo|((unsigned)hi<<8))!=(sprite?0x4b50u:0x48b2u)) return false;
  c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
