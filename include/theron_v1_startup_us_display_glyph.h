#ifndef THERON_V1_STARTUP_US_DISPLAY_GLYPH_H
#define THERON_V1_STARTUP_US_DISPLAY_GLYPH_H
#include "theron_v1_startup_low_us_draw.h"
#include "theron_v1_startup_low_us_glyph.h"
#include "theron_v1_startup_ground_glyph_loop.h"
#include "theron_v1_startup_low_us_render_finish.h"

/* The display's $5E60 call uses the inline $5983 helper with a
 * different enclosing return than the low-US bitmap wrapper. */
/* The third display JSR replaces the consumed $D1CD return with
 * $D1EA. The inline helper later saves that return in $2001. */
static inline bool lus_third_glyph_frame(TheronV1SceneColdMappedBus *b)
{
 return lus_third_finish_outer(b) &&
  (b->mpr[5]==0x70u || b->mpr[5]==0x71u) &&
  (lub_word(b,0x21e2,0xd1eau) || lub_word(b,0x2001,0xd1eau));
}
static inline bool lus_display_glyph_frame(TheronV1SceneColdMappedBus *b)
{
 if(lus_third_glyph_frame(b)) return true;
 /* The selected rectangle's third display call retains the local
  * $D1CD return and its own $D184/$D19E BSR below $457D. MPR5 changes
  * during the wrapper, so validate the live outer frame independently. */
 static const uint8_t selected_outer[]={0x7d,0x45,0x27,0x46,0x6a,0x43,0xdb,
  0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,
  0x69,0x07,0x42,0x3f,0x40};
 if(b && b->bound && b->mpr[0]==0xffu && b->mpr[1]==0xf8u &&
    b->mpr[2]==0x68u && b->mpr[3]>=0x68u && b->mpr[3]<=0x87u &&
    (b->mpr[5]==0x70u || b->mpr[5]==0x71u) && b->mpr[6]==0x6cu &&
    b->mpr[7]==0 && lub_eq(b,0x4036,0x50) &&
    lub_word(b,0x21e2,0xd1cdu) && lub_word(b,0x21e4,0x457du) &&
    (lub_word(b,0x21e6,0xd184u) || lub_word(b,0x21e6,0xd19eu)) &&
    lusdt_code(b,0x21e8,selected_outer,sizeof selected_outer) &&
    lusdt_code(b,0xd1a6,(const uint8_t[]){0x20,0x40,0x45,0x02,0x0a,0x0a},6) &&
    lusdt_code(b,0xd1e8,(const uint8_t[]){0x20,0x60,0x5e},3))
  return true;
 if (lus_live_finish_outer(b))
  return lusdt_code(b,0xd1e8,(const uint8_t[]){0x20,0x60,0x5e},3);
 return lusdt_frame(b,false) && lub_word(b,0x21e2,0xd1cd) &&
  lub_word(b,0x21e4,0x457d) && lub_word(b,0x21e6,0xd15c) &&
  lub_word(b,0x21e8,0x457d) &&
  /* $D1EB/$D1EC are the live descriptor written by $D1B9/$D1B2. */
  lusdt_code(b,0xd1e8,(const uint8_t[]){0x20,0x60,0x5e},3);
}
static inline bool lus_display_glyph_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t wrapper[]={0x20,0x83,0x59};
 static const uint8_t helper[]={0xfa,0x7a,0xe8,0xd0,0x01,0xc8,0x86,0x03,
  0x84,0x04,0xa6,0x01,0xa4,0x02,0x68,0x85,0x01,0x68,0x85,0x02,
  0x5a,0xda,0xa0,0x01,0xb1,0x01,0xaa,0xc8,0xb1,0x01,0xa8,0x6c,0x03,0x20};
 if(!cpu || !cycles || (cpu->p&0x28u) || !lus_display_glyph_frame(b) ||
  !lusdt_code(b,0x5e60,wrapper,sizeof wrapper) ||
  !lusdt_code(b,0x5983,helper,sizeof helper)) return false;
 uint16_t pc=cpu->pc;
 uint8_t sp=pc==0x5e60?0xdfu:pc==0x5983?0xddu:pc==0x5984?0xdeu:
  pc<=0x5991?0xdfu:pc<=0x5994?0xe0u:pc<=0x5997?0xe1u:
  pc==0x5998?0xe0u:0xdfu;
 bool live=lus_live_finish_outer(b) ||
  (lus_third_glyph_frame(b) && cpu->sp==(uint8_t)(sp+2u));
 unsigned delta=live?2u:0u;
 if(cpu->sp!=(uint8_t)(sp+delta) || (pc!=0x5e60 && pc<0x5997 &&
     !lub_word(b,(uint16_t)(0x21e0u+delta),0xd1ea)) ||
     (pc==0x5983 && !lub_word(b,(uint16_t)(0x21deu+delta),0x5e62)) ||
     (pc==0x5e60 && !lub_word(b,(uint16_t)(0x21e0u+delta),0xd1ea))) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi;
 switch(pc) {
 case 0x5e60:
  if(!lus_push(b,&c,0x5e) || !lus_push(b,&c,0x62)) return false;
  c.pc=0x5983; n=7; break;
 case 0x5983: case 0x5984:
  if(!lus_pop(b,&c,pc==0x5983?&c.x:&c.y)) return false;
  lus_nz(&c,pc==0x5983?c.x:c.y); ++c.pc; n=4; break;
 case 0x5985: ++c.x; lus_nz(&c,c.x); ++c.pc; n=2; break;
 case 0x5986: c.pc+=(c.p&2u)?2u:3u; n=(c.p&2u)?2u:4u; break;
 case 0x5988: ++c.y; lus_nz(&c,c.y); ++c.pc; n=2; break;
 case 0x5989: case 0x598b:
  if(!lus_w(b,pc==0x5989?0x2003:0x2004,pc==0x5989?c.x:c.y)) return false;
  c.pc+=2; n=4; break;
 case 0x598d: case 0x598f:
  if(!lus_r(b,pc==0x598d?0x2001:0x2002,pc==0x598d?&c.x:&c.y)) return false;
  lus_nz(&c,pc==0x598d?c.x:c.y); c.pc+=2; n=4; break;
 case 0x5991: case 0x5994:
  if(!lus_pop(b,&c,&c.a)) return false;
  lus_nz(&c,c.a); ++c.pc; n=4; break;
 case 0x5992: case 0x5995:
  if(!lus_w(b,pc==0x5992?0x2001:0x2002,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0x5997: case 0x5998:
  if(!lus_push(b,&c,pc==0x5997?c.y:c.x)) return false;
  ++c.pc; n=3; break;
 case 0x5999: c.y=1; lus_nz(&c,c.y); c.pc+=2; n=2; break;
 case 0x599b: case 0x599f:
  if(!lus_r(b,0x2001,&lo) || !lus_r(b,0x2002,&hi) ||
     !lus_r(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
  lus_nz(&c,c.a); c.pc+=2; n=7; break;
 case 0x599d: c.x=c.a; lus_nz(&c,c.x); ++c.pc; n=2; break;
 case 0x599e: ++c.y; lus_nz(&c,c.y); ++c.pc; n=2; break;
 case 0x59a1: c.y=c.a; lus_nz(&c,c.y); ++c.pc; n=2; break;
 case 0x59a2:
  if(!lus_r(b,0x2003,&lo) || !lus_r(b,0x2004,&hi) ||
     (lo|((unsigned)hi<<8))!=0x5e63u) return false;
  c.pc=0x5e63; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
/* Wrapper after the inline pointer exchange. The saved pointer occupies
 * the former caller's return slots; the mapper has a separate JSR frame. */
static inline bool lus_display_renderer_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t wrapper[]={0x43,0x20,0x48,0xa9,0x09,0x20,0x01,0x45,
  0x43,0x10,0x48,0xad,0x73,0x28,0x48,0xa5,0x9f,0x48,0x20,0x0a,0xa3};
 static const uint8_t mapper[]={0x08,0x48,0x18,0x65,0x00,0x53,0x20,0x68,0x28,0x60};
 if(!cpu || !cycles || (cpu->p&0x28u) || !lus_display_glyph_frame(b) ||
  !lusdt_code(b,0x5e63,wrapper,sizeof wrapper) ||
  !lusdt_code(b,0x4501,mapper,sizeof mapper) ||
  !lub_word(b,0x2001,0xd1ea) || !lub_word(b,0x2003,0x5e63)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi,v;
 if(c.pc>=0x4501 && c.pc<=0x450a) {
  unsigned q=c.pc-0x4501u;
  uint8_t sp=q==0?0xdcu:q==1?0xdbu:q<=7?0xdau:q==8?0xdbu:0xdcu;
  bool live=lus_live_finish_outer(b) ||
   (lus_third_glyph_frame(b) && c.sp==(uint8_t)(sp+2u));
  if(c.sp!=(uint8_t)(sp+(live?2u:0u)) || !lub_word(b,live?0x21df:0x21dd,0x5e6a) ||
      b->mpr[5]!=(q>=7?0x71u:0x70u)) return false;
  switch(q) {
  case 0: if(!lus_push(b,&c,(uint8_t)(c.p|0x10u))) return false; ++c.pc; n=3; break;
  case 1: if(!lus_push(b,&c,c.a)) return false; ++c.pc; n=3; break;
  case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 3: {
   if(!lus_r(b,0x2000,&v) || v!=0x68u) return false;
   uint8_t old=c.a; unsigned sum=old+v+(c.p&1u); c.a=(uint8_t)sum;
   c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    ((~(old^v)&(old^c.a)&0x80u)?0x40u:0u)); lus_nz(&c,c.a); c.pc+=2; n=4; break;
  }
  case 5: if(c.a!=0x71u || !theron_v1_scene_cold_bus_set_mpr(b,5,c.a)) return false;
   c.pc+=2; n=5; break;
  case 7: if(!lus_pop(b,&c,&c.a)) return false; lus_nz(&c,c.a); ++c.pc; n=4; break;
  case 8: if(!lus_pop(b,&c,&c.p)) return false; c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
  case 9:
   if(!lus_pop(b,&c,&lo) || !lus_pop(b,&c,&hi) ||
      (lo|((unsigned)hi<<8))!=0x5e6au) return false;
   c.pc=0x5e6b; n=7; break;
  default: return false;
  }
 } else if(c.pc>=0x5e63 && c.pc<=0x5e75) {
  unsigned d=c.pc-0x5e60u;
  uint8_t sp=d<=5?0xdfu:d<=13?0xdeu:d<=17?0xddu:d<=20?0xdcu:0xdbu;
  bool live=lus_live_finish_outer(b) ||
   (lus_third_glyph_frame(b) && c.sp==(uint8_t)(sp+2u));
  if(c.sp!=(uint8_t)(sp+(live?2u:0u)) || b->mpr[5]!=(d<=8?0x70u:0x71u)) return false;
  switch(d) {
  case 3: c.a=b->mpr[5]; c.pc+=2; n=4; break;
  case 5: case 13: case 17: case 20:
   if(!lus_push(b,&c,c.a)) return false;
   ++c.pc; n=3; break;
  case 6: c.a=9; lus_nz(&c,c.a); c.pc+=2; n=2; break;
  case 8:
   if(!lus_push(b,&c,0x5e) || !lus_push(b,&c,0x6a)) return false;
   c.pc=0x4501; n=7; break;
  case 11: c.a=b->mpr[4]; c.pc+=2; n=4; break;
  case 14: case 18:
   if(!lus_r(b,d==14?0x2873:0x209f,&c.a)) return false;
   lus_nz(&c,c.a); c.pc+=d==14?3u:2u; n=d==14?5u:4u; break;
  case 21:
   if(!lus_push(b,&c,0x5e) || !lus_push(b,&c,0x77)) return false;
   c.pc=0xa30a; n=7; break;
  default: return false;
  }
 } else return false;
 *cpu=c; *cycles=n; return true;
}
/* The glyph copy and pixel loop share their source with the low-US path,
 * but retain the display's different saved registers and enclosing frame. */
static inline bool lus_display_tile_live(TheronV1SceneColdMappedBus *b)
{
 return lus_live_finish_outer(b) ||
  (lus_third_glyph_frame(b) && lub_word(b,0x21dc,0x5e77));
}
static inline bool lus_display_tile_frame(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t code[]={0x73,0x8e,0x20,0x09,0x2f,0x18,0x00,
  0x86,0x9d,0x84,0x9e,0xa5,0x07,0x80,0x8b};
 return lus_display_glyph_frame(b) && b->mpr[5]==0x71 &&
  lub_word(b,lus_display_tile_live(b)?0x21dc:0x21da,0x5e77) && lub_word(b,0x2001,0xd1ea) &&
  lub_word(b,0x2003,0x5e63) && lusdt_code(b,0xa30a,code,sizeof code);
}
static inline bool lus_display_tile_begin(TheronV1NativeLoadedTia *t,
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 if(!t || t->active || !c || (c->p&0x28u) || c->pc!=0xa30a ||
    c->sp!=(lus_display_tile_live(b)?0xdbu:0xd9u) || (ratio!=3 && ratio!=12) || !lus_display_tile_frame(b))
  return false;
 *t=(TheronV1NativeLoadedTia){.src=0x208e,.dst=0x2f09,.mode=3,
  .len=24,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
static inline bool lus_display_tile_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=(lus_display_tile_live(b)?0xdbu:0xd9u) ||
    !lus_display_tile_frame(b)) return false;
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
static inline bool lus_display_loop_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *c,unsigned *cycles)
{
 return lus_display_tile_frame(b) &&
  gr_glyph_hash(b,0xa2a4,0x5a,0xa7a8cffdu) &&
  gr_glyph_hash(b,0xa283,14,0x5adb6e1au) &&
  gr_glyph_loop_execute(b,c,cycles,false,lus_display_tile_live(b)?0xdbu:0xd9u);
}
#endif
