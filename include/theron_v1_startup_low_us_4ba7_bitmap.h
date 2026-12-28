#ifndef THERON_V1_STARTUP_LOW_US_4BA7_BITMAP_H
#define THERON_V1_STARTUP_LOW_US_4BA7_BITMAP_H
#include "theron_v1_startup_low_us_4ba7.h"

/* $4BFB calls the bitmap wrapper within the $4BA7 sprite helper.
 * Its saved X and sprite return remain below the outer $4627 frame. */
static inline bool theron_v1_startup_low_us_4ba7_bitmap_frame(
 TheronV1SceneColdMappedBus *b)
{
 return b && b->bound && b->mpr[6]==0x69 && b->mpr[5]==0x70 &&
  theron_v1_startup_low_us_4ba7_frame(b);
}
/* Each bitmap call carries an inline descriptor. The shared bitmap
 * advances its raw return by six bytes to skip that descriptor. */
static inline uint16_t theron_v1_startup_low_us_4ba7_bitmap_pointer_at(
 TheronV1SceneColdMappedBus *b,uint16_t address)
{
 uint8_t lo,hi;
 if(!lub_r(b,address,&lo) || !lub_r(b,(uint16_t)(address+1u),&hi)) return 0;
 uint16_t v=(uint16_t)(lo|((unsigned)hi<<8));
 switch(v) {
 case 0x4bfd: case 0x4c05: case 0x4c1e: case 0x4c32: case 0x4c3a: return v;
 default: return 0;
 }
}
/* $59AC increments the high byte in place when $4BFD + 6
 * crosses the page. The intermediate $4CFD is not a caller pointer. */
