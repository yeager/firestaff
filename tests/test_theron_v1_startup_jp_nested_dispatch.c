#include "theron_v1_startup_jp_nested_dispatch.h"
#include "theron_v1_dungeon_handoff.h"
#include "theron_v1_track02.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CK(q) do {if(!(q)) {fprintf(stderr,"line %d pc=%04x sp=%02x: %s\n",__LINE__,a.pc,a.sp,#q); return 1;}}while(0)
static void word(uint8_t *r,unsigned p,unsigned v)
{r[p&8191]=v; r[(p+1)&8191]=v>>8;}
static uint8_t rd(TheronV1SceneColdMappedBus *b,unsigned p)
{uint8_t v;if(!theron_v1_scene_cold_bus_read(b,p,&v)) abort();return v;}
static void wr(TheronV1SceneColdMappedBus *b,unsigned p,uint8_t v)
{if(!theron_v1_scene_cold_bus_write(b,p,v)) abort();}
static uint8_t fetch(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{return rd(b,c->pc++);}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{c->p=(c->p&0x7d)|(v&0x80)|(v?0:2);}
static void cmp(TheronV1ColdCpu *c,uint8_t a,uint8_t v)
{c->p=(c->p&~1u)|(a>=v);nz(c,(uint8_t)(a-v));}
/* Fetch/decode the original instruction at every step. */
static unsigned oracle(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{
 uint8_t op=fetch(b,c),v,lo,hi; int8_t rel;
 switch(op) {
 case 0xe0: cmp(c,c->x,fetch(b,c));return 2;
 case 0xc9: cmp(c,c->a,fetch(b,c));return 2;
 case 0xd0: rel=(int8_t)fetch(b,c);if(!(c->p&2)){c->pc+=rel;return 4;}return 2;
 case 0x0f: v=fetch(b,c);rel=(int8_t)fetch(b,c);
  if(!(rd(b,0x2000u|v)&1)){c->pc+=rel;return 8;}return 6;
 case 0x80: rel=(int8_t)fetch(b,c);c->pc+=rel;return 4;
 case 0xa9: c->a=fetch(b,c);nz(c,c->a);return 2;
 case 0xa2: c->x=fetch(b,c);nz(c,c->x);return 2;
 case 0xa0: c->y=fetch(b,c);nz(c,c->y);return 2;
 case 0x18: c->p&=(uint8_t)~1u;return 2;
 case 0x69: v=fetch(b,c); {
  uint8_t old=c->a;unsigned s=old+v+(c->p&1u);c->a=(uint8_t)s;
  c->p=(c->p&~0x41u)|(s>255?1:0)|((~(old^v)&(old^c->a)&0x80)?0x40:0);
  nz(c,c->a);return 2;}
 case 0x4c: lo=fetch(b,c);hi=fetch(b,c);c->pc=lo|((unsigned)hi<<8);return 4;
 case 0x84: v=fetch(b,c);wr(b,0x2000u|v,c->y);return 4;
 case 0x85: v=fetch(b,c);wr(b,0x2000u|v,c->a);return 4;
 case 0x86: v=fetch(b,c);wr(b,0x2000u|v,c->x);return 4;
 case 0x64: v=fetch(b,c);wr(b,0x2000u|v,0);return 4;
 case 0xe6: v=fetch(b,c);lo=rd(b,0x2000u|v)+1;wr(b,0x2000u|v,lo);nz(c,lo);return 6;
 case 0x78: c->p|=4;return 2;
 default: fprintf(stderr,"unexpected op %02x\n",op);abort();
 }
}
int main(void)
{
 TheronV1ColdCpu a={0},z={0};const char *path=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
 if(!path) return 77;
 FILE *f=fopen(path,"rb");CK(f && !fseek(f,0,SEEK_END));long n=ftell(f);
 CK(n>0 && !fseek(f,0,SEEK_SET));uint8_t *raw=malloc(n),*cd=calloc(1,262144);
 CK(raw && cd && fread(raw,1,n,f)==(size_t)n);fclose(f);
 CK(theron_v1_track02_raw_bytes_match_md5(raw,n,THERON_TRACK02_MD5_JP_BIN));
 for(unsigned i=0;i<262144;i++) {size_t u=0x81800u+i,q=u/2048*2352+16+u%2048;
  CK(q<(size_t)n);cd[i]=raw[q];}
 free(raw);
 uint8_t ar[8192]={0},br[8192]={0},ab[2048]={0},bb[2048]={0};
 uint8_t mpr[]={0xff,0xf8,0x68,0x6b,0x74,0x71,0x6b,0};
 TheronV1SceneColdBusStorage as={ar,8192,cd,262144,ab,2048,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdBusStorage bs={br,8192,cd,262144,bb,2048,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdMappedBus x={0},y={0};
 CK(theron_v1_scene_cold_bus_bind(&x,&as,mpr,false));
 CK(theron_v1_scene_cold_bus_bind(&y,&bs,mpr,false));
 const uint8_t frame[]={0x77,0x45,0x10,0xc8,0x77,0x45,0x21,0x46,0x6a,0x0b,0xce,
  0x77,0x45,0xa9,0xcc,0x77,0x45,0x21,0x46,0x69,4,0x42,0x3f,0x40};
 const uint8_t outer[]={0x77,0x45,0x19,0xc8,0x77,0x45,0x21,0x46,0x6a,0x0b,0xce,
  0x77,0x45,0xa9,0xcc,0x77,0x45,0x21,0x46,0x69,4,0x42,0x3f,0x40};
 for(unsigned mode=0;mode<2;mode++) for(unsigned sample=0;sample<1024;sample++) {
  unsigned sp=mode?0xdd:0xdf;
  memset(ar,0,sizeof ar);memcpy(ar+0x1e8,mode?outer:frame,sizeof frame);
  if(mode) ar[0x1e6]=6;
  word(ar,0x100u+sp+1,0x5e54);ar[0x1e4-(mode?2:0)]=0x69;
  ar[0x1e5-(mode?2:0)]=0x70;word(ar,0x100u+sp-2,0xa4aa);
  ar[0x100u+sp]=0x53;word(ar,1,(mode?0xc847:0xc76d));word(ar,3,0x5e3d);
  ar[0xa3]=(sample>>9)&1;ar[8]=sample*17;memcpy(br,ar,sizeof ar);
  a=(TheronV1ColdCpu){.pc=0xa144,.sp=sp-3,.a=sample,.x=(sample>>8),.y=sample*7,.p=sample&0xc7};z=a;
  unsigned cycles;
  ar[0x100u+sp-2]^=1;CK(!gr_jp_nested_dispatch_step(&x,&a,&cycles,sp));ar[0x100u+sp-2]^=1;
  cd[9*8192+(0xa144&8191)]^=1;CK(!gr_jp_nested_dispatch_step(&x,&a,&cycles,sp));cd[9*8192+(0xa144&8191)]^=1;
  for(unsigned steps=0;a.pc!=0xa190 && a.pc!=0xa2b6;steps++) {
   CK(steps<40 && gr_jp_nested_dispatch_step(&x,&a,&cycles,sp));
   unsigned expected=oracle(&y,&z);
   CK(cycles==expected && a.pc==z.pc && a.sp==z.sp && a.p==z.p &&
      a.a==z.a && a.x==z.x && a.y==z.y && !memcmp(ar,br,sizeof ar));
  }
 }
 free(cd);return 0;
}
