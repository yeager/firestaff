#ifndef THERON_V1_STARTUP_LOW_US_PREDICATE_H
#define THERON_V1_STARTUP_LOW_US_PREDICATE_H
#include "theron_v1_startup_low_us_bat_loop.h"

static inline bool lub_predicate_owns(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 if(!c) return false;
 if(c->pc==0xdb6eu) return c->sp==0xeeu && lub_third_dispatch_frame(b);
 if(!lub_loop_frame(b) || !lub_word(b,0x21ed,0xdb70) || b->mpr[5]!=0x70)
  return false;
 if(c->pc>=0x5b99u && c->pc<=0x5ba4u)
  return c->sp==0xe9u && lub_word(b,0x21ea,0xd6a4);
 if(c->pc==0xd6a1u || c->pc==0xd6aeu)
  return c->sp==0xecu;
 return (c->pc==0xd6a2u || c->pc==0xd6a5u || c->pc==0xd6a6u || c->pc==0xd6adu) &&
        c->sp==0xebu;
}

/* $DB6E calls the local predicate. Its saved X and nested index
 * return are distinct from the enclosing inline gateway frame. */
static inline bool lub_predicate_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t body[]={0xda,0x20,0x99,0x5b,0xa8,0xf0,0x05,
  0x20,0xe3,0x45,0xed,0x92,0xfa,0x60};
 static const uint8_t index[]={0x8a,0x1a,0xa8,0xc5,0xdb,0xd0,0x03,
  0xa9,0x01,0x60,0x62,0x60};
 if(!cpu || !cycles || (cpu->p&0x28u) || !lub_loop_frame(b) ||
    b->mpr[5]!=0x70 || !lub_word(b,0xd6a1,0x20da) ||
    !lub_word(b,0xdb6e,0xa120) || !lub_word(b,0xdb70,0xa5d6))
  return false;
 for(unsigned i=0;i<sizeof body;i++) if(!lub_eq(b,0xd6a1u+i,body[i])) return false;
 for(unsigned i=0;i<sizeof index;i++) if(!lub_eq(b,0x5b99u+i,index[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi,v;
 if(c.pc==0xdb6eu) {
  if(c.sp!=0xeeu || !lub_word(b,0x21ed,0xdb43)) return false;
  if(!lub_w(b,0x21ee,0xdb) || !lub_w(b,0x21ed,0x70)) return false;
  c.sp=0xec; c.pc=0xd6a1; n=7;
 } else {
  if(!lub_word(b,0x21ed,0xdb70)) return false;
  bool idx=c.pc>=0x5b99u && c.pc<=0x5ba4u;
  if(idx ? (c.sp!=0xe9u || !lub_word(b,0x21ea,0xd6a4)) :
     (c.sp!=(c.pc==0xd6a1u || c.pc==0xd6aeu?0xecu:0xebu))) return false;
  switch(c.pc) {
  case 0xd6a1:
   if(!lub_w(b,0x21ec,c.x)) return false;
   --c.sp; ++c.pc; n=3; break;
  case 0xd6a2:
   if(!lub_w(b,0x21eb,0xd6) || !lub_w(b,0x21ea,0xa4)) return false;
   c.sp=0xe9; c.pc=0x5b99; n=7; break;
  case 0x5b99: c.a=c.x; lub_nz(&c,c.a); ++c.pc; n=2; break;
  case 0x5b9a: ++c.a; lub_nz(&c,c.a); ++c.pc; n=2; break;
  case 0x5b9b: c.y=c.a; lub_nz(&c,c.y); ++c.pc; n=2; break;
  case 0x5b9c:
   if(!lub_r(b,0x20db,&v)) return false;
   c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); lub_nz(&c,(uint8_t)(c.a-v));
   c.pc+=2; n=4; break;
  case 0x5b9e: c.pc=(c.p&2u)?0x5ba0u:0x5ba3u; n=(c.p&2u)?2:4; break;
  case 0x5ba0: c.a=1; lub_nz(&c,c.a); c.pc+=2; n=2; break;
  case 0x5ba3: c.a=0; lub_nz(&c,c.a); ++c.pc; n=2; break;
  case 0x5ba2: case 0x5ba4:
   if(!lub_r(b,0x21ea,&lo) || !lub_r(b,0x21eb,&hi) ||
      (lo|((unsigned)hi<<8))!=0xd6a4u) return false;
   c.sp=0xeb; c.pc=0xd6a5; n=7; break;
  case 0xd6a5: c.y=c.a; lub_nz(&c,c.y); ++c.pc; n=2; break;
  case 0xd6a6: c.pc=(c.p&2u)?0xd6adu:0xd6a8u; n=(c.p&2u)?4:2; break;
  case 0xd6ad:
   if(!lub_r(b,0x21ec,&c.x)) return false;
   c.sp=0xec; lub_nz(&c,c.x); ++c.pc; n=4; break;
  case 0xd6ae:
   if(!lub_r(b,0x21ed,&lo) || !lub_r(b,0x21ee,&hi) ||
      (lo|((unsigned)hi<<8))!=0xdb70u) return false;
   c.sp=0xee; c.pc=0xdb71; n=7; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}
#endif
