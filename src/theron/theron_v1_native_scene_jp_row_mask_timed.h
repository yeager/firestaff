#ifndef THERON_V1_NATIVE_SCENE_JP_ROW_MASK_TIMED_H
#define THERON_V1_NATIVE_SCENE_JP_ROW_MASK_TIMED_H
#include "theron_v1_native_scene_jp_row_planes_timed.h"
/* The saved zero selects the direct row rather than restoring a shared
 * descriptor. The following loop clears the mask from the four planes. */
static inline bool jr152_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0x68,0xf0,0x07,0x68,0x85,0xbf,0x68,0x85,0xbe,0x7a,0x84,0xc0,0x0f,0x9b,0x1d,0xa2,0x07,0xb5,0x82,0x49,0xff,0xa8,0x35,0x62,0x95,0x62,0x98,0x35,0x6a,0x95,0x6a,0x98,0x35,0x72,0x95,0x72,0x98,0x35,0x7a,0x95,0x7a,0xca,0x10,0xe5,0x4c,0xc3,0xc6,0x20};
 if(!cpu || !cycles || (cpu->p&0x28u) || !jr151_frame(b) || b->mpr[5]!=0x72u ||
  !jb29_code(b,0xcdc5,code,sizeof code)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v;
 switch(c.pc) {
 case 0xcdc5:
  if(c.sp!=0xed || !jb29_code(b,0x21ee,(const uint8_t[]){0},1) ||
   !jr149_pop(b,&c,&c.a)) return false;
  jb29_nz(&c,c.a); ++c.pc; n=4; break;
 case 0xcdc6: if(!(c.p&2u)) return false; c.pc=0xcdcf; n=4; break;
 case 0xcdcf: if(c.sp!=0xee || !jb29_write(b,0x20c0,c.y)) return false;
  c.pc+=2; n=4; break;
 case 0xcdd1:
  if(!jb29_read(b,0x209b,&v) || !(v&1u)) return false;
  c.pc+=3; n=6; break;
 case 0xcdd4: c.x=7; jb29_nz(&c,c.x); c.pc+=2; n=2; break;
 case 0xcdd6:
  if(c.x>7 || !jb29_read(b,(uint16_t)(0x2082u+c.x),&c.a)) return false;
  jb29_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xcdd8: c.a^=0xffu; jb29_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xcdda: c.y=c.a; jb29_nz(&c,c.y); ++c.pc; n=2; break;
 case 0xcddb: case 0xcde0: case 0xcde5: case 0xcdea: {
  unsigned base=c.pc==0xcddb?0x62u:c.pc==0xcde0?0x6au:c.pc==0xcde5?0x72u:0x7au;
  if(c.x>7 || !jb29_read(b,(uint16_t)(0x2000u+base+c.x),&v)) return false;
  c.a&=v; jb29_nz(&c,c.a); c.pc+=2; n=4; break;
 }
 case 0xcddd: case 0xcde2: case 0xcde7: case 0xcdec: {
  unsigned base=c.pc==0xcddd?0x62u:c.pc==0xcde2?0x6au:c.pc==0xcde7?0x72u:0x7au;
  if(c.x>7 || !jb29_write(b,(uint16_t)(0x2000u+base+c.x),c.a)) return false;
  c.pc+=2; n=4; break;
 }
 case 0xcddf: case 0xcde4: case 0xcde9:
  c.a=c.y; jb29_nz(&c,c.a); ++c.pc; n=2; break;
 case 0xcdee: --c.x; jb29_nz(&c,c.x); ++c.pc; n=2; break;
 case 0xcdef: c.pc=(c.p&0x80u)?0xcdf1u:0xcdd6u; n=(c.p&0x80u)?2:4; break;
 case 0xcdf1: c.pc=0xc6c3; n=4; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
/* The direct masked row jumps into the shared tile address routine.
 * Its caller retains the $CB9B row frame and the $72 tile bank. */
static inline bool jr152_tile_entry(TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 return c && c->pc==0xc6c3u && c->sp==0xeeu && !(c->p&0x28u) &&
  jr151_frame(b) && b->mpr[5]==0x72u &&
  jb29_code(b,0x21ef,(const uint8_t[]){0x9b,0xcb},2) &&
  jb29_code(b,0xcdf1,(const uint8_t[]){0x4c,0xc3,0xc6},3) &&
  jb29_code(b,0xc6c3,(const uint8_t[]){0xa9,1,0x0f,0x27,2,0xa9,9,0x20,0xfb,0x44,0xa6,0x24,0xf0,0x1b},14);
}
#endif
