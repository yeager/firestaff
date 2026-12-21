#ifndef THERON_V1_STARTUP_LOW_US_GLYPH_COPY_H
#define THERON_V1_STARTUP_LOW_US_GLYPH_COPY_H
#include "theron_v1_startup_low_us_renderer.h"

/* The low-US glyph uses the same 24-byte transfer as the ground glyph,
 * with a different live caller stack. The transfer is clocked by the bridge. */
static inline bool lus_copy_outer(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t outer[]={0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,
  0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
 static const uint8_t code[]={0x73,0x8e,0x20,0x09,0x2f,0x18,0x00,
  0x86,0x9d,0x84,0x9e,0xa5,0x07,0x80,0x8b};
 if(!b || !b->bound || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
    b->mpr[2]!=0x68 || b->mpr[3]!=0x6f || b->mpr[5]!=0x71 ||
    b->mpr[6]!=0x6a || b->mpr[7]!=0 || !lus_eq(b,0x4036,0x50) ||
    !lus_eq(b,0x21eb,0x70) || (!lus_eq(b,0x2001,0xb5) && !lus_eq(b,0x2001,0xbc)) ||
    !lus_eq(b,0x2002,0xda) || !lus_eq(b,0x2003,0x63) ||
    !lus_eq(b,0x2004,0x5e)) return false;
 for(unsigned i=0;i<sizeof outer;i++) if(!lus_eq(b,(uint16_t)(0x21efu+i),outer[i])) return false;
 for(unsigned i=0;i<sizeof code;i++) if(!lus_eq(b,(uint16_t)(0xa30au+i),code[i])) return false;
 return true;
}
static inline bool lus_copy_frame(TheronV1SceneColdMappedBus *b)
{
 return lus_copy_outer(b) && lus_eq(b,0x21e7,0x77) && lus_eq(b,0x21e8,0x5e);
}
static inline bool theron_v1_startup_low_us_copy_begin(TheronV1NativeLoadedTia *t,
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 if(!t || t->active || !c || (c->p&0x28u) || c->pc!=0xa30au ||
    c->sp!=0xe6u || (ratio!=3u && ratio!=12u) || !lus_copy_frame(b)) return false;
 *t=(TheronV1NativeLoadedTia){.src=0x208e,.dst=0x2f09,.mode=3,
     .len=24,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
static inline bool theron_v1_startup_low_us_copy_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xe6u || !lus_copy_frame(b))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 switch(c.pc) {
 case 0xa311: case 0xa313:
  if(!lus_w(b,c.pc==0xa311?0x209d:0x209e,c.pc==0xa311?c.x:c.y)) return false;
  c.pc+=2; n=4; break;
 case 0xa315:
  if(!lus_r(b,0x2007,&c.a)) return false;
  lus_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xa317: c.pc=0xa2a4; n=4; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
