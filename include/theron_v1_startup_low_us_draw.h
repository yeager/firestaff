#ifndef THERON_V1_STARTUP_LOW_US_DRAW_H
#define THERON_V1_STARTUP_LOW_US_DRAW_H
#include "theron_v1_startup_low_us_bat_loop.h"

/* The two selected size-loop descriptors use different physical banks.
 * The far wrapper's return, saved MPR and adjusted caller remain live. */
static inline bool lusdt_frame(TheronV1SceneColdMappedBus *b,bool first)
{
 static const uint8_t outer[]={0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,
  0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
 if(!b || !b->bound || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
    b->mpr[2]!=0x68 || b->mpr[3]<0x68 || b->mpr[3]>0x87 ||
    b->mpr[6]!=(first?0x6a:0x6c) || b->mpr[7]!=0 ||
    !lub_eq(b,0x4036,0x50) || !lub_word(b,0x21ea,0x4627) ||
    !lub_eq(b,0x21ec,0x6a) ||
    !(first?(lub_word(b,0x21ed,0xdb19u) || lub_word(b,0x21ed,0xdb3cu)):
             lub_word(b,0x21ed,0xdb43u))) return false;
 for(unsigned i=0;i<sizeof outer;i++)
  if(!lub_eq(b,(uint16_t)(0x21ef+i),outer[i])) return false;
 return true;
}
static inline bool lusdt_push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
 if(!lub_w(b,(uint16_t)(0x2100u|c->sp),v)) return false;
 --c->sp; return true;
}
static inline bool lusdt_pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{
 ++c->sp; return lub_r(b,(uint16_t)(0x2100u|c->sp),v);
}
static inline bool lusdt_jsr(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint16_t target)
{
 uint16_t ret=(uint16_t)(c->pc+2u);
 if(!lusdt_push(b,c,(uint8_t)(ret>>8)) || !lusdt_push(b,c,(uint8_t)ret)) return false;
 c->pc=target; return true;
}
static inline bool lusdt_code(TheronV1SceneColdMappedBus *b,uint16_t pc,
    const uint8_t *code,unsigned n)
{
 for(unsigned i=0;i<n;i++) if(!lub_eq(b,(uint16_t)(pc+i),code[i])) return false;
 return true;
}
/* Execute the first target through the latch and MPR5 mapper, stopping
 * after the real JSR $BACD. The second target stops at JSR $4540. */
static inline bool lusdt_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0x5a,0x8d,0xac,0x4a,0x8e,0xad,0x4a,
  0x20,0xc2,0x43,0xa9,0x08,0x20,0x01,0x45,0x68,0x20,0xcd,0xba};
 static const uint8_t latch[]={0xad,0xa1,0x27,0x85,0x07,0x60};
 static const uint8_t mapper[]={0x08,0x48,0x18,0x65,0x00,0x53,0x20,0x68,0x28,0x60};
 static const uint8_t second[]={0x20,0x40,0x45,0x01,0x86,0xbb,0xbd,0x78};
 if(!cpu || !cycles || (cpu->p&0x28u)) return false;
 bool first=cpu->pc!=0xd13fu;
 if(!lusdt_frame(b,first)) return false;
 if(first) {
  if(!lusdt_code(b,0x4a99,code,sizeof code) || !lusdt_code(b,0x43c2,latch,sizeof latch) ||
     !lusdt_code(b,0x4501,mapper,sizeof mapper)) return false;
 } else if(!lusdt_code(b,0xd13f,second,sizeof second)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi,v;
 if(!first) {
  if(c.sp!=0xe9 || !lusdt_jsr(b,&c,0x4540)) return false;
  n=7;
 } else if(c.pc>=0x43c2 && c.pc<=0x43c7) {
  if(c.sp!=0xe6 || !lub_word(b,0x21e7,0x4aa2)) return false;
  switch(c.pc) {
  case 0x43c2: if(!lub_r(b,0x27a1,&c.a)) return false;
   lub_nz(&c,c.a); c.pc+=3; n=5; break;
  case 0x43c5: if(!lub_w(b,0x2007,c.a)) return false;
   c.pc+=2; n=4; break;
  case 0x43c7: if(!lusdt_pop(b,&c,&lo) || !lusdt_pop(b,&c,&hi)) return false;
   c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
  default: return false;
  }
 } else if(c.pc>=0x4501 && c.pc<=0x450a) {
  unsigned d=c.pc-0x4501u;
  uint8_t sp=d==0?0xe6:d==1?0xe5:d<=7?0xe4:d==8?0xe5:0xe6;
  unsigned depth=d==0?1u:d==1?2u:d<=7?3u:d==8?2u:1u;
  if(c.sp!=sp || !lub_word(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth)),0x4aa7)) return false;
  switch(d) {
  case 0: if(!lusdt_push(b,&c,(uint8_t)(c.p|0x10u))) return false; ++c.pc; n=3; break;
  case 1: if(!lusdt_push(b,&c,c.a)) return false; ++c.pc; n=3; break;
  case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 3: {
   if(!lub_r(b,0x2000,&v) || v!=0x68) return false;
   uint8_t old=c.a; unsigned sum=(unsigned)old+v+(c.p&1u); c.a=(uint8_t)sum;
   c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    ((~(old^v)&(old^c.a)&0x80u)?0x40u:0u));
   lub_nz(&c,c.a); c.pc+=2; n=4; break;
  }
  case 5: if(c.a!=0x70 || !theron_v1_scene_cold_bus_set_mpr(b,5,c.a)) return false;
   c.pc+=2; n=5; break;
  case 7: if(!lusdt_pop(b,&c,&c.a)) return false; lub_nz(&c,c.a); ++c.pc; n=4; break;
  case 8: if(!lusdt_pop(b,&c,&c.p)) return false; c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
  case 9: if(!lusdt_pop(b,&c,&lo) || !lusdt_pop(b,&c,&hi)) return false;
   c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
  default: return false;
  }
 } else switch(c.pc) {
 case 0x4a99: if(c.sp!=0xe9 || !lusdt_push(b,&c,c.y)) return false;
  ++c.pc; n=3; break;
 case 0x4a9a: case 0x4a9d:
  if(c.sp!=0xe8 || !lub_w(b,c.pc==0x4a9a?0x4aac:0x4aad,c.pc==0x4a9a?c.y:c.x)) return false;
  c.pc+=3; n=5; break;
 case 0x4aa0: if(c.sp!=0xe8 || !lusdt_jsr(b,&c,0x43c2)) return false; n=7; break;
 case 0x4aa3: if(c.sp!=0xe8) return false; c.a=8; lub_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0x4aa5: if(c.sp!=0xe8 || !lusdt_jsr(b,&c,0x4501)) return false; n=7; break;
 case 0x4aa8: if(c.sp!=0xe8 || !lusdt_pop(b,&c,&c.a)) return false;
  lub_nz(&c,c.a); ++c.pc; n=4; break;
 case 0x4aa9: if(c.sp!=0xe9 || !lusdt_jsr(b,&c,0xbacd)) return false; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
