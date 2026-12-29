#ifndef THERON_V1_NATIVE_SCENE_US_B584_H
#define THERON_V1_NATIVE_SCENE_US_B584_H
#include "theron_v1_native_scene_us_b0a8.h"

/* The fourth inline scene record selects $B584. Its first clip has
 * seven inline bytes, its second four. */
static inline bool ub584_frame(TheronV1SceneColdMappedBus *b,uint8_t sp,bool called)
{
 static const uint8_t call[]={0x20,0x84,0xb5,0xa9,7,0x4c,0xa5,0x59};
 static const uint8_t body[]={
  0xad,0x0f,0x27,0x8d,0x1d,0x27,0xad,0x15,0x27,0x8d,0x1e,0x27,
  0xa5,0x47,0xc9,0,0xd0,0x12,0x20,0xdf,0xc1,0xd1,0x63,0x11,0,0xe9,
  0x6a,0x11,0xa5,0x4e,0xa2,0x0a,0x20,0xbf,0xad,0x60,0xa2,6,
  0x20,0x32,0xac,0x20,0x0b,0xb0,0xf0,7,0x20,0xdf,0xc1,0x48,0x6a,
  0x0f,0x82,0x20,0xb0,0xb0};
 if(!b || !b->bound || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
    b->mpr[2]!=0x68 || b->mpr[3]<0x68 || b->mpr[3]>0x87 ||
    b->mpr[4]<0x68 || b->mpr[4]>0x87 || b->mpr[5]!=0x70 ||
    b->mpr[6]!=0x69 || b->mpr[7]!=0 ||
    !ub0_code(b,0xb0a8,call,sizeof call) || !ub0_code(b,0xb584,body,sizeof body) ||
    !ub0_code(b,0xa235,(const uint8_t[]){0x20,0x6b,0xb0,0x4a,0xa0,1,0xff,0x84,0xb5},9))
  return false;
 if(called && !ub0_code(b,(uint16_t)(0x2100u|(uint8_t)(sp+1u)),
                           (const uint8_t[]){0xaa,0xb0},2)) return false;
 return ub0_code(b,(uint16_t)(0x2100u|(uint8_t)(sp+(called?3u:1u))),
                  (const uint8_t[]){0,0,0x2c,0x42,0x76,0x40},6);
}
static inline bool ub584_owns(TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 return c && !(c->p&0x28u) &&
  ((c->pc==0xb0a8u || c->pc==0xb0abu || c->pc==0xb0adu) ?
    c->sp==0xf9u && ub584_frame(b,c->sp,false) :
   c->pc>=0xb584u && c->pc<=0xb5b9u && c->sp==0xf7u && ub584_frame(b,c->sp,true));
}
static inline bool ub584_pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{
 ++c->sp;
 return theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|c->sp),v);
}
static inline TheronUsB0Result ub584_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cycles || !ub584_owns(b,cpu)) return UB0_INVALID;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi;
 TheronUsB0Result r=UB0_STEP;
 switch(c.pc) {
 case 0xb0a8:
  if(!ub0_push(b,&c,0xb0) || !ub0_push(b,&c,0xaa)) return UB0_INVALID;
  c.pc=0xb584; n=7; break;
 case 0xb0ab: c.a=7; ub0_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xb0ad: c.pc=0x59a5; n=4; break;
 case 0xb584: case 0xb58a:
  if(!theron_v1_scene_cold_bus_read(b,c.pc==0xb584u?0x270f:0x2715,&c.a)) return UB0_INVALID;
  ub0_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xb587: case 0xb58d:
  if(!theron_v1_scene_cold_bus_write(b,c.pc==0xb587u?0x271d:0x271e,c.a)) return UB0_INVALID;
  c.pc+=3; n=5; break;
 case 0xb590:
  if(!theron_v1_scene_cold_bus_read(b,0x2047,&c.a)) return UB0_INVALID;
  ub0_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xb592: c.p|=1u; ub0_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xb594: c.pc=(c.p&2u)?0xb596u:0xb5a8u; n=(c.p&2u)?2:4; break;
 case 0xb596: case 0xb5a4: case 0xb5aa: case 0xb5ad: case 0xb5b2: case 0xb5b9: {
  uint16_t at=c.pc, target=at==0xb596u || at==0xb5b2u?0xc1dfu:
   at==0xb5a4u?0xadbfu:at==0xb5aau?0xac32u:at==0xb5adu?0xb00bu:0xb0b0u;
  uint16_t ret=(uint16_t)(at+2u);
  if(!ub0_push(b,&c,(uint8_t)(ret>>8)) || !ub0_push(b,&c,(uint8_t)ret)) return UB0_INVALID;
  c.pc=target; n=7; r=target==0xc1dfu?UB0_CLIP:target==0xadbfu?UB0_DRAW:UB0_CALL; break;
 }
 case 0xb59f: /* inline clip resumes at $B5A0, never at the data byte */
  return UB0_INVALID;
 case 0xb5a0:
  if(!theron_v1_scene_cold_bus_read(b,0x204e,&c.a)) return UB0_INVALID;
  ub0_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xb5a2: case 0xb5a8:
  c.x=c.pc==0xb5a2u?0x0a:6; ub0_nz(&c,c.x); c.pc+=2; n=2; break;
 case 0xb5a7:
  if(!ub584_pop(b,&c,&lo) || !ub584_pop(b,&c,&hi) || lo!=0xaa || hi!=0xb0) return UB0_INVALID;
  c.pc=0xb0ab; n=7; break;
 case 0xb5b0: c.pc=(c.p&2u)?0xb5b9u:0xb5b2u; n=(c.p&2u)?4:2; break;
 default: return UB0_INVALID;
 }
 *cpu=c; *cycles=n; return r;
}
#endif
