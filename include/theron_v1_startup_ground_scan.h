#ifndef THERON_V1_STARTUP_GROUND_SCAN_H
#define THERON_V1_STARTUP_GROUND_SCAN_H
#include "theron_v1_startup_ground_cont_renderer.h"

/* The inline return enters the instruction stream at $C8B7/$C8C5.
 * JP starts with RMB5 $29; US starts with CLI / AND #$0A.
 * Keep the regional instruction boundaries and flags distinct. */
static inline bool theron_v1_startup_ground_scan_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xe5u ||
    !gr_cont_outer(b,jp) || b->mpr[5]!=0x70u ||
    !gr_glyph_hash(b,jp?0xc8b7u:0xc8c5u,40,jp?0x2726897au:0xbba3f191u))
  return false;
 uint16_t q=jp?0xc8b7u:0xc8c5u;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 unsigned d=(uint16_t)(c.pc-q);
 switch(d) {
 case 0:
  if(jp) {
   if(!theron_v1_scene_cold_bus_read(b,0x2029,&v) ||
      !theron_v1_scene_cold_bus_write(b,0x2029,(uint8_t)(v&~0x20u))) return false;
   c.pc+=2; n=7;
  } else { c.p&=(uint8_t)~4u; ++c.pc; n=2; }
  break;
 case 1:
  if(jp) return false;
  c.a&=0x0au; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 2:
  if(!jp) return false;
  gr_asl(&c); ++c.pc; n=2; break;
 case 3: case 10: case 16:
  if(!theron_v1_scene_cold_bus_write(b,d==3?0x208a:d==10?0x20ba:0x20b8,c.a))
   return false;
  c.pc+=2; n=4; break;
 case 5: gr_asl(&c); ++c.pc; n=2; break;
 case 6: case 8:
  if(!theron_v1_scene_cold_bus_read(b,d==6?0x208a:0x20bb,&v)) return false;
  gr_add(&c,v); c.pc+=2; n=4; break;
 case 12: c.y=c.a; gr_nz(&c,c.y); ++c.pc; n=2; break;
 case 13: case 32: {
  uint16_t addr=(uint16_t)((d==13?0x6cb7u:0x6ccfu)+c.y);
  if(!theron_v1_scene_cold_bus_read(b,addr,&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=3; n=5; break;
 }
 case 18:
  if(!theron_v1_scene_cold_bus_write(b,0x20b9,0)) return false;
  c.pc+=2; n=4; break;
 case 20: case 25:
  if(!theron_v1_scene_cold_bus_read(b,
     (uint16_t)((d==20?(jp?0x2957u:0x2958u):(jp?0x2cfbu:0x2cfcu))+c.x),&c.a))
   return false;
  gr_nz(&c,c.a); c.pc+=3; n=5; break;
 case 23:
  c.pc+=(c.p&2u)?34u:2u; n=(c.p&2u)?4u:2u; break;
 case 28: c.p|=1u; ++c.pc; n=2; break;
 case 29: gr_add(&c,0x9fu); c.pc+=2; n=2; break;
 case 31: c.y=c.a; gr_nz(&c,c.y); ++c.pc; n=2; break;
 case 35:
  if(!theron_v1_scene_cold_bus_read(b,0x20b8,&c.x)) return false;
  gr_nz(&c,c.x); c.pc+=2; n=4; break;
 case 37:
  lo=jp?0x0d:0x0f; hi=0x5b;
  if(!gr_jsr(b,&c,(uint16_t)(lo|((unsigned)hi<<8)))) return false;
  n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
