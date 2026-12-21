#ifndef THERON_V1_STARTUP_LOW_US_WAIT_BITMAP_BODY_H
#define THERON_V1_STARTUP_LOW_US_WAIT_BITMAP_BODY_H
#include "theron_v1_startup_low_us_wait_bitmap_helper.h"

/* The low-US inline helper enters the bitmap with the old ZP pointer
 * saved above the far frame. This is a distinct caller from the glyph path. */
static inline bool lub_wait_bitmap_body_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t outer[]={0x27,0x46,0x6a,0x97,0xdb,0x7d,0x45,
  0x6f,0xce,0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,
  0x07,0x42,0x3f,0x40};
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[3]<0x68 || b->mpr[3]>0x87 || b->mpr[5]!=0x70 ||
    b->mpr[6]!=0x69 || b->mpr[7]!=0 ||
    cpu->sp!=0xe6 || !lub_word(b,0x2001,0x4904)) return false;
 if(!lub_wait_outer_frame(b,outer,sizeof outer)) return false;
 /* FNV-1a of the 28 original bytes at $B9AD..$B9C8. */
 uint32_t hash=UINT32_C(2166136261); uint8_t v,lo,hi;
 for(unsigned i=0;i<28;i++) {
  if(!lub_r(b,(uint16_t)(0xb9adu+i),&v)) return false;
  hash=(hash^v)*UINT32_C(16777619);
 }
 if(hash!=UINT32_C(0x88e4c0be)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 if(c.pc>=0xb9cbu && c.pc<=0xb9d3u) {
  static const uint8_t resume[]={0x64,0xa7,0xa5,0xbb,0x85,0xb1,0xa5,0xb9,
   0x85,0xad,0x73,0xaa,0x20,0xb4,0x20,0x02,0x00,0x44,0x46};
  for(unsigned i=0;i<sizeof resume;i++)
   if(!lub_eq(b,(uint16_t)(0xb9cbu+i),resume[i])) return false;
  switch(c.pc) {
  case 0xb9cb: if(!lub_w(b,0x20a7,0)) return false; c.pc+=2; n=4; break;
  case 0xb9cd: case 0xb9d1:
   if(!lub_r(b,c.pc==0xb9cd?0x20bb:0x20b9,&c.a)) return false;
   lub_nz(&c,c.a); c.pc+=2; n=4; break;
  case 0xb9cf: case 0xb9d3:
   if(!lub_w(b,c.pc==0xb9cf?0x20b1:0x20ad,c.a)) return false;
   c.pc+=2; n=4; break;
  default: return false;
  }
  *cpu=c; *cycles=n; return true;
 }
 switch((unsigned)(uint16_t)(c.pc-0xb9adu)) {
 case 0: if(!lub_w(b,0x20b7,c.x)) return false; c.pc+=2; n=4; break;
 case 2: if(!lub_w(b,0x20bb,c.y)) return false; c.pc+=2; n=4; break;
 case 4: c.y=3; lub_nz(&c,c.y); c.pc+=2; n=2; break;
 case 6: case 11: case 18: {
  if(!lub_r(b,0x2001,&lo) || !lub_r(b,0x2002,&hi) ||
     !lub_r(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
  lub_nz(&c,c.a); c.pc+=2; n=7; break;
 }
 case 8: case 15: case 22: {
  uint16_t dst=(uint16_t)(0x2000u| (c.pc==0xb9b5?0xbau:c.pc==0xb9bc?0xb9u:0xb8u));
  if(!lub_w(b,dst,c.a)) return false;
  c.pc+=2; n=4; break;
 }
 case 10: case 17: case 24: ++c.y; lub_nz(&c,c.y); ++c.pc; n=2; break;
 case 13: case 20:
  if(c.p&2u) { c.pc=0xba08; n=4; } else { c.pc+=2; n=2; } break;
 case 25:
  if(!lub_w(b,(uint16_t)(0x2100u|c.sp),0xb9)) return false;
  --c.sp;
  if(!lub_w(b,(uint16_t)(0x2100u|c.sp),0xc8)) return false;
  --c.sp; c.pc=0xb946; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
/* The rectangle shares code with the selected glyph path but has its own
 * $B9C8 return and $4904 inline caller. Keep the low-US frame live. */
static inline bool lub_wait_rectangle_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t outer[]={0x27,0x46,0x6a,0x97,0xdb,0x7d,0x45,
  0x6f,0xce,0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,
  0x07,0x42,0x3f,0x40};
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[3]<0x68 || b->mpr[3]>0x87 || b->mpr[5]!=0x70 ||
    b->mpr[6]!=0x69 || b->mpr[7]!=0 || !lub_word(b,0x2001,0x4904))
  return false;
 if(!lub_wait_outer_frame(b,outer,sizeof outer)) return false;
 bool rect=cpu->pc>=0xb946u && cpu->pc<=0xb961u;
 if(rect ? (cpu->sp!=0xe4 || !lub_word(b,0x21e5,0xb9c8)) :
    (cpu->pc!=0xb9c9u || cpu->sp!=0xe6)) return false;
 uint32_t hash=UINT32_C(2166136261); uint8_t v,lo,hi;
 for(unsigned i=0;i<28;i++) {
  if(!lub_r(b,(uint16_t)(0xb946u+i),&v)) return false;
  hash=(hash^v)*UINT32_C(16777619);
 }
 if(hash!=UINT32_C(0x19692f67) || !lub_eq(b,0xb9c9,0x44) ||
    !lub_eq(b,0xb9ca,0x97)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 if(!rect) {
  /* BSR $B962, with the raw return $B9CA. */
  if(!lub_w(b,(uint16_t)(0x2100u|c.sp),0xb9)) return false;
  --c.sp;
  if(!lub_w(b,(uint16_t)(0x2100u|c.sp),0xca)) return false;
  --c.sp; c.pc=0xb962; n=8;
 } else switch((unsigned)(c.pc-0xb946u)) {
 case 0: if(!lub_r(b,0x2007,&c.a)) return false;
  lub_nz(&c,c.a); c.pc+=2; n=4; break;
 case 2: case 3: case 4: case 13: case 16: case 19: case 22:
  c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
  lub_nz(&c,c.a); ++c.pc; n=2; break;
 case 5: if(!lub_w(b,0x20b6,c.a)) return false; c.pc+=2; n=4; break;
 case 7: c.x=c.a; lub_nz(&c,c.x); ++c.pc; n=2; break;
 case 8: if(!lub_r(b,(uint16_t)(0x4848u+c.x),&c.a)) return false;
  lub_nz(&c,c.a); c.pc+=3; n=5; break;
 case 11: if(!lub_w(b,0x20b3,0)) return false; c.pc+=2; n=4; break;
 case 14: case 17: case 20: case 23:
  if(!lub_r(b,0x20b3,&v)) return false;
  { uint8_t r=(uint8_t)((v<<1)|(c.p&1u));
    c.p=(uint8_t)((c.p&~1u)|(v>>7)); lub_nz(&c,r);
    if(!lub_w(b,0x20b3,r)) return false; }
  c.pc+=2; n=6; break;
 case 25: if(!lub_w(b,0x20b2,c.a)) return false; c.pc+=2; n=4; break;
 case 27:
  if(!lub_r(b,0x21e5,&lo) || !lub_r(b,0x21e6,&hi) ||
     (lo|((unsigned)hi<<8))!=0xb9c8u) return false;
  c.sp=0xe6; c.pc=0xb9c9; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
