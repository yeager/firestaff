#ifndef THERON_V1_STARTUP_GROUND_NEXT_H
#define THERON_V1_STARTUP_GROUND_NEXT_H
#include "theron_v1_startup_ground_scan.h"

/* The scan's zero branch resumes at $C8F0/$C8FE. The nonzero
 * branch calls the separate $5B0D/$5B0F arithmetic helper. */
static inline bool theron_v1_startup_ground_next_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || !gr_cont_outer(b,jp) ||
    b->mpr[5]!=0x70u) return false;
 uint16_t q=jp?0xc8b7u:0xc8c5u, s=jp?0xc8f0u:0xc8feu;
 uint16_t h=jp?0x5b0du:0x5b0fu;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 if(c.pc>=s && c.pc<=s+31u) {
  if(c.sp!=0xe5u || !gr_glyph_hash(b,s,34,jp?0x4caf543au:0x8a1104fau))
   return false;
  unsigned d=c.pc-s;
  switch(d) {
  case 0: case 5: case 13: case 21:
   if(!theron_v1_scene_cold_bus_read(b,(uint16_t)
      ((d==0||d==13?(jp?0x2997u:0x2998u):(jp?0x299bu:0x299cu))+c.x),&c.a)) return false;
   gr_nz(&c,c.a); c.pc+=3; n=5; break;
  case 3:
   if(!theron_v1_scene_cold_bus_read(b,0x20b8u,&v)) return false;
   c.p=(uint8_t)((c.p&~1u)|(c.a>=v?1u:0u)); gr_nz(&c,(uint8_t)(c.a-v));
   c.pc+=2; n=4; break;
  case 8: case 16: case 24:
   if(!theron_v1_scene_cold_bus_read(b,d==16?0x20b8u:0x20b9u,&v)) return false;
   gr_add(&c,(uint8_t)~v); c.pc+=2; n=4; break;
  case 10: c.pc+=(c.p&1u)?2u:62u; n=(c.p&1u)?2u:4u; break;
  case 12: c.p|=1u; ++c.pc; n=2; break;
  case 18: case 26:
   if(!theron_v1_scene_cold_bus_write(b,(uint16_t)
      ((d==18?(jp?0x2997u:0x2998u):(jp?0x299bu:0x299cu))+c.x),c.a)) return false;
   c.pc+=3; n=5; break;
  case 29: c.a=2; gr_nz(&c,c.a); c.pc+=2; n=2; break;
  case 31: if(!gr_jsr(b,&c,jp?0x5ba3u:0x5ba5u)) return false; n=7; break;
  default: return false;
  }
 } else if(c.pc>=h && c.pc<=h+36u) {
  if(c.sp!=0xe3u || !gr_word(b,0x21e4u,q+39u) ||
     !gr_glyph_hash(b,h,37,0xb40f4b0fu)) return false;
  unsigned d=c.pc-h;
  switch(d) {
  case 0: c.y=c.a; gr_nz(&c,c.y); ++c.pc; n=2; break;
  case 1: case 5:
   c.pc+=(c.p&2u)?(d==1?33u:29u):2u; n=(c.p&2u)?4u:2u; break;
  case 3:
   if(!theron_v1_scene_cold_bus_write(b,0x2014u,c.x)) return false;
   c.pc+=2; n=4; break;
  case 7:
   if(!theron_v1_scene_cold_bus_write(b,0x2015u,0)) return false;
   c.pc+=2; n=4; break;
  case 9: c.x=0; ++c.pc; n=2; break; /* CLX does not affect N/Z */
  case 10: c.y=0; ++c.pc; n=2; break;
  case 11:
   c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; gr_nz(&c,c.a);
   ++c.pc; n=2; break;
  case 12:
   if(!theron_v1_scene_cold_bus_write(b,0x20c4u,c.a)) return false;
   c.pc+=2; n=4; break;
  case 14: c.pc+=(c.p&1u)?2u:11u; n=(c.p&1u)?2u:4u; break;
  case 16: c.a=c.x; gr_nz(&c,c.a); ++c.pc; n=2; break;
  case 17: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 18: case 22:
   if(!theron_v1_scene_cold_bus_read(b,d==18?0x2014u:0x2015u,&v)) return false;
   gr_add(&c,v); c.pc+=2; n=4; break;
  case 20: c.x=c.a; gr_nz(&c,c.x); ++c.pc; n=2; break;
  case 21: c.a=c.y; gr_nz(&c,c.a); ++c.pc; n=2; break;
  case 24: c.y=c.a; gr_nz(&c,c.y); ++c.pc; n=2; break;
  case 25: case 27: {
   uint16_t a=d==25?0x2014u:0x2015u;
   if(!theron_v1_scene_cold_bus_read(b,a,&v)) return false;
   uint8_t r=(uint8_t)((v<<1)|(d==27?(c.p&1u):0u));
   if(!theron_v1_scene_cold_bus_write(b,a,r)) return false;
   c.p=(uint8_t)((c.p&~1u)|(v>>7)); gr_nz(&c,r); c.pc+=2; n=6; break;
  }
  case 29:
   if(!theron_v1_scene_cold_bus_read(b,0x20c4u,&c.a)) return false;
   gr_nz(&c,c.a); c.pc+=2; n=4; break;
  case 31: c.pc=(uint16_t)(c.pc+((c.p&2u)?2:-20)); n=(c.p&2u)?2u:4u; break;
  case 33: case 36:
   if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi)) return false;
   c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
  case 34: c.x=0; ++c.pc; n=2; break;
  case 35: c.y=0; ++c.pc; n=2; break;
  default: return false;
  }
 } else return false;
 *cpu=c; *cycles=n; return true;
}
#endif
