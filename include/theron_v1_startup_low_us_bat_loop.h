#ifndef THERON_V1_STARTUP_LOW_US_BAT_LOOP_H
#define THERON_V1_STARTUP_LOW_US_BAT_LOOP_H
#include "theron_v1_startup_low_us_bat_dispatch.h"

/* The three inline descriptors are consumed by the far gateway. Each JSR
 * below leaves the actual machine return on the stack for that owner. */
static inline bool lub_loop_frame(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t outer[]={0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,
   0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
 if(!b || !b->bound || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
    b->mpr[2]!=0x68 || b->mpr[3]<0x68 || b->mpr[3]>0x87 ||
    b->mpr[6]!=0x6a || b->mpr[7]!=0 || !lub_eq(b,0x4036,0x50))
  return false;
 for(unsigned i=0;i<sizeof outer;i++)
  if(!lub_eq(b,(uint16_t)(0x21ef+i),outer[i])) return false;
 return true;
}
static inline bool lub_loop_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={
  0x20,0xe3,0x45,0x99,0x0a,0xa0,0x01,0xa9,0x04,0x18,0x65,0xbb,
  0xaa,0xbd,0xf4,0x29,0xdd,0x10,0x2a,0xb0,0x02,0xa0,0x0c,0x8a,
  0x18,0x69,0x04,0xc9,0x1c,0x90,0xed,0xa9,0x0b,0xa2,0x1c,0x20,
  0xe3,0x45,0x99,0x0a,0xa6,0xbb,0x20,0xe3,0x45,0x3f,0x91,0xa5,
  0xb9,0x29,0x20,0xf0,0x1e,0xa9,0x01,0xa4,0xba,0xf0,0x02,0xa9,
  0x05,0xa6,0xbb,0x48,0x20,0xaf,0xd6,0x68
 };
 if(!cpu || !cycles || (cpu->p&0x28u) || (cpu->pc==0xdb55u ? cpu->sp!=0xedu : cpu->sp!=0xeeu) ||
    !lub_loop_frame(b) || (cpu->pc==0xdb15u && !lub_frame(b,0)))
  return false;
 for(unsigned i=0;i<sizeof code;i++)
  if(!lub_eq(b,(uint16_t)(0xdb15u+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0, sum; uint8_t v;
 switch(c.pc) {
 case 0xdb15: case 0xdb38: case 0xdb3f: {
  uint16_t ret=(uint16_t)(c.pc+2u);
  if(!lub_w(b,0x21ee,(uint8_t)(ret>>8)) ||
     !lub_w(b,0x21ed,(uint8_t)ret)) return false;
  c.sp=0xec; c.pc=0x45e3; n=7; break;
 }
 case 0xdb1a: c.y=1; lub_nz(&c,c.y); c.pc+=2; n=2; break;
 case 0xdb1c: c.a=4; lub_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xdb1e: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0xdb1f: case 0xdb2e: {
  if(c.pc==0xdb1f) { if(!lub_r(b,0x20bb,&v)) return false; }
  else v=4;
  uint8_t old=c.a; sum=(unsigned)old+v+(c.p&1u); c.a=(uint8_t)sum;
  c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
     ((~(old^v)&(old^c.a)&0x80u)?0x40u:0u));
  lub_nz(&c,c.a); c.pc+=2; n=c.pc==0xdb21?4:2; break;
 }
 case 0xdb21: c.x=c.a; lub_nz(&c,c.x); ++c.pc; n=2; break;
 case 0xdb22: case 0xdb25: case 0xdb3d: /* LDA / ORA / LDX */
  if(c.pc==0xdb22) {
   if(!lub_r(b,(uint16_t)(0x29f4u+c.x),&c.a)) return false;
  } else if(c.pc==0xdb25) {
   if(!lub_r(b,(uint16_t)(0x2a10u+c.x),&v)) return false;
   c.a|=v;
  } else { if(!lub_r(b,0x20bb,&c.x)) return false; }
  lub_nz(&c,c.pc==0xdb3d?c.x:c.a);
  n=c.pc==0xdb3d?4:5; c.pc+=c.pc==0xdb3d?2:3; break;
 case 0xdb28: c.pc=(c.p&1u)?0xdb2cu:0xdb2au; n=(c.p&1u)?4:2; break;
 case 0xdb2a: c.y=12; lub_nz(&c,c.y); c.pc+=2; n=2; break;
 case 0xdb2c: c.a=c.x; lub_nz(&c,c.a); ++c.pc; n=2; break;
 case 0xdb2d: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0xdb30:
  c.p=(uint8_t)((c.p&~1u)|(c.a>=0x1cu?1u:0u));
  lub_nz(&c,(uint8_t)(c.a-0x1cu)); c.pc+=2; n=2; break;
 case 0xdb32: c.pc=(c.p&1u)?0xdb34u:0xdb21u; n=(c.p&1u)?2:4; break;
 case 0xdb34: c.a=11; lub_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xdb36: c.x=28; lub_nz(&c,c.x); c.pc+=2; n=2; break;
 case 0xdb44: if(!lub_r(b,0x20b9,&c.a)) return false;
  lub_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xdb46: c.a&=0x20u; lub_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xdb48: c.pc=(c.p&2u)?0xdb68u:0xdb4au; n=(c.p&2u)?4:2; break;
 case 0xdb4a: c.a=1; lub_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xdb4c: if(!lub_r(b,0x20ba,&c.y)) return false;
  lub_nz(&c,c.y); c.pc+=2; n=4; break;
 case 0xdb4e: c.pc=(c.p&2u)?0xdb52u:0xdb50u; n=(c.p&2u)?4:2; break;
 case 0xdb50: c.a=5; lub_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xdb52: if(!lub_r(b,0x20bb,&c.x)) return false;
  lub_nz(&c,c.x); c.pc+=2; n=4; break;
 case 0xdb54:
  if(!lub_w(b,0x21ee,c.a)) return false;
  --c.sp; ++c.pc; n=3; break;
 case 0xdb55:
  if(!lub_w(b,0x21ed,0xdb) || !lub_w(b,0x21ec,0x57)) return false;
  c.sp=0xeb; c.pc=0xd6af; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
/* Resume the resident draw after the inline $4540 helper. The helper
 * left its synthetic $457D return above the real $DBD2 caller. */
static inline bool lub_exit_draw_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0x85,0xbb,0x86,0xba,0xa9,0xff,0x85,0xb5,
   0xbd,0x78,0x29,0x1d,0x7c,0x29,0xd0,0x01,0x60,0x20,0x99,0x5b};
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xeau ||
    !lub_loop_frame(b) || !lub_word(b,0x21eb,0x457d) ||
    !lub_word(b,0x21ed,0xdbd2) || !lub_word(b,0xdbd0,0xaf20)) return false;
 for(unsigned i=0;i<sizeof code;i++) if(!lub_eq(b,0xd6b3u+i,code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
 switch(c.pc) {
 case 0xd6b3: case 0xd6b5:
  if(!lub_w(b,c.pc==0xd6b3u?0x20bb:0x20ba,c.pc==0xd6b3u?c.a:c.x)) return false;
  c.pc+=2; n=4; break;
 case 0xd6b7: c.a=0xff; lub_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xd6b9: if(!lub_w(b,0x20b5,c.a)) return false; c.pc+=2; n=4; break;
 case 0xd6bb: case 0xd6be:
  if(!lub_r(b,(uint16_t)((c.pc==0xd6bbu?0x2978u:0x297cu)+c.x),&v)) return false;
  if(c.pc==0xd6bbu) c.a=v; else c.a|=v;
  lub_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xd6c1: c.pc=(c.p&2u)?0xd6c3u:0xd6c4u; n=(c.p&2u)?2:4; break;
 case 0xd6c4:
  if(!lub_w(b,0x21ea,0xd6) || !lub_w(b,0x21e9,0xc6)) return false;
  c.sp=0xe8; c.pc=0x5b99; n=7; break;
 case 0xd6c3:
  if(!lub_word(b,0x21eb,0x457d)) return false;
  c.sp=0xec; c.pc=0x457e; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
