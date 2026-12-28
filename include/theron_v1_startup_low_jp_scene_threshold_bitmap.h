#ifndef THERON_V1_STARTUP_LOW_JP_SCENE_THRESHOLD_BITMAP_H
#define THERON_V1_STARTUP_LOW_JP_SCENE_THRESHOLD_BITMAP_H
#include "theron_v1_startup_low_jp_scene_threshold_mapper.h"

/* The bitmap receives either threshold JSR return as its inline descriptor.
 * The outer scene return remains on the hardware stack throughout. */
static inline bool gr_low_jp_scene_alt_root(TheronV1SceneColdMappedBus *b,
 uint16_t *root)
{
 if(!b || !root || !gr_low_jp_scene_threshold_outer(b)) return false;
 static const uint16_t roots[]={0x4bf7u,0x4c50u,0x4bffu,0x4c18u,0x4c2cu,0x4c34u};
 for(unsigned i=0;i<sizeof roots/sizeof roots[0];i++)
  if(gr_word(b,0x21e1u,roots[i]) || gr_word(b,0x2001u,roots[i])) {
   *root=roots[i]; return true;
  }
 return false;
}
static inline bool gr_low_jp_scene_alt_word(TheronV1SceneColdMappedBus *b,
 uint16_t addr)
{
 uint16_t root;
 if(!gr_low_jp_scene_alt_root(b,&root)) return false;
 return gr_word(b,addr,root);
}
static inline bool gr_low_jp_scene_alt_draw_bitmap_frame(TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c)
{
 static const uint8_t code[]={0x73,0xa7,0x20,0x2c,0x2f,0x15,0x00,0x20,0x81,0x59};
 if(!c || (c->p&0x28u) || !gr_low_jp_draw_mapper_frame(b) ||
    b->mpr[5]!=0x70u || !gr_code(b,0xb920u,code,sizeof code) ||
    !gr_word(b,0x21e6u,0x4621u) ||
    !gr_low_jp_scene_threshold_outer(b)) return false;
 return (c->pc==0xb920u || c->pc==0xb927u) &&
   c->sp==0xe0u && gr_low_jp_scene_alt_word(b,0x21e1u);
}
static inline bool gr_low_jp_scene_alt_draw_bitmap_tii(TheronV1NativeLoadedTia *t,
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 if(!t || t->active || (ratio!=3u && ratio!=12u) ||
    !gr_low_jp_scene_alt_draw_bitmap_frame(b,c) || c->pc!=0xb920u) return false;
 *t=(TheronV1NativeLoadedTia){.src=0x20a7,.dst=0x2f2c,.mode=3,
  .len=21,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
static inline bool gr_low_jp_scene_alt_draw_bitmap_call(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *c,unsigned *cycles)
{
 if(!cycles || !gr_low_jp_scene_alt_draw_bitmap_frame(b,c) || c->pc!=0xb927u ||
    !gr_jsr(b,c,0x5981u)) return false;
 *cycles=7; return true;
}
/* $5981 consumes both the bitmap JSR and its enclosing return.
 * The $4B0C BSR introduces one extra word on one path. */
static inline bool gr_low_jp_scene_alt_draw_inline_frame(
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 static const uint8_t code[]={0xfa,0x7a,0xe8,0xd0,0x01,0xc8,0x86,0x03,
  0x84,0x04,0xa6,0x01,0xa4,0x02,0x68,0x85,0x01,0x68,0x85,0x02,
  0x5a,0xda,0xa0,0x01,0xb1,0x01,0xaa,0xc8,0xb1,0x01,0xa8,0x6c,0x03,0x20};
 if(!c || (c->p&0x28u) || !gr_low_jp_draw_mapper_frame(b) ||
    b->mpr[5]!=0x70u || c->pc<0x5981u || c->pc>0x59a0u ||
    !gr_code(b,0x5981u,code,sizeof code) ||
    !gr_code(b,0xb927u,(const uint8_t[]){0x20,0x81,0x59},3)) return false;
 unsigned off=c->pc-0x5981u;
 int delta=off==0?-2:off==1?-1:off<=14u?0:
    off<=17u?1:off<=20u?2:off==21u?1:0;
 uint16_t root;
 if(c->sp!=(uint8_t)(0xe0+delta) || !gr_low_jp_scene_alt_root(b,&root))
  return false;
 if(off==0u && !gr_word(b,0x21dfu,0xb929u)) return false;
 if(off==1u && !lus_eq(b,0x21e0u,0xb9u)) return false;
 if(off<=14u && !gr_word(b,0x21e1u,root)) return false;
 if(off>=15u && off<=17u && !lus_eq(b,0x21e2u,(uint8_t)(root>>8)))
  return false;
 if(off>=18u && !lus_eq(b,0x2001u,(uint8_t)root)) return false;
 if(off>=20u && (!gr_word(b,0x2001u,root) || !gr_word(b,0x2003u,0xb92au)))
  return false;
 return true;
}
static inline bool gr_low_jp_scene_alt_draw_inline_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cycles || !gr_low_jp_scene_alt_draw_inline_frame(b,cpu)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi;
 switch(c.pc-0x5981u) {
 case 0: if(!gr_pop(b,&c,&c.x)) return false; gr_nz(&c,c.x);
  ++c.pc; n=4; break;
 case 1: if(!gr_pop(b,&c,&c.y)) return false; gr_nz(&c,c.y);
  ++c.pc; n=4; break;
 case 2: ++c.x; gr_nz(&c,c.x); ++c.pc; n=2; break;
 case 3: c.pc+=(c.p&2u)?2u:3u; n=(c.p&2u)?2:4; break;
 case 5: ++c.y; gr_nz(&c,c.y); ++c.pc; n=2; break;
 case 6: case 8:
  if(!lus_w(b,c.pc==0x5987u?0x2003u:0x2004u,c.pc==0x5987u?c.x:c.y))
   return false;
  c.pc+=2; n=4; break;
 case 10: case 12:
  if(!lus_r(b,c.pc==0x598bu?0x2001u:0x2002u,c.pc==0x598bu?&c.x:&c.y))
   return false;
  gr_nz(&c,c.pc==0x598bu?c.x:c.y); c.pc+=2; n=4; break;
 case 14: case 17:
  if(!gr_pop(b,&c,&c.a)) return false;
  gr_nz(&c,c.a); ++c.pc; n=4; break;
 case 15: case 18:
  if(!lus_w(b,c.pc==0x5990u?0x2001u:0x2002u,c.a)) return false;
  c.pc+=2; n=4; break;
 case 20: case 21:
  if(!gr_push(b,&c,c.pc==0x5995u?c.y:c.x)) return false;
  ++c.pc; n=3; break;
 case 22: c.y=1; gr_nz(&c,c.y); c.pc+=2; n=2; break;
 case 24: case 28:
  if(!lus_r(b,0x2001u,&lo) || !lus_r(b,0x2002u,&hi) ||
     !lus_r(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=2; n=7; break;
 case 26: c.x=c.a; gr_nz(&c,c.x); ++c.pc; n=2; break;
 case 27: ++c.y; gr_nz(&c,c.y); ++c.pc; n=2; break;
 case 30: c.y=c.a; gr_nz(&c,c.y); ++c.pc; n=2; break;
 case 31: if(!lus_r(b,0x2003u,&lo) || !lus_r(b,0x2004u,&hi) ||
   (lo|((unsigned)hi<<8))!=0xb92au) return false;
  c.pc=0xb92au; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
/* The inline helper leaves the caller's descriptor in $01/$02.
 * The bitmap prefix reads its three dimensions before the row call. */
static inline bool gr_low_jp_scene_alt_draw_b92a_frame(TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c)
{
 static const uint8_t code[]={0x86,0xb7,0x84,0xbb,0xa0,3,0xb1,1,0x85,0xba,
  0xc8,0xb1,1,0xf0,0x4c,0x85,0xb9,0xc8,0xb1,1,0xf0,0x45,0x85,0xb8,
  0xc8,0x20,0xc3,0xb8};
 if(!c || (c->p&0x28u) || !gr_low_jp_draw_mapper_frame(b) ||
    b->mpr[5]!=0x70u || c->pc<0xb92au || c->pc>0xb943u ||
    !gr_code(b,0xb92au,code,sizeof code) || !gr_word(b,0x2003u,0xb92au))
  return false;
 return c->sp==0xe0u && gr_low_jp_scene_alt_word(b,0x2001u);
}
static inline bool gr_low_jp_scene_alt_draw_b92a_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cycles || !gr_low_jp_scene_alt_draw_b92a_frame(b,cpu)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi;
 switch(c.pc-0xb92au) {
 case 0: case 2:
  if(!lus_w(b,c.pc==0xb92au?0x20b7u:0x20bbu,c.pc==0xb92au?c.x:c.y))
   return false;
  c.pc+=2; n=4; break;
 case 4: c.y=3; gr_nz(&c,c.y); c.pc+=2; n=2; break;
 case 6: case 11: case 18:
  if(!lus_r(b,0x2001u,&lo) || !lus_r(b,0x2002u,&hi) ||
     !lus_r(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=2; n=7; break;
 case 8: case 15: case 22:
  if(!lus_w(b,c.pc==0xb932u?0x20bau:c.pc==0xb939u?0x20b9u:0x20b8u,c.a))
   return false;
  c.pc+=2; n=4; break;
 case 10: case 17: case 24: ++c.y; gr_nz(&c,c.y); ++c.pc; n=2; break;
 case 13: case 20:
  if(c.p&2u) { c.pc=0xb985u; n=4; }
  else { c.pc+=2; n=2; } break;
 case 25: if(!gr_jsr(b,&c,0xb8c3u)) return false; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
/* The rectangle helper returns to the bitmap's row setup. The empty
 * descriptor path uses a timed copy before the inline restore. */
static inline bool gr_low_jp_scene_alt_draw_rect_frame(TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c)
{
 if(!c || (c->p&0x28u) || !gr_low_jp_draw_mapper_frame(b) ||
    b->mpr[5]!=0x70u || !gr_word(b,0x2003u,0xb92au)) return false;
 if(!gr_low_jp_scene_alt_word(b,0x2001u)) return false;
 if(c->pc>=0xb8c3u && c->pc<=0xb8deu)
  return c->sp==0xdeu &&
   gr_word(b,0x21dfu,0xb945u);
 return (c->pc==0xb985u || c->pc==0xb98cu || c->pc==0xb98eu) &&
  c->sp==0xe0u;
}
static inline bool gr_low_jp_scene_alt_draw_rect_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t rect[]={0xa5,7,0x0a,0x0a,0x0a,0x85,0xb6,0xaa,0xbd,
  0x42,0x48,0x64,0xb3,0x0a,0x26,0xb3,0x0a,0x26,0xb3,0x0a,0x26,0xb3,
  0x0a,0x26,0xb3,0x85,0xb2,0x60};
 static const uint8_t empty[]={0x73,0x2c,0x2f,0xa7,0x20,0x15,0,0xa9,6,0x4c,0xa3,0x59};
 if(!cycles || !gr_low_jp_scene_alt_draw_rect_frame(b,cpu)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 if(c.pc>=0xb985u) {
  if(!gr_code(b,0xb985u,empty,sizeof empty)) return false;
  if(c.pc==0xb98cu) { c.a=6; gr_nz(&c,c.a); c.pc+=2; n=2; }
  else if(c.pc==0xb98eu) { c.pc=0x59a3u; n=4; }
  else return false;
 } else {
  if(!gr_code(b,0xb8c3u,rect,sizeof rect)) return false;
  switch(c.pc-0xb8c3u) {
  case 0: if(!lus_r(b,0x2007u,&c.a)) return false;
   gr_nz(&c,c.a); c.pc+=2; n=4; break;
  case 2: case 3: case 4: case 13: case 16: case 19: case 22:
   c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
   gr_nz(&c,c.a); ++c.pc; n=2; break;
  case 5: if(!lus_w(b,0x20b6u,c.a)) return false; c.pc+=2; n=4; break;
  case 7: c.x=c.a; gr_nz(&c,c.x); ++c.pc; n=2; break;
  case 8: if(!lus_r(b,(uint16_t)(0x4842u+c.x),&c.a)) return false;
   gr_nz(&c,c.a); c.pc+=3; n=5; break;
  case 11: if(!lus_w(b,0x20b3u,0)) return false; c.pc+=2; n=4; break;
  case 14: case 17: case 20: case 23:
   if(!lus_r(b,0x20b3u,&v)) return false;
   { uint8_t result=(uint8_t)((v<<1)|(c.p&1u));
     c.p=(uint8_t)((c.p&~1u)|(v>>7)); gr_nz(&c,result);
     if(!lus_w(b,0x20b3u,result)) return false; }
   c.pc+=2; n=6; break;
  case 25: if(!lus_w(b,0x20b2u,c.a)) return false; c.pc+=2; n=4; break;
  case 27:
   if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi) ||
      (lo|((unsigned)hi<<8))!=0xb945u) return false;
   c.pc=0xb946u; n=7; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}
static inline bool gr_low_jp_scene_alt_draw_empty_tii(TheronV1NativeLoadedTia *t,
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 if(!t || t->active || (ratio!=3u && ratio!=12u) || !c || c->pc!=0xb985u ||
    !gr_low_jp_scene_alt_draw_rect_frame(b,c) ||
    !gr_code(b,0xb985u,(const uint8_t[]){0x73,0x2c,0x2f,0xa7,0x20,0x15,0,0xa9,6,0x4c,0xa3,0x59},12))
  return false;
 *t=(TheronV1NativeLoadedTia){.src=0x2f2c,.dst=0x20a7,.mode=3,
  .len=21,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
/* The bitmap starts its row with a BSR. The row can call the
 * horizontal increment helper or reach its first block transfer. */
static inline bool gr_low_jp_scene_alt_draw_row_prefix_frame(TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c)
{
 static const uint8_t call[]={0x44,0x97,0x64,0xa7};
 static const uint8_t row[]={0xa6,0xb6,0xbd,0x44,0x48,0x85,0xaa,0xbd,0x45,
  0x48,0x85,0xab,0xa5,0xba,0x4a,0x4a,0x4a,0xa8,0xf0,5,0x44,0xb4,0x88,
  0xd0,0xfb,0x73,0xaa,0x20,0xb4,0x20,2,0};
 if(!c || (c->p&0x28u) || !gr_low_jp_draw_mapper_frame(b) ||
    b->mpr[5]!=0x70u || !gr_word(b,0x2003u,0xb92au) ||
    !gr_code(b,0xb946u,call,sizeof call) ||
    !gr_code(b,0xb8dfu,row,sizeof row)) return false;
 if(!gr_low_jp_scene_alt_word(b,0x2001u)) return false;
 if(c->pc==0xb946u) return c->sp==0xe0u;
 return c->pc>=0xb8dfu && c->pc<=0xb8f3u &&
  c->sp==0xdeu &&
  gr_word(b,0x21dfu,0xb947u);
}
static inline bool gr_low_jp_scene_alt_draw_row_prefix_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cycles || !gr_low_jp_scene_alt_draw_row_prefix_frame(b,cpu)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint16_t raw;
 switch(c.pc) {
 case 0xb946: case 0xb8f3:
  raw=(uint16_t)(c.pc+1u);
  if(!gr_push(b,&c,(uint8_t)(raw>>8)) || !gr_push(b,&c,(uint8_t)raw))
   return false;
  c.pc=cpu->pc==0xb946u?0xb8dfu:0xb8a9u; n=8; break;
 case 0xb8df: if(!lus_r(b,0x20b6u,&c.x)) return false;
  gr_nz(&c,c.x); c.pc+=2; n=4; break;
 case 0xb8e1: case 0xb8e6:
  if(!lus_r(b,(uint16_t)((c.pc==0xb8e1u?0x4844u:0x4845u)+c.x),&c.a))
   return false;
  gr_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xb8e4: case 0xb8e9:
  if(!lus_w(b,c.pc==0xb8e4u?0x20aau:0x20abu,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xb8eb: if(!lus_r(b,0x20bau,&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xb8ed: case 0xb8ee: case 0xb8ef:
  c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1;
  gr_nz(&c,c.a); ++c.pc; n=2; break;
 case 0xb8f0: c.y=c.a; gr_nz(&c,c.y); ++c.pc; n=2; break;
 case 0xb8f1: c.pc=(c.p&2u)?0xb8f8u:0xb8f3u;
  n=(c.p&2u)?4:2; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
/* Row increments have a second return word above the bitmap's BSR.
 * The first TII is timed independently of the arithmetic loop. */
static inline bool gr_low_jp_scene_alt_draw_row_loop_frame(TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c)
{
 if(!c || (c->p&0x28u) || !gr_low_jp_draw_mapper_frame(b) ||
    b->mpr[5]!=0x70u || !gr_word(b,0x2003u,0xb92au)) return false;
 if(!gr_low_jp_scene_alt_word(b,0x2001u)) return false;
 uint8_t rowsp=0xdeu;
 uint16_t rowret=0x21dfu;
 if(!gr_word(b,rowret,0xb947u)) return false;
 if(c->pc>=0xb8a9u && c->pc<=0xb8c2u)
  return c->sp==(uint8_t)(rowsp-2u) &&
   (gr_word(b,(uint16_t)(rowret-2u),0xb8f4u) ||
    gr_word(b,(uint16_t)(rowret-2u),0xb908u));
 return (c->pc==0xb8f5u || c->pc==0xb8f6u ||
  (c->pc>=0xb8f8u && c->pc<=0xb91fu)) && c->sp==rowsp;
}
static inline bool gr_low_jp_scene_alt_draw_row_loop_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t inc[]={0xa5,0xaa,0x18,0x65,0xb2,0x85,0xaa,0xa5,
  0xab,0x65,0xb3,0x85,0xab,0x60};
 static const uint8_t stride[]={0xa5,0xb4,0x18,0x69,0x10,0x85,0xb4,0x90,
  0x02,0xe6,0xb5,0x60};
 if(!cycles || !gr_low_jp_scene_alt_draw_row_loop_frame(b,cpu)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 if(c.pc>=0xb8a9u && c.pc<=0xb8c2u &&
    (!gr_code(b,0xb8a9u,inc,sizeof inc) || !gr_code(b,0xb8b7u,stride,sizeof stride)))
  return false;
 static const uint8_t tail[]={0xa5,0xbb,0x4a,0x4a,0x4a,0xa8,0xf0,0x0c,
  0x44,0xae,0x88,0xd0,0xfb,0x73,0xb4,0x20,0xaa,0x20,2,0,
  0xa5,0xba,0x29,7,0x85,0xba,0xa5,0xbb,0x29,7,0x85,0xbb,0x60};
 if(c.pc>=0xb8ffu && !gr_code(b,0xb8ffu,tail,sizeof tail)) return false;
 switch(c.pc) {
 case 0xb8a9: case 0xb8b0: case 0xb8b7:
  if(!lus_r(b,c.pc==0xb8a9u?0x20aau:c.pc==0xb8b0u?0x20abu:0x20b4u,&c.a))
   return false;
  gr_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xb8ab: case 0xb8b9: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0xb8ac: case 0xb8b2:
  if(!lus_r(b,c.pc==0xb8acu?0x20b2u:0x20b3u,&v)) return false;
  gr_adc(&c,v); c.pc+=2; n=4; break;
 case 0xb8ae: case 0xb8b4: case 0xb8bc:
  if(!lus_w(b,c.pc==0xb8aeu?0x20aau:c.pc==0xb8b4u?0x20abu:0x20b4u,c.a))
   return false;
  c.pc+=2; n=4; break;
 case 0xb8ba: gr_adc(&c,0x10u); c.pc+=2; n=2; break;
 case 0xb8be: c.pc+=(c.p&1u)?2u:4u; n=(c.p&1u)?2:4; break;
 case 0xb8c0:
  if(!lus_r(b,0x20b5u,&v)) return false;
  ++v; if(!lus_w(b,0x20b5u,v)) return false;
  gr_nz(&c,v); c.pc+=2; n=6; break;
 case 0xb8b6: case 0xb8c2:
  if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi) ||
     (lo|((unsigned)hi<<8))!=(c.pc==0xb8b6u?0xb8f4u:0xb908u)) return false;
  c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
 case 0xb8f5: --c.y; gr_nz(&c,c.y); ++c.pc; n=2; break;
 case 0xb8f6: c.pc=(c.p&2u)?0xb8f8u:0xb8f3u; n=(c.p&2u)?2:4; break;
 case 0xb8ff: case 0xb913: case 0xb919:
  if(!lus_r(b,c.pc==0xb8ffu?0x20bbu:c.pc==0xb913u?0x20bau:0x20bbu,&c.a))
   return false;
  gr_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xb901: case 0xb902: case 0xb903:
  c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; gr_nz(&c,c.a);
  ++c.pc; n=2; break;
 case 0xb904: c.y=c.a; gr_nz(&c,c.y); ++c.pc; n=2; break;
 case 0xb905: c.pc=(c.p&2u)?0xb913u:0xb907u; n=(c.p&2u)?4:2; break;
 case 0xb907:
  if(!gr_push(b,&c,0xb9u) || !gr_push(b,&c,0x08u)) return false;
  c.pc=0xb8b7u; n=8; break;
 case 0xb909: --c.y; gr_nz(&c,c.y); ++c.pc; n=2; break;
 case 0xb90a: c.pc=(c.p&2u)?0xb90cu:0xb907u; n=(c.p&2u)?2:4; break;
 case 0xb915: case 0xb91b: c.a&=7u; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xb917: case 0xb91d:
  if(!lus_w(b,c.pc==0xb917u?0x20bau:0x20bbu,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xb91f: {
  if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi) ||
     (lo|((unsigned)hi<<8))!=0xb947u) return false;
  c.pc=0xb948u; n=7; break;
 }
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
static inline bool gr_low_jp_scene_alt_draw_row_tii(TheronV1NativeLoadedTia *t,
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 if(!t || t->active || (ratio!=3u && ratio!=12u) || !c ||
    (c->pc!=0xb8f8u && c->pc!=0xb90cu) ||
    !gr_low_jp_scene_alt_draw_row_loop_frame(b,c)) return false;
 bool reverse=c->pc==0xb90cu;
 if(!gr_code(b,c->pc,reverse?(const uint8_t[]){0x73,0xb4,0x20,0xaa,0x20,2,0}:
    (const uint8_t[]){0x73,0xaa,0x20,0xb4,0x20,2,0},7)) return false;
 *t=(TheronV1NativeLoadedTia){.src=reverse?0x20b4:0x20aa,
  .dst=reverse?0x20aa:0x20b4,.mode=3,
  .len=2,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
/* After the row returns, copy its address pair and call the pixel writer. */
static inline bool gr_low_jp_scene_alt_draw_row_return_frame(TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c)
{
 static const uint8_t code[]={0x64,0xa7,0xa5,0xbb,0x85,0xb1,0xa5,0xb9,
  0x85,0xad,0x73,0xaa,0x20,0xb4,0x20,2,0,0x44,0x46};
 if(!c || (c->p&0x28u) || !gr_low_jp_draw_mapper_frame(b) ||
    b->mpr[5]!=0x70u || !gr_word(b,0x2003u,0xb92au) ||
    !gr_code(b,0xb948u,code,sizeof code)) return false;
 return c->pc>=0xb948u && c->pc<=0xb959u &&
    c->sp==0xe0u && gr_low_jp_scene_alt_word(b,0x2001u);
}
static inline bool gr_low_jp_scene_alt_draw_row_return_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cycles || !gr_low_jp_scene_alt_draw_row_return_frame(b,cpu)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 switch(c.pc) {
 case 0xb948: if(!lus_w(b,0x20a7u,0)) return false; c.pc+=2; n=4; break;
 case 0xb94a: case 0xb94e:
  if(!lus_r(b,c.pc==0xb94au?0x20bbu:0x20b9u,&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xb94c: case 0xb950:
  if(!lus_w(b,c.pc==0xb94cu?0x20b1u:0x20adu,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xb959:
  if(!gr_push(b,&c,0xb9u) || !gr_push(b,&c,0x5au)) return false;
  c.pc=0xb9a1u; n=8; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
static inline bool gr_low_jp_scene_alt_draw_row_return_tii(TheronV1NativeLoadedTia *t,
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 if(!t || t->active || (ratio!=3u && ratio!=12u) || !c || c->pc!=0xb952u ||
    !gr_low_jp_scene_alt_draw_row_return_frame(b,c)) return false;
 *t=(TheronV1NativeLoadedTia){.src=0x20aa,.dst=0x20b4,.mode=3,
  .len=2,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}

#endif
