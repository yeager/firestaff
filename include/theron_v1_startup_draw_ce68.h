#ifndef THERON_V1_STARTUP_DRAW_CE68_H
#define THERON_V1_STARTUP_DRAW_CE68_H
#include "theron_v1_startup_draw_ce24.h"

static inline bool dc68_source(TheronV1SceneColdMappedBus *b,bool jp)
{
 uint32_t h=UINT32_C(2166136261); uint8_t v;
 for(unsigned i=0;i<0x54u;i++) {
  if(!dc_r(b,(uint16_t)(0xce68u+i),&v)) return false;
  h=(h^v)*UINT32_C(16777619);
 }
 return h==UINT32_C(0xff965a36) &&
  dc_word(b,0xcebdu,jp?0x5142u:0x5147u) &&
  dc_r(b,0xcebcu,&v) && v==0x20u;
}
static inline void dc68_cmp(TheronV1ColdCpu *c,uint8_t a,uint8_t v)
{ c->p=(uint8_t)((c->p&~1u)|(a>=v)); dc_nz(c,(uint8_t)(a-v)); }
static inline void dc68_adc(TheronV1ColdCpu *c,uint8_t v)
{
 unsigned sum=c->a+v+(c->p&1u); uint8_t r=(uint8_t)sum;
 c->p=(uint8_t)((c->p&~0x41u)|(sum>255u?1u:0u)|
    ((~(c->a^v)&(c->a^r)&0x80u)?0x40u:0u));
 c->a=r; dc_nz(c,r);
}
/* The builder has returned to $CE68 with the gateway return on top.
 * The $CEBF graphics path, $CC87, and the next builder are boundaries.
 * On the exhausted path $CEBB performs the real RTS. */
static inline bool theron_v1_startup_draw_ce68_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,bool jp,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xd4u ||
    !dc_frame(b,jp) || !dc_word(b,0x21d5u,jp?0x4577u:0x457du) ||
    !dc68_source(b,jp)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 switch(c.pc) {
 case 0xce68: c.y=0; ++c.pc; n=2; break; /* CLY */
 case 0xce69: case 0xce70: {
  uint8_t p,q;
  if(!dc_r(b,0x203a,&p)||!dc_r(b,0x203b,&q)||
     !dc_r(b,(uint16_t)((p|((unsigned)q<<8))+c.y),&c.a)) return false;
  dc_nz(&c,c.a); c.pc+=2; n=7; break;
 }
 case 0xce6b: case 0xce72: case 0xceaf: case 0xceb5: dc68_cmp(&c,c.a,0xff); c.pc+=2; n=2; break;
 case 0xce6d: case 0xce74: {
  bool take=!(c.p&2u); c.pc=take?0xce8du:(uint16_t)(c.pc+2u); n=take?4:2; break;
 }
 case 0xce6f: ++c.y; dc_nz(&c,c.y); ++c.pc; n=2; break;
 case 0xce76: case 0xce7d: case 0xce83: case 0xce8f:
 case 0xce9b: case 0xcea8: case 0xcead: case 0xceb3: {
  uint16_t a=c.pc==0xce76?0x20b8:c.pc==0xce7d?0x20b9:
   c.pc==0xce83||c.pc==0xcea8?0x20bb:c.pc==0xce8f?0x20b6:
   c.pc==0xce9b?0x20ba:c.pc==0xcead?0x2036:0x2037;
  if(!dc_r(b,a,&c.a)) return false;
  dc_nz(&c,c.a); c.pc+=2; n=4; break;
 }
 case 0xce78: c.p|=1u; ++c.pc; n=2; break;
 case 0xce9d: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0xce79: case 0xce7f:
  if(!dc_r(b,c.pc==0xce79?0x20b6:0x20b7,&v)) return false;
  dc68_adc(&c,(uint8_t)~v); c.pc+=2; n=4; break;
 case 0xce7b: case 0xce81: case 0xce89: case 0xcea0: {
  uint16_t a=c.pc==0xce7b?0x2036:c.pc==0xce81||c.pc==0xce89?0x2037:0x203a;
  if(!dc_w(b,a,c.a)) return false;
  c.pc+=2; n=4; break;
 }
 case 0xce85: case 0xce86:
  c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; dc_nz(&c,c.a);
  ++c.pc; n=2; break;
 case 0xce87: case 0xce97:
  if(!dc_r(b,c.pc==0xce87?0x2037:0x20b7,&v)) return false;
  c.a|=v; dc_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xce8b: c.pc=0xcebf; n=4; break;
 case 0xce8d: case 0xce95: case 0xcea4: {
  uint16_t a=c.pc==0xce8d?0x20b6:c.pc==0xce95?0x20b7:0x203b;
  if(!dc_r(b,a,&v)) return false;
  v=(uint8_t)(v+(c.pc==0xcea4u?1:-1));
  if(!dc_w(b,a,v)) return false;
  dc_nz(&c,v); c.pc+=2; n=6; break;
 }
 case 0xce91: dc68_cmp(&c,c.a,0xff); c.pc+=2; n=2; break;
 case 0xce93: case 0xce99: case 0xcea2: case 0xceb1: case 0xceb7: {
  bool take=c.pc==0xce93?!(c.p&2u):c.pc==0xce99?!!(c.p&2u):
   c.pc==0xcea2?!(c.p&1u):!(c.p&2u);
  uint16_t dest=c.pc==0xce93?0xce97:c.pc==0xce99?0xcea8:
   c.pc==0xcea2?0xce68:c.pc==0xceb1?0xceb7:0xcebcu;
  c.pc=take?dest:(uint16_t)(c.pc+2u); n=take?4:2; break;
 }
 case 0xce9e: if(!dc_r(b,0x203a,&v)) return false;
  dc68_adc(&c,v); c.pc+=2; n=4; break;
 case 0xcea6: c.pc=0xce68; n=4; break;
 case 0xceaa: case 0xcebc:
  if(!dc_push(b,&c,0xce)||!dc_push(b,&c,c.pc==0xceaa?0xac:0xbe)) return false;
  c.pc=c.pc==0xceaa?0xcc87:(jp?0x5142:0x5147); n=7; break;
 case 0xceb9: c.a=0; dc_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xcebb:
  if(!dc_word(b,0x21d5,jp?0x4577:0x457d)||
     !dc_pop(b,&c,&lo)||!dc_pop(b,&c,&hi)||
     (lo|((unsigned)hi<<8))!=(jp?0x4577u:0x457du)) return false;
  c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
