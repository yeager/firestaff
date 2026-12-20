#ifndef THERON_V1_STARTUP_LOW_US_BAT_DISPATCH_H
#define THERON_V1_STARTUP_LOW_US_BAT_DISPATCH_H
#include "theron_v1_startup_low_us_bat.h"

/* Resume the selected BAT caller after its inline stack restore. The next
 * far JSR and the zero branch remain separate source owners. */
static inline bool lub_dispatch_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={
  0xa5,0xba,0xf0,0x44,0xa0,0x01,0xbd,0xb4,0x29,0x1d,0xbc,0x29,
  0x30,0x05,0xbd,0x64,0x29,0xf0,0x02,0xa0,0x0c,0xa9,0x37,
  0xa2,0x48,0x20,0xe3,0x45,0x99,0x0a};
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xeeu ||
    !lub_frame(b,0) || !lub_word(b,0x21edu,0xdafbu)) return false;
 for(unsigned i=0;i<sizeof code;i++)
  if(!lub_eq(b,(uint16_t)(0xdafcu+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
 switch(c.pc) {
 case 0xdafc: if(!lub_r(b,0x20ba,&c.a)) return false;
  lub_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xdafe: c.pc=(c.p&2u)?0xdb44u:0xdb00u; n=(c.p&2u)?4:2; break;
 case 0xdb00: c.y=1; lub_nz(&c,c.y); c.pc+=2; n=2; break;
 case 0xdb02: if(!lub_r(b,(uint16_t)(0x29b4u+c.x),&c.a)) return false;
  lub_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xdb05: if(!lub_r(b,(uint16_t)(0x29bcu+c.x),&v)) return false;
  c.a|=v; lub_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xdb08: c.pc=(c.p&0x80u)?0xdb0fu:0xdb0au; n=(c.p&0x80u)?4:2; break;
 case 0xdb0a: if(!lub_r(b,(uint16_t)(0x2964u+c.x),&c.a)) return false;
  lub_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xdb0d: c.pc=(c.p&2u)?0xdb11u:0xdb0fu; n=(c.p&2u)?4:2; break;
 case 0xdb0f: c.y=12; lub_nz(&c,c.y); c.pc+=2; n=2; break;
 case 0xdb11: c.a=0x37; lub_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xdb13: c.x=0x48; lub_nz(&c,c.x); c.pc+=2; n=2; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
