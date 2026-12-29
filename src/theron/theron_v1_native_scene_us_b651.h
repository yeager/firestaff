#ifndef THERON_V1_NATIVE_SCENE_US_B651_H
#define THERON_V1_NATIVE_SCENE_US_B651_H
#include "theron_v1_native_scene_us_b5cf.h"
/* The sixth scene descriptor selects $B651. */
static inline bool ub651_frame(TheronV1SceneColdMappedBus *b,bool called)
{
 static const uint8_t code[]={
  0xad,0x12,0x27,0x8d,0x1d,0x27,0xad,0x18,0x27,0x8d,0x1e,0x27,
  0xa5,0x47,0xc9,0x00,0xd0,0x12,0x20,0xdf,0xc1,0xe9,0x6a,0x11,
  0x00,0xd1,0x63,0x11,0xa5,0x50,0xa2,0x0b,0x20,0xbf,0xad,0x60,
  0xa2,0x08,0x20,0x32,0xac,0x20,0x0b,0xb0,0xf0,0x07,0x20,0xdf,
  0xc1,0x48,0x6a,0x0f,0x83,0x20,0xb0,0xb0,0xf1,0xb4,0xb6,0xf0,
  0xfe,0xb6,0x44,0xd7,0xb6,0x40,0xe1,0xb6,0xf3,0x08,0xb7,0xf2,
  0xe9,0xb6,0xff,0xad,0x1c,0x27,0xd0,0x06,0x20,0x2b,0xa6,0x41,
  0x00,0x08,0x20,0xf8,0xb0,0xd0,0x07,0x20,0x88,0xc1,0xe9,0x6a,
  0x11,0x82,0x60
 };
 return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
  b->mpr[2]==0x68 && b->mpr[3]>=0x68 && b->mpr[3]<=0x87 &&
  b->mpr[4]>=0x68 && b->mpr[4]<=0x87 && b->mpr[5]==0x70 &&
  b->mpr[6]==0x69 && b->mpr[7]==0 &&
  ub0_code(b,0xb0a8,(const uint8_t[]){0x20,0x51,0xb6,0xa9,7,0x4c,0xa5,0x59},8) &&
  ub0_code(b,0xa23e,(const uint8_t[]){0x20,0x6b,0xb0,0x82,0xa0,1,1,0x51,0xb6},9) &&
  ub0_code(b,0xb651,code,sizeof code) &&
  (!called || ub0_code(b,0x21f8,(const uint8_t[]){0xaa,0xb0},2)) &&
  ub0_code(b,0x21fa,(const uint8_t[]){0,0,0x2c,0x42,0x76,0x40},6);
}
static inline bool ub651_owns(TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 return c && c->pc==0xb0a8 && c->sp==0xf9 && !(c->p&0x28u) && ub651_frame(b,false);
}
static inline TheronUsB0Result ub651_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || !ub651_frame(b,cpu->pc!=0xb0a8u)) return UB0_INVALID;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi; TheronUsB0Result r=UB0_STEP;
 if(c.pc==0xb0a8u || c.pc==0xb0abu || c.pc==0xb0adu) {
  if(c.sp!=0xf9u) return UB0_INVALID;
  if(c.pc==0xb0a8u) {
   if(!ub0_push(b,&c,0xb0) || !ub0_push(b,&c,0xaa)) return UB0_INVALID;
   c.pc=0xb651; n=7;
  } else if(c.pc==0xb0abu) { c.a=7; ub0_nz(&c,c.a); c.pc+=2; n=2; }
  else { c.pc=0x59a5; n=4; }
 } else if((c.pc>=0xa62bu && c.pc<=0xa644u) ||
           c.pc==0xa6eau || c.pc==0xa6ecu ||
           (c.pc>=0x5983u && c.pc<=0x59a2u) ||
           (c.pc>=0x59a5u && c.pc<=0x59b8u) ||
           (c.pc>=0xb0f8u && c.pc<=0xb104u)) {
  UbPostResult q=ubpost_step(b,&c,&n);
  if(q==UBPOST_INVALID) return UB0_INVALID;
  if(q==UBPOST_CALL) r=UB0_CALL;
 } else {
  if(c.sp!=0xf7u) return UB0_INVALID;
  switch(c.pc) {
  case 0xb651: case 0xb657:
   if(!theron_v1_scene_cold_bus_read(b,c.pc==0xb651u?0x2712:0x2718,&c.a)) return UB0_INVALID;
   ub0_nz(&c,c.a); c.pc+=3; n=5; break;
  case 0xb654: case 0xb65a:
   if(!theron_v1_scene_cold_bus_write(b,c.pc==0xb654u?0x271d:0x271e,c.a)) return UB0_INVALID;
   c.pc+=3; n=5; break;
  case 0xb65d:
   if(!theron_v1_scene_cold_bus_read(b,0x2047,&c.a)) return UB0_INVALID;
   ub0_nz(&c,c.a); c.pc+=2; n=4; break;
  case 0xb65f: c.p=(uint8_t)((c.p&~1u)|1u); ub0_nz(&c,c.a); c.pc+=2; n=2; break;
  case 0xb661: c.pc=(c.p&2u)?0xb663u:0xb675u; n=(c.p&2u)?2:4; break;
  case 0xb663: case 0xb671: case 0xb677: case 0xb67a: case 0xb67f:
  case 0xb686: case 0xb6a1: case 0xb6ac: {
   uint16_t at=c.pc, target=at==0xb663u || at==0xb67fu?0xc1dfu:
    at==0xb671u?0xadbfu:at==0xb677u?0xac32u:at==0xb67au?0xb00bu:
    at==0xb686u?0xb0b0u:at==0xb6a1u?0xa62bu:0xc188u;
   uint16_t ret=(uint16_t)(at+2u);
   if(!ub0_push(b,&c,(uint8_t)(ret>>8)) || !ub0_push(b,&c,(uint8_t)ret)) return UB0_INVALID;
   c.pc=target; n=7;
   if(at!=0xb6a1u) r=target==0xc1dfu?UB0_CLIP:target==0xadbfu?UB0_DRAW:
     UB0_CALL;
   break;
  }
  case 0xb66d: c.a=0; if(!theron_v1_scene_cold_bus_read(b,0x2050,&c.a)) return UB0_INVALID;
   ub0_nz(&c,c.a); c.pc+=2; n=4; break;
  case 0xb66f: c.x=0x0b; ub0_nz(&c,c.x); c.pc+=2; n=2; break;
  case 0xb674: case 0xb6b3:
   if(!ub00_pop(b,&c,&lo) || !ub00_pop(b,&c,&hi) || lo!=0xaa || hi!=0xb0) return UB0_INVALID;
   c.pc=0xb0ab; n=7; break;
  case 0xb675: c.x=8; ub0_nz(&c,c.x); c.pc+=2; n=2; break;
  case 0xb67d: c.pc=(c.p&2u)?0xb686u:0xb67fu; n=(c.p&2u)?4:2; break;
  case 0xb69c: if(!theron_v1_scene_cold_bus_read(b,0x271c,&c.a)) return UB0_INVALID;
   ub0_nz(&c,c.a); c.pc+=3; n=5; break;
  case 0xb69f: c.pc=(c.p&2u)?0xb6a1u:0xb6a7u; n=(c.p&2u)?2:4; break;
  case 0xb6a7: if(!ub0_push(b,&c,0xb6) || !ub0_push(b,&c,0xa9)) return UB0_INVALID;
   c.pc=0xb0f8; n=7; break;
  case 0xb6aa: c.pc=(c.p&2u)?0xb6acu:0xb6b3u; n=(c.p&2u)?2:4; break;
  default: return UB0_INVALID;
  }
 }
 *cpu=c; *cycles=n; return r;
}
#endif
