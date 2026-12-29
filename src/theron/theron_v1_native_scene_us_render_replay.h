#ifndef THERON_V1_NATIVE_SCENE_US_RENDER_REPLAY_H
#define THERON_V1_NATIVE_SCENE_US_RENDER_REPLAY_H
#include "theron_v1_native_scene_us_render_select.h"

static inline bool ub0_render_replay_multiply_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0xa8,0xf0,0x1f,0x86,0x14,0xf0,0x1b,0x64,0x15,
  0x82,0xc2,0x4a,0x85,0xc4,0x90,0x09,0x8a,0x18,0x65,0x14,0xaa,0x98,
  0x65,0x15,0xa8,0x06,0x14,0x26,0x15,0xa5,0xc4,0xd0,0xea,0x60,0x82,0xc2,0x60};
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xecu ||
    !ub0_render_clip_frame(b) ||
    !ub0_render_saved_code(b,0x21ed,(const uint8_t[]){0x38,0xd0,0x07,0xce,0x70,0x1c,0xa2},7) ||
    !jb29_code(b,0x2001,(const uint8_t[]){0x42,0xaf,0xf7,0xcd},4) ||
    !jb29_code(b,0x5b0f,code,sizeof code)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 switch(c.pc) {
 case 0x5b0f: c.y=c.a; jb29_nz(&c,c.y); ++c.pc; n=2; break;
 case 0x5b10: case 0x5b14: case 0x5b2e:
  { bool take=c.pc==0x5b2eu?!(c.p&2u):!!(c.p&2u);
    c.pc=(uint16_t)(c.pc+2u+(take?(int8_t)code[c.pc-0x5b0fu+1u]:0));
    n=take?4:2; break; }
 case 0x5b12: case 0x5b1b:
  if(!jb29_write(b,c.pc==0x5b12u?0x2014:0x20c4,c.pc==0x5b12u?c.x:c.a)) return false;
  c.pc+=2; n=4; break;
 case 0x5b16: if(!jb29_write(b,0x2015,0)) return false; c.pc+=2; n=4; break;
 case 0x5b18: case 0x5b31: c.x=0; ++c.pc; n=2; break;
 case 0x5b19: case 0x5b32: c.y=0; ++c.pc; n=2; break;
 case 0x5b1a: c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1;
  jb29_nz(&c,c.a); ++c.pc; n=2; break;
 case 0x5b1d: c.pc+=(c.p&1u)?2u:11u; n=(c.p&1u)?2:4; break;
 case 0x5b1f: c.a=c.x; jb29_nz(&c,c.a); ++c.pc; n=2; break;
 case 0x5b20: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0x5b21: case 0x5b25:
  if(!jb29_read(b,c.pc==0x5b21u?0x2014:0x2015,&v)) return false;
  ub0_adc(&c,v); c.pc+=2; n=4; break;
 case 0x5b23: c.x=c.a; jb29_nz(&c,c.x); ++c.pc; n=2; break;
 case 0x5b24: c.a=c.y; jb29_nz(&c,c.a); ++c.pc; n=2; break;
 case 0x5b27: c.y=c.a; jb29_nz(&c,c.y); ++c.pc; n=2; break;
 case 0x5b28: case 0x5b2a: {
  uint16_t a=c.pc==0x5b28u?0x2014u:0x2015u; unsigned carry=c.p&1u;
  if(!jb29_read(b,a,&v)) return false;
  c.p=(uint8_t)((c.p&~1u)|(v>>7)); v=(uint8_t)((v<<1)|(a==0x2015u?carry:0u));
  if(!jb29_write(b,a,v)) return false;
  jb29_nz(&c,v); c.pc+=2; n=6; break;
 }
 case 0x5b2c:
  if(!jb29_read(b,0x20c4,&c.a)) return false;
  jb29_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0x5b30: case 0x5b33:
  if(!jb29_pop(b,&c,&lo) || !jb29_pop(b,&c,&hi) || lo!=0x38 || hi!=0xd0) return false;
  c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* $D021 initializes the record traversal and its self-modified return jump. */
static inline bool ub0_render_replay_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={
  0xa9,0x3c,0xa0,0xd5,0x8d,0xac,0xd0,0x8c,0xad,0xd0,0xa4,0x24,
  0x84,0xa3,0xb9,0x2c,0x27,0xf0,0x10,0xa6,0x25,0x20,0x0f,0x5b,
  0x8a,0x18,0x65,0xa0,0x85,0xa0,0x98,0x65,0xa1,0x85,0xa1,0xa5,
  0x23,0x85,0xc2,0xa5,0x92,0x29,0x07,0x85,0x92,0xe6,0x08,0xa9,
  0x08,0x38,0xe5,0x92,0xc5,0x8e,0x90,0x02,0xa5,0x8e,0x85,0x9e,
  0xa5,0x22,0x48,0xa5,0x21,0x48,0xa5,0xc0,0x85,0x91,0xa5,0xc2,
  0x85,0xa2,0x73,0xa0,0x20,0xbe,0x20,0x02,0x00,
 };
 if(!cpu || !cycles || (cpu->p&0x28u) || !ub0_render_clip_frame(b) ||
    !ub0_render_saved_code(b,0x21ef,(const uint8_t[]){0x07,0xce,0x70,0x1c,0xa2},5) ||
    !jb29_code(b,0xd021,code,sizeof code)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
 if(c.sp!=((c.pc==0xd060u || c.pc==0xd062u)?0xedu:
    (c.pc>=0xd063u && c.pc<=0xd06bu)?0xecu:0xeeu)) return false;
 switch(c.pc) {
 case 0xd021: c.a=0x3c; jb29_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xd023: c.y=0xd5; jb29_nz(&c,c.y); c.pc+=2; n=2; break;
 case 0xd025: case 0xd028:
  if(!jb29_write(b,c.pc==0xd025u?0xd0ac:0xd0ad,c.pc==0xd025u?c.a:c.y)) return false;
  c.pc+=3; n=5; break;
 case 0xd02b: case 0xd034:
  if(!jb29_read(b,c.pc==0xd02bu?0x2024:0x2025,&v)) return false;
  if(c.pc==0xd02bu) c.y=v; else c.x=v;
  jb29_nz(&c,v); c.pc+=2; n=4; break;
 case 0xd02d: case 0xd046: case 0xd04c: case 0xd05b:
  if(!jb29_write(b,c.pc==0xd02du?0x20a3:c.pc==0xd046u?0x20c2:
      c.pc==0xd04cu?0x2092:0x209e,c.pc==0xd02du?c.y:c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xd02f:
  if(!jb29_read(b,(uint16_t)(0x272cu+c.y),&c.a)) return false;
  jb29_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xd032: c.pc=(c.p&2u)?0xd044:0xd034; n=(c.p&2u)?4:2; break;
 case 0xd036:
  if(!jb29_push(b,&c,0xd0) || !jb29_push(b,&c,0x38)) return false;
  c.pc=0x5b0f; n=7; break;
 case 0xd039: c.a=c.x; jb29_nz(&c,c.a); ++c.pc; n=2; break;
 case 0xd03a: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0xd03b: case 0xd040:
  if(!jb29_read(b,c.pc==0xd03bu?0x20a0:0x20a1,&v)) return false;
  ub0_adc(&c,v); c.pc+=2; n=4; break;
 case 0xd03d: case 0xd042:
  if(!jb29_write(b,c.pc==0xd03du?0x20a0:0x20a1,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xd03f: c.a=c.y; jb29_nz(&c,c.a); ++c.pc; n=2; break;
 case 0xd044: case 0xd048: case 0xd050: case 0xd059:
 case 0xd05d: case 0xd060: case 0xd063: case 0xd067:
  if(c.pc==0xd050u) c.a=8;
  else if(!jb29_read(b,(uint16_t)(0x2000u|(c.pc==0xd044u?0x23u:
     c.pc==0xd048u?0x92u:c.pc==0xd059u?0x8eu:c.pc==0xd05du?0x22u:
     c.pc==0xd060u?0x21u:c.pc==0xd063u?0xc0u:0xc2u)),&c.a)) return false;
  jb29_nz(&c,c.a); c.pc+=2; n=c.pc==0xd052u?2:4; break;
 case 0xd04a: c.a&=7u; jb29_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xd04e:
  if(!jb29_read(b,0x2008,&v) || !jb29_write(b,0x2008,(uint8_t)(v+1u))) return false;
  jb29_nz(&c,(uint8_t)(v+1u)); c.pc+=2; n=6; break;
 case 0xd052: c.p|=1u; ++c.pc; n=2; break;
 case 0xd053:
  if(!jb29_read(b,0x2092,&v)) return false;
  ub0_adc(&c,(uint8_t)~v); c.pc+=2; n=4; break;
 case 0xd055:
  if(!jb29_read(b,0x208e,&v)) return false;
  c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); jb29_nz(&c,(uint8_t)(c.a-v));
  c.pc+=2; n=4; break;
 case 0xd057: c.pc=(c.p&1u)?0xd05b:0xd059; n=(c.p&1u)?4:2; break;
 case 0xd05f: case 0xd062:
  if(!jb29_push(b,&c,c.a)) return false;
  ++c.pc; n=3; break;
 case 0xd065: case 0xd069:
  if(!jb29_write(b,c.pc==0xd065u?0x2091:0x20a2,c.a)) return false;
  c.pc+=2; n=4; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
