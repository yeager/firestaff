#ifndef THERON_V1_STARTUP_EXTRA_GLYPH_H
#define THERON_V1_STARTUP_EXTRA_GLYPH_H
#include "theron_v1_startup_ground_glyph_loop.h"
#include "theron_v1_startup_low_us_glyph_copy.h"
static inline void gr_extra_cmp(TheronV1ColdCpu *c,uint8_t v)
{
 c->p=(uint8_t)((c->p&~1u)|(c->a>=v?1u:0u));
 gr_nz(c,(uint8_t)(c->a-v));
}
/* The second glyph in either wrapper. Caller also qualifies the outer
 * frame. entry_sp is $DF for the first wrapper or $DD for the second.
 * Stops at a nested JSR target or returns to wrapper+27. */
static inline bool gr_extra_glyph_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,bool jp,uint8_t entry_sp)
{
 uint16_t w=jp?0x5e3a:0x5e60, base=jp?0xa48c:0xa319;
 if(!cpu || !cycles || (cpu->p&0x28u) || !b || b->mpr[5]!=0x71u ||
    (entry_sp!=0xdfu && entry_sp!=0xddu && entry_sp!=0xe6u && entry_sp!=0xd9u && entry_sp!=0xdbu) ||
    (!jp && entry_sp==0xe6u && !lus_copy_outer(b)) ||
    !gr_word(b,(uint16_t)(0x2100u|(uint8_t)(entry_sp+1u)),w+26u) ||
    !gr_code(b,w+24u,(const uint8_t[]){0x20,jp?0x8c:0x19,jp?0xa4:0xa3},3) ||
    !gr_glyph_hash(b,base,jp?47u:39u,jp?0x51c6d0c0u:0xb896d208u) ||
    (!jp && !gr_glyph_hash(b,0xa2feu,12,0x13758917u))) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 if(!jp && c.pc>=0xa2feu && c.pc<=0xa309u) {
  unsigned d=c.pc-0xa2feu;
  if(c.sp!=(uint8_t)(entry_sp-2u) ||
     !gr_word(b,(uint16_t)(0x2100u|(uint8_t)(entry_sp-1u)),0xa31au)) return false;
  switch(d) {
  case 0: c.y=3; gr_nz(&c,c.y); c.pc+=2; n=2; break;
  case 2: case 7:
   if(!theron_v1_scene_cold_bus_read(b,0x2001,&lo) ||
      !theron_v1_scene_cold_bus_read(b,0x2002,&hi) ||
      !theron_v1_scene_cold_bus_read(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
   gr_nz(&c,c.a); c.pc+=2; n=7; break;
  case 6: ++c.y; gr_nz(&c,c.y); ++c.pc; n=2; break;
  case 4: case 9:
   if(!theron_v1_scene_cold_bus_write(b,d==4?0x2099:0x209a,c.a)) return false;
   c.pc+=2; n=4; break;
  case 11:
   if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi)) return false;
   c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
  default: return false;
  }
 } else {
  unsigned d=(uint16_t)(c.pc-base);
  bool saved=jp?(d==28u || d==42u):(d==16u || d==22u || d==36u);
  if(c.sp!=(uint8_t)(entry_sp-(saved?1u:0u))) return false;
  if(jp) switch(d) {
  case 0: case 5: case 11: case 25:
   lo=(d==11 || d==25)?0x99:1;
   if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2000u|lo),&v) ||
      !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2000u+lo+1u),&hi) ||
      !theron_v1_scene_cold_bus_read(b,(uint16_t)((v|((unsigned)hi<<8))+c.y),&c.a)) return false;
   gr_nz(&c,c.a); c.pc+=2; n=7; break;
  case 2: case 7:
   if(!theron_v1_scene_cold_bus_write(b,d==2?0x2099:0x209a,c.a)) return false;
   c.pc+=2; n=4; break;
  case 4: case 24: ++c.y; gr_nz(&c,c.y); ++c.pc; n=2; break;
  case 9: c.y=0; ++c.pc; n=2; break;
  case 10: c.x=0; ++c.pc; n=2; break;
  case 13: case 17:
   c.pc+=(c.p&2u)?24u:2u; n=(c.p&2u)?4u:2u; break;
  case 15: gr_extra_cmp(&c,0x0a); c.pc+=2; n=2; break;
  case 19: gr_nz(&c,c.a); c.pc+=2; n=2; break;
  case 21: c.pc+=(c.p&0x80u)?2u:6u; n=(c.p&0x80u)?2u:4u; break;
  case 23: c.x=c.a; gr_nz(&c,c.x); ++c.pc; n=2; break;
  case 27: case 41:
   if(!gr_push(b,&c,c.y)) return false;
   ++c.pc; n=3; break;
  case 28: case 42:
   if(!gr_jsr(b,&c,d==28?0xa120u:0xa415u)) return false;
   n=7; break;
  case 37:
   if(!theron_v1_scene_cold_bus_write(b,0x2874,c.y)) return false;
   c.pc+=3; n=5; break;
  case 40:
   if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi)) return false;
   c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
  default: return false;
  } else switch(d) {
  case 0:
   if(!gr_push(b,&c,(uint8_t)((c.pc+1u)>>8)) ||
      !gr_push(b,&c,(uint8_t)(c.pc+1u))) return false;
   c.pc=0xa2feu; n=8; break;
  case 2: c.y=0; ++c.pc; n=2; break;
  case 3:
   if(!theron_v1_scene_cold_bus_read(b,0x2099,&lo) ||
      !theron_v1_scene_cold_bus_read(b,0x209a,&hi) ||
      !theron_v1_scene_cold_bus_read(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
   gr_nz(&c,c.a); c.pc+=2; n=7; break;
  case 5: case 9:
   c.pc+=(c.p&2u)?26u:2u; n=(c.p&2u)?4u:2u; break;
  case 7: case 11: gr_extra_cmp(&c,d==7?0x0a:0x0d); c.pc+=2; n=2; break;
  case 13: c.pc+=(c.p&2u)?2u:8u; n=(c.p&2u)?2u:4u; break;
  case 15: case 21: case 35:
   if(!gr_push(b,&c,c.y)) return false;
   ++c.pc; n=3; break;
  case 16: case 22: case 36:
   if(!gr_jsr(b,&c,d==22?0xa110u:0xa291u)) return false;
   n=7; break;
  case 31:
   if(!theron_v1_scene_cold_bus_write(b,0x2874,c.y)) return false;
   c.pc+=3; n=5; break;
  case 34:
   if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi)) return false;
   c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}
#endif
