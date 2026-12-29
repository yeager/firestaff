#ifndef THERON_V1_NATIVE_SCENE_JP_RENDER_FINISH_H
#define THERON_V1_NATIVE_SCENE_JP_RENDER_FINISH_H
#include "theron_v1_native_scene_jp_render_fields.h"

static inline void jb29_adc(TheronV1ColdCpu *c,uint8_t v)
{
 uint8_t a=c->a; unsigned sum=(unsigned)a+v+(c->p&1u); c->a=(uint8_t)sum;
 c->p=(uint8_t)((c->p&~0x41u)|(sum>255u?1u:0u)|
  ((~(a^v)&(a^c->a)&0x80u)?0x40u:0u)); jb29_nz(c,c->a);
}
static inline bool jb29_multiply_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0xa8,0xf0,0x1f,0x86,0x14,0xf0,0x1b,0x64,0x15,
  0x82,0xc2,0x4a,0x85,0xc4,0x90,0x09,0x8a,0x18,0x65,0x14,0xaa,0x98,
  0x65,0x15,0xa8,0x06,0x14,0x26,0x15,0xa5,0xc4,0xd0,0xea,0x60,0x82,0xc2,0x60};
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xedu || !jb29_render_clip_frame(b) ||
    !(jb368_render_saved_code(b,0x21ee,(const uint8_t[]){0x3f,0xce,0xf8,0xcd,0x0e,0xa2},6) ||
      jb368_render_saved_code(b,0x21ee,(const uint8_t[]){0x69,0xce,0xf8,0xcd,0x0e,0xa2},6) ||
      jb368_render_saved_code(b,0x21ee,(const uint8_t[]){0x2b,0xcf,0xf8,0xcd,0x0e,0xa2},6)) ||
    !jb29_code(b,0x2001,(const uint8_t[]){0xbf,0xae,0xf7,0xcd},4) ||
    !jb29_code(b,0x5b0d,code,sizeof code)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 switch(c.pc) {
 case 0x5b0d: c.y=c.a; jb29_nz(&c,c.y); ++c.pc; n=2; break;
 case 0x5b0e: case 0x5b12: case 0x5b2c:
  { bool take=c.pc==0x5b2cu?!(c.p&2u):!!(c.p&2u);
    c.pc=(uint16_t)(c.pc+2u+(take?(int8_t)code[c.pc-0x5b0du+1u]:0));
    n=take?4:2; break; }
 case 0x5b10: case 0x5b19:
  if(!jb29_write(b,c.pc==0x5b10u?0x2014:0x20c4,c.pc==0x5b10u?c.x:c.a)) return false;
  c.pc+=2; n=4; break;
 case 0x5b14: if(!jb29_write(b,0x2015,0)) return false; c.pc+=2; n=4; break;
 case 0x5b16: case 0x5b2f: c.x=0; ++c.pc; n=2; break;
 case 0x5b17: case 0x5b30: c.y=0; ++c.pc; n=2; break;
 case 0x5b18: c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1;
  jb29_nz(&c,c.a); ++c.pc; n=2; break;
 case 0x5b1b: c.pc+=(c.p&1u)?2u:11u; n=(c.p&1u)?2:4; break;
 case 0x5b1d: c.a=c.x; jb29_nz(&c,c.a); ++c.pc; n=2; break;
 case 0x5b1e: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0x5b1f: case 0x5b23:
  if(!jb29_read(b,c.pc==0x5b1fu?0x2014:0x2015,&v)) return false;
  jb29_adc(&c,v); c.pc+=2; n=4; break;
 case 0x5b21: c.x=c.a; jb29_nz(&c,c.x); ++c.pc; n=2; break;
 case 0x5b22: c.a=c.y; jb29_nz(&c,c.a); ++c.pc; n=2; break;
 case 0x5b25: c.y=c.a; jb29_nz(&c,c.y); ++c.pc; n=2; break;
 case 0x5b26: case 0x5b28: {
  uint16_t a=c.pc==0x5b26u?0x2014u:0x2015u; unsigned carry=c.p&1u;
  if(!jb29_read(b,a,&v)) return false;
  c.p=(uint8_t)((c.p&~1u)|(v>>7)); v=(uint8_t)((v<<1)|(a==0x2015u?carry:0u));
  if(!jb29_write(b,a,v)) return false;
  jb29_nz(&c,v); c.pc+=2; n=6; break;
 }
 case 0x5b2a:
  if(!jb29_read(b,0x20c4,&c.a)) return false;
  jb29_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0x5b2e: case 0x5b31:
  if(!jb29_pop(b,&c,&lo) || !jb29_pop(b,&c,&hi) || !((lo==0x3f && hi==0xce) || (lo==0x69 && hi==0xce) || (lo==0x2b && hi==0xcf))) return false;
  c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
/* $CE17 consumes the $C200 descriptor. The first branch selects the
 * $C2BF reflection helper or the two projected-coordinate calls. */
static inline bool jb29_render_finish_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t entry[]={0x98,0x18,0x65,0xa0,0x85,0xa0,0x90,0x02,
  0xe6,0xa1,0xa5,0x25,0x0a,0x85,0xc1,0xac,0x27,0x27,0xf0,0x5b,
  0xb9,0xb2,0xd4,0xa8,0xbe,0xa3,0xd4,0x8e,0x29,0x27,0xa5,0x91,
  0x38,0xe5,0x90,0x1a,0x85,0xc2,0x20,0x0d,0x5b};
 static const uint8_t call[]={0x20,0xbf,0xc2,0x18,0xa5,0x90,0xae,0x23,0x27};
 static const uint8_t divide[]={0xa9,0x20,0x20,0x74,0x5a,0x8a,0x85,0xbe,0x4a,0x85,0xbf,0xa5,0xc2,0x4a,0x18,0x65,0x90,0x38,0xe5,0xbf,0x85,0x90,0x18,0x65,0xbe,0x3a,0x85,0x91,0xae,0x29,0x27,0xa5,0x93,0x38,0xe5,0x92,0x1a,0x85,0xc2,0x20,0x0d,0x5b,0xa9,0x20,0x20,0x74,0x5a,0x8a,0x85,0xbe,0x4a,0x85,0xbf,0xa5,0xc2,0x4a,0x18,0x65,0x92,0x38,0xe5,0xbf,0x85,0x92,0x18,0x65,0xbe,0x3a,0x85,0x93,0x20,0xbf,0xc2};
 static const uint8_t reflect[]={0x0f,0x27,0x0f,0xa9,0xdf,0x38,0xe5,0x90,
  0xaa,0xa9,0xdf,0x38,0xe5,0x91,0x85,0x90,0x86,0x91,0x60};
 if(cpu && cpu->pc>=0x5b0du && cpu->pc<=0x5b31u) return jb29_multiply_step(b,cpu,cycles);
 if(!cpu || !cycles || (cpu->p&0x28u) || !jb29_render_clip_frame(b) ||
    !jb29_code(b,0x2001,(const uint8_t[]){0xbf,0xae,0xf7,0xcd},4) ||
    !jb368_render_saved_code(b,0x21f0,(const uint8_t[]){0xf8,0xcd,0x0e,0xa2},4) ||
    !jb29_code(b,0xce17,entry,sizeof entry) || !jb29_code(b,0xce86,call,sizeof call) ||
    !jb29_code(b,0xc2bf,reflect,sizeof reflect) || !jb29_code(b,0xce40,divide,sizeof divide)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 bool helper=c.pc>=0xc2bfu && c.pc<=0xc2d1u;
 if(c.sp!=(helper?0xedu:0xefu) ||
    (helper && !jb29_code(b,0x21ee,(const uint8_t[]){0x88,0xce},2))) return false;
 switch(c.pc) {
 case 0xce17: c.a=c.y; jb29_nz(&c,c.a); ++c.pc; n=2; break;
 case 0xce18: case 0xc2c4: case 0xc2ca:
  c.p=(uint8_t)((c.p&~1u)|(c.pc==0xce18?0u:1u)); ++c.pc; n=2; break;
 case 0xce19:
  if(!jb29_read(b,0x20a0,&v)) return false;
  jb29_adc(&c,v); c.pc+=2; n=4; break;
 case 0xce1b: case 0xce24: case 0xce3b: case 0xce65: case 0xc2cd:
  /* Stores below use their source zero-page operands. */
  v=c.pc==0xce1bu?0xa0u:c.pc==0xce24u?0xc1u:(c.pc==0xce3bu || c.pc==0xce65u)?0xc2u:0x90u;
  if(!jb29_write(b,(uint16_t)(0x2000u|v),c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xce1d:
  c.pc+=(c.p&1u)?2u:4u; n=(c.p&1u)?2u:4u; break;
 case 0xce1f:
  if(!jb29_read(b,0x20a1,&v) || !jb29_write(b,0x20a1,(uint8_t)(v+1u))) return false;
  jb29_nz(&c,(uint8_t)(v+1u)); c.pc+=2; n=6; break;
 case 0xce21:
  if(!jb29_read(b,0x2025,&c.a)) return false;
  jb29_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xce23: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
  jb29_nz(&c,c.a); ++c.pc; n=2; break;
 case 0xce26:
  if(!jb29_read(b,0x2727,&c.y)) return false;
  jb29_nz(&c,c.y); c.pc+=3; n=5; break;
 case 0xce29: c.pc+=(c.p&2u)?0x5du:2u; n=(c.p&2u)?4u:2u; break;
 case 0xce2b: case 0xce2f:
  if(!jb29_read(b,(uint16_t)((c.pc==0xce2bu?0xd4b2u:0xd4a3u)+c.y),&v)) return false;
  if(c.pc==0xce2bu) c.a=v; else c.x=v;
  jb29_nz(&c,v); c.pc+=3; n=5; break;
 case 0xce2e: c.y=c.a; jb29_nz(&c,c.y); ++c.pc; n=2; break;
 case 0xce32: if(!jb29_write(b,0x2729,c.x)) return false; c.pc+=3; n=5; break;
 case 0xce35: case 0xc2c5: case 0xc2cb:
  if(!jb29_read(b,c.pc==0xce35u?0x2091u:c.pc==0xc2c5u?0x2090u:0x2091u,&c.a)) return false;
  if(c.pc!=0xce35u) { /* reflected coordinate: $DF - source */
   v=c.a; c.a=0xdf; c.p=(uint8_t)((c.p&~1u)|0u);
   unsigned diff=0xdfu+(uint8_t)~v+1u; c.a=(uint8_t)diff;
   c.p=(uint8_t)((c.p&~0x41u)|(diff>255u?1u:0u)|
    (((0xdfu^v)&(0xdfu^c.a)&0x80u)?0x40u:0u));
  }
  jb29_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xce37: c.p|=1u; ++c.pc; n=2; break;
 case 0xce38:
  if(!jb29_read(b,0x2090,&v)) return false;
  { uint8_t a=c.a; unsigned sum=a+(uint8_t)~v+(c.p&1u); c.a=(uint8_t)sum;
   c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|(((a^v)&(a^c.a)&0x80u)?0x40u:0u)); }
  jb29_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xce3a: ++c.a; jb29_nz(&c,c.a); ++c.pc; n=2; break;
 case 0xce40: case 0xce6a: c.a=0x20; jb29_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xce3d: case 0xce42: case 0xce67: case 0xce6c: case 0xce86: {
  uint16_t ret=(uint16_t)(c.pc+2u);
  if(!jb29_push(b,&c,(uint8_t)(ret>>8)) || !jb29_push(b,&c,(uint8_t)ret)) return false;
  c.pc=(c.pc==0xce3du || c.pc==0xce67u)?0x5b0du:
       c.pc==0xce86u?0xc2bfu:0x5a74u;
  n=7; break;
 }
 case 0xce45: case 0xce6f: c.a=c.x; jb29_nz(&c,c.a); ++c.pc; n=2; break;
 case 0xce46: case 0xce49: case 0xce54: case 0xce5a:
 case 0xce70: case 0xce73: case 0xce7e: case 0xce84:
  { uint8_t dst=c.pc==0xce46u || c.pc==0xce70u?0xbe:
       c.pc==0xce49u || c.pc==0xce73u?0xbf:
       c.pc==0xce54u?0x90:c.pc==0xce5au?0x91:c.pc==0xce7eu?0x92:0x93;
    if(!jb29_write(b,(uint16_t)(0x2000u|dst),c.a)) return false;
    c.pc+=2; n=4; break; }
 case 0xce48: case 0xce4d: case 0xce72: case 0xce77:
  c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; jb29_nz(&c,c.a); ++c.pc; n=2; break;
 case 0xce4b: case 0xce5f: case 0xce75:
  if(!jb29_read(b,c.pc==0xce4bu?0x20c2u:c.pc==0xce5fu?0x2093u:0x20c2u,&c.a)) return false;
  jb29_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xce4e: case 0xce56: case 0xce78: case 0xce80:
  c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0xce4f: case 0xce57: case 0xce79: case 0xce81:
  if(!jb29_read(b,c.pc==0xce4fu?0x2090u:c.pc==0xce57u?0x20beu:
      c.pc==0xce79u?0x2092u:0x20beu,&v)) return false;
  jb29_adc(&c,v); c.pc+=2; n=4; break;
 case 0xce51: case 0xce61: case 0xce7b: c.p|=1u; ++c.pc; n=2; break;
 case 0xce52: case 0xce62: case 0xce7c:
  if(!jb29_read(b,c.pc==0xce52u?0x20bfu:c.pc==0xce62u?0x2092u:0x20bfu,&v)) return false;
  jb29_adc(&c,(uint8_t)~v); c.pc+=2; n=4; break;
 case 0xce59: case 0xce83: --c.a; jb29_nz(&c,c.a); ++c.pc; n=2; break;
 case 0xce5c:
  if(!jb29_read(b,0x2729,&c.x)) return false;
  jb29_nz(&c,c.x); c.pc+=3; n=5; break;
 case 0xce64: ++c.a; jb29_nz(&c,c.a); ++c.pc; n=2; break;
 case 0xc2bf:
  if(!jb29_read(b,0x2027,&v)) return false;
  c.pc=(uint16_t)(c.pc+3u+(!(v&1u)?15u:0u)); n=!(v&1u)?8:6; break;
 case 0xc2c2: case 0xc2c8: c.a=0xdf; jb29_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xc2c7: c.x=c.a; jb29_nz(&c,c.x); ++c.pc; n=2; break;
 case 0xc2cf: if(!jb29_write(b,0x2091,c.x)) return false; c.pc+=2; n=4; break;
 case 0xc2d1:
  if(!jb29_pop(b,&c,&lo) || !jb29_pop(b,&c,&hi) || lo!=0x88 || hi!=0xce) return false;
  c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
