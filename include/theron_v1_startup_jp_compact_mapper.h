#ifndef THERON_V1_STARTUP_JP_COMPACT_MAPPER_H
#define THERON_V1_STARTUP_JP_COMPACT_MAPPER_H
#include "theron_v1_startup_nested_glyph.h"

static inline bool gr_jp_compact_mapper_frame(TheronV1SceneColdMappedBus *b,
 uint16_t pc,uint8_t entry_sp)
{
 if(!b) return false;
 TheronV1SceneColdMappedBus frame=*b;
 if(entry_sp==0xe6u && pc>=0x44f8u && pc<=0x44fau) {
  uint8_t saved;
  if(!theron_v1_scene_cold_bus_read(b,0x21ebu,&saved)) return false;
  frame.mpr[4]=saved;
 }
 return gr_nested_glyph_frame(&frame,true,entry_sp);
}
/* $44F1 maps the JP glyph source into MPR4, then restores A and P.
 * RTS resumes the address builder at $A2DA. */
static inline bool gr_jp_compact_mapper_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,uint8_t entry_sp)
{
 static const uint8_t code[]={0x08,0x48,0x18,0x65,0x00,0x53,0x10,0x68,0x28,0x60};
 if(!b || !cpu || !cycles || (cpu->p&0x28u) ||
    !gr_jp_compact_mapper_frame(b,cpu->pc,entry_sp) ||
    !gr_word(b,(uint16_t)(0x2100u|(uint8_t)(entry_sp-4u)),0xa2d9u) ||
    !gr_code(b,0xa2d7u,(const uint8_t[]){0x20,0xf1,0x44},3) ||
    !gr_code(b,0x44f1u,code,sizeof code)) return false;
 unsigned d=(uint16_t)(cpu->pc-0x44f1u),depth;
 switch(d) {
 case 0: case 9: depth=5; break;
 case 1: case 8: depth=6; break;
 case 2: case 3: case 5: case 7: depth=7; break;
 default: return false;
 }
 if(cpu->sp!=(uint8_t)(entry_sp-depth)) return false;
 uint8_t v,lo,hi; TheronV1ColdCpu c=*cpu; unsigned n;
 if(d>=7u) {
  if(!theron_v1_scene_cold_bus_read(b,0x2000,&v) || b->mpr[4]!=(uint8_t)(v+0x0cu))
   return false;
 }
 switch(d) {
 case 0: if(!gr_push(b,&c,(uint8_t)(c.p|0x10u))) return false; ++c.pc; n=3; break;
 case 1: if(!gr_push(b,&c,c.a)) return false; ++c.pc; n=3; break;
 case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 3:
  if(!theron_v1_scene_cold_bus_read(b,0x2000,&v)) return false;
  gr_adc(&c,v); c.pc+=2; n=4; break;
 case 5:
  if(!theron_v1_scene_cold_bus_set_mpr(b,4,c.a)) return false;
  c.pc+=2; n=5; break;
 case 7: if(!gr_pop(b,&c,&c.a)) return false; gr_nz(&c,c.a); ++c.pc; n=4; break;
 case 8: if(!gr_pop(b,&c,&c.p)) return false; c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
 case 9:
  if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi) ||
     (lo|((unsigned)hi<<8))!=0xa2d9u) return false;
  c.pc=0xa2dau; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
