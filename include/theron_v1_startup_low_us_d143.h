#ifndef THERON_V1_STARTUP_LOW_US_D143_H
#define THERON_V1_STARTUP_LOW_US_D143_H
#include "theron_v1_startup_low_us_draw.h"

/* Continue the US third descriptor after the inline $4540 helper. */
static inline bool lusd143_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0x20,0x40,0x45,0x01,0x86,0xbb,
  0xbd,0x78,0x29,0x85,0x8a,0xbd,0x7c,0x29,0x85,0x8b,
  0xbd,0x80,0x29,0x85,0x8c,0xbd,0x84,0x29,0x85,0x8d,
  0xa0,0x72,0x44,0x45,0xa6,0xbb};
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xe7u ||
    cpu->pc<0xd143u || cpu->pc>0xd15bu || !lusdt_frame(b,false) ||
    !lub_word(b,0x21e8,0x457du) || !lusdt_code(b,0xd13f,code,sizeof code))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v;
 switch(c.pc) {
 case 0xd143: if(!lub_w(b,0x20bb,c.x)) return false; c.pc+=2; n=4; break;
 case 0xd145: case 0xd14a: case 0xd14f: case 0xd154:
  if(!lub_r(b,(uint16_t)(0x2978u+4u*((c.pc-0xd145u)/5u)+c.x),&c.a)) return false;
  lub_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xd148: case 0xd14d: case 0xd152: case 0xd157:
  v=code[c.pc-0xd13fu+1u];
  if(!lub_w(b,(uint16_t)(0x2000u|v),c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xd159: c.y=0x72; lub_nz(&c,c.y); c.pc+=2; n=2; break;
 case 0xd15b:
  if(!lusdt_push(b,&c,0xd1) || !lusdt_push(b,&c,0x5c)) return false;
  c.pc=0xd1a2; n=8; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
/* The BSR retains the descriptor's inline-helper return beneath it. */
static inline bool lusd1a2_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0xa2,0x37,0xa9,0x04,0x20,0x40,0x45,0x02};
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xe5u ||
    !lusdt_frame(b,false) || !lub_word(b,0x21e6,0xd15cu) ||
    !lub_word(b,0x21e8,0x457du) || !lusdt_code(b,0xd1a2,code,sizeof code))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 switch(c.pc) {
 case 0xd1a2: c.x=0x37; lub_nz(&c,c.x); c.pc+=2; n=2; break;
 case 0xd1a4: c.a=4; lub_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xd1a6: if(!lusdt_jsr(b,&c,0x4540)) return false; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
/* The second selected rectangle keeps its own BSR return below the
 * reverse gateway. The consumed $D1A8 word is not part of this frame. */
static inline bool lus_ninth_post_frame(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t outer[]={0x7d,0x45,0x27,0x46,0x6a,0x43,0xdb,0x7d,0x45,
  0x6f,0xce,0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
 return b && b->bound && b->mpr[0]==0xffu && b->mpr[1]==0xf8u &&
  b->mpr[2]==0x68u && b->mpr[3]>=0x68u && b->mpr[3]<=0x87u &&
  b->mpr[5]==0x70u && b->mpr[6]==0x6cu && b->mpr[7]==0 &&
  lub_eq(b,0x4036,0x50) && lub_word(b,0x21e4,0x457du) &&
  (lub_word(b,0x21e6,0xd184u) || lub_word(b,0x21e6,0xd19eu)) &&
  lusdt_code(b,0x21e8,outer,sizeof outer) &&
  lusdt_code(b,0xd1a6,(const uint8_t[]){0x20,0x40,0x45,0x02,0x0a,0x0a},6);
}
/* The inline helper leaves the BSR frame underneath its synthetic return. */
static inline bool lusd1aa_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0x0a,0x0a,0x0a,0x0a,0x09,0x01,0x85,0x09,
  0x8c,0xec,0xd1,0x8c,0xd2,0xd1,0x8a,0x8d,0xeb,0xd1,0x18,0x69,
  0x12,0x8d,0xd1,0xd1};
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xe3u ||
    cpu->pc<0xd1aau || cpu->pc>=0xd1c2u ||
    !(lus_ninth_post_frame(b) || (lusdt_frame(b,false) &&
      lub_word(b,0x21e4,0x457du) && lub_word(b,0x21e6,0xd15cu))) ||
    !lusdt_code(b,0xd1aa,code,sizeof code)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0;
 switch(c.pc) {
 case 0xd1aa: case 0xd1ab: case 0xd1ac: case 0xd1ad: {
  uint8_t old=c.a; c.a=(uint8_t)(old<<1);
  c.p=(uint8_t)((c.p&~0x83u)|(old>>7)|(c.a&0x80u)|(c.a?0u:2u));
  ++c.pc; n=2; break;
 }
 case 0xd1ae: c.a|=1; lub_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xd1b0: if(!lub_w(b,0x2009,c.a)) return false; c.pc+=2; n=4; break;
 case 0xd1b2: case 0xd1b5:
  if(!lub_w(b,c.pc==0xd1b2?0xd1ec:0xd1d2,c.y)) return false;
  c.pc+=3; n=5; break;
 case 0xd1b8: c.a=c.x; lub_nz(&c,c.a); ++c.pc; n=2; break;
 case 0xd1b9: case 0xd1bf:
  if(!lub_w(b,c.pc==0xd1b9?0xd1eb:0xd1d1,c.a)) return false;
  c.pc+=3; n=5; break;
 case 0xd1bc: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0xd1bd: {
  uint8_t old=c.a; unsigned sum=(unsigned)old+0x12u+(c.p&1u); c.a=(uint8_t)sum;
  c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
      ((~(old^0x12u)&(old^c.a)&0x80u)?0x40u:0u));
  lub_nz(&c,c.a); c.pc+=2; n=2; break;
 }
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
/* The patched descriptor invokes the VDC mapper and then a local BSR. */
static inline bool lusd1c9_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t call[]={0x20,0xc2,0x43,0x44,0x17,0x20,0x60,0x5e};
 static const uint8_t mapper[]={0xad,0xa1,0x27,0x85,0x07,0x60};
 static const uint8_t child[]={0x20,0xea,0xd0,0x20,0x60,0x5e};
 if(!cpu || !cycles || (cpu->p&0x28u) ||
    !(lus_ninth_post_frame(b) || (lusdt_frame(b,false) &&
      lub_word(b,0x21e4,0x457du) && lub_word(b,0x21e6,0xd15cu))) ||
    !lusdt_code(b,0xd1c9,call,sizeof call) ||
    !lusdt_code(b,0x43c2,mapper,sizeof mapper) ||
    !lusdt_code(b,0xd1e5,child,sizeof child)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi;
 switch(c.pc) {
 case 0xd1c9:
  if(c.sp!=0xe3 || !lusdt_jsr(b,&c,0x43c2)) return false;
  n=7; break;
 case 0x43c2:
  if(c.sp!=0xe1 || !lub_word(b,0x21e2,0xd1cb) ||
     !lub_r(b,0x27a1,&c.a)) return false;
  lub_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0x43c5:
  if(c.sp!=0xe1 || !lub_word(b,0x21e2,0xd1cb) ||
     !lub_w(b,0x2007,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0x43c7:
  if(c.sp!=0xe1 || !lub_word(b,0x21e2,0xd1cb) ||
     !lusdt_pop(b,&c,&lo) || !lusdt_pop(b,&c,&hi)) return false;
  c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
 case 0xd1cc:
  if(c.sp!=0xe3 || !lusdt_push(b,&c,0xd1) || !lusdt_push(b,&c,0xcd))
   return false;
  c.pc=0xd1e5; n=8; break;
 case 0xd1e5:
  if(c.sp!=0xe1 || !lub_word(b,0x21e2,0xd1cd) || !lusdt_jsr(b,&c,0xd0ea))
   return false;
  n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
