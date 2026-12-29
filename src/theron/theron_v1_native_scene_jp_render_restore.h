#ifndef THERON_V1_NATIVE_SCENE_JP_RENDER_RESTORE_H
#define THERON_V1_NATIVE_SCENE_JP_RENDER_RESTORE_H
#include "theron_v1_native_scene_jp_render_position.h"

/* Restore the saved coordinates after the $45DD display callback. */
static inline bool jb29_render_restore_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={
  0xa5,0x9b,0x85,0xa3,0x68,0x18,0x65,0x94,0x85,0x21,0x68,0x65,0x95,
  0x85,0x22,0x64,0x92,0xa5,0x8e,0x38,0xe5,0x9e,0x85,0x8e,0xf0,0x03,
  0x4c,0x50,0xd0,0xc6,0x08,0x60,
 };
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[5]!=0x69 || b->mpr[6]!=0x69 || b->mpr[7]!=0 ||
    !jb29_code(b,0x21ef,(const uint8_t[]){0x07,0xce,0x70,0x0e,0xa2},5) ||
    !jb29_code(b,0xd0f4,(const uint8_t[]){0x20,0xdd,0x45,0x57,0xb6},5) ||
    !jb29_code(b,0xd0f9,code,sizeof code)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 uint8_t sp=c.pc<=0xd0fdu?0xecu:c.pc<=0xd103u?0xedu:0xeeu;
 if(c.sp!=sp) return false;
 switch(c.pc) {
 case 0xd0f9: case 0xd10a:
  if(!jb29_read(b,c.pc==0xd0f9u?0x209b:0x208e,&c.a)) return false;
  jb29_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xd0fb: case 0xd101: case 0xd106: case 0xd10f:
  if(!jb29_write(b,c.pc==0xd0fbu?0x20a3:c.pc==0xd101u?0x2021:
    c.pc==0xd106u?0x2022:0x208e,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xd0fd: case 0xd103:
  if(!jb29_pop(b,&c,&c.a)) return false;
  jb29_nz(&c,c.a); ++c.pc; n=4; break;
 case 0xd0fe: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0xd0ff: case 0xd104: case 0xd10d:
  if(!jb29_read(b,c.pc==0xd0ffu?0x2094:c.pc==0xd104u?0x2095:0x209e,&v)) return false;
  jb29_adc(&c,c.pc==0xd10du?(uint8_t)~v:v); c.pc+=2; n=4; break;
 case 0xd108:
  if(!jb29_write(b,0x2092,0)) return false;
  c.pc+=2; n=4; break;
 case 0xd10c: c.p|=1u; ++c.pc; n=2; break;
 case 0xd111: c.pc=(c.p&2u)?0xd116:0xd113; n=(c.p&2u)?4:2; break;
 case 0xd113: c.pc=0xd050; n=4; break;
 case 0xd116:
  if(!jb29_read(b,0x2008,&v) || !jb29_write(b,0x2008,(uint8_t)(v-1u))) return false;
  jb29_nz(&c,(uint8_t)(v-1u)); c.pc+=2; n=6; break;
 case 0xd118:
  if(!jb29_pop(b,&c,&lo) || !jb29_pop(b,&c,&hi) || lo!=0x07 || hi!=0xce) return false;
  c.pc=0xce08; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
/* $CE08 restores the bank saved by the far dispatcher. */
static inline bool jb29_render_unwind_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0x68,0x53,0x20,0x20,0x17,0x59,0xad,0x2b,0x27,0x4c,0xa3,0x59};
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[6]!=0x69 || b->mpr[7]!=0 ||
    !jb29_code(b,0xce08,code,sizeof code) ||
    !jb29_code(b,0x21f2,(const uint8_t[]){0x0e,0xa2,0x07,0x0d,0xc8,0xb2,0x27,0xb0,0x00,0x00,0x29,0x42,0x76,0x40},14))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
 if(c.pc==0xce08u) {
  if(c.sp!=0xf0 || b->mpr[5]!=0x69 ||
     !jb29_code(b,0x21ef,(const uint8_t[]){0x07,0xce,0x70},3) ||
     !jb29_pop(b,&c,&c.a)) return false;
  jb29_nz(&c,c.a); ++c.pc; n=4;
 } else {
  if(c.sp!=0xf1 || (c.pc!=0xce09u && b->mpr[5]!=0x70)) return false;
  switch(c.pc) {
  case 0xce09:
   if(c.a!=0x70 || !theron_v1_scene_cold_bus_set_mpr(b,5,c.a)) return false;
   c.pc+=2; n=5; break;
  case 0xce0b:
   if(!jb29_push(b,&c,0xce) || !jb29_push(b,&c,0x0d)) return false;
   c.pc=0x5917; n=7; break;
  case 0xce0e:
   if(!jb29_read(b,0x272b,&c.a)) return false;
   jb29_nz(&c,c.a); c.pc+=3; n=5; break;
  case 0xce11: c.pc=0x59a3; n=4; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}
#endif
