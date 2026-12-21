#ifndef THERON_V1_STARTUP_JP_COMPACT_TILE_SETUP_H
#define THERON_V1_STARTUP_JP_COMPACT_TILE_SETUP_H
#include "theron_v1_startup_nested_glyph.h"

/* The four tile callers retain their distinct hardware returns. */
static inline bool gr_jp_tile_call_frame(TheronV1SceneColdMappedBus *b,uint8_t sp)
{
 uint16_t at=(uint16_t)(0x2100u|(uint8_t)(sp-4u));
 return gr_nested_glyph_frame(b,true,sp) &&
  ((gr_word(b,at,0xa2adu) && gr_code(b,0xa2abu,(const uint8_t[]){0x20,0x3e,0xa3},3)) ||
   (gr_word(b,at,0xa29cu) && gr_code(b,0xa29au,(const uint8_t[]){0x20,0x3e,0xa3},3)) ||
   (gr_word(b,at,0xa293u) && gr_code(b,0xa291u,(const uint8_t[]){0x20,0x3e,0xa3},3)) ||
   (gr_word(b,at,0xa29cu) && gr_code(b,0xa29au,(const uint8_t[]){0x20,0x3e,0xa3},3)) ||
   (gr_word(b,at,0xa27bu) && gr_code(b,0xa279u,(const uint8_t[]){0x20,0x3e,0xa3},3)) ||
   (gr_word(b,at,0xa261u) && gr_code(b,0xa25fu,(const uint8_t[]){0x20,0x3e,0xa3},3)) ||
   (gr_word(b,at,0xa26au) && gr_code(b,0xa268u,(const uint8_t[]){0x20,0x3e,0xa3},3)) ||
   (gr_word(b,at,0xa252u) && gr_code(b,0xa250u,(const uint8_t[]){0x20,0x57,0xa3},3)) ||
   (gr_word(b,at,0xa241u) && gr_code(b,0xa23fu,(const uint8_t[]){0x20,0x57,0xa3},3)) ||
   (gr_word(b,at,0xa335u) && gr_code(b,0xa334u,(const uint8_t[]){0x44,0x08},2)) ||
   (gr_word(b,at,0xa323u) && gr_code(b,0xa322u,(const uint8_t[]){0x44,0x1a},2)) ||
   (gr_word(b,at,0xa238u) && gr_code(b,0xa236u,(const uint8_t[]){0x20,0x57,0xa3},3)) ||
   (gr_word(b,at,0xa2fdu) && gr_code(b,0xa2fcu,(const uint8_t[]){0x44,0x59},2)) ||
   (gr_word(b,at,0xa30fu) && gr_code(b,0xa30eu,(const uint8_t[]){0x44,0x47},2)));
}

/* First JP tile call prepares the masks and row count. The VDC setup
 * begins at $A1F7 and remains a separate clocked handoff. */
static inline bool gr_jp_compact_tile_setup_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,uint8_t entry_sp)
{
 static const uint8_t code[]={
  0x85,0x90,0x49,0xff,0x85,0x91,0xa5,0x9e,0x0a,0xaa,0xa9,0x08,
  0x38,0xe5,0x9e,0xc5,0xa1,0x90,0x03,0xa5,0xa1,0x3a,0x85,0x92,
  0xad,0x75,0x28,0xf0,0x06,0xa9,0xff,0x85,0x90,0x85,0x91,0x78,0x03,0x01
 };
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=(uint8_t)(entry_sp-5u) ||
    !gr_jp_tile_call_frame(b,entry_sp) ||
    !gr_code(b,0xa357u,code,sizeof code)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
 switch(c.pc) {
 case 0xa357: case 0xa35b: case 0xa36d: case 0xa376: case 0xa378: {
  uint16_t a=c.pc==0xa357||c.pc==0xa376?0x2090:
             c.pc==0xa35b||c.pc==0xa378?0x2091:0x2092;
  if(!theron_v1_scene_cold_bus_write(b,a,c.a)) return false;
  c.pc+=2; n=4; break;
 }
 case 0xa359: c.a^=0xffu; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xa35d: case 0xa36a:
  if(!theron_v1_scene_cold_bus_read(b,c.pc==0xa35d?0x209e:0x20a1,&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xa35f: gr_shift(&c,false); ++c.pc; n=2; break;
 case 0xa360: c.x=c.a; gr_nz(&c,c.x); ++c.pc; n=2; break;
 case 0xa361: case 0xa374:
  c.a=c.pc==0xa361?8u:0xffu; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xa363: c.p|=1u; ++c.pc; n=2; break;
 case 0xa364:
  if(!theron_v1_scene_cold_bus_read(b,0x209e,&v)) return false;
  gr_adc(&c,(uint8_t)~v); c.pc+=2; n=4; break;
 case 0xa366:
  if(!theron_v1_scene_cold_bus_read(b,0x20a1,&v)) return false;
  c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); gr_nz(&c,(uint8_t)(c.a-v));
  c.pc+=2; n=4; break;
 case 0xa368: c.pc+=(c.p&1u)?2u:5u; n=(c.p&1u)?2:4; break;
 case 0xa36c: --c.a; gr_nz(&c,c.a); ++c.pc; n=2; break;
 case 0xa36f:
  if(!theron_v1_scene_cold_bus_read(b,0x2875,&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xa372: c.pc+=(c.p&2u)?8u:2u; n=(c.p&2u)?4:2; break;
 case 0xa37a: c.p|=4u; ++c.pc; n=2; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
