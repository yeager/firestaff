#ifndef THERON_V1_STARTUP_LOW_US_BAT_NEXT_H
#define THERON_V1_STARTUP_LOW_US_BAT_NEXT_H
#include "theron_v1_startup_low_us_bat.h"

/* Continue the $D974 BAT calculation. The subroutine is entered by BSR
 * with the original caller frame still below the inline helper frame. */
static inline bool lub_next_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={
  0x62,0x44,0x4b,0x8d,0xb4,0x28,0x9c,0xb5,0x28,0xa9,0x00,
  0xdd,0x88,0x29,0xa9,0x00,0xfd,0x8c,0x29,0xb0,0x07,0xa9,
  0x10,0x44,0x35,0x8d,0xb5,0x28,0x9c,0xb6,0x28,0xa9,0x00,
  0xdd,0x98,0x29,0xa9,0x00,0xfd,0x9c,0x29,0xb0,0x19,
  0xbd,0xa0,0x29,0xdd,0x98,0x29,0xbd,0xa4,0x29,0xfd,0x9c,
  0x29,0xb0,0x04,0xa9,0x19,0x80,0x04,0xa9,0x20,0x44,0x0d,
  0x8d,0xb6,0x28,0xa9,0x04,0x20,0xe3,0x45,0x31,0x0e,0xa6,
  0xbb,0x60,0x18,0x65,0xbb,0xaa,0xbd,0x78,0x29,0x85,0x14,
  0xbd,0x7c,0x29,0x85,0x15,0xda,0xa9,0x19,0x85,0x16,0x64,
  0x17,0x20,0xbb,0x59};
 if(!cpu || !cycles || (cpu->p&0x28u) || !lub_frame(b,3)) return false;
 uint16_t pc=cpu->pc;
 bool sub=pc>=0xd9d7u && pc<=0xd9ebu;
 if(sub) {
  uint8_t ret;
  if(cpu->sp!=(pc>=0xd9e6u?0xe7u:0xe8u) || !lub_r(b,0x21e9,&ret)) return false;
  uint8_t hi; if(!lub_r(b,0x21ea,&hi)) return false;
  uint16_t word=(uint16_t)(ret|((uint16_t)hi<<8));
  if(word!=0xd98bu && word!=0xd9a1u && word!=0xd9c9u) return false;
 } else if(cpu->sp!=0xeau || pc<0xd989u || pc>0xd9cfu) return false;
 for(unsigned i=0;i<sizeof code;i++) if(!lub_eq(b,(uint16_t)(0xd989u+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0,sum; uint8_t v,lo,hi;
 switch(pc) {
 case 0xd989: c.a=0; ++c.pc; n=2; break; /* CLA preserves flags */
 case 0xd98a: case 0xd9a0: case 0xd9c8: {
  uint16_t ret=(uint16_t)(pc+1u);
  if(!lub_w(b,(uint16_t)(0x2100u|c.sp),(uint8_t)(ret>>8)) ||
     !lub_w(b,(uint16_t)(0x2100u|(uint8_t)(c.sp-1u)),(uint8_t)ret)) return false;
  c.sp-=2; c.pc=0xd9d7u; n=8; break;
 }
 case 0xd98c: case 0xd9a2: case 0xd9ca:
  if(!lub_w(b,pc==0xd98cu?0x28b4u:pc==0xd9a2u?0x28b5u:0x28b6u,c.a)) return false;
  c.pc+=3; n=5; break;
 case 0xd98f: case 0xd9a5:
  if(!lub_w(b,pc==0xd98fu?0x28b5u:0x28b6u,0)) return false;
  c.pc+=3; n=5; break;
 case 0xd992: case 0xd997: case 0xd9a8: case 0xd9ad:
  c.a=0; lub_nz(&c,0); c.pc+=2; n=2; break;
 case 0xd994: case 0xd9aa:
  if(!lub_r(b,(uint16_t)((pc==0xd994u?0x2988u:0x2998u)+c.x),&v)) return false;
  c.p=(uint8_t)((c.p&~1u)|(c.a>=v?1u:0u)); lub_nz(&c,(uint8_t)(c.a-v));
  c.pc+=3; n=5; break;
 case 0xd999: case 0xd9af: case 0xd9bd: {
  uint16_t base=pc==0xd999u?0x298cu:pc==0xd9afu?0x299cu:0x299cu;
  if(!lub_r(b,(uint16_t)(base+c.x),&v)) return false;
  uint8_t old=c.a; sum=(unsigned)old+(v^255u)+(c.p&1u); c.a=(uint8_t)sum;
  c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    (((old^c.a)&(old^v)&0x80u)?0x40u:0u));
  lub_nz(&c,c.a); c.pc+=3; n=5; break;
 }
 case 0xd99c: c.pc=(c.p&1u)?0xd9a5u:0xd99eu; n=(c.p&1u)?4:2; break;
 case 0xd9b2: c.pc=(c.p&1u)?0xd9cdu:0xd9b4u; n=(c.p&1u)?4:2; break;
 case 0xd99e: case 0xd9c2: case 0xd9c6: case 0xd9cd:
  c.a=pc==0xd99eu?0x10u:pc==0xd9c2u?0x19u:pc==0xd9c6u?0x20u:4u;
  lub_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xd9b4: case 0xd9ba:
  if(!lub_r(b,(uint16_t)((pc==0xd9b4u?0x29a0u:0x29a4u)+c.x),&c.a)) return false;
  lub_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xd9b7:
  if(!lub_r(b,(uint16_t)(0x2998u+c.x),&v)) return false;
  c.p=(uint8_t)((c.p&~1u)|(c.a>=v?1u:0u)); lub_nz(&c,(uint8_t)(c.a-v));
  c.pc+=3; n=5; break;
 case 0xd9c0: c.pc=(c.p&1u)?0xd9c6u:0xd9c2u; n=(c.p&1u)?4:2; break;
 case 0xd9c4: c.pc=0xd9cau; n=4; break;
 case 0xd9d7: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0xd9d8:
  if(!lub_r(b,0x20bbu,&v)) return false;
  {uint8_t old=c.a; sum=(unsigned)old+v+(c.p&1u); c.a=(uint8_t)sum;
   c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    ((~(old^v)&(old^c.a)&0x80u)?0x40u:0u));}
  lub_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xd9da: c.x=c.a; lub_nz(&c,c.x); ++c.pc; n=2; break;
 case 0xd9db: case 0xd9e0:
  if(!lub_r(b,(uint16_t)((pc==0xd9dbu?0x2978u:0x297cu)+c.x),&c.a)) return false;
  lub_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xd9de: case 0xd9e3:
  if(!lub_w(b,pc==0xd9deu?0x2014u:0x2015u,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xd9e5:
  if(!lub_w(b,(uint16_t)(0x2100u|c.sp),c.x)) return false;
  --c.sp; ++c.pc; n=3; break;
 case 0xd9e6: c.a=0x19; lub_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xd9e8: case 0xd9ea:
  if(!lub_w(b,pc==0xd9e8u?0x2016u:0x2017u,pc==0xd9e8u?c.a:0u)) return false;
  c.pc+=2; n=4; break;
 default: return false;
 }
 (void)lo; (void)hi;
 *cpu=c; *cycles=n; return true;
}
/* The two calls following the size calculation retain their real JSR
 * frames. Their callees are separate owners. */
static inline bool lub_exit_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || !lub_frame(b,3)) return false;
 bool product=cpu->pc==0xd9ecu;
 if(!product && cpu->pc!=0xd9cfu) return false;
 if(cpu->sp!=(product?0xe7u:0xeau)) return false;
 if(product && (!lub_word(b,0x21e9,0xd98bu) &&
                !lub_word(b,0x21e9,0xd9a1u) &&
                !lub_word(b,0x21e9,0xd9c9u))) return false;
 if(!lub_word(b,cpu->pc+1u,product?0x59bbu:0x45e3u) ||
    !lub_eq(b,cpu->pc,0x20u)) return false;
 if(!product && (!lub_eq(b,0xd9d2u,0x31u) || !lub_eq(b,0xd9d3u,0x0eu))) return false;
 uint16_t ret=cpu->pc+2u;
 if(!lub_w(b,(uint16_t)(0x2100u|cpu->sp),(uint8_t)(ret>>8)) ||
    !lub_w(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp-1u)),(uint8_t)ret)) return false;
 cpu->sp-=2; cpu->pc=product?0x59bbu:0x45e3u; *cycles=7; return true;
}
#endif
