#ifndef THERON_V1_STARTUP_LOW_JP_WAIT_H
#define THERON_V1_STARTUP_LOW_JP_WAIT_H
#include "theron_v1_startup_low_us_glyph.h"
#include "theron_v1_startup_cf3a.h"

static inline bool ljw_word(TheronV1SceneColdMappedBus *b,uint16_t a,uint16_t v)
{ return lus_eq(b,a,(uint8_t)v) && lus_eq(b,(uint16_t)(a+1u),(uint8_t)(v>>8)); }

/* The low-JP bitmap calls $C1DF with saved X above the $4621
 * trampoline. $5981 consumes the two JSR returns into zero page. */
static inline bool gr_low_jp_wait_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t call[]={0x20,0xdf,0xc1};
 static const uint8_t code[]={0xfa,0x7a,0xe8,0xd0,0x01,0xc8,0x86,0x03,
  0x84,0x04,0xa6,0x01,0xa4,0x02,0x68,0x85,0x01,0x68,0x85,0x02,
  0x5a,0xda,0xa0,0x01,0xb1,0x01,0xaa,0xc8,0xb1,0x01,0xa8,0x6c,0x03,0x20};
 static const uint8_t entry[]={0x20,0x81,0x59,0x20,0x9e,0xc3};
 if(!b || !cpu || !cycles || (cpu->p&0x28u) ||
    !theron_v1_startup_low_jp_48_bitmap_frame(b)) return false;
 for(unsigned i=0;i<sizeof call;i++) if(!lus_eq(b,(uint16_t)(0x4908u+i),call[i])) return false;
 for(unsigned i=0;i<sizeof entry;i++) if(!lus_eq(b,(uint16_t)(0xc1dfu+i),entry[i])) return false;
 for(unsigned i=0;i<sizeof code;i++) if(!lus_eq(b,(uint16_t)(0x5981u+i),code[i])) return false;
 if ((cpu->pc==0xc1e2 || (cpu->pc>=0x5995 && cpu->pc<=0x59a0)) ?
     !ljw_word(b,0x2001,0x490a) : !ljw_word(b,0x21e7,0x490a)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi;
 if(c.pc==0xc1df) {
  if(c.sp!=0xe6 || !ljw_word(b,0x2003,0x4904) ||
     !lus_push(b,&c,0xc1) || !lus_push(b,&c,0xe1)) return false;
  c.pc=0x5981; n=7;
 } else if(c.pc==0xc1e2) {
  if(c.sp!=0xe6 || !ljw_word(b,0x2001,0x490a) ||
     !ljw_word(b,0x2003,0xc1e2) ||
     !lus_push(b,&c,0xc1) || !lus_push(b,&c,0xe4)) return false;
  c.pc=0xc39e; n=7;
 } else {
  unsigned d=(unsigned)(c.pc-0x5981u);
  uint8_t sp=d==0?0xe4:d==1?0xe5:d<=14?0xe6:d<=17?0xe7:
             d<=20?0xe8:d==21?0xe7:0xe6;
  if(d>=sizeof code || c.sp!=sp ||
     (d<=14 && !ljw_word(b,0x21e5,0xc1e1)) ||
     (d<=14 && !ljw_word(b,0x21e7,0x490a)) ||
     (d>=10 && !ljw_word(b,0x2003,0xc1e2)) ||
     (d>=20 && !ljw_word(b,0x2001,0x490a))) return false;
  switch(d) {
  case 0: case 1:
   if(!lus_pop(b,&c,d==0?&c.x:&c.y)) return false;
   lus_nz(&c,d==0?c.x:c.y); ++c.pc; n=4; break;
  case 2: ++c.x; lus_nz(&c,c.x); ++c.pc; n=2; break;
  case 3: c.pc+=(c.p&2u)?2u:3u; n=(c.p&2u)?2u:4u; break;
  case 5: ++c.y; lus_nz(&c,c.y); ++c.pc; n=2; break;
  case 6: case 8:
   if(!lus_w(b,d==6?0x2003:0x2004,d==6?c.x:c.y)) return false;
   c.pc+=2; n=4; break;
  case 10: case 12:
   if(!lus_r(b,d==10?0x2001:0x2002,d==10?&c.x:&c.y)) return false;
   lus_nz(&c,d==10?c.x:c.y); c.pc+=2; n=4; break;
  case 14: case 17:
   if(!lus_pop(b,&c,&c.a)) return false;
   lus_nz(&c,c.a); ++c.pc; n=4; break;
  case 15: case 18:
   if(!lus_w(b,d==15?0x2001:0x2002,c.a)) return false;
   c.pc+=2; n=4; break;
  case 20: case 21:
   if(!lus_push(b,&c,d==20?c.y:c.x)) return false;
   ++c.pc; n=3; break;
  case 22: c.y=1; lus_nz(&c,c.y); c.pc+=2; n=2; break;
  case 24: case 28:
   if(!lus_r(b,0x2001,&lo) || !lus_r(b,0x2002,&hi) ||
      !lus_r(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
   lus_nz(&c,c.a); c.pc+=2; n=7; break;
  case 26: c.x=c.a; lus_nz(&c,c.x); ++c.pc; n=2; break;
  case 27: ++c.y; lus_nz(&c,c.y); ++c.pc; n=2; break;
  case 30: c.y=c.a; lus_nz(&c,c.y); ++c.pc; n=2; break;
  case 31:
   if(!lus_r(b,0x2003,&lo) || !lus_r(b,0x2004,&hi) ||
      (lo|((unsigned)hi<<8))!=0xc1e2) return false;
   c.pc=0xc1e2; n=7; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}
/* The selected record's $4B2D caller uses the same inline dispatcher
 * with its return four stack bytes above the bitmap caller. */
static inline bool gr_low_jp_scene_inline_word(TheronV1SceneColdMappedBus *b,uint16_t addr)
{
 return ljw_word(b,addr,0x4b2fu) || ljw_word(b,addr,0x4b38u) ||
        ljw_word(b,addr,0x4b4du);
}
static inline bool gr_low_jp_scene_wait_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t call[]={0x20,0xdf,0xc1};
 static const uint8_t code[]={0xfa,0x7a,0xe8,0xd0,0x01,0xc8,0x86,0x03,
  0x84,0x04,0xa6,0x01,0xa4,0x02,0x68,0x85,0x01,0x68,0x85,0x02,
  0x5a,0xda,0xa0,0x01,0xb1,0x01,0xaa,0xc8,0xb1,0x01,0xa8,0x6c,0x03,0x20};
 static const uint8_t entry[]={0x20,0x81,0x59,0x20,0x9e,0xc3};
 if(!b || !cpu || !cycles || (cpu->p&0x28u) ||
    !b->bound || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
    b->mpr[2]!=0x68 || b->mpr[3]<0x68 || b->mpr[3]>0x87 ||
    b->mpr[5]!=0x70 || b->mpr[6]!=0x69 || b->mpr[7]!=0 ||
    !ljw_word(b,0x21e6,0x4621) || !lus_eq(b,0x21e8,0x6a)) return false;
 uint8_t lo,hi;
 if(!lus_r(b,(cpu->pc==0xc1dfu)?0x21e3u:0x2001u,&lo) ||
    !lus_r(b,(cpu->pc==0xc1dfu)?0x21e4u:0x2002u,&hi)) return false;
 uint16_t ptr=(uint16_t)(lo|((unsigned)hi<<8));
 if(cpu->pc>=0x5990u && cpu->pc<=0x5994u) ptr=0x4b2fu;
 /* Once the inline helper starts, the pointer may still be on the stack. */
 if(cpu->pc>=0x5981u && cpu->pc<=0x598fu) {
  if(!lus_r(b,0x21e3u,&lo) || !lus_r(b,0x21e4u,&hi)) return false;
  ptr=(uint16_t)(lo|((unsigned)hi<<8));
 }
 if(ptr!=0x4b2fu && ptr!=0x4b38u && ptr!=0x4b4du) return false;
 for(unsigned i=0;i<sizeof call;i++) if(!lus_eq(b,(uint16_t)(ptr-2u+i),call[i])) return false;
 for(unsigned i=0;i<sizeof entry;i++) if(!lus_eq(b,(uint16_t)(0xc1dfu+i),entry[i])) return false;
 for(unsigned i=0;i<sizeof code;i++) if(!lus_eq(b,(uint16_t)(0x5981u+i),code[i])) return false;
 if ((cpu->pc==0xc1e2 || (cpu->pc>=0x5995 && cpu->pc<=0x59a0)) &&
     !ljw_word(b,0x2001,ptr)) return false;
 if ((cpu->pc==0xc1dfu || (cpu->pc>=0x5981u && cpu->pc<=0x598fu)) &&
     !ljw_word(b,0x21e3,ptr)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 if(c.pc==0xc1df) {
  if(c.sp!=0xe2 ||
     !lus_push(b,&c,0xc1) || !lus_push(b,&c,0xe1)) return false;
  c.pc=0x5981; n=7;
 } else if(c.pc==0xc1e2) {
  if(c.sp!=0xe2 || !ljw_word(b,0x2001,ptr) ||
     !ljw_word(b,0x2003,0xc1e2) ||
     !lus_push(b,&c,0xc1) || !lus_push(b,&c,0xe4)) return false;
  c.pc=0xc39e; n=7;
 } else {
  unsigned d=(unsigned)(c.pc-0x5981u);
  uint8_t sp=d==0?0xe0:d==1?0xe1:d<=14?0xe2:d<=17?0xe3:
             d<=20?0xe4:d==21?0xe3:0xe2;
  if(d>=sizeof code || c.sp!=sp ||
     (d<=14 && !ljw_word(b,0x21e1,0xc1e1)) ||
     (d<=14 && !ljw_word(b,0x21e3,ptr)) ||
     (d>=10 && !ljw_word(b,0x2003,0xc1e2)) ||
     (d>=20 && !ljw_word(b,0x2001,ptr))) return false;
  switch(d) {
  case 0: case 1:
   if(!lus_pop(b,&c,d==0?&c.x:&c.y)) return false;
   lus_nz(&c,d==0?c.x:c.y); ++c.pc; n=4; break;
  case 2: ++c.x; lus_nz(&c,c.x); ++c.pc; n=2; break;
  case 3: c.pc+=(c.p&2u)?2u:3u; n=(c.p&2u)?2u:4u; break;
  case 5: ++c.y; lus_nz(&c,c.y); ++c.pc; n=2; break;
  case 6: case 8:
   if(!lus_w(b,d==6?0x2003:0x2004,d==6?c.x:c.y)) return false;
   c.pc+=2; n=4; break;
  case 10: case 12:
   if(!lus_r(b,d==10?0x2001:0x2002,d==10?&c.x:&c.y)) return false;
   lus_nz(&c,d==10?c.x:c.y); c.pc+=2; n=4; break;
  case 14: case 17:
   if(!lus_pop(b,&c,&c.a)) return false;
   lus_nz(&c,c.a); ++c.pc; n=4; break;
  case 15: case 18:
   if(!lus_w(b,d==15?0x2001:0x2002,c.a)) return false;
   c.pc+=2; n=4; break;
  case 20: case 21:
   if(!lus_push(b,&c,d==20?c.y:c.x)) return false;
   ++c.pc; n=3; break;
  case 22: c.y=1; lus_nz(&c,c.y); c.pc+=2; n=2; break;
  case 24: case 28:
   if(!lus_r(b,0x2001,&lo) || !lus_r(b,0x2002,&hi) ||
      !lus_r(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
   lus_nz(&c,c.a); c.pc+=2; n=7; break;
  case 26: c.x=c.a; lus_nz(&c,c.x); ++c.pc; n=2; break;
  case 27: ++c.y; lus_nz(&c,c.y); ++c.pc; n=2; break;
  case 30: c.y=c.a; lus_nz(&c,c.y); ++c.pc; n=2; break;
  case 31:
   if(!lus_r(b,0x2003,&lo) || !lus_r(b,0x2004,&hi) ||
      (lo|((unsigned)hi<<8))!=0xc1e2) return false;
   c.pc=0xc1e2; n=7; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}
#endif
