#ifndef THERON_V1_NATIVE_SCENE_JP_B29F_H
#define THERON_V1_NATIVE_SCENE_JP_B29F_H
#include "theron_v1_scene_cold_mapped_bus.h"
#include "theron_v1_scene_cold_host.h"

/* $B29F is the target of the live $B025 inline scene call. */
typedef enum {
    THERON_JP_B29F_INVALID,
    THERON_JP_B29F_STEP,
    THERON_JP_B29F_CLIP_CALL,
    THERON_JP_B29F_WORK,
    THERON_JP_B29F_WORK_CALL
} TheronV1JpB29fResult;
static inline bool jb29_read(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static inline bool jb29_write(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static inline bool jb29_eq(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ uint8_t x; return jb29_read(b,a,&x) && x==v; }
static inline bool jb29_code(TheronV1SceneColdMappedBus *b,uint16_t a,const uint8_t *p,unsigned n)
{ for(unsigned i=0;i<n;i++) if(!jb29_eq(b,(uint16_t)(a+i),p[i])) return false; return true; }
static inline void jb29_nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v?0u:2u)); }
static inline bool jb29_push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{ if(!jb29_write(b,(uint16_t)(0x2100u|c->sp),v)) return false; --c->sp; return true; }
static inline bool jb29_root(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t frame[]={0x27,0xb0,0x00,0x00,0x29,0x42,0x76,0x40};
 static const uint8_t code[]={0xad,0x10,0x27,0x8d,0x1d,0x27,0xad,0x16,
   0x27,0x8d,0x1e,0x27,0xa5,0x47,0xc9,0x00,0xd0,0x21,0x20,0xdf,0xc1};
 static const uint8_t call[]={0x20,0x9f,0xb2,0xa9,0x07,0x4c,0xa3,0x59};
 return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
  b->mpr[2]==0x68 && b->mpr[3]==0x74 && (b->mpr[4]==0x78 || b->mpr[4]==0x81) &&
  b->mpr[5]==0x70 && b->mpr[6]==0x69 && b->mpr[7]==0 &&
  jb29_code(b,0x21f8,frame,sizeof frame) && jb29_code(b,0xb025,call,sizeof call) &&
  jb29_code(b,0xb29f,code,sizeof code);
}
/* CLIP_CALL leaves the CPU at $C1DF with its JSR frame. WORK leaves
 * it at $B2D2. The caller owns those nested source routines. */
static inline TheronV1JpB29fResult theron_v1_native_scene_jp_b29f_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xf7 || !jb29_root(b))
  return THERON_JP_B29F_INVALID;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
 TheronV1JpB29fResult r=THERON_JP_B29F_STEP;
 switch(c.pc) {
 case 0xb29f: case 0xb2a5:
  if(!jb29_read(b,c.pc==0xb29f?0x2710:0x2716,&c.a)) return THERON_JP_B29F_INVALID;
  jb29_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xb2a2: case 0xb2a8:
  if(!jb29_write(b,c.pc==0xb2a2?0x271d:0x271e,c.a)) return THERON_JP_B29F_INVALID;
  c.pc+=3; n=5; break;
 case 0xb2ab:
  if(!jb29_read(b,0x2047,&c.a)) return THERON_JP_B29F_INVALID;
  jb29_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xb2ad:
  v=0; c.p=(uint8_t)((c.p&~1u)|1u); jb29_nz(&c,(uint8_t)(c.a-v));
  c.pc+=2; n=2; break;
 case 0xb2af:
  if(!(c.p&2u)) { c.pc=0xb2d2; n=4; r=THERON_JP_B29F_WORK; }
  else { c.pc+=2; n=2; } break;
 case 0xb2b1:
  if(!jb29_push(b,&c,0xb2) || !jb29_push(b,&c,0xb3)) return THERON_JP_B29F_INVALID;
  c.pc=0xc1df; n=7; r=THERON_JP_B29F_CLIP_CALL; break;
 default: return THERON_JP_B29F_INVALID;
 }
 *cpu=c; *cycles=n; return r;
}
/* The nonzero $47 branch calls the two source-selected work helpers.
 * Each call returns to this owner before the next instruction. */
