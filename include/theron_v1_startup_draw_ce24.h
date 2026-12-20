#ifndef THERON_V1_STARTUP_DRAW_CE24_H
#define THERON_V1_STARTUP_DRAW_CE24_H
#include "theron_v1_native_loaded_entry.h"
#include "theron_v1_native_scene_tile_helper.h"

static inline bool dc_r(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static inline bool dc_w(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static inline bool dc_word(TheronV1SceneColdMappedBus *b,uint16_t a,uint16_t w)
{ uint8_t x,y; return dc_r(b,a,&x)&&dc_r(b,a+1u,&y)&&(x|((unsigned)y<<8))==w; }
static inline bool dc_frame(TheronV1SceneColdMappedBus *b,bool jp)
{
 uint8_t v;
 return b && b->bound && b->mpr[1]==0xf8u && b->mpr[6]==0x6eu &&
  dc_word(b,0x21d7,jp?0x4621:0x4627) && dc_r(b,0x21d9,&v) && v==0x6f &&
  dc_word(b,0x21da,0xd01c) && dc_word(b,0x21dc,jp?0x4577:0x457d) &&
  dc_word(b,0x21de,0xd0a9);
}
static inline void dc_nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v?0u:2u)); }
static inline bool dc_push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{ if(!dc_w(b,0x2100u|c->sp,v)) return false; --c->sp; return true; }
static inline bool dc_pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ ++c->sp; return dc_r(b,0x2100u|c->sp,v); }
static inline bool dc_source(TheronV1SceneColdMappedBus *b,bool jp)
{
 uint32_t h=UINT32_C(2166136261); uint8_t v;
 for(unsigned i=0;i<0x45u;i++) {
  if(!dc_r(b,(uint16_t)(0xce24u+i),&v)) return false;
  h=(h^v)*UINT32_C(16777619);
 }
 return h==(jp?UINT32_C(0x1bf7d849):UINT32_C(0x5d107efe));
}
/* The inline gateway owns
 * $453A/$4540 and its reverse at $4578/$457E between $CE25 and $CE2B.
 * The caller owns clock advancement and IRQ sampling. The $CE51 TII
 * is separately clocked with the transfer begin helper below. */
