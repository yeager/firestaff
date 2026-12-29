#ifndef THERON_V1_NATIVE_SCENE_JP_B501_H
#define THERON_V1_NATIVE_SCENE_JP_B501_H
#include "theron_v1_native_scene_jp_b29f.h"

/* $A227 selects $B501. The original inline far descriptor and empty
 * $ADB1 draw retain the $B027 and outer $4229 return frames. */
static inline bool jb501_origin(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t call[]={0x20,0x01,0xb5,0xa9,7,0x4c,0xa3,0x59};
 static const uint8_t code[]={0xad,0x0f,0x27,0x8d,0x1d,0x27,0xad,0x15,0x27,
  0x8d,0x1e,0x27,0xa5,0x47,0xc9,0,0xd0,0x12,0x20,0xdf,0xc1,
  0xc2,0x66,0x11,0,0xe0,0x6d,0x11,0xa5,0x4e,0xa2,0x0a,0x20,0xb1,0xad,0x60};
 return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
  b->mpr[2]==0x68 && b->mpr[3]>=0x68 && b->mpr[3]<=0x87 &&
  b->mpr[4]==0x7b && b->mpr[5]==0x70 && b->mpr[6]==0x69 && b->mpr[7]==0 &&
  jb29_code(b,0xa227,(const uint8_t[]){0x20,0xe8,0xaf,0x4a,0xa0,1,0xff,1,0xb5},9) &&
  jb29_code(b,0xb025,call,sizeof call) && jb29_code(b,0xb501,code,sizeof code) &&
  jb29_code(b,0x21fa,(const uint8_t[]){0,0,0x29,0x42,0x76,0x40},6);
}
static inline bool jb501_owns(TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 return c && c->pc==0xb025u && c->sp==0xf9u && !(c->p&0x28u) &&
  jb501_origin(b) && b->mpr[3]==0x74 &&
  jb29_code(b,0x2001,(const uint8_t[]){0x29,0xa2,0xeb,0xaf},4);
}
static inline bool jb501_resume(TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 return c && (c->pc==0xb51du || c->pc==0xb536u) && c->sp==0xf7u && !(c->p&0x28u) &&
  jb501_origin(b) && jb29_code(b,0x21f8,(const uint8_t[]){0x27,0xb0},2) &&
  jb29_code(b,0x2001,(const uint8_t[]){0x29,0xa2},2);
}
/* 0 = instruction, 1 = far call, 2 = returned to $B028,
 * 3 = row trampoline, -1 = invalid. */
