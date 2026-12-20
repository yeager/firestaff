#ifndef THERON_V1_STARTUP_GROUND_CALLER_H
#define THERON_V1_STARTUP_GROUND_CALLER_H
#include "theron_v1_startup_ground_renderer.h"

/* Resume the selected ground caller after its inline gateway returns.
 * The next JSR retains the enclosing selected-slot frame. */
static inline bool gr_caller_frame(TheronV1SceneColdMappedBus *b,bool jp)
{
 return b && b->bound && b->mpr[0]==0xffu && b->mpr[1]==0xf8u &&
  b->mpr[2]==0x68u && b->mpr[3]==0x6bu && b->mpr[5]==0x70u &&
  b->mpr[6]==0x6bu && b->mpr[7]==0 &&
  gr_word(b,0x21ec,jp?0x4577:0x457d) &&
  gr_word(b,0x21ee,jp?0x4621:0x4627) && gr_eq(b,0x21f0,0x6a) &&
  gr_word(b,0x21f1,jp?0xce0b:0xce1e) &&
  gr_word(b,0x21f3,jp?0x4577:0x457d) && gr_eq(b,0x4036,jp?0x4a:0x50);
}
static inline bool theron_v1_startup_ground_caller_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 uint16_t base=jp?0xc811u:0xc81fu, target=jp?0xc81eu:0xc82cu;
 const uint8_t code[]={0xae,jp?0x39:0x3a,0x2e,0xbd,jp?0x57:0x58,0x29,
   0x20,(uint8_t)target,(uint8_t)(target>>8),0x20,jp?0x5d:0x6b,0xc8,0x60};
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xebu ||
    !gr_caller_frame(b,jp) || !gr_code(b,base,code,sizeof code)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
 switch((uint16_t)(c.pc-base)) {
 case 0:
  if(!theron_v1_scene_cold_bus_read(b,jp?0x2e39:0x2e3a,&c.x)) return false;
  gr_nz(&c,c.x); c.pc+=3; n=5; break;
 case 3:
  if(!theron_v1_scene_cold_bus_read(b,(uint16_t)((jp?0x2957u:0x2958u)+c.x),&v))
   return false;
  c.a=v; gr_nz(&c,c.a); c.pc+=3; n=5; break;
 case 6:
  if(!gr_jsr(b,&c,target)) return false;
  n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
/* The second inline gateway resumes at the following JSR, after the
 * first caller's RTS. The next callee owns the newly pushed frame. */
static inline bool gr_real_slot_caller_finish_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 uint16_t pc=jp?0xc81au:0xc828u, target=jp?0xc85du:0xc86bu;
 const uint8_t code[]={0x20,(uint8_t)target,(uint8_t)(target>>8),0x60};
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->pc!=pc || cpu->sp!=0xebu ||
    !gr_caller_frame(b,jp) || !gr_code(b,pc,code,sizeof code)) return false;
 TheronV1ColdCpu c=*cpu;
 if(!gr_jsr(b,&c,target)) return false;
 *cpu=c; *cycles=7; return true;
}
#endif
