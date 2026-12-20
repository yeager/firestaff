#ifndef THERON_V1_STARTUP_GROUND_CONTINUE_H
#define THERON_V1_STARTUP_GROUND_CONTINUE_H
#include "theron_v1_startup_ground_caller.h"

/* The selected ground inline gateway returns to $C822/$C830 with
 * its synthetic return still on the stack. The first setup call is
 * local to bank $68. The next $5E3A/$5E60 wrapper is a handoff. */
static inline bool gr_continue_source(TheronV1SceneColdMappedBus *b,bool jp)
{
 uint32_t h=UINT32_C(2166136261); uint8_t v;
 uint16_t base=jp?0xc822u:0xc830u;
 for(unsigned i=0;i<38;i++) {
  if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+i),&v)) return false;
  h=(h^v)*UINT32_C(16777619);
 }
 const uint8_t setup[]={0x85,0x07,0x86,0x09,0x60};
 return h==(jp?UINT32_C(0x0cddf7a8):UINT32_C(0x49c6a858)) &&
  gr_code(b,jp?0x5de1u:0x5de3u,setup,sizeof setup);
}
static inline void gr_asl(TheronV1ColdCpu *c)
{
 c->p=(uint8_t)((c->p&~1u)|(c->a>>7)); c->a<<=1; gr_nz(c,c->a);
}
static inline void gr_add(TheronV1ColdCpu *c,uint8_t v)
{
 unsigned sum=c->a+v+(c->p&1u); uint8_t r=(uint8_t)sum;
 c->p=(uint8_t)((c->p&~0x41u)|(sum>255u?1u:0u)|
    ((~(c->a^v)&(c->a^r)&0x80u)?0x40u:0u));
 c->a=r; gr_nz(c,r);
}
static inline bool theron_v1_startup_ground_continue_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || !gr_caller_frame(b,jp) ||
    !gr_word(b,0x21e8u,jp?0x4577u:0x457du) ||
    !gr_word(b,0x21eau,jp?0xc819u:0xc827u) ||
    !gr_continue_source(b,jp)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 uint16_t base=jp?0xc822u:0xc830u, setup=jp?0x5de1u:0x5de3u;
 if(c.pc>=setup && c.pc<=setup+4u) {
  uint16_t raw=(uint16_t)(base+0x13u);
  if(c.sp!=0xe4u || !gr_word(b,0x21e5u,raw)) return false;
  switch(c.pc-setup) {
  case 0: if(!theron_v1_scene_cold_bus_write(b,0x2007u,c.a)) return false;
   c.pc+=2; n=4; break;
  case 2: if(!theron_v1_scene_cold_bus_write(b,0x2009u,c.x)) return false;
   c.pc+=2; n=4; break;
  case 4:
   if(!gr_pop(b,&c,&lo)||!gr_pop(b,&c,&hi) ||
      (lo|((unsigned)hi<<8))!=raw) return false;
   c.pc=raw+1u; n=7; break;
  default: return false;
  }
 } else {
  unsigned off=(uint16_t)(c.pc-base);
  unsigned sp=off<=2u?0xe7u:off<=17u?0xe6u:off<=27u?0xe6u:0xe5u;
  /* After the setup RTS, the first PHX remains on the stack.
   * The second PHX saves the loop count above it. */
  if(c.sp!=sp) return false;
  switch(off) {
  case 0: case 4: case 11:
   if(!theron_v1_scene_cold_bus_write(b,off==0?0x20bbu:0x20bau,c.a)) return false;
   c.pc+=2; n=4; break;
  case 2: case 27:
   if(!gr_push(b,&c,c.x)) return false;
   ++c.pc; n=3; break;
  case 3: case 6: gr_asl(&c); ++c.pc; n=2; break;
  case 7:
   if(!theron_v1_scene_cold_bus_read(b,0x20bau,&v)) return false;
   gr_add(&c,v); c.pc+=2; n=4; break;
  case 9: gr_add(&c,0x60); c.pc+=2; n=2; break;
  case 13: case 20:
   c.a=off==13?8:15; gr_nz(&c,c.a); c.pc+=2; n=2; break;
  case 15: case 25:
   c.x=off==15?0x80:6; gr_nz(&c,c.x); c.pc+=2; n=2; break;
  case 17:
   if(!gr_jsr(b,&c,setup)) return false;
   n=7; break;
  case 22: case 30: {
   uint16_t dst=(uint16_t)(base+(off==22?0x26u:0x39u));
   if(!theron_v1_scene_cold_bus_write(b,dst,c.a)) return false;
   c.pc+=3; n=5; break;
  }
  case 28:
   if(!theron_v1_scene_cold_bus_read(b,0x20bau,&c.a)) return false;
   gr_nz(&c,c.a); c.pc+=2; n=4; break;
  case 33:
   if(!theron_v1_scene_cold_bus_read(b,0x20bau,&v) ||
      !theron_v1_scene_cold_bus_write(b,0x20bau,++v)) return false;
   gr_nz(&c,v); c.pc+=2; n=6; break;
  case 35:
   if(!gr_jsr(b,&c,jp?0x5e3au:0x5e60u)) return false;
   n=7; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}
#endif
