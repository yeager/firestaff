#ifndef THERON_V1_STARTUP_LOW_US_RENDERER_H
#define THERON_V1_STARTUP_LOW_US_RENDERER_H
#include "theron_v1_startup_low_us_glyph.h"

/* The low-US glyph wrapper has the selected $DAB5 frame, rather than the
 * ground renderer's frame. Its mapper saves P/A and changes MPR5 only. */
static inline bool theron_v1_startup_low_us_renderer_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t outer[]={0x7d,0x45,0x6f,0xce,0x7d,0x45,
  0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
 static const uint8_t wrapper[]={0x20,0x83,0x59,0x43,0x20,0x48,0xa9,0x09,
  0x20,0x01,0x45,0x43,0x10,0x48,0xad,0x73,0x28,0x48,0xa5,0x9f,0x48,0x20,0x0a,0xa3};
 static const uint8_t mapper[]={0x08,0x48,0x18,0x65,0x00,0x53,0x20,0x68,0x28,0x60};
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[3]!=0x6f || b->mpr[6]!=0x6a || b->mpr[7]!=0 ||
    !lus_eq(b,0x4036,0x50)) return false;
 for(unsigned i=0;i<sizeof outer;i++) if(!lus_eq(b,(uint16_t)(0x21efu+i),outer[i])) return false;
 for(unsigned i=0;i<sizeof wrapper;i++) if(!lus_eq(b,(uint16_t)(0x5e60u+i),wrapper[i])) return false;
 for(unsigned i=0;i<sizeof mapper;i++) if(!lus_eq(b,(uint16_t)(0x4501u+i),mapper[i])) return false;
 uint16_t pc=cpu->pc;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 if(pc>=0x4501u && pc<=0x450au) {
  unsigned d=pc-0x4501u;
  uint8_t sp=d==0?0xe9u:d==1?0xe8u:d<=7?0xe7u: d==8?0xe8u:0xe9u;
  if(c.sp!=sp || !lus_eq(b,0x21ea,0x6a) || !lus_eq(b,0x21eb,0x5e) ||
     (!lus_eq(b,0x2001,0xb5) && !lus_eq(b,0x2001,0xbc)) ||
     !lus_eq(b,0x2002,0xda) ||
     !lus_eq(b,0x2003,0x63) || !lus_eq(b,0x2004,0x5e) ||
     b->mpr[5]!=(d>=7?0x71u:0x70u)) return false;
  switch(d) {
  case 0: if(!lus_push(b,&c,(uint8_t)(c.p|0x10u))) return false; ++c.pc; n=3; break;
  case 1: if(!lus_push(b,&c,c.a)) return false; ++c.pc; n=3; break;
  case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 3: {
   if(!lus_r(b,0x2000,&v) || v!=0x68u) return false;
   uint8_t old=c.a; unsigned sum=old+v+(c.p&1u); c.a=(uint8_t)sum;
   c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    ((~(old^v)&(old^c.a)&0x80u)?0x40u:0u)); lus_nz(&c,c.a); c.pc+=2; n=4; break;
  }
  case 5: if(c.a!=0x71u || !theron_v1_scene_cold_bus_set_mpr(b,5,c.a)) return false;
   c.pc+=2; n=5; break;
  case 7: if(!lus_pop(b,&c,&c.a)) return false; lus_nz(&c,c.a); ++c.pc; n=4; break;
  case 8: if(!lus_pop(b,&c,&c.p)) return false; c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
  case 9:
   if(!lus_pop(b,&c,&lo) || !lus_pop(b,&c,&hi) ||
      (lo|((unsigned)hi<<8))!=0x5e6au) return false;
   c.pc=0x5e6bu; n=7; break;
  default: return false;
  }
 } else if(pc>=0x5e63u && pc<=0x5e75u) {
  unsigned d=pc-0x5e60u;
  uint8_t sp=d<=5?0xecu:d<=8?0xebu:d<=13?0xebu:d<=17?0xeau:d<=20?0xe9u:0xe8u;
  if(c.sp!=sp || b->mpr[5]!=(d<=8?0x70u:0x71u) ||
     (!lus_eq(b,0x2001,0xb5) && !lus_eq(b,0x2001,0xbc)) ||
     !lus_eq(b,0x2002,0xda) ||
     !lus_eq(b,0x2003,0x63) || !lus_eq(b,0x2004,0x5e)) return false;
  switch(d) {
  case 3: c.a=b->mpr[5]; c.pc+=2; n=4; break;
  case 5: case 13: case 17: case 20:
   if(!lus_push(b,&c,c.a)) return false;
   ++c.pc; n=3; break;
  case 6: c.a=9; lus_nz(&c,c.a); c.pc+=2; n=2; break;
  case 8:
   if(!lus_push(b,&c,0x5e) || !lus_push(b,&c,0x6a)) return false;
   c.pc=0x4501; n=7; break;
  case 11: c.a=b->mpr[4]; c.pc+=2; n=4; break;
  case 14: case 18:
   if(!lus_r(b,d==14?0x2873:0x209f,&c.a)) return false;
   lus_nz(&c,c.a); c.pc+=d==14?3u:2u; n=d==14?5u:4u; break;
  case 21:
   if(!lus_push(b,&c,0x5e) || !lus_push(b,&c,0x77)) return false;
   c.pc=0xa30a; n=7; break;
  default: return false;
  }
 } else return false;
 *cpu=c; *cycles=n; return true;
}
#endif
