#ifndef THERON_V1_NATIVE_SCENE_JP_B368_H
#define THERON_V1_NATIVE_SCENE_JP_B368_H
#include "theron_v1_native_scene_jp_b29f.h"
/* The $A217 descriptor selects the distinct $B368 work routine. */
static inline bool jb368_root(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t call[]={0x20,0x68,0xb3,0xa9,0x07,0x4c,0xa3,0x59};
 static const uint8_t code[]={0xad,0x13,0x27,0x8d,0x1d,0x27,0xad,0x19,
  0x27,0x8d,0x1e,0x27,0xa5,0x47,0xc9,0,0xd0,0x21,0x20,0xdf,0xc1,
  0x84,0x6e,0x12,0,0x53,0x67,0x12,0xa5,0x50,0xa2,0x06,0x20,0xb1,0xad,
  0xa5,0x4f,0xa2,0x09,0x20,0xb1,0xad,0xf0,0x06,0x20,0x1d,0xa6,
  0,0,0x05,0x60};
 return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
  b->mpr[2]==0x68 && b->mpr[3]==0x74 && b->mpr[4]==0x81 &&
  b->mpr[5]==0x70 && b->mpr[6]==0x69 && b->mpr[7]==0 &&
  jb29_code(b,0xb025,call,sizeof call) && jb29_code(b,0xb368,code,sizeof code) &&
  jb29_code(b,0x21fa,(const uint8_t[]){0,0,0x29,0x42,0x76,0x40},6);
}
static inline bool jb368_post_root(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t call[]={0x20,0x68,0xb3,0xa9,0x07,0x4c,0xa3,0x59};
 static const uint8_t code[]={0xad,0x13,0x27,0x8d,0x1d,0x27,0xad,0x19,
  0x27,0x8d,0x1e,0x27,0xa5,0x47,0xc9,0,0xd0,0x21,0x20,0xdf,0xc1,
  0x84,0x6e,0x12,0,0x53,0x67,0x12,0xa5,0x50,0xa2,0x06,0x20,0xb1,0xad,
  0xa5,0x4f,0xa2,0x09,0x20,0xb1,0xad,0xf0,0x06,0x20,0x1d,0xa6,
  0,0,0x05,0x60};
 return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
  b->mpr[2]==0x68 && b->mpr[3]==0x7a && b->mpr[4]==0x7b &&
  b->mpr[5]==0x70 && b->mpr[6]==0x69 && b->mpr[7]==0 &&
  jb29_code(b,0xb025,call,sizeof call) && jb29_code(b,0xb368,code,sizeof code) &&
  jb29_code(b,0x21f8,(const uint8_t[]){0x27,0xb0},2) &&
  jb29_code(b,0x21fa,(const uint8_t[]){0,0,0x29,0x42,0x76,0x40},6);
}
static inline bool jb368_render_root(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t call[]={0x20,0x68,0xb3,0xa9,0x07,0x4c,0xa3,0x59};
 static const uint8_t code[]={0xad,0x13,0x27,0x8d,0x1d,0x27,0xad,0x19,
  0x27,0x8d,0x1e,0x27,0xa5,0x47,0xc9,0,0xd0,0x21,0x20,0xdf,0xc1,
  0x84,0x6e,0x12,0,0x53,0x67,0x12,0xa5,0x50,0xa2,0x06,0x20,0xb1,0xad,
  0xa5,0x4f,0xa2,0x09,0x20,0xb1,0xad,0xf0,0x06,0x20,0x1d,0xa6,
  0,0,0x05,0x60};
 return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
  b->mpr[2]==0x68 && (b->mpr[3]==0x7a || b->mpr[3]==0x74) && b->mpr[4]==0x7b &&
  b->mpr[5]==0x70 && b->mpr[6]==0x69 && b->mpr[7]==0 &&
  jb29_code(b,0xb025,call,sizeof call) && jb29_code(b,0xb368,code,sizeof code) &&
  jb29_code(b,0x21f8,(const uint8_t[]){0x27,0xb0},2) &&
  jb29_code(b,0x21fa,(const uint8_t[]){0,0,0x29,0x42,0x76,0x40},6);
}
/* The renderer may leave its live descriptor banks mapped. Its
 * $B391 return and $B027 caller remain on the hardware stack. */
