#include "theron_v1_startup_jp_compact_address.h"
#include "theron_v1_startup_jp_compact_mapper.h"
#include "theron_v1_dungeon_handoff.h"
#include "theron_v1_track02.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CK(x) do { if(!(x)) {fprintf(stderr,"line %d pc=%04x sp=%02x: %s\n",__LINE__,a.pc,a.sp,#x); return 1;} } while(0)
static void word(uint8_t *r,unsigned p,unsigned v)
{r[p&8191]=v; r[(p+1)&8191]=v>>8;}
static uint8_t rd(TheronV1SceneColdMappedBus *b,unsigned p)
{uint8_t v=0; if(!theron_v1_scene_cold_bus_read(b,p,&v)) abort(); return v;}
static void wr(TheronV1SceneColdMappedBus *b,unsigned p,uint8_t v)
{if(!theron_v1_scene_cold_bus_write(b,p,v)) abort();}
static uint8_t fetch(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{return rd(b,c->pc++);}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{c->p=(c->p&0x7d)|(v&0x80)|(v?0:2);}
static void add(TheronV1ColdCpu *c,uint8_t v)
{uint8_t old=c->a; unsigned sum=old+v+(c->p&1); c->a=sum;
 c->p=(c->p&~0x41u)|(sum>255?1:0)|((~(old^v)&(old^c->a)&128)?64:0); nz(c,c->a);}
/* Independent byte-fetch oracle for the original HuC6280 instructions. */
static unsigned oracle(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{
 uint8_t op=fetch(b,c),z,v,old; unsigned raw;
 switch(op) {
 case 0x0a: old=c->a; c->a<<=1; c->p=(c->p&~1u)|(old>>7); nz(c,c->a); return 2;
 case 0x85: z=fetch(b,c); wr(b,0x2000|z,c->a); return 4;
 case 0x64: z=fetch(b,c); wr(b,0x2000|z,0); return 4;
 case 0x26: z=fetch(b,c); v=rd(b,0x2000|z); old=v; v=(v<<1)|(c->p&1);
  c->p=(c->p&~1u)|(old>>7); nz(c,v); wr(b,0x2000|z,v); return 6;
 case 0x18: c->p&=~1u; return 2;
 case 0x65: z=fetch(b,c); add(c,rd(b,0x2000|z)); return 4;
 case 0x62: c->a=0; return 2;
 case 0xa5: z=fetch(b,c); c->a=rd(b,0x2000|z); nz(c,c->a); return 4;
 case 0x69: add(c,fetch(b,c)); return 2;
 case 0xa9: c->a=fetch(b,c); nz(c,c->a); return 2;
 case 0x08: wr(b,0x2100|c->sp--,c->p|0x10); return 3;
 case 0x48: wr(b,0x2100|c->sp--,c->a); return 3;
 case 0x53: z=fetch(b,c); if(z!=0x10) abort();
  if(!theron_v1_scene_cold_bus_set_mpr(b,4,c->a)) abort(); return 5;
 case 0x68: c->a=rd(b,0x2100|++c->sp); nz(c,c->a); return 4;
 case 0x28: c->p=rd(b,0x2100|++c->sp)&~0x10u; return 4;
 case 0x60: z=rd(b,0x2100|++c->sp); v=rd(b,0x2100|++c->sp);
  c->pc=(z|((unsigned)v<<8))+1; return 7;
 case 0x20: z=fetch(b,c); v=fetch(b,c); raw=c->pc-1;
  wr(b,0x2100|c->sp--,raw>>8); wr(b,0x2100|c->sp--,raw);
  c->pc=z|((unsigned)v<<8); return 7;
 default: abort();
 }
}
int main(void)
{
 TheronV1ColdCpu a={0},z={0}; const char *path=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
 if(!path) return 77;
 FILE *f=fopen(path,"rb"); CK(f && !fseek(f,0,SEEK_END)); long n=ftell(f);
 CK(n>0 && !fseek(f,0,SEEK_SET)); uint8_t *raw=malloc(n),*cd=calloc(1,262144);
 CK(raw && cd && fread(raw,1,n,f)==(size_t)n); fclose(f);
 CK(theron_v1_track02_raw_bytes_match_md5(raw,n,THERON_TRACK02_MD5_JP_BIN));
 for(unsigned i=0;i<262144;i++) {size_t u=0x81800u+i,q=u/2048*2352+16+u%2048;
  CK(q<(size_t)n); cd[i]=raw[q];}
 free(raw);
 uint8_t ar[8192]={0},br[8192]={0},ab[2048]={0},bb[2048]={0};
 uint8_t mpr[]={0xff,0xf8,0x68,0x6b,0x69,0x71,0x6b,0};
 TheronV1SceneColdBusStorage as={ar,8192,cd,262144,ab,2048,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdBusStorage bs={br,8192,cd,262144,bb,2048,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdMappedBus x={0},y={0};
 CK(theron_v1_scene_cold_bus_bind(&x,&as,mpr,false));
 CK(theron_v1_scene_cold_bus_bind(&y,&bs,mpr,false));
 const uint8_t frame[]={0x77,0x45,0x10,0xc8,0x77,0x45,0x21,0x46,0x6a,0x0b,0xce,
  0x77,0x45,0xa9,0xcc,0x77,0x45,0x21,0x46,0x69,4,0x42,0x3f,0x40};
 const uint8_t outer[]={0x77,0x45,0x19,0xc8,0x77,0x45,0x21,0x46,0x6a,0x0b,0xce,
  0x77,0x45,0xa9,0xcc,0x77,0x45,0x21,0x46,0x69,4,0x42,0x3f,0x40};
 for(unsigned mode=0;mode<2;mode++) for(unsigned sample=0;sample<256;sample++) {
  unsigned sp=mode?0xdd:0xdf;
  memset(ar,0,sizeof ar); memcpy(ar+0x1e8,mode?outer:frame,sizeof frame); ar[0x36]=0x50;
  if(mode) ar[0x1e6]=6;
  word(ar,0x100+sp+1,0x5e54); ar[0x100+sp]=0x53;
  ar[0x1e4-(mode?2:0)]=0x69; ar[0x1e5-(mode?2:0)]=0x70;
  word(ar,0x100+sp-2,0xa4aa); word(ar,1,(mode?0xc847:0xc76d)); word(ar,3,0x5e3d);
  ar[0]=0x68; ar[0x9b]=sample*13; ar[0x9c]=sample*7; memcpy(br,ar,sizeof ar);
  a=(TheronV1ColdCpu){.pc=0xa2b6,.sp=sp-3,.a=sample,.x=sample*3,.y=sample*5,.p=sample&0xc7}; z=a;
  unsigned cycles;
  ar[0x100+sp-2]^=1; CK(!gr_jp_compact_address_step(&x,&a,&cycles,sp));
  ar[0x100+sp-2]^=1;
  unsigned ix=9*8192+(0xa2b6&8191); cd[ix]^=1;
  CK(!gr_jp_compact_address_step(&x,&a,&cycles,sp)); cd[ix]^=1;
  for(unsigned steps=0;a.pc!=0x44f1;steps++) {
   CK(steps<30 && gr_jp_compact_address_step(&x,&a,&cycles,sp));
   unsigned expected=oracle(&y,&z);
   CK(cycles==expected && a.pc==z.pc && a.sp==z.sp && a.p==z.p &&
      a.a==z.a && a.x==z.x && a.y==z.y && !memcmp(ar,br,sizeof ar));
  }
  CK(a.sp==(uint8_t)(sp-5) && ar[0x100+a.sp+1]==0xd9 && ar[0x100+a.sp+2]==0xa2);
  TheronV1ColdCpu before=a;
  ar[0x100+a.sp+1]^=1; CK(!gr_jp_compact_mapper_step(&x,&a,&cycles,sp));
  ar[0x100+a.sp+1]^=1;
  for(unsigned steps=0;a.pc!=0xa2da;steps++) {
   CK(steps<12 && gr_jp_compact_mapper_step(&x,&a,&cycles,sp));
   unsigned expected=oracle(&y,&z);
   CK(cycles==expected && a.pc==z.pc && a.sp==z.sp && a.p==z.p &&
      a.a==z.a && a.x==z.x && a.y==z.y && !memcmp(ar,br,sizeof ar) &&
      !memcmp(x.mpr,y.mpr,8));
  }
  CK(x.mpr[4]==0x74 && a.sp==(uint8_t)(sp-3) && a.a==before.a && a.p==before.p);

 }
 free(cd); return 0;
}
