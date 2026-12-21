#ifndef THERON_V1_STARTUP_GROUND_RETURN_H
#define THERON_V1_STARTUP_GROUND_RETURN_H
#include "theron_v1_startup_ground_glyph_loop.h"
#include "theron_v1_startup_ground_second_renderer.h"

/* The wrapper calls a second glyph routine before restoring its saved
 * registers. The TII and mapper jump follow that call. */
static inline bool gr_return_code(TheronV1SceneColdMappedBus *b,bool jp)
{
 uint16_t w=jp?0x5e3au:0x5e60u;
 const uint8_t code[]={0x20,jp?0x8c:0x19,jp?0xa4:0xa3,0x68,0x85,0x9f,
  0x68,0x8d,0x73,0x28,0xa2,0x05,0x73,jp?0x2c:0x09,0x2f,0x8e,0x20,
  0x18,0x00,0x68,0x53,0x10,0x68,0x53,0x20,0x8a,0x4c,jp?0xa3:0xa5,0x59};
 return gr_code(b,w+24u,code,sizeof code);
}

/* Restore the selected glyph wrapper and its inline continuation. The
 * reverse TII is timed by the bridge, with no IRQ sampling within the TII. */
static inline bool gr_return_begin(TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c,bool jp)
{
 uint16_t w=jp?0x5e3a:0x5e60;
 return c && !(c->p&0x28u) && c->pc==w+24u && c->sp==0xe1u &&
  gr_outer(b,jp) && b->mpr[5]==0x71u &&
  gr_word(b,0x21e0,w+23u) &&
  gr_eq(b,0x21e5,0x70u) && gr_word(b,0x2001,jp?0xc76d:0xc77b) &&
  gr_word(b,0x2003,w+3u) &&
  gr_return_code(b,jp) &&
  gr_glyph_hash(b,jp?0x59a3:0x59a5,22,0xf736c13bu) &&
  gr_glyph_hash(b,jp?0xc7dd:0xc7eb,40,jp?0x4f265fc5u:0xb5d8badd);
}
static inline bool gr_return_tii_impl(TheronV1NativeLoadedTia *t,
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,bool jp,unsigned ratio,bool second)
{
 if(!t || t->active || !c || (c->p&0x28u) || c->sp!=0xe3u ||
    c->pc!=(jp?0x5e5eu:0x5e84u) || (ratio!=3u && ratio!=12u) ||
    !(second?gr_second_renderer_outer(b,jp):gr_outer(b,jp)) || b->mpr[5]!=0x71u || !gr_eq(b,0x21e5,0x70u)) return false;
 *t=(TheronV1NativeLoadedTia){.src=jp?0x2f2c:0x2f09,.dst=0x208e,.mode=3,
  .len=24,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
static inline bool gr_return_tii(TheronV1NativeLoadedTia *t,
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,bool jp,unsigned ratio)
{ return gr_return_tii_impl(t,b,c,jp,ratio,false); }
static inline bool gr_second_glyph_return_tii(TheronV1NativeLoadedTia *t,
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{ return gr_return_tii_impl(t,b,c,false,ratio,true); }

/* Execute one instruction, excluding the reverse TII. Stops at the next
 * far/mapper JSR or alternate branch, before the next owner takes over. */
static inline bool gr_return_step_impl(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,bool jp,bool second)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || !(second?gr_second_renderer_outer(b,jp):gr_outer(b,jp))) return false;
 uint16_t w=jp?0x5e3a:0x5e60, h=jp?0x59a3:0x59a5, q=jp?0xc7dd:0xc7eb;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v,lo,hi;
 if(c.pc>=w+24u && c.pc<=w+50u) {
  unsigned d=c.pc-w;
  uint8_t sp=d==24 || d==27?0xe1:d<=30?0xe2:d<=43?0xe3:d<=46?0xe4:0xe5;
  if(c.sp!=sp || b->mpr[5]!=(d<=47u?0x71u:0x70u) ||
     !gr_word(b,0x2001,second?0xc8a1:jp?0xc76d:0xc77b) || !gr_word(b,0x2003,w+3u) ||
     !gr_eq(b,0x21e5,0x70u)) return false;
  switch(d) {
  case 24:
   if(!gr_jsr(b,&c,jp?0xa48cu:0xa319u)) return false;
   n=7; break;
  case 27: case 30: case 43: case 46:
   if(!gr_pop(b,&c,&c.a)) return false;
   gr_nz(&c,c.a); ++c.pc; n=4; break;
  case 28:
   if(!theron_v1_scene_cold_bus_write(b,0x209f,c.a)) return false;
   c.pc+=2; n=4; break;
  case 31:
   if(!theron_v1_scene_cold_bus_write(b,0x2873,c.a)) return false;
   c.pc+=3; n=5; break;
  case 34: c.x=5; gr_nz(&c,c.x); c.pc+=2; n=2; break;
  case 44: case 47:
   /* PLA supplies the saved MPR4. An IRQ may reuse its stack
    * slot before TAM, so only the separately fixed MPR5 is checked. */
   if((d==47 && c.a!=0x70u) ||
      !theron_v1_scene_cold_bus_set_mpr(b,d==44?4u:5u,c.a)) return false;
   c.pc+=2; n=5; break;
  case 49: c.a=c.x; gr_nz(&c,c.a); ++c.pc; n=2; break;
  case 50: c.pc=h; n=4; break;
  default: return false;
  }
 } else if(c.pc>=h && c.pc<=h+19u) {
  unsigned d=c.pc-h;
  uint8_t sp=d<=13u?0xe5u:d<=16u?0xe6u:0xe7u;
  if(c.sp!=sp || b->mpr[5]!=0x70u) return false;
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
 } else if(c.pc==q) {
  /* The inline offset lands on RTS, immediately before the next
   * selected-slot test. The enclosing far trampoline owns the return. */
  if(c.sp!=0xe7u || b->mpr[5]!=0x70u || !gr_eq(b,q,0x60u) ||
     !gr_word(b,0x21e8,jp?0x4577u:0x457du)) return false;
  if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi)) return false;
  c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7;
 } else return false;
 *cpu=c; *cycles=n; return true;
}
static inline bool gr_return_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{ return gr_return_step_impl(b,cpu,cycles,jp,false); }
static inline bool gr_second_glyph_return_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{ return gr_return_step_impl(b,cpu,cycles,false,true); }
#endif
