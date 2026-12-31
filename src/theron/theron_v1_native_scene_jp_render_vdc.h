#ifndef THERON_V1_NATIVE_SCENE_JP_RENDER_VDC_H
#define THERON_V1_NATIVE_SCENE_JP_RENDER_VDC_H
#include "theron_v1_native_scene_jp_render_palette.h"
#include "theron_v1_lift_vdc.h"

/* $C758 composites two sets of eight VDC words using the banked palette. */
static inline bool jb29_render_vdc_dispatch(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,bool reference)
{
 static const uint8_t code[]={
  0x82,0xad,0x02,0x00,0x35,0x82,0xb4,0x62,0x19,0x00,0xa0,0x8d,
  0x02,0x00,0xad,0x03,0x00,0x35,0x82,0xb4,0x6a,0x19,0x00,0xa0,
  0x8d,0x03,0x00,0xe8,0xe0,0x08,0xd0,0xe1,0x82,0xad,0x02,0x00,
  0x35,0x82,0xb4,0x72,0x19,0x00,0xa0,0x8d,0x02,0x00,0xad,0x03,
  0x00,0x35,0x82,0xb4,0x7a,0x19,0x00,0xa0,0x8d,0x03,0x00,0xe8,
  0xe0,0x08,0xd0,0xe1,0x60,
 };
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xeau ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    (b->mpr[5]!=0x69 && b->mpr[5]!=0x71) || b->mpr[6]!=0x69 || b->mpr[7]!=0 ||
    !jb29_code(b,0x21ef,(const uint8_t[]){0x07,0xce,0x70,0x0e,0xa2},5) ||
    !jb29_code(b,0x21eb,(const uint8_t[]){0xd3,0xd0},2) ||
    !jb29_code(b,0xd0d1,(const uint8_t[]){0x20,0x58,0xc7},3) ||
    !jb29_code(b,0xc758,code,sizeof code)) return false;
 /* The live owner qualifies source, mappings, stack and CPU mode.
  * Bus callbacks retain ownership of VDC I/O. Validate the final RTS here. */
 if(!reference && cpu->pc>=0xc758u && cpu->pc<0xc798u)
  return theron_v1_lift_vdc_step(b,cpu,cycles);
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 if(c.pc==0xc798u) {
  if(!jb29_pop(b,&c,&lo) || !jb29_pop(b,&c,&hi) || lo!=0xd3 || hi!=0xd0) return false;
  c.pc=0xd0d4; n=7;
 } else {
  if(c.pc<0xc758u || c.pc>=0xc798u) return false;
  unsigned off=(c.pc-0xc758u)%0x20u;
  unsigned block=(c.pc-0xc758u)/0x20u;
  switch(off) {
  case 0: c.x=0; ++c.pc; n=2; break; /* CLX preserves flags. */
  case 1: case 14:
   if(!jb29_read(b,off==1u?2u:3u,&c.a)) return false;
   jb29_nz(&c,c.a); c.pc+=3; n=5; break;
  case 4: case 17:
   if(!jb29_read(b,(uint16_t)(0x2000u|(uint8_t)(0x82u+c.x)),&v)) return false;
   c.a&=v; jb29_nz(&c,c.a); c.pc+=2; n=4; break;
  case 6: case 19: {
   uint8_t base=(uint8_t)((block?0x72u:0x62u)+(off==19u?8u:0u));
   if(!jb29_read(b,(uint16_t)(0x2000u|(uint8_t)(base+c.x)),&c.y)) return false;
   jb29_nz(&c,c.y); c.pc+=2; n=4; break;
  }
  case 8: case 21:
   if(!jb29_read(b,(uint16_t)(0xa000u+c.y),&v)) return false;
   c.a|=v; jb29_nz(&c,c.a); c.pc+=3; n=5; break;
  case 11: case 24:
   if(!jb29_write(b,off==11u?2u:3u,c.a)) return false;
   c.pc+=3; n=5; break;
  case 27: ++c.x; jb29_nz(&c,c.x); ++c.pc; n=2; break;
  case 28:
   c.p=(uint8_t)((c.p&~1u)|(c.x>=8u)); jb29_nz(&c,(uint8_t)(c.x-8u));
   c.pc+=2; n=2; break;
  case 30: c.pc=(uint16_t)(c.pc+2u+(!(c.p&2u)?-31:0));
   n=!(c.p&2u)?4:2; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}
static inline bool jb29_render_vdc_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{ return jb29_render_vdc_dispatch(b,cpu,cycles,false); }
#ifdef THERON_TEST_VDC_REFERENCE
static inline bool jb29_render_vdc_reference_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{ return jb29_render_vdc_dispatch(b,cpu,cycles,true); }
#endif
#endif
