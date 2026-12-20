#ifndef THERON_V1_STARTUP_LOW_US_GLYPH_H
#define THERON_V1_STARTUP_LOW_US_GLYPH_H
#include "theron_v1_native_loaded_entry.h"

static inline bool lus_r(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static inline bool lus_w(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static inline bool lus_eq(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ uint8_t x; return lus_r(b,a,&x) && x==v; }
static inline void lus_nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v?0u:2u)); }
static inline bool lus_push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
 if(!lus_w(b,(uint16_t)(0x2100u|c->sp),v)) return false;
 --c->sp; return true;
}
static inline bool lus_pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ return lus_r(b,(uint16_t)(0x2100u|++c->sp),v); }

/* The inline helper removes both JSR frames, reads the descriptor from
 * $DAB6/$DAB7, and saves the adjusted caller before jumping to $5E63. */
static inline bool lus_glyph_inline_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool next)
{
 static const uint8_t outer[]={0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,
  0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
 static const uint8_t call[]={0x20,0x60,0x5e,0x03,0x04};
 static const uint8_t wrapper[]={0x20,0x83,0x59};
 static const uint8_t helper[]={0xfa,0x7a,0xe8,0xd0,0x01,0xc8,0x86,0x03,
  0x84,0x04,0xa6,0x01,0xa4,0x02,0x68,0x85,0x01,0x68,0x85,0x02,
  0x5a,0xda,0xa0,0x01,0xb1,0x01,0xaa,0xc8,0xb1,0x01,0xa8,0x6c,0x03,0x20};
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[6]!=0x6a || b->mpr[7]!=0 || !lus_eq(b,0x4036,0x50)) return false;
 for(unsigned i=0;i<sizeof outer;i++) if(!lus_eq(b,(uint16_t)(0x21efu+i),outer[i])) return false;
 uint16_t caller=next?0xdabau:0xdab3u, raw=(uint16_t)(caller+2u);
 /* The second glyph operand is written by the renderer before this call. */
 for(unsigned i=0;i<sizeof call;i++)
  if(!(next && i==3u) && !lus_eq(b,(uint16_t)(caller+i),call[i])) return false;
 for(unsigned i=0;i<sizeof wrapper;i++) if(!lus_eq(b,(uint16_t)(0x5e60u+i),wrapper[i])) return false;
 for(unsigned i=0;i<sizeof helper;i++) if(!lus_eq(b,(uint16_t)(0x5983u+i),helper[i])) return false;
 uint16_t pc=cpu->pc;
 uint8_t sp=pc==caller?0xee:pc==0x5e60?0xec:
  pc==0x5983?0xea:pc==0x5984?0xeb:
  pc<=0x5991?0xec:pc<=0x5994?0xed:
  pc<=0x5997?0xee:pc==0x5998?0xed:0xec;
 if(cpu->sp!=sp || (pc!=caller && pc<0x5997 &&
    (!lus_eq(b,0x21ed,(uint8_t)raw) || !lus_eq(b,0x21ee,(uint8_t)(raw>>8))))) return false;
 if(pc==0x5983 && (!lus_eq(b,0x21eb,0x62) || !lus_eq(b,0x21ec,0x5e)))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi,v;
 switch(pc) {
 case 0xdab3: case 0xdaba:
  if(pc!=caller || !lus_push(b,&c,(uint8_t)(raw>>8)) || !lus_push(b,&c,(uint8_t)raw)) return false;
  c.pc=0x5e60; n=7; break;
 case 0x5e60:
  if(!lus_push(b,&c,0x5e) || !lus_push(b,&c,0x62)) return false;
  c.pc=0x5983; n=7; break;
 case 0x5983: case 0x5984:
  if(!lus_pop(b,&c,pc==0x5983?&c.x:&c.y)) return false;
  lus_nz(&c,pc==0x5983?c.x:c.y); ++c.pc; n=4; break;
 case 0x5985: ++c.x; lus_nz(&c,c.x); ++c.pc; n=2; break;
 case 0x5986: c.pc+=(c.p&2u)?2u:3u; n=(c.p&2u)?2u:4u; break;
 case 0x5988: ++c.y; lus_nz(&c,c.y); ++c.pc; n=2; break;
 case 0x5989: case 0x598b:
  if(!lus_w(b,pc==0x5989?0x2003:0x2004,pc==0x5989?c.x:c.y)) return false;
  c.pc+=2; n=4; break;
 case 0x598d: case 0x598f:
  if(!lus_r(b,pc==0x598d?0x2001:0x2002,pc==0x598d?&c.x:&c.y)) return false;
  lus_nz(&c,pc==0x598d?c.x:c.y); c.pc+=2; n=4; break;
 case 0x5991: case 0x5994:
  if(!lus_pop(b,&c,&c.a)) return false;
  lus_nz(&c,c.a); ++c.pc; n=4; break;
 case 0x5992: case 0x5995:
  if(!lus_w(b,pc==0x5992?0x2001:0x2002,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0x5997: case 0x5998:
  if(!lus_push(b,&c,pc==0x5997?c.y:c.x)) return false;
  ++c.pc; n=3; break;
 case 0x5999: c.y=1; lus_nz(&c,c.y); c.pc+=2; n=2; break;
 case 0x599b: case 0x599f:
  if(!lus_r(b,0x2001,&lo) || !lus_r(b,0x2002,&hi) ||
     !lus_r(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
  lus_nz(&c,c.a); c.pc+=2; n=7; break;
 case 0x599d: c.x=c.a; lus_nz(&c,c.x); ++c.pc; n=2; break;
 case 0x599e: ++c.y; lus_nz(&c,c.y); ++c.pc; n=2; break;
 case 0x59a1: c.y=c.a; lus_nz(&c,c.y); ++c.pc; n=2; break;
 case 0x59a2:
  if(!lus_r(b,0x2003,&lo) || !lus_r(b,0x2004,&hi) ||
     (lo|((unsigned)hi<<8))!=0x5e63u) return false;
  c.pc=0x5e63; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
static inline bool theron_v1_startup_low_us_glyph_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{ return lus_glyph_inline_step(b,cpu,cycles,false); }
#endif