static inline bool theron_v1_startup_draw_ce24_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,bool jp,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || !dc_frame(b,jp) || !dc_source(b,jp))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 uint16_t mapper=jp?0x44e7u:0x44edu;
 if(c.pc>=mapper && c.pc<=mapper+9u) {
  static const uint8_t code[]={8,0x48,0x18,0x65,0,0x53,8,0x68,0x28,0x60};
  for(unsigned i=0;i<sizeof code;i++)
   if(!dc_r(b,mapper+i,&v) || v!=code[i]) return false;
  unsigned off=c.pc-mapper;
  unsigned sp=off==0||off==9?0xd2u:off==1||off==8?0xd1u:0xd0u;
  if(c.sp!=sp || !dc_word(b,0x21d3,0xce31u) ||
     !dc_word(b,0x21d5,jp?0x4577u:0x457du)) return false;
  switch(off) {
  case 0: if(!dc_push(b,&c,c.p|0x10u)) return false; ++c.pc; n=3; break;
  case 1: if(!dc_push(b,&c,c.a)) return false; ++c.pc; n=3; break;
  case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 3: {
   if(!dc_r(b,0x2000,&v)) return false;
   unsigned sum=c.a+v+(c.p&1u); uint8_t r=(uint8_t)sum;
   c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
      ((~(c.a^v)&(c.a^r)&0x80u)?0x40u:0u));
   c.a=r; dc_nz(&c,r); c.pc+=2; n=4; break;
  }
  case 5: if(!theron_v1_scene_cold_bus_set_mpr(b,3,c.a)) return false;
   c.pc+=2; n=5; break;
  case 7: if(!dc_pop(b,&c,&c.a)) return false; dc_nz(&c,c.a); ++c.pc; n=4; break;
  case 8: if(!dc_pop(b,&c,&c.p)) return false; c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
  case 9: if(!dc_pop(b,&c,&lo)||!dc_pop(b,&c,&hi)||
             (lo|((unsigned)hi<<8))!=0xce31u) return false;
   c.pc=0xce32u; n=7; break;
  default: return false;
  }
 } else {
  if(c.sp!=((c.pc==0xce24u || c.pc==0xce25u)?0xd6u:0xd4u) ||
     ((c.pc!=0xce24u && c.pc!=0xce25u) && !dc_word(b,0x21d5,jp?0x4577:0x457d))) return false;
  switch(c.pc) {
  case 0xce24: c.x=0; ++c.pc; n=2; break; /* CLX preserves flags */
  case 0xce25:
   if(!dc_push(b,&c,0xceu)||!dc_push(b,&c,0x27u)) return false;
   c.pc=jp?0x453au:0x4540u; n=7; break;
  case 0xce29: if(!dc_w(b,0x20bb,c.a)) return false; c.pc=0xce2bu; n=4; break;
  case 0xce2b: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
   dc_nz(&c,c.a); ++c.pc; n=2; break;
  case 0xce2c: c.y=c.a; dc_nz(&c,c.y); ++c.pc; n=2; break;
  case 0xce2d: c.a=0x0c; dc_nz(&c,c.a); c.pc+=2; n=2; break;
  case 0xce2f:
   if(!dc_push(b,&c,0xce)||!dc_push(b,&c,0x31)) return false;
   c.pc=mapper; n=7; break;
  case 0xce32: case 0xce37:
   if(!dc_r(b,(uint16_t)((c.pc==0xce32?(jp?0x6941:0x6915):(jp?0x6942:0x6916))+c.y),&c.a)) return false;
   dc_nz(&c,c.a); c.pc+=3; n=5; break;
  case 0xce35: case 0xce3a:
   if(!dc_w(b,c.pc==0xce35?0x20b8:0x20b9,c.a)) return false;
   c.pc+=2; n=4; break;
  case 0xce3c: if(!dc_r(b,0x20bb,&c.a)) return false; dc_nz(&c,c.a); c.pc+=2; n=4; break;
  case 0xce3e: case 0xce42: {
   uint8_t a=c.pc==0xce3e?c.a:c.x, v=c.pc==0xce3e?0x0a:0x80;
   c.p=(uint8_t)((c.p&~1u)|(a>=v)); dc_nz(&c,(uint8_t)(a-v));
   c.pc+=2; n=2; break;
  }
  case 0xce40: case 0xce44: case 0xce4d: {
   bool take=c.pc==0xce40?!(c.p&2u):c.pc==0xce44?!!(c.p&2u):!!(c.p&1u);
   uint16_t dest=c.pc==0xce4d?0xce51u:0xce51u;
   /* $CE4D is BCS $CE51; the fallthrough is DEC $B9. */
   c.pc=take?dest:(uint16_t)(c.pc+2u); n=take?4:2; break;
  }
  case 0xce58: if(!dc_r(b,0x20bb,&c.x)) return false;
   dc_nz(&c,c.x); c.pc+=2; n=4; break;
  case 0xce5a:
   if(!dc_r(b,(uint16_t)((jp?0x69e3:0x69b7)+c.x),&c.a)) return false;
   dc_nz(&c,c.a); c.pc+=3; n=5; break;
  case 0xce5d: if(!dc_w(b,0x20ba,c.a)) return false;
   c.pc+=2; n=4; break;
  case 0xce5f: case 0xce61:
   if(!dc_w(b,c.pc==0xce5f?0x2036:0x2037,0)) return false;
   c.pc+=2; n=4; break;
  case 0xce63: if(!dc_r(b,0x20bb,&c.x)) return false;
   dc_nz(&c,c.x); c.pc+=2; n=4; break;
  case 0xce65:
   if(!dc_push(b,&c,0xce)||!dc_push(b,&c,0x67)) return false;
   c.pc=jp?0x5146u:0x514bu; n=7; break;
  case 0xce46: case 0xce48: case 0xce49: case 0xce4b: case 0xce4f: {
   if(c.pc==0xce46) { if(!dc_r(b,0x20b8,&c.a)) return false; dc_nz(&c,c.a); c.pc+=2; n=4; }
   else if(c.pc==0xce48) { c.p|=1u; ++c.pc; n=2; }
   else if(c.pc==0xce49) {
    unsigned sum=c.a+(uint8_t)~3u+(c.p&1u); uint8_t r=(uint8_t)sum;
    c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
       ((~(c.a^(uint8_t)~3u)&(c.a^r)&0x80u)?0x40u:0u));
    c.a=r; dc_nz(&c,r); c.pc+=2; n=2;
   } else if(c.pc==0xce4b) { if(!dc_w(b,0x20b8,c.a)) return false; c.pc+=2; n=4; }
   else { if(!dc_r(b,0x20b9,&v)||!dc_w(b,0x20b9,--v)) return false;
    dc_nz(&c,v); c.pc+=2; n=6; }
   break;
  }
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}
/* Start the source $CE51 TII. Both operands are main RAM.
 * Advance with loaded_tia_step; its FRAME preserves the instruction
 * and defers IRQ sampling until DONE at $CE58. */
