#ifndef THERON_V1_NATIVE_SCENE_JP_BSCAN_H
#define THERON_V1_NATIVE_SCENE_JP_BSCAN_H
#include "theron_v1_native_scene_jp_b775.h"
/* The inline list following $B781 is scanned by $B02D. $5981 saves
 * the prior descriptor pointer on the stack before entering $B030. */
static const uint8_t jbscan_code[]={0x20,0x81,0x59,0x9c,0x1c,0x27,0xa0,0x01,0xb1,0x01,0xc9,0xff,0xf0,0x35,0x29,0xe0,0xc9,0xe0,0xd0,0x08,0xb1,0x01,0xc5,0x47,0xf0,0x15,0x80,0x04,0xc5,0x47,0xf0,0x05,0xc8,0xc8,0xc8,0x80,0xe3,0xb1,0x01,0x29,0x1f,0xf0,0x04,0x25,0x48,0xf0,0xf1,0xc8,0xb1,0x01,0x8d,0x6b,0xb0,0xc8,0xb1,0x01,0x8d,0x6c,0xb0,0xc8,0x5a,0x20,0x00,0x00,0x7a,0x80,0xc5,0x98,0x1a,0x4c,0xa3,0x59};
/* $B536 calls $B02D with the $B501 descriptor still on the stack. */
/* $B6D5 scans the $B69B descriptor list. */
static inline bool jbscan69alt_source(TheronV1SceneColdMappedBus *b)
{
 return jb69_alt_row(b) &&
  jb29_code(b,0xb6d5,(const uint8_t[]){0x20,0x2d,0xb0,0xf1,0xfd,0xb6,0x44,0x55,
   0xb7,0x40,0x66,0xb7,0xf3,0x31,0xb7,0xff},16);
}
static inline bool jbscan69alt_entry(TheronV1SceneColdMappedBus *b)
{
 return jbscan69alt_source(b) &&
  jb29_code(b,0x21f6,(const uint8_t[]){0xd7,0xb6,0x27,0xb0,0,0,0x29,0x42,0x76,0x40},10) &&
  jb29_code(b,0x2001,(const uint8_t[]){0x3b,0xa2},2);
}
static inline bool jbscan69alt_frame(TheronV1SceneColdMappedBus *b)
{
 return jbscan69alt_source(b) &&
  jb29_code(b,0x21f6,(const uint8_t[]){0x3b,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40},10) &&
  jb29_code(b,0x2001,(const uint8_t[]){0xd7,0xb6},2);
}
/* $B603 scans the $B5CE inline descriptor list. */
static inline bool jbscan5ce_source(TheronV1SceneColdMappedBus *b)
{
 return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
  b->mpr[2]==0x68 && b->mpr[3]==0x74 && b->mpr[4]==0x7b &&
  b->mpr[5]==0x70 && b->mpr[6]==0x69 && b->mpr[7]==0 &&
  jb29_code(b,0xa230,(const uint8_t[]){0x20,0xe8,0xaf,0x82,0xa0,1,1,0xce,0xb5},9) &&
  jb29_code(b,0xb025,(const uint8_t[]){0x20,0xce,0xb5,0xa9,7,0x4c,0xa3,0x59},8) &&
  jb29_code(b,0xb603,(const uint8_t[]){0x20,0x2d,0xb0,0xf1,0x31,0xb6,0xf0,0x7b,
   0xb6,0x44,0x54,0xb6,0x40,0x5e,0xb6,0xf3,0x85,0xb6,0xf2,0x66,0xb6,0xff},22);
}
static inline bool jbscan5ce_entry(TheronV1SceneColdMappedBus *b)
{
 return jbscan5ce_source(b) &&
  jb29_code(b,0x21f6,(const uint8_t[]){0x05,0xb6,0x27,0xb0,0,0,0x29,0x42,0x76,0x40},10) &&
  jb29_code(b,0x2001,(const uint8_t[]){0x32,0xa2},2);
}
static inline bool jbscan5ce_frame(TheronV1SceneColdMappedBus *b)
{
 return jbscan5ce_source(b) &&
  jb29_code(b,0x21f6,(const uint8_t[]){0x32,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40},10) &&
  jb29_code(b,0x2001,(const uint8_t[]){0x05,0xb6},2);
}
static inline bool jbscan501_source(TheronV1SceneColdMappedBus *b)
{
 return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
  b->mpr[2]==0x68 && b->mpr[3]==0x74 && b->mpr[4]==0x7b &&
  b->mpr[5]==0x70 && b->mpr[6]==0x69 && b->mpr[7]==0 &&
  jb29_code(b,0xa227,(const uint8_t[]){0x20,0xe8,0xaf,0x4a,0xa0,1,0xff,1,0xb5},9) &&
  jb29_code(b,0xb025,(const uint8_t[]){0x20,1,0xb5,0xa9,7,0x4c,0xa3,0x59},8) &&
  jb29_code(b,0xb536,(const uint8_t[]){0x20,0x2d,0xb0,0xf1,0x64,0xb5,0xf0,0xae,
   0xb5,0x44,0x87,0xb5,0x40,0x91,0xb5,0xf3,0xb8,0xb5,0xf2,0x99,0xb5,0xff},22);
}
static inline bool jbscan501_entry(TheronV1SceneColdMappedBus *b)
{
 return jbscan501_source(b) &&
  jb29_code(b,0x21f6,(const uint8_t[]){0x38,0xb5,0x27,0xb0,0,0,0x29,0x42,0x76,0x40},10) &&
  jb29_code(b,0x2001,(const uint8_t[]){0x29,0xa2},2);
}
static inline bool jbscan501_frame(TheronV1SceneColdMappedBus *b)
{
 return jbscan501_source(b) &&
  jb29_code(b,0x21f6,(const uint8_t[]){0x29,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40},10) &&
  jb29_code(b,0x2001,(const uint8_t[]){0x38,0xb5},2);
}
/* $B775's $B781 call scans the $B783 inline list for $A242. */
static inline bool jbscan775_source(TheronV1SceneColdMappedBus *b)
{
 return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
  b->mpr[2]==0x68 && b->mpr[3]==0x74 && b->mpr[4]==0x7b &&
  b->mpr[5]==0x70 && b->mpr[6]==0x69 && b->mpr[7]==0 &&
  jb29_code(b,0xa242,(const uint8_t[]){0x20,0xe8,0xaf,0x94,0xa0,0,0xff,0x75,0xb7},9) &&
  jb29_code(b,0xb025,(const uint8_t[]){0x20,0x75,0xb7,0xa9,7,0x4c,0xa3,0x59},8) &&
  jb29_code(b,0xb775,(const uint8_t[]){0x20,0x88,0xaf,0xf0,7},5) &&
  jb29_code(b,0xb781,(const uint8_t[]){0x20,0x2d,0xb0,0,0xa9,0xb7,0xf2,0xb4,0xb7},9);
}
static inline bool jbscan775_entry(TheronV1SceneColdMappedBus *b)
{
 return jbscan775_source(b) &&
  jb29_code(b,0x21f6,(const uint8_t[]){0x83,0xb7,0x27,0xb0,0,0,0x29,0x42,0x76,0x40},10) &&
  jb29_code(b,0x2001,(const uint8_t[]){0x44,0xa2},2);
}
static inline bool jbscan775_frame(TheronV1SceneColdMappedBus *b)
{
 return jbscan775_source(b) &&
  jb29_code(b,0x21f6,(const uint8_t[]){0x44,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40},10) &&
  jb29_code(b,0x2001,(const uint8_t[]){0x83,0xb7},2);
}
/* The second $B783 record calls $B7B4. Its inline far descriptor
 * is $6525/$15. The mapper can retain the previous clip's pair or
 * select $7D/$7E for this descriptor. */
