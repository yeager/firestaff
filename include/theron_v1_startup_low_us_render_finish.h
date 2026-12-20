#ifndef THERON_V1_STARTUP_LOW_US_RENDER_FINISH_H
#define THERON_V1_STARTUP_LOW_US_RENDER_FINISH_H
#include "theron_v1_startup_low_us_glyph_copy.h"

/* Restore the saved video bytes, then clock the wrapper's transfer.
 * The saved mapper and outer caller remain live until the following PLA. */
static inline bool lus_render_finish_frame(TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c)
{
 static const uint8_t code[]={0x68,0x85,0x9f,0x68,0x8d,0x73,0x28,
  0xa2,0x05,0x73,0x09,0x2f,0x8e,0x20,0x18,0x00,0x68,0x53,0x10,
  0x68,0x53,0x20,0x8a,0x4c,0xa5,0x59};
 if(!c || (c->p&0x28u) || !lus_copy_outer(b)) return false;
 for(unsigned i=0;i<sizeof code;i++)
  if(!lus_eq(b,(uint16_t)(0x5e7bu+i),code[i])) return false;
 return true;
}
static inline bool lus_render_finish_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cycles || !lus_render_finish_frame(b,cpu)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 switch(c.pc) {
 case 0x5e7b:
  if(c.sp!=0xe8u || !lus_pop(b,&c,&c.a)) return false;
  lus_nz(&c,c.a); ++c.pc; n=4; break;
 case 0x5e7c:
  if(c.sp!=0xe9u || !lus_w(b,0x209f,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0x5e7e:
  if(c.sp!=0xe9u || !lus_pop(b,&c,&c.a)) return false;
  lus_nz(&c,c.a); ++c.pc; n=4; break;
 case 0x5e7f:
  if(c.sp!=0xeau || !lus_w(b,0x2873,c.a)) return false;
  c.pc+=3; n=5; break;
 case 0x5e82:
  if(c.sp!=0xeau) return false;
  c.x=5; lus_nz(&c,c.x); c.pc+=2; n=2; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
static inline bool lus_render_finish_tii(TheronV1NativeLoadedTia *t,
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 if(!t || t->active || !c || c->pc!=0x5e84u || c->sp!=0xeau ||
    (ratio!=3u && ratio!=12u) || !lus_render_finish_frame(b,c)) return false;
 *t=(TheronV1NativeLoadedTia){.src=0x2f09,.dst=0x208e,.mode=3,
  .len=24,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
#endif
