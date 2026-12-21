#ifndef THERON_V1_STARTUP_US_D1F2_H
#define THERON_V1_STARTUP_US_D1F2_H
#include "theron_v1_startup_low_us_wait_nested.h"

/* $DBB6 enters bank $6C at $D1F2 with the enclosing display frame. */
static inline bool lub_us_d1f2_frame(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t frame[]={0x27,0x46,0x6a,0xba,0xdb,0x7d,0x45,
  0x6f,0xce,0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,
  0x07,0x42,0x3f,0x40};
 static const uint8_t code[]={0x20,0x40,0x45,0x02,0x20,0xe3,0x45,0x65,0xb7};
 uint8_t base,index;
 if(!b || !b->bound || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
    b->mpr[2]!=0x68 || b->mpr[5]!=0x70 || b->mpr[6]!=0x6c ||
    b->mpr[7]!=0 || !lub_r(b,0x2000,&base) || !lub_r(b,0x209f,&index) ||
    b->mpr[3]!=(uint8_t)(base+index) || b->mpr[4]!=(uint8_t)(base+index+1u) ||
    !lub_eq(b,0x4036,0x50)) return false;
 for(unsigned i=0;i<sizeof frame;i++)
  if(!lub_eq(b,(uint16_t)(0x21ea+i),frame[i])) return false;
 for(unsigned i=0;i<sizeof code;i++)
  if(!lub_eq(b,(uint16_t)(0xd1f2+i),code[i])) return false;
 return true;
}
static inline bool lub_us_d1f2_call(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->pc!=0xd1f2u ||
    cpu->sp!=0xe9u || !lub_us_d1f2_frame(b)) return false;
 TheronV1ColdCpu c=*cpu;
 if(!lub_w(b,0x21e9,0xd1) || !lub_w(b,0x21e8,0xf4)) return false;
 c.sp=0xe7; c.pc=0x4540; *cpu=c; *cycles=7; return true;
}
#endif
