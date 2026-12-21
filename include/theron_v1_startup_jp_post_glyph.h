#ifndef THERON_V1_STARTUP_JP_POST_GLYPH_H
#define THERON_V1_STARTUP_JP_POST_GLYPH_H
#include "theron_v1_startup_jp_tile_caller.h"
#include "theron_v1_startup_jp_nested_dispatch.h"

/* The third tile entry shares the mask and VDC tail with the first two. */
static inline bool gr_jp_third_tile_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,uint8_t sp)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=(uint8_t)(sp-5u) ||
    !gr_nested_glyph_frame(b,true,sp) ||
    !((gr_word(b,(uint16_t)(0x2100u|(uint8_t)(sp-4u)),0xa2adu) &&
       gr_code(b,0xa2abu,(const uint8_t[]){0x20,0x3e,0xa3},3)) ||
      (gr_word(b,(uint16_t)(0x2100u|(uint8_t)(sp-4u)),0xa29cu) &&
       gr_code(b,0xa29au,(const uint8_t[]){0x20,0x3e,0xa3},3)) ||
      (gr_word(b,(uint16_t)(0x2100u|(uint8_t)(sp-4u)),0xa293u) &&
       gr_code(b,0xa291u,(const uint8_t[]){0x20,0x3e,0xa3},3)) ||
      (gr_word(b,(uint16_t)(0x2100u|(uint8_t)(sp-4u)),0xa29cu) &&
       gr_code(b,0xa29au,(const uint8_t[]){0x20,0x3e,0xa3},3)) ||
      (gr_word(b,(uint16_t)(0x2100u|(uint8_t)(sp-4u)),0xa27bu) &&
       gr_code(b,0xa279u,(const uint8_t[]){0x20,0x3e,0xa3},3)) ||
      (gr_word(b,(uint16_t)(0x2100u|(uint8_t)(sp-4u)),0xa261u) &&
       gr_code(b,0xa25fu,(const uint8_t[]){0x20,0x3e,0xa3},3)) ||
      (gr_word(b,(uint16_t)(0x2100u|(uint8_t)(sp-4u)),0xa26au) &&
       gr_code(b,0xa268u,(const uint8_t[]){0x20,0x3e,0xa3},3)) ||
      gr_word(b,(uint16_t)(0x2100u|(uint8_t)(sp-4u)),0xa323u) ||
      gr_word(b,(uint16_t)(0x2100u|(uint8_t)(sp-4u)),0xa335u)) ||
    !gr_code(b,0xa322,(const uint8_t[]){0x44,0x1a},2) ||
    !gr_glyph_hash(b,0xa33e,25,0xd4b9d9f2u) ||
    !gr_code(b,0xa334,(const uint8_t[]){0x44,0x08},2)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
 switch(c.pc) {
 case 0xa33e: case 0xa342:
  if(!theron_v1_scene_cold_bus_write(b,c.pc==0xa33e?0x2090:0x2091,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xa340: c.a^=0xffu; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xa344: c.a=c.y; gr_nz(&c,c.a); ++c.pc; n=2; break;
 case 0xa345: c.p|=1u; ++c.pc; n=2; break;
 case 0xa346:
  if(!theron_v1_scene_cold_bus_read(b,0x209e,&v)) return false;
  gr_adc(&c,(uint8_t)~v); c.pc+=2; n=4; break;
 case 0xa348: c.y=c.a; gr_nz(&c,c.y); ++c.pc; n=2; break;
 case 0xa349:
  if(!theron_v1_scene_cold_bus_read(b,0x209e,&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xa34b: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0xa34c:
  if(!theron_v1_scene_cold_bus_read(b,0x20a2,&v)) return false;
  gr_adc(&c,v); c.pc+=2; n=4; break;
 case 0xa34e: gr_jp_cmp(&c,c.a,9); c.pc+=2; n=2; break;
 case 0xa350: c.pc=(c.p&1u)?0xa352:0xa354; n=(c.p&1u)?2:4; break;
 case 0xa352: c.a=8; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xa354: c.x=0; ++c.pc; n=2; break;
 case 0xa355: c.pc=0xa36d; n=4; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* The outer character loop retains the wrapper return while its tile
 * calls use their own stack. This frame is also used after a nested glyph
 * has returned to $A4AB. */
static inline bool gr_jp_post_glyph_frame(TheronV1SceneColdMappedBus *b,uint8_t sp)
{
 if(sp!=0xdfu && sp!=0xddu && sp!=0xe6u && sp!=0xd9u && sp!=0xdbu) return false;
 if(!b) return false;
 /* The nested glyph mapper leaves MPR4 mapped to the glyph bank.
  * Validate the enclosing frame against its saved mapping without changing
  * the live bus. Only admit the mapping produced by $44F1. */
 TheronV1SceneColdMappedBus outer=*b;
 if(sp==0xe6u) {
  uint8_t bank,saved;
  if(!theron_v1_scene_cold_bus_read(b,0x2000,&bank) ||
     !theron_v1_scene_cold_bus_read(b,0x21eb,&saved) ||
     (b->mpr[4]!=saved && b->mpr[4]!=(uint8_t)(bank+12u))) return false;
  outer.mpr[4]=saved;
 }
 return (sp==0xe6u?gr_low_jp_frame(&outer,false):
         (sp==0xd9u || sp==0xdbu)?gr_nested_glyph_outer(b,true,sp):
         sp==0xdfu?gr_outer(b,true):gr_cont_outer(b,true)) &&
  b->mpr[5]==0x71u &&
  gr_word(b,(uint16_t)(0x2100u|(uint8_t)(sp+1u)),0x5e54u) &&
  (gr_word(b,0x2001u,sp==0xd9u?0xd1eau:sp==0xdbu?0xd1d0u:sp==0xe6u?0xdaa2u:sp==0xddu?0xc847u:0xc76du) ||
   (sp==0xdbu && gr_word(b,0x2001u,0xd1eau) &&
    gr_code(b,0xd1e8u,(const uint8_t[]){0x20,0x3a,0x5e},3)) ||
   (sp==0xe6u && gr_word(b,0x2001u,0xdaa9u))) &&
  (gr_word(b,0x2003u,0x5e3du) ||
   (sp==0xdbu && gr_word(b,0x21dcu,0x5e54u) &&
    gr_word(b,0x2003u,0xda48u))) &&
  gr_return_code(b,true) && gr_glyph_hash(b,0xa496,0x45,0x16c2f20au) &&
  gr_glyph_hash(b,0xa3fb,12,0x632dedfeu);
}
static inline bool gr_jp_post_glyph_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,uint8_t sp)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || !gr_jp_post_glyph_frame(b,sp))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 unsigned depth;
 if(c.pc>=0xa3fbu && c.pc<=0xa406u) {
  depth=6;
  if(!gr_word(b,(uint16_t)(0x2100u|(uint8_t)(sp-depth+1u)),0xa4d4u)) return false;
 } else if(c.pc>=0xa4bbu && c.pc<=0xa4dau) {
  depth=c.pc==0xa4d2u || c.pc==0xa4d5u?4u:3u;
  if(!gr_word(b,(uint16_t)(0x2100u|(uint8_t)(sp-2u)),0xa4acu)) return false;
 } else if(c.pc==0xa4a8u || c.pc==0xa4abu || c.pc==0xa4adu || c.pc==0xa4b6u || c.pc==0xa4b9u) {
  depth=1;
  /* The returned JSR bytes are dead and may have been overwritten by IRQ. */
 } else depth=0;
 if(c.sp!=(uint8_t)(sp-depth)) return false;
#define R(a,v) do {if(!theron_v1_scene_cold_bus_read(b,(a),&(v))) return false;}while(0)
#define W(a,v) do {if(!theron_v1_scene_cold_bus_write(b,(a),(v))) return false;}while(0)
 switch(c.pc) {
 case 0xa496: c.x=0; ++c.pc; n=2; break;
 case 0xa497: case 0xa4a5:
  R(0x2099,lo); R(0x209a,hi); R((uint16_t)((lo|((unsigned)hi<<8))+c.y),c.a);
  gr_nz(&c,c.a); c.pc+=2; n=7; break;
 case 0xa499: c.pc=(c.p&2u)?0xa4b1:0xa49b; n=(c.p&2u)?4:2; break;
 case 0xa49b: gr_jp_cmp(&c,c.a,10); c.pc+=2; n=2; break;
 case 0xa49d: c.pc=(c.p&2u)?0xa4b5:0xa49f; n=(c.p&2u)?4:2; break;
 case 0xa49f: gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xa4a1: c.pc=(c.p&0x80u)?0xa4a3:0xa4a7; n=(c.p&0x80u)?2:4; break;
 case 0xa4a3: c.x=c.a; gr_nz(&c,c.x); ++c.pc; n=2; break;
 case 0xa4a4: case 0xa4ae: ++c.y; gr_nz(&c,c.y); ++c.pc; n=2; break;
 case 0xa4a7: case 0xa4b5:
  if(!gr_push(b,&c,c.y)) return false;
  ++c.pc; n=3; break;
 case 0xa4a8: case 0xa4b6:
  if(!gr_jsr(b,&c,c.pc==0xa4a8?0xa120u:0xa415u)) return false;
  n=7; break;
 case 0xa4ab: {
  uint16_t raw=c.pc+1u;
  if(!gr_push(b,&c,(uint8_t)(raw>>8)) || !gr_push(b,&c,(uint8_t)raw)) return false;
  c.pc=0xa4bb; n=8; break;
 }
 case 0xa4ad:
  if(!gr_pop(b,&c,&c.y)) return false;
  gr_nz(&c,c.y); ++c.pc; n=4; break;
 case 0xa4d5:
  if(!gr_pop(b,&c,&c.a)) return false;
  gr_nz(&c,c.a); ++c.pc; n=4; break;
 case 0xa4af: case 0xa4b9: case 0xa4d6:
  c.pc=c.pc==0xa4af?0xa496:c.pc==0xa4b9?0xa4ad:0xa4cb; n=4; break;
 case 0xa4b1: W(0x2874,c.y); c.pc+=3; n=5; break;
 case 0xa4b4: case 0xa4da:
  if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi)) return false;
  c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
 case 0xa4bb:
  R(0x209f,v); --v; W(0x209f,v); gr_nz(&c,v); c.pc+=2; n=6; break;
 case 0xa4bd: R(0x2873,c.a); gr_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xa4c0: case 0xa4c8: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0xa4c1: case 0xa4c9:
  R(0x20a4,v); gr_adc(&c,v); c.pc+=2; n=4; break;
 case 0xa4c3: W(0x2873,c.a); c.pc+=3; n=5; break;
 case 0xa4c6: case 0xa4d8:
  if(c.pc==0xa4c6) {R(0x209d,c.a); gr_nz(&c,c.a);}
  else W(0x209d,c.a);
  c.pc+=2; n=4; break;
 case 0xa4cb: gr_jp_cmp(&c,c.a,8); c.pc+=2; n=2; break;
 case 0xa4cd: c.pc=(c.p&1u)?0xa4cf:0xa4d8; n=(c.p&1u)?2:4; break;
 case 0xa4cf: gr_adc(&c,(uint8_t)~8u); c.pc+=2; n=2; break;
 case 0xa4d1: if(!gr_push(b,&c,c.a)) return false; ++c.pc; n=3; break;
 case 0xa4d2: if(!gr_jsr(b,&c,0xa3fb)) return false; n=7; break;
 case 0xa3fb: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0xa3fc: c.a=0x10; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xa3fe: R(0x2093,v); gr_adc(&c,v); c.pc+=2; n=4; break;
 case 0xa400: W(0x2093,c.a); c.pc+=2; n=4; break;
 case 0xa402: c.pc=(c.p&1u)?0xa404:0xa406; n=(c.p&1u)?2:4; break;
 case 0xa404: R(0x2094,v); ++v; W(0x2094,v); gr_nz(&c,v); c.pc+=2; n=6; break;
 case 0xa406:
  if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi)) return false;
  c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
 default: return false;
 }
#undef R
#undef W
 *cpu=c; *cycles=n; return true;
}
#endif
