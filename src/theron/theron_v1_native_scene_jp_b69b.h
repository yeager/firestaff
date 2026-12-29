#ifndef THERON_V1_NATIVE_SCENE_JP_B69B_H
#define THERON_V1_NATIVE_SCENE_JP_B69B_H
#include "theron_v1_native_scene_jp_b29f.h"

/* The later $B025 descriptor selects $B69B. Its zero case shares the
 * far dispatcher and the empty $ADB1 draw with the earlier descriptor. */
static inline bool jb69_alt_row(TheronV1SceneColdMappedBus *b)
{
 return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
  b->mpr[2]==0x68 && b->mpr[3]==0x74 && b->mpr[4]==0x7b &&
  b->mpr[5]==0x70 && b->mpr[6]==0x69 && b->mpr[7]==0 &&
  jb29_code(b,0xa239,(const uint8_t[]){0x20,0xe8,0xaf,0x94,0xa0,1,0,0x9b,0xb6},9) &&
  jb29_code(b,0xb025,(const uint8_t[]){0x20,0x9b,0xb6,0xa9,7,0x4c,0xa3,0x59},8) &&
  jb29_code(b,0xb6bd,(const uint8_t[]){0xa2,7,0x20,0x24,0xac,0x20,0x88,0xaf},8) &&
  jb29_code(b,0x21f8,(const uint8_t[]){0x27,0xb0,0,0,0x29,0x42,0x76,0x40},8);
}
static inline bool jb69_frame(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t code[]={0xa5,0x47,0x8d,0x3e,0x29,0xc9,0x00,0xd0,0x19,
  0x64,0x0a,0x20,0xdf,0xc1,0x0a,0x75,0x11,0x81,0xa5,0x4f,0xa2,0x0c,
  0x20,0xb1,0xad,0xf0,0x06,0x20,0x1d,0xa6,0x00,0x00,0x06,0x60};
 if(jb69_alt_row(b) && jb29_code(b,0xb69b,code,sizeof code)) return true;
 return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
  b->mpr[2]==0x68 && ((b->mpr[3]==0x74 && b->mpr[4]==0x81) ||
  (b->mpr[3]==0x79 && b->mpr[4]==0x7a)) &&
  b->mpr[5]==0x70 && b->mpr[6]==0x69 && b->mpr[7]==0 &&
  jb29_code(b,0x21f8,(const uint8_t[]){0x27,0xb0,0,0,0x29,0x42,0x76,0x40},8) &&
  jb29_code(b,0xb025,(const uint8_t[]){0x20,0x9b,0xb6,0xa9,0x07,0x4c,0xa3,0x59},8) &&
  jb29_code(b,0xb69b,code,sizeof code);
}
static inline bool jb69_pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ ++c->sp; return jb29_read(b,(uint16_t)(0x2100u|c->sp),v); }
static inline bool jb69_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || !jb69_frame(b) ||
    !jb29_code(b,0xadb1,(const uint8_t[]){0x29,0xff,0xd0,0x03,0x4c,0x1b,0xaf},7) ||
    !jb29_code(b,0xaf1b,(const uint8_t[]){0x62,0x60},2)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi;
 if(c.pc==0xac24u || c.pc==0xac26u || c.pc==0xac7cu) {
  if(!jb69_alt_row(b) || c.sp!=0xf5 ||
     !jb29_code(b,0x21f6,(const uint8_t[]){0xc1,0xb6},2) ||
     !jb29_code(b,0xac24,(const uint8_t[]){0xa5,0x4d,0xf0,0x54},4) ||
     !jb29_eq(b,0xac7c,0x60)) return false;
  if(c.pc==0xac24) { if(!jb29_read(b,0x204d,&c.a)) return false;
   jb29_nz(&c,c.a); c.pc+=2; n=4; }
  else if(c.pc==0xac26) { if(!(c.p&2u)) return false; c.pc=0xac7c; n=4; }
  else { if(!jb69_pop(b,&c,&lo) || !jb69_pop(b,&c,&hi) || lo!=0xc1 || hi!=0xb6) return false;
   c.pc=0xb6c2; n=7; }
  *cpu=c; *cycles=n; return true;
 }
 bool child=c.pc==0xadb1 || c.pc==0xadb3 || c.pc==0xadb5 ||
  c.pc==0xaf1b || c.pc==0xaf1c;
 if(c.sp!=(child?0xf5:0xf7) ||
    (child && !jb29_code(b,0x21f6,(const uint8_t[]){0xb3,0xb6},2))) return false;
 switch(c.pc) {
 case 0xb69b: if(!jb29_read(b,0x2047,&c.a)) return false;
  jb29_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xb69d: if(!jb29_write(b,0x293e,c.a)) return false; c.pc+=3; n=5; break;
 case 0xb6a0: c.p=(uint8_t)((c.p&~1u)|1u); jb29_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xb6a2:
  if(c.p&2u) { c.pc+=2; n=2; }
  else if(jb69_alt_row(b)) { c.pc=0xb6bd; n=4; }
  else return false;
  break;
 case 0xb6bd: if(!jb69_alt_row(b)) return false; c.x=7; jb29_nz(&c,c.x); c.pc+=2; n=2; break;
 case 0xb6bf: if(!jb69_alt_row(b) || !jb29_push(b,&c,0xb6) || !jb29_push(b,&c,0xc1)) return false;
  c.pc=0xac24; n=7; break;
 case 0xb6a4: if(!jb29_write(b,0x200a,0)) return false; c.pc+=2; n=4; break;
 case 0xb6a6: if(!jb29_push(b,&c,0xb6) || !jb29_push(b,&c,0xa8)) return false;
  c.pc=0xc1df; n=7; break;
 case 0xb6ad: if(!jb29_read(b,0x204f,&c.a)) return false;
  jb29_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xb6af: c.x=0x0c; jb29_nz(&c,c.x); c.pc+=2; n=2; break;
 case 0xb6b1: if(!jb29_push(b,&c,0xb6) || !jb29_push(b,&c,0xb3)) return false;
  c.pc=0xadb1; n=7; break;
 case 0xadb1: jb29_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xadb3: if(!(c.p&2u)) return false; c.pc+=2; n=2; break;
 case 0xadb5: c.pc=0xaf1b; n=4; break;
 case 0xaf1b: c.a=0; ++c.pc; n=2; break;
 case 0xaf1c: if(!jb69_pop(b,&c,&lo) || !jb69_pop(b,&c,&hi) || lo!=0xb3 || hi!=0xb6) { return false; }
  c.pc=0xb6b4; n=7; break;
 case 0xb6b4: if(!(c.p&2u)) return false; c.pc=0xb6bc; n=4; break;
 case 0xb6ea:
  if(!jb29_push(b,&c,0xb6) || !jb29_push(b,&c,0xec)) return false;
  c.pc=0xa61d; n=7; break;
 case 0xb6f0:
  if(!jb29_push(b,&c,0xb6) || !jb29_push(b,&c,0xf2)) return false;
  c.pc=0xb075; n=7; break;
 case 0xb6f3:
  if(c.p&2u) return false;
  c.pc=0xb6fc; n=4; break;
 case 0xb6fc:
  if(!jb69_pop(b,&c,&lo) || !jb69_pop(b,&c,&hi) || lo!=0x27 || hi!=0xb0) return false;
  c.pc=0xb028; n=7; break;
 case 0xb6d5:
  if(!jb69_alt_row(b) || !jb29_code(b,0xb6d5,(const uint8_t[]){0x20,0x2d,0xb0},3) ||
   !jb29_push(b,&c,0xb6) || !jb29_push(b,&c,0xd7)) return false;
  c.pc=0xb02d; n=7; break;
 case 0xb6e5:
  if(!jb69_alt_row(b) || !jb29_code(b,0xb6e5,(const uint8_t[]){0xad,0x1c,0x27,0xd0,6,0x20,0x1d,0xa6},8) ||
   !jb29_read(b,0x271c,&c.a)) return false;
  jb29_nz(&c,c.a); c.pc=0xb6e8; n=5; break;
 case 0xb6e8:
  if(!jb69_alt_row(b)) return false;
  if(c.p&2u) { c.pc=0xb6ea; n=2; } else { c.pc=0xb6f0; n=4; } break;
 case 0xb6c2:
  if(!jb69_alt_row(b) || !jb29_code(b,0xb6c2,(const uint8_t[]){0x20,0x88,0xaf,0xf0,0x0e},5) ||
    !jb29_push(b,&c,0xb6) || !jb29_push(b,&c,0xc4)) return false;
  c.pc=0xaf88; n=7; break;
 case 0xb6c5:
  if(!jb69_alt_row(b) || !(c.p&2u)) return false;
  c.pc=0xb6d5; n=4; break;
 case 0xb6bc: if(!jb69_pop(b,&c,&lo) || !jb69_pop(b,&c,&hi) || lo!=0x27 || hi!=0xb0) { return false; }
  c.pc=0xb028; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* After the second far return the mapper leaves $79/$7A selected.
 * The $B028 tail may enter this later, original subentry record. */
static inline bool jb69_subentry_resume(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 return b && b->bound && c && (c->pc==0xa242u || c->pc==0xa24bu) && c->sp==0xfbu && !(c->p&0x28u) &&
  b->mpr[0]==0xff && b->mpr[1]==0xf8 && b->mpr[2]==0x68 &&
  b->mpr[3]==0x79 && b->mpr[4]==0x7a && b->mpr[5]==0x70 &&
  b->mpr[6]==0x69 && b->mpr[7]==0 &&
  ((c->pc==0xa242u &&
    jb29_code(b,0xa242,(const uint8_t[]){0x20,0xe8,0xaf,0x94,0xa0,0x00,0xff,0x75,0xb7},9) &&
    jb29_code(b,0x2001,(const uint8_t[]){0,0,0x42,0xa2},4)) ||
   (c->pc==0xa24bu &&
    jb29_code(b,0xa24b,(const uint8_t[]){0x20,0xe8,0xaf,0x94,0xa0,0x00,0x01,0xce,0xb7},9) &&
    jb29_code(b,0x2001,(const uint8_t[]){0,0,0x4b,0xa2},4))) &&
  jb29_code(b,0x21fc,(const uint8_t[]){0x29,0x42,0x76,0x40},4);
}
#endif