static inline bool theron_v1_startup_low_us_4ba7_bitmap_zero_pointer(
 TheronV1SceneColdMappedBus *b,uint16_t pc)
{
 return theron_v1_startup_low_us_4ba7_bitmap_pointer_at(b,0x2001) ||
  (pc>=0x59ae && pc<=0x59b2 && lub_word(b,0x2001,0x4cfd));
}
static inline bool theron_v1_startup_low_us_4ba7_bitmap_target(uint16_t v)
{
 switch(v) {
 case 0x4c03: case 0x4c0b: case 0x4c24: case 0x4c38: case 0x4c40:
 case 0x4bfe: case 0x4c06: case 0x4c1f: case 0x4c33: case 0x4c3b: return true;
 default: return false;
 }
}
static inline bool theron_v1_startup_low_us_4ba7_bitmap_begin(
 TheronV1NativeLoadedTia *t,TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c,unsigned ratio)
{
 if(!t || t->active || (ratio!=3 && ratio!=12) || !c || c->pc!=0xb9a3 ||
    c->sp!=0xe0 || !theron_v1_startup_low_us_4ba7_bitmap_frame(b) ||
    !theron_v1_startup_low_us_4ba7_bitmap_pointer_at(b,0x21e1) ||
    !lus_c12c_bytes(b,0xb9a3,(const uint8_t[]){0x73,0xa7,0x20,0x09,0x2f,0x15,0,0x20,0x83,0x59},10))
  return false;
 *t=(TheronV1NativeLoadedTia){.src=0x20a7,.dst=0x2f09,.mode=3,
     .len=21,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
static inline bool theron_v1_startup_low_us_4ba7_bitmap_call(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || cpu->pc!=0xb9aa || cpu->sp!=0xe0 ||
    !theron_v1_startup_low_us_4ba7_bitmap_frame(b) ||
    !theron_v1_startup_low_us_4ba7_bitmap_pointer_at(b,0x21e1) ||
    !lus_c12c_bytes(b,0xb9aa,(const uint8_t[]){0x20,0x83,0x59},3)) return false;
 TheronV1ColdCpu c=*cpu;
 if(!lusdt_jsr(b,&c,0x5983)) return false;
 *cpu=c; *cycles=7; return true;
}
static inline bool theron_v1_startup_low_us_4ba7_bitmap_helper(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0xfa,0x7a,0xe8,0xd0,0x01,0xc8,0x86,0x03,
  0x84,0x04,0xa6,0x01,0xa4,0x02,0x68,0x85,0x01,0x68,0x85,0x02,
  0x5a,0xda,0xa0,0x01,0xb1,0x01,0xaa,0xc8,0xb1,0x01,0xa8,0x6c,0x03,0x20};
 if(!b || !b->bound || !cpu || !cycles || !lub_wait_bitmap_helper_owns(cpu->pc) ||
    (cpu->p&0x28u) || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
    b->mpr[2]!=0x68 || b->mpr[3]<0x68 || b->mpr[3]>0x87 ||
    b->mpr[5]!=0x70 || b->mpr[6]!=0x69 || b->mpr[7]!=0 ||
    !lub_eq(b,0x4036,0x50)) return false;
 unsigned off=cpu->pc-0x5983u;
 uint8_t sp=off==0 ? 0xde : off==1 ? 0xdf : off<=14 ? 0xe0 :
    off<=17 ? 0xe1 : off<=20 ? 0xe2 : off==21 ? 0xe1 : 0xe0;
 if(cpu->sp!=sp || (off<=14 && !lub_word(b,0x21df,0xb9ac)) ||
    (off<=20 && !theron_v1_startup_low_us_4ba7_bitmap_pointer_at(b,0x21e1)) ||
    (off>=10 && (!lub_eq(b,0x2003,0xad) || !lub_eq(b,0x2004,0xb9))) ||
    (off>=22 && !theron_v1_startup_low_us_4ba7_bitmap_pointer_at(b,0x2001)))
  return false;
 if(!theron_v1_startup_low_us_4ba7_bitmap_frame(b)) return false;
 for(unsigned i=0;i<sizeof code;i++)
  if(!lub_eq(b,(uint16_t)(0x5983u+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t lo,hi;
 switch(off) {
 case 0: if(!lusdt_pop(b,&c,&c.x)) return false; lub_nz(&c,c.x); ++c.pc; n=4; break;
 case 1: if(!lusdt_pop(b,&c,&c.y)) return false; lub_nz(&c,c.y); ++c.pc; n=4; break;
 case 2: ++c.x; lub_nz(&c,c.x); ++c.pc; n=2; break;
 case 3: c.pc+=(c.p&2u)?2u:3u; n=(c.p&2u)?2:4; break;
 case 5: ++c.y; lub_nz(&c,c.y); ++c.pc; n=2; break;
 case 6: if(!lub_w(b,0x2003,c.x)) return false; c.pc+=2; n=4; break;
 case 8: if(!lub_w(b,0x2004,c.y)) return false; c.pc+=2; n=4; break;
 case 10: if(!lub_r(b,0x2001,&c.x)) return false; lub_nz(&c,c.x); c.pc+=2; n=4; break;
 case 12: if(!lub_r(b,0x2002,&c.y)) return false; lub_nz(&c,c.y); c.pc+=2; n=4; break;
 case 14: case 17: if(!lusdt_pop(b,&c,&c.a)) return false;
  lub_nz(&c,c.a); ++c.pc; n=4; break;
 case 15: if(!lub_w(b,0x2001,c.a)) return false; c.pc+=2; n=4; break;
 case 18: if(!lub_w(b,0x2002,c.a)) return false; c.pc+=2; n=4; break;
 case 20: if(!lusdt_push(b,&c,c.y)) return false; ++c.pc; n=3; break;
 case 21: if(!lusdt_push(b,&c,c.x)) return false; ++c.pc; n=3; break;
 case 22: c.y=1; lub_nz(&c,c.y); c.pc+=2; n=2; break;
 case 24: case 28:
  if(!lub_r(b,0x2001,&lo) || !lub_r(b,0x2002,&hi) ||
     !lub_r(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
  lub_nz(&c,c.a); c.pc+=2; n=7; break;
 case 26: c.x=c.a; lub_nz(&c,c.x); ++c.pc; n=2; break;
 case 27: ++c.y; lub_nz(&c,c.y); ++c.pc; n=2; break;
 case 30: c.y=c.a; lub_nz(&c,c.y); ++c.pc; n=2; break;
 case 31: if(!lub_r(b,0x2003,&lo) || !lub_r(b,0x2004,&hi) ||
     (lo|((unsigned)hi<<8))!=0xb9ad) return false;
  c.pc=0xb9ad; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
static inline bool theron_v1_startup_low_us_4ba7_bitmap_body_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!theron_v1_startup_low_us_4ba7_bitmap_frame(b) || !cpu || !cycles ||
    (cpu->p&0x28u) || cpu->sp!=0xe0 || !theron_v1_startup_low_us_4ba7_bitmap_pointer_at(b,0x2001)) return false;
 /* FNV-1a of the 28 original bytes at $B9AD..$B9C8. */
 uint32_t hash=UINT32_C(2166136261); uint8_t v,lo,hi;
 for(unsigned i=0;i<28;i++) {
  if(!lub_r(b,(uint16_t)(0xb9adu+i),&v)) return false;
  hash=(hash^v)*UINT32_C(16777619);
 }
 if(hash!=UINT32_C(0x88e4c0be)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 if(c.pc>=0xb9cbu && c.pc<=0xb9d3u) {
  static const uint8_t resume[]={0x64,0xa7,0xa5,0xbb,0x85,0xb1,0xa5,0xb9,
   0x85,0xad,0x73,0xaa,0x20,0xb4,0x20,0x02,0x00,0x44,0x46};
  for(unsigned i=0;i<sizeof resume;i++)
   if(!lub_eq(b,(uint16_t)(0xb9cbu+i),resume[i])) return false;
  switch(c.pc) {
  case 0xb9cb: if(!lub_w(b,0x20a7,0)) return false; c.pc+=2; n=4; break;
  case 0xb9cd: case 0xb9d1:
   if(!lub_r(b,c.pc==0xb9cd?0x20bb:0x20b9,&c.a)) return false;
   lub_nz(&c,c.a); c.pc+=2; n=4; break;
  case 0xb9cf: case 0xb9d3:
   if(!lub_w(b,c.pc==0xb9cf?0x20b1:0x20ad,c.a)) return false;
   c.pc+=2; n=4; break;
  default: return false;
  }
  *cpu=c; *cycles=n; return true;
 }
 switch((unsigned)(uint16_t)(c.pc-0xb9adu)) {
 case 0: if(!lub_w(b,0x20b7,c.x)) return false; c.pc+=2; n=4; break;
 case 2: if(!lub_w(b,0x20bb,c.y)) return false; c.pc+=2; n=4; break;
 case 4: c.y=3; lub_nz(&c,c.y); c.pc+=2; n=2; break;
 case 6: case 11: case 18: {
  if(!lub_r(b,0x2001,&lo) || !lub_r(b,0x2002,&hi) ||
     !lub_r(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
  lub_nz(&c,c.a); c.pc+=2; n=7; break;
 }
 case 8: case 15: case 22: {
  uint16_t dst=(uint16_t)(0x2000u| (c.pc==0xb9b5?0xbau:c.pc==0xb9bc?0xb9u:0xb8u));
  if(!lub_w(b,dst,c.a)) return false;
  c.pc+=2; n=4; break;
 }
 case 10: case 17: case 24: ++c.y; lub_nz(&c,c.y); ++c.pc; n=2; break;
 case 13: case 20:
  if(c.p&2u) { c.pc=0xba08; n=4; } else { c.pc+=2; n=2; } break;
 case 25:
  if(!lub_w(b,(uint16_t)(0x2100u|c.sp),0xb9)) return false;
  --c.sp;
  if(!lub_w(b,(uint16_t)(0x2100u|c.sp),0xc8)) return false;
  --c.sp; c.pc=0xb946; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}


/* The rectangle shares code with the selected glyph path but has its own
 * $B9C8 return and $4904 inline caller. Keep the low-US frame live. */
static inline bool theron_v1_startup_low_us_4ba7_bitmap_rectangle_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) ||
    !theron_v1_startup_low_us_4ba7_bitmap_frame(b) ||
    !theron_v1_startup_low_us_4ba7_bitmap_pointer_at(b,0x2001)) return false;
 bool rect=cpu->pc>=0xb946u && cpu->pc<=0xb961u;
 if(rect ? (cpu->sp!=0xde || !lub_word(b,0x21df,0xb9c8)) :
    (cpu->pc!=0xb9c9u || cpu->sp!=0xe0)) return false;
 uint32_t hash=UINT32_C(2166136261); uint8_t v,lo,hi;
 for(unsigned i=0;i<28;i++) {
  if(!lub_r(b,(uint16_t)(0xb946u+i),&v)) return false;
  hash=(hash^v)*UINT32_C(16777619);
 }
 if(hash!=UINT32_C(0x19692f67) || !lub_eq(b,0xb9c9,0x44) ||
    !lub_eq(b,0xb9ca,0x97)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 if(!rect) {
  /* BSR $B962, with the raw return $B9CA. */
  if(!lub_w(b,(uint16_t)(0x2100u|c.sp),0xb9)) return false;
  --c.sp;
  if(!lub_w(b,(uint16_t)(0x2100u|c.sp),0xca)) return false;
  --c.sp; c.pc=0xb962; n=8;
 } else switch((unsigned)(c.pc-0xb946u)) {
 case 0: if(!lub_r(b,0x2007,&c.a)) return false;
  lub_nz(&c,c.a); c.pc+=2; n=4; break;
 case 2: case 3: case 4: case 13: case 16: case 19: case 22:
  c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
  lub_nz(&c,c.a); ++c.pc; n=2; break;
 case 5: if(!lub_w(b,0x20b6,c.a)) return false; c.pc+=2; n=4; break;
 case 7: c.x=c.a; lub_nz(&c,c.x); ++c.pc; n=2; break;
 case 8: if(!lub_r(b,(uint16_t)(0x4848u+c.x),&c.a)) return false;
  lub_nz(&c,c.a); c.pc+=3; n=5; break;
 case 11: if(!lub_w(b,0x20b3,0)) return false; c.pc+=2; n=4; break;
 case 14: case 17: case 20: case 23:
  if(!lub_r(b,0x20b3,&v)) return false;
  { uint8_t r=(uint8_t)((v<<1)|(c.p&1u));
    c.p=(uint8_t)((c.p&~1u)|(v>>7)); lub_nz(&c,r);
    if(!lub_w(b,0x20b3,r)) return false; }
  c.pc+=2; n=6; break;
 case 25: if(!lub_w(b,0x20b2,c.a)) return false; c.pc+=2; n=4; break;
 case 27:
  if(!lub_r(b,0x21df,&lo) || !lub_r(b,0x21e0,&hi) ||
     (lo|((unsigned)hi<<8))!=0xb9c8u) return false;
  c.sp=0xe0; c.pc=0xb9c9; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

static inline bool theron_v1_startup_low_us_4ba7_bitmap_scan_frame(
 TheronV1SceneColdMappedBus *b)
{
 return theron_v1_startup_low_us_4ba7_bitmap_frame(b) &&
  theron_v1_startup_low_us_4ba7_bitmap_pointer_at(b,0x2001) &&
  lub_wait_scan_hash(b,0xb962,65,UINT32_C(0x0ffbcdd7)) &&
  lub_wait_scan_hash(b,0xb92c,14,UINT32_C(0x1bbe7832));
}
/* $B962 retains the $B9CA BSR return. Its two arithmetic children
 * reuse $B92C and $B93A with distinct return words. */
static inline bool theron_v1_startup_low_us_4ba7_bitmap_scan_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cycles || !theron_v1_startup_low_us_4ba7_bitmap_scan_frame(b)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 bool child=(c.pc>=0xb92cu && c.pc<=0xb945u);
 if(child) {
  bool scan=c.sp==0xdc && lub_word(b,0x21df,0xb9ca) &&
     (lub_wait_scan_raw(b,c.sp,0xb977) || lub_wait_scan_raw(b,c.sp,0xb98b));
  bool tail=c.sp==0xde && (lub_wait_scan_raw(b,c.sp,0xb9f0) ||
     lub_wait_scan_raw(b,c.sp,0xba05));
  if(!scan && !tail) return false;
 } else if(c.sp!=0xde || !lub_word(b,0x21df,0xb9ca)) return false;
 switch(c.pc) {
 case 0xb962: if(!lub_r(b,0x20b6,&c.x)) return false;
  lub_nz(&c,c.x); c.pc+=2; n=4; break;
 case 0xb964: case 0xb969:
  if(!lub_r(b,(uint16_t)((c.pc==0xb964?0x484au:0x484bu)+c.x),&c.a)) return false;
  lub_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xb967: case 0xb96c:
  if(!lub_w(b,c.pc==0xb967?0x20aa:0x20ab,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xb96e: case 0xb982:
  if(!lub_r(b,c.pc==0xb96e?0x20ba:0x20bb,&c.a)) return false;
  lub_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xb970: case 0xb971: case 0xb972:
 case 0xb984: case 0xb985: case 0xb986:
  c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; lub_nz(&c,c.a);
  ++c.pc; n=2; break;
 case 0xb973: case 0xb987: c.y=c.a; lub_nz(&c,c.y); ++c.pc; n=2; break;
 case 0xb974: case 0xb988:
  if(c.p&2u) { c.pc=c.pc==0xb974?0xb97b:0xb98f; n=4; }
  else { c.pc+=2; n=2; } break;
 case 0xb976: case 0xb98a: {
  uint16_t ret=(uint16_t)(c.pc+1u), target=c.pc==0xb976?0xb92c:0xb93a;
  if(!lub_wait_scan_push(b,&c,(uint8_t)(ret>>8)) ||
     !lub_wait_scan_push(b,&c,(uint8_t)ret)) return false;
  c.pc=target; n=8; break;
 }
 case 0xb978: case 0xb98c: --c.y; lub_nz(&c,c.y); ++c.pc; n=2; break;
 case 0xb979: case 0xb98d:
  if(!(c.p&2u)) { c.pc=c.pc==0xb979?0xb976:0xb98a; n=4; }
  else { c.pc+=2; n=2; } break;
 case 0xb996: case 0xb99c:
  if(!lub_r(b,c.pc==0xb996?0x20ba:0x20bb,&c.a)) return false;
  lub_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xb998: case 0xb99e: c.a&=7; lub_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xb99a: case 0xb9a0:
  if(!lub_w(b,c.pc==0xb99a?0x20ba:0x20bb,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xb9a2:
  if(!lub_wait_scan_raw(b,c.sp,0xb9ca)) return false;
  c.sp+=2; c.pc=0xb9cb; n=7; break;
 case 0xb92c: case 0xb933: case 0xb93a:
  if(!lub_r(b,c.pc==0xb92c?0x20aa:c.pc==0xb933?0x20ab:0x20b4,&c.a)) return false;
  lub_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xb92e: case 0xb93c: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0xb92f: case 0xb935:
  if(!lub_r(b,c.pc==0xb92f?0x20b2:0x20b3,&v)) return false;
  lub_wait_scan_add(&c,v); c.pc+=2; n=4; break;
 case 0xb93d: lub_wait_scan_add(&c,0x10); c.pc+=2; n=2; break;
 case 0xb931: case 0xb937: case 0xb93f:
  if(!lub_w(b,c.pc==0xb931?0x20aa:c.pc==0xb937?0x20ab:0x20b4,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xb941:
  if(!(c.p&1u)) { c.pc=0xb945; n=4; } else { c.pc+=2; n=2; } break;
 case 0xb943:
  if(!lub_r(b,0x20b5,&v)) return false;
  ++v; if(!lub_w(b,0x20b5,v)) return false;
  lub_nz(&c,v); c.pc+=2; n=6; break;
 case 0xb939: case 0xb945: {
  uint16_t normal=c.pc==0xb939?0xb977u:0xb98bu;
  uint16_t tail=c.pc==0xb939?0xba05u:0xb9f0u;
  if(lub_wait_scan_raw(b,c.sp,normal)) c.pc=(uint16_t)(normal+1u);
  else if(lub_wait_scan_raw(b,c.sp,tail)) c.pc=(uint16_t)(tail+1u);
  else return false;
  c.sp+=2; n=7; break;
 }
 default: return false;
 }
 (void)lo; (void)hi;
 *cpu=c; *cycles=n; return true;
}
/* $B9DC calls the pixel writer at $BA24. */
static inline bool theron_v1_startup_low_us_4ba7_bitmap_pixel_call(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cycles || !theron_v1_startup_low_us_4ba7_bitmap_scan_frame(b) || cpu->pc!=0xb9dc ||
    cpu->sp!=0xe0 || !lub_eq(b,0xb9dc,0x44) || !lub_eq(b,0xb9dd,0x46))
  return false;
 TheronV1ColdCpu c=*cpu;
 if(!lub_wait_scan_push(b,&c,0xb9) || !lub_wait_scan_push(b,&c,0xdd)) return false;
 c.pc=0xba24; *cpu=c; *cycles=8; return true;
}
static inline bool theron_v1_startup_low_us_4ba7_bitmap_resume_tii(TheronV1NativeLoadedTia *t,
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 if(!t || t->active || (ratio!=3 && ratio!=12) || !theron_v1_startup_low_us_4ba7_bitmap_scan_frame(b) ||
    c->pc!=0xb9d5 || c->sp!=0xe0 || !lub_eq(b,0xb9d5,0x73) ||
    !lub_word(b,0xb9d6,0x20aa) || !lub_word(b,0xb9d8,0x20b4) ||
    !lub_word(b,0xb9da,2)) return false;
 *t=(TheronV1NativeLoadedTia){.src=0x20aa,.dst=0x20b4,.mode=3,.len=2,
  .ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
static inline bool theron_v1_startup_low_us_4ba7_bitmap_scan_tii(TheronV1NativeLoadedTia *t,
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 if(!t || t->active || (ratio!=3 && ratio!=12) || !theron_v1_startup_low_us_4ba7_bitmap_scan_frame(b) ||
    c->sp!=0xde || !lub_word(b,0x21df,0xb9ca) ||
    (c->pc!=0xb97b && c->pc!=0xb98f)) return false;
 *t=(TheronV1NativeLoadedTia){.src=c->pc==0xb97b?0x20aa:0x20b4,
  .dst=c->pc==0xb97b?0x20b4:0x20aa,.mode=3,.len=2,.ratio=ratio,
  .left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}

/* $B9DD is the raw return of the scene's $BA24 pixel call. The
 * next bitmap pass uses the same $4B1C inline pointer. */
static inline bool theron_v1_startup_low_us_4ba7_bitmap_tail_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={
  0xa5,0xad,0x18,0x65,0xb1,0x38,0xe9,0x08,0x90,0x0b,0xf0,0x09,
  0x85,0xad,0x64,0xb1,0x20,0x3a,0xb9,0x80,0xe9,
  0xa5,0xb8,0x18,0x65,0xba,0x38,0xe9,0x08,0x90,0x0b,0xf0,0x09,
  0x85,0xb8,0x64,0xba,0x20,0x2c,0xb9,0x80,0xc3,
  0x73,0x09,0x2f,0xa7,0x20,0x15,0x00,0xa9,0x06,0x4c,0xa5,0x59};
 if(!cpu || !cycles || (cpu->p&0x28u) ||
    !theron_v1_startup_low_us_4ba7_bitmap_frame(b) ||
    !theron_v1_startup_low_us_4ba7_bitmap_pointer_at(b,0x2001) ||
    !lus_c12c_bytes(b,0xb9de,code,sizeof code)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
 switch(c.pc) {
 case 0xb9de: case 0xb9f3:
  if(!lub_r(b,c.pc==0xb9de?0x20ad:0x20b8,&c.a)) return false;
  lub_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xb9e0: case 0xb9f5: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0xb9e1: case 0xb9f6:
  if(!lub_r(b,c.pc==0xb9e1?0x20b1:0x20ba,&v)) return false;
  lub_wait_scan_add(&c,v); c.pc+=2; n=4; break;
 case 0xb9e3: case 0xb9f8: c.p|=1u; ++c.pc; n=2; break;
 case 0xb9e4: case 0xb9f9: {
  uint8_t old=c.a; unsigned sub=8u+((c.p&1u)?0u:1u);
  c.a=(uint8_t)(old-sub);
  c.p=(uint8_t)((c.p&~0x41u)|(old>=sub?1u:0u)|
    (((old^8u)&(old^c.a)&0x80u)?0x40u:0u));
  lub_nz(&c,c.a); c.pc+=2; n=2; break;
 }
 case 0xb9e6: case 0xb9fb:
  if(!(c.p&1u)) { c.pc=c.pc==0xb9e6?0xb9f3:0xba08; n=4; }
  else { c.pc+=2; n=2; } break;
 case 0xb9e8: case 0xb9fd:
  if(c.p&2u) { c.pc=c.pc==0xb9e8?0xb9f3:0xba08; n=4; }
  else { c.pc+=2; n=2; } break;
 case 0xb9ea: case 0xb9ff:
  if(!lub_w(b,c.pc==0xb9ea?0x20ad:0x20b8,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xb9ec: case 0xba01:
  if(!lub_w(b,c.pc==0xb9ec?0x20b1:0x20ba,0)) return false;
  c.pc+=2; n=4; break;
 case 0xb9ee: case 0xba03: {
  uint16_t ret=(uint16_t)(c.pc+2u);
  if(!lub_wait_scan_push(b,&c,(uint8_t)(ret>>8)) ||
     !lub_wait_scan_push(b,&c,(uint8_t)ret)) return false;
  c.pc=c.pc==0xb9ee?0xb93a:0xb92c; n=7; break;
 }
 case 0xb9f1: c.pc=0xb9dc; n=4; break;
 case 0xba06: c.pc=0xb9cb; n=4; break;
 case 0xba0f: c.a=6; lub_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xba11: c.pc=0x59a5; n=4; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
static inline bool theron_v1_startup_low_us_4ba7_bitmap_zero_tii(
 TheronV1NativeLoadedTia *t,TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c,unsigned ratio)
{
 if(!t || t->active || (ratio!=3 && ratio!=12) || !c ||
    c->pc!=0xba08 || c->sp!=0xe0 ||
    !theron_v1_startup_low_us_4ba7_bitmap_frame(b) ||
    !theron_v1_startup_low_us_4ba7_bitmap_pointer_at(b,0x2001) ||
    !lus_c12c_bytes(b,0xba08,(const uint8_t[]){0x73,9,0x2f,0xa7,0x20,0x15,0},7))
  return false;
 *t=(TheronV1NativeLoadedTia){.src=0x2f09,.dst=0x20a7,.mode=3,
    .len=21,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}

/* Zero-size bitmap pointer advance restores the saved caller before $4B22. */
static inline bool theron_v1_startup_low_us_4ba7_bitmap_zero_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cycles || !theron_v1_startup_low_us_4ba7_bitmap_frame(b) ||
    !cpu || (cpu->p&0x28u) ||
    !lus_c12c_bytes(b,0x59a5,(const uint8_t[]){0x18,0x65,0x01,0x85,0x03,0x90,0x02,0xe6,0x02,0xa5,0x02,0x85,0x04,0x68,0x85,0x01,0x68,0x85,0x02,0x6c,0x03,0x20},22)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi,v;
 if(c.pc==0xba0f || c.pc==0xba11) {
  if(c.sp!=0xe0 || !theron_v1_startup_low_us_4ba7_bitmap_pointer_at(b,0x2001)) return false;
  if(c.pc==0xba0f) { c.a=6; lub_nz(&c,c.a); c.pc+=2; n=2; }
  else { c.pc=0x59a5; n=4; }
 } else {
  uint8_t sp=c.pc<=0x59b2?0xe0:c.pc<=0x59b5?0xe1:0xe2;
  bool post_frame=c.sp==(uint8_t)(sp+2u) && lub_word(b,0x21e1,0) &&
      (lub_word(b,0x21e4,0x4b74) || lub_word(b,0x21e4,0x4b84)) &&
      lub_word(b,0x21e6,0x4627);
  if(c.pc<0x59a5 || c.pc>0x59b8 || (c.sp!=sp && !post_frame)) return false;
  if(post_frame && c.pc==0x59a5 && !lub_word(b,0x2003,0xc1e2)) return false;
  if(c.pc<=0x59b2 && !theron_v1_startup_low_us_4ba7_bitmap_zero_pointer(b,c.pc)) return false;
  switch(c.pc) {
  case 0x59a5: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 0x59a6:
   if(!lub_r(b,0x2001,&v)) return false;
   lub_wait_scan_add(&c,v); c.pc+=2; n=4; break;
  case 0x59a8: if(!lub_w(b,0x2003,c.a)) return false; c.pc+=2; n=4; break;
  case 0x59aa:
   if(!(c.p&1u)) { c.pc=0x59ae; n=4; } else { c.pc+=2; n=2; } break;
  case 0x59ac:
   if(!lub_r(b,0x2002,&v)) return false;
   ++v; if(!lub_w(b,0x2002,v)) return false;
   lub_nz(&c,v); c.pc+=2; n=6; break;
  case 0x59ae: if(!lub_r(b,0x2002,&c.a)) return false;
   lub_nz(&c,c.a); c.pc+=2; n=4; break;
  case 0x59b0: if(!lub_w(b,0x2004,c.a)) return false; c.pc+=2; n=4; break;
  case 0x59b2: case 0x59b5:
   ++c.sp; if(!lub_r(b,(uint16_t)(0x2100u|c.sp),&c.a)) return false;
   lub_nz(&c,c.a); ++c.pc; n=4; break;
  case 0x59b3: case 0x59b6:
   if(!lub_w(b,c.pc==0x59b3?0x2001:0x2002,c.a)) return false;
   c.pc+=2; n=4; break;
  case 0x59b8:
   if(!lub_r(b,0x2003,&lo) || !lub_r(b,0x2004,&hi) ||
      !theron_v1_startup_low_us_4ba7_bitmap_target((uint16_t)(lo|((unsigned)hi<<8)))) return false;
   c.pc=(uint16_t)(lo|((unsigned)hi<<8)); n=7; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}

/* $48AE maps MPR5, then enters the shared bitmap with $4BFD
 * retained above the sprite helper's saved X. */
static inline bool theron_v1_startup_low_us_4ba7_bitmap_wrapper_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) ||
    !theron_v1_startup_low_us_4ba7_bitmap_frame(b) ||
    !lus_c12c_bytes(b,0x48ae,(const uint8_t[]){0xa9,8,0x20,1,0x45,0x4c,0xa3,0xb9},8) ||
    !lus_c12c_bytes(b,0x4501,(const uint8_t[]){8,0x48,0x18,0x65,0,0x53,0x20,
       0x68,0x28,0x60},10)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 if(c.pc==0x48ae || c.pc==0x48b0 || c.pc==0x48b3) {
  if(c.sp!=0xe0 || !theron_v1_startup_low_us_4ba7_bitmap_pointer_at(b,0x21e1)) return false;
  if(c.pc==0x48ae) { c.a=8; lub_nz(&c,c.a); c.pc+=2; n=2; }
  else if(c.pc==0x48b0) { if(!lusdt_jsr(b,&c,0x4501)) return false; n=7; }
  else { c.pc=0xb9a3; n=4; }
 } else {
  if(c.pc<0x4501 || c.pc>0x450a || !lub_word(b,0x21df,0x48b2) ||
     !theron_v1_startup_low_us_4ba7_bitmap_pointer_at(b,0x21e1)) return false;
  unsigned off=c.pc-0x4501u;
  if(c.sp!=(off==0?0xdeu:off==1?0xddu:off<=7?0xdcu:off==8?0xddu:0xdeu))
   return false;
  switch(c.pc) {
  case 0x4501: if(!lusdt_push(b,&c,(uint8_t)(c.p|0x10))) return false;
   ++c.pc; n=3; break;
  case 0x4502: if(!lusdt_push(b,&c,c.a)) return false; ++c.pc; n=3; break;
  case 0x4503: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 0x4504: if(!lub_r(b,0x2000,&v)) return false;
   lub_wait_scan_add(&c,v); c.pc+=2; n=4; break;
  case 0x4506: if(!theron_v1_scene_cold_bus_set_mpr(b,5,c.a)) return false;
   c.pc+=2; n=5; break;
  case 0x4508: if(!lusdt_pop(b,&c,&c.a)) return false;
   lub_nz(&c,c.a); ++c.pc; n=4; break;
  case 0x4509: if(!lusdt_pop(b,&c,&c.p)) return false; ++c.pc; n=4; break;
  case 0x450a: if(!lusdt_pop(b,&c,&lo) || !lusdt_pop(b,&c,&hi) ||
    (lo|((unsigned)hi<<8))!=0x48b2) return false;
   c.pc=0x48b3; n=7; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}
/* Resume the sprite helper after each inline bitmap descriptor. */
static inline bool theron_v1_startup_low_us_4ba7_inline_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xe2 ||
    !theron_v1_startup_low_us_4ba7_frame(b) ||
    !lus_c12c_bytes(b,0x4c03,(const uint8_t[]){0x20,0xae,0x48},3) ||
    !lus_c12c_bytes(b,0x4c0b,(const uint8_t[]){0xad,9,0x4c,0x18,0x69,0x70,
       0x8d,0x20,0x4c,0x8d,0x3c,0x4c,0x69,2,0x8d,0x34,0x4c,0x20,0xae,0x48},20) ||
    !lus_c12c_bytes(b,0x4c24,(const uint8_t[]){0xa9,0xd7,0x38,0xed,0x20,0x4c,
       0x8d,0x36,0x4c,0x8d,0x3e,0x4c,0x20,0xae,0x48},15) ||
    !lus_c12c_bytes(b,0x4c38,(const uint8_t[]){0x20,0xae,0x48},3))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,old;
 switch(c.pc) {
 case 0x4c03: case 0x4c1c: case 0x4c30: case 0x4c38:
  if(!lusdt_jsr(b,&c,0x48ae)) return false; n=7; break;
 case 0x4c0b:
  if(!lub_r(b,0x4c09,&c.a)) return false;
  lub_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0x4c0e: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0x4c0f: case 0x4c17:
  lub_wait_scan_add(&c,c.pc==0x4c0f?0x70:2); c.pc+=2; n=2; break;
 case 0x4c11: case 0x4c14: case 0x4c19: case 0x4c2a: case 0x4c2d: {
  uint16_t dst=c.pc==0x4c11?0x4c20:c.pc==0x4c14?0x4c3c:
   c.pc==0x4c19?0x4c34:c.pc==0x4c2a?0x4c36:0x4c3e;
  if(!lub_w(b,dst,c.a)) return false; c.pc+=3; n=5; break;
 }
 case 0x4c24: c.a=0xd7; lub_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0x4c26: c.p|=1u; ++c.pc; n=2; break;
 case 0x4c27: {
  if(!lub_r(b,0x4c20,&v)) return false;
  old=c.a; unsigned sub=(unsigned)v+((c.p&1u)?0u:1u);
  c.a=(uint8_t)(old-sub);
  c.p=(uint8_t)((c.p&~0x41u)|(old>=sub?1u:0u)|
    (((old^v)&(old^c.a)&0x80u)?0x40u:0u));
  lub_nz(&c,c.a); c.pc+=3; n=5; break;
 }
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