static inline int jb501_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || !jb501_origin(b) ||
    !jb29_code(b,0x2001,(const uint8_t[]){0x29,0xa2},2) ||
    !jb29_code(b,0xadb1,(const uint8_t[]){0x29,0xff,0xd0,3,0x4c,0x1b,0xaf},7) ||
    !jb29_code(b,0xaf1b,(const uint8_t[]){0x62,0x60},2) ||
    !jb29_code(b,0x21f8,(const uint8_t[]){0x27,0xb0},2)) return -1;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi; int r=0;
 bool lookup=c.pc==0xac24u || c.pc==0xac26u || c.pc==0xac7cu;
 if(lookup) {
  if(c.sp!=0xf5u || !jb29_code(b,0x21f6,(const uint8_t[]){0x29,0xb5},2) ||
     !jb29_code(b,0xac24,(const uint8_t[]){0xa5,0x4d,0xf0,0x54},4) ||
     !jb29_eq(b,0xac7c,0x60)) return -1;
 } else if(c.pc==0xb525u || c.pc==0xb527u || c.pc==0xb52au) {
  if(c.sp!=0xf7u || !jb29_code(b,0xb525,(const uint8_t[]){0xa2,6,0x20,0x24,0xac,0x20,0x88,0xaf},8) ||
     !jb29_eq(b,0xb52d,0xf0)) return -1;
 }
 bool draw=c.pc==0xadb1 || c.pc==0xadb3 || c.pc==0xadb5 ||
  c.pc==0xaf1b || c.pc==0xaf1c;
 if((!lookup && c.sp!=(draw?0xf5u:0xf7u)) ||
    (draw && !jb29_code(b,0x21f6,(const uint8_t[]){0x23,0xb5},2))) return -1;
 switch(c.pc) {
 case 0xb501: case 0xb507:
  if(!jb29_read(b,c.pc==0xb501?0x270f:0x2715,&c.a)) return -1;
  jb29_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xb504: case 0xb50a:
  if(!jb29_write(b,c.pc==0xb504?0x271d:0x271e,c.a)) return -1;
  c.pc+=3; n=5; break;
 case 0xb50d: if(!jb29_read(b,0x2047,&c.a)) return -1;
  jb29_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xb50f: c.p=(uint8_t)((c.p&~1u)|1u); jb29_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xb511: if(c.p&2u) { c.pc+=2; n=2; } else { c.pc=0xb525; n=4; } break;
 case 0xb525: c.x=6; jb29_nz(&c,c.x); c.pc+=2; n=2; break;
 case 0xb527: if(!jb29_push(b,&c,0xb5) || !jb29_push(b,&c,0x29)) return -1;
  c.pc=0xac24; n=7; break;
 case 0xac24: if(!jb29_read(b,0x204d,&c.a)) return -1;
  jb29_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xac26: if(!(c.p&2u)) return -1; c.pc=0xac7c; n=4; break;
 case 0xac7c:
  ++c.sp; if(!jb29_read(b,(uint16_t)(0x2100u|c.sp),&lo)) return -1;
  ++c.sp; if(!jb29_read(b,(uint16_t)(0x2100u|c.sp),&hi) || lo!=0x29 || hi!=0xb5) return -1;
  c.pc=0xb52a; n=7; break;
 case 0xb52a: if(!jb29_push(b,&c,0xb5) || !jb29_push(b,&c,0x2c)) return -1;
  c.pc=0xaf88; n=7; r=3; break;
 case 0xb513: if(!jb29_push(b,&c,0xb5) || !jb29_push(b,&c,0x15)) return -1;
  c.pc=0xc1df; n=7; r=1; break;
 case 0xb52d:
  if(c.p&2u) { c.pc=0xb536; n=4; } else { c.pc+=2; n=2; } break;
 case 0xb52f: if(!jb29_push(b,&c,0xb5) || !jb29_push(b,&c,0x31)) return -1;
  c.pc=0xc1df; n=7; r=1; break;
 case 0xb536: if(!jb29_push(b,&c,0xb5) || !jb29_push(b,&c,0x38)) return -1;
  c.pc=0xb02d; n=7; r=4; break;
 case 0xb557:
  if(!jb29_code(b,0xb557,(const uint8_t[]){0x20,0x75,0xb0,0xd0,7,0x20,0x88,0xc1,
    0xc2,0x66,0x11,0x82,0x60},13) ||
     !jb29_push(b,&c,0xb5) || !jb29_push(b,&c,0x59)) return -1;
  c.pc=0xb075; n=7; r=6; break;
 case 0xb55a:
  if(c.p&2u) return -1;
  c.pc=0xb563; n=4; break;
 case 0xb563:
  ++c.sp; if(!jb29_read(b,(uint16_t)(0x2100u|c.sp),&lo)) return -1;
  ++c.sp; if(!jb29_read(b,(uint16_t)(0x2100u|c.sp),&hi) || lo!=0x27 || hi!=0xb0) return -1;
  c.pc=0xb028; n=7; r=2; break;
 case 0xb54c:
  if(!jb29_code(b,0xb54c,(const uint8_t[]){0xad,0x1c,0x27,0xd0,6,0x20,0x1d,0xa6,0x32,0,7},11) ||
     !jb29_read(b,0x271c,&c.a)) return -1;
  jb29_nz(&c,c.a); c.pc=0xb54f; n=5; break;
 case 0xb54f:
  if(c.p&2u) { c.pc=0xb551; n=2; } else { c.pc=0xb557; n=4; } break;
 case 0xb551:
  if(!jb29_push(b,&c,0xb5) || !jb29_push(b,&c,0x53)) return -1;
  c.pc=0xa61d; n=7; r=5; break;
 case 0xb51d: if(!jb29_read(b,0x204e,&c.a) || c.a!=0) return -1;
  jb29_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xb51f: c.x=0x0a; jb29_nz(&c,c.x); c.pc+=2; n=2; break;
 case 0xb521: if(!jb29_push(b,&c,0xb5) || !jb29_push(b,&c,0x23)) return -1;
  c.pc=0xadb1; n=7; break;
 case 0xadb1: jb29_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xadb3: if(!(c.p&2u)) return -1; c.pc+=2; n=2; break;
 case 0xadb5: c.pc=0xaf1b; n=4; break;
 case 0xaf1b: c.a=0; ++c.pc; n=2; break;
 case 0xaf1c:
  ++c.sp; if(!jb29_read(b,(uint16_t)(0x2100u|c.sp),&lo)) return -1;
  ++c.sp; if(!jb29_read(b,(uint16_t)(0x2100u|c.sp),&hi) || lo!=0x23 || hi!=0xb5) return -1;
  c.pc=0xb524; n=7; break;
 case 0xb524:
  ++c.sp; if(!jb29_read(b,(uint16_t)(0x2100u|c.sp),&lo)) return -1;
  ++c.sp; if(!jb29_read(b,(uint16_t)(0x2100u|c.sp),&hi) || lo!=0x27 || hi!=0xb0) return -1;
  c.pc=0xb028; n=7; r=2; break;
 default: return -1;
 }
 *cpu=c; *cycles=n; return r;
}
#endif
