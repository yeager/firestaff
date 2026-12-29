#ifndef THERON_V1_NATIVE_SCENE_JP_RENDER_COORDINATE_H
#define THERON_V1_NATIVE_SCENE_JP_RENDER_COORDINATE_H
#include "theron_v1_native_scene_jp_render_overlay.h"

/* $D513 advances the source coordinate after the four plane writes. */
static inline bool jb29_render_coordinate_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t routine[]={
  0xa4,0x9b,0xe6,0x9b,0xb9,0x2d,0x27,0x38,0xf9,0x2c,0x27,0x4a,
  0xa8,0xa5,0xa0,0x90,0x08,0x18,0x65,0x25,0x90,0x03,0xe6,0xa1,
  0x18,0x88,0x30,0x06,0x65,0xc1,0x90,0xf9,0x80,0xf4,0x85,0xa0,
  0xe6,0x93,0xc6,0x9d,0x60,
 };
 static const uint8_t caller[]={
  0x20,0x13,0xd5,0xf0,0x06,0xa5,0xc3,0x85,0xa2,0x80,0xe1,0x4c,
  0xae,0xd0,
 };
 if(!cpu || !cycles || (cpu->p&0x28u) || !jb29_render_clip_frame(b) ||
    !jb29_code(b,0x21ef,(const uint8_t[]){0x07,0xce,0x70,0x0e,0xa2},5) ||
    !jb29_code(b,0xd513,routine,sizeof routine) || !jb29_code(b,0xd622,caller,sizeof caller))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 bool child=c.pc>=0xd513u && c.pc<=0xd53bu;
 if(c.sp!=(child?0xeau:0xecu) ||
    (child && !jb29_code(b,0x21eb,(const uint8_t[]){0x24,0xd6},2))) return false;
 switch(c.pc) {
 case 0xd622:
  if(!jb29_push(b,&c,0xd6) || !jb29_push(b,&c,0x24)) return false;
  c.pc=0xd513; n=7; break;
 case 0xd513:
  if(!jb29_read(b,0x209b,&c.y)) return false;
  jb29_nz(&c,c.y); c.pc+=2; n=4; break;
 case 0xd515: case 0xd537: case 0xd539: {
  uint16_t a=c.pc==0xd515u?0x209b:c.pc==0xd537u?0x2093:0x209d;
  if(!jb29_read(b,a,&v)) return false;
  v=(uint8_t)(v+(c.pc==0xd539u?-1:1));
  if(!jb29_write(b,a,v)) return false;
  jb29_nz(&c,v); c.pc+=2; n=6; break;
 }
 case 0xd517: case 0xd51b:
  if(!jb29_read(b,(uint16_t)((c.pc==0xd517u?0x272du:0x272cu)+c.y),&v)) return false;
  if(c.pc==0xd517u) { c.a=v; jb29_nz(&c,c.a); }
  else jb29_adc(&c,(uint8_t)~v);
  c.pc+=3; n=5; break;
 case 0xd51a: c.p|=1u; ++c.pc; n=2; break;
 case 0xd51e:
  c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; jb29_nz(&c,c.a);
  ++c.pc; n=2; break;
 case 0xd51f: c.y=c.a; jb29_nz(&c,c.y); ++c.pc; n=2; break;
 case 0xd520: case 0xd627:
  if(!jb29_read(b,c.pc==0xd520u?0x20a0:0x20c3,&c.a)) return false;
  jb29_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xd522: case 0xd527: case 0xd531:
  c.pc=(uint16_t)(c.pc+2u+(!(c.p&1u)?(c.pc==0xd522u?8:c.pc==0xd527u?3:-7):0));
  n=!(c.p&1u)?4:2; break;
 case 0xd524: case 0xd52b: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0xd525: case 0xd52f:
  if(!jb29_read(b,c.pc==0xd525u?0x2025:0x20c1,&v)) return false;
  jb29_adc(&c,v); c.pc+=2; n=4; break;
 case 0xd529:
  if(!jb29_read(b,0x20a1,&v) || !jb29_write(b,0x20a1,(uint8_t)(v+1u))) return false;
  jb29_nz(&c,(uint8_t)(v+1u)); c.pc+=2; n=6; break;
 case 0xd52c: --c.y; jb29_nz(&c,c.y); ++c.pc; n=2; break;
 case 0xd52d: c.pc=(c.p&0x80u)?0xd535:0xd52f; n=(c.p&0x80u)?4:2; break;
 case 0xd533: c.pc=0xd529; n=4; break;
 case 0xd535: case 0xd629:
  if(!jb29_write(b,c.pc==0xd535u?0x20a0:0x20a2,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xd53b:
  if(!jb29_pop(b,&c,&lo) || !jb29_pop(b,&c,&hi) || lo!=0x24 || hi!=0xd6) return false;
  c.pc=0xd625; n=7; break;
 case 0xd625: c.pc=(c.p&2u)?0xd62d:0xd627; n=(c.p&2u)?4:2; break;
 case 0xd62b: c.pc=0xd60e; n=4; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
