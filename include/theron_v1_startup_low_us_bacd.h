#ifndef THERON_V1_STARTUP_LOW_US_BACD_H
#define THERON_V1_STARTUP_LOW_US_BACD_H
#include "theron_v1_startup_low_us_scene_bitmap.h"
#include "theron_v1_native_scene_main_gate.h"

/* The second $4B31 BSR retains $4B32 under the $BACD descriptor call. */
static inline bool theron_v1_startup_low_us_bacd_frame(TheronV1SceneColdMappedBus *b)
{
 return theron_v1_startup_low_us_4b2f_frame(b) &&
  b->mpr[6]==0x69 && lub_word(b,0x21e3,0x4b32) &&
  lus_c12c_bytes(b,0x4b31,(const uint8_t[]){0x44,0x5e},2) &&
  lus_c12c_bytes(b,0x4b91,(const uint8_t[]){0xa9,8,0x20,1,0x45,0xa9,2,0x20,0xcd,0xba},10) &&
  lus_c12c_bytes(b,0xbacd,(const uint8_t[]){0x73,0xa7,0x20,9,0x2f,0x15,0,0x85,0xb7,0x20,0x83,0x59},12);
}
static inline bool theron_v1_startup_low_us_bacd_tii(TheronV1NativeLoadedTia *t,
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 if(!t || t->active || (ratio!=3 && ratio!=12) || !c || c->pc!=0xbacd ||
    c->sp!=0xe0 || !theron_v1_startup_low_us_bacd_frame(b) ||
    !lub_word(b,0x21e1,0x4b9a)) return false;
 *t=(TheronV1NativeLoadedTia){.src=0x20a7,.dst=0x2f09,.mode=3,
  .len=21,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
static inline bool theron_v1_startup_low_us_bacd_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || !theron_v1_startup_low_us_bacd_frame(b))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi,v;
 switch(c.pc) {
 case 0x4b91: if(c.sp!=0xe2) return false;
  c.a=8; lub_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0x4b93: if(c.sp!=0xe2 || !lusdt_jsr(b,&c,0x4501)) return false; n=7; break;
 case 0x4501:
  if(c.sp!=0xe0 || !lub_word(b,0x21e1,0x4b95) ||
     !lusdt_push(b,&c,(uint8_t)(c.p|0x10))) return false;
  ++c.pc; n=3; break;
 case 0x4502: if(c.sp!=0xdf || !lusdt_push(b,&c,c.a)) return false;
  ++c.pc; n=3; break;
 case 0x4503: if(c.sp!=0xde) return false;
  c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0x4504: {
  if(c.sp!=0xde || !lub_r(b,0x2000,&v)) return false;
  uint8_t old=c.a; lub_wait_scan_add(&c,v); (void)old; c.pc+=2; n=4; break;
 }
 case 0x4506: if(c.sp!=0xde || !theron_v1_scene_cold_bus_set_mpr(b,5,c.a)) return false;
  c.pc+=2; n=5; break;
 case 0x4508: if(c.sp!=0xde || !lusdt_pop(b,&c,&c.a)) return false;
  lub_nz(&c,c.a); ++c.pc; n=4; break;
 case 0x4509: if(c.sp!=0xdf || !lusdt_pop(b,&c,&c.p)) return false;
  ++c.pc; n=4; break;
 case 0x450a:
  if(c.sp!=0xe0 || !lub_word(b,0x21e1,0x4b95) ||
     !lusdt_pop(b,&c,&lo) || !lusdt_pop(b,&c,&hi)) return false;
  c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
 case 0x4b96: if(c.sp!=0xe2) return false;
  c.a=2; lub_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0x4b98: if(c.sp!=0xe2 || !lusdt_jsr(b,&c,0xbacd)) return false; n=7; break;
 case 0xbad4: if(c.sp!=0xe0 || !lub_word(b,0x21e1,0x4b9a) ||
    !lub_w(b,0x20b7,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xbad6: if(c.sp!=0xe0 || !lub_word(b,0x21e1,0x4b9a) ||
    !lusdt_jsr(b,&c,0x5983)) return false;
  n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
static inline bool theron_v1_startup_low_us_bacd_helper(TheronV1SceneColdMappedBus *b,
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
 if(cpu->sp!=sp || (off<=14 && !lub_word(b,0x21df,0xbad8)) ||
    (off<=20 && !lub_word(b,0x21e1,0x4b9a)) ||
    (off>=10 && (!lub_eq(b,0x2003,0xd9) || !lub_eq(b,0x2004,0xba))) ||
    (off>=22 && (!lub_eq(b,0x2001,0x9a) || !lub_eq(b,0x2002,0x4b))))
  return false;
 if(!theron_v1_startup_low_us_bacd_frame(b)) return false;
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
     (lo|((unsigned)hi<<8))!=0xbad9) return false;
  c.pc=0xbad9; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* $BAD9 reads the second descriptor through the inline pointer. */
static inline bool theron_v1_startup_low_us_bacd_descriptor_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0xa0,1,0xb1,1,0xc8,0xc9,0xff,0xf0,0x55,
  0x85,0xb1,0xb1,1,0xc8,0x85,0xaf,0xb1,1,0xc8,0x85,0xb0,
  0xb1,1,0xc8,0x85,0xae,0x5a,0x20,0x46,0xb9};
 if(!cpu || !cycles || (cpu->p&0x28u) ||
    !theron_v1_startup_low_us_bacd_frame(b) ||
    !lub_word(b,0x2001,0x4b9a) || !lub_word(b,0x2003,0xbad9) ||
    !lus_c12c_bytes(b,0xbad9,code,sizeof code)) return false;
 TheronV1ColdCpu c=*cpu; unsigned off=(uint16_t)(c.pc-0xbad9u),n;
 if(c.sp!=(off==27?0xdf:0xe0)) return false;
 uint8_t lo,hi;
 switch(off) {
 case 0: c.y=1; lub_nz(&c,c.y); c.pc+=2; n=2; break;
 case 2: case 11: case 16: case 21:
  if(!lub_r(b,0x2001,&lo) || !lub_r(b,0x2002,&hi) ||
     !lub_r(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
  lub_nz(&c,c.a); c.pc+=2; n=7; break;
 case 4: case 13: case 18: case 23: ++c.y; lub_nz(&c,c.y); ++c.pc; n=2; break;
 case 5:
  c.p=(uint8_t)((c.p&~1u)|(c.a==0xff?1u:0u));
  lub_nz(&c,(uint8_t)(c.a-0xffu)); c.pc+=2; n=2; break;
 case 7: if(c.p&2u) { c.pc=0xbb37; n=4; } else { c.pc+=2; n=2; } break;
 case 9: case 14: case 19: case 24:
  if(!lub_w(b,(uint16_t)(0x2000u|code[off+1]),c.a)) return false;
  c.pc+=2; n=4; break;
 case 26: if(!lusdt_push(b,&c,c.y)) return false; ++c.pc; n=3; break;
 case 27: if(!lusdt_jsr(b,&c,0xb946)) return false; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* The descriptor calls $B946 with saved Y and raw $BAF6. */
static inline bool theron_v1_startup_low_us_bacd_rectangle_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) ||
    !theron_v1_startup_low_us_bacd_frame(b) ||
    !lub_word(b,0x2001,0x4b9a) || !lub_word(b,0x2003,0xbad9) ||
    cpu->pc<0xb946 || cpu->pc>0xb961 || cpu->sp!=0xdd ||
    !lub_word(b,0x21de,0xbaf6)) return false;
 uint32_t hash=UINT32_C(2166136261); uint8_t v,lo,hi;
 for(unsigned i=0;i<28;i++) {
  if(!lub_r(b,(uint16_t)(0xb946u+i),&v)) return false;
  hash=(hash^v)*UINT32_C(16777619);
 }
 if(hash!=UINT32_C(0x19692f67) || !lub_eq(b,0xb9c9,0x44) ||
    !lub_eq(b,0xb9ca,0x97)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
  switch((unsigned)(c.pc-0xb946u)) {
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
  if(!lub_r(b,0x21de,&lo) || !lub_r(b,0x21df,&hi) ||
     (lo|((unsigned)hi<<8))!=0xbaf6u) return false;
  c.sp=0xdf; c.pc=0xbaf7; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}


static inline bool theron_v1_startup_low_us_bacd_scan_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) ||
    !theron_v1_startup_low_us_bacd_frame(b) ||
    !lub_word(b,0x2001,0x4b9a) || !lub_word(b,0x2003,0xbad9) ||
    !lub_wait_scan_hash(b,0xb962,65,UINT32_C(0x0ffbcdd7)) ||
    !lub_wait_scan_hash(b,0xb92c,14,UINT32_C(0x1bbe7832))) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
 bool child=c.pc>=0xb92c && c.pc<=0xb945;
 bool direct=(c.sp==0xdb || (child && c.sp==0xd9)) && lub_word(b,0x21dc,0xbb4a);
 bool nested=(c.sp==0xdb || (child && c.sp==0xd9)) && lub_word(b,0x21dc,0xbbe8);
 bool vertical=child && c.sp==0xdb && lub_word(b,0x21dc,0xbbfd) &&
     (lub_word(b,0x21de,0xbb24) || lub_word(b,0x21de,0xbb33));
 bool horizontal=child && c.sp==0xdb && lub_word(b,0x21dc,0xbb64) &&
     (lub_word(b,0x21de,0xbb08) || lub_word(b,0x21de,0xbb16));
 if(!direct && !nested && !vertical && !horizontal) return false;
 if(child && !vertical && !horizontal && !(lub_wait_scan_raw(b,c.sp,0xb977) ||
                lub_wait_scan_raw(b,c.sp,0xb98b))) return false;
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
  if(lub_wait_scan_raw(b,c.sp,0xbb4a)) c.pc=0xbb4b;
  else if(lub_wait_scan_raw(b,c.sp,0xbbe8)) c.pc=0xbbe9;
  else return false;
  c.sp+=2; n=7; break;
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
  uint16_t ret=c.pc==0xb939?0xb977:0xb98b;
  if(!lub_wait_scan_raw(b,c.sp,ret)) {
   if(c.pc==0xb945 && lub_wait_scan_raw(b,c.sp,0xbb64)) ret=0xbb64;
   else if(c.pc==0xb939 && lub_wait_scan_raw(b,c.sp,0xbbfd)) ret=0xbbfd;
   else return false;
  }
  c.pc=(uint16_t)(ret+1u); c.sp+=2; n=7; break;
 }
 default: return false;
 }

 *cpu=c; *cycles=n; return true;
}