static inline TheronV1JpB29fResult theron_v1_native_scene_jp_b29f_work_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0xa2,0x03,0x20,0x24,0xac,0x20,0x88,0xaf,
  0xf0,0x07,0x20,0xdf,0xc1,0xf2,0x69,0x0f,0x82,0x20,0x2d,0xb0};
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xf7 ||
    !jb29_root(b) || !jb29_code(b,0xb2d2,code,sizeof code)) return THERON_JP_B29F_INVALID;
 TheronV1ColdCpu c=*cpu; unsigned n; TheronV1JpB29fResult r=THERON_JP_B29F_STEP;
 switch(c.pc) {
 case 0xb2d2: c.x=3; jb29_nz(&c,c.x); c.pc+=2; n=2; break;
 case 0xb2d4: case 0xb2d7: case 0xb2dc: case 0xb2e3: {
  uint16_t ret=(uint16_t)(c.pc+2u);
  uint16_t target=c.pc==0xb2d4?0xac24u:c.pc==0xb2d7?0xaf88u:
      c.pc==0xb2dc?0xc1dfu:0xb02du;
  if(!jb29_push(b,&c,(uint8_t)(ret>>8)) || !jb29_push(b,&c,(uint8_t)ret))
   return THERON_JP_B29F_INVALID;
  c.pc=target; n=7; r=THERON_JP_B29F_WORK_CALL; break;
 }
 case 0xb2da:
  if(c.p&2u) { c.pc=0xb2e3; n=4; } else { c.pc=0xb2dc; n=2; } break;
 default: return THERON_JP_B29F_INVALID;
 }
 *cpu=c; *cycles=n; return r;
}
/* After the target's RTS, $B028 tail-calls $59A3. The latter
 * restores the saved $01/$02 and jumps through the newly formed $03/$04.
 * It consumes the two saved bytes, so it is a separate frame owner. */
