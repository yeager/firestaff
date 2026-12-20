#ifndef THERON_V1_STARTUP_US_TILE_SETUP_H
#define THERON_V1_STARTUP_US_TILE_SETUP_H
#include "theron_v1_startup_nested_glyph.h"

/* Both direct tile calls use the same setup and VDC body. The second
 * BSR at $A18A has a different saved return from the first $A178 BSR. */
static inline bool gr_us_tile_call_frame(TheronV1SceneColdMappedBus *b,uint8_t sp)
{
 uint16_t at=(uint16_t)(0x2100u|(uint8_t)(sp-4u));
 return gr_nested_glyph_frame(b,false,sp) &&
  ((gr_word(b,at,0xa179u) &&
    gr_code(b,0xa178u,(const uint8_t[]){0x44,0x59},2)) ||
   (gr_word(b,at,0xa18bu) &&
    gr_code(b,0xa18au,(const uint8_t[]){0x44,0x47},2)) ||
   (gr_word(b,at,0xa19fu) &&
    gr_code(b,0xa19eu,(const uint8_t[]){0x44,0x1a},2)) ||
   (gr_word(b,at,0xa1b1u) &&
    gr_code(b,0xa1b0u,(const uint8_t[]){0x44,0x08},2)));
}

/* First US tile call prepares the masks and row count. The VDC setup
 * begins at $A1F7 and remains a separate clocked handoff. */
static inline bool gr_us_nested_tile_setup_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,uint8_t entry_sp)
{
 static const uint8_t code[]={
  0x85,0x90,0x49,0xff,0x85,0x91,0xa5,0x9e,0x0a,0xaa,0xa9,0x08,
  0x38,0xe5,0x9e,0xc5,0xa1,0x90,0x03,0xa5,0xa1,0x3a,0x85,0x92,
  0xad,0x75,0x28,0xf0,0x06,0xa9,0xff,0x85,0x90,0x85,0x91,0x78,0x03,0x01
 };
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=(uint8_t)(entry_sp-5u) ||
    !gr_us_tile_call_frame(b,entry_sp) ||
    !gr_code(b,0xa1d3u,code,sizeof code)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
 switch(c.pc) {
 case 0xa1d3: case 0xa1d7: case 0xa1e9: case 0xa1f2: case 0xa1f4: {
  uint16_t a=c.pc==0xa1d3||c.pc==0xa1f2?0x2090:
             c.pc==0xa1d7||c.pc==0xa1f4?0x2091:0x2092;
  if(!theron_v1_scene_cold_bus_write(b,a,c.a)) return false;
  c.pc+=2; n=4; break;
 }
 case 0xa1d5: c.a^=0xffu; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xa1d9: case 0xa1e6:
  if(!theron_v1_scene_cold_bus_read(b,c.pc==0xa1d9?0x209e:0x20a1,&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xa1db: gr_shift(&c,false); ++c.pc; n=2; break;
 case 0xa1dc: c.x=c.a; gr_nz(&c,c.x); ++c.pc; n=2; break;
 case 0xa1dd: case 0xa1f0:
  c.a=c.pc==0xa1dd?8u:0xffu; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xa1df: c.p|=1u; ++c.pc; n=2; break;
 case 0xa1e0:
  if(!theron_v1_scene_cold_bus_read(b,0x209e,&v)) return false;
  gr_adc(&c,(uint8_t)~v); c.pc+=2; n=4; break;
 case 0xa1e2:
  if(!theron_v1_scene_cold_bus_read(b,0x20a1,&v)) return false;
  c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); gr_nz(&c,(uint8_t)(c.a-v));
  c.pc+=2; n=4; break;
 case 0xa1e4: c.pc+=(c.p&1u)?2u:5u; n=(c.p&1u)?2:4; break;
 case 0xa1e8: --c.a; gr_nz(&c,c.a); ++c.pc; n=2; break;
 case 0xa1eb:
  if(!theron_v1_scene_cold_bus_read(b,0x2875,&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xa1ee: c.pc+=(c.p&2u)?8u:2u; n=(c.p&2u)?4:2; break;
 case 0xa1f6: c.p|=4u; ++c.pc; n=2; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
