#ifndef THERON_V1_STARTUP_LOW_JP_SLOT_RENDER_H
#define THERON_V1_STARTUP_LOW_JP_SLOT_RENDER_H
#include "theron_v1_startup_low_jp_post.h"
#include "theron_v1_native_game_command.h"

/* $D961 retains the $DAE8 caller and the enclosing selected glyph frame.
 * The inline helper leaves its fixed $4577 return on the stack. */
static inline bool gr_low_jp_slot_render_owns(TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c)
{
 static const uint8_t code[]={0x20,0x3a,0x45,0x01,0x86,0xbb,0x9c,0xb4,0x28,
  0xa9,0x00,0xdd,0x77,0x29,0xa9,0x00,0xfd,0x7b,0x29,0xb0,0x06,0x62,0x44,0x4b};
 if(!c || (c->p&0x28u) || !gr_low_jp_return_outer(b) ||
    b->mpr[5]!=0x70u || !gr_code(b,0xd961,code,sizeof code) ||
    !gr_word(b,0x21ed,0xdae8u)) return false;
 if(c->pc==0xd961u) return c->sp==0xecu;
 if(c->pc>=0xd965u && c->pc<=0xd976u)
  return c->sp==0xeau && gr_word(b,0x21eb,0x4577u);
 if(!theron_v1_native_game_command_helper_owns(b,c->pc,true)) return false;
 unsigned off=(uint16_t)(c->pc-0x453au);
 uint8_t sp=off<=4u?0xeau:off<=10u?0xebu:off<=17u?0xecu:
  off<=20u?0xebu:off<=23u?0xeau:off<=26u?0xe9u:0xe8u;
 return c->sp==sp && (off>4u || gr_word(b,0x21eb,0xd963u)) &&
  (off<18u || lus_eq(b,0x21ec,0x45)) &&
  (off<21u || gr_word(b,0x21eb,0x4577u));
}
static inline bool gr_low_jp_slot_render_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cycles || !gr_low_jp_slot_render_owns(b,cpu)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
 if(c.pc>=0x453au && c.pc<=0x4577u)
  return theron_v1_native_game_command_helper_step(b,cpu,true,cycles);
 switch(c.pc) {
 case 0xd961:
  if(!gr_jsr(b,&c,0x453a)) return false;
  n=7; break;
 case 0xd965:
  if(!theron_v1_scene_cold_bus_write(b,0x20bb,c.x)) return false;
  c.pc+=2; n=4; break;
 case 0xd967:
  if(!theron_v1_scene_cold_bus_write(b,0x28b4,0)) return false;
  c.pc+=3; n=5; break;
 case 0xd96a: case 0xd96f: c.a=0; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xd96c:
  if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2977u+c.x),&v)) return false;
  c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); gr_nz(&c,(uint8_t)(c.a-v));
  c.pc+=3; n=5; break;
 case 0xd971:
  if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x297bu+c.x),&v)) return false;
  gr_adc(&c,(uint8_t)~v); c.pc+=3; n=5; break;
 case 0xd974:
  c.pc=(c.p&1u)?0xd97cu:0xd976u; n=(c.p&1u)?4:2; break;
 case 0xd976: c.a=0; ++c.pc; n=2; break; /* CLA */
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
