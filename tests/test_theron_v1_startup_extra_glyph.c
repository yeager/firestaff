#include "theron_v1_startup_extra_glyph.h"
#include "theron_v1_native_collision_glyph_address.h"
#include "theron_v1_startup_us_extra_tail.h"
#include "theron_v1_scene_media_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if(!(x)) {fprintf(stderr,"FAIL line %d pc=%04x sp=%02x: %s\n",__LINE__,a.pc,a.sp,#x); goto done;} } while(0)
static uint8_t rd(TheronV1SceneColdMappedBus *b,uint16_t p)
{ uint8_t v=0; if(!theron_v1_scene_cold_bus_read(b,p,&v)) abort(); return v; }
static void wr(TheronV1SceneColdMappedBus *b,uint16_t p,uint8_t v)
{ if(!theron_v1_scene_cold_bus_write(b,p,v)) abort(); }
static uint8_t fetch(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{ return rd(b,c->pc++); }
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&0x7d)|(v&0x80)|(v?0:2)); }
/* Independent instruction fetch/decode oracle, not the production PC table. */
static unsigned oracle(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{
 uint8_t op=fetch(b,c),v,lo,hi; uint16_t p;
 switch(op) {
 case 0xc6: case 0xe6: {
  v=fetch(b,c); uint16_t a=(uint16_t)(0x2000u|v);
  uint8_t q=(uint8_t)(rd(b,a)+(op==0xe6?1:-1)); wr(b,a,q); nz(c,q); return 6;
 }
 case 0xad: case 0x8d: {
  lo=fetch(b,c);hi=fetch(b,c);uint16_t a=(uint16_t)(lo|((unsigned)hi<<8));
  if(op==0xad) {c->a=rd(b,a);nz(c,c->a);} else wr(b,a,c->a);
  return 5;
 }
 case 0xa5: v=fetch(b,c);c->a=rd(b,0x2000u|v);nz(c,c->a);return 4;
 case 0x18: c->p&=(uint8_t)~1u;return 2;
 case 0x65: case 0xe9: {
  v=fetch(b,c); if(op==0x65) v=rd(b,0x2000u|v);
  uint8_t old=c->a,add=op==0x65?v:(uint8_t)~v;
  unsigned sum=(unsigned)old+add+(c->p&1u); c->a=sum;
  c->p=(c->p&~0x41u)|(sum>255u?1u:0u)|((~(old^add)&(old^c->a)&128)?64u:0u);
  nz(c,c->a);return op==0x65?4:2;
 }
 case 0x90: case 0x80:
  v=fetch(b,c);if(op==0x80 || !(c->p&1u)) {
   c->pc=(uint16_t)(c->pc+(int8_t)v);return 4;
  } return 2;
 case 0x48: wr(b,0x2100u|c->sp--,c->a);return 3;
 case 0x68: c->a=rd(b,0x2100u|++c->sp);nz(c,c->a);return 4;
 case 0x7a: c->y=rd(b,0x2100u|++c->sp);nz(c,c->y);return 4;
 case 0x44: v=fetch(b,c); p=c->pc-1; wr(b,0x2100u|c->sp--,p>>8);
  wr(b,0x2100u|c->sp--,p); c->pc=(uint16_t)(c->pc+(int8_t)v); return 8;
 case 0xa9: c->a=fetch(b,c);nz(c,c->a);return 2;
 case 0xa0: c->y=fetch(b,c); nz(c,c->y); return 2;
 case 0xb1: v=fetch(b,c); lo=rd(b,0x2000u|v); hi=rd(b,0x2000u|(uint8_t)(v+1));
  c->a=rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c->y)); nz(c,c->a); return 7;
 case 0x85: v=fetch(b,c); wr(b,0x2000u|v,c->a); return 4;
 case 0xc8: ++c->y; nz(c,c->y); return 2;
 case 0xc2: c->y=0; return 2;
 case 0x82: c->x=0; return 2;
 case 0xc9: v=fetch(b,c); c->p=(c->p&~1u)|(c->a>=v); nz(c,(uint8_t)(c->a-v)); return 2;
 case 0x29: c->a&=fetch(b,c); nz(c,c->a); return 2;
 case 0xaa: c->x=c->a; nz(c,c->x); return 2;
 case 0xf0: case 0xd0: case 0x10:
  v=fetch(b,c);
  if((op==0xf0 && (c->p&2)) || (op==0xd0 && !(c->p&2)) ||
     (op==0x10 && !(c->p&0x80))) {c->pc=(uint16_t)(c->pc+(int8_t)v); return 4;}
  return 2;
 case 0x5a: wr(b,0x2100u|c->sp--,c->y); return 3;
 case 0x9c: lo=fetch(b,c); hi=fetch(b,c); wr(b,lo|((unsigned)hi<<8),0); return 5;
 case 0x8c: lo=fetch(b,c); hi=fetch(b,c); wr(b,lo|((unsigned)hi<<8),c->y); return 5;
 case 0x20: lo=fetch(b,c); hi=fetch(b,c); p=c->pc-1;
  wr(b,0x2100u|c->sp--,p>>8); wr(b,0x2100u|c->sp--,p);
  c->pc=lo|((unsigned)hi<<8); return 7;
 case 0x60: lo=rd(b,0x2100u|++c->sp); hi=rd(b,0x2100u|++c->sp);
  c->pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); return 7;
 default: fprintf(stderr,"unexpected opcode %02x\n",op); abort();
 }
}
static void word(uint8_t *ram,unsigned a,unsigned v)
{ ram[a&8191]=v; ram[(a+1)&8191]=v>>8; }
static bool run(const char *path,const char *md5,bool jp)
{
 bool ok=false; TheronV1ColdCpu a={0},z={0}; FILE *f=fopen(path,"rb");
 uint8_t *raw=NULL,*ar=NULL,*br=NULL,*ac=NULL,*bc=NULL,ab[2048]={0},bb[2048]={0};
 CHECK(f && !fseek(f,0,SEEK_END)); long n=ftell(f);
 CHECK(n>0 && !fseek(f,0,SEEK_SET)); raw=malloc(n);
 ar=calloc(1,8192); br=calloc(1,8192); ac=calloc(1,262144); bc=calloc(1,262144);
 CHECK(raw && ar && br && ac && bc && fread(raw,1,n,f)==(size_t)n);
 fclose(f); f=NULL; CHECK(theron_v1_track02_raw_bytes_match_md5(raw,n,md5));
 size_t base=jp?0x81800:0x82000;
 for(unsigned i=0;i<262144;i++) {
  size_t o=base+i,q=o/2048*2352+16+o%2048; CHECK(q<(size_t)n); ac[i]=raw[q];
 }
 uint8_t mpr[]={0xff,0xf8,0x68,0x6b,0x69,0x71,0x6b,0};
 for(unsigned sample=0;sample<16;sample++) {
  memset(ar,0,8192); memcpy(bc,ac,262144);
  word(ar,0x1e8,jp?0x4577:0x457d); word(ar,0x1ea,jp?0xc819:0xc827);
  word(ar,0x1ec,jp?0x4577:0x457d); word(ar,0x1ee,jp?0x4621:0x4627);
  ar[0x1f0]=0x6a; word(ar,0x1f1,jp?0xce0b:0xce1e);
  word(ar,0x1f3,jp?0x4577:0x457d); word(ar,0x1f5,jp?0xcca9:0xccbc);
  word(ar,0x1f7,jp?0x4577:0x457d); word(ar,0x1f9,jp?0x4621:0x4627);
  ar[0x1fb]=0x69; word(ar,0x1fc,jp?0x4204:0x4207); word(ar,0x1fe,0x403f);
  ar[0x1e6]=6; ar[0x29]=0xff; ar[0xbb]=(uint8_t)(sample*19);
  ar[0x957+(jp?0:1)+(uint8_t)(sample*7)]=(sample&1)?0x42:0;
  ar[0xcfb+(jp?0:1)+(uint8_t)(sample*7)]=0x12;
  memcpy(br,ar,8192);
  TheronV1SceneColdBusStorage as={ar,8192,ac,262144,ab,2048,NULL,0,NULL,NULL,NULL};
  TheronV1SceneColdBusStorage bs={br,8192,bc,262144,bb,2048,NULL,0,NULL,NULL,NULL};
  TheronV1SceneColdMappedBus x={0},y={0};
  CHECK(theron_v1_scene_cold_bus_bind(&x,&as,mpr,false));
  CHECK(theron_v1_scene_cold_bus_bind(&y,&bs,mpr,false));
  for(unsigned mode=0;mode<2;mode++) {
   if(!jp) {
    for(unsigned call=0;call<2;call++) {
     memset(ar,0,8192); memcpy(bc,ac,262144);
     uint8_t sp=mode?0xdd:0xdf;
     const uint8_t frame[]={0x7d,0x45,0x1e,0xc8,0x7d,0x45,0x27,0x46,0x6a,0x1e,0xce,
      0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,7,0x42,0x3f,0x40};
     memcpy(ar+0x1e8,frame,sizeof frame); ar[0x36]=0x50;
     if(mode) {ar[0x1e6]=6; ar[0x1ea]=0x27;}
     word(ar,0x100u|(uint8_t)(sp+1u),0x5e7a);
     ar[0x100u|sp]=0x53; word(ar,1,mode?0xc855:0xc77b); word(ar,3,0x5e63);
     memcpy(br,ar,8192);
     a=(TheronV1ColdCpu){.pc=call?0xa33c:0xa328,.sp=sp,.a=0x31,.x=0x42,.y=0x53,.p=0x03}; z=a;
     unsigned cycles=0;
     for(unsigned k=0;k<2;k++) {
      CHECK(gr_extra_glyph_step(&x,&a,&cycles,false,sp));
      unsigned expected=oracle(&y,&z);
      CHECK(cycles==expected && a.pc==z.pc && a.sp==z.sp && a.p==z.p &&
        a.a==z.a && a.x==z.x && a.y==z.y && !memcmp(ar,br,8192));
     }
     CHECK(a.pc==0xa291 && collision_glyph_address_frame(&x,false,(uint8_t)(sp-3u)));
     unsigned at=0x100u|(uint8_t)(sp-2u);
     ar[at]^=1; CHECK(!theron_v1_collision_glyph_address_step(&x,&a,&cycles,false,(uint8_t)(sp-3u))); ar[at]^=1;
     unsigned ix=9u*8192u+((call?0xa33cu:0xa328u)&8191u);
     ac[ix]^=1; CHECK(!theron_v1_collision_glyph_address_step(&x,&a,&cycles,false,(uint8_t)(sp-3u))); ac[ix]^=1;
     CHECK(theron_v1_collision_glyph_address_step(&x,&a,&cycles,false,(uint8_t)(sp-3u)));
     unsigned expected=oracle(&y,&z);
     CHECK(cycles==expected && a.pc==z.pc && a.sp==z.sp && a.p==z.p && !memcmp(ar,br,8192));
     CHECK(collision_glyph_mapper_frame(&x,false,(uint8_t)(sp-3u)));
     CHECK(theron_v1_collision_glyph_mapper_step(&x,&a,&cycles,false,(uint8_t)(sp-3u)));
     expected=oracle(&y,&z);
     CHECK(cycles==expected && a.pc==z.pc && a.sp==z.sp && a.p==z.p &&
       a.a==z.a && a.x==z.x && a.y==z.y && !memcmp(ar,br,8192));
     /* Model only the architectural return from the mapper, then compare
      * actual glyph RTS and direct caller BRA against original instructions. */
     a.pc=z.pc=0xa2fd; a.sp=z.sp=(uint8_t)(sp-3u);
     CHECK(theron_v1_collision_glyph_address_step(&x,&a,&cycles,false,(uint8_t)(sp-3u)));
     expected=oracle(&y,&z);
     CHECK(cycles==expected && a.pc==z.pc && a.sp==z.sp && a.p==z.p);
     CHECK(gr_us_direct_glyph_return_step(&x,&a,&cycles,sp));
     expected=oracle(&y,&z);
     CHECK(cycles==expected && a.pc==z.pc && a.sp==z.sp && a.p==z.p &&
       a.a==z.a && a.x==z.x && a.y==z.y && a.pc==0xa334 &&
       !memcmp(ar,br,8192) && !memcmp(ac,bc,262144));
    }
   }
   if(!jp) {
    /* Real $A332 BSR after the first glyph returns. The saved Y is
     * live above its return. Exercise both wrapper frames and carries. */
    memset(ar,0,8192); memcpy(bc,ac,262144);
    uint8_t sp=mode?0xdd:0xdf;
    const uint8_t frame[]={0x7d,0x45,0x1e,0xc8,0x7d,0x45,0x27,0x46,0x6a,0x1e,0xce,
     0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,7,0x42,0x3f,0x40};
    memcpy(ar+0x1e8,frame,sizeof frame); ar[0x36]=0x50;
    if(mode) {ar[0x1e6]=6;ar[0x1ea]=0x27;}
    word(ar,0x100u|(uint8_t)(sp+1u),0x5e7a);
    word(ar,0x100u|(uint8_t)(sp-2u),0xa331);
    ar[0x100u|sp]=(uint8_t)(sample*7u);
    ar[1]=mode?0x55:0x7b;ar[2]=mode?0xc8:0xc7;ar[3]=0x63;ar[4]=0x5e;
    ar[0x9d]=(uint8_t[]){0,7,8,15,16,31,127,255}[sample%8u];
    ar[0xa4]=(uint8_t[]){0,1,7,8,15,16,127,255}[(sample/2u)%8u];
    ar[0x873]=(uint8_t)(sample*19u); ar[0x9f]=(uint8_t)sample;
    ar[0x93]=(uint8_t)(sample*37u);ar[0x94]=(uint8_t)(sample*17u);
    memcpy(br,ar,8192);
    a=(TheronV1ColdCpu){.pc=0xa332,.sp=(uint8_t)(sp-1u),.a=sample*7u,
      .x=sample*3u,.y=sample*5u,.p=sample&0xc7u};z=a;
    unsigned cycles=0;
    ar[0x100u|(uint8_t)(sp+1u)]^=1;
    CHECK(!gr_us_extra_tail_step(&x,&a,&cycles,sp));
    ar[0x100u|(uint8_t)(sp+1u)]^=1;
    unsigned ix=9u*8192u+(0xa342u&8191u);ac[ix]^=1;
    CHECK(!gr_us_extra_tail_step(&x,&a,&cycles,sp));ac[ix]^=1;
    unsigned steps=0;
    while(a.pc!=0xa31cu) {
     CHECK(++steps<1000u);
     CHECK(gr_us_extra_tail_step(&x,&a,&cycles,sp));
     unsigned expected=oracle(&y,&z);
     CHECK(cycles==expected && a.pc==z.pc && a.sp==z.sp && a.p==z.p &&
       a.a==z.a && a.x==z.x && a.y==z.y && !memcmp(ar,br,8192) &&
       !memcmp(ac,bc,262144));
    }
    CHECK(a.sp==sp && a.y==(uint8_t)(sample*7u+1u));
   }
   memset(ar,0,8192); memcpy(bc,ac,262144);
   uint8_t sp=mode?0xdd:0xdf;
   word(ar,0x100u+(uint8_t)(sp+1u),(jp?0x5e3a:0x5e60)+26);
   word(ar,1,0x2800); ar[0x800+(sample%6)]=0; ar[0x801+(sample%6)]=0x29;
   if(!jp) { ar[0x803]=0; ar[0x804]=0x29; }
   word(ar,0x99,0x2900);
   ar[0x900]=(uint8_t[]){0,10,13,0x80,0x41,0x22,0xff,1}[sample%8];
   ar[0x901]=0x53;
   memcpy(br,ar,8192);
   a=(TheronV1ColdCpu){.pc=jp?0xa48c:0xa319,.sp=sp,
     .a=(uint8_t)(sample*37),.x=(uint8_t)sample,.y=(uint8_t)(sample%6),
     .p=(uint8_t)(sample&0x43)}; z=a;
   unsigned cycles;
   ar[(uint8_t)(sp+1u)|0x100u]^=1;
   CHECK(!gr_extra_glyph_step(&x,&a,&cycles,jp,sp));
   ar[(uint8_t)(sp+1u)|0x100u]^=1;
   unsigned idx=9*8192+((jp?0xa48c:0xa319)&8191);
   ac[idx]^=1; CHECK(!gr_extra_glyph_step(&x,&a,&cycles,jp,sp)); ac[idx]^=1;
   unsigned i;
   for(i=0;i<60;i++) {
    if(a.pc==(jp?0x5e55:0x5e7b) || a.pc==0xa120 || a.pc==0xa415 ||
       a.pc==0xa110 || a.pc==0xa291) break;
    CHECK(gr_extra_glyph_step(&x,&a,&cycles,jp,sp));
    unsigned expected=oracle(&y,&z);
    CHECK(cycles==expected && a.pc==z.pc && a.sp==z.sp && a.p==z.p &&
      a.a==z.a && a.x==z.x && a.y==z.y && !memcmp(ar,br,8192) && !memcmp(ac,bc,262144));
   }
   CHECK(i<60);
  }
 }
 ok=true;
done:
 if(f) fclose(f);
 free(raw); free(ar); free(br); free(ac); free(bc); return ok;
}
int main(void)
{
 const char *j=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*u=getenv("FIRESTAFF_THERON_TRACK02_RAW");
 if(!j||!u) return 77;
 return !(run(j,THERON_TRACK02_MD5_JP_BIN,true)&&run(u,THERON_TRACK02_MD5_US_BIN,false));
}
