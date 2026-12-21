#ifndef THERON_V1_STARTUP_JP_SELECTED_RETURN_H
#define THERON_V1_STARTUP_JP_SELECTED_RETURN_H
#include "theron_v1_startup_nested_glyph.h"
/* The selected display uses the same restore code with a distinct
 * enclosing far frame and inline descriptor. */
static inline bool gr_jp_selected_return_outer(TheronV1SceneColdMappedBus *b)
{
 return gr_nested_glyph_outer(b,true,0xd9u) &&
  (b->mpr[5]==0x71u || b->mpr[5]==0x70u) && gr_return_code(b,true) &&
  gr_glyph_hash(b,0x59a3,22,0xf736c13bu);
}
static inline bool gr_jp_selected_return_tii(TheronV1NativeLoadedTia *t,
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 if(!t || t->active || !c || (c->p&0x28u) || c->pc!=0x5e5eu ||
    c->sp!=0xddu || (ratio!=3u && ratio!=12u) || !gr_jp_selected_return_outer(b) ||
    b->mpr[5]!=0x71u || !gr_word(b,0x2001,0xd1eau) ||
    !gr_word(b,0x2003,0x5e3du) ||
    !gr_code(b,0x5e5e,(const uint8_t[]){0x73,0x2c,0x2f,0x8e,0x20,0x18,0x00},7)) return false;
 *t=(TheronV1NativeLoadedTia){.src=0x2f2c,.dst=0x208e,.mode=3,
  .len=24,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
static inline bool gr_jp_selected_return_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || !gr_jp_selected_return_outer(b)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 if(c.pc>=0x5e55u && c.pc<=0x5e6cu) {
  unsigned d=c.pc-0x5e3au;
  uint8_t sp=d==27?0xdbu:d<=30?0xdcu:d<=43?0xddu:d<=46?0xdeu:0xdfu;
  if(c.sp!=sp || b->mpr[5]!=(d<=47?0x71u:0x70u) ||
     !gr_word(b,0x2001,0xd1eau) || !gr_word(b,0x2003,0x5e3du)) return false;
  switch(d) {
  case 27: case 30: case 43: case 46:
   if(!gr_pop(b,&c,&c.a)) return false;
   gr_nz(&c,c.a); ++c.pc; n=4; break;
  case 28: case 31:
   if(!theron_v1_scene_cold_bus_write(b,d==28?0x209f:0x2873,c.a)) return false;
   c.pc+=d==28?2u:3u; n=d==28?4u:5u; break;
  case 34: c.x=5; gr_nz(&c,c.x); c.pc+=2; n=2; break;
  case 44: case 47:
   if((d==47 && c.a!=0x70u) ||
      !theron_v1_scene_cold_bus_set_mpr(b,d==44?4u:5u,c.a)) return false;
   c.pc+=2; n=5; break;
  case 49: c.a=c.x; gr_nz(&c,c.a); ++c.pc; n=2; break;
  case 50: c.pc=0x59a3u; n=4; break;
  default: return false;
  }
 } else if(c.pc>=0x59a3u && c.pc<=0x59b6u) {
  unsigned d=c.pc-0x59a3u;
  if(c.sp!=(d<=13?0xdfu:d<=16?0xe0u:0xe1u) || b->mpr[5]!=0x70u)
   return false;
  switch(d) {
  case 0: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 1:
   if(!theron_v1_scene_cold_bus_read(b,0x2001,&v)) return false;
   gr_adc(&c,v); c.pc+=2; n=4; break;
  case 3: case 11: case 14: case 17:
   if(!theron_v1_scene_cold_bus_write(b,d==3?0x2003:d==11?0x2004:d==14?0x2001:0x2002,c.a))
    return false;
   c.pc+=2; n=4; break;
  case 5: c.pc+=(c.p&1u)?2u:4u; n=(c.p&1u)?2u:4u; break;
  case 7:
   if(!theron_v1_scene_cold_bus_read(b,0x2002,&v)) return false;
   ++v;
   if(!theron_v1_scene_cold_bus_write(b,0x2002,v)) return false;
   gr_nz(&c,v); c.pc+=2; n=6; break;
  case 9:
   if(!theron_v1_scene_cold_bus_read(b,0x2002,&c.a)) return false;
   gr_nz(&c,c.a); c.pc+=2; n=4; break;
  case 13: case 16:
   if(!gr_pop(b,&c,&c.a)) return false;
   gr_nz(&c,c.a); ++c.pc; n=4; break;
  case 19:
   if(!theron_v1_scene_cold_bus_read(b,0x2003,&lo) ||
      !theron_v1_scene_cold_bus_read(b,0x2004,&hi)) return false;
   c.pc=(uint16_t)(lo|((unsigned)hi<<8)); n=7; break;
  default: return false;
  }
 } else return false;
 *cpu=c; *cycles=n; return true;
}
#endif
