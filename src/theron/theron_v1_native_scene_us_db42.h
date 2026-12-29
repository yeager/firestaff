#ifndef THERON_V1_NATIVE_SCENE_US_DB42_H
#define THERON_V1_NATIVE_SCENE_US_DB42_H
#include "theron_v1_native_scene_jp_db42.h"
#include "theron_v1_native_scene_us_caller.h"
static inline bool ubdb_frame(TheronV1SceneColdMappedBus *b)
{
 return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
  b->mpr[2]==0x68 && b->mpr[3]==0x74 && (b->mpr[4]==0x7b ||
   (b->mpr[4]==0x79 && (ub0_code(b,0x21f6,(const uint8_t[]){0x53,0xb8},2) ||
    ub0_code(b,0x21f6,(const uint8_t[]){0xac,0xb8},2)))) &&
  b->mpr[5]==0x70 && b->mpr[6]==0x6f && b->mpr[7]==0 &&
  ub0_code(b,0x21f1,(const uint8_t[]){0x27,0x46,0x69,0x1a,0xb0},5) &&
  ub_us_bitfield_caller(b) &&
  ub0_code(b,0x21f8,(const uint8_t[]){0xaa,0xb0,0,0,0x2c,0x42,0x76,0x40},8) &&
  ub0_code(b,0xb016,(const uint8_t[]){0x20,0xe3,0x45,0x42,0xfb},5) &&
  ub0_code(b,0x44ed,(const uint8_t[]){0x08,0x48,0x18,0x65,0,0x53,0x08,0x68,0x28,0x60},10);
}
static const uint8_t ubdb_code[]={0xaa,0xa9,0x0c,0x20,0xed,0x44,0xbd,0xf9,0x68,0x18,0x65,0x32,0x85,0x32,0xbd,0xfd,0x68,0x18,0x65,0x33,0x85,0x33,0x98,0x18,0x7d,0x01,0x69,0x85,0xc4,0x82,0xbd,0x01,0x69,0xc5,0xc4,0xd0,0x30,0xa5,0x32,0x38,0xfd,0xf9,0x68,0x90,0x28,0xdd,0xf1,0x68,0xf0,0x02,0xb0,0x21,0xa5,0x33,0x38,0xfd,0xfd,0x68,0x90,0x19,0xdd,0xf5,0x68,0xf0,0x02,0xb0,0x12,0xa5,0x33,0x38,0xfd,0xfd,0x68,0x85,0x33,0xa5,0x32,0x38,0xfd,0xf9,0x68,0x85,0x32,0x8a,0x60,0xe8,0xe0,0x04,0xd0,0xc4,0xa9,0xff,0x60};
static inline bool ubdb_byte(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{
 uint8_t x;
 if(a<0xdb42u || (unsigned)(a-0xdb42u)>=sizeof ubdb_code ||
    !jb29_read(b,a,&x) || x!=ubdb_code[a-0xdb42u]) return false;
 *v=x; return true;
}
static inline void ubdb_cmp(TheronV1ColdCpu *c,uint8_t x,uint8_t y)
{ c->p=(uint8_t)((c->p&~1u)|(x>=y)); jb29_nz(c,(uint8_t)(x-y)); }
static inline void ubdb_add(TheronV1ColdCpu *c,uint8_t v)
{
 unsigned sum=c->a+v+(c->p&1u); uint8_t r=(uint8_t)sum;
 c->p=(uint8_t)((c->p&~0x41u)|(sum>255u)|
  ((~(c->a^v)&(c->a^r)&0x80u)?0x40u:0u)); c->a=r; jb29_nz(c,r);
}
static inline void ubdb_sub(TheronV1ColdCpu *c,uint8_t v)
{ ubdb_add(c,(uint8_t)~v); }
static inline bool ubdb_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || !ubdb_frame(b)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t op,l,h,v;
 if(c.pc>=0x44edu && c.pc<=0x44f6u) {
  switch(c.pc) {
  case 0x44ed: if(!jb29_push(b,&c,(uint8_t)(c.p|0x10u))) return false; ++c.pc; n=3; break;
  case 0x44ee: if(!jb29_push(b,&c,c.a)) return false; ++c.pc; n=3; break;
  case 0x44ef: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 0x44f0: if(!jb29_read(b,0x2000,&v)) return false; ubdb_add(&c,v); c.pc+=2; n=4; break;
  case 0x44f2: if(!theron_v1_scene_cold_bus_set_mpr(b,3,c.a)) return false; c.pc+=2; n=5; break;
  case 0x44f4: if(!jb69_pop(b,&c,&c.a)) return false; jb29_nz(&c,c.a); ++c.pc; n=4; break;
  case 0x44f5: if(!jb69_pop(b,&c,&c.p)) return false; c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
  case 0x44f6:
   if(!jb69_pop(b,&c,&l) || !jb69_pop(b,&c,&h) || l!=0x47 || h!=0xdb) return false;
   c.pc=0xdb48; n=7; break;
  default: return false;
  }
 } else {
#define F(x) do { if(!ubdb_byte(b,c.pc,&(x))) return false; ++c.pc; } while(0)
#define ABS() do { F(l); F(h); } while(0)
#define READ(a) do { if(!jb29_read(b,(uint16_t)(a),&v)) return false; } while(0)
#define BR(t) do { F(l); bool take=(t); if(take) c.pc=(uint16_t)(c.pc+(int8_t)l); n=take?4:2; } while(0)
  F(op);
  switch(op) {
  case 0xaa: c.x=c.a; jb29_nz(&c,c.x); n=2; break;
  case 0xa9: F(c.a); jb29_nz(&c,c.a); n=2; break;
  case 0x20: ABS(); if(l!=0xed || h!=0x44 ||
    !jb29_push(b,&c,(uint8_t)((c.pc-1u)>>8)) ||
    !jb29_push(b,&c,(uint8_t)(c.pc-1u))) return false;
   c.pc=0x44ed; n=7; break;
  case 0xbd: case 0x7d: case 0xfd: case 0xdd:
   ABS(); READ((l|((unsigned)h<<8))+c.x);
   if(op==0xbd) { c.a=v; jb29_nz(&c,c.a); }
   else if(op==0x7d) ubdb_add(&c,v);
   else if(op==0xfd) ubdb_sub(&c,v);
   else ubdb_cmp(&c,c.a,v);
   n=5; break;
  case 0x18: c.p&=(uint8_t)~1u; n=2; break;
  case 0x38: c.p|=1u; n=2; break;
  case 0x65: F(l); READ(0x2000u|l); ubdb_add(&c,v); n=4; break;
  case 0x85: F(l); if(!jb29_write(b,0x2000u|l,c.a)) return false; n=4; break;
  case 0x98: c.a=c.y; jb29_nz(&c,c.a); n=2; break;
  case 0x82: c.x=0; n=2; break;
  case 0xc5: F(l); READ(0x2000u|l); ubdb_cmp(&c,c.a,v); n=4; break;
  case 0xa5: F(l); READ(0x2000u|l); c.a=v; jb29_nz(&c,v); n=4; break;
  case 0xd0: BR(!(c.p&2u)); break;
  case 0x90: BR(!(c.p&1u)); break;
  case 0xf0: BR(c.p&2u); break;
  case 0xb0: BR(c.p&1u); break;
  case 0x8a: c.a=c.x; jb29_nz(&c,c.a); n=2; break;
  case 0xe8: ++c.x; jb29_nz(&c,c.x); n=2; break;
  case 0xe0: F(l); ubdb_cmp(&c,c.x,l); n=2; break;
  case 0x60:
   if(!jb69_pop(b,&c,&l) || !jb69_pop(b,&c,&h) || l!=0x27 || h!=0x46)
    return false;
   c.pc=0x4628; n=7; break;
  default: return false;
  }
#undef F
#undef ABS
#undef READ
#undef BR
 }
 *cpu=c; *cycles=n; return true;
}
#endif
