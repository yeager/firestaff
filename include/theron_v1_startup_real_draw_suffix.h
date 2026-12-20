#ifndef THERON_V1_STARTUP_REAL_DRAW_SUFFIX_H
#define THERON_V1_STARTUP_REAL_DRAW_SUFFIX_H
#include "theron_v1_startup_real_draw.h"

/* Resume after the mask or the short branch. The inline bitmap descriptor
 * is writable and is populated by the stores below. Stop after the JSR. */
static inline bool gr_real_draw_suffix(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->x<5u || cpu->x>10u ||
    !gr_real_draw_frame(b,jp,cpu->sp)) return false;
 uint16_t s=jp?0x4958u:0x495eu;
 const uint8_t code[]={0xa9,0,0xe0,0,0xf0,2,0xa9,8,
  0x8d,jp?0x98:0x9e,0x49,0xa0,8,0xe0,5,0x90,1,0x88,
  0x8c,jp?0x9c:0xa2,0x49,0xbd,jp?0x9e:0xa4,0x49,
  0x8d,jp?0x99:0x9f,0x49,0xbd,jp?0xa9:0xaf,0x49,
  0x8d,jp?0x9b:0xa1,0x49,0xa0,8,0x84,7,0x20,jp?0xa8:0xae,0x48};
 if(!gr_code(b,s+24u,code,sizeof code)) return false;
 unsigned d=(uint16_t)(cpu->pc-s), n;
 TheronV1ColdCpu c=*cpu;
 switch(d) {
 case 24: case 30: c.a=d==24?0:8; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 26: case 37: {
  uint8_t v=d==26?0:5;
  c.p=(c.p&~1u)|(c.x>=v); gr_nz(&c,(uint8_t)(c.x-v));
  c.pc+=2; n=2; break;
 }
 case 28: c.pc+=(c.p&2u)?4u:2u; n=(c.p&2u)?4:2; break;
 case 32: case 48: case 54: {
  uint16_t a=(uint16_t)(s+(d==32?64u:d==48?65u:67u));
  if(!theron_v1_scene_cold_bus_write(b,a,c.a)) return false;
  c.pc+=3; n=5; break;
 }
 case 35: case 57: c.y=8; gr_nz(&c,c.y); c.pc+=2; n=2; break;
 case 39: c.pc+=(c.p&1u)?2u:3u; n=(c.p&1u)?2:4; break;
 case 41: --c.y; gr_nz(&c,c.y); ++c.pc; n=2; break;
 case 42:
  if(!theron_v1_scene_cold_bus_write(b,s+68u,c.y)) return false;
  c.pc+=3; n=5; break;
 case 45: case 51:
  if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(s+(d==45?70u:81u)+c.x),&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=3; n=5; break;
 case 59:
  if(!theron_v1_scene_cold_bus_write(b,0x2007u,c.y)) return false;
  c.pc+=2; n=4; break;
 case 61: if(!gr_jsr(b,&c,jp?0x48a8u:0x48aeu)) return false; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
