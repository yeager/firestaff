#ifndef THERON_V1_STARTUP_LOW_US_WAIT_BACD_H
#define THERON_V1_STARTUP_LOW_US_WAIT_BACD_H
#include "theron_v1_startup_low_us_wait_nested.h"

/* US $BACD is a bitmap descriptor reader, not the JP horizontal BSR.
 * Its inline trampoline consumes the $4AAB frame, leaving the far frame. */
static inline bool lub_wait_bacd_frame(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 static const uint8_t outer[]={0x27,0x46,0x6a,0x19,0xdb,0x7d,0x45,
  0x6f,0xce,0x7d,0x45,0x7d,0x45,0x27,0x46,0x69,
  0x07,0x42,0x3f,0x40};
 static const uint8_t code[]={0x73,0xa7,0x20,0x09,0x2f,0x15,0x00,
  0x85,0xb7,0x20,0x83,0x59};
 if(!b || !b->bound || !c || (c->p&0x28u) || b->mpr[0]!=0xff ||
    b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 || b->mpr[3]<0x68 ||
    b->mpr[3]>0x87 || b->mpr[5]!=0x70 || b->mpr[6]!=0x6a ||
    b->mpr[7]!=0 || !lub_eq(b,0x4036,0x50)) return false;
 if(!lub_wait_outer_frame(b,outer,sizeof outer)) return false;
 for(unsigned i=0;i<sizeof code;i++)
  if(!lub_eq(b,(uint16_t)(0xbacd+i),code[i])) return false;
 return true;
}
static inline bool lub_wait_bacd_tii(TheronV1NativeLoadedTia *t,
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 if(!t || t->active || (ratio!=3 && ratio!=12) ||
    !lub_wait_bacd_frame(b,c) || c->pc!=0xbacd || c->sp!=0xe7 ||
    !lub_word(b,0x21e8,0x4aab)) return false;
 *t=(TheronV1NativeLoadedTia){.src=0x20a7,.dst=0x2f09,.mode=3,
  .len=21,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
static inline bool lub_wait_bacd_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cycles || !lub_wait_bacd_frame(b,cpu) || cpu->sp!=0xe7 ||
    !lub_word(b,0x21e8,0x4aab)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 if(c.pc==0xbad4) {
  if(!lub_w(b,0x20b7,c.a)) return false;
  c.pc+=2; n=4;
 } else if(c.pc==0xbad6) {
  if(!lusdt_jsr(b,&c,0x5983)) return false;
  n=7;
 } else return false;
 *cpu=c; *cycles=n; return true;
}
static inline bool lub_wait_bacd_helper(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0xfa,0x7a,0xe8,0xd0,0x01,0xc8,0x86,0x03,
  0x84,0x04,0xa6,0x01,0xa4,0x02,0x68,0x85,0x01,0x68,0x85,0x02,
  0x5a,0xda,0xa0,0x01,0xb1,0x01,0xaa,0xc8,0xb1,0x01,0xa8,0x6c,0x03,0x20};
 static const uint8_t outer[]={0x27,0x46,0x6a,0x19,0xdb,0x7d,0x45,
  0x6f,0xce,0x7d,0x45,0x7d,0x45,0x27,0x46,0x69,
  0x07,0x42,0x3f,0x40};
 if(!lub_wait_bacd_frame(b,cpu) || !cycles || !lub_wait_bitmap_helper_owns(cpu->pc) ||
    (cpu->p&0x28u) || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
    b->mpr[2]!=0x68 || b->mpr[3]<0x68 || b->mpr[3]>0x87 ||
    b->mpr[5]!=0x70 || b->mpr[6]!=0x6a || b->mpr[7]!=0 ||
    !lub_eq(b,0x4036,0x50)) return false;
 unsigned off=cpu->pc-0x5983u;
 uint8_t sp=off==0 ? 0xe5 : off==1 ? 0xe6 : off<=14 ? 0xe7 :
    off<=17 ? 0xe8 : off<=20 ? 0xe9 : off==21 ? 0xe8 : 0xe7;
 if(cpu->sp!=sp || (off<=14 && !lub_word(b,0x21e6,0xbad8)) ||
    (off<=20 && !lub_word(b,0x21e8,0x4aab)) ||
    (off>=10 && (!lub_eq(b,0x2003,0xd9) || !lub_eq(b,0x2004,0xba))) ||
    (off>=22 && (!lub_eq(b,0x2001,0xab) || !lub_eq(b,0x2002,0x4a))))
  return false;
 if(!lub_wait_outer_frame(b,outer,sizeof outer)) return false;
 for(unsigned i=0;i<sizeof code;i++)
  if(!lub_eq(b,(uint16_t)(0x5983u+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t lo,hi;
 switch(off) {
 case 0: if(!lusdt_pop(b,&c,&c.x)) return false; lub_nz(&c,c.x); ++c.pc; n=4; break;
 case 1: if(!lusdt_pop(b,&c,&c.y)) return false; lub_nz(&c,c.y); ++c.pc; n=4; break;
 case 2: ++c.x; lub_nz(&c,c.x); ++c.pc; n=2; break;
 case 3: c.pc+=(c.p&2u)?2u:3u; n=(c.p&2u)?2:4; break;
 case 5: ++c.y; lub_nz(&c,c.y); ++c.pc; n=2; break;
 case 6: if(!lub_w(b,0x2003,c.x)) return false; c.pc+=2; n=4; break;
 case 8: if(!lub_w(b,0x2004,c.y)) return false; c.pc+=2; n=4; break;
 case 10: if(!lub_r(b,0x2001,&c.x)) return false; lub_nz(&c,c.x); c.pc+=2; n=4; break;
 case 12: if(!lub_r(b,0x2002,&c.y)) return false; lub_nz(&c,c.y); c.pc+=2; n=4; break;
 case 14: case 17: if(!lusdt_pop(b,&c,&c.a)) return false;
  lub_nz(&c,c.a); ++c.pc; n=4; break;
 case 15: if(!lub_w(b,0x2001,c.a)) return false; c.pc+=2; n=4; break;
 case 18: if(!lub_w(b,0x2002,c.a)) return false; c.pc+=2; n=4; break;
 case 20: if(!lusdt_push(b,&c,c.y)) return false; ++c.pc; n=3; break;
 case 21: if(!lusdt_push(b,&c,c.x)) return false; ++c.pc; n=3; break;
 case 22: c.y=1; lub_nz(&c,c.y); c.pc+=2; n=2; break;
 case 24: case 28:
  if(!lub_r(b,0x2001,&lo) || !lub_r(b,0x2002,&hi) ||
     !lub_r(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
  lub_nz(&c,c.a); c.pc+=2; n=7; break;
 case 26: c.x=c.a; lub_nz(&c,c.x); ++c.pc; n=2; break;
 case 27: ++c.y; lub_nz(&c,c.y); ++c.pc; n=2; break;
 case 30: c.y=c.a; lub_nz(&c,c.y); ++c.pc; n=2; break;
 case 31: if(!lub_r(b,0x2003,&lo) || !lub_r(b,0x2004,&hi)) return false;
  c.pc=(uint16_t)(lo|((unsigned)hi<<8)); n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
