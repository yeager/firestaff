#ifndef THERON_V1_STARTUP_LOW_US_WAIT_BITMAP_H
#define THERON_V1_STARTUP_LOW_US_WAIT_BITMAP_H
#include "theron_v1_startup_low_us_wait_draw_tail.h"

/* The $48AE tail jumps to the bitmap with the $4904 return and saved
 * X still on the stack. Its RAM copy is clocked before the helper JSR. */
static inline bool lub_wait_bitmap_frame(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 static const uint8_t outer[]={0x27,0x46,0x6a,0x97,0xdb,0x7d,0x45,
  0x6f,0xce,0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,
  0x07,0x42,0x3f,0x40};
 static const uint8_t code[]={0x73,0xa7,0x20,0x09,0x2f,0x15,0x00,0x20,0x83,0x59};
 if(!b || !b->bound || !c || (c->p&0x28u) || c->sp!=0xe6 ||
    (c->pc!=0xb9a3 && c->pc!=0xb9aa) || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
    b->mpr[2]!=0x68 || b->mpr[3]<0x68 || b->mpr[3]>0x87 ||
    b->mpr[5]!=0x70 || b->mpr[6]!=0x69 || b->mpr[7]!=0 ||
    !lub_eq(b,0x4036,0x50) || !lub_word(b,0x21e7,0x4904)) return false;
 for(unsigned i=0;i<sizeof outer;i++)
  if(!lub_eq(b,(uint16_t)(0x21ea + i),outer[i])) return false;
 for(unsigned i=0;i<sizeof code;i++)
  if(!lub_eq(b,(uint16_t)(0xb9a3 + i),code[i])) return false;
 return true;
}
static inline bool lub_wait_bitmap_begin(TheronV1NativeLoadedTia *t,
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 if(!t || t->active || (ratio!=3 && ratio!=12) || !lub_wait_bitmap_frame(b,c) ||
    c->pc!=0xb9a3) return false;
 *t=(TheronV1NativeLoadedTia){.src=0x20a7,.dst=0x2f09,.mode=3,
    .len=21,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
static inline bool lub_wait_bitmap_call(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cycles || !lub_wait_bitmap_frame(b,cpu) || cpu->pc!=0xb9aa) return false;
 TheronV1ColdCpu c=*cpu;
 if(!lusdt_jsr(b,&c,0x5983)) return false;
 *cpu=c; *cycles=7; return true;
}
#endif