static inline bool jbscan775_second_source(TheronV1SceneColdMappedBus *b)
{
 return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
  b->mpr[2]==0x68 && ((b->mpr[3]==0x74 && b->mpr[4]==0x7b) ||
   (b->mpr[3]==0x79 && b->mpr[4]==0x7a) ||
   (b->mpr[3]==0x78 && b->mpr[4]==0x79) ||
   (b->mpr[3]==0x7d && b->mpr[4]==0x7e)) &&
  b->mpr[5]==0x70 && b->mpr[6]==0x69 && b->mpr[7]==0 &&
  jb29_code(b,0xa242,(const uint8_t[]){0x20,0xe8,0xaf,0x94,0xa0,0,0xff,0x75,0xb7},9) &&
  jb29_code(b,0xb025,(const uint8_t[]){0x20,0x75,0xb7,0xa9,7,0x4c,0xa3,0x59},8) &&
  jb29_code(b,0xb775,(const uint8_t[]){0x20,0x88,0xaf,0xf0,7},5) &&
  jb29_code(b,0xb781,(const uint8_t[]){0x20,0x2d,0xb0,0,0xa9,0xb7,0xf2,0xb4,0xb7,
   0x44,0xbc,0xb7,0x40,0xc6,0xb7,0xff},15) &&
  jb29_code(b,0xb7b4,(const uint8_t[]){0x20,0xdf,0xc1,0x25,0x65,0x15,0x82,0x60},8);
}
static inline bool jbscan775_second_selected(TheronV1SceneColdMappedBus *b)
{
 return jbscan775_second_source(b) &&
  jb29_code(b,0x2001,(const uint8_t[]){0x83,0xb7},2) &&
  jb29_code(b,0x21f5,(const uint8_t[]){7,0x44,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40},11) &&
  jb29_code(b,0xb06b,(const uint8_t[]){0xb4,0xb7},2);
}
static inline bool jbscan775_second_return_frame(TheronV1SceneColdMappedBus *b)
{
 return jbscan775_second_selected(b) &&
  jb29_code(b,0x21f3,(const uint8_t[]){0x6c,0xb0},2);
}
/* $B7B4's far call uses the inline $6525/$15 descriptor. The
 * descriptor selects CD banks $7D/$7E with the live $68 base. */
