#ifndef THERON_V1_NATIVE_SCENE_JP_RENDER_DISPLAY_H
#define THERON_V1_NATIVE_SCENE_JP_RENDER_DISPLAY_H
#include "theron_v1_native_scene_jp_render_coordinate.h"

/* $D0AE maps the display bank and programs the VDC write address. */
static inline bool jb29_render_display_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={
  0xa9,0x01,0x0f,0x27,0x02,0xa9,0x09,0x20,0xfb,0x44,0x03,0x01,0xa5,
  0x21,0xa6,0x22,0x8d,0x02,0x00,0x8e,0x03,0x00,0x03,0x00,0x8d,0x02,
  0x00,0x8e,0x03,0x00,0x03,0x02,0x20,0xa5,0xc5
 };
 static const uint8_t mapper[]={0x08,0x48,0x18,0x65,0x00,0x53,0x20,0x68,0x28,0x60};
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[6]!=0x69 || b->mpr[7]!=0 ||
    !jb29_code(b,0x21ef,(const uint8_t[]){0x07,0xce,0x70,0x0e,0xa2},5) ||
    !jb29_code(b,0xd0ae,code,sizeof code) || !jb29_code(b,0x44fb,mapper,sizeof mapper))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 bool sub=c.pc>=0x44fbu && c.pc<=0x4504u;
 if(!sub && c.sp!=0xecu) return false;
 if(sub) {
  uint8_t sp=c.pc==0x44fbu?0xeau:c.pc==0x44fcu?0xe9u:
             c.pc<=0x4502u?0xe8u:c.pc==0x4503u?0xe9u:0xeau;
  if(c.sp!=sp || !jb29_code(b,0x21eb,(const uint8_t[]){0xb7,0xd0},2)) return false;
 }
 switch(c.pc) {
 case 0xd0ae: case 0xd0b3:
  c.a=c.pc==0xd0aeu?1:9; jb29_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xd0b0: {
  if(!jb29_read(b,0x2027,&v)) return false;
  bool take=!(v&1u); c.pc=take?0xd0b5:0xd0b3; n=take?8:6; break;
 }
 case 0xd0b5: case 0xd0ce: {
  uint16_t ret=(uint16_t)(c.pc+2u);
  if(!jb29_push(b,&c,(uint8_t)(ret>>8)) || !jb29_push(b,&c,(uint8_t)ret)) return false;
  c.pc=c.pc==0xd0b5u?0x44fb:0xc5a5; n=7; break;
 }
 case 0x44fb:
  if(!jb29_push(b,&c,(uint8_t)(c.p|0x10u))) return false;
  ++c.pc; n=3; break;
 case 0x44fc:
  if(!jb29_push(b,&c,c.a)) return false;
  ++c.pc; n=3; break;
 case 0x44fd: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0x44fe:
  if(!jb29_read(b,0x2000,&v)) return false;
  jb29_adc(&c,v); c.pc+=2; n=4; break;
 case 0x4500:
  if((c.a!=0x69u && c.a!=0x71u) || !theron_v1_scene_cold_bus_set_mpr(b,5,c.a)) return false;
  c.pc+=2; n=5; break;
 case 0x4502:
  if(!jb29_pop(b,&c,&c.a)) return false;
  jb29_nz(&c,c.a); ++c.pc; n=4; break;
 case 0x4503:
  if(!jb29_pop(b,&c,&c.p)) return false;
  c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
 case 0x4504:
  if(!jb29_pop(b,&c,&lo) || !jb29_pop(b,&c,&hi) || lo!=0xb7 || hi!=0xd0) return false;
  c.pc=0xd0b8; n=7; break;
 case 0xd0b8: case 0xd0c4: case 0xd0cc:
  if(!jb29_write(b,0,c.pc==0xd0b8u?1u:c.pc==0xd0c4u?0u:2u)) return false;
  c.pc+=2; n=4; break;
 case 0xd0ba: case 0xd0bc:
  if(!jb29_read(b,c.pc==0xd0bau?0x2021:0x2022,&v)) return false;
  if(c.pc==0xd0bau) c.a=v; else c.x=v;
  jb29_nz(&c,v); c.pc+=2; n=4; break;
 case 0xd0be: case 0xd0c1: case 0xd0c6: case 0xd0c9:
  if(!jb29_write(b,(c.pc==0xd0beu || c.pc==0xd0c6u)?2u:3u,
      (c.pc==0xd0beu || c.pc==0xd0c6u)?c.a:c.x)) return false;
  c.pc+=3; n=5; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
