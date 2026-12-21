#ifndef THERON_V1_STARTUP_LOW_US_WAIT_BITMAP_HELPER_H
#define THERON_V1_STARTUP_LOW_US_WAIT_BITMAP_HELPER_H
#include "theron_v1_startup_low_us_wait_bitmap.h"

static inline bool lub_wait_bitmap_helper_owns(uint16_t pc)
{
 switch(pc) {
 case 0x5983: case 0x5984: case 0x5985: case 0x5986: case 0x5988:
 case 0x5989: case 0x598b: case 0x598d: case 0x598f: case 0x5991:
 case 0x5992: case 0x5994: case 0x5995: case 0x5997: case 0x5998:
 case 0x5999: case 0x599b: case 0x599d: case 0x599e: case 0x599f:
 case 0x59a1: case 0x59a2:
  return true;
 default: return false;
 }
}
/* The inline helper consumes both the bitmap JSR and its enclosing
 * $4902 JSR. It saves the previous zero-page pointer before jumping
 * into the bitmap body at $B9AD. */
static inline bool lub_wait_bitmap_helper(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0xfa,0x7a,0xe8,0xd0,0x01,0xc8,0x86,0x03,
  0x84,0x04,0xa6,0x01,0xa4,0x02,0x68,0x85,0x01,0x68,0x85,0x02,
  0x5a,0xda,0xa0,0x01,0xb1,0x01,0xaa,0xc8,0xb1,0x01,0xa8,0x6c,0x03,0x20};
 static const uint8_t outer[]={0x27,0x46,0x6a,0x97,0xdb,0x7d,0x45,
  0x6f,0xce,0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,
  0x07,0x42,0x3f,0x40};
 if(!b || !b->bound || !cpu || !cycles || !lub_wait_bitmap_helper_owns(cpu->pc) ||
    (cpu->p&0x28u) || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
    b->mpr[2]!=0x68 || b->mpr[3]<0x68 || b->mpr[3]>0x87 ||
    b->mpr[5]!=0x70 || b->mpr[6]!=0x69 || b->mpr[7]!=0 ||
    !lub_eq(b,0x4036,0x50)) return false;
 unsigned off=cpu->pc-0x5983u;
 uint8_t sp=off==0 ? 0xe4 : off==1 ? 0xe5 : off<=14 ? 0xe6 :
    off<=17 ? 0xe7 : off<=20 ? 0xe8 : off==21 ? 0xe7 : 0xe6;
 if(cpu->sp!=sp || (off<=14 && !lub_word(b,0x21e5,0xb9ac)) ||
    (off<=20 && !lub_word(b,0x21e7,0x4904)) ||
    (off>=10 && (!lub_eq(b,0x2003,0xad) || !lub_eq(b,0x2004,0xb9))) ||
    (off>=22 && (!lub_eq(b,0x2001,0x04) || !lub_eq(b,0x2002,0x49))))
  return false;
 for(unsigned i=0;i<sizeof outer;i++)
  if(!lub_eq(b,(uint16_t)(0x21ea + i),outer[i])) return false;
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
 case 31: if(!lub_r(b,0x2003,&lo) || !lub_r(b,0x2004,&hi) ||
     (lo|((unsigned)hi<<8))!=0xb9ad) return false;
  c.pc=0xb9ad; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
