#ifndef THERON_V1_NATIVE_SCENE_US_B4B4_H
#define THERON_V1_NATIVE_SCENE_US_B4B4_H
#include "theron_v1_native_scene_us_b0a8.h"

/* The third descriptor has a single draw and two optional inline clips. */
static inline TheronUsB0Result ub4b4_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={
  0xa5,0x47,0xc9,0,0xd0,0x17,0x20,0xdf,0xc1,0x75,0x72,0x12,0x81,
  0xa5,0x4f,0xa2,0x08,0x20,0xbf,0xad,0xf0,0x06,0x20,0x2b,0xa6,
  0,0,3,0x60,0xa2,4,0x20,0x32,0xac,0x20,0x0b,0xb0,0xf0,0x0e,
  0x20,0xdf,0xc1,0,0x6a,0x0f,0x82,0x20,0xdf,0xc1,0,0x6a,0x0f,0x83,
  0x20,0xb0,0xb0
 };
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xf7u ||
    !theron_v1_native_scene_us_b0a8_frame(b,cpu->sp,true) ||
    !ub0_code(b,0xb0a9,(const uint8_t[]){0xb4,0xb4},2) ||
    !ub0_code(b,0xb4b4,code,sizeof code)) return UB0_INVALID;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi; TheronUsB0Result r=UB0_STEP;
 switch(c.pc) {
 case 0xb4b4:
  if(!theron_v1_scene_cold_bus_read(b,0x2047,&c.a)) return UB0_INVALID;
  ub0_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xb4b6: c.p=(uint8_t)(c.p|1u); ub0_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xb4b8: c.pc=(c.p&2u)?0xb4bau:0xb4d1u; n=(c.p&2u)?2:4; break;
 case 0xb4ba: case 0xb4c5: case 0xb4ca: case 0xb4d3: case 0xb4d6:
 case 0xb4db: case 0xb4e2: case 0xb4e9: {
  uint16_t at=c.pc, target=at==0xb4bau || at==0xb4dbu || at==0xb4e2u?0xc1dfu:
   at==0xb4c5u?0xadbfu:at==0xb4cau?0xa62bu:at==0xb4d3u?0xac32u:
   at==0xb4d6u?0xb00bu:0xb0b0u;
  uint16_t ret=(uint16_t)(at+2u);
  if(!ub0_push(b,&c,(uint8_t)(ret>>8)) || !ub0_push(b,&c,(uint8_t)ret)) return UB0_INVALID;
  c.pc=target; n=7; r=target==0xc1dfu?UB0_CLIP:target==0xadbfu?UB0_DRAW:UB0_CALL; break;
 }
 case 0xb4c1:
  if(!theron_v1_scene_cold_bus_read(b,0x204f,&v)) return UB0_INVALID;
  c.a=v; ub0_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xb4c3: case 0xb4d1:
  c.x=c.pc==0xb4c3u?8u:4u; ub0_nz(&c,c.x); c.pc+=2; n=2; break;
 case 0xb4c8: case 0xb4d9:
  c.pc=(c.p&2u)?(c.pc==0xb4c8u?0xb4d0u:0xb4e9u):(uint16_t)(c.pc+2u);
  n=(c.p&2u)?4:2; break;
 case 0xb4d0:
  if(!jb29_pop(b,&c,&lo) || !jb29_pop(b,&c,&hi) || lo!=0xaau || hi!=0xb0u)
   return UB0_INVALID;
  c.pc=0xb0ab; n=7; break;
 default: return UB0_INVALID;
 }
 *cpu=c; *cycles=n; return r;
}
#endif
