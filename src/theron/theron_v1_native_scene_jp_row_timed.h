#ifndef THERON_V1_NATIVE_SCENE_JP_ROW_TIMED_H
#define THERON_V1_NATIVE_SCENE_JP_ROW_TIMED_H
#include "theron_v1_native_scene_jp_blookup.h"
/* The second scanner row calls $CC9B with the $CB9C return and
 * the two saved coordinates above the original scanner frame. */
static inline bool jr149_pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ ++c->sp; return jb29_read(b,(uint16_t)(0x2100u|c->sp),v); }
/* $C799 calls the renderer, whose $CB93 saves the two coordinate
 * bytes before $CB99 calls $CC9B. The saved row belongs to the same
 * bounded $01C0-stride table as the ordinary scanner frame. The mapper
 * replaces the inner return with $CC9F or $CCA3 while it is active. */
static inline bool jr149_nested_frame(TheronV1SceneColdMappedBus *b)
{
 if(!b || !b->bound || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
    b->mpr[2]!=0x68 ||
    !((b->mpr[3]==0x77 && b->mpr[4]==0x78) ||
      (b->mpr[3]==0x78 && (b->mpr[4]==0x78 || b->mpr[4]==0x79))) ||
    b->mpr[5]!=0x69 || b->mpr[6]!=0x69 || b->mpr[7]!=0 ||
    !(jb29_code(b,0x21ed,(const uint8_t[]){0x9b,0xc7},2) ||
      jb29_code(b,0x21ed,(const uint8_t[]){0x9f,0xcc},2) ||
      jb29_code(b,0x21ed,(const uint8_t[]){0xa3,0xcc},2) ||
      (jb29_code(b,0x21ed,(const uint8_t[]){0x97,0xcc},2) &&
       jb29_code(b,0xcc95,(const uint8_t[]){0x20,0xf9,0xcb},3))) ||
    !jb29_code(b,0x21ef,(const uint8_t[]){0x9b,0xcb},2) ||
    !jb29_code(b,0x21f3,(const uint8_t[]){0xd2,0xc1,0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40},13) ||
    !jb29_code(b,0xc799,(const uint8_t[]){0x20,0x58,0xc7,0x4c,0x1a,0xc7},6) ||
    !jb29_code(b,0xcb93,(const uint8_t[]){0xa5,0x22,0x48,0xa5,0x21,0x48,0x20,0x9b,0xcc,0xad,0xa4,0x27},12))
  return false;
 return jb29_scene_saved_row(b,0x21f1);
}
static inline bool jr149_c589_frame(TheronV1SceneColdMappedBus *b);
static inline bool jr149_frame(TheronV1SceneColdMappedBus *b)
{
 if(jr149_nested_frame(b)) return true;
 if(b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
    b->mpr[2]==0x68 && b->mpr[6]==0x69 && b->mpr[7]==0 &&
    jr149_c589_frame(b)) return true;
 return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
  b->mpr[2]==0x68 && (b->mpr[5]==0x70 ||
   (b->mpr[5]==0x69 && (b->mpr[3]==0x77 || b->mpr[3]==0x78) &&
    (b->mpr[4]==0x78 || b->mpr[4]==0x79) &&
    jb29_code(b,0xcb99,(const uint8_t[]){0x20,0x9b,0xcc,0xad,0xa4,0x27},6)) ||
   (b->mpr[5]>=0x72 && b->mpr[5]<=0x75 &&
    ((b->mpr[3]==0x78 && b->mpr[4]==0x79) ||
     (b->mpr[3]==0x77 && (b->mpr[4]==0x79 || b->mpr[4]==0x78) &&
      (jb29_code(b,0x21ed,(const uint8_t[]){0x0e,0xcd},2) ||
       jb29_code(b,0x21ed,(const uint8_t[]){0x12,0xcd},2) ||
       (b->mpr[4]==0x78 && jb29_code(b,0x21ef,(const uint8_t[]){0x9b,0xcb,0x40,0x36},4)) ||
       (b->mpr[4]==0x78 && jb29_code(b,0x21ee,(const uint8_t[]){0,0x9b,0xcb},3))) &&
      jb29_code(b,0xcd0c,(const uint8_t[]){0x20,0xe7,0x44,0x1a,0x20,0xf1,0x44},7))) &&
    jb29_code(b,0xcc38,(const uint8_t[]){0x8f,0x9e,0x1a,0xb1,0xa0},5) &&
    jb29_code(b,0xcce4,(const uint8_t[]){0x20,0x38,0xcc,0x8e,0xee,0xcc},6))) &&
  b->mpr[6]==0x69 && b->mpr[7]==0 &&
  ((b->mpr[5]==0x69 && ((b->mpr[3]==0x77 && b->mpr[4]==0x78) ||
     (b->mpr[3]==0x78 && (b->mpr[4]==0x78 || b->mpr[4]==0x79))) &&
    jb29_code(b,0x21ef,(const uint8_t[]){0x9b,0xcb},2) &&
    jb29_scene_row_pointer(b,0x21f1) &&
    jb29_code(b,0x21f3,(const uint8_t[]){0xd2,0xc1,0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40},13) &&
    jb29_code(b,0xcb99,(const uint8_t[]){0x20,0x9b,0xcc,0xad,0xa4,0x27},6)) ||
(b->mpr[5]==0x69 && ((b->mpr[3]==0x77 && b->mpr[4]==0x78) ||
     (b->mpr[3]==0x78 && (b->mpr[4]==0x78 || b->mpr[4]==0x79))) &&
    jb29_code(b,0xcb99,(const uint8_t[]){0x20,0x9b,0xcc,0xad,0xa4,0x27},6) &&
    jb29_code(b,0x21f1,(const uint8_t[]){0x80,0x3b,0xd2,0xc1,0x70,0x4d,0xa2,0x27,
     0xb0,0,0,0x29,0x42,0x76,0x40},15)) ||
   (b->mpr[3]==0x78 && b->mpr[4]==0x79 && b->mpr[5]==0x69 &&
    jb29_code(b,0xc799,(const uint8_t[]){0x20,0x58,0xc7,0x4c,0x1a,0xc7},6) &&
    jb29_code(b,0xcb93,(const uint8_t[]){0xa5,0x22,0x48,0xa5,0x21,0x48,0x20,0x9b,0xcc},9) &&
    jb29_code(b,0x21f1,(const uint8_t[]){0xc0,0x39,0xd2,0xc1,0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40},15)) ||
   jb29_code(b,0x21f1,(const uint8_t[]){0,0x38,0xd2,0xc1,0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40},15) ||
   jb29_code(b,0x21f1,(const uint8_t[]){0x40,0x36,0xd2,0xc1,0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40},15) ||
   jb29_code(b,0x21f1,(const uint8_t[]){0xc0,0x2b,0xd2,0xc1,0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40},15) ||
   (((b->mpr[5]==0x69 && b->mpr[3]==0x78 && b->mpr[4]==0x78 &&
       (jb29_code(b,0x21ed,(const uint8_t[]){0x9f,0xcc,0x9b,0xcb,0xc0,0x32},6) ||
        jb29_code(b,0x21ed,(const uint8_t[]){0xa3,0xcc,0x9b,0xcb,0xc0,0x32},6) ||
        jb29_code(b,0x21ed,(const uint8_t[]){0x9f,0xcc,0x9b,0xcb,0x80,0x2d},6) ||
        jb29_code(b,0x21ed,(const uint8_t[]){0xa3,0xcc,0x9b,0xcb,0x80,0x2d},6) ||
        jb29_code(b,0x21ed,(const uint8_t[]){0x9f,0xcc,0x9b,0xcb,0x40,0x2f},6) ||
        jb29_code(b,0x21ed,(const uint8_t[]){0xa3,0xcc,0x9b,0xcb,0x40,0x2f},6) ||
        jb29_code(b,0x21ed,(const uint8_t[]){0x9f,0xcc,0x9b,0xcb,0x00,0x31},6) ||
        jb29_code(b,0x21ed,(const uint8_t[]){0xa3,0xcc,0x9b,0xcb,0x00,0x31},6))) ||
      (b->mpr[5]==0x69 && b->mpr[3]==0x77 && b->mpr[4]==0x79 &&
       (jb29_code(b,0x21ed,(const uint8_t[]){0x0e,0xcd,0x9b,0xcb,0x80,0x34},6) ||
        jb29_code(b,0x21ed,(const uint8_t[]){0x12,0xcd,0x9b,0xcb,0x80,0x34},6) ||
        jb29_code(b,0x21ed,(const uint8_t[]){0x0e,0xcd,0x9b,0xcb,0x80,0x2d},6) ||
        jb29_code(b,0x21ed,(const uint8_t[]){0x12,0xcd,0x9b,0xcb,0x80,0x2d},6) ||
        jb29_code(b,0x21ed,(const uint8_t[]){0x0e,0xcd,0x9b,0xcb,0x40,0x2f},6) ||
        jb29_code(b,0x21ed,(const uint8_t[]){0x12,0xcd,0x9b,0xcb,0x40,0x2f},6) ||
        jb29_code(b,0x21ed,(const uint8_t[]){0x0e,0xcd,0x9b,0xcb,0x00,0x31},6) ||
        jb29_code(b,0x21ed,(const uint8_t[]){0x12,0xcd,0x9b,0xcb,0x00,0x31},6))) ||
      (b->mpr[5]==0x69 && b->mpr[3]==0x77 && b->mpr[4]==0x78 &&
       (jb29_code(b,0x21ef,(const uint8_t[]){0x9b,0xcb,0x40,0x36},4) ||
        jb29_code(b,0x21ef,(const uint8_t[]){0x9b,0xcb,0xc0,0x32},4) ||
        jb29_code(b,0x21ef,(const uint8_t[]){0x9b,0xcb,0x80,0x2d},4) ||
        jb29_code(b,0x21ef,(const uint8_t[]){0x9b,0xcb,0x40,0x2f},4) ||
        jb29_code(b,0x21ef,(const uint8_t[]){0x9b,0xcb,0x00,0x31},4) ||
        jb29_code(b,0x21ef,(const uint8_t[]){0x9b,0xcb,0x80,0x34},4) ||
        jb29_code(b,0x21ed,(const uint8_t[]){0x12,0xcd,0x9b,0xcb,0x40,0x2f},6) ||
        jb29_code(b,0x21ed,(const uint8_t[]){0x12,0xcd,0x9b,0xcb,0x00,0x31},6))) ||
      /* $3480 retains its row pointer while the first mapper
       * has changed MPR3 and the second mapper is still pending. */
      (b->mpr[5]==0x69 && b->mpr[3]==0x78 && b->mpr[4]==0x78 &&
       (jb29_code(b,0x21ed,(const uint8_t[]){0x9f,0xcc,0x9b,0xcb,0x40,0x36},6) ||
        jb29_code(b,0x21ed,(const uint8_t[]){0xa3,0xcc,0x9b,0xcb,0x40,0x36},6) ||
        jb29_code(b,0x21ed,(const uint8_t[]){0x9f,0xcc,0x9b,0xcb,0x80,0x34},6) ||
        jb29_code(b,0x21ed,(const uint8_t[]){0xa3,0xcc,0x9b,0xcb,0x80,0x34},6))) ||
      (b->mpr[3]==0x78 && b->mpr[4]==0x79) ||
     (b->mpr[5]==0x72 && b->mpr[3]==0x77 &&
      (b->mpr[4]==0x78 || b->mpr[4]==0x79) &&
      (jb29_code(b,0x21ed,(const uint8_t[]){0x0e,0xcd},2) ||
       jb29_code(b,0x21ed,(const uint8_t[]){0x12,0xcd},2) ||
       (b->mpr[4]==0x78 && jb29_code(b,0x21ee,(const uint8_t[]){0,0x9b,0xcb},3))))) &&
    jb29_code(b,0x21f3,(const uint8_t[]){0xd2,0xc1,0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40},13)));
}
/* The mapped $CCF8 return has the $2F40 row pointer saved below it. */
static inline bool jr149_c589_frame(TheronV1SceneColdMappedBus *b)
{
 return b && b->mpr[3]==0x78u && b->mpr[4]==0x79u && b->mpr[5]==0x69u &&
  jb29_code(b,0x21ec,(const uint8_t[]){0xf8,0xcc,0,0x9b,0xcb},5) &&
  jb29_scene_saved_row(b,0x21f1) &&
  jb29_code(b,0x21f3,(const uint8_t[]){0xd2,0xc1,0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40},13);
}
static inline bool jr149_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0xa5,0x9f,0x20,0xe7,0x44,0x1a,0x20,0xf1,0x44,0x64,0x9b,0xa5,0x9d,0xf0,0x60,0xa4,0x20,0xb1,0xa0,0xf0,0xe0,0x85,0x9e,0xc8,0x62,0x5f,0x9e,0x26,0xa5,0x9e,0x29,0x1f,0xaa,0xb1,0xa0,0xc8,0x5a,0xa4,0xa0,0x5a,0xa4,0xa1,0x5a,0x18,0x69,0x00,0x85,0xa0,0x8a,0x69,0x63,0x85,0xa1,0xa9,0x0c,0x20,0xe7,0x44,0xc2,0xb1,0xa0,0x85,0x9e,0xc8,0xa9,0x01,0x48,0x4f,0x9d,0x15,0xef,0x9e,0x12,0x20,0x38,0xcc};
 static const uint8_t map[]={0x08,0x48,0x18,0x65,0x00,0x53,0x08,0x68,0x28,0x60,
  0x08,0x48,0x18,0x65,0x00,0x53,0x10,0x68,0x28,0x60};
 if(!cpu || !cycles || (cpu->p&0x28u) || !jr149_frame(b) ||
  !jb29_code(b,0xcc9b,code,sizeof code) || !jb29_code(b,0x44e7,map,sizeof map) ||
  !jb29_code(b,0xccf4,(const uint8_t[]){0xe6,0x9b,0x20,0x70,0xc5,0x68,0xf0,0x0c,
   0xa5,0x9f,0x20,0xe7,0x44,0x68,0x85,0xa1,0x68,0x85,0xa0,0x7a,0x84,0x20},22) ||
  !jb29_code(b,0xc570,(const uint8_t[]){0x5f,0x9e,0x03,0xc8,0x80,0x11,0xa5,0x9e,
   0x29,0x1f,0x42,0x18,0x79,0x47,0xc5,0xef,0x9e,0x02,0x1a,0x1a,0x65,0x9c,
   0xa8,0xc0,0xc8,0x90,0x0b,0x18,0x98,0xc2,0x65,0xa0,0x85,0xa0,0x90,0x02,0xe6,0xa1,0x60},39))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t lo,hi,v;
 if(c.pc>=0x44e7 && c.pc<=0x44fa) {
  bool second=c.pc>=0x44f1; unsigned off=c.pc-(second?0x44f1u:0x44e7u);
  /* Both mapper calls have the original $EE stack base. */
  unsigned extra=off==0?0:off==1?1:off==8?1:off==9?0:2;
  unsigned base=0xeeu;
  if(c.sp!=(uint8_t)(base-2u-extra)) return false;
  uint16_t ret=second?0xcca3u:0xcc9fu;
  uint16_t at=(uint16_t)(0x2100u|(uint8_t)(base-1u));
  if(!jb29_code(b,at,(const uint8_t[]){(uint8_t)ret,(uint8_t)(ret>>8)},2)) return false;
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
  case 7: if(!jr149_pop(b,&c,&c.a)) return false; jb29_nz(&c,c.a); ++c.pc; n=4; break;
  case 8: if(!jr149_pop(b,&c,&c.p)) return false; c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
  case 9:
   if(!jr149_pop(b,&c,&lo) || !jr149_pop(b,&c,&hi) || (uint16_t)(lo|((unsigned)hi<<8))!=ret) return false;
   c.pc=(uint16_t)(ret+1u); n=7; break;
  default: return false;
  }
 } else {
  switch(c.pc) {
  case 0xcc9b:
   if(c.sp!=0xee || !((b->mpr[3]==0x77 && b->mpr[4]==0x78) ||
     (b->mpr[3]==0x78 && b->mpr[4]==0x79)) ||
    !jb29_code(b,0x21ef,(const uint8_t[]){0x9b,0xcb},2) ||
    !jb29_read(b,0x209f,&c.a)) return false;
   jb29_nz(&c,c.a); c.pc+=2; n=4; break;
  case 0xcc9d: case 0xcca1: {
   if(c.sp!=0xee) return false;
   uint16_t ret=(uint16_t)(c.pc+2u);
   if(!jb29_push(b,&c,(uint8_t)(ret>>8)) || !jb29_push(b,&c,(uint8_t)ret)) return false;
   c.pc=c.pc==0xcca1?0x44f1:0x44e7; n=7; break;
  }
  case 0xcca0: ++c.a; jb29_nz(&c,c.a); ++c.pc; n=2; break;
  case 0xcca4: if(!jb29_write(b,0x209b,0)) return false; c.pc+=2; n=4; break;
  case 0xcca6:
   if(!jb29_read(b,0x209d,&c.a)) return false;
   jb29_nz(&c,c.a); c.pc+=2; n=4; break;
  case 0xcca8: case 0xccae: {
   bool take=!!(c.p&2u);
   c.pc=take?(c.pc==0xcca8u?0xcd0au:0xcc90u):(uint16_t)(c.pc+2u);
   n=take?4:2; break;
  }
  /* A zero descriptor calls $CBF9 before continuing at $C721. */
  case 0xcc90: case 0xcc91: case 0xcc93: case 0xcc95: case 0xcc98:
   if(c.sp!=0xee ||
    !(jr149_nested_frame(b) || (b->mpr[3]==0x77 && b->mpr[4]==0x78) ||
      (c.pc==0xcc98 && b->mpr[3]==0x78 && b->mpr[4]==0x79)) || b->mpr[5]!=0x69 ||
    !(jr149_nested_frame(b) ||
      jb29_code(b,0x21ef,(const uint8_t[]){0x9b,0xcb,0x00,0x31},4) ||
      jb29_code(b,0x21ef,(const uint8_t[]){0x9b,0xcb,0x80,0x34},4) ||
      (b->mpr[3]==0x77 && b->mpr[4]==0x78 &&
       jb29_code(b,0x21ef,(const uint8_t[]){0x9b,0xcb,0xc0,0x39},4))) ||
    !jb29_code(b,0xcc90,(const uint8_t[]){0xc8,0x84,0x20,0xa9,1,0x20,0xf9,0xcb,0x4c,0x21,0xc7},11))
    return false;
   if(c.pc==0xcc90) { ++c.y; jb29_nz(&c,c.y); ++c.pc; n=2; }
   else if(c.pc==0xcc91) { if(!jb29_write(b,0x2020,c.y)) return false; c.pc+=2; n=4; }
   else if(c.pc==0xcc93) { c.a=1; jb29_nz(&c,c.a); c.pc+=2; n=2; }
   else if(c.pc==0xcc95) {
    if(!jb29_push(b,&c,0xcc) || !jb29_push(b,&c,0x97)) return false;
    c.pc=0xcbf9; n=7;
   } else { c.pc=0xc721; n=4; }
   break;
  case 0xccaa: if(!jb29_read(b,0x2020,&c.y)) return false; jb29_nz(&c,c.y); c.pc+=2; n=4; break;
  case 0xccac: {
   if(!jb29_read(b,0x20a0,&lo) || !jb29_read(b,0x20a1,&hi)) return false;
   uint16_t address=(uint16_t)((lo|((unsigned)hi<<8))+c.y);
   unsigned bank=b->mpr[address>>13];
   /* The alternate row resolves a live descriptor through mapped memory.
    * Keep hardware banks outside this owner's read scope. */
   if(!(bank<0x40u || (bank>=0x68u && bank<=0x87u) ||
        (bank>=0xf8u && bank<=0xfbu))) return false;
   bool row3100=b->mpr[3]==0x77 && b->mpr[4]==0x78 && b->mpr[5]==0x69 &&
    jb29_code(b,0x21ef,(const uint8_t[]){0x9b,0xcb,0x00,0x31},4);
   if(!jb29_read(b,address,&c.a) ||
    (c.a!=0xc0 && !row3100 && !(b->mpr[3]==0x78 && b->mpr[4]==0x79))) return false;
   jb29_nz(&c,c.a); c.pc+=2; n=7; break;
  }
  case 0xccb0: if(!jb29_write(b,0x209e,c.a)) return false; c.pc+=2; n=4; break;
  case 0xccb2: ++c.y; jb29_nz(&c,c.y); ++c.pc; n=2; break;
  case 0xccb3: c.a=0; jb29_nz(&c,c.a); ++c.pc; n=2; break;
  case 0xccb4:
   if(!jb29_read(b,0x209e,&v) || (v&0x20u)) return false;
   c.pc=0xccdd; n=8; break;
  case 0xccdd: if(!jb29_push(b,&c,c.a)) return false; ++c.pc; n=3; break;
  case 0xccde: case 0xcce1:
   if(!jb29_read(b,c.pc==0xccde?0x209d:0x209e,&v)) return false;
   if(c.pc==0xccde) {
    if(v&0x10u) { c.pc=0xcce1u; n=6; }
    else { c.pc=0xccf6u; n=8; }
   } else {
    if(v&0x40u) { c.pc=0xccf6u; n=8; }
    else { c.pc=0xcce4u; n=6; }
   } break;
  case 0xccf6:
   if(c.sp!=0xed || !jb29_push(b,&c,0xcc) || !jb29_push(b,&c,0xf8)) return false;
   c.pc=0xc570; n=7; break;
  case 0xc570:
   if(!jb29_read(b,0x209e,&v) || (v&0x20u)) return false;
   c.pc=0xc576; n=8; break;
  case 0xc576: if(!jb29_read(b,0x209e,&c.a)) return false;
   jb29_nz(&c,c.a); c.pc+=2; n=4; break;
  case 0xc578: c.a&=31u; jb29_nz(&c,c.a); c.pc+=2; n=2; break;
  case 0xc57a: v=c.a; c.a=c.y; c.y=v; ++c.pc; n=3; break;
  case 0xc57b: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 0xc57c: case 0xc584: {
   if(!jb29_read(b,c.pc==0xc57c?(uint16_t)(0xc547u+c.y):0x209c,&v)) return false;
   uint8_t old=c.a; unsigned sum=c.a+v+(c.p&1u); c.a=(uint8_t)sum;
   c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|((~(old^v)&(old^c.a)&0x80u)?0x40u:0u));
   jb29_nz(&c,c.a); n=c.pc==0xc57c?5:4; c.pc+=c.pc==0xc57c?3:2; break;
  }
  case 0xc57f:
   if(!jb29_read(b,0x209e,&v)) return false;
   if(v&0x40u) { c.pc=0xc584; n=8; }
   else { c.pc=0xc582; n=6; }
   break;
  case 0xc582: case 0xc583:
   ++c.a; jb29_nz(&c,c.a); ++c.pc; n=2; break;
  case 0xc586: c.y=c.a; jb29_nz(&c,c.y); ++c.pc; n=2; break;
  case 0xc587:
   c.p=(uint8_t)((c.p&~1u)|(c.y>=0xc8u)); jb29_nz(&c,(uint8_t)(c.y-0xc8u));
   c.pc+=2; n=2; break;
  case 0xc589:
   if(c.p&1u) {
    if(c.sp!=0xebu || !jr149_c589_frame(b)) return false;
    c.pc=0xc58b; n=2;
   } else { c.pc=0xc596; n=4; }
   break;
  case 0xc58b: case 0xc58c: case 0xc58d: case 0xc58e:
  case 0xc590: case 0xc592: case 0xc594:
   if(c.sp!=0xebu || !jr149_c589_frame(b)) return false;
   switch(c.pc) {
   case 0xc58b: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
   case 0xc58c: c.a=c.y; jb29_nz(&c,c.a); ++c.pc; n=2; break;
   case 0xc58d: c.y=0; jb29_nz(&c,c.y); ++c.pc; n=2; break;
   case 0xc58e:
    if(!jb29_read(b,0x20a0,&v)) return false;
    jblookup_adc(&c,v); c.pc+=2; n=4; break;
   case 0xc590:
    if(!jb29_write(b,0x20a0,c.a)) return false;
    c.pc+=2; n=4; break;
   case 0xc592: c.pc=(c.p&1u)?0xc594:0xc596; n=(c.p&1u)?2:4; break;
   case 0xc594:
    if(!jb29_read(b,0x20a1,&v) || !jb29_write(b,0x20a1,(uint8_t)(v+1u))) return false;
    jb29_nz(&c,(uint8_t)(v+1u)); c.pc+=2; n=6; break;
   default: return false;
   }
   break;
  case 0xc596:
   if(!jr149_pop(b,&c,&lo) || !jr149_pop(b,&c,&hi) || lo!=0xf8 || hi!=0xcc) return false;
   c.pc=0xccf9; n=7; break;
  case 0xccf9:
   if(!jr149_pop(b,&c,&c.a)) { return false; } jb29_nz(&c,c.a); ++c.pc; n=4; break;
  case 0xccfa: if(!(c.p&2u)) return false; c.pc=0xcd08; n=4; break;
  case 0xcd08: if(!jb29_write(b,0x2020,c.y)) return false; c.pc+=2; n=4; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}
