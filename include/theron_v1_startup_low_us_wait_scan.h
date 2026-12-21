#ifndef THERON_V1_STARTUP_LOW_US_WAIT_SCAN_H
#define THERON_V1_STARTUP_LOW_US_WAIT_SCAN_H
#include "theron_v1_startup_low_us_wait_bitmap_body.h"

static inline bool lub_wait_scan_hash(TheronV1SceneColdMappedBus *b,
    uint16_t start,unsigned len,uint32_t expected)
{
 uint32_t hash=UINT32_C(2166136261); uint8_t v;
 for(unsigned i=0;i<len;i++) {
  if(!lub_r(b,(uint16_t)(start+i),&v)) return false;
  hash=(hash^v)*UINT32_C(16777619);
 }
 return hash==expected;
}
static inline bool lub_wait_scan_frame(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c)
{
 static const uint8_t outer[]={0x27,0x46,0x6a,0x97,0xdb,0x7d,0x45,
  0x6f,0xce,0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,
  0x07,0x42,0x3f,0x40};
 if(!b || !b->bound || !c || (c->p&0x28u) || b->mpr[0]!=0xff ||
    b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 || b->mpr[3]<0x68 ||
    b->mpr[3]>0x87 || b->mpr[5]!=0x70 || b->mpr[6]!=0x69 ||
    b->mpr[7]!=0 || !lub_word(b,0x2001,0x4904)) return false;
 if(!lub_wait_outer_frame(b,outer,sizeof outer)) return false;
 return lub_wait_scan_hash(b,0xb962,65,UINT32_C(0x0ffbcdd7)) &&
        lub_wait_scan_hash(b,0xb92c,14,UINT32_C(0x1bbe7832));
}
static inline bool lub_wait_scan_raw(TheronV1SceneColdMappedBus *b,uint8_t sp,
    uint16_t ret)
{ return lub_word(b,(uint16_t)(0x2100u|(uint8_t)(sp+1u)),ret); }
static inline bool lub_wait_scan_push(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *c,uint8_t v)
{
 if(!lub_w(b,(uint16_t)(0x2100u|c->sp),v)) return false;
 --c->sp; return true;
}
static inline void lub_wait_scan_add(TheronV1ColdCpu *c,uint8_t v)
{
 uint8_t a=c->a; unsigned sum=(unsigned)a+v+(c->p&1u); c->a=(uint8_t)sum;
 c->p=(uint8_t)((c->p&~0x41u)|(sum>255u?1u:0u)|
  ((~(a^v)&(a^c->a)&0x80u)?0x40u:0u)); lub_nz(c,c->a);
}
/* $B962 retains the $B9CA BSR return. Its two arithmetic children
 * reuse $B92C and $B93A with distinct return words. */
static inline bool lub_wait_scan_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cycles || !lub_wait_scan_frame(b,cpu)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 bool child=(c.pc>=0xb92cu && c.pc<=0xb945u);
 if(child) {
  if(c.sp!=0xe2 || !(lub_wait_scan_raw(b,c.sp,0xb977) ||
     lub_wait_scan_raw(b,c.sp,0xb98b)) || !lub_word(b,0x21e5,0xb9ca))
   return false;
 } else if(c.sp!=0xe4 || !lub_word(b,0x21e5,0xb9ca)) return false;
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
 case 0xb939: case 0xb945:
  if(!lub_wait_scan_raw(b,c.sp,c.pc==0xb939?0xb977:0xb98b)) return false;
  c.sp+=2; c.pc=c.pc==0xb939?0xb978:0xb98c; n=7; break;
 default: return false;
 }
 (void)lo; (void)hi;
 *cpu=c; *cycles=n; return true;
}
/* $B9DC calls the pixel writer at $BA24. */
static inline bool lub_wait_pixel_call(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cycles || !lub_wait_scan_frame(b,cpu) || cpu->pc!=0xb9dc ||
    cpu->sp!=0xe6 || !lub_eq(b,0xb9dc,0x44) || !lub_eq(b,0xb9dd,0x46))
  return false;
 TheronV1ColdCpu c=*cpu;
 if(!lub_wait_scan_push(b,&c,0xb9) || !lub_wait_scan_push(b,&c,0xdd)) return false;
 c.pc=0xba24; *cpu=c; *cycles=8; return true;
}
static inline bool lub_wait_resume_tii(TheronV1NativeLoadedTia *t,
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 if(!t || t->active || (ratio!=3 && ratio!=12) || !lub_wait_scan_frame(b,c) ||
    c->pc!=0xb9d5 || c->sp!=0xe6 || !lub_eq(b,0xb9d5,0x73) ||
    !lub_word(b,0xb9d6,0x20aa) || !lub_word(b,0xb9d8,0x20b4) ||
    !lub_word(b,0xb9da,2)) return false;
 *t=(TheronV1NativeLoadedTia){.src=0x20aa,.dst=0x20b4,.mode=3,.len=2,
  .ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
static inline bool lub_wait_scan_tii(TheronV1NativeLoadedTia *t,
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 if(!t || t->active || (ratio!=3 && ratio!=12) || !lub_wait_scan_frame(b,c) ||
    c->sp!=0xe4 || !lub_word(b,0x21e5,0xb9ca) ||
    (c->pc!=0xb97b && c->pc!=0xb98f)) return false;
 *t=(TheronV1NativeLoadedTia){.src=c->pc==0xb97b?0x20aa:0x20b4,
  .dst=c->pc==0xb97b?0x20b4:0x20aa,.mode=3,.len=2,.ratio=ratio,
  .left=17u*ratio,.cpu=*c,.active=true};
 for(unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
 return true;
}
#endif
