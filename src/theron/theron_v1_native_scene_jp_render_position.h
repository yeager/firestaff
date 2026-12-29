#ifndef THERON_V1_NATIVE_SCENE_JP_RENDER_POSITION_H
#define THERON_V1_NATIVE_SCENE_JP_RENDER_POSITION_H
#include "theron_v1_native_scene_jp_render_vdc.h"

/* $D0D4 advances the display coordinates before the next far call. */
static inline bool jb29_render_position_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={
  0x18,0xa5,0x96,0x30,0x08,0x65,0x21,0x90,0x0a,0xe6,0x22,0x80,
  0x06,0x65,0x21,0xb0,0x02,0xc6,0x22,0x85,0x21,0x64,0x91,0xa5,
  0xc4,0x38,0xe5,0x97,0xf0,0x02,0xb0,0x8e,0x20,0xdd,0x45,0x57,
 };
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xecu ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    (b->mpr[5]!=0x69 && b->mpr[5]!=0x71) || b->mpr[6]!=0x69 || b->mpr[7]!=0 ||
    !jb29_code(b,0x21ef,(const uint8_t[]){0x07,0xce,0x70,0x0e,0xa2},5) ||
    !jb29_code(b,0xd0d4,code,sizeof code)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
 switch(c.pc) {
 case 0xd0d4: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0xd0d5: case 0xd0eb:
  if(!jb29_read(b,c.pc==0xd0d5u?0x2096:0x20c4,&c.a)) return false;
  jb29_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xd0d7: c.pc=(c.p&0x80u)?0xd0e1:0xd0d9; n=(c.p&0x80u)?4:2; break;
 case 0xd0d9: case 0xd0e1: case 0xd0ee:
  if(!jb29_read(b,c.pc==0xd0eeu?0x2097:0x2021,&v)) return false;
  jb29_adc(&c,c.pc==0xd0eeu?(uint8_t)~v:v); c.pc+=2; n=4; break;
 case 0xd0db: case 0xd0e3: case 0xd0f2: {
  bool take=c.pc==0xd0dbu?!(c.p&1u):!!(c.p&1u);
  uint16_t target=c.pc==0xd0f2u?0xd082u:0xd0e7u;
  c.pc=take?target:(uint16_t)(c.pc+2u); n=take?4:2; break;
 }
 case 0xd0dd: case 0xd0e5: {
  if(!jb29_read(b,0x2022,&v)) return false;
  v=(uint8_t)(v+(c.pc==0xd0ddu?1:-1));
  if(!jb29_write(b,0x2022,v)) return false;
  jb29_nz(&c,v); c.pc+=2; n=6; break;
 }
 case 0xd0df: c.pc=0xd0e7; n=4; break;
 case 0xd0e7:
  if(!jb29_write(b,0x2021,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xd0e9:
  if(!jb29_write(b,0x2091,0)) return false;
  c.pc+=2; n=4; break;
 case 0xd0ed: c.p|=1u; ++c.pc; n=2; break;
 case 0xd0f0: c.pc=(c.p&2u)?0xd0f4:0xd0f2; n=(c.p&2u)?4:2; break;
 case 0xd0f4:
  if(!jb29_push(b,&c,0xd0) || !jb29_push(b,&c,0xf6)) return false;
  c.pc=0x45dd; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
