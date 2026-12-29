#ifndef THERON_V1_NATIVE_SCENE_US_RENDER_EXPAND_H
#define THERON_V1_NATIVE_SCENE_US_RENDER_EXPAND_H
#include "theron_v1_native_scene_us_render_output.h"

/* $CFC0 expands the packed nibbles into the live $2EFD output buffer. */
static inline bool ub0_render_expand_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={
  0xae,0x9d,0x27,0x30,0x32,0xec,0x9e,0x27,0xf0,0x2d,0x8e,0x9e,0x27,
  0x86,0x33,0xa9,0x10,0x85,0xc4,0xc2,0xa6,0x33,0xbd,0x60,0xcf,
  0x0a,0x0a,0x0a,0x0a,0x85,0x32,0xae,0x9d,0x27,0xbd,0x60,0xcf,
  0x05,0x32,0x99,0xfd,0x2e,0xe8,0xc8,0x98,0x29,0x0f,0xd0,0xf1,
  0xe6,0x33,0xc0,0x00,0xd0,0xdd
 };
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xeeu ||
    !ub0_render_clip_frame(b) ||
    !ub0_render_saved_code(b,0x21ef,(const uint8_t[]){0x07,0xce,0x70,0x1c,0xa2},5) ||
    !jb29_code(b,0xcfc0,code,sizeof code)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
 switch(c.pc) {
 case 0xcfc0: case 0xcfdf:
  if(!jb29_read(b,0x279d,&c.x)) return false;
  jb29_nz(&c,c.x); c.pc+=3; n=5; break;
 case 0xcfc3: c.pc=(c.p&0x80u)?0xcff7:0xcfc5; n=(c.p&0x80u)?4:2; break;
 case 0xcfc5:
  if(!jb29_read(b,0x279e,&v)) return false;
  c.p=(uint8_t)((c.p&~1u)|(c.x>=v)); jb29_nz(&c,(uint8_t)(c.x-v));
  c.pc+=3; n=5; break;
 case 0xcfc8: c.pc=(c.p&2u)?0xcff7:0xcfca; n=(c.p&2u)?4:2; break;
 case 0xcfca:
  if(!jb29_write(b,0x279e,c.x)) return false;
  c.pc+=3; n=5; break;
 case 0xcfcd:
  if(!jb29_write(b,0x2033,c.x)) return false;
  c.pc+=2; n=4; break;
 case 0xcfcf: c.a=0x10; jb29_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xcfd1: case 0xcfdd: case 0xcff1: {
  uint16_t a=c.pc==0xcfd1u?0x20c4u:c.pc==0xcfddu?0x2032u:0x2033u;
  v=c.a;
  if(c.pc==0xcff1u) {
   if(!jb29_read(b,a,&v)) return false;
   ++v; jb29_nz(&c,v);
  }
  if(!jb29_write(b,a,v)) return false;
  c.pc+=2; n=c.pc==0xcff3u?6:4; break;
 }
 case 0xcfd3: c.x=0; ++c.pc; n=2; break;
 case 0xcfd4:
  if(!jb29_read(b,0x2033,&c.x)) return false;
  jb29_nz(&c,c.x); c.pc+=2; n=4; break;
 case 0xcfd6: case 0xcfe2:
  if(!jb29_read(b,(uint16_t)(0xcf60u+c.x),&c.a)) return false;
  jb29_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xcfd9: case 0xcfda: case 0xcfdb: case 0xcfdc:
  c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
  jb29_nz(&c,c.a); ++c.pc; n=2; break;
 case 0xcfe5:
  if(!jb29_read(b,0x2032,&v)) return false;
  c.a|=v; jb29_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xcfe7:
  if(!jb29_write(b,(uint16_t)(0x2efdu+c.y),c.a)) return false;
  c.pc+=3; n=5; break;
 case 0xcfea: ++c.x; jb29_nz(&c,c.x); ++c.pc; n=2; break;
 case 0xcfeb: ++c.y; jb29_nz(&c,c.y); ++c.pc; n=2; break;
 case 0xcfec: c.a=c.y; jb29_nz(&c,c.a); ++c.pc; n=2; break;
 case 0xcfed: c.a&=15u; jb29_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xcfef: c.pc=!(c.p&2u)?0xcfe2:0xcff1; n=!(c.p&2u)?4:2; break;
 case 0xcff3:
  c.p=(uint8_t)((c.p&~1u)|1u); jb29_nz(&c,c.y); c.pc+=2; n=2; break;
 case 0xcff5: c.pc=!(c.p&2u)?0xcfd4:0xcff7; n=!(c.p&2u)?4:2; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
