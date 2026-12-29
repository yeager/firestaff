#ifndef THERON_V1_NATIVE_SCENE_US_B00B_H
#define THERON_V1_NATIVE_SCENE_US_B00B_H
#include "theron_v1_native_scene_us_b584.h"
#include "theron_v1_native_scene_us_db42.h"

/* $B5AD calls the US bitfield routine. The first far call selects bank
 * $6F from the inline descriptor and reaches $DB42. */
static inline bool ub00_mapper(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,
 uint16_t pc,unsigned page)
{
 static const uint8_t m3[]={0x08,0x48,0x18,0x65,0x00,0x53,0x08,0x68,0x28,0x60};
 static const uint8_t m6[]={0x08,0x48,0x18,0x65,0x00,0x53,0x40,0x68,0x28,0x60};
 uint8_t z,v,lo,hi,p=c->p,a=c->a;
 uint16_t ret=(uint16_t)(c->pc+2u);
 if(!jb29_code(b,pc,page==3?m3:m6,10) || !jb29_read(b,0x2000,&z) ||
    !jb29_push(b,c,(uint8_t)(ret>>8)) || !jb29_push(b,c,(uint8_t)ret) ||
    !jb29_push(b,c,(uint8_t)(p|0x10u)) || !jb29_push(b,c,a)) return false;
 v=(uint8_t)(a+z);
 if(!theron_v1_scene_cold_bus_set_mpr(b,page,v) ||
    !jb69_pop(b,c,&c->a) || !jb69_pop(b,c,&v) || !jb69_pop(b,c,&lo) ||
    !jb69_pop(b,c,&hi)) return false;
 c->p=p; c->pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); return true;
}
static inline bool ub00_pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{
 ++c->sp;
 return theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|c->sp),v);
}
static inline bool ub00_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,
 unsigned *cycles,bool *done)
{
 static const uint8_t body[]={
  0x73,0x42,0x20,0x32,0x20,0x02,0x00,0xa0,0xff,0xa5,0x29,0x20,0xe3,0x45,
  0x42,0xfb,0x29,0xff,0x30,0x49,0x0a,0xaa,0xbd,0x65,0x6a,0x85,0x14,
  0xbd,0x66,0x6a,0xa0,0x0c,0x20,0xac,0x4f,0x85,0x15,0x98,0x20,0xed,0x44,
  0xa5,0x32,0x0a,0xa8,0xb1,0x14,0xaa,0xc8,0xb1,0x14,0xa8,0x8a,0x18,
  0x65,0x33,0xaa,0x90,0x01,0xc8,0x20,0x15,0x45,0x42,0x20,0xac,0x4f,
  0x86,0x14,0x85,0x15,0x98,0x20,0xed,0x44,0xc2,0xb1,0x14,0xaa,0x29,
  0xe0,0xc9,0x40,0xd0,0x08,0x8a,0x29,0x08,0xf0,0x03,0xa9,0x01,0x60,
  0xa9,0x00,0x60};
 static const uint8_t wrapper[]={
  0x85,0xd8,0x84,0xd9,0x68,0x7a,0x85,0xd4,0x84,0xd5,0x18,0x69,0x02,
  0x42,0x69,0x00,0x48,0x5a,0x43,0x40,0x48,0xa0,0x01,0xb1,0xd4,
  0x8d,0x26,0x46,0xc8,0xb1,0xd4,0x29,0x1f,0x09,0xc0,0x8d,0x27,0x46,
  0xb1,0xd4,0x4a,0x4a,0x4a,0x4a,0x4a,0xd0,0x0a,0xad,0x27,0x46,
  0x29,0x7f,0x8d,0x27,0x46,0x80,0x05,0x18,0x65,0x00,0x53,0x40,
  0xa4,0xd9,0xa5,0xd8,0x20,0xff,0xff,0x85,0xd8,0x68,0x53,0x40,0xa5,0xd8,0x60};
 if(!b || !b->bound || !cpu || !cycles || !done || (cpu->p&0x28u) ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[3]!=0x74 || (b->mpr[4]!=0x7b &&
      !(b->mpr[4]==0x79 && (ub0_code(b,0x21f6,(const uint8_t[]){0x53,0xb8},2) ||
       ub0_code(b,0x21f6,(const uint8_t[]){0xac,0xb8},2)))) || b->mpr[5]!=0x70 || b->mpr[7]!=0 ||
    !ub0_code(b,0x21f8,(const uint8_t[]){0xaa,0xb0,0,0,0x2c,0x42,0x76,0x40},8) ||
    !ub_us_bitfield_caller(b) ||
    !ub0_code(b,0xb00b,body,sizeof body)) return false;
 for(unsigned i=0;i<sizeof wrapper;i++) {
  if(i==0x43u || i==0x44u) continue; /* far gateway patches its JSR */
  if(!ub0_code(b,(uint16_t)(0x45e3u+i),wrapper+i,1)) return false;
 }
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v,lo,hi;
 *done=false;
#define R(a,p) do { if(!theron_v1_scene_cold_bus_read(b,(a),(p))) return false; } while(0)
#define W(a,v) do { if(!theron_v1_scene_cold_bus_write(b,(a),(v))) return false; } while(0)
#define PUSH(v) do { if(!ub0_push(b,&c,(v))) return false; } while(0)
#define POP(v) do { if(!ub00_pop(b,&c,&(v))) return false; } while(0)
#define RET() do { POP(lo); POP(hi); c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); } while(0)
 if(c.pc>=0xb00bu && c.pc<=0xb06au) {
  if(b->mpr[6]!=0x69u) return false;
  switch(c.pc) {
  case 0xb00b:
   if(c.sp!=0xf5) return false;
   PUSH(c.y); PUSH(c.a); PUSH(c.x);
   for(unsigned i=0;i<2;i++) { R((uint16_t)(0x2042+i),&v); W((uint16_t)(0x2032+i),v); }
   POP(c.x); POP(c.a); POP(c.y); c.pc+=7; n=29; break;
  case 0xb012: c.y=0xff; ub0_nz(&c,c.y); c.pc+=2; n=2; break;
  case 0xb014: R(0x2029,&c.a); ub0_nz(&c,c.a); c.pc+=2; n=4; break;
  case 0xb016:
   R(0x2029,&v); if(v!=0) return false;
   PUSH(0xb0); PUSH(0x18); c.pc=0x45e3; n=7; break;
  case 0xb01b: ub0_nz(&c,c.a); c.pc+=2; n=2; break;
  case 0xb01d: c.pc=(c.p&0x80u)?0xb068:0xb01f; n=(c.p&0x80u)?4:2; break;
  case 0xb01f: /* ASL A */
   c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; ub0_nz(&c,c.a); ++c.pc; n=2; break;
  case 0xb020: c.x=c.a; ub0_nz(&c,c.x); ++c.pc; n=2; break;
  case 0xb021: case 0xb026:
   R((uint16_t)((c.pc==0xb021u?0x6a65u:0x6a66u)+c.x),&c.a);
   ub0_nz(&c,c.a); c.pc+=3; n=5; break;
  case 0xb024: case 0xb02e:
   W(c.pc==0xb024u?0x2014u:0x2015u,c.a); c.pc+=2; n=4; break;
  case 0xb029: c.y=12; ub0_nz(&c,c.y); c.pc+=2; n=2; break;
  case 0xb02b: case 0xb04b:
   { uint16_t ret=(uint16_t)(c.pc+2u); PUSH(ret>>8); PUSH((uint8_t)ret);
     c.pc=0x4fac; n=7; break; }
  case 0xb030: case 0xb052: c.a=c.y; ub0_nz(&c,c.a); ++c.pc; n=2; break;
  case 0xb031: case 0xb053:
   if(!ub00_mapper(b,&c,0x44ed,3)) return false;
   n=39; break;
  case 0xb034: case 0xb050:
   if(c.pc==0xb034u) { R(0x2032,&c.a); ub0_nz(&c,c.a); c.pc+=2; n=4; }
   else { W(0x2015,c.a); c.pc+=2; n=4; } break;
  case 0xb036: case 0xb03e:
   if(c.pc==0xb036u) { c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
     ub0_nz(&c,c.a); ++c.pc; n=2; }
   else { c.y=c.a; ub0_nz(&c,c.y); ++c.pc; n=2; } break;
  case 0xb037: c.y=c.a; ub0_nz(&c,c.y); ++c.pc; n=2; break;
  case 0xb038: case 0xb03c: case 0xb057: {
   uint8_t l,h; R(0x2014,&l); R(0x2015,&h);
   R((uint16_t)((l|((unsigned)h<<8))+c.y),&c.a);
   ub0_nz(&c,c.a); c.pc+=2; n=7; break;
  }
  case 0xb03a: case 0xb043: case 0xb059:
   c.x=c.a; ub0_nz(&c,c.x); ++c.pc; n=2; break;
  case 0xb03b: case 0xb046: ++c.y; ub0_nz(&c,c.y); ++c.pc; n=2; break;
  case 0xb03f: c.a=c.x; ub0_nz(&c,c.a); ++c.pc; n=2; break;
  case 0xb040: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 0xb041: { R(0x2033,&v); ubdb_add(&c,v); c.pc+=2; n=4; break; }
  case 0xb044: c.pc=(c.p&1u)?0xb047u:0xb046u; n=(c.p&1u)?2:4; break;
  case 0xb047: {
   /* $4515 returns MPR3 minus the CD bank base, preserving P. */
   uint8_t p=c.p; PUSH(0xb0); PUSH(0x49); PUSH((uint8_t)(p|0x10u));
   c.a=b->mpr[3]; R(0x2000,&v); c.a=(uint8_t)(c.a-v);
   POP(v); POP(lo); POP(hi);
   if(lo!=0x49 || hi!=0xb0) return false;
   c.p=p; c.pc=0xb04a; n=35; break;
  }
  case 0xb04a: { v=c.a; c.a=c.y; c.y=v; ++c.pc; n=3; break; }
  case 0xb04e: W(0x2014,c.x); c.pc+=2; n=4; break;
  case 0xb056: c.x=0; ++c.pc; n=2; break;
  case 0xb05a: case 0xb061:
   c.a&=c.pc==0xb05au?0xe0u:8u; ub0_nz(&c,c.a); c.pc+=2; n=2; break;
  case 0xb05c: ubdb_cmp(&c,c.a,0x40); c.pc+=2; n=2; break;
  case 0xb05e: c.pc=(c.p&2u)?0xb060u:0xb068u; n=(c.p&2u)?2:4; break;
  case 0xb060: c.a=c.x; ub0_nz(&c,c.a); ++c.pc; n=2; break;
  case 0xb063: c.pc=(c.p&2u)?0xb068u:0xb065u; n=(c.p&2u)?4:2; break;
  case 0xb068: c.a=0; ub0_nz(&c,0); c.pc+=2; n=2; break;
  case 0xb065: c.a=1; ub0_nz(&c,1); c.pc+=2; n=2; break;
  case 0xb067: case 0xb06a:
   RET(); if(c.pc!=0xb5b0u && c.pc!=0xb67du && c.pc!=0xb748u && c.pc!=0xb7fbu && c.pc!=0xb854u && c.pc!=0xb8adu) return false; n=7; *done=true; break;
  default: return false;
  }
 } else if(c.pc>=0x45e3u && c.pc<=0x462fu) {
  unsigned off=c.pc-0x45e3u;
  if(b->mpr[6]!=((off>0x3cu && off<0x4au)?0x6fu:0x69u)) return false;
  switch(off) {
  case 0x00: W(0x20d8,c.a); n=2; break;
  case 0x02: W(0x20d9,c.y); n=2; break;
  case 0x04: POP(c.a); if(c.a!=0x18) return false; ub0_nz(&c,c.a); n=4; break;
  case 0x05: POP(c.y); if(c.y!=0xb0) return false; ub0_nz(&c,c.y); n=4; break;
  case 0x06: W(0x20d4,c.a); n=2; break;
  case 0x08: W(0x20d5,c.y); n=2; break;
  case 0x0a: c.p&=(uint8_t)~1u; n=2; break;
  case 0x0b: { unsigned s=c.a+2u+(c.p&1u); v=c.a; c.a=(uint8_t)s;
   c.p=(uint8_t)((c.p&~0x41u)|(s>255u?1u:0u)|((~(v^2u)&(v^c.a)&0x80u)?0x40u:0u));
   ub0_nz(&c,c.a); n=2; break; }
  case 0x0d: v=c.a; c.a=c.y; c.y=v; n=3; break;
  case 0x0e: { unsigned s=c.a+(c.p&1u); v=c.a; c.a=(uint8_t)s;
   c.p=(uint8_t)((c.p&~0x41u)|(s>255u?1u:0u)|((~v&(v^c.a)&0x80u)?0x40u:0u));
   ub0_nz(&c,c.a); n=2; break; }
  case 0x10: PUSH(c.a); n=3; break;
  case 0x11: PUSH(c.y); n=3; break;
  case 0x12: c.a=b->mpr[6]; n=4; break;
  case 0x14: PUSH(c.a); n=3; break;
  case 0x15: c.y=1; ub0_nz(&c,c.y); n=2; break;
  case 0x17: case 0x1d: case 0x26: {
   uint8_t l,h; R(0x20d4,&l); R(0x20d5,&h);
   R((uint16_t)((l|((unsigned)h<<8))+c.y),&c.a); ub0_nz(&c,c.a); n=7; break;
  }
  case 0x19: W(0x4626,c.a); n=5; break;
  case 0x1c: ++c.y; ub0_nz(&c,c.y); n=2; break;
  case 0x1f: c.a&=0x1f; ub0_nz(&c,c.a); n=2; break;
  case 0x21: c.a|=0xc0; ub0_nz(&c,c.a); n=2; break;
  case 0x23: W(0x4627,c.a); n=5; break;
  case 0x28: case 0x29: case 0x2a: case 0x2b: case 0x2c:
   c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; ub0_nz(&c,c.a); n=2; break;
  case 0x2d:
   if(!(c.p&2u)) { c.pc=0x461c; n=4; goto finish; }
   return false;
  case 0x39: c.p&=(uint8_t)~1u; n=2; break;
  case 0x3a:
   R(0x2000,&v); if(v!=0x68) return false;
   { unsigned s=c.a+v+(c.p&1u); c.a=(uint8_t)s;
     c.p=(uint8_t)((c.p&~0x41u)|(s>255u?1u:0u)); ub0_nz(&c,c.a); }
   n=4; break;
  case 0x3c:
   if(c.a!=0x6f || !theron_v1_scene_cold_bus_set_mpr(b,6,c.a)) return false;
   n=5; break;
  case 0x3e: R(0x20d9,&c.y); ub0_nz(&c,c.y); n=4; break;
  case 0x40: R(0x20d8,&c.a); ub0_nz(&c,c.a); n=4; break;
  case 0x42:
   if(!ub0_code(b,0x4626,(const uint8_t[]){0x42,0xdb},2) ||
      !ub0_code(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),(const uint8_t[]){0x69,0x1a,0xb0},3))
     return false;
   PUSH(0x46); PUSH(0x27); c.pc=0xdb42; n=7; goto finish;
  case 0x45: W(0x20d8,c.a); n=4; break;
  case 0x47: POP(c.a); ub0_nz(&c,c.a); n=4; break;
  case 0x48:
   if(c.a!=0x69 || !theron_v1_scene_cold_bus_set_mpr(b,6,c.a)) return false;
   n=5; break;
  case 0x4a: R(0x20d8,&c.a); ub0_nz(&c,c.a); n=4; break;
  case 0x4c: RET(); if(c.pc!=0xb01b) return false; n=7; goto finish;
  default: return false;
  }
  c.pc=(uint16_t)(c.pc+((off==0x14 || off==0x1c ||
   (off>=0x28 && off<=0x2c) || off==0x0d || off==0x10 || off==0x11 ||
   off==0x04 || off==0x05 || off==0x0a || off==0x39 || off==0x47)?1u:
   (off==0x19 || off==0x23)?3u:2u));
 } else if(c.pc>=0x4facu && c.pc<=0x4fb6u) {
  switch(c.pc) {
  case 0x4fac: ub0_nz(&c,c.a); c.pc+=2; n=2; break;
  case 0x4fae: c.pc=(c.p&0x80u)?0x4fb0u:0x4fb6u; n=(c.p&0x80u)?2:4; break;
  case 0x4fb0: ++c.y; ub0_nz(&c,c.y); ++c.pc; n=2; break;
  case 0x4fb1: c.p|=1u; ++c.pc; n=2; break;
  case 0x4fb2: ubdb_sub(&c,0x20); c.pc+=2; n=2; break;
  case 0x4fb4: c.pc=0x4fac; n=4; break;
  case 0x4fb6:
   RET(); if(c.pc!=0xb02eu && c.pc!=0xb04eu) return false; n=7; break;
  default: return false;
  }
 } else if((c.pc>=0xdb42u && c.pc<=0xdb9eu) ||
           (c.pc>=0x44edu && c.pc<=0x44f6u)) {
  return ubdb_step(b,cpu,cycles);

 } else return false;
finish:
#undef R
#undef W
#undef PUSH
#undef POP
#undef RET
 *cpu=c; *cycles=n; return true;
}
#endif
