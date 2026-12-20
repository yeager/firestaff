#ifndef THERON_V1_STARTUP_GROUND_GLYPH_H
#define THERON_V1_STARTUP_GROUND_GLYPH_H
#include "theron_v1_startup_ground_renderer.h"
#include "theron_v1_native_loaded_entry.h"

/* First selected ground glyph. The source TII is interrupt-atomic, but
 * its bus cycles may span host frames. The caller owns the transfer clock.
 * The branch target is a separate shared glyph-loop boundary. */
static inline bool gr_glyph_frame(TheronV1SceneColdMappedBus *b,bool jp)
{
 uint16_t w=jp?0x5e3a:0x5e60, raw=jp?0xc76d:0xc77b;
 const uint8_t call[]={0x20,jp?0x7d:0x0a,jp?0xa4:0xa3};
 const uint8_t code[]={0x73,0x8e,0x20,jp?0x2c:0x09,0x2f,0x18,0x00,
                       0x86,0x9d,0x84,0x9e,0xa5,0x07,0x80,jp?0x95:0x8b};
 return gr_outer(b,jp) && b->mpr[5]==0x71u &&
  gr_word(b,0x21e0,(uint16_t)(w+23u)) && gr_eq(b,0x21e4,b->mpr[4]) && gr_eq(b,0x21e5,0x70u) &&
  gr_word(b,0x2001,raw) &&
  gr_word(b,0x2003,(uint16_t)(w+3u)) && gr_code(b,(uint16_t)(w+21u),call,sizeof call) &&
  gr_code(b,jp?0xa47d:0xa30a,code,sizeof code);
}
static inline bool theron_v1_startup_ground_glyph_begin(
 TheronV1NativeLoadedTia *t,TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c,bool jp,unsigned ratio)
{
 if(!t || t->active || !c || (c->p&0x28u) || c->sp!=0xdfu ||
    c->pc!=(jp?0xa47du:0xa30au) || (ratio!=3u && ratio!=12u) ||
    !gr_glyph_frame(b,jp)) return false;
 *t=(TheronV1NativeLoadedTia){.src=0x208e,.dst=jp?0x2f2c:0x2f09,.mode=3,
     .len=24,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
static inline bool theron_v1_startup_ground_glyph_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xdfu ||
    !gr_glyph_frame(b,jp)) return false;
 uint16_t base=jp?0xa47d:0xa30a;
 TheronV1ColdCpu c=*cpu; unsigned n;
 if(c.pc==base+7u || c.pc==base+9u) {
  if(!theron_v1_scene_cold_bus_write(b,c.pc==base+7u?0x209d:0x209e,
       c.pc==base+7u?c.x:c.y)) return false;
  c.pc+=2u; n=4;
 } else if(c.pc==base+11u) {
  if(!theron_v1_scene_cold_bus_read(b,0x2007,&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=2u; n=4;
 } else if(c.pc==base+13u) {
  c.pc=jp?0xa421u:0xa2a4u; n=4;
 } else return false;
 *cpu=c; *cycles=n; return true;
}
#endif
