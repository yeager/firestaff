#ifndef THERON_V1_STARTUP_DRAW_CC87_H
#define THERON_V1_STARTUP_DRAW_CC87_H
#include "theron_v1_startup_draw_ce68.h"

/* $CC87's byte after JSR is the inline length, not an instruction.
 * The helper returns to $CC8B with the synthetic gateway word retained.
 * $CC94 and $5026/$502B are separate ownership boundaries. */
static inline bool theron_v1_startup_draw_cc87_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,bool jp,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || !dc_frame(b,jp)) return false;
 const uint8_t code[]={0x20,jp?0x3a:0x40,0x45,0x0a,0x85,0xbb,
     0xc9,0x0f,0xd0,0x03,0x4c,jp?0x26:0x2b,0x50};
 uint8_t v;
 for(unsigned i=0;i<sizeof code;i++)
  if(!dc_r(b,(uint16_t)(0xcc87u+i),&v)||v!=code[i]) return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 if(c.pc==0xcc87u) {
  if(c.sp!=0xd2u || !dc_word(b,0x21d3u,0xceacu) ||
     !dc_word(b,0x21d5u,jp?0x4577u:0x457du)) return false;
  if(!dc_push(b,&c,0xccu)||!dc_push(b,&c,0x89u)) return false;
  c.pc=jp?0x453au:0x4540u; n=7;
 } else {
  if(c.sp!=0xd0u || !dc_word(b,0x21d1u,jp?0x4577u:0x457du) ||
     !dc_word(b,0x21d3u,0xceacu) ||
     !dc_word(b,0x21d5u,jp?0x4577u:0x457du)) return false;
  switch(c.pc) {
  case 0xcc8b: if(!dc_w(b,0x20bbu,c.a)) return false; c.pc=0xcc8du; n=4; break;
  case 0xcc8d: dc68_cmp(&c,c.a,0x0fu); c.pc=0xcc8fu; n=2; break;
  case 0xcc8f:
   if(c.p&2u) {c.pc=0xcc91u; n=2;}
   else {c.pc=0xcc94u; n=4;} break;
  case 0xcc91: c.pc=jp?0x5026u:0x502bu; n=4; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}
#endif
