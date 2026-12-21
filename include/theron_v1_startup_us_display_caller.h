#ifndef THERON_V1_STARTUP_US_DISPLAY_CALLER_H
#define THERON_V1_STARTUP_US_DISPLAY_CALLER_H
#include "theron_v1_startup_us_display_glyph.h"
/* The display's second call retains the far caller, but the first
 * wrapper return has already been consumed. */
static inline bool lus_us_caller_outer(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t outer[]={0x7d,0x45,0x5c,0xd1,0x7d,0x45,0x27,0x46,
  0x6a,0x43,0xdb,0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,0x7d,0x45,
  0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
 /* The selected display's third invocation retains a distinct
  * $D184/$D19E BSR return below $457D. */
 bool selected=gr_code(b,0x21e4,(const uint8_t[]){0x7d,0x45},2) &&
  (lub_word(b,0x21e6,0xd184) || lub_word(b,0x21e6,0xd19e)) &&
  gr_code(b,0x21e8,outer+4,sizeof outer-4);
 return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
  b->mpr[2]==0x68 && b->mpr[3]>=0x68 && b->mpr[3]<=0x87 &&
  (b->mpr[5]==0x70 || b->mpr[5]==0x71) && b->mpr[6]==0x6c &&
  b->mpr[7]==0 && gr_eq(b,0x4036,0x50) && (selected || gr_code(b,0x21e4,outer,sizeof outer)) &&
  gr_code(b,0xd1ce,(const uint8_t[]){0x20,0x60,0x5e},3) &&
  gr_eq(b,0xd1d3,0xf0);
}
static inline bool lus_us_caller_glyph_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t wrapper[]={0x20,0x83,0x59};
 static const uint8_t helper[]={0xfa,0x7a,0xe8,0xd0,0x01,0xc8,0x86,0x03,
  0x84,0x04,0xa6,0x01,0xa4,0x02,0x68,0x85,0x01,0x68,0x85,0x02,
  0x5a,0xda,0xa0,0x01,0xb1,0x01,0xaa,0xc8,0xb1,0x01,0xa8,0x6c,0x03,0x20};
 if(!cpu || !cycles || (cpu->p&0x28u) || !lus_us_caller_outer(b) ||
  !lusdt_code(b,0x5e60,wrapper,sizeof wrapper) ||
  !lusdt_code(b,0x5983,helper,sizeof helper)) return false;
 uint16_t pc=cpu->pc;
 uint8_t sp=pc==0x5e60?0xe1u:pc==0x5983?0xdfu:pc==0x5984?0xe0u:
  pc<=0x5991?0xe1u:pc<=0x5994?0xe2u:pc<=0x5997?0xe3u:
  pc==0x5998?0xe2u:0xe1u;
 if(cpu->sp!=sp || (pc!=0x5e60 && pc<0x5997 &&
     !(lub_word(b,0x21e2,0xd1d0) || lub_word(b,0x21e2,0xd1ea))) ||
     (pc==0x5983 && !lub_word(b,0x21e0,0x5e62)) ||
     (pc==0x5e60 && !(lub_word(b,0x21e2,0xd1d0) || lub_word(b,0x21e2,0xd1ea)))) return false;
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
static inline bool lus_us_caller_renderer_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t wrapper[]={0x43,0x20,0x48,0xa9,0x09,0x20,0x01,0x45,
  0x43,0x10,0x48,0xad,0x73,0x28,0x48,0xa5,0x9f,0x48,0x20,0x0a,0xa3};
 static const uint8_t mapper[]={0x08,0x48,0x18,0x65,0x00,0x53,0x20,0x68,0x28,0x60};
 if(!cpu || !cycles || (cpu->p&0x28u) || !lus_us_caller_outer(b) ||
  !lusdt_code(b,0x5e63,wrapper,sizeof wrapper) ||
  !lusdt_code(b,0x4501,mapper,sizeof mapper) ||
  !(lub_word(b,0x2001,0xd1d0) || lub_word(b,0x2001,0xd1ea)) || !lub_word(b,0x2003,0x5e63)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi,v;
 if(c.pc>=0x4501 && c.pc<=0x450a) {
  unsigned q=c.pc-0x4501u;
  uint8_t sp=q==0?0xdeu:q==1?0xddu:q<=7?0xdcu:q==8?0xddu:0xdeu;
  if(c.sp!=sp || !lub_word(b,0x21df,0x5e6a) ||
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
  uint8_t sp=d<=5?0xe1u:d<=13?0xe0u:d<=17?0xdfu:d<=20?0xdeu:0xddu;
  if(c.sp!=sp || b->mpr[5]!=(d<=8?0x70u:0x71u)) return false;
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
static inline bool lus_us_caller_tile_frame(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t code[]={0x73,0x8e,0x20,0x09,0x2f,0x18,0x00,
  0x86,0x9d,0x84,0x9e,0xa5,0x07,0x80,0x8b};
 return lus_us_caller_outer(b) && b->mpr[5]==0x71 &&
  lub_word(b,0x21dc,0x5e77) && (lub_word(b,0x2001,0xd1d0) || lub_word(b,0x2001,0xd1ea)) &&
  lub_word(b,0x2003,0x5e63) && lusdt_code(b,0xa30a,code,sizeof code);
}
static inline bool lus_us_caller_tile_begin(TheronV1NativeLoadedTia *t,
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 if(!t || t->active || !c || (c->p&0x28u) || c->pc!=0xa30a ||
    c->sp!=0xdb || (ratio!=3 && ratio!=12) || !lus_us_caller_tile_frame(b))
  return false;
 *t=(TheronV1NativeLoadedTia){.src=0x208e,.dst=0x2f09,.mode=3,
  .len=24,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
static inline bool lus_us_caller_tile_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xdb ||
    !lus_us_caller_tile_frame(b)) return false;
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
static inline bool lus_us_caller_loop_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *c,unsigned *cycles)
{
 return lus_us_caller_tile_frame(b) &&
  gr_glyph_hash(b,0xa2a4,0x5a,0xa7a8cffdu) &&
  gr_glyph_hash(b,0xa283,14,0x5adb6e1au) &&
  gr_glyph_loop_execute(b,c,cycles,false,0xdb);
}
/* The second glyph is called before the wrapper restores its registers. */
static inline bool lus_us_caller_second_glyph(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *c,unsigned *cycles)
{
 if(!c || !cycles || (c->p&0x28u) || c->pc!=0x5e78u || c->sp!=0xddu ||
    !lus_us_caller_tile_frame(b) ||
    !lusdt_code(b,0x5e78,(const uint8_t[]){0x20,0x19,0xa3,0x68,0x85,0x9f,
      0x68,0x8d,0x73,0x28,0xa2,0x05,0x73,0x09,0x2f,0x8e,0x20,
      0x18,0x00,0x68,0x53,0x10,0x68,0x53,0x20,0x8a,0x4c,0xa5,0x59},29))
  return false;
 if(!lus_push(b,c,0x5e) || !lus_push(b,c,0x7a)) return false;
 c->pc=0xa319; *cycles=7; return true;
}
#endif
