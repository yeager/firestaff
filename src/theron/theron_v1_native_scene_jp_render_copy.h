#ifndef THERON_V1_NATIVE_SCENE_JP_RENDER_COPY_H
#define THERON_V1_NATIVE_SCENE_JP_RENDER_COPY_H
#include "theron_v1_native_scene_jp_render_project.h"

/* $C364 projects the clipped rectangle into the output coordinates. */
static inline bool jb29_render_output_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={
  0x84,0x15,0x0a,0x26,0x15,0x0a,0x26,0x15,0x0a,0x26,0x15,0x0a,0x26,0x15,
  0xae,0x9f,0x27,0x18,0x7d,0x44,0x48,0x85,0x21,0xa5,0x15,0x7d,0x45,0x48,
  0x85,0x22,0xa5,0x26,0x64,0x95,0x0a,0x26,0x95,0x0a,0x26,0x95,0x0a,0x26,
  0x95,0x0a,0x26,0x95,0x85,0x94,0xa2,0x10,0x0f,0x27,0x02,0xa2,0xf0,0x86,
  0x96,0x60
 };
 if(!cpu || !cycles || (cpu->p&0x28u) || !jb29_render_clip_frame(b) ||
    !jb29_code(b,0x2001,(const uint8_t[]){0xbf,0xae,0xf7,0xcd},4) ||
    !(jb29_code(b,0x21f2,(const uint8_t[]){0x0e,0xa2,0x07,0x0d},4) ||
      (cpu->pc==0xcdf9u && jb368_render_clip_origin(b) &&
       jb29_code(b,0x21ee,(const uint8_t[]){0x88,0xce,0xf8,0xcd,0x17,0xa2,0x09,0x0d},8))) ||
    (((cpu->pc>=0xc364u && cpu->pc<=0xc39du) || (cpu->pc>=0xcf53u && cpu->pc<=0xcf5fu)) &&
      !jb29_code(b,0x21ee,(const uint8_t[]){0x52,0xcf,0xf8,0xcd,0x0e,0xa2},6)) ||
    !jb29_code(b,0xc364,code,sizeof code) ||
    !jb29_code(b,0xcf53,(const uint8_t[]){0x64,0x9b,0xa5,0x9c,0xc9,0xff,0xf0,0x02,0xe6,0x9b,0xa9,0x01,0x60},13) ||
    !jb29_code(b,0xcdf9,(const uint8_t[]){0xf0,0x10,0x73,0x90,0x20,0x97,0x28,0x04,0x00,0x43,0x20,0x48,0x20,0xc0,0xcf},15)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 if(c.pc>=0xc364u && c.pc<=0xc39du && c.sp!=0xedu) return false;
 if(c.pc>=0xcf53u && c.pc<=0xcf5fu && c.sp!=0xefu) return false;
 if(c.pc>=0xcdf9u && c.pc<=0xce05u &&
    c.sp!=(c.pc==0xce05u?0xf0u:0xf1u)) return false;
 if(c.pc==0xcfc0u && c.sp!=0xeeu) return false;
 switch(c.pc) {
 case 0xc364:
  if(!jb29_write(b,0x2015,c.y)) return false;
  c.pc+=2; n=4; break;
 case 0xc366: case 0xc369: case 0xc36c: case 0xc36f:
 case 0xc386: case 0xc389: case 0xc38c: case 0xc38f:
  c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
  jb29_nz(&c,c.a); ++c.pc; n=2; break;
 case 0xc367: case 0xc36a: case 0xc36d: case 0xc370:
 case 0xc387: case 0xc38a: case 0xc38d: case 0xc390: {
  uint16_t a=c.pc<0xc382u?0x2015:0x2095;
  if(!jb29_read(b,a,&v)) return false;
  unsigned r=((unsigned)v<<1)|(c.p&1u);
  c.p=(uint8_t)((c.p&~1u)|(r>>8)); v=(uint8_t)r; jb29_nz(&c,v);
  if(!jb29_write(b,a,v)) return false;
  c.pc+=2; n=6; break;
 }
 case 0xc372:
  if(!jb29_read(b,0x279f,&c.x)) return false;
  jb29_nz(&c,c.x); c.pc+=3; n=5; break;
 case 0xc375: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0xc376: case 0xc37d:
  if(!jb29_read(b,(uint16_t)((c.pc==0xc376u?0x4844u:0x4845u)+c.x),&v)) return false;
  jb29_adc(&c,v); c.pc+=3; n=5; break;
 case 0xc379: case 0xc380: case 0xc392:
  if(!jb29_write(b,c.pc==0xc379u?0x2021:c.pc==0xc380u?0x2022:0x2094,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xc37b: case 0xc382:
  if(!jb29_read(b,c.pc==0xc37bu?0x2015:0x2026,&c.a)) return false;
  jb29_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xc384: case 0xcf53:
  if(!jb29_write(b,c.pc==0xc384u?0x2095:0x209b,0)) return false;
  c.pc+=2; n=4; break;
 case 0xc394: case 0xc399:
  c.x=c.pc==0xc394u?0x10:0xf0; jb29_nz(&c,c.x); c.pc+=2; n=2; break;
 case 0xc396: {
  if(!jb29_read(b,0x2027,&v)) return false;
  bool take=!(v&1u); c.pc=take?0xc39b:0xc399; n=take?8:6; break;
 }
 case 0xc39b:
  if(!jb29_write(b,0x2096,c.x)) return false;
  c.pc+=2; n=4; break;
 case 0xc39d: case 0xcf5f:
  if(!jb29_pop(b,&c,&lo) || !jb29_pop(b,&c,&hi) ||
     (c.pc==0xc39du?(lo!=0x52 || hi!=0xcf):(lo!=0xf8 || hi!=0xcd))) return false;
  c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
 case 0xcf55:
  if(!jb29_read(b,0x209c,&c.a)) return false;
  jb29_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xcf57:
  c.p=(uint8_t)((c.p&~1u)|(c.a==0xff)); jb29_nz(&c,(uint8_t)(c.a-0xff));
  c.pc+=2; n=2; break;
 case 0xcf59: c.pc=(c.p&2u)?0xcf5d:0xcf5b; n=(c.p&2u)?4:2; break;
 case 0xcf5b:
  if(!jb29_read(b,0x209b,&v) || !jb29_write(b,0x209b,(uint8_t)(v+1u))) return false;
  jb29_nz(&c,(uint8_t)(v+1u)); c.pc+=2; n=6; break;
 case 0xcf5d: c.a=1; jb29_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xcdf9: c.pc=(c.p&2u)?0xce0b:0xcdfb; n=(c.p&2u)?4:2; break;
 case 0xcdfb: return false; /* Timed TII is dispatched by the caller. */
 case 0xce02:
  c.a=b->mpr[5]; jb29_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xce04:
  if(!jb29_push(b,&c,c.a)) return false;
  ++c.pc; n=3; break;
 case 0xce05:
  if(!jb29_push(b,&c,0xce) || !jb29_push(b,&c,0x07)) return false;
  c.pc=0xcfc0; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
