#ifndef THERON_V1_NATIVE_SCENE_US_B82C_H
#define THERON_V1_NATIVE_SCENE_US_B82C_H
#include "theron_v1_native_scene_us_b0b0.h"
/* The eighth descriptor's parser calls $B82C for an inline clip. */
static inline bool ub82_frame(TheronV1SceneColdMappedBus *b)
{
 return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
  b->mpr[2]==0x68 && b->mpr[3]>=0x68 && b->mpr[3]<=0x87 &&
  b->mpr[4]>=0x68 && b->mpr[4]<=0x87 &&
  b->mpr[5]==0x70 && b->mpr[6]==0x69 && b->mpr[7]==0 &&
  ((ub0_code(b,0xb0a9,(const uint8_t[]){0xf8,0xb7},2) &&
  ub0_code(b,0xa250,(const uint8_t[]){0x20,0x6b,0xb0,0x94,0xa0,0,0xff,0xf8,0xb7},9) &&
  ub0_code(b,0xb804,(const uint8_t[]){0x20,0xb0,0xb0,0,0x2c,0xb8},6) &&
  ub0_code(b,0xb82c,(const uint8_t[]){0x20,0xdf,0xc1,0x11,0x7e,0x10,0,0xd7,0x77,0x10,0x60},11) &&
  ub0_code(b,0x21f6,(const uint8_t[]){0x52,0xa2},2)) ||
   (ub0_code(b,0xb0a9,(const uint8_t[]){0x51,0xb8},2) &&
    ub0_code(b,0xa259,(const uint8_t[]){0x20,0x6b,0xb0,0x94,0xa0,0,1,0x51,0xb8},9) &&
    ub0_code(b,0xb85d,(const uint8_t[]){0x20,0xb0,0xb0,0,0x85,0xb8},6) &&
    ub0_code(b,0xb885,(const uint8_t[]){0x20,0xdf,0xc1,0xd7,0x77,0x10,0,0x11,0x7e,0x10,0x60},11) &&
    ub0_code(b,0x21f6,(const uint8_t[]){0x5b,0xa2},2))) &&
  ub0_code(b,0x21f3,(const uint8_t[]){0xef,0xb0},2) &&
  ub0_code(b,0x21f8,(const uint8_t[]){0xaa,0xb0,0,0,0x2c,0x42,0x76,0x40},8);
}
static inline bool ub82_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xf2 || !ub82_frame(b)) return false;
 TheronV1ColdCpu c=*cpu;
 if(c.pc==0xb82cu || c.pc==0xb885u) {
  if(!ub0_push(b,&c,0xb8) || !ub0_push(b,&c,c.pc==0xb82cu?0x2e:0x87)) return false;
  c.pc=0xc1df;
 } else if(c.pc==0xb836u || c.pc==0xb88fu) {
  uint8_t lo,hi;
  if(!ub00_pop(b,&c,&lo) || !ub00_pop(b,&c,&hi) || lo!=0xef || hi!=0xb0) return false;
  c.pc=0xb0f0;
 } else return false;
 *cpu=c; *cycles=7; return true;
}
#endif
