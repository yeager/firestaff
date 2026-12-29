#ifndef THERON_V1_NATIVE_SCENE_JP_B775_H
#define THERON_V1_NATIVE_SCENE_JP_B775_H
#include "theron_v1_native_scene_jp_b69b.h"

/* The third descriptor at $A244 calls $B775. The first helper copies
 * $2042/$2043 to $2032/$2033 before the row trampoline. */
static inline bool jb775_frame(TheronV1SceneColdMappedBus *b)
{
 if (b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
  b->mpr[2]==0x68 && b->mpr[3]==0x74 && b->mpr[4]==0x7b &&
  b->mpr[5]==0x70 && b->mpr[6]==0x69 && b->mpr[7]==0 &&
  jb29_code(b,0x21f6,(const uint8_t[]){0x2c,0xb5,0x27,0xb0,0,0,0x29,0x42,0x76,0x40},10) &&
  jb29_code(b,0xb025,(const uint8_t[]){0x20,1,0xb5,0xa9,7,0x4c,0xa3,0x59},8) &&
  jb29_code(b,0xb525,(const uint8_t[]){0xa2,6,0x20,0x24,0xac,0x20,0x88,0xaf},8) &&
  jb29_code(b,0xaf88,(const uint8_t[]){0x73,0x42,0x20,0x32,0x20,2,0,
    0xa0,0xff,0xa5,0x29,0x20,0xdd,0x45},14)) return true;
 return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
  b->mpr[2]==0x68 && (b->mpr[3]==0x74 || b->mpr[3]==0x79) && b->mpr[4]==0x7a &&
  b->mpr[5]==0x70 && b->mpr[6]==0x69 && b->mpr[7]==0 &&
  jb29_code(b,0x21f8,(const uint8_t[]){0x27,0xb0,0,0,0x29,0x42,0x76,0x40},8) &&
  ((jb29_code(b,0xb025,(const uint8_t[]){0x20,0x75,0xb7,0xa9,0x07,0x4c,0xa3,0x59},8) &&
    jb29_code(b,0xb775,(const uint8_t[]){0x20,0x88,0xaf,0xf0,0x07},5)) ||
   (jb29_code(b,0xb025,(const uint8_t[]){0x20,0xce,0xb7,0xa9,0x07,0x4c,0xa3,0x59},8) &&
    jb29_code(b,0xb7ce,(const uint8_t[]){0x20,0x88,0xaf,0xf0,0x07},5))) &&
  jb29_code(b,0xaf88,(const uint8_t[]){0x73,0x42,0x20,0x32,0x20,0x02,0x00,
     0xa0,0xff,0xa5,0x29,0x20,0xdd,0x45},14);
}
/* The timed $AF88 copy is entered from one of these live JSR frames. */
static inline bool jb775_copy_frame(TheronV1SceneColdMappedBus *b)
{
 return jb775_frame(b) &&
  (jb29_code(b,0x21f6,(const uint8_t[]){0x77,0xb7},2) ||
   jb29_code(b,0x21f6,(const uint8_t[]){0xd0,0xb7},2) ||
   jb29_code(b,0x21f6,(const uint8_t[]){0x2c,0xb5},2));
}
static inline bool jb775_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || !jb775_frame(b)) return false;
 if((cpu->pc==0xafe5u || cpu->pc==0xafe7u) &&
  !jb29_code(b,0xafe5,(const uint8_t[]){0xa9,0x00,0x60},3)) return false;
 if((cpu->pc==0xb7d1u || cpu->pc==0xb7dau) &&
  !jb29_code(b,0xb7d1,(const uint8_t[]){0xf0,0x07,0x20,0xdf,0xc1,0xb9,0x6b,0x0f,0x83,0x20,0x2d,0xb0},12)) return false;
 if((cpu->pc==0xb778u || cpu->pc==0xb781u) &&
  !jb29_code(b,0xb778,(const uint8_t[]){0xf0,0x07,0x20,0xdf,0xc1,0xb9,0x6b,0x0f,0x82,0x20,0x2d,0xb0},12)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
 if(c.pc==0xb775 || c.pc==0xb7ce) {
  uint8_t ret=c.pc==0xb775?0x77:0xd0;
  if(c.sp!=0xf7 || !jb29_push(b,&c,0xb7) || !jb29_push(b,&c,ret)) return false;
  c.pc=0xaf88; n=7;
 } else if(c.pc==0xb778u || c.pc==0xb781u || c.pc==0xb7d1u || c.pc==0xb7dau) {
  if(c.sp!=0xf7u) return false;
  if(c.pc==0xb778u || c.pc==0xb7d1u) {
   if(!(c.p&2u)) { return false; } c.pc=c.pc==0xb778u?0xb781:0xb7da; n=4;
  }
  else {
   bool second=c.pc==0xb7dau;
   if(!jb29_code(b,c.pc,(const uint8_t[]){0x20,0x2d,0xb0},3) ||
    !jb29_push(b,&c,0xb7) || !jb29_push(b,&c,second?0xdc:0x83)) return false;
   c.pc=0xb02d; n=7;
  }
 } else {
  if(c.sp!=0xf5 ||
   !(jb29_code(b,0x21f6,(const uint8_t[]){0x77,0xb7},2) ||
     jb29_code(b,0x21f6,(const uint8_t[]){0xd0,0xb7},2) ||
     jb29_code(b,0x21f6,(const uint8_t[]){0x2c,0xb5},2))) return false;
  switch(c.pc) {
  case 0xafe5: c.a=0; jb29_nz(&c,c.a); c.pc+=2; n=2; break;
  case 0xafe7: {
   uint8_t lo,hi;
   if(!jb69_pop(b,&c,&lo) || !jb69_pop(b,&c,&hi) ||
    !((lo==0x77 && hi==0xb7) || (lo==0xd0 && hi==0xb7) ||
      (lo==0x2c && hi==0xb5))) return false;
   c.pc=lo==0x77?0xb778:lo==0xd0?0xb7d1:0xb52d; n=7; break;
  }
  case 0xaf98: c.a&=0xffu; jb29_nz(&c,c.a); c.pc+=2; n=2; break;
  case 0xaf9a:
   if(c.p&0x80u) { c.pc=0xafe5; n=4; } else { c.pc+=2; n=2; }
   break;
  case 0xaf8f: c.y=0xff; jb29_nz(&c,c.y); c.pc+=2; n=2; break;
  case 0xaf91: if(!jb29_read(b,0x2029,&v)) return false;
   c.a=v; jb29_nz(&c,c.a); c.pc+=2; n=4; break;
  case 0xaf93:
   if(!jb29_push(b,&c,0xaf) || !jb29_push(b,&c,0x95)) return false;
   c.pc=0x45dd; n=7; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}
#endif