static inline bool jb368_return_root(TheronV1SceneColdMappedBus *b)
{
 return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
  b->mpr[2]==0x68 && b->mpr[3]>=0x68 && b->mpr[3]<=0x87 &&
  b->mpr[4]>=0x68 && b->mpr[4]<=0x87 && b->mpr[5]==0x70 &&
  b->mpr[6]==0x69 && b->mpr[7]==0 &&
  jb29_code(b,0x21f6,(const uint8_t[]){0x91,0xb3,0x27,0xb0,0,0,0x29,0x42,0x76,0x40},10) &&
  jb29_code(b,0xb025,(const uint8_t[]){0x20,0x68,0xb3,0xa9,7,0x4c,0xa3,0x59},8) &&
  jb29_code(b,0xb368,(const uint8_t[]){0xad,0x13,0x27,0x8d,0x1d,0x27},6);
}
/* The $B368 tail advances the descriptor cursor to the next
 * $A21E gate. The original outer frame survives the tail dispatch. */
static inline bool jb368_next_entry(TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 return c && c->pc==0xa21eu && c->sp==0xfbu && !(c->p&0x28u) &&
  b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 && b->mpr[2]==0x68 &&
  b->mpr[3]>=0x68 && b->mpr[3]<=0x87 && b->mpr[4]>=0x68 && b->mpr[4]<=0x87 &&
  b->mpr[5]==0x70 && b->mpr[6]==0x69 && b->mpr[7]==0 &&
  jb29_code(b,0x2001,(const uint8_t[]){0,0,0x1e,0xa2},4) &&
  jb29_code(b,0xa21e,(const uint8_t[]){0x20,0xe8,0xaf,0x90,0xa0,2,0,0x31,0xb4},9) &&
  jb29_code(b,0xb025,(const uint8_t[]){0x20,0x68,0xb3,0xa9,7,0x4c,0xa3,0x59},8) &&
  jb29_code(b,0x21fc,(const uint8_t[]){0x29,0x42,0x76,0x40},4);
}
static inline bool jb368_entry(TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 return c && c->pc==0xb025u && c->sp==0xf9u && !(c->p&0x28u) &&
  jb368_root(b) && jb29_code(b,0x2001,(const uint8_t[]){0x17,0xa2,0xeb,0xaf},4) &&
  jb29_code(b,0xa215,(const uint8_t[]){0x20,0xe8,0xaf,0x73,0xa0,0x02,0x01,0x68,0xb3},9);
}
static inline bool jb368_resume(TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 return c && c->pc==0xb384u && c->sp==0xf7u && !(c->p&0x28u) &&
  (jb368_root(b) || (jb368_post_root(b) &&
   jb29_code(b,0x2001,(const uint8_t[]){0x17,0xa2,0x84,0xb3},4))) && jb29_code(b,0x21f8,(const uint8_t[]){0x27,0xb0},2) &&
  jb29_code(b,0x2001,(const uint8_t[]){0x17,0xa2},2);
}
/* Returns 1 at the inline clip call, 0 for an instruction, -1 on
 * invalid source or frame. The post-clip ADB1 calls have their own owner. */
