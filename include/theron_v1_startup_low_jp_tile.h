#ifndef THERON_V1_STARTUP_LOW_JP_TILE_H
#define THERON_V1_STARTUP_LOW_JP_TILE_H
#include "theron_v1_startup_low_jp_renderer.h"

/* The low-JP wrapper has its own saved registers and inline return.
 * The tile transfer writes main RAM and is clocked without a VDC wait. */
static inline bool gr_low_jp_frame(TheronV1SceneColdMappedBus *b,bool glyph_return)
{
 static const uint8_t outer[]={0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,
  0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
 static const uint8_t call[]={0x20,0x7d,0xa4,0x20,0x8c,0xa4};
 static const uint8_t code[]={0x73,0x8e,0x20,0x2c,0x2f,0x18,0x00,
  0x86,0x9d,0x84,0x9e,0xa5,0x07,0x80,0x95};
 if(!b || !b->bound || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
    b->mpr[2]!=0x68 || b->mpr[3]!=0x6f || b->mpr[5]!=0x71 ||
    b->mpr[6]!=0x6a || b->mpr[7]!=0 || !lus_eq(b,0x4036,0x4a) ||
    (glyph_return && (!lus_eq(b,0x21e7,0x51) || !lus_eq(b,0x21e8,0x5e))) ||
    !lus_eq(b,0x21eb,b->mpr[4]) || !lus_eq(b,0x21ec,0x70) ||

    (!lus_eq(b,0x2001,0xa2) && !lus_eq(b,0x2001,0xa9)) || !lus_eq(b,0x2002,0xda) ||
    !lus_eq(b,0x2003,0x3d) || !lus_eq(b,0x2004,0x5e)) return false;
 for(unsigned i=0;i<sizeof outer;i++) if(!lus_eq(b,(uint16_t)(0x21efu+i),outer[i])) return false;
 for(unsigned i=0;i<sizeof call;i++) if(!lus_eq(b,(uint16_t)(0x5e4fu+i),call[i])) return false;
 for(unsigned i=0;i<sizeof code;i++) if(!lus_eq(b,(uint16_t)(0xa47du+i),code[i])) return false;
 return true;
}
static inline bool theron_v1_startup_low_jp_tile_frame(TheronV1SceneColdMappedBus *b)
{ return gr_low_jp_frame(b,true); }
static inline bool theron_v1_startup_low_jp_tile_begin(TheronV1NativeLoadedTia *t,
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 if(!t || t->active || !c || (c->p&0x28u) || c->sp!=0xe6 || c->pc!=0xa47d ||
    (ratio!=3 && ratio!=12) || !theron_v1_startup_low_jp_tile_frame(b)) return false;
 *t=(TheronV1NativeLoadedTia){.src=0x208e,.dst=0x2f2c,.mode=3,
  .len=24,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
static inline bool theron_v1_startup_low_jp_tile_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xe6 ||
    !theron_v1_startup_low_jp_tile_frame(b)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 switch(c.pc) {
 case 0xa484: case 0xa486:
  if(!lus_w(b,c.pc==0xa484?0x209d:0x209e,c.pc==0xa484?c.x:c.y)) return false;
  c.pc+=2; n=4; break;
 case 0xa488: if(!lus_r(b,0x2007,&c.a)) return false;
  lus_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xa48a: c.pc=0xa421; n=4; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
