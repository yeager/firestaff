#ifndef THERON_V1_NATIVE_SCENE_JP_RENDER_FIELDS_H
#define THERON_V1_NATIVE_SCENE_JP_RENDER_FIELDS_H
#include "theron_v1_native_scene_jp_render_clip.h"

/* $C247 uses the descriptor assembled by $AE38 and mapped by $C200.
 * Its bit branches and pointer reads operate on the live source data. */
static inline bool jb29_render_fields_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={
  0x3f,0x98,0x0a,0xc8,0xb1,0x01,0x85,0xa2,0xc8,0xb1,0x01,0x85,
  0xa3,0x9c,0x22,0x27,0x9c,0x23,0x27,0x9c,0x24,0x27,0x5f,0x98,
  0x19,0xc8,0xb1,0x01,0x8d,0x22,0x27,0x10,0x03,0xce,0x23,0x27,
  0xc8,0xb1,0x01,0xaf,0x98,0x05,0x8d,0x24,0x27,0x80,0x03,0x8d,
  0x2a,0x27,0xc8,0x8c,0x2b,0x27,0x4f,0x98,0x12,0x0e,0x22,0x27,
  0x2e,0x23,0x27,0x0e,0x22,0x27,0x2e,0x23,0x27,0x0e,0x22,0x27,
  0x2e,0x23,0x27,0xa5,0x07,0x0a,0x0a,0x0a,0x8d,0x9f,0x27,0xaa,
  0xbd,0x42,0x48,0x85,0x26,0x64,0x23,0x64,0x24,0xc2,0xb1,0xa0,
  0x85,0x25,0xc8,0xb1,0xa0,0x85,0x90,0xc8,0xb1,0xa0,0x85,0x91,
  0xc8,0xb1,0xa0,0x85,0x92,0xc8,0xb1,0xa0,0x85,0x93,0xc8,0x60,
 };
 static const uint8_t starts[]={0,3,4,6,8,9,11,13,16,19,22,25,26,28,31,33,36,37,39,42,45,47,50,51,54,57,60,63,66,69,72,75,77,78,79,80,83,84,87,89,91,93,94,96,98,99,101,103,104,106,108,109,111,113,114,116,118,119};
 bool row=b && b->mpr[2]==0x68 && b->mpr[5]==0x70 && b->mpr[6]==0x69 &&
  jb29_code(b,0x21f2,(const uint8_t[]){0xa7,0xc3,0x99,0xc1,0x4d,0xa2,0x27,0xb0},8) &&
  jb29_code(b,0x2001,(const uint8_t[]){0xfc,0xb7,0x97,0xc1},4) &&
  jb29_code(b,0xc3a5,(const uint8_t[]){0x20,0x00,0xc2},3) &&
  jb29_code(b,0xb7fa,(const uint8_t[]){0x20,0x88,0xc1},3);
 if(!cpu || !cycles || (cpu->p&0x28u) ||
    !(row ? cpu->sp==0xf1u :
      (cpu->sp==0xedu && jb29_render_clip_frame(b) &&
       (jb29_code(b,0x21ee,(const uint8_t[]){0x16,0xce,0xf8,0xcd,0x0e,0xa2},6) ||
        (jb368_render_clip_origin(b) &&
         jb29_code(b,0x21ee,(const uint8_t[]){0x16,0xce,0xf8,0xcd,0x17,0xa2},6))) &&
       jb29_code(b,0x2001,(const uint8_t[]){0xbf,0xae,0xf7,0xcd},4))) ||
    !jb29_code(b,0xc247,code,sizeof code)) return false;
 TheronV1ColdCpu c=*cpu;
 unsigned off=(uint16_t)(c.pc-0xc247u),i;
 for(i=0;i<sizeof starts && starts[i]!=off;i++) {}
 if(i==sizeof starts) return false;
 uint8_t op=code[off],v,lo,hi; unsigned n=0;
 uint16_t addr=off+2<sizeof code ? (uint16_t)(code[off+1]|((unsigned)code[off+2]<<8)) : 0;
 switch(op) {
 case 0x3f: case 0x5f: case 0xaf: case 0x4f: {
  unsigned bit=op==0x3f?3u:op==0x5f?5u:op==0xaf?2u:4u;
  if(!jb29_read(b,(uint16_t)(0x2000u|code[off+1]),&v)) return false;
  bool take=op==0xaf?!!(v&(1u<<bit)):!(v&(1u<<bit));
  c.pc=(uint16_t)(c.pc+3u+(take?(int8_t)code[off+2]:0)); n=take?8:6; break;
 }
 case 0xc8: ++c.y; jb29_nz(&c,c.y); ++c.pc; n=2; break;
 case 0xb1:
  if(!jb29_read(b,(uint16_t)(0x2000u|code[off+1]),&lo) ||
     !jb29_read(b,(uint16_t)(0x2000u|(uint8_t)(code[off+1]+1u)),&hi) ||
     !jb29_read(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
  jb29_nz(&c,c.a); c.pc+=2; n=7; break;
 case 0x85: case 0x8d: case 0x8c: case 0x9c: case 0x64:
  if(!jb29_write(b,op==0x85 || op==0x64?(uint16_t)(0x2000u|code[off+1]):addr,
      op==0x9c || op==0x64?0:op==0x8c?c.y:c.a)) return false;
  c.pc+=op==0x85 || op==0x64?2:3; n=op==0x85 || op==0x64?4:5; break;
 case 0x10: case 0x80: {
  bool take=op==0x80 || !(c.p&0x80u);
  c.pc=(uint16_t)(c.pc+2u+(take?(int8_t)code[off+1]:0)); n=take?4:2; break;
 }
 case 0xce: case 0x0e: case 0x2e:
  if(!jb29_read(b,addr,&v)) return false;
  if(op==0xce) --v;
  else {
   uint8_t carry=c.p&1u;
   c.p=(uint8_t)((c.p&~1u)|(v>>7)); v=(uint8_t)((v<<1)|(op==0x2e?carry:0u));
  }
  if(!jb29_write(b,addr,v)) return false;
  jb29_nz(&c,v); c.pc+=3; n=7; break;
 case 0xa5:
  if(!jb29_read(b,(uint16_t)(0x2000u|code[off+1]),&c.a)) return false;
  jb29_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0x0a: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
  jb29_nz(&c,c.a); ++c.pc; n=2; break;
 case 0xaa: c.x=c.a; jb29_nz(&c,c.x); ++c.pc; n=2; break;
 case 0xbd:
  if(!jb29_read(b,(uint16_t)(addr+c.x),&c.a)) return false;
  jb29_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xc2: c.y=0; ++c.pc; n=2; break;
 case 0x60:
  if(!jb29_pop(b,&c,&lo) || !jb29_pop(b,&c,&hi) ||
   !(row ? (lo==0xa7 && hi==0xc3) : (lo==0x16 && hi==0xce))) return false;
  c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