static inline bool theron_v1_native_scene_jp_b028_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t outer[]={0x29,0x42,0x76,0x40};
 static const uint8_t tail[]={0x18,0x65,0x01,0x85,0x03,0x90,0x02,0xe6,
  0x02,0xa5,0x02,0x85,0x04,0x68,0x85,0x01,0x68,0x85,0x02,0x6c,0x03,0x20};
 static const uint8_t call[]={0x20,0x9f,0xb2,0xa9,0x07,0x4c,0xa3,0x59};
 if(!b || !cpu || !cycles || (cpu->p&0x28u) || !b->bound ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[3]<0x68 || b->mpr[3]>0x87 || b->mpr[4]<0x68 || b->mpr[4]>0x87 || b->mpr[5]!=0x70 ||
    b->mpr[6]!=0x69 || b->mpr[7]!=0 ||
    !jb29_code(b,0x21fc,outer,sizeof outer) ||
    !(jb29_code(b,0xb025,call,sizeof call) ||
      (b->mpr[4]==0x7a && b->mpr[3]==0x74 &&
       jb29_code(b,0xb025,(const uint8_t[]){0x20,0xce,0xb7,0xa9,0x07,0x4c,0xa3,0x59},8) &&
       jb29_code(b,0x21f8,(const uint8_t[]){0x27,0xb0,0,0,0x29,0x42,0x76,0x40},8)) ||
      (b->mpr[3]==0x79 && b->mpr[4]==0x7a &&
       jb29_code(b,0xb025,(const uint8_t[]){0x20,0x75,0xb7,0xa9,0x07,0x4c,0xa3,0x59},8) &&
       jb29_code(b,0x21f8,(const uint8_t[]){0x27,0xb0,0,0,0x29,0x42,0x76,0x40},8)) ||
      (jb29_code(b,0xb025,(const uint8_t[]){0x20,0x68,0xb3,0xa9,7,0x4c,0xa3,0x59},8) &&
       jb29_code(b,0xb368,(const uint8_t[]){0xad,0x13,0x27,0x8d,0x1d,0x27},6) &&
       jb29_code(b,0x21f6,(const uint8_t[]){0x91,0xb3,0x27,0xb0,0,0,0x29,0x42,0x76,0x40},10)) ||
      (b->mpr[3]==0x74 && b->mpr[4]==0x7b &&
       jb29_code(b,0xb025,(const uint8_t[]){0x20,0xce,0xb5,0xa9,7,0x4c,0xa3,0x59},8) &&
       jb29_code(b,0xa230,(const uint8_t[]){0x20,0xe8,0xaf,0x82,0xa0,1,1,0xce,0xb5},9) &&
       jb29_code(b,0xb624,(const uint8_t[]){0x20,0x75,0xb0,0xd0,7,0x20,0x88,0xc1,
         0xe0,0x6d,0x11,0x82,0x60},13) &&
       jb29_code(b,0x21f8,(const uint8_t[]){0x27,0xb0,0,0,0x29,0x42,0x76,0x40},8)) ||
      (b->mpr[4]==0x7b &&
       jb29_code(b,0xb025,(const uint8_t[]){0x20,0x01,0xb5,0xa9,7,0x4c,0xa3,0x59},8) &&
       jb29_code(b,0xb501,(const uint8_t[]){0xad,0x0f,0x27,0x8d,0x1d,0x27,0xad,0x15,0x27,
        0x8d,0x1e,0x27,0xa5,0x47,0xc9,0,0xd0,0x12,0x20,0xdf,0xc1},21) &&
       jb29_code(b,0xa227,(const uint8_t[]){0x20,0xe8,0xaf,0x4a,0xa0,1,0xff,1,0xb5},9)) ||
      (b->mpr[3]==0x7a && b->mpr[4]==0x7b &&
       jb29_code(b,0xb025,(const uint8_t[]){0x20,0x31,0xb4,0xa9,0x07,0x4c,0xa3,0x59},8) &&
       jb29_code(b,0xb431,(const uint8_t[]){0xa5,0x47,0xc9,0x00,0xd0,0x17,0x20,0xdf,0xc1,0x7e,0x75,0x12,0x81},13)) ||
      (b->mpr[3]==0x74 && b->mpr[4]==0x7b &&
       jb29_code(b,0xb025,(const uint8_t[]){0x20,0x9b,0xb6,0xa9,7,0x4c,0xa3,0x59},8) &&
       jb29_code(b,0xa239,(const uint8_t[]){0x20,0xe8,0xaf,0x94,0xa0,1,0,0x9b,0xb6},9) &&
       jb29_code(b,0xb6f0,(const uint8_t[]){0x20,0x75,0xb0,0xd0,7,0x20,0x88,0xc1,
        0x0a,0x75,0x11,0x82,0x60},13) &&
       jb29_code(b,0x21f8,(const uint8_t[]){0x27,0xb0,0,0,0x29,0x42,0x76,0x40},8)) ||
      (((b->mpr[3]==0x74 && b->mpr[4]==0x81) ||
        (b->mpr[3]==0x79 && b->mpr[4]==0x7a)) && jb29_code(b,0xb025,
       (const uint8_t[]){0x20,0x9b,0xb6,0xa9,0x07,0x4c,0xa3,0x59},8) &&
       jb29_code(b,0x21f8,(const uint8_t[]){0x27,0xb0,0,0,0x29,0x42,0x76,0x40},8))) ||
    !jb29_code(b,0x59a3,tail,sizeof tail)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 if(c.pc==0xb028 || c.pc==0xb02a) {
  if(c.sp!=0xf9 || !jb29_eq(b,0x21fa,0) || !jb29_eq(b,0x21fb,0)) return false;
  if(b->mpr[4]==0x7b && jb29_code(b,0xb025,(const uint8_t[]){0x20,0xce,0xb5},3) &&
     !jb29_code(b,0x2001,(const uint8_t[]){0x32,0xa2},2)) return false;
  if(b->mpr[3]==0x74 && b->mpr[4]==0x7b &&
     jb29_code(b,0xb025,(const uint8_t[]){0x20,0x9b,0xb6},3) &&
     !jb29_code(b,0x2001,(const uint8_t[]){0x3b,0xa2},2)) return false;
  if(b->mpr[4]==0x7b && jb29_code(b,0xb025,(const uint8_t[]){0x20,1,0xb5},3) &&
     !jb29_code(b,0x2001,(const uint8_t[]){0x29,0xa2},2)) return false;
  if(b->mpr[3]==0x7a && b->mpr[4]==0x7b &&
     jb29_code(b,0xb025,(const uint8_t[]){0x20,0x31,0xb4},3) &&
     (!jb29_eq(b,0x2001,0x20) || !jb29_eq(b,0x2002,0xa2) ||
      !jb29_eq(b,0x2003,0x3e) || !jb29_eq(b,0x2004,0xb4))) return false;
  if(c.pc==0xb028) { c.a=7; jb29_nz(&c,c.a); c.pc+=2; n=2; }
  else { c.pc=0x59a3; n=4; }
 } else {
  unsigned d=(uint16_t)(c.pc-0x59a3u);
  if(d>19u || c.sp!=(d<=13u?0xf9u:d<=16u?0xfau:0xfbu)) return false;
  switch(d) {
  case 0: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 1: {
   if(!jb29_read(b,0x2001,&v)) return false;
   unsigned sum=(unsigned)c.a+v+(c.p&1u); uint8_t a=c.a; c.a=(uint8_t)sum;
   c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    ((~(a^v)&(a^c.a)&0x80u)?0x40u:0u)); jb29_nz(&c,c.a);
   c.pc+=2; n=4; break;
  }
  case 3: case 11: case 14: case 17:
   if(!jb29_write(b,d==3?0x2003:d==11?0x2004:d==14?0x2001:0x2002,c.a))
    return false;
   c.pc+=2; n=4; break;
  case 5: c.pc+=(c.p&1u)?2u:4u; n=(c.p&1u)?2u:4u; break;
  case 7:
   if(!jb29_read(b,0x2002,&v)) return false;
   ++v; if(!jb29_write(b,0x2002,v)) return false;
   jb29_nz(&c,v); c.pc+=2; n=6; break;
  case 9:
   if(!jb29_read(b,0x2002,&c.a)) return false;
   jb29_nz(&c,c.a); c.pc+=2; n=4; break;
  case 13: case 16:
   ++c.sp; if(!jb29_read(b,(uint16_t)(0x2100u|c.sp),&c.a)) return false;
   jb29_nz(&c,c.a); ++c.pc; n=4; break;
  case 19:
   if(!jb29_read(b,0x2003,&lo) || !jb29_read(b,0x2004,&hi)) return false;
   c.pc=(uint16_t)(lo|((unsigned)hi<<8)); n=7; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}
/* The inline extent returned by $C1DF selects $B2BB. The two
 * $ADB1 calls and the optional $A61D call keep the $B027 caller live. */
static inline bool jb29_post_root(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t frame[]={0x27,0xb0,0x00,0x00,0x29,0x42,0x76,0x40};
 static const uint8_t code[]={0xa5,0x4e,0xa2,0x05,0x20,0xb1,0xad,
  0xa5,0x4f,0xa2,0x07,0x20,0xb1,0xad,0xf0,0x06,0x20,0x1d,0xa6,
  0x00,0x00,0x04,0x60};
 return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
  b->mpr[2]==0x68 && b->mpr[3]>=0x68 && b->mpr[3]<=0x87 &&
  b->mpr[4]>=0x68 && b->mpr[4]<=0x87 && b->mpr[5]==0x70 &&
  b->mpr[6]==0x69 && b->mpr[7]==0 && jb29_code(b,0x21f8,frame,sizeof frame) &&
  jb29_code(b,0xb2bb,code,sizeof code);
}
static inline TheronV1JpB29fResult theron_v1_native_scene_jp_b29f_post_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xf7 || !jb29_post_root(b))
  return THERON_JP_B29F_INVALID;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi;
 TheronV1JpB29fResult r=THERON_JP_B29F_STEP;
 switch(c.pc) {
 case 0xb2bb: case 0xb2c2:
  if(!jb29_read(b,c.pc==0xb2bb?0x204e:0x204f,&c.a)) return THERON_JP_B29F_INVALID;
  jb29_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xb2bd: case 0xb2c4:
  c.x=c.pc==0xb2bd?5:7; jb29_nz(&c,c.x); c.pc+=2; n=2; break;
 case 0xb2bf: case 0xb2c6: case 0xb2cb: {
  uint16_t ret=(uint16_t)(c.pc+2u), target=c.pc==0xb2cb?0xa61du:0xadb1u;
  if(!jb29_push(b,&c,(uint8_t)(ret>>8)) || !jb29_push(b,&c,(uint8_t)ret))
   return THERON_JP_B29F_INVALID;
  c.pc=target; n=7; r=THERON_JP_B29F_WORK_CALL; break;
 }
 case 0xb2c9:
  if(c.p&2u) { c.pc=0xb2d1; n=4; } else { c.pc+=2; n=2; } break;
 case 0xb2d1:
  ++c.sp; if(!jb29_read(b,(uint16_t)(0x2100u|c.sp),&lo)) return THERON_JP_B29F_INVALID;
  ++c.sp; if(!jb29_read(b,(uint16_t)(0x2100u|c.sp),&hi) || lo!=0x27 || hi!=0xb0)
   return THERON_JP_B29F_INVALID;
  c.pc=(uint16_t)(((unsigned)hi<<8|lo)+1u); n=7; break;
 default: return THERON_JP_B29F_INVALID;
 }
 *cpu=c; *cycles=n; return r;
}
#endif
