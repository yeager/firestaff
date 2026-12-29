#ifndef THERON_V1_NATIVE_SCENE_JP_BSCAN_H
#define THERON_V1_NATIVE_SCENE_JP_BSCAN_H
#include "theron_v1_native_scene_jp_b775.h"
/* The inline list following $B781 is scanned by $B02D. $5981 saves
 * the prior descriptor pointer on the stack before entering $B030. */
static const uint8_t jbscan_code[]={0x20,0x81,0x59,0x9c,0x1c,0x27,0xa0,0x01,0xb1,0x01,0xc9,0xff,0xf0,0x35,0x29,0xe0,0xc9,0xe0,0xd0,0x08,0xb1,0x01,0xc5,0x47,0xf0,0x15,0x80,0x04,0xc5,0x47,0xf0,0x05,0xc8,0xc8,0xc8,0x80,0xe3,0xb1,0x01,0x29,0x1f,0xf0,0x04,0x25,0x48,0xf0,0xf1,0xc8,0xb1,0x01,0x8d,0x6b,0xb0,0xc8,0xb1,0x01,0x8d,0x6c,0xb0,0xc8,0x5a,0x20,0x00,0x00,0x7a,0x80,0xc5,0x98,0x1a,0x4c,0xa3,0x59};
static inline bool jbscan_frame(TheronV1SceneColdMappedBus *b)
{
 return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
  b->mpr[2]==0x68 && (((b->mpr[3]==0x74 || b->mpr[3]==0x79) && b->mpr[4]==0x7a) ||
   (b->mpr[3]==0x78 && b->mpr[4]==0x79)) &&
  b->mpr[5]==0x70 && b->mpr[6]==0x69 && b->mpr[7]==0 &&
  ((jb29_code(b,0x21f6,(const uint8_t[]){0x44,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40},10) &&
    jb29_code(b,0x2001,(const uint8_t[]){0x83,0xb7},2) &&
    jb29_code(b,0xb783,(const uint8_t[]){0xb0,0x00,0xa9,0xb7,0xf2,0xb4,0xb7,
      0x44,0xbc,0xb7,0x40,0xc6,0xb7,0xff},14)) ||
   (jb29_code(b,0x21f6,(const uint8_t[]){0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40},10) &&
    jb29_code(b,0x2001,(const uint8_t[]){0xdc,0xb7},2) &&
    jb29_code(b,0xb7dc,(const uint8_t[]){0xb0,0x00,0x02,0xb8,0xf2,0x0d,0xb8,
      0x44,0x15,0xb8,0x40,0x1f,0xb8,0xff},14)));
}
static inline bool jbscan_byte(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{
 if(a<0xb02du || (unsigned)(a-0xb02du)>=sizeof jbscan_code ||
    !jb29_read(b,a,v)) return false;
 return a==0xb06bu || a==0xb06cu || *v==jbscan_code[a-0xb02du];
}
static inline bool jbscan_return_frame(TheronV1SceneColdMappedBus *b)
{
 return jbscan_frame(b) &&
  jb29_code(b,0x21f3,(const uint8_t[]){0x6c,0xb0,0x04,0x44,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40},13) &&
  jb29_code(b,0xb7a9,(const uint8_t[]){0x20,0xdf,0xc1,0x02,0x61,0x11,0,0xc8,0x7a,0x10,0x60},11) &&
  jb29_code(b,0xb814,(const uint8_t[]){0x60},1);
}
static inline bool jbscan2_return_frame(TheronV1SceneColdMappedBus *b)
{
 return jbscan_frame(b) && b->mpr[3]==0x78 && b->mpr[4]==0x79 &&
  jb29_code(b,0x21f3,(const uint8_t[]){0x6c,0xb0,0x04,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40},13) &&
  jb29_code(b,0xb802,(const uint8_t[]){0x20,0xdf,0xc1,0xc8,0x7a,0x10,0x00,0x02,0x61,0x11,0x60},11);
}
static inline bool jbscan_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u)) return false;
 if(cpu->pc==0xb7a9u) {
  if(cpu->sp!=0xf2u || !jbscan_return_frame(b)) return false;
  TheronV1ColdCpu c=*cpu;
  if(!jb29_push(b,&c,0xb7) || !jb29_push(b,&c,0xab)) return false;
  c.pc=0xc1df; *cpu=c; *cycles=7; return true;
 }
 if(cpu->pc==0xb80cu) {
  if(cpu->sp!=0xf2u || !jbscan2_return_frame(b) ||
   !jb29_code(b,0x21f0,(const uint8_t[]){0xc1,0xdc,0xb7},3)) return false;
  TheronV1ColdCpu c=*cpu; uint8_t lo,hi;
  if(!jb69_pop(b,&c,&lo) || !jb69_pop(b,&c,&hi) || lo!=0x6c || hi!=0xb0) return false;
  c.pc=0xb06d; *cpu=c; *cycles=7; return true;
 }
 if(cpu->pc==0xb7b3u) {
  if(cpu->sp!=0xf2u || !jbscan_return_frame(b) ||
   !jb29_code(b,0x21f0,(const uint8_t[]){0xc1,0x83,0xb7},3)) return false;
  TheronV1ColdCpu c=*cpu; uint8_t lo,hi;
  if(!jb69_pop(b,&c,&lo) || !jb69_pop(b,&c,&hi) || lo!=0x6c || hi!=0xb0) return false;
  c.pc=0xb06d; *cpu=c; *cycles=7; return true;
 }
 if(cpu->pc==0xb7b0u || cpu->pc==0xb7b1u || cpu->pc==0xb7b2u || cpu->pc==0xb814u) {
  if(!jbscan_return_frame(b)) return false;
  TheronV1ColdCpu c=*cpu;
  if(c.pc==0xb7b0u && c.sp==0xf2u) { ++c.y; jb29_nz(&c,c.y); ++c.pc; *cycles=2; }
  else if(c.pc==0xb7b1u && c.sp==0xf2u) {
   if(!jb69_pop(b,&c,&c.y)) return false;
   jb29_nz(&c,c.y); ++c.pc; *cycles=4;
  } else if(c.pc==0xb7b2u && c.sp==0xf3u && !(c.p&0x80u)) {
   c.pc=0xb814; *cycles=4;
  } else if(c.pc==0xb814u && c.sp==0xf3u) {
   uint8_t lo,hi;
   if(!jb69_pop(b,&c,&lo) || !jb69_pop(b,&c,&hi) || lo!=0x6c || hi!=0xb0) return false;
   c.pc=0xb06d; *cycles=7;
  } else return false;
  *cpu=c; return true;
 }
 if(cpu->pc==0xb802u) {
  if(cpu->sp!=0xf2u || !jbscan_frame(b) ||
   !jb29_code(b,0xb802,(const uint8_t[]){0x20,0xdf,0xc1,0xc8,0x7a,0x10,0x00},7) ||
   !jb29_code(b,0x21f3,(const uint8_t[]){0x6c,0xb0,0x04,0x4d,0xa2,0x27,0xb0},7)) return false;
  TheronV1ColdCpu c=*cpu;
  if(!jb29_push(b,&c,0xb8) || !jb29_push(b,&c,0x04)) return false;
  c.pc=0xc1df; *cpu=c; *cycles=7; return true;
 }
 if(cpu->pc==0xb02du) {
  if(!b || !b->bound || b->mpr[2]!=0x68 || (b->mpr[3]!=0x74 && b->mpr[3]!=0x79) ||
   b->mpr[4]!=0x7a || b->mpr[5]!=0x70 || b->mpr[6]!=0x69 ||
   !((jb29_code(b,0x21f6,(const uint8_t[]){0x83,0xb7,0x27,0xb0,0,0,0x29,0x42,0x76,0x40},10) &&
      jb29_code(b,0x2001,(const uint8_t[]){0x44,0xa2},2)) ||
     (jb29_code(b,0x21f6,(const uint8_t[]){0xdc,0xb7,0x27,0xb0,0,0,0x29,0x42,0x76,0x40},10) &&
      jb29_code(b,0x2001,(const uint8_t[]){0x4d,0xa2},2)))) return false;
 } else if(!jbscan_frame(b)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t op,l,h,v;
 if(c.pc==0xb02du) {
  if(c.sp!=0xf5u || !jb29_code(b,0xb02d,(const uint8_t[]){0x20,0x81,0x59},3) ||
   !jb29_push(b,&c,0xb0) || !jb29_push(b,&c,0x2f)) return false;
  c.pc=0x5981; n=7;
 } else {
  if(c.sp!=0xf5u && c.sp!=0xf4u && c.sp!=0xf2u) return false;
#define F(x) do { if(!jbscan_byte(b,c.pc,&(x))) return false; ++c.pc; } while(0)
#define BR(t) do { F(l); bool take=(t); if(take) c.pc=(uint16_t)(c.pc+(int8_t)l); n=take?4:2; } while(0)
  F(op);
  switch(op) {
  case 0x9c: F(l); F(h); if(!jb29_write(b,l|((unsigned)h<<8),0)) return false;
   n=5; break;
  case 0xa0: F(c.y); jb29_nz(&c,c.y); n=2; break;
  case 0xb1: {
   F(l); uint8_t lo,hi;
   if(!jb29_read(b,0x2000u|l,&lo) || !jb29_read(b,0x2000u|(uint8_t)(l+1u),&hi) ||
    !jb29_read(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
   jb29_nz(&c,c.a); n=7; break;
  }
  case 0xc9: F(l); c.p=(uint8_t)((c.p&~1u)|(c.a>=l)); jb29_nz(&c,(uint8_t)(c.a-l)); n=2; break;
  case 0x29: F(l); c.a&=l; jb29_nz(&c,c.a); n=2; break;
  case 0xc5: case 0x25:
   F(l); if(!jb29_read(b,0x2000u|l,&v)) return false;
   if(op==0xc5) { c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); jb29_nz(&c,(uint8_t)(c.a-v)); }
   else { c.a&=v; jb29_nz(&c,c.a); } n=4; break;
  case 0xf0: BR(c.p&2u); break;
  case 0xd0: BR(!(c.p&2u)); break;
  case 0x80: BR(true); break;
  case 0xc8: ++c.y; jb29_nz(&c,c.y); n=2; break;
  case 0x8d: F(l); F(h);
   if(!jb29_write(b,l|((unsigned)h<<8),c.a)) return false;
   n=5; break;
  case 0x5a: if(!jb29_push(b,&c,c.y)) return false; ++n; n=3; break;
  case 0x7a: if(!jb69_pop(b,&c,&c.y)) return false; jb29_nz(&c,c.y); n=4; break;
  case 0x20:
   F(l); F(h);
   if(!((l==0xa9u && h==0xb7u) || (l==0x02u && h==0xb8u)) || c.pc!=0xb06du ||
    !jb29_push(b,&c,0xb0) || !jb29_push(b,&c,0x6c)) return false;
   c.pc=(uint16_t)(l|((unsigned)h<<8)); n=7; break;
  case 0x4c:
   F(l); F(h); if(l!=0xa3 || h!=0x59) return false;
   c.pc=0x59a3; n=4; break;
  case 0x98: c.a=c.y; jb29_nz(&c,c.a); n=2; break;
  case 0x1a: ++c.a; jb29_nz(&c,c.a); n=2; break;
  default: return false;
  }
#undef F
#undef BR
 }
 *cpu=c; *cycles=n; return true;
}

/* $B072 tail calls the common $59A3 pointer restore with the saved
 * $A244 descriptor one frame below the row caller. */
static inline bool jbscan_tail_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t tail[]={0x18,0x65,0x01,0x85,0x03,0x90,0x02,0xe6,0x02,
  0xa5,0x02,0x85,0x04,0x68,0x85,0x01,0x68,0x85,0x02,0x6c,0x03,0x20};
 if(!b || !cpu || !cycles || (cpu->p&0x28u) || b->mpr[2]!=0x68 ||
    !((b->mpr[3]==0x79 && b->mpr[4]==0x7a) ||
      (b->mpr[3]==0x78 && b->mpr[4]==0x79)) || b->mpr[5]!=0x70 || b->mpr[6]!=0x69 ||
    !jb29_code(b,0x59a3,tail,sizeof tail) ||
    !jb29_code(b,0x21f8,(const uint8_t[]){0x27,0xb0,0,0,0x29,0x42,0x76,0x40},8))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 unsigned d=(uint16_t)(c.pc-0x59a3u);
 if(d>19u || c.sp!=(d<=13u?0xf5u:d<=16u?0xf6u:0xf7u)) return false;
 switch(d) {
 case 0: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 1: {
  if(!jb29_read(b,0x2001,&v)) return false;
  unsigned sum=(unsigned)c.a+v+(c.p&1u); uint8_t a=c.a; c.a=(uint8_t)sum;
  c.p=(uint8_t)((c.p&~0x41u)|(sum>255u)|
   ((~(a^v)&(a^c.a)&0x80u)?0x40u:0u)); jb29_nz(&c,c.a); c.pc+=2; n=4; break;
 }
 case 3: case 11: case 14: case 17:
  if(!jb29_write(b,d==3?0x2003:d==11?0x2004:d==14?0x2001:0x2002,c.a)) return false;
  c.pc+=2; n=4; break;
 case 5: c.pc+=(c.p&1u)?2u:4u; n=(c.p&1u)?2u:4u; break;
 case 7:
  if(!jb29_read(b,0x2002,&v)) return false;
  ++v; if(!jb29_write(b,0x2002,v)) return false;
  jb29_nz(&c,v); c.pc+=2; n=6; break;
 case 9: if(!jb29_read(b,0x2002,&c.a)) return false;
  jb29_nz(&c,c.a); c.pc+=2; n=4; break;
 case 13: case 16:
  if(!jb69_pop(b,&c,&c.a)) return false;
  jb29_nz(&c,c.a); ++c.pc; n=4; break;
 case 19:
  if(!jb29_read(b,0x2003,&lo) || !jb29_read(b,0x2004,&hi)) return false;
  c.pc=(uint16_t)(lo|((unsigned)hi<<8)); n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
