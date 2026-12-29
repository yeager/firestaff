#ifndef THERON_V1_NATIVE_SCENE_JP_RENDER_PALETTE_H
#define THERON_V1_NATIVE_SCENE_JP_RENDER_PALETTE_H
#include "theron_v1_native_scene_jp_render_display.h"

/* $C5A5 expands the selected bank's eight source entries in place. */
static inline bool jb29_render_palette_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={
  0x0f,0x27,0x38,0xa6,0x82,0xbd,0x00,0xa0,0x85,0x82,0xa6,0x83,
  0xbd,0x00,0xa0,0x85,0x83,0xa6,0x84,0xbd,0x00,0xa0,0x85,0x84,
  0xa6,0x85,0xbd,0x00,0xa0,0x85,0x85,0xa6,0x86,0xbd,0x00,0xa0,
  0x85,0x86,0xa6,0x87,0xbd,0x00,0xa0,0x85,0x87,0xa6,0x88,0xbd,
  0x00,0xa0,0x85,0x88,0xa6,0x89,0xbd,0x00,0xa0,0x85,0x89,0x60,
 };
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    (b->mpr[5]!=0x69 && b->mpr[5]!=0x71) || b->mpr[6]!=0x69 || b->mpr[7]!=0 ||
    !jb29_code(b,0x21ef,(const uint8_t[]){0x07,0xce,0x70,0x0e,0xa2},5) ||
    !jb29_code(b,0xc5a5,code,sizeof code) ||
    !jb29_code(b,0xd0ce,(const uint8_t[]){0x20,0xa5,0xc5,0x20,0x58,0xc7},6)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 if(c.pc==0xd0d1u) {
  if(c.sp!=0xecu) return false;
  if(!jb29_push(b,&c,0xd0) || !jb29_push(b,&c,0xd3)) return false;
  c.pc=0xc758; n=7;
 } else {
  if(c.sp!=0xeau || !jb29_code(b,0x21eb,(const uint8_t[]){0xd0,0xd0},2)) return false;
  if(c.pc>=0xc5a8u && c.pc<0xc5e0u) {
   unsigned d=c.pc-0xc5a8u, idx=d/7u, off=d%7u;
   if(idx>=8u) return false;
   if(off==0) {
    if(!jb29_read(b,(uint16_t)(0x2082u+idx),&c.x)) return false;
    jb29_nz(&c,c.x); c.pc+=2; n=4;
   } else if(off==2) {
    if(!jb29_read(b,(uint16_t)(0xa000u+c.x),&c.a)) return false;
    jb29_nz(&c,c.a); c.pc+=3; n=5;
   } else if(off==5) {
    if(!jb29_write(b,(uint16_t)(0x2082u+idx),c.a)) return false;
    c.pc+=2; n=4;
   } else return false;
  } else if(c.pc==0xc5a5u) {
   if(!jb29_read(b,0x2027,&v)) return false;
   bool take=!(v&1u); c.pc=take?0xc5e0:0xc5a8; n=take?8:6;
  } else if(c.pc==0xc5e0u) {
   if(!jb29_pop(b,&c,&lo) || !jb29_pop(b,&c,&hi) || lo!=0xd0 || hi!=0xd0) return false;
   c.pc=0xd0d1; n=7;
  } else return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
