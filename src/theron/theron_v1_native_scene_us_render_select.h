#ifndef THERON_V1_NATIVE_SCENE_US_RENDER_SELECT_H
#define THERON_V1_NATIVE_SCENE_US_RENDER_SELECT_H
#include "theron_v1_native_scene_us_render_expand.h"

/* Select the live $D1xx record and patch the TII source operand. */
static inline bool ub0_render_select_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={
  0xae,0x27,0x27,0xec,0x28,0x27,0xf0,0x2c,0x8e,0x28,0x27,
  0xa9,0xbd,0xa0,0xd6,0xe0,0x00,0xf0,0x1b,0xbd,0xb2,0xd4,0xaa,
  0xbd,0x1a,0xd1,0x8d,0x1b,0xd0,0xbd,0x28,0xd1,0x8d,0x1c,0xd0,0x73
 };
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xeeu ||
    !ub0_render_clip_frame(b) ||
    !ub0_render_saved_code(b,0x21ef,(const uint8_t[]){0x07,0xce,0x70,0x1c,0xa2},5) ||
    !jb29_code(b,0xcff7,code,sizeof code) ||
    !jb29_code(b,0xd01d,(const uint8_t[]){0x2c,0x27,0x71,0x00},4)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
 switch(c.pc) {
 case 0xcff7:
  if(!jb29_read(b,0x2727,&c.x)) return false;
  jb29_nz(&c,c.x); c.pc+=3; n=5; break;
 case 0xcffa:
  if(!jb29_read(b,0x2728,&v)) return false;
  c.p=(uint8_t)((c.p&~1u)|(c.x>=v)); jb29_nz(&c,(uint8_t)(c.x-v));
  c.pc+=3; n=5; break;
 case 0xcffd: c.pc=(c.p&2u)?0xd02b:0xcfff; n=(c.p&2u)?4:2; break;
 case 0xcfff:
  if(!jb29_write(b,0x2728,c.x)) return false;
  c.pc+=3; n=5; break;
 case 0xd002: c.a=0xbd; jb29_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xd004: c.y=0xd6; jb29_nz(&c,c.y); c.pc+=2; n=2; break;
 case 0xd006:
  c.p|=1u; jb29_nz(&c,c.x); c.pc+=2; n=2; break;
 case 0xd008: c.pc=(c.p&2u)?0xd025:0xd00a; n=(c.p&2u)?4:2; break;
 case 0xd00a: case 0xd00e: case 0xd014:
  if(!jb29_read(b,(uint16_t)((c.pc==0xd00au?0xd4b2u:c.pc==0xd00eu?0xd11au:0xd128u)+c.x),&c.a)) return false;
  jb29_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xd00d: c.x=c.a; jb29_nz(&c,c.x); ++c.pc; n=2; break;
 case 0xd011: case 0xd017:
  if(!jb29_write(b,c.pc==0xd011u?0xd01b:0xd01c,c.a)) return false;
  c.pc+=3; n=5; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
