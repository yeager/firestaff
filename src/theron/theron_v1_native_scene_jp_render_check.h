#ifndef THERON_V1_NATIVE_SCENE_JP_RENDER_CHECK_H
#define THERON_V1_NATIVE_SCENE_JP_RENDER_CHECK_H
#include "theron_v1_native_scene_jp_render_bounds.h"

/* $C321 clips the computed rectangle. Its $C312 branch discards the
 * immediate caller and returns through the enclosing $CE14 BSR. */
static inline bool jb29_render_check_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={
  0xad,0x1f,0x27,0xc5,0x92,0x90,0x0f,0xf0,0x0d,0x38,0xe5,0x92,
  0x18,0x65,0x24,0x85,0x24,0xad,0x1f,0x27,0x85,0x92,0xad,0x20,
  0x27,0x0a,0x0a,0x0a,0x85,0x14,0xa5,0x91,0x38,0xe5,0x14,0x85,
  0x91,0xad,0x1e,0x27,0xc5,0x91,0xb0,0x02,0x85,0x91,0xa5,0x90,
  0xc5,0x91,0xb0,0xbd,0xa5,0x93,0x38,0xed,0x21,0x27,0x85,0x93,
  0xa5,0x92,0xc5,0x93,0xb0,0xaf,0x60,
 };
 if(!cpu || !cycles || (cpu->p&0x28u) || !jb29_render_clip_frame(b) ||
    !jb29_code(b,0x2001,(const uint8_t[]){0xbf,0xae,0xf7,0xcd},4) ||
    !jb368_render_saved_code(b,0x21f0,(const uint8_t[]){0xf8,0xcd,0x0e,0xa2},4) ||
    !jb29_code(b,0xc321,code,sizeof code)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 bool early=c.pc>=0xc312u && c.pc<=0xc316u;
 uint8_t sp=early?(c.pc==0xc312u?0xedu:c.pc==0xc313u?0xeeu:0xefu):0xedu;
 if(c.sp!=sp || (early?false:!jb29_code(b,0x21ee,(const uint8_t[]){0xcd,0xce},2)))
  return false;
 switch(c.pc) {
 case 0xc321: case 0xc332: case 0xc337: case 0xc346: {
  uint16_t a=c.pc==0xc321u || c.pc==0xc332u?0x271f:
             c.pc==0xc337u?0x2720:0x271e;
  if(!jb29_read(b,a,&c.a)) return false;
  jb29_nz(&c,c.a); c.pc+=3; n=5; break;
 }
 case 0xc324: case 0xc349: case 0xc351: case 0xc35f:
  if(!jb29_read(b,c.pc==0xc324u?0x2092u:c.pc==0xc349u || c.pc==0xc351u?0x2091u:0x2093u,&v))
   return false;
  c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); jb29_nz(&c,(uint8_t)(c.a-v));
  c.pc+=2; n=4; break;
 case 0xc326: case 0xc328: case 0xc34b: case 0xc353: case 0xc361:
  { bool take=c.pc==0xc328u?!!(c.p&2u):
      c.pc==0xc326u?!(c.p&1u):!!(c.p&1u);
    c.pc=(uint16_t)(c.pc+2u+(take?(int8_t)code[c.pc-0xc321u+1u]:0));
    n=take?4:2; break; }
 case 0xc32a: case 0xc32d: case 0xc341: case 0xc357:
  if(c.pc==0xc32au || c.pc==0xc341u || c.pc==0xc357u) c.p|=1u;
  else c.p&=(uint8_t)~1u;
  ++c.pc; n=2; break;
 case 0xc32b: case 0xc342:
  if(!jb29_read(b,c.pc==0xc32bu?0x2092u:0x2014u,&v)) return false;
  jb29_adc(&c,(uint8_t)~v); c.pc+=2; n=4; break;
 case 0xc32e: case 0xc358:
  if(!jb29_read(b,c.pc==0xc32eu?0x2024u:0x2721u,&v)) return false;
  jb29_adc(&c,c.pc==0xc32eu?v:(uint8_t)~v);
  c.pc+=c.pc==0xc32eu?2u:3u; n=c.pc==0xc330u?4:5; break;
 case 0xc330: case 0xc335: case 0xc33d: case 0xc344: case 0xc34d: case 0xc35b: {
  uint8_t dst=c.pc==0xc330u?0x24:c.pc==0xc335u?0x92:c.pc==0xc33du?0x14:
              c.pc==0xc344u || c.pc==0xc34du?0x91:0x93;
  if(!jb29_write(b,(uint16_t)(0x2000u|dst),c.a)) return false;
  c.pc+=2; n=4; break;
 }
 case 0xc33a: case 0xc33b: case 0xc33c:
  c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
  jb29_nz(&c,c.a); ++c.pc; n=2; break;
 case 0xc33f: case 0xc34f: case 0xc355: case 0xc35d:
  if(!jb29_read(b,c.pc==0xc33fu?0x2091u:c.pc==0xc34fu?0x2090u:c.pc==0xc355u?0x2093u:0x2092u,&c.a))
   return false;
  jb29_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xc363: case 0xc312: case 0xc313: case 0xc316:
  if(c.pc==0xc312u || c.pc==0xc313u) {
   if(!jb29_pop(b,&c,&c.a)) return false;
   jb29_nz(&c,c.a); ++c.pc; n=4;
  } else {
   if(!jb29_pop(b,&c,&lo) || !jb29_pop(b,&c,&hi)) return false;
   c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7;
  }
  break;
 case 0xc314: c.a=0; jb29_nz(&c,c.a); c.pc+=2; n=2; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
