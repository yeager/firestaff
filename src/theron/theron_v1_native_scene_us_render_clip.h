#ifndef THERON_V1_NATIVE_SCENE_US_RENDER_CLIP_H
#define THERON_V1_NATIVE_SCENE_US_RENDER_CLIP_H
#include "theron_v1_native_scene_us_render.h"
#include "theron_v1_native_scene_far_call.h"

/* $5983 saves the previous inline pointer on the hardware stack.
 * The second US descriptor follows the $A223 caller at $A225. */
static inline bool ub0_render_second_pointer(TheronV1SceneColdMappedBus *b)
{
 return jb29_code(b,0x21f2,(const uint8_t[]){0x25,0xa2},2) &&
  jb29_code(b,0xb0a9,(const uint8_t[]){0xeb,0xb3},2) &&
  jb29_code(b,0xa223,(const uint8_t[]){0x20,0x6b,0xb0,0x73,0xa0,2,1,0xeb,0xb3},9);
}
static inline bool ub0_render_third_pointer(TheronV1SceneColdMappedBus *b)
{
 return jb29_code(b,0x21f2,(const uint8_t[]){0x2e,0xa2},2) &&
  jb29_code(b,0xb0a9,(const uint8_t[]){0xb4,0xb4},2) &&
  jb29_code(b,0xa22c,(const uint8_t[]){0x20,0x6b,0xb0,0x90,0xa0,2,0,0xb4,0xb4},9);
}
static inline bool ub0_render_fourth_pointer(TheronV1SceneColdMappedBus *b)
{
 return jb29_code(b,0x21f2,(const uint8_t[]){0x37,0xa2},2) &&
  jb29_code(b,0xb0a9,(const uint8_t[]){0x84,0xb5},2) &&
  jb29_code(b,0xa235,(const uint8_t[]){0x20,0x6b,0xb0,0x4a,0xa0,1,0xff,0x84,0xb5},9);
}
static inline bool ub0_render_sixth_pointer(TheronV1SceneColdMappedBus *b)
{
 return jb29_code(b,0x21f2,(const uint8_t[]){0x40,0xa2},2) &&
  jb29_code(b,0xb0a9,(const uint8_t[]){0x51,0xb6},2) &&
  jb29_code(b,0xa23e,(const uint8_t[]){0x20,0x6b,0xb0,0x82,0xa0,1,1,0x51,0xb6},9);
}
static inline bool ub0_render_seventh_pointer(TheronV1SceneColdMappedBus *b)
{
 return jb29_code(b,0x21f2,(const uint8_t[]){0x49,0xa2},2) &&
  jb29_code(b,0xb0a9,(const uint8_t[]){0x1e,0xb7},2) &&
  jb29_code(b,0xa247,(const uint8_t[]){0x20,0x6b,0xb0,0x94,0xa0,1,0,0x1e,0xb7},9);
}
static inline bool ub0_render_saved_code(TheronV1SceneColdMappedBus *b,uint16_t at,
 const uint8_t *code,unsigned n)
{
 if(jb29_code(b,at,code,n)) return true;
 return n>=2 && (uint16_t)(at+n-2u)==0x21f2u &&
  code[n-1u]==0xa2u &&
  jb29_code(b,at,code,n-2u) &&
  ((code[n-2u]==0x1cu && ub0_render_second_pointer(b)) ||
   (code[n-2u]==0x2eu && ub0_render_third_pointer(b)) ||
   (code[n-2u]==0x37u && ub0_render_fourth_pointer(b)) ||
   (code[n-2u]==0x40u && ub0_render_sixth_pointer(b)) ||
   (code[n-2u]==0x49u && ub0_render_seventh_pointer(b)));
}
static inline bool ub0_render_saved_or_outer(TheronV1SceneColdMappedBus *b)
{
 return jb29_code(b,0x21f2,(const uint8_t[]){0x42,0xaf},2) ||
        ub0_render_second_pointer(b) || ub0_render_third_pointer(b) || ub0_render_fourth_pointer(b) || ub0_render_sixth_pointer(b) || ub0_render_seventh_pointer(b);
}
static inline bool ub0_render_clip_frame(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t call[]={0x20,0x83,0x59,0x44,0x1b,0xf0,0x10,0x73,
  0x90,0x20,0x97,0x28,0x04,0x00,0x43,0x20,0x48,0x20,0xc0,0xcf,0x68,0x53,0x20};
 if (!b || !b->bound || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
     b->mpr[2]!=0x68 || b->mpr[6]!=0x69 || b->mpr[7]!=0 ||
     !jb29_code(b,0x21f8,(const uint8_t[]){0xaa,0xb0,0,0,0x2c,0x42,0x76,0x40},8) ||
     !jb29_code(b,0xcdf4,call,sizeof call) ||
     !jb29_code(b,0xaf40,(const uint8_t[]){0x20,0xf4,0xcd},3))
  return false;
 return b->mpr[5]==0x70 && ub0_render_caller_frame(b);
}
static inline bool ub0_render_clip_enter(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->pc!=0xcdf4 || cpu->sp!=0xf1 ||
    !ub0_render_clip_frame(b) ||
    !jb29_code(b,0x21f2,(const uint8_t[]){0x42,0xaf},2))
  return false;
 TheronV1ColdCpu c=*cpu;
 if(!jb29_push(b,&c,0xcd) || !jb29_push(b,&c,0xf6)) return false;
 c.pc=0x5983; *cpu=c; *cycles=7; return true;
}
static inline bool ub0_render_clip_outline(TheronV1NativeSceneFarCallSource *far,
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || !ub0_render_clip_frame(b)) return false;
 unsigned off=(uint16_t)(cpu->pc-0x5983u);
 uint8_t sp=off==0?0xefu:off==1?0xf0u:off>=15 && off<=17?0xf2u:
             off>=18 && off<=20?0xf3u:off==21?0xf2u:0xf1u;
 if(off>31 || cpu->sp!=sp) return false;
 if(off==0 && !jb29_code(b,0x21f0,(const uint8_t[]){0xf6,0xcd,0x42,0xaf},4))
  return false;
 if(off>=10 && !jb29_code(b,0x2003,(const uint8_t[]){0xf7,0xcd},2)) return false;
 return theron_v1_native_scene_far_call_step(far,b,cpu,cycles)==THERON_NATIVE_FAR_STEP;
}
static inline bool ub0_render_clip_call(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || !ub0_render_clip_frame(b) ||
    !jb29_code(b,0x2001,(const uint8_t[]){0x42,0xaf,0xf7,0xcd},4) ||
    !ub0_render_saved_code(b,0x21f2,(const uint8_t[]){0x1c,0xa2},2) ||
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
