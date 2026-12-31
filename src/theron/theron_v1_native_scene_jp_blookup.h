#ifndef THERON_V1_NATIVE_SCENE_JP_BLOOKUP_H
#define THERON_V1_NATIVE_SCENE_JP_BLOOKUP_H
#include "theron_v1_native_scene_jp_bscan.h"
#include "theron_v1_lift_plane.h"
/* C364 initializes the row from the selected table base plus AY*32.
 * C382 derives the row stride from the table width, and C52E adds it.
 * A saved row must agree with the live cursor or its just-advanced value. */
static inline bool jb29_scene_cursor_row(TheronV1SceneColdMappedBus *b,uint16_t at)
{
 uint8_t lo,hi,unit,sl,sh,index,width,bl,bh,left,limit,dir,cl,ch;
 if(!b || !b->bound || b->mpr[2]!=0x68 || b->mpr[6]!=0x69 ||
    !jb29_code(b,0xc52e,(const uint8_t[]){0x64,0x24,0x68,0x18,0x65,0x94,0x85,0x21,0x68,0x65,0x95,0x85,0x22},13) ||
    !jb29_code(b,0xc540,(const uint8_t[]){0xc6,0x8e,0xd0,0xd4},4) ||
    !jb29_read(b,at,&lo) || !jb29_read(b,(uint16_t)(at+1u),&hi) ||
    !jb29_read(b,0x2026,&unit) || !jb29_read(b,0x2094,&sl) || !jb29_read(b,0x2095,&sh) ||
    !jb29_read(b,0x279f,&index) || !jb29_read(b,0x208e,&left) ||
    !jb29_read(b,0x271b,&limit) || !jb29_read(b,0x2096,&dir) ||
    !jb29_read(b,0x2021,&cl) || !jb29_read(b,0x2022,&ch)) return false;
 unsigned stride=unit<<4, row=lo|((unsigned)hi<<8), cursor=cl|((unsigned)ch<<8);
 if(!unit || (index&7u) || !left || left>limit || (dir!=0x10 && dir!=0xf0) ||
    (sl|((unsigned)sh<<8))!=stride ||
    !jb29_read(b,(uint16_t)(0x4842u+index),&width) || width!=unit ||
    !jb29_read(b,(uint16_t)(0x4844u+index),&bl) ||
    !jb29_read(b,(uint16_t)(0x4845u+index),&bh)) return false;
 unsigned base=bl|((unsigned)bh<<8), quantum=stride&(~stride+1u);
 if(quantum>32u) quantum=32u;
 return row>=0x2000u && row<=0xffefu && row>=base &&
  (row-base)%quantum==0 && cursor>=row && cursor-row<=stride &&
  (cursor-row)%16u==0;
}
static inline bool jb29_scene_row_pointer(TheronV1SceneColdMappedBus *b,uint16_t at)
{
 uint8_t lo,hi,unit,sl,sh,index,width,bl,bh,left,limit,dir,cl,ch;
 if(!b || !b->bound || b->mpr[2]!=0x68 || b->mpr[6]!=0x69 ||
    !jb29_code(b,0xc364,(const uint8_t[]){0x84,0x15,0x0a,0x26,0x15},5) ||
    !jb29_code(b,0xc372,(const uint8_t[]){0xae,0x9f,0x27,0x18,0x7d,0x44,0x48,0x85,0x21,0xa5,0x15,0x7d,0x45,0x48,0x85,0x22},16) ||
    !jb29_code(b,0xc382,(const uint8_t[]){0xa5,0x26,0x64,0x95,0x0a,0x26,0x95,0x0a,0x26,0x95,0x0a,0x26,0x95,0x0a,0x26,0x95,0x85,0x94},18) ||
    !jb29_code(b,0xc52e,(const uint8_t[]){0x64,0x24,0x68,0x18,0x65,0x94,0x85,0x21,0x68,0x65,0x95,0x85,0x22},13) ||
    !jb29_code(b,0xc540,(const uint8_t[]){0xc6,0x8e,0xd0,0xd4},4) ||
    false) return false;
 return jb29_scene_cursor_row(b,at);
}
/* Shared saved-row predicate. Keep the previously accepted bounded rows
 * while admitting rows established by the live table and stride. Callers
 * must independently verify the owning instruction and stack frame. */
static inline bool jb29_scene_saved_row(TheronV1SceneColdMappedBus *b,uint16_t at)
{
 uint8_t lo,hi;
 if(!jb29_read(b,at,&lo) || !jb29_read(b,(uint16_t)(at+1u),&hi)) return false;
 unsigned row=lo|((unsigned)hi<<8);
 return (row>=0x2bc0u && row<=0x3d40u && (row-0x2bc0u)%0x1c0u==0) ||
  jb29_scene_row_pointer(b,at);
}
/* The sentinel lookup at $B791 uses $5981 to save the previous
 * descriptor and returns through $A6DC and $59A3. */
