#ifndef THERON_V1_NATIVE_SCENE_JP_RENDER_CLIP_H
#define THERON_V1_NATIVE_SCENE_JP_RENDER_CLIP_H
#include "theron_v1_native_scene_jp_render.h"
#include "theron_v1_native_scene_far_call.h"

/* The $B368 caller has its own $B38A/$B391 return and $B027
 * outer frame. The far dispatcher temporarily maps bank $69. */
static inline bool jb368_render_clip_origin(TheronV1SceneColdMappedBus *b)
{
 uint8_t lo,hi;
 return b && b->bound && ((b->mpr[3]==0x74 && b->mpr[4]==0x81) ||
   (b->mpr[3]>=0x68 && b->mpr[3]<=0x87 &&
    b->mpr[4]>=0x68 && b->mpr[4]<=0x87)) &&
  jb29_read(b,0x21f6,&lo) && jb29_read(b,0x21f7,&hi) &&
  hi==0xb3 && (lo==0x8a || lo==0x91) &&
  jb29_code(b,0x21f8,(const uint8_t[]){0x27,0xb0,0,0,0x29,0x42,0x76,0x40},8) &&
  ((b->mpr[5]==0x70 &&
    jb29_code(b,0xb025,(const uint8_t[]){0x20,0x68,0xb3,0xa9,7,0x4c,0xa3,0x59},8) &&
    jb29_code(b,0xb368,(const uint8_t[]){0xad,0x13,0x27,0x8d,0x1d,0x27},6)) ||
   (b->mpr[5]==0x69 &&
    jb29_code(b,0x21ef,(const uint8_t[]){0x07,0xce,0x70,0x17,0xa2},5) &&
    jb29_code(b,0xd0f4,(const uint8_t[]){0x20,0xdd,0x45,0x57,0xb6},5)));
}
/* A $B368 render saves $A217 in the same slot where $B29F saves
 * $A20E. Accept the alternate word only with the live $B368 frame. */
static inline bool jb368_render_saved_code(TheronV1SceneColdMappedBus *b,
 uint16_t addr,const uint8_t *code,size_t n)
{
 if(jb29_code(b,addr,code,n)) return true;
 if(!jb368_render_clip_origin(b)) return false;
 bool changed=false;
 for(size_t i=0;i<n;i++) {
  uint8_t v;
  if(!jb29_read(b,(uint16_t)(addr+i),&v)) return false;
  if(code[i]==0x0e && i+1<n && code[i+1]==0xa2) {
   if(v!=0x17) return false;
   changed=true;
  } else if(v!=code[i]) return false;
 }
 return changed;
}
static inline bool jb29_render_clip_frame(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t outer[]={0x07,0x0d,0xc8,0xb2,0x27,0xb0,0x00,0x00,0x29,0x42,0x76,0x40};
 static const uint8_t call[]={0x20,0x81,0x59,0x44,0x1b,0xf0,0x10,0x73,
  0x90,0x20,0x97,0x28,0x04,0x00,0x43,0x20,0x48,0x20,0xc0,0xcf,0x68,0x53,0x20};
 if (!b || !b->bound || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
     b->mpr[2]!=0x68 || b->mpr[6]!=0x69 || b->mpr[7]!=0 ||
     !(jb29_code(b,0x21f4,outer,sizeof outer) || jb368_render_clip_origin(b)) || !jb29_code(b,0xcdf4,call,sizeof call))
  return false;
 if (b->mpr[5]==0x70)
  return jb29_code(b,0xaebd,(const uint8_t[]){0x20,0xf4,0xcd},3);
 /* The display callback restores bank $69 before the coordinate loop.
  * The same outer frame remains live, with the $D0F4 far call as evidence. */
 return b->mpr[5]==0x69 &&
  jb29_code(b,0x21ef,(const uint8_t[]){0x07,0xce,0x70,0x0e,0xa2},5) &&
  jb29_code(b,0xd0f4,(const uint8_t[]){0x20,0xdd,0x45,0x57,0xb6},5);
}
static inline bool jb29_render_clip_enter(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->pc!=0xcdf4 || cpu->sp!=0xf1 ||
    !jb29_render_clip_frame(b) ||
    !jb29_code(b,0x21f2,(const uint8_t[]){0xbf,0xae},2) ||
    !(jb29_code(b,0x2001,(const uint8_t[]){0x0e,0xa2,0xbb,0xb2},4) ||
      (jb368_render_clip_origin(b) &&
       jb29_code(b,0x2001,(const uint8_t[]){0x17,0xa2,0x84,0xb3},4))))
  return false;
 TheronV1ColdCpu c=*cpu;
 if(!jb29_push(b,&c,0xcd) || !jb29_push(b,&c,0xf6)) return false;
 c.pc=0x5981; *cpu=c; *cycles=7; return true;
}
static inline bool jb29_render_clip_outline(TheronV1NativeSceneFarCallSource *far,
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || !jb29_render_clip_frame(b)) return false;
 unsigned off=(uint16_t)(cpu->pc-0x5981u);
 uint8_t sp=off==0?0xefu:off==1?0xf0u:off>=15 && off<=17?0xf2u:
             off>=18 && off<=20?0xf3u:off==21?0xf2u:0xf1u;
 if(off>31 || cpu->sp!=sp) return false;
 if(off==0 && !jb29_code(b,0x21f0,(const uint8_t[]){0xf6,0xcd,0xbf,0xae},4))
  return false;
 if(off>=10 && !jb29_code(b,0x2003,(const uint8_t[]){0xf7,0xcd},2)) return false;
 return theron_v1_native_scene_far_call_step(far,b,cpu,cycles)==THERON_NATIVE_FAR_STEP;
}
static inline bool jb29_render_clip_call(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || !jb29_render_clip_frame(b) ||
    !jb29_code(b,0x2001,(const uint8_t[]){0xbf,0xae,0xf7,0xcd},4) ||
    !(jb29_code(b,0x21f2,(const uint8_t[]){0x0e,0xa2},2) ||
      (jb368_render_clip_origin(b) &&
       jb29_code(b,0x21f2,(const uint8_t[]){0x17,0xa2},2))) ||
    !jb29_code(b,0xce14,(const uint8_t[]){0x20,0x00,0xc2},3))
  return false;
 TheronV1ColdCpu c=*cpu;
 if(c.pc==0xcdf7 && c.sp==0xf1) {
  if(!jb29_push(b,&c,0xcd) || !jb29_push(b,&c,0xf8)) return false;
  c.pc=0xce14; *cycles=8;
 } else if(c.pc==0xce14 && c.sp==0xef &&
    jb29_code(b,0x21f0,(const uint8_t[]){0xf8,0xcd},2)) {
  if(!jb29_push(b,&c,0xce) || !jb29_push(b,&c,0x16)) return false;
  c.pc=0xc200; *cycles=7;
 } else return false;
 *cpu=c; return true;
}
#endif
