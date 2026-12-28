#ifndef THERON_V1_STARTUP_LOW_JP_SCENE_REVERSE_H
#define THERON_V1_STARTUP_LOW_JP_SCENE_REVERSE_H
#include "theron_v1_startup_low_jp_scene_second.h"

/* The direct scene bitmap returns through the saved $6A bank to
 * $C648, then the $C6AD caller branches to the enclosing $DBAC return. */
static inline bool gr_low_jp_scene_reverse_frame(
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 if(!b || !b->bound || !c || (c->p&0x28u) || b->mpr[3]!=0x6d ||
    b->mpr[5]!=0x70 || (b->mpr[6]!=0x69 && b->mpr[6]!=0x6a)) return false;
 TheronV1SceneColdMappedBus anchor=*b;
 anchor.mpr[6]=0x6a;
 if(!gr_low_jp_return_outer(&anchor) ||
    !gr_word(b,0x21edu,0xdbacu) ||
    !gr_code(b,0x4622u,(const uint8_t[]){0x85,0xd8,0x68,0x53,0x40,0xa5,0xd8,0x60},8) ||
    !gr_code(b,0x4b82u,(const uint8_t[]){0x20,0xa8,0x48},3) ||
    !lus_eq(b,0x4b8au,0x60) ||
    !gr_code(&anchor,0xc643u,(const uint8_t[]){0x20,0xdd,0x45,0x1d,0x0b,0xa9,1,0x8d,0xfa,0x2e,0x60},11) ||
    !gr_code(&anchor,0xc6abu,(const uint8_t[]){0x20,0x3d,0xc6,0x80,0x05},5) ||
    !lus_eq(&anchor,0xc6b5u,0x60)) return false;
 if(c->pc==0x4622u || c->pc==0x4624u)
  return c->sp==0xe7u && b->mpr[6]==0x69 && lus_eq(b,0x21e8u,0x6a) &&
   gr_word(b,0x21e9u,0xc647u) && gr_word(b,0x21ebu,0xc6adu);
 if(c->pc==0x4625u)
  return c->sp==0xe8u && c->a==0x6a && b->mpr[6]==0x69 &&
   gr_word(b,0x21e9u,0xc647u) && gr_word(b,0x21ebu,0xc6adu);
 if(b->mpr[6]!=0x6a || !gr_word(b,0x21ebu,0xc6adu)) return false;
 if(c->pc==0x4627u || c->pc==0x4629u)
  return c->sp==0xe8u && gr_word(b,0x21e9u,0xc647u);
 if(c->pc==0xc648u || c->pc==0xc64au || c->pc==0xc64du)
  return c->sp==0xeau;
 if(c->pc==0xc6aeu || c->pc==0xc6b5u) return c->sp==0xecu;
 return false;
}
static inline bool gr_low_jp_scene_reverse_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cycles || !gr_low_jp_scene_reverse_frame(b,cpu)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi;
 switch(c.pc) {
 case 0x4622: if(!lus_w(b,0x20d8u,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0x4624: if(!gr_pop(b,&c,&c.a)) return false;
  gr_nz(&c,c.a); ++c.pc; n=4; break;
 case 0x4625: if(!theron_v1_scene_cold_bus_set_mpr(b,6,c.a)) return false;
  c.pc+=2; n=5; break;
 case 0x4627: if(!lus_r(b,0x20d8u,&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0x4629: case 0xc64d: case 0xc6b5:
  if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi)) return false;
  { uint16_t ret=(uint16_t)(lo|((unsigned)hi<<8));
   uint16_t expected=c.pc==0x4629u?0xc647u:c.pc==0xc64du?0xc6adu:0xdbacu;
   if(ret!=expected) return false;
   c.pc=(uint16_t)(ret+1u); n=7; }
  break;
 case 0xc648: c.a=1; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xc64a: if(!lus_w(b,0x2efau,c.a)) return false;
  c.pc+=3; n=5; break;
 case 0xc6ae: c.pc=0xc6b5; n=4; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