/* $B551 uses the same lookup with the $B501 outer frame. */
static inline bool jblookup501_frame(TheronV1SceneColdMappedBus *b)
{
 return jbscan501_source(b) &&
  jb29_code(b,0xb54c,(const uint8_t[]){0xad,0x1c,0x27,0xd0,6,0x20,0x1d,0xa6,
    0x32,0,7,0x20,0x75,0xb0},14) &&
  jb29_code(b,0xa61d,(const uint8_t[]){0x20,0x81,0x59,0x86,0x57,0x84,0x58,
    0xa0,0x03,0xb1,0x01,0x85,0x52,0xa5,0x4b,0xc9,0xfe,0xd0,0x04,0xa5,0x4c,
    0xc9,0xff,0xd0,0x03,0x4c,0xdc,0xa6},28) &&
  jb29_code(b,0xa6dc,(const uint8_t[]){0xa9,4,0x4c,0xa3,0x59},5) &&
  jb29_code(b,0x21f8,(const uint8_t[]){0x27,0xb0,0,0,0x29,0x42,0x76,0x40},8);
}
/* $B61E performs the same lookup with the $B5CE outer frame. */
static inline bool jblookup5ce_frame(TheronV1SceneColdMappedBus *b)
{
 return jbscan5ce_source(b) &&
  jb29_code(b,0xb619,(const uint8_t[]){0xad,0x1c,0x27,0xd0,6,0x20,0x1d,0xa6,
    0x41,0,8,0x20,0x75,0xb0},14) &&
  jb29_code(b,0xa61d,(const uint8_t[]){0x20,0x81,0x59,0x86,0x57,0x84,0x58,
    0xa0,0x03,0xb1,0x01,0x85,0x52,0xa5,0x4b,0xc9,0xfe,0xd0,0x04,0xa5,0x4c,
    0xc9,0xff,0xd0,0x03,0x4c,0xdc,0xa6},28) &&
  jb29_code(b,0xa6dc,(const uint8_t[]){0xa9,4,0x4c,0xa3,0x59},5) &&
  jb29_code(b,0x21f8,(const uint8_t[]){0x27,0xb0,0,0,0x29,0x42,0x76,0x40},8);
}
/* $B6EA uses the shared lookup with the $B69B outer frame. */
static inline bool jblookup69alt_frame(TheronV1SceneColdMappedBus *b)
{
 return jbscan69alt_source(b) &&
  jb29_code(b,0xb6e5,(const uint8_t[]){0xad,0x1c,0x27,0xd0,6,0x20,0x1d,0xa6,
    0x21,0x34,0x06,0x20,0x75,0xb0},14) &&
  jb29_code(b,0xa61d,(const uint8_t[]){0x20,0x81,0x59,0x86,0x57,0x84,0x58,
    0xa0,0x03,0xb1,0x01,0x85,0x52,0xa5,0x4b,0xc9,0xfe,0xd0,0x04,0xa5,0x4c,
    0xc9,0xff,0xd0,0x03,0x4c,0xdc,0xa6},28) &&
  jb29_code(b,0xa6dc,(const uint8_t[]){0xa9,4,0x4c,0xa3,0x59},5) &&
  jb29_code(b,0x21f8,(const uint8_t[]){0x27,0xb0,0,0,0x29,0x42,0x76,0x40},8);
}
static inline bool jblookup_frame(TheronV1SceneColdMappedBus *b)
{
 if(jblookup501_frame(b) || jblookup5ce_frame(b) || jblookup69alt_frame(b)) return true;
 return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
  b->mpr[2]==0x68 && b->mpr[3]==0x79 && b->mpr[4]==0x7a &&
  b->mpr[5]==0x70 && b->mpr[6]==0x69 && b->mpr[7]==0 &&
  jb29_code(b,0xb791,(const uint8_t[]){0xad,0x1c,0x27,0xd0,0x06,0x20,0x1d,0xa6,
    0x02,0x00,0x0a,0x20,0x75,0xb0},14) &&
  jb29_code(b,0xa61d,(const uint8_t[]){0x20,0x81,0x59,0x86,0x57,0x84,0x58,
    0xa0,0x03,0xb1,0x01,0x85,0x52,0xa5,0x4b,0xc9,0xfe,0xd0,0x04,0xa5,0x4c,
    0xc9,0xff,0xd0,0x03,0x4c,0xdc,0xa6},28) &&
  jb29_code(b,0xa6dc,(const uint8_t[]){0xa9,0x04,0x4c,0xa3,0x59},5) &&
  jb29_code(b,0x21f8,(const uint8_t[]){0x27,0xb0,0,0,0x29,0x42,0x76,0x40},8);
}
/* The second scanner row executes the same lookup at $B7EA. */
static inline bool jblookup_alt_frame(TheronV1SceneColdMappedBus *b)
{
 return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
  b->mpr[2]==0x68 && b->mpr[3]==0x78 && b->mpr[4]==0x79 &&
  b->mpr[5]==0x70 && b->mpr[6]==0x69 && b->mpr[7]==0 &&
  jb29_code(b,0xb7ea,(const uint8_t[]){0xad,0x1c,0x27,0xd0,0x06,0x20,0x1d,0xa6,
    0x01,0x00,0x0b,0x20,0x75,0xb0},14) &&
  jb29_code(b,0xa61d,(const uint8_t[]){0x20,0x81,0x59,0x86,0x57,0x84,0x58,
    0xa0,0x03,0xb1,0x01,0x85,0x52,0xa5,0x4b,0xc9,0xfe,0xd0,0x04,0xa5,0x4c,
    0xc9,0xff,0xd0,0x03,0x4c,0xdc,0xa6},28) &&
  jb29_code(b,0xa6dc,(const uint8_t[]){0xa9,0x04,0x4c,0xa3,0x59},5) &&
  jb29_code(b,0x21f8,(const uint8_t[]){0x27,0xb0,0,0,0x29,0x42,0x76,0x40},8);
}
static inline bool jblookup_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || !(jblookup_frame(b) || jblookup_alt_frame(b))) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi;
 if(c.pc==0xb791 || c.pc==0xb794 || c.pc==0xb796 ||
    c.pc==0xb7ea || c.pc==0xb7ed || c.pc==0xb7ef) {
  bool alt=c.pc>=0xb7eau;
  if(c.sp!=0xf7 || !(alt ? (jblookup_alt_frame(b) && jb29_code(b,0x2001,(const uint8_t[]){0x4d,0xa2,0xea,0xb7},4)) :
    jb29_code(b,0x2001,(const uint8_t[]){0x44,0xa2,0x91,0xb7},4))) return false;
  if(c.pc==0xb791 || c.pc==0xb7ea) {
   if(!jb29_read(b,0x271c,&c.a)) { return false; } jb29_nz(&c,c.a); c.pc+=3; n=5;
  } else if(c.pc==0xb794 || c.pc==0xb7ed) { if(!(c.p&2u)) return false; c.pc+=2; n=2; }
  else {
   if(!jb29_push(b,&c,0xb7) || !jb29_push(b,&c,alt?0xf1:0x98)) return false;
   c.pc=0xa61d; n=7;
  }
 } else if(c.pc==0xa61d) {
  if(c.sp!=0xf5 || !jb29_push(b,&c,0xa6) || !jb29_push(b,&c,0x1f)) return false;
  c.pc=0x5981; n=7;
 } else {
  bool alt=jblookup_alt_frame(b);
  bool row501=jblookup501_frame(b), row5ce=jblookup5ce_frame(b), row69=jblookup69alt_frame(b);
  if(c.sp!=0xf5 || !(row69 ?
   (jb29_code(b,0x21f6,(const uint8_t[]){0x3b,0xa2,0x27,0xb0},4) &&
    jb29_code(b,0x2001,(const uint8_t[]){0xec,0xb6,0x20,0xa6},4)) : row5ce ?
   (jb29_code(b,0x21f6,(const uint8_t[]){0x32,0xa2,0x27,0xb0},4) &&
    jb29_code(b,0x2001,(const uint8_t[]){0x20,0xb6,0x20,0xa6},4)) : row501 ?
   (jb29_code(b,0x21f6,(const uint8_t[]){0x29,0xa2,0x27,0xb0},4) &&
    jb29_code(b,0x2001,(const uint8_t[]){0x53,0xb5,0x20,0xa6},4)) : alt ? (jb29_code(b,0x21f6,(const uint8_t[]){0x4d,0xa2,0x27,0xb0},4) &&
   jb29_code(b,0x2001,(const uint8_t[]){0xf1,0xb7,0x20,0xa6},4)) :
   (jb29_code(b,0x21f6,(const uint8_t[]){0x44,0xa2,0x27,0xb0},4) &&
    jb29_code(b,0x2001,(const uint8_t[]){0x98,0xb7,0x20,0xa6},4)))) return false;
  switch(c.pc) {
  case 0xa620: if(!jb29_write(b,0x2057,c.x)) return false; c.pc+=2; n=4; break;
  case 0xa622: if(!jb29_write(b,0x2058,c.y)) return false; c.pc+=2; n=4; break;
  case 0xa624: c.y=3; jb29_nz(&c,c.y); c.pc+=2; n=2; break;
  case 0xa626:
   if(!jb29_read(b,0x2001,&lo) || !jb29_read(b,0x2002,&hi) ||
    !jb29_read(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) { return false; } jb29_nz(&c,c.a); c.pc+=2; n=7; break;
  case 0xa628: if(!jb29_write(b,0x2052,c.a)) return false; c.pc+=2; n=4; break;
  case 0xa62a: case 0xa630:
   if(!jb29_read(b,c.pc==0xa62a?0x204b:0x204c,&c.a)) { return false; } jb29_nz(&c,c.a); c.pc+=2; n=4; break;
  case 0xa62c: case 0xa632: {
   uint8_t imm=c.pc==0xa62c?0xfe:0xff;
   c.p=(uint8_t)((c.p&~1u)|(c.a>=imm)); jb29_nz(&c,(uint8_t)(c.a-imm));
   c.pc+=2; n=2; break;
  }
  case 0xa62e: case 0xa634:
   if(!(c.p&2u)) { return false; } c.pc+=2; n=2; break;
  case 0xa636: c.pc=0xa6dc; n=4; break;
  case 0xa6dc: c.a=4; jb29_nz(&c,c.a); c.pc+=2; n=2; break;
  case 0xa6de: c.pc=0x59a3; n=4; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}
static inline bool jblookup_tail_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t tail[]={0x18,0x65,0x01,0x85,0x03,0x90,0x02,0xe6,0x02,
  0xa5,0x02,0x85,0x04,0x68,0x85,0x01,0x68,0x85,0x02,0x6c,0x03,0x20};
 if(!b || !cpu || !cycles || (cpu->p&0x28u) || b->mpr[2]!=0x68 ||
  !jb29_code(b,0xcb5a,(const uint8_t[]){0x73,0xbe,0x20,0xa5,0x27,0x03,0x00,0xa5,0x9f,0x20,0xe7,0x44,0x1a,0x20,0xf1,0x44,0x20,0xab,0xc4},19) ||
    !((jblookup69alt_frame(b) && jb29_code(b,0x21f6,(const uint8_t[]){0x3b,0xa2,0x27,0xb0},4)) ||
      (jblookup5ce_frame(b) && jb29_code(b,0x21f6,(const uint8_t[]){0x32,0xa2,0x27,0xb0},4)) ||
      (jblookup501_frame(b) && jb29_code(b,0x21f6,(const uint8_t[]){0x29,0xa2,0x27,0xb0},4)) ||
      (b->mpr[3]==0x79 && b->mpr[4]==0x7a && jb29_code(b,0x21f8,(const uint8_t[]){0x27,0xb0,0,0,0x29,0x42,0x76,0x40},8)) ||
      (b->mpr[3]==0x78 && b->mpr[4]==0x79 && jb29_code(b,0x21f6,(const uint8_t[]){0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40},10)) ||
      (b->mpr[3]==0x77 && b->mpr[4]==0x78 &&
       jb29_code(b,0xc1d0,(const uint8_t[]){0x20,0x5a,0xcb,0x68,0x53,0x20,0x20,0x17,0x59,0xad,0x2b,0x27,0x4c,0xa3,0x59},15) &&
       jb29_code(b,0x21f6,(const uint8_t[]){0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40},10))) ||
    b->mpr[5]!=0x70 || b->mpr[6]!=0x69 || !jb29_code(b,0x59a3,tail,sizeof tail))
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

/* $B79C tests the source predicate before its optional display call. */
static inline bool jbpred_frame(TheronV1SceneColdMappedBus *b)
{
 return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
  b->mpr[2]==0x68 && b->mpr[3]>=0x68 && b->mpr[3]<=0x87 &&
  b->mpr[4]>=0x68 && b->mpr[4]<=0x87 && b->mpr[5]==0x70 &&
  b->mpr[6]==0x69 && b->mpr[7]==0 &&
  jb29_code(b,0xb075,(const uint8_t[]){0xa5,0x47,0xc9,0xa0,0xd0,0x06,
   0xa5,0x48,0x29,0x0c,0xc9,0x0c,0x60,0xa5,0x47,0xc9,0x00,0xd0,
   0x07,0x20,0xdf,0xc1,0x94,0x6d,0x13,0x82,0x60},27) &&
  jb29_code(b,0xb79c,(const uint8_t[]){0x20,0x75,0xb0,0xd0,0x07,0x20,0x88,
   0xc1,0x02,0x61,0x11,0x82,0x60},13) &&
  jb29_code(b,0x21f8,(const uint8_t[]){0x27,0xb0,0,0,0x29,0x42,0x76,0x40},8);
}
/* The $B557 predicate shares the $B075 body with the other scene rows. */
static inline bool jbpred69alt_frame(TheronV1SceneColdMappedBus *b)
{
 return jblookup69alt_frame(b) &&
  jb29_code(b,0xb6f0,(const uint8_t[]){0x20,0x75,0xb0,0xd0,7,0x20,0x88,0xc1,
   0x0a,0x75,0x11,0x82,0x60},13) &&
  jb29_code(b,0xb075,(const uint8_t[]){0xa5,0x47,0xc9,0xa0,0xd0,0x06,
   0xa5,0x48,0x29,0x0c,0xc9,0x0c,0x60,0xa5,0x47,0xc9,0x00,0xd0,
   0x07,0x20,0xdf,0xc1,0x94,0x6d,0x13,0x82,0x60},27);
}
static inline bool jbpred5ce_frame(TheronV1SceneColdMappedBus *b)
{
 return jblookup5ce_frame(b) &&
  jb29_code(b,0xb624,(const uint8_t[]){0x20,0x75,0xb0,0xd0,7,0x20,0x88,0xc1,
   0xe0,0x6d,0x11,0x82,0x60},13) &&
  jb29_code(b,0xb075,(const uint8_t[]){0xa5,0x47,0xc9,0xa0,0xd0,0x06,
   0xa5,0x48,0x29,0x0c,0xc9,0x0c,0x60,0xa5,0x47,0xc9,0x00,0xd0,
   0x07,0x20,0xdf,0xc1,0x94,0x6d,0x13,0x82,0x60},27);
}
static inline bool jbpred501_frame(TheronV1SceneColdMappedBus *b)
{
 return jblookup501_frame(b) &&
  jb29_code(b,0xb557,(const uint8_t[]){0x20,0x75,0xb0,0xd0,7,0x20,0x88,0xc1,
   0xc2,0x66,0x11,0x82,0x60},13) &&
  jb29_code(b,0xb075,(const uint8_t[]){0xa5,0x47,0xc9,0xa0,0xd0,0x06,
   0xa5,0x48,0x29,0x0c,0xc9,0x0c,0x60,0xa5,0x47,0xc9,0x00,0xd0,
   0x07,0x20,0xdf,0xc1,0x94,0x6d,0x13,0x82,0x60},27);
}
static inline bool jbpred_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || !(jbpred_frame(b) || jblookup_alt_frame(b) || jbpred501_frame(b) || jbpred5ce_frame(b) || jbpred69alt_frame(b))) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi,v;
 if(c.pc==0xb79cu || c.pc==0xb7f5u) {
  if(c.sp!=0xf7u || !jb29_push(b,&c,0xb7) || !jb29_push(b,&c,c.pc==0xb79cu?0x9e:0xf7)) return false;
  c.pc=0xb075; n=7;
 } else if(c.pc==0xb79fu) {
  if(c.sp!=0xf7u) return false;
  if(c.p&2u) { c.pc=0xb7a1; n=2; } else { c.pc=0xb7a8; n=4; }
 } else if(c.pc==0xb7a8u) {
  if(c.sp!=0xf7u || !jb69_pop(b,&c,&lo) || !jb69_pop(b,&c,&hi) ||
   lo!=0x27 || hi!=0xb0) return false;
  c.pc=0xb028; n=7;
 } else {
  if(c.sp!=0xf5u || !(jb29_code(b,0x21f6,(const uint8_t[]){0x9e,0xb7},2) ||
   (jblookup_alt_frame(b) && jb29_code(b,0x21f6,(const uint8_t[]){0xf7,0xb7},2)) ||
   (jbpred501_frame(b) && jb29_code(b,0x21f6,(const uint8_t[]){0x59,0xb5},2)) ||
   (jbpred5ce_frame(b) && jb29_code(b,0x21f6,(const uint8_t[]){0x26,0xb6},2)) ||
   (jbpred69alt_frame(b) && jb29_code(b,0x21f6,(const uint8_t[]){0xf2,0xb6},2)))) return false;
  switch(c.pc) {
  case 0xb075: case 0xb082:
   if(!jb29_read(b,0x2047,&c.a)) { return false; } jb29_nz(&c,c.a); c.pc+=2; n=4; break;
  case 0xb077: case 0xb084:
   v=c.pc==0xb077?0xa0:0; c.p=(uint8_t)((c.p&~1u)|(c.a>=v));
   jb29_nz(&c,(uint8_t)(c.a-v)); c.pc+=2; n=2; break;
  case 0xb079: if(!(c.p&2u)) { c.pc=0xb081; n=4; } else { c.pc+=2; n=2; } break;
  case 0xb081:
   if(!jb69_pop(b,&c,&lo) || !jb69_pop(b,&c,&hi)) return false;
   if(lo==0xf2 && hi==0xb6 && jbpred69alt_frame(b)) c.pc=0xb6f3;
   else if(lo==0x26 && hi==0xb6 && jbpred5ce_frame(b)) c.pc=0xb627;
   else if(lo==0x59 && hi==0xb5 && jbpred501_frame(b)) c.pc=0xb55a;
   else if(hi==0xb7 && (lo==0x9e || lo==0xf7)) c.pc=lo==0x9e?0xb79f:0xb7f8;
   else return false;
   n=7; break;
  case 0xb086: if(!(c.p&2u)) return false; c.pc+=2; n=2; break;
  case 0xb088: if(!jb29_push(b,&c,0xb0) || !jb29_push(b,&c,0x8a)) return false;
   c.pc=0xc1df; n=7; break;
  case 0xb08f:
   if(!jb69_pop(b,&c,&lo) || !jb69_pop(b,&c,&hi) || (lo!=0x9e && lo!=0xf7) || hi!=0xb7) return false;
   c.pc=lo==0x9e?0xb79f:0xb7f8; n=7; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}
/* The second row resumes after its predicate and optionally returns to $B028. */
static inline bool jblookup_post_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t display[]={0xa9,0x86,0x85,0xbe,0xa9,0x6c,0x85,0xbf,
  0xa9,0x0f,0x85,0xc1,0x20,0x81,0x59,0x20,0x9e,0xc3};
 if(!cpu || !cycles || (cpu->p&0x28u) || !jblookup_alt_frame(b) ||
  !jb29_code(b,0xb7f8,(const uint8_t[]){0xd0,0x07,0x20,0x88,0xc1,0xc8,0x7a,0x10,0x82,0x60},10) ||
  !jb29_code(b,0xc188,display,sizeof display)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi;
 if(c.pc==0xb7f8u && c.sp==0xf7u) { c.pc=(c.p&2u)?0xb801u:0xb7fau; n=(c.p&2u)?4:2; }
 else if(c.pc==0xb801u && c.sp==0xf7u) {
  if(!jb69_pop(b,&c,&lo) || !jb69_pop(b,&c,&hi) || lo!=0x27 || hi!=0xb0) return false;
  c.pc=0xb028; n=7;
 } else if(c.pc==0xb7fau && c.sp==0xf7u) {
  if(!jb29_push(b,&c,0xb7) || !jb29_push(b,&c,0xfc)) return false;
  c.pc=0xc188; n=7;
 } else if(c.pc>=0xc188u && c.pc<=0xc194u && c.sp==0xf5u) {
  switch(c.pc) {
  case 0xc188: case 0xc18c: case 0xc190:
   c.a=c.pc==0xc188?0x86:c.pc==0xc18c?0x6c:0x0f;
   jb29_nz(&c,c.a); c.pc+=2; n=2; break;
  case 0xc18a: case 0xc18e: case 0xc192:
   if(!jb29_write(b,c.pc==0xc18a?0x20be:c.pc==0xc18e?0x20bf:0x20c1,c.a)) return false;
   c.pc+=2; n=4; break;
  case 0xc194:
   if(!jb29_push(b,&c,0xc1) || !jb29_push(b,&c,0x96)) return false;
   c.pc=0x5981; n=7; break;
  default: return false;
  }
 } else if(c.pc==0xc197u && c.sp==0xf5u) {
  if(!jb29_code(b,0x21f6,(const uint8_t[]){0x4d,0xa2,0x27,0xb0},4) ||
   !jb29_code(b,0x2001,(const uint8_t[]){0xfc,0xb7,0x97,0xc1},4) ||
   !jb29_push(b,&c,0xc1) || !jb29_push(b,&c,0x99)) return false;
  c.pc=0xc39e; n=7;
 } else return false;
 *cpu=c; *cycles=n; return true;
}
/* $C39E is the memory-to-memory TAI for the second scanner row. */
static inline bool jblookup_clip_frame(TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 return c && !(c->p&0x28u) && c->sp==0xf3u && jblookup_alt_frame(b) &&
  jb29_code(b,0x21f4,(const uint8_t[]){0x99,0xc1,0x4d,0xa2,0x27,0xb0},6) &&
  jb29_code(b,0x2001,(const uint8_t[]){0xfc,0xb7,0x97,0xc1},4) &&
  jb29_code(b,0xc39e,(const uint8_t[]){0xf3,0x1d,0x41,0x62,0x20,0x20,0x00,0x20,0x00,0xc2},10);
}
static inline bool jblookup_clip_jsr(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cycles || !jblookup_clip_frame(b,cpu) || cpu->pc!=0xc3a5u) return false;
 TheronV1ColdCpu c=*cpu;
 if(!jb29_push(b,&c,0xc3) || !jb29_push(b,&c,0xa7)) return false;
 c.pc=0xc200; *cpu=c; *cycles=7; return true;
}
/* $C19A selects the direct display path for the second scanner row. */
static inline bool jblookup_direct_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t entry[]={0xf0,0x3a,0xa5,0xc1,0x20,0xe7,0x44,0x1a,0x20,0xf1,0x44,
  0xa0,0x05,0xb1,0xbe,0xc8,0x85,0xc2,0x84,0xc0,0x18,0x62,
  0x0f,0xc2,0x02,0x69,0x02,0x1f,0xc2,0x02,0x69,0x02,0x2f,0xc2,0x02,0x69,0x02,
  0x3f,0xc2,0x02,0x69,0x02,0x4f,0xc2,0x02,0x69,0x02,0x3a,0x3a,0x85,0xc3,0x43,0x20,
  0x48,0x20,0x5a,0xcb};
 static const uint8_t map[]={0x08,0x48,0x18,0x65,0x00,0x53,0x08,0x68,0x28,0x60,
  0x08,0x48,0x18,0x65,0x00,0x53,0x10,0x68,0x28,0x60};
 if(!b || !cpu || !cycles || (cpu->p&0x28u) || b->mpr[2]!=0x68 ||
  !jb29_code(b,0xcb5a,(const uint8_t[]){0x73,0xbe,0x20,0xa5,0x27,0x03,0x00,0xa5,0x9f,0x20,0xe7,0x44,0x1a,0x20,0xf1,0x44,0x20,0xab,0xc4},19) ||
  b->mpr[5]!=0x70 || b->mpr[6]!=0x69 ||
  !jb29_code(b,0x21f6,(const uint8_t[]){0x4d,0xa2,0x27,0xb0},4) ||
  !jb29_code(b,0x2001,(const uint8_t[]){0xfc,0xb7,0x97,0xc1},4) ||
  !jb29_code(b,0xc19a,entry,sizeof entry) || !jb29_code(b,0x44e7,map,sizeof map)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi,v;
 if(c.pc>=0xcb85u && c.pc<=0xcb99u) {
  if(!jb29_code(b,0xcb85,(const uint8_t[]){0xa5,0x8f,0x85,0xc4,0x9c,0xa4,0x27,
      0x73,0xbe,0x20,0xa8,0x27,0x03,0x00,0xa5,0x22,0x48,0xa5,0x21,0x48,0x20,0x9b,0xcc},23)) return false;
  switch(c.pc) {
  case 0xcb85: if(c.sp!=0xf2 || !jb29_read(b,0x208f,&c.a)) return false;
   jb29_nz(&c,c.a); c.pc+=2; n=4; break;
  case 0xcb87: if(c.sp!=0xf2 || !jb29_write(b,0x20c4,c.a)) return false; c.pc+=2; n=4; break;
  case 0xcb89: if(c.sp!=0xf2 || !jb29_write(b,0x27a4,0)) return false; c.pc+=3; n=5; break;
  case 0xcb93: case 0xcb96:
   if(c.sp!=(c.pc==0xcb93?0xf2:0xf1) || !jb29_read(b,c.pc==0xcb93?0x2022:0x2021,&c.a)) return false;
   jb29_nz(&c,c.a); c.pc+=2; n=4; break;
  case 0xcb95: case 0xcb98:
   if(c.sp!=(c.pc==0xcb95?0xf2:0xf1) || !jb29_push(b,&c,c.a)) return false;
   ++c.pc; n=3; break;
  case 0xcb99:
   if(c.sp!=0xf0 || !jb29_push(b,&c,0xcb) || !jb29_push(b,&c,0x9b)) return false;
   c.pc=0xcc9b; n=7; break;
  default: return false;
  }
 } else  if(c.pc>=0xcb6du && c.pc<=0xcb83u) {
  if(!jb29_code(b,0xcb6d,(const uint8_t[]){0xae,0xa2,0x27,0xbd,0x56,0xcb,0x8d,0xa2,0x27,
      0x8d,0xa3,0x27,0xf0,0x0a,0x48,0xa9,0x04,0x20,0xf9,0xcb,0x68,0x3a,0xd0,0xf6},24)) return false;
  switch(c.pc) {
  case 0xcb6d: if(c.sp!=0xf2 || !jb29_read(b,0x27a2,&c.x)) return false;
   jb29_nz(&c,c.x); c.pc+=3; n=5; break;
  case 0xcb70: if(c.sp!=0xf2 || !jb29_read(b,(uint16_t)(0xcb56u+c.x),&c.a)) return false;
   jb29_nz(&c,c.a); c.pc+=3; n=5; break;
  case 0xcb73: case 0xcb76:
   if(c.sp!=0xf2 || !jb29_write(b,c.pc==0xcb73?0x27a2:0x27a3,c.a)) return false;
   c.pc+=3; n=5; break;
  case 0xcb79: if(c.sp!=0xf2) return false;
   c.pc=(c.p&2u)?0xcb85:0xcb7b; n=(c.p&2u)?4:2; break;
  case 0xcb7b: if(c.sp!=0xf2 || !jb29_push(b,&c,c.a)) return false; ++c.pc; n=3; break;
  case 0xcb7c: if(c.sp!=0xf1) return false; c.a=4; jb29_nz(&c,c.a); c.pc+=2; n=2; break;
  case 0xcb7e: if(c.sp!=0xf1 || !jb29_push(b,&c,0xcb) || !jb29_push(b,&c,0x80)) return false;
   c.pc=0xcbf9; n=7; break;
  case 0xcb81: if(c.sp!=0xf1 || !jb69_pop(b,&c,&c.a)) return false; jb29_nz(&c,c.a); ++c.pc; n=4; break;
  case 0xcb82: if(c.sp!=0xf2) return false; --c.a; jb29_nz(&c,c.a); ++c.pc; n=2; break;
  case 0xcb83: if(c.sp!=0xf2) return false; c.pc=(c.p&2u)?0xcb85:0xcb7b; n=(c.p&2u)?2:4; break;
  default: return false;
  }
 } else  if(c.pc>=0x44e7u && c.pc<=0x44fau) {
  bool second=c.pc>=0x44f1u; unsigned off=c.pc-(second?0x44f1u:0x44e7u);
  unsigned extra=off==0?0:off==1?1:off==8?1:off==9?0:2;
  bool nested=jb29_code(b,0x21f1,(const uint8_t[]){second?0x69:0x65,0xcb},2);
  if(c.sp!=(uint8_t)((nested?0xf0u:0xf3u)-extra) ||
   !(nested || jb29_code(b,0x21f4,(const uint8_t[]){second?0xa4:0xa0,0xc1},2))) return false;
  switch(off) {
  case 0: if(!jb29_push(b,&c,(uint8_t)(c.p|0x10u))) return false; ++c.pc; n=3; break;
  case 1: if(!jb29_push(b,&c,c.a)) return false; ++c.pc; n=3; break;
  case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 3: {
   if(!jb29_read(b,0x2000,&v)) return false;
   uint8_t old=c.a; unsigned sum=c.a+v+(c.p&1u); c.a=(uint8_t)sum;
   c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|((~(old^v)&(old^c.a)&0x80u)?0x40u:0u));
   jb29_nz(&c,c.a); c.pc+=2; n=4; break;
  }
  case 5: if(!theron_v1_scene_cold_bus_set_mpr(b,second?4:3,c.a)) return false; c.pc+=2; n=5; break;
  case 7: if(!jb69_pop(b,&c,&c.a)) return false; jb29_nz(&c,c.a); ++c.pc; n=4; break;
  case 8: if(!jb69_pop(b,&c,&c.p)) return false; c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
  case 9: if(!jb69_pop(b,&c,&lo) || !jb69_pop(b,&c,&hi) ||
   lo!=(nested?(second?0x69:0x65):(second?0xa4:0xa0)) || hi!=(nested?0xcb:0xc1)) { return false; } c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
  default: return false;
  }
 } else {
  if(c.sp!=(c.pc==0xc1d0u?0xf4u:
    (c.pc>=0xcb61u && c.pc<=0xcb6au)?0xf2u:0xf5u)) return false;
  switch(c.pc) {
  case 0xc19a: if(c.p&2u) return false; c.pc+=2; n=2; break;
  case 0xc19c: if(!jb29_read(b,0x20c1,&c.a)) return false; jb29_nz(&c,c.a); c.pc+=2; n=4; break;
  case 0xc19e: case 0xc1a2:
   if(!jb29_push(b,&c,0xc1) || !jb29_push(b,&c,c.pc==0xc19e?0xa0:0xa4)) return false;
   c.pc=c.pc==0xc19e?0x44e7:0x44f1; n=7; break;
  case 0xc1a1: ++c.a; jb29_nz(&c,c.a); ++c.pc; n=2; break;
  case 0xc1a5: c.y=5; jb29_nz(&c,c.y); c.pc+=2; n=2; break;
  case 0xc1a7:
   if(!jb29_read(b,0x20be,&lo) || !jb29_read(b,0x20bf,&hi) ||
    !jb29_read(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
   jb29_nz(&c,c.a); c.pc+=2; n=7; break;
  case 0xc1a9: ++c.y; jb29_nz(&c,c.y); ++c.pc; n=2; break;
  case 0xc1aa: case 0xc1ac:
   if(!jb29_write(b,c.pc==0xc1aa?0x20c2:0x20c0,c.pc==0xc1aa?c.a:c.y)) return false;
   c.pc+=2; n=4; break;
  case 0xc1ae: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 0xc1af: c.a=0; ++c.pc; n=2; break;
  case 0xc1b0: case 0xc1b5: case 0xc1ba: case 0xc1bf: case 0xc1c4: {
   unsigned bit=(c.pc-0xc1b0u)/5u;
   if(!jb29_read(b,0x20c2,&v)) return false;
   bool skip=!(v&(1u<<bit)); c.pc+=skip?5u:3u; n=skip?8:6; break;
  }
  case 0xc1b3: case 0xc1b8: case 0xc1bd: case 0xc1c2: case 0xc1c7: {
   uint8_t old=c.a; unsigned sum=c.a+2u+(c.p&1u); c.a=(uint8_t)sum;
   c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|((~(old^2u)&(old^c.a)&0x80u)?0x40u:0u));
   jb29_nz(&c,c.a); c.pc+=2; n=2; break;
  }
  case 0xc1c9: case 0xc1ca: --c.a; jb29_nz(&c,c.a); ++c.pc; n=2; break;
  case 0xc1cb: if(!jb29_write(b,0x20c3,c.a)) return false; c.pc+=2; n=4; break;
  case 0xc1cd: c.a=b->mpr[5]; jb29_nz(&c,c.a); c.pc+=2; n=4; break;
  case 0xc1cf: if(!jb29_push(b,&c,c.a)) return false; ++c.pc; n=3; break;
  case 0xc1d0:
   if(c.sp!=0xf4 || !jb29_push(b,&c,0xc1) || !jb29_push(b,&c,0xd2)) return false;
   c.pc=0xcb5a; n=7; break;
  case 0xcb61:
   if(!jb29_read(b,0x209f,&c.a)) { return false; } jb29_nz(&c,c.a); c.pc+=2; n=4; break;
  case 0xcb63: case 0xcb67: case 0xcb6a: {
   uint16_t ret=(uint16_t)(c.pc+2u);
   if(!jb29_push(b,&c,(uint8_t)(ret>>8)) || !jb29_push(b,&c,(uint8_t)ret)) return false;
   c.pc=c.pc==0xcb63?0x44e7u:c.pc==0xcb67?0x44f1u:0xc4abu; n=7; break;
  }
  case 0xcb66: ++c.a; jb29_nz(&c,c.a); ++c.pc; n=2; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}
static inline void jblookup_adc(TheronV1ColdCpu *c,uint8_t v)
{
 uint8_t a=c->a; unsigned sum=(unsigned)a+v+(c->p&1u); c->a=(uint8_t)sum;
 c->p=(uint8_t)((c->p&~0x41u)|(sum>255u?1u:0u)|
  ((~(a^v)&(a^c->a)&0x80u)?0x40u:0u)); jb29_nz(c,c->a);
}
/* $CBF9 processes one direct-display plane. */
/* The row callback retains the scanner frame while the mapper changes
 * MPR3 and MPR4. The $CC95 call owns the $CC97 return. */
static inline bool jblookup_callback_row_frame(TheronV1SceneColdMappedBus *b)
{
 return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
  b->mpr[2]==0x68 && b->mpr[5]==0x69 && b->mpr[6]==0x69 && b->mpr[7]==0 &&
  ((b->mpr[3]==0x77 && (b->mpr[4]==0x78 || b->mpr[4]==0x79)) ||
   (b->mpr[3]==0x78 && (b->mpr[4]==0x78 || b->mpr[4]==0x79))) &&
  jb29_code(b,0x21ed,(const uint8_t[]){0x97,0xcc,0x9b,0xcb},4) &&
  jb29_scene_saved_row(b,0x21f1) &&
  jb29_code(b,0x21f3,(const uint8_t[]){0xd2,0xc1,0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40},13) &&
  jb29_code(b,0xcc95,(const uint8_t[]){0x20,0xf9,0xcb,0x4c,0x21,0xc7},6) &&
  jb29_code(b,0xc799,(const uint8_t[]){0x20,0x58,0xc7,0x4c,0x1a,0xc7},6);
}
/* $CBD4 calls $CBF9 with its $CBD6 return above the saved scanner row. */
static inline bool jblookup_row_frame(TheronV1SceneColdMappedBus *b)
{
 return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
  b->mpr[2]==0x68 && b->mpr[5]==0x69 && b->mpr[6]==0x69 && b->mpr[7]==0 &&
  jb29_code(b,0x21ef,(const uint8_t[]){0xd6,0xcb},2) &&
  jb29_scene_saved_row(b,0x21f1) &&
  jb29_code(b,0x21f3,(const uint8_t[]){0xd2,0xc1,0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40},13) &&
  jb29_code(b,0xcbd4,(const uint8_t[]){0x20,0xf9,0xcb,0x64,0x24},5);
}
static inline bool jblookup_plane_dispatch(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,bool reference)
{
 static const uint8_t code[]={0xaa,0xf0,0x3b,0xa5,0xc1,0x20,0xe7,0x44,0x1a,0x20,0xf1,0x44,
  0xa4,0xc0,0xb1,0xbe,0xf0,0x17,0x85,0x9e,0x5f,0x9e,0x03,0xc8,0x80,0x0f,
  0x29,0x1f,0x42,0x18,0x79,0x47,0xc5,0xef,0x9e,0x02,0x1a,0x1a,0x65,0xc3,
  0xa8,0xc8,0xc0,0xc8,0x90,0x0b,0x18,0x98,0xc2,0x65,0xbe,0x85,0xbe,
  0x90,0x02,0xe6,0xbf,0xca,0xd0,0xd2,0x84,0xc0,0x60};
 static const uint8_t map[]={0x08,0x48,0x18,0x65,0x00,0x53,0x08,0x68,0x28,0x60,
  0x08,0x48,0x18,0x65,0x00,0x53,0x10,0x68,0x28,0x60};
 if(!b || !cpu || !cycles || (cpu->p&0x28u) || b->mpr[2]!=0x68 ||
  b->mpr[6]!=0x69) return false;
 bool row=jblookup_row_frame(b);
 bool callback=jblookup_callback_row_frame(b);
 if((!row && !callback && (b->mpr[5]!=0x70 || !jb29_code(b,0x21f0,(const uint8_t[]){0x80,0xcb},2) ||
   !jb29_code(b,0x21f3,(const uint8_t[]){0xd2,0xc1,0x70,0x4d,0xa2,0x27,0xb0},7))) ||
  !jb29_code(b,0xcbf9,code,sizeof code) || !jb29_code(b,0x44e7,map,sizeof map)) return false;
 uint8_t frame_high;
 if(!row && !callback && (!jb29_read(b,0x21f2,&frame_high) || !frame_high || frame_high>4)) return false;
 /* The complete live frame, source and interrupt checks above also
  * qualify the generated code. Mapper calls and the final RTS stay here. */
 if(!reference && cpu->pc>=0xcbf9u && cpu->pc<0xcc37u) {
  if(cpu->sp!=(callback?0xecu:row?0xeeu:0xefu)) return false;
  return theron_v1_lift_plane_step(b,cpu,cycles);
 }
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,l,h;
 if(c.pc>=0x44e7u && c.pc<=0x44fau) {
  bool second=c.pc>=0x44f1u; unsigned off=c.pc-(second?0x44f1u:0x44e7u);
  unsigned extra=off==0?0:off==1?1:off==8?1:off==9?0:2;
  if(c.sp!=(uint8_t)((callback?0xeau:row?0xecu:0xedu)-extra) || !jb29_code(b,callback?0x21eb:row?0x21ed:0x21ee,
    (const uint8_t[]){second?0x04:0x00,0xcc},2)) return false;
  switch(off) {
  case 0: if(!jb29_push(b,&c,(uint8_t)(c.p|0x10u))) return false; ++c.pc; n=3; break;
  case 1: if(!jb29_push(b,&c,c.a)) return false; ++c.pc; n=3; break;
  case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 3: {
   if(!jb29_read(b,0x2000,&v)) return false;
   uint8_t a=c.a; unsigned sum=a+v+(c.p&1u); c.a=(uint8_t)sum;
   c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|((~(a^v)&(a^c.a)&0x80u)?0x40u:0u));
   jb29_nz(&c,c.a); c.pc+=2; n=4; break;
  }
  case 5: if(!theron_v1_scene_cold_bus_set_mpr(b,second?4:3,c.a)) return false; c.pc+=2; n=5; break;
  case 7: if(!jb69_pop(b,&c,&c.a)) return false; jb29_nz(&c,c.a); ++c.pc; n=4; break;
  case 8: if(!jb69_pop(b,&c,&c.p)) return false; c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
  case 9: if(!jb69_pop(b,&c,&l) || !jb69_pop(b,&c,&h)) return false;
   c.pc=(uint16_t)((l|((unsigned)h<<8))+1u); n=7; break;
  default: return false;
  }
 } else {
  if(c.sp!=(callback?0xecu:row?0xeeu:0xefu)) return false;
  switch(c.pc) {
  case 0xcbf9: c.x=c.a; jb29_nz(&c,c.x); ++c.pc; n=2; break;
  case 0xcbfa: c.pc=(c.p&2u)?0xcc37u:0xcbfcu; n=(c.p&2u)?4:2; break;
  case 0xcbfc: case 0xcc05:
   if(!jb29_read(b,c.pc==0xcbfc?0x20c1:0x20c0,c.pc==0xcbfc?&c.a:&c.y)) return false;
   jb29_nz(&c,c.pc==0xcbfc?c.a:c.y); c.pc+=2; n=4; break;
  case 0xcbfe: case 0xcc02: {
   uint16_t ret=(uint16_t)(c.pc+2u);
   if(!jb29_push(b,&c,(uint8_t)(ret>>8)) || !jb29_push(b,&c,(uint8_t)ret)) return false;
   c.pc=c.pc==0xcbfe?0x44e7u:0x44f1u; n=7; break;
  }
  case 0xcc01: ++c.a; jb29_nz(&c,c.a); ++c.pc; n=2; break;
  case 0xcc07: {
   if(!jb29_read(b,0x20be,&l) || !jb29_read(b,0x20bf,&h) ||
    !jb29_read(b,(uint16_t)((l|((unsigned)h<<8))+c.y),&c.a)) return false;
   jb29_nz(&c,c.a); c.pc+=2; n=7; break;
  }
  case 0xcc09: c.pc=(c.p&2u)?0xcc22u:0xcc0bu; n=(c.p&2u)?4:2; break;
  case 0xcc0b: if(!jb29_write(b,0x209e,c.a)) return false; c.pc+=2; n=4; break;
  case 0xcc0d: case 0xcc1a: {
   if(!jb29_read(b,0x209e,&v)) return false;
   bool take=c.pc==0xcc0d?!(v&0x20u):!!(v&0x40u);
   c.pc=(uint16_t)(c.pc+3u+(take?(c.pc==0xcc0d?3u:2u):0u)); n=take?8:6; break;
  }
  case 0xcc10: case 0xcc22: ++c.y; jb29_nz(&c,c.y); ++c.pc; n=2; break;
  case 0xcc11: c.pc=0xcc22; n=4; break;
  case 0xcc13: c.a&=31u; jb29_nz(&c,c.a); c.pc+=2; n=2; break;
  case 0xcc15: v=c.a; c.a=c.y; c.y=v; ++c.pc; n=3; break;
  case 0xcc16: case 0xcc27: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 0xcc17:
   if(!jb29_read(b,(uint16_t)(0xc547u+c.y),&v)) return false;
   jblookup_adc(&c,v); c.pc+=3; n=5; break;
  case 0xcc1d: case 0xcc1e: ++c.a; jb29_nz(&c,c.a); ++c.pc; n=2; break;
  case 0xcc1f: case 0xcc2a:
   if(!jb29_read(b,c.pc==0xcc1f?0x20c3:0x20be,&v)) return false;
   jblookup_adc(&c,v); c.pc+=2; n=4; break;
  case 0xcc21: c.y=c.a; jb29_nz(&c,c.y); ++c.pc; n=2; break;
  case 0xcc23: c.p=(uint8_t)((c.p&~1u)|(c.y>=0xc8u)); jb29_nz(&c,(uint8_t)(c.y-0xc8u)); c.pc+=2; n=2; break;
  case 0xcc25: c.pc=(c.p&1u)?0xcc27u:0xcc32u; n=(c.p&1u)?2:4; break;
  case 0xcc28: c.a=c.y; jb29_nz(&c,c.a); ++c.pc; n=2; break;
  case 0xcc29: c.y=0; ++c.pc; n=2; break;
  case 0xcc2c: if(!jb29_write(b,0x20be,c.a)) return false; c.pc+=2; n=4; break;
  case 0xcc2e: c.pc=(c.p&1u)?0xcc30u:0xcc32u; n=(c.p&1u)?2:4; break;
  case 0xcc30: if(!jb29_read(b,0x20bf,&v) || !jb29_write(b,0x20bf,(uint8_t)(v+1u))) return false;
   jb29_nz(&c,(uint8_t)(v+1u)); c.pc+=2; n=6; break;
  case 0xcc32: --c.x; jb29_nz(&c,c.x); ++c.pc; n=2; break;
  case 0xcc33: c.pc=(c.p&2u)?0xcc35u:0xcc07u; n=(c.p&2u)?2:4; break;
  case 0xcc35: if(!jb29_write(b,0x20c0,c.y)) return false; c.pc+=2; n=4; break;
  case 0xcc37: if(!jb69_pop(b,&c,&l) || !jb69_pop(b,&c,&h) ||
    l!=(callback?0x97:row?0xd6:0x80) || h!=(callback?0xcc:0xcb)) return false;
   c.pc=callback?0xcc98:row?0xcbd7:0xcb81; n=7; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}
static inline bool jblookup_plane_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{ return jblookup_plane_dispatch(b,cpu,cycles,false); }
#ifdef THERON_TEST_PLANE_REFERENCE
static inline bool jblookup_plane_reference_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{ return jblookup_plane_dispatch(b,cpu,cycles,true); }
#endif
#endif
