#ifndef THERON_V1_NATIVE_SCENE_JP_RENDER_H
#define THERON_V1_NATIVE_SCENE_JP_RENDER_H
#include "theron_v1_native_scene_jp_b29f_work.h"
#include "theron_v1_native_scene_jp_b368.h"
#include "theron_v1_native_scene_jp_b431.h"

/* Source-selected $AE38 renderer prefix. Its table loads and patches
 * are live bus operations. Only the instruction starts in this prefix
 * are accepted, and the mapper calls retain their original stack writes. */
static inline bool jb29_pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ ++c->sp; return jb29_read(b,(uint16_t)(0x2100u|c->sp),v); }
static inline bool jb29_mapper(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,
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
    !jb29_pop(b,c,&c->a) || !jb29_pop(b,c,&v) || !jb29_pop(b,c,&lo) ||
    !jb29_pop(b,c,&hi)) return false;
 c->p=p; c->pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); return true;
}
typedef enum { THERON_JP_RENDER_INVALID=-1, THERON_JP_RENDER_STEP,
 THERON_JP_RENDER_CALL } TheronV1JpRenderResult;
static inline TheronV1JpRenderResult theron_v1_native_scene_jp_render_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={
  0x3a,0x0a,0xa8,0xa9,0x0c,0x20,0xe7,0x44,0xa5,0x29,0x0a,0xaa,
  0xbd,0x36,0x6a,0x85,0x14,0xbd,0x37,0x6a,0x85,0x15,0xb1,0x14,
  0x8d,0xac,0x27,0xc8,0xb1,0x14,0xfa,0x48,0xa9,0x0c,0x20,0xe7,
  0x44,0x68,0x48,0x29,0x3f,0xda,0x1a,0x1a,0x0a,0x18,0x7d,0xf6,
  0x6d,0xaa,0xbd,0x1d,0x6e,0x8d,0xc0,0xae,0xbd,0x4f,0x6e,0x8d,
  0xc1,0xae,0xbd,0x81,0x6e,0x8d,0xc2,0xae,0xfa,0xda,0xbd,0xb3,
  0x6e,0x8d,0xc3,0xae,0xbd,0xc0,0x6e,0x8d,0x27,0x27,0x8a,0x18,
  0x6d,0xac,0x27,0xaa,0xbd,0xcd,0x6e,0x8d,0xc4,0xae,0xbd,0x83,
  0x6f,0x8d,0xc5,0xae,0xad,0x27,0x27,0xf0,0x0d,0xc9,0x15,0xd0,
  0x04,0xa9,0x10,0x80,0x02,0xa9,0x20,0x8d,0x9d,0x27,0xa2,0xf4,
  0xa0,0xcd,0x8e,0xbe,0xae,0x8c,0xbf,0xae,0xa9,0x01,0x20,0x05,
  0x45,0x20,0xf4,0xcd,
 };
 static const uint8_t starts[]={0,1,2,3,5,8,10,11,12,15,17,20,22,24,27,28,30,31,32,34,37,38,39,41,42,43,44,45,46,49,50,53,56,59,62,65,68,69,70,73,76,79,82,83,84,87,88,91,94,97,100,103,105,107,109,111,113,115,118,120,122,125,128,130,133};
 if(!b || !cpu || !cycles || (cpu->p&0x28u) || !b->bound ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[3]<0x68 || b->mpr[3]>0x87 || b->mpr[4]<0x68 || b->mpr[4]>0x87 ||
    b->mpr[5]!=0x70 || b->mpr[6]!=0x69 || b->mpr[7]!=0 ||
    !jb29_code(b,0x21f8,(const uint8_t[]){0x27,0xb0,0,0,0x29,0x42,0x76,0x40},8))
    return THERON_JP_RENDER_INVALID;
 TheronV1ColdCpu c=*cpu;
 unsigned off=(uint16_t)(c.pc-0xae38u),i;
 for(i=0;i<sizeof starts && starts[i]!=off;i++) {}
 uint8_t lo,hi;
 if(i==sizeof starts || !jb29_read(b,0x21f6,&lo) || !jb29_read(b,0x21f7,&hi) ||
    !( (hi==0xb2u && (lo==0xc1u || lo==0xc8u)) ||
       (hi==0xb3u && (lo==0x8au || lo==0x91u) && (jb368_root(b) || jb368_render_root(b))) ||
       (hi==0xb4u && lo==0x44u && jb431_render_origin(b)) ) || !jb29_code(b,0xae38,code,sizeof code)) return THERON_JP_RENDER_INVALID;
 /* $PLX at $AE56 restores the caller's X. The remaining temporary
  * pushes have a fixed depth at each instruction boundary. */
 uint8_t sp= c.pc<=0xae56u?0xf4u:c.pc<=0xae57u?0xf5u:
             c.pc<=0xae5du?0xf4u:c.pc==0xae5eu?0xf5u:c.pc<=0xae61u?0xf4u:
             c.pc<=0xae7cu?0xf3u:c.pc<=0xae7du?0xf4u:0xf3u;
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
  if(c.pc==0xae3du || c.pc==0xae5au || c.pc==0xaebau) {
   unsigned page=c.pc==0xaebau?6:3;
   if(!jb29_mapper(b,&c,addr,page)) return THERON_JP_RENDER_INVALID;
   n=39;
  } else if(c.pc==0xaebdu) {
   if(!jb29_push(b,&c,0xae) || !jb29_push(b,&c,0xbf)) return THERON_JP_RENDER_INVALID;
   c.pc=addr; n=7; r=THERON_JP_RENDER_CALL;
  } else return THERON_JP_RENDER_INVALID;
  break;
 default: return THERON_JP_RENDER_INVALID;
 }
 *cpu=c; *cycles=n; return r;
}
#endif
