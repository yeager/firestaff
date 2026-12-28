#ifndef THERON_V1_STARTUP_LOW_US_CE6F_RESTORE_H
#define THERON_V1_STARTUP_LOW_US_CE6F_RESTORE_H

#include "theron_v1_startup_low_us_c12c.h"

/* Reverse the $4540 inline transfer after $C142's RTS. The $C652
 * return remains live until $45A4. The transfer operands at $459A
 * and $459E are modified by the preceding instructions. */
static inline void lus_ce6f_restore_adc(TheronV1ColdCpu *c,uint8_t v)
{
 unsigned sum=c->a+v+(c->p&1u); uint8_t old=c->a;
 c->a=(uint8_t)sum;
 c->p=(uint8_t)((c->p&~0x41u)|(sum>255u?1u:0u)|
    ((~(old^v)&(old^c->a)&0x80u)?0x40u:0u));
 lus_c12c_nz(c,c->a);
}
static inline bool theron_v1_startup_low_us_ce6f_restore_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0x85,0xd8,0x84,0xd9,0xa4,0xd6,0xb9,0xff,0x22,
  0x8d,0x9e,0x45,0x98,0x38,0xe9,0x02,0x8d,0x9a,0x45,0xa5,0xd6,0x18,
  0xed,0x9e,0x45,0x85,0xd6,0xc3,0x00,0x23,0xbb,0x20,0x00,0x00,
  0xa4,0xd9,0xa5,0xd8,0x60};
 static const uint8_t outer[]={0x6f,0xce,0x7d,0x45,0xbc,0xcc,0x7d,0x45,
    0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
 bool second=cpu && cpu->sp==0xf4u;
 static const uint8_t second_outer[]={0xbc,0xcc,0x7d,0x45,
    0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
 if(!cpu || !cycles || (cpu->p&0x28u) || (cpu->sp!=0xf0u && !second) ||
    !b || !b->bound || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
    b->mpr[2]!=0x68 || b->mpr[3]<0x68 || b->mpr[3]>0x87 ||
    b->mpr[5]!=0x70 || b->mpr[6]!=0x6a || b->mpr[7]!=0 ||
    !(second ? lus_c12c_bytes(b,0x21f5,second_outer,sizeof second_outer) :
               lus_c12c_bytes(b,0x21f1,outer,sizeof outer)) ||
    !lus_c12c_bytes(b,0xce6d,(const uint8_t[]){0x20,0x0e,0xda,0x60},4) ||
    (second && !lus_c12c_bytes(b,0xccba,(const uint8_t[]){0x20,0x52,0xcd,0x60},4))) return false;
 uint8_t v,lo,hi;
 for(unsigned i=0;i<sizeof code;i++) {
  if(i==0x1cu || i==0x20u) continue;
  if(!lus_c12c_read(b,(uint16_t)(0x457eu+i),&v) || v!=code[i]) return false;
 }
 TheronV1ColdCpu c=*cpu; unsigned n;
 switch(c.pc-0x457eu) {
 case 0: if(!lus_c12c_write(b,0x20d8,c.a)) return false;
  c.pc+=2; n=4; break;
 case 2: if(!lus_c12c_write(b,0x20d9,c.y)) return false;
  c.pc+=2; n=4; break;
 case 4: if(!lus_c12c_read(b,0x20d6,&c.y)) return false;
  lus_c12c_nz(&c,c.y); c.pc+=2; n=4; break;
 case 6: if(!lus_c12c_read(b,(uint16_t)(0x22ffu+c.y),&c.a)) return false;
  lus_c12c_nz(&c,c.a); c.pc+=3; n=5; break;
 case 9: if(!lus_c12c_write(b,0x459e,c.a)) return false;
  c.pc+=3; n=5; break;
 case 12: c.a=c.y; lus_c12c_nz(&c,c.a); ++c.pc; n=2; break;
 case 13: c.p|=1u; ++c.pc; n=2; break;
 case 14: lus_ce6f_restore_adc(&c,0xfdu); c.pc+=2; n=2; break;
 case 16: if(!lus_c12c_write(b,0x459a,c.a)) return false;
  c.pc+=3; n=5; break;
 case 19: if(!lus_c12c_read(b,0x20d6,&c.a)) return false;
  lus_c12c_nz(&c,c.a); c.pc+=2; n=4; break;
 case 21: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 22: if(!lus_c12c_read(b,0x459e,&v)) return false;
  lus_ce6f_restore_adc(&c,(uint8_t)~v); c.pc+=3; n=5; break;
 case 25: if(!lus_c12c_write(b,0x20d6,c.a)) return false;
  c.pc+=2; n=4; break;
 case 27: {
  if(!lus_c12c_read(b,0x459a,&lo) || !lus_c12c_read(b,0x459e,&v) ||
     !v || v>32u || lo!=(uint8_t)(c.y-2u) || lo<v-1u) return false;
  uint8_t data[32];
  for(unsigned i=0;i<v;i++)
   if(!lus_c12c_read(b,(uint16_t)(0x2300u+lo-i),&data[i])) return false;
  /* TDD saves Y, A and X on the hardware stack. */
  uint8_t sp=c.sp;
  if(!lus_c12c_write(b,lus_c12c_stack(sp,0),c.y) ||
     !lus_c12c_write(b,lus_c12c_stack((uint8_t)(sp-1u),0),c.a) ||
     !lus_c12c_write(b,lus_c12c_stack((uint8_t)(sp-2u),0),c.x)) return false;
  for(unsigned i=0;i<v;i++)
   if(!lus_c12c_write(b,(uint16_t)(0x20bbu-i),data[i])) return false;
  c.pc+=7; n=17u+6u*v; break;
 }
 case 34: if(!lus_c12c_read(b,0x20d9,&c.y)) return false;
  lus_c12c_nz(&c,c.y); c.pc+=2; n=4; break;
 case 36: if(!lus_c12c_read(b,0x20d8,&c.a)) return false;
  lus_c12c_nz(&c,c.a); c.pc+=2; n=4; break;
 case 38:
  if(!lus_c12c_read(b,lus_c12c_stack(c.sp,1),&lo) ||
     !lus_c12c_read(b,lus_c12c_stack(c.sp,2),&hi) ||
     (lo|((unsigned)hi<<8))!=(second?0xccbcu:0xce6fu)) return false;
  c.sp+=2; c.pc=second?0xccbd:0xce70; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