static inline bool theron_v1_startup_draw_ce24_transfer_begin(
    TheronV1NativeLoadedTia *t,TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c,bool jp,unsigned ratio)
{
 if(!t || t->active || !c || c->pc!=0xce51u || c->sp!=0xd4u ||
    (c->p&0x28u) || (ratio!=3u && ratio!=12u) || !dc_frame(b,jp) ||
    !dc_word(b,0x21d5u,jp?0x4577u:0x457du) || !dc_source(b,jp)) return false;
 uint8_t v;
 for(unsigned i=0;i<2;i++)
  if(!dc_r(b,0x20b8u+i,&v) || !dc_r(b,0x20b6u+i,&v)) return false;
 *t=(TheronV1NativeLoadedTia){.src=0x20b8,.dst=0x20b6,.mode=3,
     .len=2,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
/* The interior builder skips its type decode and TAX. The original
 * $CE67 JSR return and synthetic gateway frame remain on the stack
 * throughout its mapper and multiplication calls. */
static inline bool theron_v1_startup_draw_ce24_builder_step(
    const TheronV1NativeSceneTileHelperSource *source,
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,bool jp,
    unsigned *cycles,bool *done)
{
 if(!source || !cpu || !cycles || !done || !dc_frame(b,jp) ||
    b->mpr[2]!=0x68u || cpu->sp>0xd2u || cpu->sp<0x90u ||
    !dc_word(b,0x21d3u,0xce67u) ||
    !dc_word(b,0x21d5u,jp?0x4577u:0x457du)) return false;
 uint16_t builder=jp?0x5142u:0x5147u, mapper=jp?0x44e7u:0x44edu;
 uint16_t product=jp?0x59b9u:0x59bbu;
 if(source->builder_pc!=builder || source->map3_pc!=mapper ||
    source->product_pc!=product ||
    !((cpu->pc>=builder+4u && cpu->pc<builder+sizeof source->builder) ||
      (cpu->pc>=mapper && cpu->pc<mapper+sizeof source->map3) ||
      (cpu->pc>=product && cpu->pc<product+sizeof source->product))) return false;
 TheronV1NativeSceneTileHelperResult r=theron_v1_native_scene_tile_helper_step(
     source,b,cpu,cycles);
 if(r==THERON_NATIVE_TILE_HELPER_BUILDER_RETURN) {
  if(cpu->pc!=0xce68u || cpu->sp!=0xd4u) return false;
  *done=true; return true;
 }
 if(r!=THERON_NATIVE_TILE_HELPER_STEP) return false;
 *done=false; return true;
}
#endif
