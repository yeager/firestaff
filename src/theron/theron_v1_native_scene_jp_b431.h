#ifndef THERON_V1_NATIVE_SCENE_JP_B431_H
#define THERON_V1_NATIVE_SCENE_JP_B431_H
#include "theron_v1_native_scene_jp_b29f.h"

/* $B431 is selected by the $A21E gate. The original JSR $B025
 * remains live underneath its inline descriptor and draw calls. */
static inline bool jb431_root(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t call[]={0x20,0x31,0xb4,0xa9,7,0x4c,0xa3,0x59};
 static const uint8_t code[]={0xa5,0x47,0xc9,0,0xd0,0x17,0x20,0xdf,0xc1,
  0x7e,0x75,0x12,0x81,0xa5,0x4f,0xa2,0x08,0x20,0xb1,0xad,
  0xf0,0x06,0x20,0x1d,0xa6,0,0,3,0x60,0xa2,4,0x20,0x24,0xac};
 return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
  b->mpr[2]==0x68 && b->mpr[3]>=0x68 && b->mpr[3]<=0x87 &&
  b->mpr[4]>=0x68 && b->mpr[4]<=0x87 && b->mpr[5]==0x70 &&
  b->mpr[6]==0x69 && b->mpr[7]==0 &&
  jb29_code(b,0xb025,call,sizeof call) && jb29_code(b,0xb431,code,sizeof code) &&
  jb29_code(b,0x21f8,(const uint8_t[]){0x27,0xb0,0,0,0x29,0x42,0x76,0x40},8);
}
static inline bool jb431_render_origin(TheronV1SceneColdMappedBus *b)
{
 return jb431_root(b) && jb29_code(b,0x21f6,(const uint8_t[]){0x44,0xb4},2);
}
/* 0 = instruction, 1 = far descriptor, 2 = draw, 3 = work call,
 * 4 = return to $B028, -1 = unqualified instruction. */
static inline int jb431_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xf7u || !jb431_root(b)) return -1;
 if(cpu->pc==0xb431u && !jb29_code(b,0x2001,(const uint8_t[]){0x20,0xa2,0xeb,0xaf},4))
  return -1;
 TheronV1ColdCpu c=*cpu; unsigned n; int r=0; uint8_t lo,hi;
 switch(c.pc) {
 case 0xb431:
  if(!jb29_read(b,0x2047,&c.a)) return -1;
  jb29_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xb433:
  c.p=(uint8_t)((c.p&~1u)|1u); jb29_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xb435: c.pc=(c.p&2u)?0xb437:0xb44e; n=(c.p&2u)?2:4; break;
 case 0xb437:
  if(!jb29_push(b,&c,0xb4) || !jb29_push(b,&c,0x39)) return -1;
  c.pc=0xc1df; n=7; r=1; break;
 case 0xb43e:
  if(!jb29_read(b,0x204f,&c.a)) return -1;
  jb29_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xb440: c.x=8; jb29_nz(&c,c.x); c.pc+=2; n=2; break;
 case 0xb442:
  if(!jb29_push(b,&c,0xb4) || !jb29_push(b,&c,0x44)) return -1;
  c.pc=0xadb1; n=7; r=2; break;
 case 0xb445: c.pc=(c.p&2u)?0xb44d:0xb447; n=(c.p&2u)?4:2; break;
 case 0xb447:
  if(!jb29_push(b,&c,0xb4) || !jb29_push(b,&c,0x49)) return -1;
  c.pc=0xa61d; n=7; r=3; break;
 case 0xb44d:
  ++c.sp; if(!jb29_read(b,(uint16_t)(0x2100u|c.sp),&lo)) return -1;
  ++c.sp; if(!jb29_read(b,(uint16_t)(0x2100u|c.sp),&hi) || lo!=0x27 || hi!=0xb0) return -1;
  c.pc=(uint16_t)(((unsigned)hi<<8|lo)+1u); n=7; r=4; break;
 /* $B44E is the separate skip path. Its $AC24 call remains
  * owned by the existing scene prelude. */
 case 0xb44e: c.x=4; jb29_nz(&c,c.x); c.pc+=2; n=2; break;
 case 0xb450:
  if(!jb29_push(b,&c,0xb4) || !jb29_push(b,&c,0x52)) return -1;
  c.pc=0xac24; n=7; r=3; break;
 default: return -1;
 }
 *cpu=c; *cycles=n; return r;
}
static inline int jb431_draw_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t entry[]={0x29,0xff,0xd0,0x03,0x4c,0x1b,0xaf,0xda,0xc9,0xfa,0xf0,0x03,0x4c,0x38,0xae};
 if(!cpu || !cycles || (cpu->p&0x28u) || !jb431_render_origin(b) ||
  !jb29_code(b,0xadb1,entry,sizeof entry) || !jb29_code(b,0xaf1b,(const uint8_t[]){0x62,0x60},2))
  return -1;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi;
 bool saved=c.pc==0xadb9u || c.pc==0xadbbu || c.pc==0xadbdu;
 if(c.sp!=(saved?0xf4u:0xf5u)) return -1;
 int r=0;
 switch(c.pc) {
 case 0xadb1: jb29_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xadb3: if(!(c.p&2u)) { c.pc=0xadb8; n=4; } else { c.pc+=2; n=2; } break;
 case 0xadb5: c.pc=0xaf1b; n=4; break;
 case 0xaf1b: c.a=0; ++c.pc; n=2; break;
 case 0xaf1c:
  ++c.sp; if(!jb29_read(b,(uint16_t)(0x2100u|c.sp),&lo)) return -1;
  ++c.sp; if(!jb29_read(b,(uint16_t)(0x2100u|c.sp),&hi) || lo!=0x44 || hi!=0xb4) return -1;
  c.pc=0xb445; n=7; r=1; break;
 case 0xadb8: if(!jb29_push(b,&c,c.x)) return -1; ++c.pc; n=3; break;
 case 0xadb9: c.p=(uint8_t)((c.p&~1u)|(c.x>=0xfau)); jb29_nz(&c,(uint8_t)(c.x-0xfau)); c.pc+=2; n=2; break;
 case 0xadbb: if(c.p&2u) { c.pc=0xadc0; n=4; } else { c.pc+=2; n=2; } break;
 case 0xadbd: c.pc=0xae38; n=4; r=2; break;
 default: return -1;
 }
 *cpu=c; *cycles=n; return r;
}
/* $B028's indirect jump can resume the ninth JP subentry record.
 * The saved cursor has been restored before the jump. */
static inline bool jb431_subentry_resume(TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c)
{
 return b && b->bound && c && c->pc==0xa227u && c->sp==0xfbu && !(c->p&0x28u) &&
  b->mpr[0]==0xff && b->mpr[1]==0xf8 && b->mpr[2]==0x68 &&
  b->mpr[3]==0x7a && b->mpr[4]==0x7b && b->mpr[5]==0x70 &&
  b->mpr[6]==0x69 && b->mpr[7]==0 &&
  jb29_code(b,0xa227,(const uint8_t[]){0x20,0xe8,0xaf,0x4a,0xa0,0x01,0xff,0x01,0xb5},9) &&
  jb29_code(b,0x2001,(const uint8_t[]){0,0,0x27,0xa2},4) &&
  jb29_code(b,0x21fc,(const uint8_t[]){0x29,0x42,0x76,0x40},4);
}
#endif
