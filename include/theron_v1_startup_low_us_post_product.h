#ifndef THERON_V1_STARTUP_LOW_US_POST_PRODUCT_H
#define THERON_V1_STARTUP_LOW_US_POST_PRODUCT_H
#include "theron_v1_startup_low_us_product.h"

static inline bool lub_post_product_frame(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t code[]={0x73,0x1a,0x20,0x0d,0x20,0x04,0x00,0xfa,
  0xbd,0x80,0x29,0x85,0x11,0xbd,0x84,0x29,0x85,0x12,0x20,0xbf,0x5a};
 if(!lub_frame(b,3) || b->mpr[5]!=0x70u) return false;
 for(unsigned i=0;i<sizeof code;i++) if(!lub_eq(b,(uint16_t)(0xd9efu+i),code[i])) return false;
 return lub_word(b,0x21e9,0xd98bu) || lub_word(b,0x21e9,0xd9a1u) ||
        lub_word(b,0x21e9,0xd9c9u);
}
static inline bool lub_post_product_tii(TheronV1NativeLoadedTia *t,
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 if(!t || t->active || !c || c->pc!=0xd9efu || c->sp!=0xe7u ||
    (ratio!=3u && ratio!=12u) || !lub_post_product_frame(b)) return false;
 *t=(TheronV1NativeLoadedTia){.src=0x201a,.dst=0x200d,.mode=3,
     .len=4,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
static inline bool lub_post_product_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || !lub_post_product_frame(b)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi;
 if(c.sp!=(c.pc==0xd9f6u?0xe7u:0xe8u)) return false;
 switch(c.pc) {
 case 0xd9f6:
  if(!lub_r(b,0x21e8,&c.x)) return false;
  ++c.sp; ++c.pc; lub_nz(&c,c.x); n=4; break;
 case 0xd9f7: case 0xd9fc:
  if(!lub_r(b,(uint16_t)((c.pc==0xd9f7u?0x2980u:0x2984u)+c.x),&c.a)) return false;
  lub_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xd9fa: case 0xd9ff:
  if(!lub_w(b,c.pc==0xd9fau?0x2011u:0x2012u,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xda01:
  lo=0x03; hi=0xdau;
  if(!lub_w(b,(uint16_t)(0x2100u|c.sp),hi) ||
     !lub_w(b,(uint16_t)(0x2100u|(uint8_t)(c.sp-1u)),lo)) return false;
  c.sp-=2; c.pc=0x5abfu; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
