#ifndef THERON_V1_STARTUP_US_EXTRA_TAIL_H
#define THERON_V1_STARTUP_US_EXTRA_TAIL_H
#include "theron_v1_startup_nested_glyph.h"
#include "theron_v1_startup_low_us_glyph_copy.h"

/* $A332 calls the source's row/column advance routine at $A342.
 * The BSR replaces the previous glyph's return in the stack. */
static inline bool gr_us_extra_tail_parent(TheronV1SceneColdMappedBus *b,uint8_t sp)
{
 return (sp==0xdfu || sp==0xddu || sp==0xe6u || sp==0xd9u || sp==0xdbu) &&
  ((sp==0xd9u || sp==0xdbu)?gr_nested_glyph_outer(b,false,sp):sp==0xe6u?lus_copy_outer(b):sp==0xdfu?(gr_outer(b,false) || gr_second_renderer_outer(b,false)):gr_cont_outer(b,false)) &&
  b->mpr[5]==0x71u &&
  gr_word(b,(uint16_t)(0x2100u|(uint8_t)(sp+1u)),0x5e7au) &&
  (sp==0xdbu ? (gr_word(b,0x2001u,0xd1d0u) ||
                 (gr_us_display_live_outer(b) && gr_word(b,0x2001u,0xd1eau))) :
   sp==0xd9u ? gr_word(b,0x2001u,0xd1eau) :
   sp==0xdfu && gr_second_renderer_outer(b,false) ? gr_word(b,0x2001u,0xc8a1u) :
   (gr_word(b,0x2001u,sp==0xddu?0xc855u:sp==0xe6u?0xdab5u:0xc77bu) ||
    (sp==0xe6u && gr_word(b,0x2001u,0xdabcu)))) && gr_word(b,0x2003u,0x5e63u) &&
  gr_return_code(b,false) &&
  gr_glyph_hash(b,0xa319u,39u,0xb896d208u) &&
  gr_glyph_hash(b,0xa342u,32u,0x3d7af153u) &&
  gr_glyph_hash(b,0xa277u,12u,0x632dedfeu);
}
static inline bool gr_us_extra_tail_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,uint8_t entry_sp)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || !gr_us_extra_tail_parent(b,entry_sp))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 if(c.pc==0xa332u) {
  /* The previous JSR has returned. Its old stack bytes are free for
   * interrupt entry, so qualify the live wrapper and saved Y depth only. */
  if(c.sp!=(uint8_t)(entry_sp-1u)) return false;
  uint16_t raw=c.pc+1u;
  if(!gr_push(b,&c,(uint8_t)(raw>>8)) || !gr_push(b,&c,(uint8_t)raw)) return false;
  c.pc=0xa342u; n=8;
 } else if(c.pc==0xa334u || c.pc==0xa335u || c.pc==0xa336u) {
  if(c.sp!=(uint8_t)(entry_sp-(c.pc==0xa334u?1u:0u))) return false;
  if(c.pc==0xa334u) { if(!gr_pop(b,&c,&c.y)) return false; gr_nz(&c,c.y); ++c.pc; n=4; }
  else if(c.pc==0xa335u) { ++c.y; gr_nz(&c,c.y); ++c.pc; n=2; }
  else { c.pc=0xa31cu; n=4; }
 } else {
  bool inner=c.pc>=0xa277u && c.pc<=0xa282u;
  bool saved=c.pc==0xa359u || c.pc==0xa35cu;
  uint8_t expected=(uint8_t)(entry_sp-(inner?6u:saved?4u:3u));
  if(c.sp!=expected ||
     !gr_word(b,(uint16_t)(0x2100u|(uint8_t)(entry_sp-2u)),0xa333u) ||
     (inner && !gr_word(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),0xa35bu)))
   return false;
  switch(c.pc) {
  case 0xa342:
   if(!theron_v1_scene_cold_bus_read(b,0x209f,&v)) return false;
   --v; if(!theron_v1_scene_cold_bus_write(b,0x209f,v)) return false;
   gr_nz(&c,v); c.pc+=2; n=6; break;
  case 0xa344:
   if(!theron_v1_scene_cold_bus_read(b,0x2873,&c.a)) return false;
   gr_nz(&c,c.a); c.pc+=3; n=5; break;
  case 0xa347: case 0xa34f: case 0xa277: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 0xa348: case 0xa350: case 0xa27a:
   if(!theron_v1_scene_cold_bus_read(b,c.pc==0xa27au?0x2093u:0x20a4u,&v)) return false;
   gr_adc(&c,v); c.pc+=2; n=4; break;
  case 0xa34a:
   if(!theron_v1_scene_cold_bus_write(b,0x2873,c.a)) return false;
   c.pc+=3; n=5; break;
  case 0xa34d:
   if(!theron_v1_scene_cold_bus_read(b,0x209d,&c.a)) return false;
   gr_nz(&c,c.a); c.pc+=2; n=4; break;
  case 0xa352:
   c.p=(c.p&~1u)|(c.a>=8u); gr_nz(&c,(uint8_t)(c.a-8u)); c.pc+=2; n=2; break;
  case 0xa354: c.pc=(c.p&1u)?0xa356u:0xa35fu; n=(c.p&1u)?2u:4u; break;
  case 0xa356:
   gr_adc(&c,(uint8_t)~8u); c.pc+=2; n=2; break;
  case 0xa358:
   if(!gr_push(b,&c,c.a)) return false;
   ++c.pc; n=3; break;
  case 0xa359:
   if(!gr_jsr(b,&c,0xa277u)) return false;
   n=7; break;
  case 0xa35c:
   if(!gr_pop(b,&c,&c.a)) return false;
   gr_nz(&c,c.a); ++c.pc; n=4; break;
  case 0xa35d: c.pc=0xa352u; n=4; break;
  case 0xa35f:
   if(!theron_v1_scene_cold_bus_write(b,0x209d,c.a)) return false;
   c.pc+=2; n=4; break;
  case 0xa361: case 0xa282: {
   uint16_t want=c.pc==0xa361u?0xa333u:0xa35bu;
   if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi) || (lo|((unsigned)hi<<8))!=want)
    return false;
   c.pc=(uint16_t)(want+1u); n=7; break;
  }
  case 0xa278: c.a=0x10; gr_nz(&c,c.a); c.pc+=2; n=2; break;
  case 0xa27c:
   if(!theron_v1_scene_cold_bus_write(b,0x2093,c.a)) return false;
   c.pc+=2; n=4; break;
  case 0xa27e: c.pc=(c.p&1u)?0xa280u:0xa282u; n=(c.p&1u)?2u:4u; break;
  case 0xa280:
   if(!theron_v1_scene_cold_bus_read(b,0x2094,&v)) return false;
   ++v; if(!theron_v1_scene_cold_bus_write(b,0x2094,v)) return false;
   gr_nz(&c,v); c.pc+=2; n=6; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}
#endif