static inline bool theron_v1_startup_low_us_bacd_scan_tii(TheronV1NativeLoadedTia *t,
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 if(!t || t->active || (ratio!=3 && ratio!=12) || !c ||
    !theron_v1_startup_low_us_bacd_frame(b) ||
    !lub_word(b,0x2001,0x4b9a) || !lub_word(b,0x2003,0xbad9) ||
    !((c->sp==0xdb && lub_word(b,0x21dc,0xbb4a)) ||
      (c->sp==0xdb && lub_word(b,0x21dc,0xbbe8))) ||
    (c->pc!=0xb97b && c->pc!=0xb98f) ||
    !lub_wait_scan_hash(b,0xb962,65,UINT32_C(0x0ffbcdd7))) return false;
 *t=(TheronV1NativeLoadedTia){.src=c->pc==0xb97b?0x20aa:0x20b4,
  .dst=c->pc==0xb97b?0x20b4:0x20aa,.mode=3,.len=2,.ratio=ratio,
  .left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}

static inline bool theron_v1_startup_low_us_bacd_baf7_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0xa5,0xaf,0xc5,0xb1,0xf0,0x1a,0x38,
  0xe5,0xb1,0x1a,0x85,0xad,0xa6,0xb1,0xa4,0xb0,0x44,0x39};
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xdf ||
     !theron_v1_startup_low_us_bacd_frame(b) ||
     !lub_word(b,0x2001,0x4b9a) || !lub_word(b,0x2003,0xbad9)) return false;
 for(unsigned i=0;i<sizeof code;i++)
  if(!lub_eq(b,(uint16_t)(0xbaf7u+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v;
 switch(c.pc-0xbaf7u) {
 case 0: if(!lub_r(b,0x20af,&c.a)) return false; lub_nz(&c,c.a); c.pc+=2; n=4; break;
 case 2: if(!lub_r(b,0x20b1,&v)) return false;
  c.p=(uint8_t)((c.p&~1u)|(c.a>=v?1u:0u)); lub_nz(&c,(uint8_t)(c.a-v));
  c.pc+=2; n=4; break;
 case 4: if(c.p&2u) {c.pc=0xbb17; n=4;} else {c.pc+=2; n=2;} break;
 case 6: c.p|=1u; ++c.pc; n=2; break;
 case 7: {
  if(!lub_r(b,0x20b1,&v)) return false;
  unsigned sum=c.a+(uint8_t)~v+(c.p&1u); uint8_t r=(uint8_t)sum;
  c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    (((c.a^v)&(c.a^r)&0x80u)?0x40u:0u));
  c.a=r; lub_nz(&c,r); c.pc+=2; n=4; break;
 }
 case 9: ++c.a; lub_nz(&c,c.a); ++c.pc; n=2; break;
 case 10: if(!lub_w(b,0x20ad,c.a)) return false; c.pc+=2; n=4; break;
 case 12: if(!lub_r(b,0x20b1,&c.x)) return false; lub_nz(&c,c.x); c.pc+=2; n=4; break;
 case 14: if(!lub_r(b,0x20b0,&c.y)) return false; lub_nz(&c,c.y); c.pc+=2; n=4; break;
 case 16: if(!lusdt_push(b,&c,0xbb) || !lusdt_push(b,&c,0x08)) return false;
  c.pc=0xbb42; n=8; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

static inline bool theron_v1_startup_low_us_bacd_bb09_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0xa5,0xae,0xc5,0xb0,0xf0,0x25,0xa5,0xad,
  0xa6,0xb1,0xa4,0xae,0x44,0x2b,0xa5,0xae,0x38,0xe5,0xb0,0x85,0xac,
  0xa6,0xb1,0xa4,0xb0,0x20,0xe0,0xbb,0xa5,0xaf,0xc5,0xb1,0xf0,9,
  0xa5,0xac,0xa6,0xaf,0xa4,0xb0,0x20,0xe0,0xbb,0x7a,0x80,0xa4};
 if(!cpu || !cycles || (cpu->p&0x28u) ||
     !theron_v1_startup_low_us_bacd_frame(b) ||
     !lub_word(b,0x2001,0x4b9a) || !lub_word(b,0x2003,0xbad9) ||
     cpu->sp!=(cpu->pc==0xbb35?0xe0:0xdf)) return false;
 for(unsigned i=0;i<sizeof code;i++) if(!lub_eq(b,(uint16_t)(0xbb09u+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo;
 switch(c.pc) {
 case 0xbb09: case 0xbb0f: case 0xbb17: case 0xbb25: case 0xbb2b:
  if(!lub_r(b,(uint16_t)(0x2000u|code[c.pc-0xbb09u+1u]),&c.a)) return false;
  lub_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xbb0b: case 0xbb27:
  if(!lub_r(b,(uint16_t)(0x2000u|code[c.pc-0xbb09u+1u]),&v)) return false;
  c.p=(uint8_t)((c.p&~1u)|(c.a>=v?1u:0u)); lub_nz(&c,(uint8_t)(c.a-v));
  c.pc+=2; n=4; break;
 case 0xbb0d: case 0xbb29:
  if(c.p&2u) { c.pc=0xbb34; n=4; } else { c.pc+=2; n=2; } break;
 case 0xbb11: case 0xbb1e: case 0xbb2d:
  if(!lub_r(b,(uint16_t)(0x2000u|code[c.pc-0xbb09u+1u]),&c.x)) return false;
  lub_nz(&c,c.x); c.pc+=2; n=4; break;
 case 0xbb13: case 0xbb20: case 0xbb2f:
  if(!lub_r(b,(uint16_t)(0x2000u|code[c.pc-0xbb09u+1u]),&c.y)) return false;
  lub_nz(&c,c.y); c.pc+=2; n=4; break;
 case 0xbb15:
  if(!lusdt_push(b,&c,0xbb) || !lusdt_push(b,&c,0x16)) return false;
  c.pc=0xbb42; n=8; break;
 case 0xbb19: c.p|=1u; ++c.pc; n=2; break;
 case 0xbb1a: {
  if(!lub_r(b,0x20b0,&v)) return false;
  uint8_t old=c.a; unsigned sum=(unsigned)old+(uint8_t)~v+(c.p&1u);
  c.a=(uint8_t)sum;
  c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    (((old^v)&(old^c.a)&0x80u)?0x40u:0u));
  lub_nz(&c,c.a); c.pc+=2; n=4; break;
 }
 case 0xbb1c: if(!lub_w(b,0x20ac,c.a)) return false; c.pc+=2; n=4; break;
 case 0xbb22: case 0xbb31: {
  uint16_t ret=(uint16_t)(c.pc+2u);
  if(!lusdt_push(b,&c,(uint8_t)(ret>>8)) || !lusdt_push(b,&c,(uint8_t)ret)) return false;
  c.pc=0xbbe0; n=7; break;
 }
 case 0xbb34: if(!lusdt_pop(b,&c,&lo)) return false;
  c.y=lo; lub_nz(&c,c.y); ++c.pc; n=4; break;
 case 0xbb35: c.pc=0xbadb; n=4; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

static inline bool theron_v1_startup_low_us_bacd_bb42_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0x86,0xbb,0x84,0xba,0x85,0xb9,0x20,0x62,0xb9};
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xdd ||
     !theron_v1_startup_low_us_bacd_frame(b) ||
     !lub_word(b,0x2001,0x4b9a) || !lub_word(b,0x2003,0xbad9) ||
     !(lub_word(b,0x21de,0xbb08) || lub_word(b,0x21de,0xbb16))) return false;
 for(unsigned i=0;i<sizeof code;i++) if(!lub_eq(b,(uint16_t)(0xbb42u+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0;
 switch(c.pc) {
 case 0xbb42: if(!lub_w(b,0x20bb,c.x)) return false; c.pc+=2; n=4; break;
 case 0xbb44: if(!lub_w(b,0x20ba,c.y)) return false; c.pc+=2; n=4; break;
 case 0xbb46: if(!lub_w(b,0x20b9,c.a)) return false; c.pc+=2; n=4; break;
 case 0xbb48:
  if(!lusdt_push(b,&c,0xbb) || !lusdt_push(b,&c,0x4a)) return false;
  c.pc=0xb962; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

static inline bool theron_v1_startup_low_us_bacd_bbe0_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0x86,0xbb,0x84,0xba,0x85,0xb8,0x20,0x62,0xb9,
  0x44,0x1e,0xa5,0xb8,0x18,0x65,0xba,0x38,0xe9,8,0x90,0x0b,0xf0,9,
  0x85,0xb8,0x64,0xba,0x20,0x2c,0xb9,0x80,0xe9,0x60};
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xdd ||
     !theron_v1_startup_low_us_bacd_frame(b) ||
     !lub_word(b,0x2001,0x4b9a) || !lub_word(b,0x2003,0xbad9) ||
     !(lub_word(b,0x21de,0xbb24) || lub_word(b,0x21de,0xbb33))) return false;
 for(unsigned i=0;i<sizeof code;i++) if(!lub_eq(b,(uint16_t)(0xbbe0u+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 switch(c.pc) {
 case 0xbbe0: case 0xbbe2: case 0xbbe4:
  if(!lub_w(b,(uint16_t)(0x2000u|code[c.pc-0xbbe0u+1u]),
         c.pc==0xbbe0?c.x:c.pc==0xbbe2?c.y:c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xbbe6:
  if(!lusdt_push(b,&c,0xbb) || !lusdt_push(b,&c,0xe8)) return false;
  c.pc=0xb962; n=7; break;
 case 0xbbe9:
  if(!lusdt_push(b,&c,0xbb) || !lusdt_push(b,&c,0xea)) return false;
  c.pc=0xbc09; n=8; break;
 case 0xbbeb: if(!lub_r(b,0x20b8,&c.a)) return false; lub_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xbbed: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0xbbee: if(!lub_r(b,0x20ba,&v)) return false; lub_wait_scan_add(&c,v); c.pc+=2; n=4; break;
 case 0xbbf0: c.p|=1u; ++c.pc; n=2; break;
 case 0xbbf1: {
  uint8_t old=c.a; unsigned sum=(unsigned)old+0xf7u+(c.p&1u); c.a=(uint8_t)sum;
  c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    (((old^8u)&(old^c.a)&0x80u)?0x40u:0u)); lub_nz(&c,c.a);
  c.pc+=2; n=2; break;
 }
 case 0xbbf3: case 0xbbf5: {
  bool take=c.pc==0xbbf3 ? !(c.p&1u) : !!(c.p&2u);
  c.pc=take?0xbc00u:(uint16_t)(c.pc+2u); n=take?4:2; break;
 }
 case 0xbbf7: if(!lub_w(b,0x20b8,c.a)) return false; c.pc+=2; n=4; break;
 case 0xbbf9: if(!lub_w(b,0x20ba,0)) return false; c.pc+=2; n=4; break;
 case 0xbbfb:
  if(!lusdt_push(b,&c,0xbb) || !lusdt_push(b,&c,0xfd)) return false;
  c.pc=0xb92c; n=7; break;
 case 0xbbfe: c.pc=0xbbe9; n=4; break;
 case 0xbc00:
  if(!lusdt_pop(b,&c,&lo) || !lusdt_pop(b,&c,&hi)) return false;
  { unsigned ret=lo|((unsigned)hi<<8);
    if(ret!=0xbb24u && ret!=0xbb33u) return false;
    c.pc=(uint16_t)(ret+1u); }
  n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

static inline bool theron_v1_startup_low_us_bacd_zero_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cycles || !theron_v1_startup_low_us_bacd_frame(b) ||
    !cpu || (cpu->p&0x28u) ||
    !lus_c12c_bytes(b,0x59a5,(const uint8_t[]){0x18,0x65,0x01,0x85,0x03,0x90,0x02,0xe6,0x02,0xa5,0x02,0x85,0x04,0x68,0x85,0x01,0x68,0x85,0x02,0x6c,0x03,0x20},22)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi,v;
 if(c.pc==0xba0f || c.pc==0xba11) {
  if(c.sp!=0xe0 || !lub_word(b,0x2001,0x4b9a)) return false;
  if(c.pc==0xba0f) { c.a=6; lub_nz(&c,c.a); c.pc+=2; n=2; }
  else { c.pc=0x59a5; n=4; }
 } else {
  uint8_t sp=c.pc<=0x59b2?0xe0:c.pc<=0x59b5?0xe1:0xe2;
  if(c.pc<0x59a5 || c.pc>0x59b8 || c.sp!=sp) return false;
  if(c.pc<=0x59b2 && !lub_word(b,0x2001,0x4b9a)) return false;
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
      (lo|((unsigned)hi<<8))!=0x4ba0) return false;
   c.pc=0x4ba0; n=7; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}

/* The $FF descriptor terminator copies the working buffer back before
 * the inline helper restores the saved caller pointer. */
static inline bool theron_v1_startup_low_us_bacd_end_frame(
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 return c && !(c->p&0x28u) && c->sp==0xe0 &&
  theron_v1_startup_low_us_bacd_frame(b) &&
  lub_word(b,0x2001,0x4b9a) && lub_word(b,0x2003,0xbad9) &&
  lus_c12c_bytes(b,0xbb37,(const uint8_t[]){0x73,9,0x2f,0xa7,0x20,0x15,0,0x98,0x4c,0xa5,0x59},11);
}
static inline bool theron_v1_startup_low_us_bacd_end_tii(
 TheronV1NativeLoadedTia *t,TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c,unsigned ratio)
{
 if(!t || t->active || (ratio!=3 && ratio!=12) ||
    !theron_v1_startup_low_us_bacd_end_frame(b,c) || c->pc!=0xbb37) return false;
 *t=(TheronV1NativeLoadedTia){.src=0x2f09,.dst=0x20a7,.mode=3,
  .len=21,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
static inline bool theron_v1_startup_low_us_bacd_end_step(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,unsigned *cycles)
{
 if(!cycles || !theron_v1_startup_low_us_bacd_end_frame(b,c)) return false;
 if(c->pc==0xbb3e) { c->a=c->y; lub_nz(c,c->a); ++c->pc; *cycles=2; return true; }
 if(c->pc==0xbb3f) { c->pc=0x59a5; *cycles=4; return true; }
 return false;
}
static inline bool theron_v1_startup_low_us_bacd_return(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,unsigned *cycles)
{
 if(!c || !cycles || c->pc!=0x4ba0 || c->sp!=0xe2 ||
    !theron_v1_startup_low_us_bacd_frame(b) ||
    !lub_eq(b,0x4ba0,0x60) || !lub_word(b,0x21e3,0x4b32)) return false;
 c->sp+=2; c->pc=0x4b33; *cycles=7; return true;
}
/* The vertical writer and its $BA88 helper share the authenticated scene
 * source. The startup caller retains $BBEA and its $BB24/$BB33 return. */
static inline bool theron_v1_startup_low_us_bacd_vertical_frame(
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 if(!c || (c->p&0x28u) || !theron_v1_startup_low_us_bacd_frame(b) ||
    !lub_word(b,0x2001,0x4b9a) || !lub_word(b,0x2003,0xbad9)) return false;
 if(c->pc>=0xbc09 && c->pc<0xbc40)
  return c->sp==0xdb && lub_word(b,0x21dc,0xbbea) &&
   (lub_word(b,0x21de,0xbb24) || lub_word(b,0x21de,0xbb33));
 if(c->pc>=0xba88 && c->pc<0xbacd)
  return c->sp==0xd9 && lub_word(b,0x21da,0xbc2a) &&
   lub_word(b,0x21dc,0xbbea) &&
   (lub_word(b,0x21de,0xbb24) || lub_word(b,0x21de,0xbb33));
 return false;
}
static inline bool theron_v1_startup_low_us_bacd_vertical_step(
 const TheronV1NativeSceneMainSource *source,TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *c,unsigned *cycles)
{
 return source && source->display_pc==0x4225 && cycles &&
  theron_v1_startup_low_us_bacd_vertical_frame(b,c) &&
  theron_v1_native_scene_main_step(source,b,c,cycles)==THERON_NATIVE_MAIN_STEP;
}
static inline bool theron_v1_startup_low_us_bacd_vertical_transfer(
 const TheronV1NativeSceneMainSource *source,TheronV1NativeLoadedTia *t,
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 return source && source->display_pc==0x4225 &&
  theron_v1_startup_low_us_bacd_vertical_frame(b,c) &&
  theron_v1_native_scene_vertical_transfer_begin(source,t,b,c,ratio);
}
#endif
