#ifndef THERON_V1_STARTUP_US_TILE_ADJUST_H
#define THERON_V1_STARTUP_US_TILE_ADJUST_H
#include "theron_v1_startup_us_tile_caller.h"

/* $A1B0 calls the third tile setup at $A1BA. Its return is
 * $A1B2, with the original enclosing glyph frame still below it.
 * The common setup at $A1E9 and VDC body retain that frame. */
static inline bool gr_us_tile_adjust_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,uint8_t entry_sp)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=(uint8_t)(entry_sp-5u) ||
    !gr_us_tile_call_frame(b,entry_sp) ||
    !(gr_word(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+1u)),0xa19fu) ||
      gr_word(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+1u)),0xa1b1u)) ||
    !gr_glyph_hash(b,0xa1bau,0x3du,0x49d9256du)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
 switch(c.pc) {
 case 0xa1ba: case 0xa1be:
  if(!theron_v1_scene_cold_bus_write(b,c.pc==0xa1bau?0x2090u:0x2091u,c.a))
   return false;
  c.pc+=2; n=4; break;
 case 0xa1bc: c.a^=0xffu; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xa1c0: c.a=c.y; gr_nz(&c,c.a); ++c.pc; n=2; break;
 case 0xa1c1: c.p|=1u; ++c.pc; n=2; break;
 case 0xa1c2:
  if(!theron_v1_scene_cold_bus_read(b,0x209eu,&v)) return false;
  gr_adc(&c,(uint8_t)~v); c.pc+=2; n=4; break;
 case 0xa1c4: c.y=c.a; gr_nz(&c,c.y); ++c.pc; n=2; break;
 case 0xa1c5:
  if(!theron_v1_scene_cold_bus_read(b,0x209eu,&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xa1c7: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0xa1c8:
  if(!theron_v1_scene_cold_bus_read(b,0x20a2u,&v)) return false;
  gr_adc(&c,v); c.pc+=2; n=4; break;
 case 0xa1ca:
  c.p=(uint8_t)((c.p&~1u)|(c.a>=9u)); gr_nz(&c,(uint8_t)(c.a-9u));
  c.pc+=2; n=2; break;
 case 0xa1cc:
  c.pc=(c.p&1u)?0xa1ceu:0xa1d0u; n=(c.p&1u)?2u:4u; break;
 case 0xa1ce: c.a=8; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xa1d0: c.x=0; ++c.pc; n=2; break; /* CLX preserves flags. */
 case 0xa1d1: c.pc=0xa1e9u; n=4; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
