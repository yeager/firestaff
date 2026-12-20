#ifndef THERON_V1_STARTUP_LOW_JP_PRODUCT_SETUP_H
#define THERON_V1_STARTUP_LOW_JP_PRODUCT_SETUP_H
#include "theron_v1_startup_low_jp_slot_render.h"

/* $D977 calls the coordinate setup with the inline helper's fixed return
 * still on the stack. Stop before the separate $59B9 multiplication. */
static inline bool gr_low_jp_product_setup_owns(TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c)
{
 static const uint8_t call[]={0x44,0x4b};
 static const uint8_t code[]={0x18,0x65,0xbb,0xaa,0xbd,0x77,0x29,0x85,0x14,
  0xbd,0x7b,0x29,0x85,0x15,0xda,0xa9,0x19,0x85,0x16,0x64,0x17,0x20,0xb9,0x59};
 if(!c || (c->p&0x28u) || !gr_low_jp_return_outer(b) ||
    b->mpr[5]!=0x70u || !gr_code(b,0xd977,call,sizeof call) ||
    !gr_code(b,0xd9c4,code,sizeof code) || !gr_word(b,0x21eb,0x4577u) ||
    !gr_word(b,0x21ed,0xdae8u)) return false;
 if(c->pc==0xd977u || c->pc==0xd98du || c->pc==0xd9b5u)
  return c->sp==0xeau && gr_code(b,0xd98d,(const uint8_t[]){0x44,0x35},2) &&
   gr_code(b,0xd9b5,(const uint8_t[]){0x44,0x0d},2);
 if(c->pc>=0xd9c4u && c->pc<=0xd9d2u)
  return c->sp==0xe8u && (gr_word(b,0x21e9,0xd978u) ||
   (gr_word(b,0x21e9,0xd98eu) && gr_code(b,0xd98d,(const uint8_t[]){0x44,0x35},2)) ||
   (gr_word(b,0x21e9,0xd9b6u) && gr_code(b,0xd9b5,(const uint8_t[]){0x44,0x0d},2)));
 if(c->pc>=0xd9d3u && c->pc<=0xd9d9u)
  return c->sp==0xe7u && (gr_word(b,0x21e9,0xd978u) ||
   (gr_word(b,0x21e9,0xd98eu) && gr_code(b,0xd98d,(const uint8_t[]){0x44,0x35},2)) ||
   (gr_word(b,0x21e9,0xd9b6u) && gr_code(b,0xd9b5,(const uint8_t[]){0x44,0x0d},2)));
 return false;
}
static inline bool gr_low_jp_product_setup_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cycles || !gr_low_jp_product_setup_owns(b,cpu)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
 switch(c.pc) {
 case 0xd977: case 0xd98d: case 0xd9b5:
  if(!gr_push(b,&c,0xd9) || !gr_push(b,&c,c.pc==0xd977?0x78:c.pc==0xd98d?0x8e:0xb6)) return false;
  c.pc=0xd9c4; n=8; break;
 case 0xd9c4: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0xd9c5:
  if(!theron_v1_scene_cold_bus_read(b,0x20bb,&v)) return false;
  gr_adc(&c,v); c.pc+=2; n=4; break;
 case 0xd9c7: c.x=c.a; gr_nz(&c,c.x); ++c.pc; n=2; break;
 case 0xd9c8: case 0xd9cd:
  if(!theron_v1_scene_cold_bus_read(b,(uint16_t)((c.pc==0xd9c8?0x2977:0x297b)+c.x),&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xd9cb: case 0xd9d0: case 0xd9d5:
  if(!theron_v1_scene_cold_bus_write(b,c.pc==0xd9cb?0x2014:c.pc==0xd9d0?0x2015:0x2016,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xd9d2: if(!gr_push(b,&c,c.x)) return false; ++c.pc; n=3; break;
 case 0xd9d3: c.a=0x19; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xd9d7:
  if(!theron_v1_scene_cold_bus_write(b,0x2017,0)) return false;
  c.pc+=2; n=4; break;
 case 0xd9d9:
  if(!gr_jsr(b,&c,0x59b9)) return false;
  n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
