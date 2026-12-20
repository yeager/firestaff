#ifndef THERON_V1_STARTUP_LOW_JP_POST_H
#define THERON_V1_STARTUP_LOW_JP_POST_H
#include "theron_v1_startup_low_jp_loop.h"
#include "theron_v1_startup_extra_glyph.h"
#include "theron_v1_startup_ground_return.h"

/* The low-JP wrapper calls the additional glyph with its own saved mapper
 * frame. Nested glyph calls are separate handoffs. */
static inline bool theron_v1_startup_low_jp_post_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || !gr_low_jp_frame(b,false) ||
    !gr_return_code(b,true)) return false;
 if(cpu->pc==0x5e52u) {
  if(cpu->sp!=0xe8u || !gr_glyph_hash(b,0xa48c,47,0x51c6d0c0u) ||
     !gr_glyph_hash(b,0xa496,0x45,0x16c2f20au) ||
     !gr_glyph_hash(b,0xa3fb,12,0x632dedfeu)) return false;
  if(!gr_jsr(b,cpu,0xa48cu)) return false;
  *cycles=7; return true;
 }
 return gr_extra_glyph_step(b,cpu,cycles,true,0xe6u);
}
/* Restore the low-JP wrapper after the additional glyph returns.
 * The saved mapper bytes are consumed once; IRQs may reuse popped slots. */
static inline bool gr_low_jp_return_outer(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t outer[]={0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,
  0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
 return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
  b->mpr[2]==0x68 && b->mpr[3]==0x6f && b->mpr[6]==0x6a && b->mpr[7]==0 &&
  gr_code(b,0x21ef,outer,sizeof outer) && gr_return_code(b,true) &&
  gr_glyph_hash(b,0x59a3,22,0xf736c13bu);
}
static inline bool gr_low_jp_return_tii(TheronV1NativeLoadedTia *t,
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 if(!t || t->active || !c || (c->p&0x28u) || c->pc!=0x5e5eu ||
    c->sp!=0xeau || (ratio!=3u && ratio!=12u) || !gr_low_jp_return_outer(b) ||
    b->mpr[5]!=0x71u || !gr_word(b,0x2001,0xdaa2u) ||
    !gr_word(b,0x2003,0x5e3du)) return false;
 *t=(TheronV1NativeLoadedTia){.src=0x2f2c,.dst=0x208e,.mode=3,
  .len=24,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
static inline bool gr_low_jp_return_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || !gr_low_jp_return_outer(b)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 if(c.pc>=0x5e55u && c.pc<=0x5e6cu) {
  unsigned d=c.pc-0x5e3au;
  uint8_t sp=d==27?0xe8u:d<=30?0xe9u:d<=43?0xeau:d<=46?0xebu:0xecu;
  if(c.sp!=sp || b->mpr[5]!=(d<=47?0x71u:0x70u) ||
     !gr_word(b,0x2001,0xdaa2u) || !gr_word(b,0x2003,0x5e3du)) return false;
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
  if(c.sp!=(d<=13?0xecu:d<=16?0xedu:0xeeu) || b->mpr[5]!=0x70u)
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
