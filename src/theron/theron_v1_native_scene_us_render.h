#ifndef THERON_V1_NATIVE_SCENE_US_RENDER_H
#define THERON_V1_NATIVE_SCENE_US_RENDER_H
#include "theron_v1_native_scene_jp_render.h"
#include "theron_v1_native_scene_us_b0a8.h"

/* $ADBF saves the descriptor's X before entering $AEBB. The two
 * source-selected callers use different X values and return addresses. */
static inline bool ub0_render_caller_return(TheronV1SceneColdMappedBus *b)
{
 if(jb29_code(b,0x21f6,(const uint8_t[]){0x44,0xb3},2) ||
    jb29_code(b,0x21f6,(const uint8_t[]){0x4b,0xb3},2)) return true;
 if(jb29_code(b,0x21f6,(const uint8_t[]){0x36,0xb7},2))
  return jb29_code(b,0xb0a9,(const uint8_t[]){0x1e,0xb7},2) &&
   jb29_code(b,0xb734,(const uint8_t[]){0x20,0xbf,0xad},3);
 if(jb29_code(b,0x21f6,(const uint8_t[]){0x73,0xb6},2))
  return jb29_code(b,0xb0a9,(const uint8_t[]){0x51,0xb6},2) &&
   jb29_code(b,0xb671,(const uint8_t[]){0x20,0xbf,0xad},3);
 if(jb29_code(b,0x21f6,(const uint8_t[]){0xa6,0xb5},2))
  return jb29_code(b,0xb0a9,(const uint8_t[]){0x84,0xb5},2) &&
   jb29_code(b,0xb5a4,(const uint8_t[]){0x20,0xbf,0xad},3);
 if(jb29_code(b,0x21f6,(const uint8_t[]){0xc7,0xb4},2))
  return jb29_code(b,0xb0a9,(const uint8_t[]){0xb4,0xb4},2) &&
   jb29_code(b,0xb4c5,(const uint8_t[]){0x20,0xbf,0xad},3);
 return jb29_code(b,0xb0a9,(const uint8_t[]){0xeb,0xb3},2) &&
  jb29_code(b,0xb40b,(const uint8_t[]){0x20,0xbf,0xad,0xa5,0x4f,0xa2,0x09,0x20,0xbf,0xad},10) &&
  (jb29_code(b,0x21f6,(const uint8_t[]){0x0d,0xb4},2) ||
   jb29_code(b,0x21f6,(const uint8_t[]){0x14,0xb4},2));
}
static inline bool ub0_render_caller_frame(TheronV1SceneColdMappedBus *b)
{
 uint8_t x;
 if(!jb29_read(b,0x21f4,&x)) return false;
 if(x==5u || x==7u)
  return jb29_code(b,0x21f6,x==5u?(const uint8_t[]){0x44,0xb3}:
                                      (const uint8_t[]){0x4b,0xb3},2);
 if(x==12u) return jb29_code(b,0xb0a9,(const uint8_t[]){0x1e,0xb7},2) &&
  jb29_code(b,0xb734,(const uint8_t[]){0x20,0xbf,0xad},3) &&
  jb29_code(b,0x21f6,(const uint8_t[]){0x36,0xb7},2);
 if(x==11u) return jb29_code(b,0xb0a9,(const uint8_t[]){0x51,0xb6},2) &&
  jb29_code(b,0xb671,(const uint8_t[]){0x20,0xbf,0xad},3) &&
  jb29_code(b,0x21f6,(const uint8_t[]){0x73,0xb6},2);
 if(x==10u) return jb29_code(b,0xb0a9,(const uint8_t[]){0x84,0xb5},2) &&
  jb29_code(b,0xb5a4,(const uint8_t[]){0x20,0xbf,0xad},3) &&
  jb29_code(b,0x21f6,(const uint8_t[]){0xa6,0xb5},2);
 if(x==8u) return jb29_code(b,0xb0a9,(const uint8_t[]){0xb4,0xb4},2) &&
  jb29_code(b,0xb4c5,(const uint8_t[]){0x20,0xbf,0xad},3) &&
  jb29_code(b,0x21f6,(const uint8_t[]){0xc7,0xb4},2);
 if(x!=6u && x!=9u) return false;
 return jb29_code(b,0xb0a9,(const uint8_t[]){0xeb,0xb3},2) &&
  jb29_code(b,0xb40b,(const uint8_t[]){0x20,0xbf,0xad,0xa5,0x4f,0xa2,0x09,0x20,0xbf,0xad},10) &&
  jb29_code(b,0x21f6,x==6u?(const uint8_t[]){0x0d,0xb4}:
                              (const uint8_t[]){0x14,0xb4},2);
}
static inline TheronV1JpRenderResult theron_v1_native_scene_us_render_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={
  0x3a,0x0a,0xa8,0xa9,0x0c,0x20,0xed,0x44,0xa5,0x29,0x0a,0xaa,0xbd,0x0a,0x6a,0x85,
  0x14,0xbd,0x0b,0x6a,0x85,0x15,0xb1,0x14,0x8d,0xac,0x27,0xc8,0xb1,0x14,0xfa,0x48,
  0xa9,0x0c,0x20,0xed,0x44,0x68,0x48,0x29,0x3f,0xda,0x1a,0x1a,0x0a,0x18,0x7d,0xca,
  0x6d,0xaa,0xbd,0xf1,0x6d,0x8d,0x43,0xaf,0xbd,0x23,0x6e,0x8d,0x44,0xaf,0xbd,0x55,
  0x6e,0x8d,0x45,0xaf,0xfa,0xda,0xbd,0x87,0x6e,0x8d,0x46,0xaf,0xbd,0x94,0x6e,0x8d,
  0x27,0x27,0x8a,0x18,0x6d,0xac,0x27,0xaa,0xbd,0xa1,0x6e,0x8d,0x47,0xaf,0xbd,0x57,
  0x6f,0x8d,0x48,0xaf,0xad,0x27,0x27,0xf0,0x0d,0xc9,0x15,0xd0,0x04,0xa9,0x10,0x80,
  0x02,0xa9,0x20,0x8d,0x9d,0x27,0xa2,0xf4,0xa0,0xcd,0x8e,0x41,0xaf,0x8c,0x42,0xaf,
  0xa9,0x01,0x20,0x0b,0x45,0x20,0xf4,0xcd,
 };
 static const uint8_t starts[]={0,1,2,3,5,8,10,11,12,15,17,20,22,24,27,28,30,31,32,34,37,38,39,41,42,43,44,45,46,49,50,53,56,59,62,65,68,69,70,73,76,79,82,83,84,87,88,91,94,97,100,103,105,107,109,111,113,115,118,120,122,125,128,130,133};
 if(!b || !cpu || !cycles || (cpu->p&0x28u) || !b->bound ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[3]<0x68 || b->mpr[3]>0x87 || b->mpr[4]<0x68 || b->mpr[4]>0x87 ||
    b->mpr[5]!=0x70 || b->mpr[6]!=0x69 || b->mpr[7]!=0 ||
    !jb29_code(b,0x21f8,(const uint8_t[]){0xaa,0xb0,0,0,0x2c,0x42,0x76,0x40},8))
    return THERON_JP_RENDER_INVALID;
 TheronV1ColdCpu c=*cpu;
 unsigned off=(uint16_t)(c.pc-0xaebbu),i;
 for(i=0;i<sizeof starts && starts[i]!=off;i++) {}
 uint8_t lo,hi;
 if(i==sizeof starts || !ub0_render_caller_return(b) || !jb29_code(b,0xaebb,code,sizeof code)) return THERON_JP_RENDER_INVALID;
 /* $PLX at $AE56 restores the caller's X. The remaining temporary
  * pushes have a fixed depth at each instruction boundary. */
 uint8_t sp= c.pc<=0xaed9u?0xf4u:c.pc<=0xaedau?0xf5u:
             c.pc<=0xaee0u?0xf4u:c.pc==0xaee1u?0xf5u:c.pc<=0xaee4u?0xf4u:
             c.pc<=0xaeffu?0xf3u:c.pc<=0xaf00u?0xf4u:0xf3u;
 if(c.sp!=sp) return THERON_JP_RENDER_INVALID;
 uint8_t v,op=code[off]; unsigned n=0;
 uint16_t addr=off+2<sizeof code ? (uint16_t)(code[off+1]|((unsigned)code[off+2]<<8)) : 0;
 TheronV1JpRenderResult r=THERON_JP_RENDER_STEP;
 switch(op) {
 case 0x3a: --c.a; jb29_nz(&c,c.a); ++c.pc; n=2; break;
 case 0x0a: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
  jb29_nz(&c,c.a); ++c.pc; n=2; break;
 case 0xa8: c.y=c.a; jb29_nz(&c,c.y); ++c.pc; n=2; break;
 case 0xaa: c.x=c.a; jb29_nz(&c,c.x); ++c.pc; n=2; break;
 case 0x8a: c.a=c.x; jb29_nz(&c,c.a); ++c.pc; n=2; break;
 case 0xc8: ++c.y; jb29_nz(&c,c.y); ++c.pc; n=2; break;
 case 0x1a: ++c.a; jb29_nz(&c,c.a); ++c.pc; n=2; break;
 case 0xa9: case 0xa2: case 0xa0: case 0x29:
  v=code[off+1]; if(op==0xa9) c.a=v; else if(op==0xa2) c.x=v;
  else if(op==0xa0) c.y=v; else c.a&=v;
  jb29_nz(&c,op==0xa2?c.x:op==0xa0?c.y:c.a); c.pc+=2; n=2; break;
 case 0xa5:
  if(!jb29_read(b,(uint16_t)(0x2000u|code[off+1]),&c.a)) return THERON_JP_RENDER_INVALID;
  jb29_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xbd: case 0x7d:
  if(!jb29_read(b,(uint16_t)(addr+c.x),&v)) return THERON_JP_RENDER_INVALID;
  if(op==0xbd) c.a=v;
  else { unsigned sum=c.a+v+(c.p&1u); uint8_t a=c.a; c.a=(uint8_t)sum;
   c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|((~(a^v)&(a^c.a)&0x80u)?0x40u:0u)); }
  jb29_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xb1:
  if(!jb29_read(b,(uint16_t)(0x2000u|code[off+1]),&lo) ||
     !jb29_read(b,(uint16_t)(0x2000u|(uint8_t)(code[off+1]+1u)),&hi) ||
     !jb29_read(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a))
    return THERON_JP_RENDER_INVALID;
  jb29_nz(&c,c.a); c.pc+=2; n=7; break;
 case 0x85: case 0x8d: case 0x8e: case 0x8c:
  if(!jb29_write(b,op==0x85?(uint16_t)(0x2000u|code[off+1]):addr,
     op==0x8e?c.x:op==0x8c?c.y:c.a)) return THERON_JP_RENDER_INVALID;
  c.pc+=op==0x85?2:3; n=op==0x85?4:5; break;
 case 0xfa:
  if(!jb29_pop(b,&c,&c.x)) return THERON_JP_RENDER_INVALID;
  jb29_nz(&c,c.x); ++c.pc; n=4; break;
 case 0x68:
  if(!jb29_pop(b,&c,&c.a)) return THERON_JP_RENDER_INVALID;
  jb29_nz(&c,c.a); ++c.pc; n=4; break;
 case 0xda: case 0x48:
  if(!jb29_push(b,&c,op==0xda?c.x:c.a)) return THERON_JP_RENDER_INVALID;
  ++c.pc; n=3; break;
 case 0x18: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0x6d: {
  if(!jb29_read(b,addr,&v)) return THERON_JP_RENDER_INVALID;
  unsigned sum=c.a+v+(c.p&1u); uint8_t a=c.a; c.a=(uint8_t)sum;
  c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|((~(a^v)&(a^c.a)&0x80u)?0x40u:0u));
  jb29_nz(&c,c.a); c.pc+=3; n=5; break;
 }
 case 0xad:
  if(!jb29_read(b,addr,&c.a)) return THERON_JP_RENDER_INVALID;
  jb29_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xc9:
  v=code[off+1]; c.p=(uint8_t)((c.p&~1u)|(c.a>=v?1u:0u));
  jb29_nz(&c,(uint8_t)(c.a-v)); c.pc+=2; n=2; break;
 case 0xf0: case 0xd0: case 0x80: {
  bool take=op==0x80 || (op==0xf0?!!(c.p&2u):!(c.p&2u));
  c.pc=(uint16_t)(c.pc+2u+(take?(int8_t)code[off+1]:0)); n=take?4:2; break;
 }
 case 0x20:
  if(c.pc==0xaec0u || c.pc==0xaeddu || c.pc==0xaf3du) {
   unsigned page=c.pc==0xaf3du?6:3;
   if(!jb29_mapper(b,&c,addr,page)) return THERON_JP_RENDER_INVALID;
   n=39;
  } else if(c.pc==0xaf40u) {
   if(!jb29_push(b,&c,0xaf) || !jb29_push(b,&c,0x42)) return THERON_JP_RENDER_INVALID;
   c.pc=addr; n=7; r=THERON_JP_RENDER_CALL;
  } else return THERON_JP_RENDER_INVALID;
  break;
 default: return THERON_JP_RENDER_INVALID;
 }
 *cpu=c; *cycles=n; return r;
}
#endif
