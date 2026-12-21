#ifndef THERON_V1_STARTUP_LOW_JP_PRODUCT_RETURN_H
#define THERON_V1_STARTUP_LOW_JP_PRODUCT_RETURN_H
#include "theron_v1_startup_low_jp_product_setup.h"
#include "theron_v1_native_loaded_entry.h"

/* $D9DC transfers four bytes in main RAM after the $59B9 return.
 * The saved X and the $D978 BSR frame remain below the transfer. */
static inline bool gr_low_jp_product_return_owns(TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c)
{
 static const uint8_t code[]={0x73,0x1a,0x20,0x0d,0x20,0x04,0x00,0xfa,
  0xbd,0x7f,0x29,0x85,0x11,0xbd,0x83,0x29,0x85,0x12,0x20,0xbd,0x5a};
 if(!c || (c->p&0x28u) || !gr_low_jp_return_outer(b) ||
    b->mpr[5]!=0x70u || !gr_code(b,0xd9dc,code,sizeof code) ||
    !(gr_word(b,0x21e9,0xd978u) ||
      (gr_word(b,0x21e9,0xd98eu) && gr_code(b,0xd98d,(const uint8_t[]){0x44,0x35},2)) ||
      (gr_word(b,0x21e9,0xd9b6u) && gr_code(b,0xd9b5,(const uint8_t[]){0x44,0x0d},2))) || !gr_word(b,0x21eb,0x4577u) ||
    !gr_word(b,0x21ed,0xdae8u)) return false;
 if(c->pc==0xd9dcu || c->pc==0xd9e3u) return c->sp==0xe7u;
 switch(c->pc) {
 case 0xd9e4: case 0xd9e7: case 0xd9e9: case 0xd9ec: case 0xd9ee:
  return c->sp==0xe8u;
 default: return false;
 }
}
static inline bool gr_low_jp_product_return_begin(TheronV1NativeLoadedTia *t,
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 if(!t || t->active || !c || c->pc!=0xd9dcu ||
    (ratio!=3u && ratio!=12u) || !gr_low_jp_product_return_owns(b,c)) return false;
 *t=(TheronV1NativeLoadedTia){.src=0x201a,.dst=0x200d,.mode=3,
  .len=4,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
static inline bool gr_low_jp_product_return_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cycles || !gr_low_jp_product_return_owns(b,cpu)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
 switch(c.pc) {
 case 0xd9e3:
  if(!gr_pop(b,&c,&c.x)) return false;
  gr_nz(&c,c.x); ++c.pc; n=4; break;
 case 0xd9e4: case 0xd9e9:
  if(!theron_v1_scene_cold_bus_read(b,(uint16_t)((c.pc==0xd9e4?0x297f:0x2983)+c.x),&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xd9e7: case 0xd9ec:
  v=c.pc==0xd9e7?0x11:0x12;
  if(!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2000u|v),c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xd9ee:
  if(!gr_jsr(b,&c,0x5abd)) return false;
  n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