static inline bool jbscan775_second_far_stack(TheronV1SceneColdMappedBus *b)
{
 return jbscan775_second_source(b) &&
  jb29_code(b,0x2001,(const uint8_t[]){0xb6,0xb7},2) &&
  jb29_code(b,0x21f1,(const uint8_t[]){0x83,0xb7,0x6c,0xb0,7,0x44,0xa2,
    0x27,0xb0,0,0,0x29,0x42,0x76,0x40},15) &&
  jb29_code(b,0xb06b,(const uint8_t[]){0xb4,0xb7},2);
}
static inline bool jbscan775_second_target(TheronV1SceneColdMappedBus *b)
{
 /* Bytes at JP Track 02 user offset $ABD25, bank $7D offset $525. */
 static const uint8_t target[]={0x02,0x00,0x0f,0x49,0x55,0x17,0xc2,0x00,
   0x00,0x00,0xff,0xbf,0xe3,0xfe,0xff,0xff};
 return jb29_code(b,0x6525,target,sizeof target);
}
static inline bool jbscan775_second_far_entry(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 if(!c || c->pc!=0xc39e || c->sp!=0xee || c->x!=0x25 || c->y!=0x65 ||
    !jbscan775_second_far_stack(b) ||
    !jb29_code(b,0x21ef,(const uint8_t[]){0xe4,0xc1},2)) return false;
 TheronV1SceneColdMappedBus mapped=*b;
 mapped.mpr[3]=0x7d; mapped.mpr[4]=0x7e;
 return jbscan775_second_target(&mapped);
}
static inline bool jbscan775_second_far_mapped(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 return c && c->pc==0xc247 && c->sp==0xec && b && b->mpr[3]==0x7d &&
  b->mpr[4]==0x7e && jbscan775_second_far_stack(b) &&
  jb29_code(b,0x21ed,(const uint8_t[]){0xa7,0xc3,0xe4,0xc1},4) &&
  jb29_code(b,0x20a0,(const uint8_t[]){0x25,0x65},2) &&
  jbscan775_second_target(b);
}
static inline bool jbscan_frame(TheronV1SceneColdMappedBus *b)
{
 if(jbscan501_frame(b) || jbscan5ce_frame(b) || jbscan69alt_frame(b) || jbscan775_frame(b)) return true;
 if(b && b->mpr[3]==0x7d && b->mpr[4]==0x7e && jbscan775_second_source(b) &&
    jb29_code(b,0x21f6,(const uint8_t[]){0x44,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40},10) &&
    jb29_code(b,0x2001,(const uint8_t[]){0x83,0xb7},2)) return true;
 return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
  b->mpr[2]==0x68 && (((b->mpr[3]==0x74 || b->mpr[3]==0x79) && b->mpr[4]==0x7a) ||
   (b->mpr[3]==0x78 && b->mpr[4]==0x79)) &&
  b->mpr[5]==0x70 && b->mpr[6]==0x69 && b->mpr[7]==0 &&
  ((jb29_code(b,0x21f6,(const uint8_t[]){0x44,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40},10) &&
    jb29_code(b,0x2001,(const uint8_t[]){0x83,0xb7},2) &&
    jb29_code(b,0xb783,(const uint8_t[]){0xb0,0x00,0xa9,0xb7,0xf2,0xb4,0xb7,
      0x44,0xbc,0xb7,0x40,0xc6,0xb7,0xff},14)) ||
   (jb29_code(b,0x21f6,(const uint8_t[]){0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40},10) &&
    jb29_code(b,0x2001,(const uint8_t[]){0xdc,0xb7},2) &&
    jb29_code(b,0xb7dc,(const uint8_t[]){0xb0,0x00,0x02,0xb8,0xf2,0x0d,0xb8,
      0x44,0x15,0xb8,0x40,0x1f,0xb8,0xff},14)));
}
static inline bool jbscan_byte(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{
 if(a<0xb02du || (unsigned)(a-0xb02du)>=sizeof jbscan_code ||
    !jb29_read(b,a,v)) return false;
 return a==0xb06bu || a==0xb06cu || *v==jbscan_code[a-0xb02du];
}
static inline bool jbscan_return_frame(TheronV1SceneColdMappedBus *b)
{
 return jbscan_frame(b) &&
  jb29_code(b,0x21f3,(const uint8_t[]){0x6c,0xb0,0x04,0x44,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40},13) &&
  jb29_code(b,0xb7a9,(const uint8_t[]){0x20,0xdf,0xc1,0x02,0x61,0x11,0,0xc8,0x7a,0x10,0x60},11) &&
  jb29_code(b,0xb814,(const uint8_t[]){0x60},1);
}
static inline bool jbscan2_return_frame(TheronV1SceneColdMappedBus *b)
{
 return jbscan_frame(b) && b->mpr[3]==0x78 && b->mpr[4]==0x79 &&
  jb29_code(b,0x21f3,(const uint8_t[]){0x6c,0xb0,0x04,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40},13) &&
  jb29_code(b,0xb802,(const uint8_t[]){0x20,0xdf,0xc1,0xc8,0x7a,0x10,0x00,0x02,0x61,0x11,0x60},11);
}
static inline bool jbscan_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u)) return false;
 if(cpu->pc==0xb7b4u || cpu->pc==0xb7bbu) {
  if(cpu->sp!=0xf2u || !jbscan775_second_return_frame(b)) return false;
  TheronV1ColdCpu c=*cpu;
  if(c.pc==0xb7b4u) {
   if(!jb29_push(b,&c,0xb7) || !jb29_push(b,&c,0xb6)) return false;
   c.pc=0xc1df; *cycles=7;
  } else {
   uint8_t lo,hi;
   if(!jb69_pop(b,&c,&lo) || !jb69_pop(b,&c,&hi) || lo!=0x6c || hi!=0xb0) return false;
   c.pc=0xb06d; *cycles=7;
  }
  *cpu=c; return true;
 }
 if(cpu->pc==0xb7a9u) {
  if(cpu->sp!=0xf2u || !jbscan_return_frame(b)) return false;
  TheronV1ColdCpu c=*cpu;
  if(!jb29_push(b,&c,0xb7) || !jb29_push(b,&c,0xab)) return false;
  c.pc=0xc1df; *cpu=c; *cycles=7; return true;
 }
 if(cpu->pc==0xb80cu) {
  if(cpu->sp!=0xf2u || !jbscan2_return_frame(b) ||
   !jb29_code(b,0x21f0,(const uint8_t[]){0xc1,0xdc,0xb7},3)) return false;
  TheronV1ColdCpu c=*cpu; uint8_t lo,hi;
  if(!jb69_pop(b,&c,&lo) || !jb69_pop(b,&c,&hi) || lo!=0x6c || hi!=0xb0) return false;
  c.pc=0xb06d; *cpu=c; *cycles=7; return true;
 }
 if(cpu->pc==0xb7b3u) {
  if(cpu->sp!=0xf2u || !jbscan_return_frame(b) ||
   !jb29_code(b,0x21f0,(const uint8_t[]){0xc1,0x83,0xb7},3)) return false;
  TheronV1ColdCpu c=*cpu; uint8_t lo,hi;
  if(!jb69_pop(b,&c,&lo) || !jb69_pop(b,&c,&hi) || lo!=0x6c || hi!=0xb0) return false;
  c.pc=0xb06d; *cpu=c; *cycles=7; return true;
 }
 if(cpu->pc==0xb7b0u || cpu->pc==0xb7b1u || cpu->pc==0xb7b2u || cpu->pc==0xb814u) {
  if(!jbscan_return_frame(b)) return false;
  TheronV1ColdCpu c=*cpu;
  if(c.pc==0xb7b0u && c.sp==0xf2u) { ++c.y; jb29_nz(&c,c.y); ++c.pc; *cycles=2; }
  else if(c.pc==0xb7b1u && c.sp==0xf2u) {
   if(!jb69_pop(b,&c,&c.y)) return false;
   jb29_nz(&c,c.y); ++c.pc; *cycles=4;
  } else if(c.pc==0xb7b2u && c.sp==0xf3u && !(c.p&0x80u)) {
   c.pc=0xb814; *cycles=4;
  } else if(c.pc==0xb814u && c.sp==0xf3u) {
   uint8_t lo,hi;
   if(!jb69_pop(b,&c,&lo) || !jb69_pop(b,&c,&hi) || lo!=0x6c || hi!=0xb0) return false;
   c.pc=0xb06d; *cycles=7;
  } else return false;
  *cpu=c; return true;
 }
 if(cpu->pc==0xb802u) {
  if(cpu->sp!=0xf2u || !jbscan_frame(b) ||
   !jb29_code(b,0xb802,(const uint8_t[]){0x20,0xdf,0xc1,0xc8,0x7a,0x10,0x00},7) ||
   !jb29_code(b,0x21f3,(const uint8_t[]){0x6c,0xb0,0x04,0x4d,0xa2,0x27,0xb0},7)) return false;
  TheronV1ColdCpu c=*cpu;
  if(!jb29_push(b,&c,0xb8) || !jb29_push(b,&c,0x04)) return false;
  c.pc=0xc1df; *cpu=c; *cycles=7; return true;
 }
 if(cpu->pc==0xb02du) {
  if(!jbscan501_entry(b) && !jbscan5ce_entry(b) && !jbscan69alt_entry(b) && !jbscan775_entry(b) && (!b || !b->bound || b->mpr[2]!=0x68 || (b->mpr[3]!=0x74 && b->mpr[3]!=0x79) ||
   b->mpr[4]!=0x7a || b->mpr[5]!=0x70 || b->mpr[6]!=0x69 ||
   !((jb29_code(b,0x21f6,(const uint8_t[]){0x83,0xb7,0x27,0xb0,0,0,0x29,0x42,0x76,0x40},10) &&
      jb29_code(b,0x2001,(const uint8_t[]){0x44,0xa2},2)) ||
     (jb29_code(b,0x21f6,(const uint8_t[]){0xdc,0xb7,0x27,0xb0,0,0,0x29,0x42,0x76,0x40},10) &&
      jb29_code(b,0x2001,(const uint8_t[]){0x4d,0xa2},2))))) return false;
 } else if(!jbscan_frame(b)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t op,l,h,v;
 if(c.pc==0xb02du) {
  if(c.sp!=0xf5u || !jb29_code(b,0xb02d,(const uint8_t[]){0x20,0x81,0x59},3) ||
   !jb29_push(b,&c,0xb0) || !jb29_push(b,&c,0x2f)) return false;
  c.pc=0x5981; n=7;
 } else {
  if(c.sp!=0xf5u && c.sp!=0xf4u && c.sp!=0xf2u) return false;
#define F(x) do { if(!jbscan_byte(b,c.pc,&(x))) return false; ++c.pc; } while(0)
#define BR(t) do { F(l); bool take=(t); if(take) c.pc=(uint16_t)(c.pc+(int8_t)l); n=take?4:2; } while(0)
  F(op);
  switch(op) {
  case 0x9c: F(l); F(h); if(!jb29_write(b,l|((unsigned)h<<8),0)) return false;
   n=5; break;
  case 0xa0: F(c.y); jb29_nz(&c,c.y); n=2; break;
  case 0xb1: {
   F(l); uint8_t lo,hi;
   if(!jb29_read(b,0x2000u|l,&lo) || !jb29_read(b,0x2000u|(uint8_t)(l+1u),&hi) ||
    !jb29_read(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
   jb29_nz(&c,c.a); n=7; break;
  }
  case 0xc9: F(l); c.p=(uint8_t)((c.p&~1u)|(c.a>=l)); jb29_nz(&c,(uint8_t)(c.a-l)); n=2; break;
  case 0x29: F(l); c.a&=l; jb29_nz(&c,c.a); n=2; break;
  case 0xc5: case 0x25:
   F(l); if(!jb29_read(b,0x2000u|l,&v)) return false;
   if(op==0xc5) { c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); jb29_nz(&c,(uint8_t)(c.a-v)); }
   else { c.a&=v; jb29_nz(&c,c.a); } n=4; break;
  case 0xf0: BR(c.p&2u); break;
  case 0xd0: BR(!(c.p&2u)); break;
  case 0x80: BR(true); break;
  case 0xc8: ++c.y; jb29_nz(&c,c.y); n=2; break;
  case 0x8d: F(l); F(h);
   if(!jb29_write(b,l|((unsigned)h<<8),c.a)) return false;
   n=5; break;
  case 0x5a: if(!jb29_push(b,&c,c.y)) return false; ++n; n=3; break;
  case 0x7a: if(!jb69_pop(b,&c,&c.y)) return false; jb29_nz(&c,c.y); n=4; break;
  case 0x20:
   F(l); F(h);
   if(l==0xb4u && h==0xb7u && (c.sp!=0xf4u || c.y!=7u || !jbscan775_second_selected(b))) return false;
   if(!((l==0xa9u && h==0xb7u) || (l==0x02u && h==0xb8u) || (l==0xb4u && h==0xb7u)) || c.pc!=0xb06du ||
    !jb29_push(b,&c,0xb0) || !jb29_push(b,&c,0x6c)) return false;
   c.pc=(uint16_t)(l|((unsigned)h<<8)); n=7; break;
  case 0x4c:
   F(l); F(h); if(l!=0xa3 || h!=0x59) return false;
   c.pc=0x59a3; n=4; break;
  case 0x98: c.a=c.y; jb29_nz(&c,c.a); n=2; break;
  case 0x1a: ++c.a; jb29_nz(&c,c.a); n=2; break;
  default: return false;
  }
#undef F
#undef BR
 }
 *cpu=c; *cycles=n; return true;
}

/* $B072 tail calls the common $59A3 pointer restore with the saved
 * $A244 descriptor one frame below the row caller. */
static inline bool jbscan_tail_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t tail[]={0x18,0x65,0x01,0x85,0x03,0x90,0x02,0xe6,0x02,
  0xa5,0x02,0x85,0x04,0x68,0x85,0x01,0x68,0x85,0x02,0x6c,0x03,0x20};
 if(!b || !cpu || !cycles || (cpu->p&0x28u) || b->mpr[2]!=0x68 ||
    !(jbscan501_source(b) || jbscan5ce_source(b) || jbscan69alt_source(b) || jbscan775_source(b) || (b->mpr[3]==0x79 && b->mpr[4]==0x7a) ||
      (b->mpr[3]==0x78 && b->mpr[4]==0x79)) || b->mpr[5]!=0x70 || b->mpr[6]!=0x69 ||
    !jb29_code(b,0x59a3,tail,sizeof tail) ||
    !jb29_code(b,0x21f8,(const uint8_t[]){0x27,0xb0,0,0,0x29,0x42,0x76,0x40},8))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 unsigned d=(uint16_t)(c.pc-0x59a3u);
 if(d>19u || c.sp!=(d<=13u?0xf5u:d<=16u?0xf6u:0xf7u)) return false;
 switch(d) {
 case 0: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 1: {
  if(!jb29_read(b,0x2001,&v)) return false;
  unsigned sum=(unsigned)c.a+v+(c.p&1u); uint8_t a=c.a; c.a=(uint8_t)sum;
  c.p=(uint8_t)((c.p&~0x41u)|(sum>255u)|
   ((~(a^v)&(a^c.a)&0x80u)?0x40u:0u)); jb29_nz(&c,c.a); c.pc+=2; n=4; break;
 }
 case 3: case 11: case 14: case 17:
  if(!jb29_write(b,d==3?0x2003:d==11?0x2004:d==14?0x2001:0x2002,c.a)) return false;
  c.pc+=2; n=4; break;
 case 5: c.pc+=(c.p&1u)?2u:4u; n=(c.p&1u)?2u:4u; break;
 case 7:
  if(!jb29_read(b,0x2002,&v)) return false;
  ++v; if(!jb29_write(b,0x2002,v)) return false;
  jb29_nz(&c,v); c.pc+=2; n=6; break;
 case 9: if(!jb29_read(b,0x2002,&c.a)) return false;
  jb29_nz(&c,c.a); c.pc+=2; n=4; break;
 case 13: case 16:
  if(!jb69_pop(b,&c,&c.a)) return false;
  jb29_nz(&c,c.a); ++c.pc; n=4; break;
 case 19:
  if(!jb29_read(b,0x2003,&lo) || !jb29_read(b,0x2004,&hi)) return false;
  c.pc=(uint16_t)(lo|((unsigned)hi<<8)); n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
