#ifndef THERON_V1_NATIVE_SCENE_JP_RENDER_OVERLAY_H
#define THERON_V1_NATIVE_SCENE_JP_RENDER_OVERLAY_H
#include "theron_v1_native_scene_jp_render_dispatch.h"

/* $D4F3 adds the next pair of bit planes to the selected output. */
static inline bool jb29_render_overlay_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t call[]={
  0xe6,0xa2,0xa9,0x30,0x85,0x8a,0x20,0xe3,0xd4,0x60,
 };
 static const uint8_t entry[]={
  0xa6,0xa2,0xbc,0x2c,0x27,0xb1,0xa0,0xaa,0xbc,0xfc,0x2e,0xa6,
  0x93,0x4c,0x60,0xd6,
 };
 static const uint8_t plane[]={
  0xb9,0xaa,0xdb,0x25,0x8a,0x15,0x82,0x95,0x82,0xb9,0xaf,0xd7,
  0x25,0x8a,0x15,0x62,0x95,0x62,0xb9,0xad,0xd8,0x25,0x8a,0x15,
  0x6a,0x95,0x6a,0xb9,0xac,0xd9,0x25,0x8a,0x15,0x72,0x95,0x72,
  0xb9,0xab,0xda,0x25,0x8a,0x15,0x7a,0x95,0x7a,0x60,
 };
 if(!cpu || !cycles || (cpu->p&0x28u) || !jb29_render_clip_frame(b) ||
    !jb29_code(b,0x21ef,(const uint8_t[]){0x07,0xce,0x70,0x0e,0xa2},5) ||
    !jb29_code(b,0xd4e3,entry,sizeof entry) || !jb29_code(b,0xd4f3,call,sizeof call) ||
    !jb29_code(b,0xd660,plane,sizeof plane) ||
    !jb29_code(b,0xd619,(const uint8_t[]){0x20,0xf3,0xd4,0x20,0xfd,0xd4,0x20,0x09,0xd5},9) ||
    !jb29_code(b,0xd509,(const uint8_t[]){0xa9,0x03,0x85,0x8a,0x20,0xe3,0xd4,0xe6,0xa2,0x60},10) ||
    !jb29_code(b,0xd4fd,(const uint8_t[]){0xe6,0xa2,0xa9,0x0c,0x85,0x8a,0x20,0xe3,
      0xd4,0xe6,0xa2,0x60},12)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 bool fourth=jb29_code(b,0x21eb,(const uint8_t[]){0x21,0xd6},2);
 bool alternate=fourth || jb29_code(b,0x21eb,(const uint8_t[]){0x1e,0xd6},2);
 bool child=(c.pc>=0xd4e3u && c.pc<=0xd4f2u) ||
            (c.pc>=0xd660u && c.pc<=0xd68du);
 uint8_t sp=(c.pc==0xd619u || c.pc==0xd61cu || c.pc==0xd61fu)?0xecu:child?0xe8u:0xeau;
 if(c.sp!=sp || (c.pc!=0xd619u && c.pc!=0xd61cu && c.pc!=0xd61fu && !alternate &&
     !jb29_code(b,0x21eb,(const uint8_t[]){0x1b,0xd6},2)) ||
    (child && !jb29_code(b,0x21e9,fourth?(const uint8_t[]){0x0f,0xd5}:alternate?(const uint8_t[]){0x05,0xd5}:
      (const uint8_t[]){0xfb,0xd4},2))) return false;
 switch(c.pc) {
 case 0xd61f: case 0xd50d: case 0xd61c: case 0xd503: {
  uint16_t ret=(uint16_t)(c.pc+2u);
  if(!jb29_push(b,&c,(uint8_t)(ret>>8)) || !jb29_push(b,&c,(uint8_t)ret)) return false;
  c.pc=c.pc==0xd61fu?0xd509:c.pc==0xd61cu?0xd4fd:0xd4e3; n=7; break;
 }
 case 0xd619: case 0xd4f9: {
  uint16_t ret=(uint16_t)(c.pc+2u);
  if(!jb29_push(b,&c,(uint8_t)(ret>>8)) || !jb29_push(b,&c,(uint8_t)ret)) return false;
  c.pc=c.pc==0xd619u?0xd4f3:0xd4e3; n=7; break;
 }
 case 0xd510: case 0xd4fd: case 0xd506:
  if(!jb29_read(b,0x20a2,&v) || !jb29_write(b,0x20a2,(uint8_t)(v+1u))) return false;
  jb29_nz(&c,(uint8_t)(v+1u)); c.pc+=2; n=6; break;
 case 0xd509: c.a=3; jb29_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xd50b:
  if(!jb29_write(b,0x208a,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xd4ff:
  c.a=c.pc==0xd4ffu?0x0cu:0xf0u; jb29_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xd501:
  if(!jb29_write(b,0x208a,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xd4f3:
  if(!jb29_read(b,0x20a2,&v) || !jb29_write(b,0x20a2,(uint8_t)(v+1u))) return false;
  jb29_nz(&c,(uint8_t)(v+1u)); c.pc+=2; n=6; break;
 case 0xd4f5: c.a=0x30; jb29_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xd4f7:
  if(!jb29_write(b,0x208a,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xd4e3: case 0xd4ee:
  if(!jb29_read(b,c.pc==0xd4e3u?0x20a2:0x2093,&c.x)) return false;
  jb29_nz(&c,c.x); c.pc+=2; n=4; break;
 case 0xd4e5: case 0xd4eb:
  if(!jb29_read(b,(uint16_t)((c.pc==0xd4e5u?0x272cu:0x2efcu)+c.x),&c.y)) return false;
  jb29_nz(&c,c.y); c.pc+=3; n=5; break;
 case 0xd4e8:
  if(!jb29_read(b,0x20a0,&lo) || !jb29_read(b,0x20a1,&hi) ||
     !jb29_read(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
  jb29_nz(&c,c.a); c.pc+=2; n=7; break;
 case 0xd4ea: c.x=c.a; jb29_nz(&c,c.x); ++c.pc; n=2; break;
 case 0xd4f0: c.pc=0xd660; n=4; break;
 case 0xd660: case 0xd669: case 0xd672: case 0xd67b: case 0xd684: {
  uint16_t a=c.pc==0xd660u?0xdbaa:c.pc==0xd669u?0xd7af:
    c.pc==0xd672u?0xd8ad:c.pc==0xd67bu?0xd9ac:0xdaab;
  if(!jb29_read(b,(uint16_t)(a+c.y),&c.a)) return false;
  jb29_nz(&c,c.a); c.pc+=3; n=5; break;
 }
 case 0xd663: case 0xd66c: case 0xd675: case 0xd67e: case 0xd687:
  if(!jb29_read(b,0x208a,&v)) return false;
  c.a&=v; jb29_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xd665: case 0xd66e: case 0xd677: case 0xd680: case 0xd689: {
  uint8_t a=c.pc==0xd665u?0x82u:c.pc==0xd66eu?0x62u:
    c.pc==0xd677u?0x6au:c.pc==0xd680u?0x72u:0x7au;
  if(!jb29_read(b,(uint16_t)(0x2000u|(uint8_t)(a+c.x)),&v)) return false;
  c.a|=v; jb29_nz(&c,c.a); c.pc+=2; n=4; break;
 }
 case 0xd667: case 0xd670: case 0xd679: case 0xd682: case 0xd68b: {
  uint8_t a=c.pc==0xd667u?0x82u:c.pc==0xd670u?0x62u:
    c.pc==0xd679u?0x6au:c.pc==0xd682u?0x72u:0x7au;
  if(!jb29_write(b,(uint16_t)(0x2000u|(uint8_t)(a+c.x)),c.a)) return false;
  c.pc+=2; n=4; break;
 }
 case 0xd68d: case 0xd4fc: case 0xd508: case 0xd512:
  if(!jb29_pop(b,&c,&lo) || !jb29_pop(b,&c,&hi) ||
     (c.pc==0xd68du?(fourth?(lo!=0x0f || hi!=0xd5):alternate?(lo!=0x05 || hi!=0xd5):(lo!=0xfb || hi!=0xd4)):
      c.pc==0xd512u?(lo!=0x21 || hi!=0xd6):c.pc==0xd508u?(lo!=0x1e || hi!=0xd6):(lo!=0x1b || hi!=0xd6))) return false;
  c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
