#ifndef THERON_V1_STARTUP_GROUND_SECOND_H
#define THERON_V1_STARTUP_GROUND_SECOND_H
#include "theron_v1_startup_ground_caller.h"

/* The second selected ground caller resumes at the inline length byte.
 * Its setup is distinct from the first caller's rendering loop. */
static inline bool gr_second_setup_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 uint16_t base=jp?0xc861u:0xc86fu, setup=jp?0x5de1u:0x5de3u;
 uint16_t mapper=jp?0x44fbu:0x4501u, bitmap=jp?0xb920u:0xb9a3u;
 const uint8_t code[]={0x86,0xbb,0xa9,0x08,0xa2,0x80,
  0x20,(uint8_t)setup,(uint8_t)(setup>>8),0xa9,0x08,
  0x20,(uint8_t)mapper,(uint8_t)(mapper>>8),
  0x20,(uint8_t)bitmap,(uint8_t)(bitmap>>8)};
 const uint8_t sub[]={0x85,0x07,0x86,0x09,0x60};
 if(!cpu || !cycles || (cpu->p&0x28u) || !gr_caller_frame(b,jp) ||
    !gr_word(b,0x21e8,jp?0x4577:0x457d) ||
    !gr_word(b,0x21ea,jp?0xc81c:0xc82a) ||
    !gr_code(b,(uint16_t)(base-4u),(const uint8_t[]){0x20,jp?0x3a:0x40,0x45,0x02},4) ||
    !gr_code(b,base,code,sizeof code) || !gr_code(b,setup,sub,sizeof sub))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi;
 if(c.pc>=mapper && c.pc<=mapper+9u) {
  static const uint8_t mapcode[]={0x08,0x48,0x18,0x65,0x00,0x53,0x20,0x68,0x28,0x60};
  if(!gr_code(b,mapper,mapcode,sizeof mapcode) ||
     !gr_word(b,0x21e6,(uint16_t)(base+13u))) return false;
  unsigned off=(uint16_t)(c.pc-mapper);
  unsigned depth=off==0||off==9?0u:off==1||off==8?1u:2u;
  if(c.sp!=(uint8_t)(0xe5u-depth)) return false;
  switch(off) {
  case 0: if(!gr_push(b,&c,(uint8_t)(c.p|0x10u))) return false;
   ++c.pc; n=3; break;
  case 1: if(!gr_push(b,&c,c.a)) return false; ++c.pc; n=3; break;
  case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 3: {
   uint8_t v;
   if(!theron_v1_scene_cold_bus_read(b,0x2000,&v)) return false;
   unsigned sum=c.a+v+(c.p&1u); uint8_t old=c.a;
   c.a=(uint8_t)sum;
   c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    ((~(old^v)&(old^c.a)&0x80u)?0x40u:0u));
   gr_nz(&c,c.a); c.pc+=2; n=4; break;
  }
  case 5: if(!theron_v1_scene_cold_bus_set_mpr(b,5,c.a)) return false;
   c.pc+=2; n=5; break;
  case 7: if(!gr_pop(b,&c,&c.a)) return false; gr_nz(&c,c.a);
   ++c.pc; n=4; break;
  case 8: if(!gr_pop(b,&c,&c.p)) return false; c.p&=(uint8_t)~0x10u;
   ++c.pc; n=4; break;
  case 9:
   if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi) ||
      (lo|((unsigned)hi<<8))!=base+13u) return false;
   c.pc=base+14u; n=7; break;
  default: return false;
  }
 } else if(c.pc>=setup && c.pc<=setup+4u) {
  if(c.sp!=0xe5u || !gr_word(b,0x21e6,(uint16_t)(base+8u))) return false;
  switch(c.pc-setup) {
  case 0: if(!theron_v1_scene_cold_bus_write(b,0x2007,c.a)) return false;
   c.pc+=2; n=4; break;
  case 2: if(!theron_v1_scene_cold_bus_write(b,0x2009,c.x)) return false;
   c.pc+=2; n=4; break;
  case 4:
   if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi) ||
      (lo|((unsigned)hi<<8))!=base+8u) return false;
   c.pc=base+9u; n=7; break;
  default: return false;
  }
 } else {
  if(c.sp!=0xe7u) return false;
  switch((uint16_t)(c.pc-base)) {
  case 0: if(!theron_v1_scene_cold_bus_write(b,0x20bb,c.x)) return false;
   c.pc+=2; n=4; break;
  case 2: c.a=8; gr_nz(&c,c.a); c.pc+=2; n=2; break;
  case 4: c.x=0x80; gr_nz(&c,c.x); c.pc+=2; n=2; break;
  case 6: if(!gr_jsr(b,&c,setup)) return false; n=7; break;
  case 9: c.a=8; gr_nz(&c,c.a); c.pc+=2; n=2; break;
  case 11: if(!gr_jsr(b,&c,mapper)) return false; n=7; break;
  case 14: if(!gr_jsr(b,&c,bitmap)) return false; n=7; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}
#endif
