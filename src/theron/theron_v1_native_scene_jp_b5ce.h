#ifndef THERON_V1_NATIVE_SCENE_JP_B5CE_H
#define THERON_V1_NATIVE_SCENE_JP_B5CE_H
#include "theron_v1_native_scene_jp_b501.h"

/* $A230 selects $B5CE through the patched $B025 JSR. */
static inline bool jb5ce_source(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t body[]={0xad,0x12,0x27,0x8d,0x1d,0x27,0xad,0x18,0x27,
  0x8d,0x1e,0x27,0xa5,0x47,0xc9,0,0xd0,0x12,0x20,0xdf,0xc1,
  0xe0,0x6d,0x11,0,0xc2,0x66,0x11,0xa5,0x50,0xa2,0x0b,0x20,0xb1,0xad,0x60,
  0xa2,8,0x20,0x24,0xac,0x20,0x88,0xaf,0xf0,7,0x20,0xdf,0xc1};
 return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
  b->mpr[2]==0x68 && b->mpr[3]==0x74 && b->mpr[4]==0x7b &&
  b->mpr[5]==0x70 && b->mpr[6]==0x69 && b->mpr[7]==0 &&
  jb29_code(b,0xa230,(const uint8_t[]){0x20,0xe8,0xaf,0x82,0xa0,1,1,0xce,0xb5},9) &&
  jb29_code(b,0xb025,(const uint8_t[]){0x20,0xce,0xb5,0xa9,7,0x4c,0xa3,0x59},8) &&
  jb29_code(b,0xb5ce,body,sizeof body) &&
  jb29_code(b,0x21fc,(const uint8_t[]){0x29,0x42,0x76,0x40},4) &&
  jb29_code(b,0x2001,(const uint8_t[]){0x32,0xa2},2) &&
  (jb29_code(b,0x2003,(const uint8_t[]){0xeb,0xaf},2) ||
   jb29_code(b,0x2003,(const uint8_t[]){0x19,0xb6},2) ||
   jb29_code(b,0x2003,(const uint8_t[]){0x24,0xb6},2));
}
static inline bool jb5ce_owns(TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 return c && c->pc==0xb025 && c->sp==0xf9 && !(c->p&0x28u) &&
  jb5ce_source(b) && jb29_code(b,0x21fa,(const uint8_t[]){0,0},2);
}
/* The nonzero branch reaches the row copy at $B5F7. */
static inline bool jb5ce_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || !jb5ce_source(b) ||
  !jb29_code(b,0x21f8,(const uint8_t[]){0x27,0xb0,0,0,0x29,0x42,0x76,0x40},8))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi;
 if(c.pc==0xac24 || c.pc==0xac26 || c.pc==0xac7c) {
  if(c.sp!=0xf5 || !jb29_code(b,0x21f6,(const uint8_t[]){0xf6,0xb5},2) ||
   !jb29_code(b,0xac24,(const uint8_t[]){0xa5,0x4d,0xf0,0x54},4) ||
   !jb29_eq(b,0xac7c,0x60)) return false;
  if(c.pc==0xac24) { if(!jb29_read(b,0x204d,&c.a)) return false;
   jb29_nz(&c,c.a); c.pc+=2; n=4; }
  else if(c.pc==0xac26) { if(!(c.p&2u)) return false; c.pc=0xac7c; n=4; }
  else {
   ++c.sp; if(!jb29_read(b,(uint16_t)(0x2100u|c.sp),&lo)) return false;
   ++c.sp; if(!jb29_read(b,(uint16_t)(0x2100u|c.sp),&hi) || lo!=0xf6 || hi!=0xb5) return false;
   c.pc=0xb5f7; n=7;
  }
 } else {
  if(c.sp!=0xf7) return false;
  switch(c.pc) {
  case 0xb5ce: case 0xb5d4:
   if(!jb29_read(b,c.pc==0xb5ce?0x2712:0x2718,&c.a)) return false;
   jb29_nz(&c,c.a); c.pc+=3; n=5; break;
  case 0xb5d1: case 0xb5d7:
   if(!jb29_write(b,c.pc==0xb5d1?0x271d:0x271e,c.a)) return false;
   c.pc+=3; n=5; break;
  case 0xb5da: if(!jb29_read(b,0x2047,&c.a)) return false;
   jb29_nz(&c,c.a); c.pc+=2; n=4; break;
  case 0xb5dc: c.p=(uint8_t)((c.p&~1u)|1u); jb29_nz(&c,c.a); c.pc+=2; n=2; break;
  case 0xb5de: if(c.p&2u) return false; c.pc=0xb5f2; n=4; break;
  case 0xb5f2: c.x=8; jb29_nz(&c,c.x); c.pc+=2; n=2; break;
  case 0xb61e:
   if(!jb29_push(b,&c,0xb6) || !jb29_push(b,&c,0x20)) return false;
   c.pc=0xa61d; n=7; break;
  case 0xb624:
   if(!jb29_push(b,&c,0xb6) || !jb29_push(b,&c,0x26)) return false;
   c.pc=0xb075; n=7; break;
  case 0xb627:
   if(c.p&2u) return false;
   c.pc=0xb630; n=4; break;
  case 0xb630:
   ++c.sp; if(!jb29_read(b,(uint16_t)(0x2100u|c.sp),&lo)) return false;
   ++c.sp; if(!jb29_read(b,(uint16_t)(0x2100u|c.sp),&hi) || lo!=0x27 || hi!=0xb0) return false;
   c.pc=0xb028; n=7; break;
  case 0xb619:
   if(!jb29_code(b,0xb619,(const uint8_t[]){0xad,0x1c,0x27,0xd0,6,0x20,0x1d,0xa6},8) ||
      !jb29_read(b,0x271c,&c.a)) return false;
   jb29_nz(&c,c.a); c.pc=0xb61c; n=5; break;
  case 0xb61c:
   if(c.p&2u) { c.pc=0xb61e; n=2; } else { c.pc=0xb624; n=4; } break;
  case 0xb603:
   if(!jb29_push(b,&c,0xb6) || !jb29_push(b,&c,0x05)) return false;
   c.pc=0xb02d; n=7; break;
  case 0xb5fa:
   if(c.p&2u) { c.pc=0xb603; n=4; } else { c.pc=0xb5fc; n=2; } break;
  case 0xb5f7:
   if(!jb29_push(b,&c,0xb5) || !jb29_push(b,&c,0xf9)) return false;
   c.pc=0xaf88; n=7; break;
  case 0xb5f4:
   if(!jb29_push(b,&c,0xb5) || !jb29_push(b,&c,0xf6)) return false;
   c.pc=0xac24; n=7; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}
#endif
