#ifndef THERON_V1_STARTUP_JP_COMPACT_ROWS_H
#define THERON_V1_STARTUP_JP_COMPACT_ROWS_H
#include "theron_v1_startup_nested_glyph.h"

/* Pack six JP glyph rows after the $44F1 mapper returns. The loop
 * reads the mapped glyph, writes the two RAM row arrays, and stops at
 * the first instruction after the loop ($A2F6). */
static inline bool gr_jp_compact_rows_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,uint8_t entry_sp)
{
 static const uint8_t code[]={
  0xc2,0x62,0x99,0x02,0x2f,0xb1,0x9b,0xa6,0x9d,0xf0,0x09,
  0x02,0x4a,0x7e,0x02,0x2f,0x88,0xd0,0xf9,0x02,
  0x99,0xfc,0x2e,0xc8,0xc0,0x06,0xd0,0xe5
 };
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=(uint8_t)(entry_sp-3u) ||
    !gr_nested_glyph_frame(b,true,entry_sp) || !gr_code(b,0xa2da,code,sizeof code))
  return false;
 uint8_t bank;
 if(!theron_v1_scene_cold_bus_read(b,0x2000,&bank) || b->mpr[4]!=(uint8_t)(bank+12u))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi,v,old;
 switch((uint16_t)(c.pc-0xa2dau)) {
 case 0: c.y=0; ++c.pc; n=2; break; /* CLY */
 case 1: c.a=0; ++c.pc; n=2; break; /* CLA */
 case 2:
  if(!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2f02u+c.y),c.a)) return false;
  c.pc+=3; n=5; break;
 case 5:
  if(!theron_v1_scene_cold_bus_read(b,0x209b,&lo) ||
     !theron_v1_scene_cold_bus_read(b,0x209c,&hi) ||
     !theron_v1_scene_cold_bus_read(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=2; n=7; break;
 case 7:
  if(!theron_v1_scene_cold_bus_read(b,0x209d,&c.x)) return false;
  gr_nz(&c,c.x); c.pc+=2; n=4; break;
 case 9: c.pc+=(c.p&2u)?11u:2u; n=(c.p&2u)?4:2; break;
 case 11: case 19: v=c.x; c.x=c.y; c.y=v; ++c.pc; n=3; break;
 case 12:
  c.p=(c.p&~1u)|(c.a&1u); c.a>>=1; gr_nz(&c,c.a); ++c.pc; n=2; break;
 case 13:
  if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2f02u+c.x),&old)) return false;
  v=(uint8_t)((old>>1)|((c.p&1u)<<7)); c.p=(c.p&~1u)|(old&1u); gr_nz(&c,v);
  if(!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2f02u+c.x),v)) return false;
  c.pc+=3; n=7; break;
 case 16: --c.y; gr_nz(&c,c.y); ++c.pc; n=2; break;
 case 17: c.pc+=(c.p&2u)?2u:(uint16_t)-5; n=(c.p&2u)?2:4; break;
 case 20:
  if(!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2efcu+c.y),c.a)) return false;
  c.pc+=3; n=5; break;
 case 23: ++c.y; gr_nz(&c,c.y); ++c.pc; n=2; break;
 case 24:
  c.p=(c.p&~1u)|(c.y>=6u); gr_nz(&c,(uint8_t)(c.y-6u)); c.pc+=2; n=2; break;
 case 26: c.pc+=(c.p&2u)?2u:(uint16_t)-25; n=(c.p&2u)?2:4; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* The first JP tile call follows the six-row packing loop.
 * BSR leaves its real return on the stack for the tile owner. */
static inline bool gr_jp_compact_tile_entry_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,uint8_t entry_sp)
{
 static const uint8_t code[]={0xa6,0x9d,0xbd,0x00,0xa1,0xc2,0x44,0x59};
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=(uint8_t)(entry_sp-3u) ||
    !gr_nested_glyph_frame(b,true,entry_sp) || !gr_code(b,0xa2f6,code,sizeof code))
  return false;
 uint8_t bank,v; TheronV1ColdCpu c=*cpu; unsigned n;
 if(!theron_v1_scene_cold_bus_read(b,0x2000,&bank) || b->mpr[4]!=(uint8_t)(bank+12u))
  return false;
 switch(c.pc) {
 case 0xa2f6:
  if(!theron_v1_scene_cold_bus_read(b,0x209d,&c.x)) return false;
  gr_nz(&c,c.x); c.pc+=2; n=4; break;
 case 0xa2f8:
  if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0xa100u+c.x),&v)) return false;
  c.a=v; gr_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xa2fb: c.y=0; ++c.pc; n=2; break; /* CLY does not change flags. */
 case 0xa2fc:
  if(!gr_push(b,&c,0xa2) || !gr_push(b,&c,0xfd)) return false;
  c.pc=0xa357; n=8; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