/* $CCE4 resolves the selected tile through $CC38, then copies eight
 * bytes using the writable $CCEE/$CCEF TII operand. */
static inline void jr236_add(TheronV1ColdCpu *c,uint8_t v)
{
 uint8_t a=c->a; unsigned sum=a+v+(c->p&1u); c->a=(uint8_t)sum;
 c->p=(uint8_t)((c->p&~0x41u)|(sum>255u?1u:0u)|
  ((~(a^v)&(a^c->a)&0x80u)?0x40u:0u)); jb29_nz(c,c->a);
}
static inline bool jr236_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t resolve[]={0x8f,0x9e,0x1a,0xb1,0xa0,0xc8,0x85,0x14,
  0xb1,0xa0,0x88,0xaa,0x29,3,0x18,0x69,0x0a,0x20,0xfb,0x44,0x8a,0x29,0xfc,
  0xaa,0xa5,0x14,0x69,0xa0,0x60,0x98,0x18,0x65,0xa0,0xaa,0xa5,0xa1,0x69,0,0x60};
 static const uint8_t mapper[]={0x08,0x48,0x18,0x65,0,0x53,0x20,0x68,0x28,0x60};
 if(!cpu || !cycles || (cpu->p&0x28u) || !jr149_frame(b) ||
  b->mpr[3]!=0x78 || b->mpr[4]!=0x79 ||
  !jb29_code(b,0xcc38,resolve,sizeof resolve) ||
  !jb29_code(b,0x44fb,mapper,sizeof mapper) ||
  !jb29_code(b,0xcce4,(const uint8_t[]){0x20,0x38,0xcc,0x8e,0xee,0xcc,0x8d,0xef,0xcc,0x73},10) ||
  !jb29_code(b,0xccf0,(const uint8_t[]){0x82,0x20,8,0,0xe6,0x9b,0x20,0x70,0xc5},9))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi,v;
 switch(c.pc) {
 case 0xcce4:
  if(c.sp!=0xed || !jb29_push(b,&c,0xcc) || !jb29_push(b,&c,0xe6)) return false;
  c.pc=0xcc38; n=7; break;
 case 0xcc38:
  if(c.sp!=0xeb || !jb29_read(b,0x209e,&v)) return false;
  c.pc=(v&1u)?0xcc55:0xcc3b; n=(v&1u)?8:6; break;
 case 0xcc3b: case 0xcc40:
  if(!jb29_read(b,0x20a0,&lo) || !jb29_read(b,0x20a1,&hi) ||
   !jb29_read(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
  jb29_nz(&c,c.a); c.pc+=2; n=7; break;
 case 0xcc3d: ++c.y; jb29_nz(&c,c.y); ++c.pc; n=2; break;
 case 0xcc3e: if(!jb29_write(b,0x2014,c.a)) return false; c.pc+=2; n=4; break;
 case 0xcc42: --c.y; jb29_nz(&c,c.y); ++c.pc; n=2; break;
 case 0xcc43: c.x=c.a; jb29_nz(&c,c.x); ++c.pc; n=2; break;
 case 0xcc44: case 0xcc4d:
  c.a&=c.pc==0xcc44?3u:0xfcu; jb29_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xcc46: case 0xcc56: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0xcc47: case 0xcc52: case 0xcc5c:
  jr236_add(&c,c.pc==0xcc47?0x0a:c.pc==0xcc52?0xa0:0);
  c.pc+=2; n=2; break;
 case 0xcc49:
  if(c.sp!=0xeb || !jb29_push(b,&c,0xcc) || !jb29_push(b,&c,0x4b)) return false;
  c.pc=0x44fb; n=7; break;
 case 0xcc4c: c.a=c.x; jb29_nz(&c,c.a); ++c.pc; n=2; break;
 case 0xcc4f: case 0xcc59: c.x=c.a; jb29_nz(&c,c.x); ++c.pc; n=2; break;
 case 0xcc50: if(!jb29_read(b,0x2014,&c.a)) return false;
  jb29_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xcc54: case 0xcc5e:
  if(!jr149_pop(b,&c,&lo) || !jr149_pop(b,&c,&hi) || lo!=0xe6 || hi!=0xcc)
   return false;
  c.pc=0xcce7; n=7; break;
 case 0xcc55: c.a=c.y; jb29_nz(&c,c.a); ++c.pc; n=2; break;
 case 0xcc57:
  if(!jb29_read(b,0x20a0,&v)) return false;
  jr236_add(&c,v); c.pc+=2; n=4; break;
 case 0xcc5a: if(!jb29_read(b,0x20a1,&c.a)) return false;
  jb29_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0x44fb: case 0x44fc: case 0x44fd: case 0x44fe:
 case 0x4500: case 0x4502: case 0x4503: case 0x4504: {
  unsigned off=c.pc-0x44fbu;
  unsigned extra=off==0?0:off==1?1:off==8?1:off==9?0:2;
  if(c.sp!=(uint8_t)(0xe9u-extra) ||
   !jb29_code(b,0x21ea,(const uint8_t[]){0x4b,0xcc,0xe6,0xcc},4)) return false;
  switch(off) {
  case 0: if(!jb29_push(b,&c,(uint8_t)(c.p|0x10u))) return false; ++c.pc; n=3; break;
  case 1: if(!jb29_push(b,&c,c.a)) return false; ++c.pc; n=3; break;
  case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 3: if(!jb29_read(b,0x2000,&v)) return false;
   jr236_add(&c,v); c.pc+=2; n=4; break;
  case 5: if(!theron_v1_scene_cold_bus_set_mpr(b,5,c.a)) return false;
   c.pc+=2; n=5; break;
  case 7: if(!jr149_pop(b,&c,&c.a)) return false; jb29_nz(&c,c.a); ++c.pc; n=4; break;
  case 8: if(!jr149_pop(b,&c,&c.p)) return false; c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
  case 9: if(!jr149_pop(b,&c,&lo) || !jr149_pop(b,&c,&hi) || lo!=0x4b || hi!=0xcc)
    return false;
   c.pc=0xcc4c; n=7; break;
  default: return false;
  } break;
 }
 case 0xcce7: if(c.sp!=0xed || !jb29_write(b,0xccee,c.x)) return false; c.pc+=3; n=5; break;
 case 0xccea: if(c.sp!=0xed || !jb29_write(b,0xccef,c.a)) return false; c.pc+=3; n=5; break;
 case 0xccf4:
  if(c.sp!=0xed || !jb29_read(b,0x209b,&v) || !jb29_write(b,0x209b,(uint8_t)(v+1u)))
   return false;
  jb29_nz(&c,(uint8_t)(v+1u)); c.pc+=2; n=6; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