static inline int jb368_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) ||
  !(jb368_root(b) ||
    (cpu->pc>=0xb384u && cpu->pc<=0xb39au && cpu->sp==0xf7u &&
     (jb368_post_root(b) || jb368_render_root(b) ||
      (cpu->pc>=0xb392u && jb368_return_root(b)))))) return -1;
 if(cpu->pc==0xb384u && jb368_post_root(b) &&
    !jb29_code(b,0x2001,(const uint8_t[]){0x17,0xa2,0x84,0xb3},4)) return -1;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t lo,hi; int result=0;
 if(c.pc==0xb025u) {
  if(!jb368_entry(b,&c) || !jb29_push(b,&c,0xb0) || !jb29_push(b,&c,0x27)) return -1;
  c.pc=0xb368; n=7;
 } else {
  if(c.sp!=0xf7 || !jb29_code(b,0x21f8,(const uint8_t[]){0x27,0xb0},2)) return -1;
  switch(c.pc) {
  case 0xb368: case 0xb36e:
   if(!jb29_read(b,c.pc==0xb368?0x2713:0x2719,&c.a)) return -1;
   jb29_nz(&c,c.a); c.pc+=3; n=5; break;
  case 0xb36b: case 0xb371:
   if(!jb29_write(b,c.pc==0xb36b?0x271d:0x271e,c.a)) return -1;
   c.pc+=3; n=5; break;
  case 0xb374: if(!jb29_read(b,0x2047,&c.a)) return -1;
   jb29_nz(&c,c.a); c.pc+=2; n=4; break;
  case 0xb376: c.p=(uint8_t)((c.p&~1u)|1u);
   jb29_nz(&c,c.a); c.pc+=2; n=2; break;
  case 0xb378: if(!(c.p&2u)) { c.pc=0xb39b; n=4; }
   else { c.pc+=2; n=2; } break;
  case 0xb37a:
   if(!jb29_push(b,&c,0xb3) || !jb29_push(b,&c,0x7c)) return -1;
   c.pc=0xc1df; n=7; result=1; break;
  case 0xb384: case 0xb38b:
   if(!jb29_read(b,c.pc==0xb384?0x2050:0x204f,&c.a)) return -1;
   jb29_nz(&c,c.a); c.pc+=2; n=4; break;
  case 0xb386: case 0xb38d: c.x=c.pc==0xb386?6:9; jb29_nz(&c,c.x); c.pc+=2; n=2; break;
  case 0xb388: case 0xb38f: {
   uint16_t ret=(uint16_t)(c.pc+2u);
   if(!jb29_push(b,&c,(uint8_t)(ret>>8)) || !jb29_push(b,&c,(uint8_t)ret)) return -1;
   c.pc=0xadb1; n=7; result=2; break;
  }
  case 0xb392: c.pc=(c.p&2u)?0xb39a:0xb394; n=(c.p&2u)?4:2; break;
  case 0xb394:
   if(!jb29_push(b,&c,0xb3) || !jb29_push(b,&c,0x96)) return -1;
   c.pc=0xa61d; n=7; result=3; break;
  case 0xb39a:
   if(!jb29_read(b,0x21f8,&lo) || !jb29_read(b,0x21f9,&hi) || lo!=0x27 || hi!=0xb0)
    return -1;
   c.sp=0xf9; c.pc=0xb028; n=7; result=4; break;
  default: return -1;
  }
 }
 *cpu=c; *cycles=n; return result;
}
/* $ADB1 uses the same source renderer, with the $B38A/$B391
 * return addresses from this caller. */
static inline int jb368_draw_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t entry[]={0x29,0xff,0xd0,0x03,0x4c,0x1b,0xaf,0xda,0xc9,0xfa,0xf0,0x03,0x4c,0x38,0xae};
 if(!cpu || !cycles || (cpu->p&0x28u) || !(jb368_root(b) || jb368_post_root(b) || jb368_render_root(b)) ||
  !jb29_code(b,0xadb1,entry,sizeof entry) || !jb29_code(b,0xaf1b,(const uint8_t[]){0x62,0x60},2))
  return -1;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi;
 bool saved=c.pc==0xadb9u || c.pc==0xadbbu || c.pc==0xadbdu;
 uint8_t sp=saved?0xf4u:0xf5u;
 uint16_t at=(uint16_t)(0x2100u|(uint8_t)(sp+(saved?2u:1u)));
 if(c.sp!=sp || !jb29_read(b,at,&lo) || !jb29_read(b,(uint16_t)(at+1u),&hi) ||
  hi!=0xb3u || (lo!=0x8au && lo!=0x91u)) return -1;
 int r=0;
 switch(c.pc) {
 case 0xadb1: jb29_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xadb3: if(!(c.p&2u)) { c.pc=0xadb8; n=4; } else { c.pc+=2; n=2; } break;
 case 0xadb5: c.pc=0xaf1b; n=4; break;
 case 0xaf1b: c.a=0; ++c.pc; n=2; break;
 case 0xaf1c:
  ++c.sp; if(!jb29_read(b,(uint16_t)(0x2100u|c.sp),&lo)) return -1;
  ++c.sp; if(!jb29_read(b,(uint16_t)(0x2100u|c.sp),&hi) || hi!=0xb3 || (lo!=0x8a && lo!=0x91)) return -1;
  c.pc=(uint16_t)(((unsigned)hi<<8|lo)+1u); n=7; r=1; break;
 case 0xadb8: if(!jb29_push(b,&c,c.x)) return -1; ++c.pc; n=3; break;
 case 0xadb9: c.p=(uint8_t)((c.p&~1u)|(c.x>=0xfau)); jb29_nz(&c,(uint8_t)(c.x-0xfau)); c.pc+=2; n=2; break;
 case 0xadbb: if(c.p&2u) { c.pc=0xadc0; n=4; } else { c.pc+=2; n=2; } break;
 case 0xadbd: c.pc=0xae38; n=4; r=2; break;
 default: return -1;
 }
 *cpu=c; *cycles=n; return r;
}
#endif
