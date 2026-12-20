#include "theron_v1_startup_ground_next.h"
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
 uint8_t op=fetch(b,c),v,lo,hi,old; unsigned sum; uint16_t p;
 switch(op) {
 case 0xa8: c->y=c->a; nz(c,c->y); return 2;
 case 0xaa: c->x=c->a; nz(c,c->x); return 2;
 case 0x8a: c->a=c->x; nz(c,c->a); return 2;
 case 0x98: c->a=c->y; nz(c,c->a); return 2;
 case 0x82: c->x=0; return 2;
 case 0xc2: c->y=0; return 2;
 case 0x4a: c->p=(c->p&~1u)|(c->a&1u); c->a>>=1; nz(c,c->a); return 2;
 case 0x85: case 0x86: case 0x64:
  v=fetch(b,c); wr(b,0x2000u|v,op==0x85?c->a:op==0x86?c->x:0); return 4;
 case 0xa5: v=fetch(b,c); c->a=rd(b,0x2000u|v); nz(c,c->a); return 4;
 case 0xc5:
  v=rd(b,0x2000u|fetch(b,c)); c->p=(c->p&~1u)|(c->a>=v);
  nz(c,(uint8_t)(c->a-v)); return 4;
 case 0x06: case 0x26:
  p=0x2000u|fetch(b,c); v=rd(b,p); old=v;
  v=(uint8_t)((v<<1)|(op==0x26?(c->p&1):0));
  wr(b,p,v); c->p=(c->p&~1u)|(old>>7); nz(c,v); return 6;
 case 0x18: c->p&=~1u; return 2;
 case 0x38: c->p|=1; return 2;
 case 0x65: case 0xe5:
  v=rd(b,0x2000u|fetch(b,c)); if(op==0xe5) v=~v;
  old=c->a; sum=old+v+(c->p&1); c->a=(uint8_t)sum;
  c->p=(c->p&~0x41u)|(sum>255u)|((~(old^v)&(old^c->a)&0x80)?0x40:0);
  nz(c,c->a); return 4;
 case 0xa9: c->a=fetch(b,c); nz(c,c->a); return 2;
 case 0xbd: case 0x9d:
  lo=fetch(b,c); hi=fetch(b,c); p=(uint16_t)((lo|((unsigned)hi<<8))+c->x);
  if(op==0xbd) { c->a=rd(b,p); nz(c,c->a); } else wr(b,p,c->a);
  return 5;
 case 0xf0: case 0xd0: case 0x90:
  v=fetch(b,c);
  if((op==0xf0 && (c->p&2)) || (op==0xd0 && !(c->p&2)) ||
     (op==0x90 && !(c->p&1))) { c->pc=(uint16_t)(c->pc+(int8_t)v); return 4; }
  return 2;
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
 uint8_t mpr[]={0xff,0xf8,0x68,0x6b,0x69,0x70,0x6b,0};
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
   memset(ar,0,8192); memcpy(bc,ac,262144);
   word(ar,0x1e8,jp?0x4577:0x457d); word(ar,0x1ea,jp?0xc819:0xc827);
   word(ar,0x1ec,jp?0x4577:0x457d); word(ar,0x1ee,jp?0x4621:0x4627);
   ar[0x1f0]=0x6a; word(ar,0x1f1,jp?0xce0b:0xce1e);
   word(ar,0x1f3,jp?0x4577:0x457d); word(ar,0x1f5,jp?0xcca9:0xccbc);
   word(ar,0x1f7,jp?0x4577:0x457d); word(ar,0x1f9,jp?0x4621:0x4627);
   ar[0x1fb]=0x69; word(ar,0x1fc,jp?0x4204:0x4207); word(ar,0x1fe,0x403f);
   ar[0x1e6]=6; ar[0xb8]=(uint8_t)(sample*17); ar[0xb9]=(uint8_t)(sample*3);
   ar[0x997+(jp?0:1)+(uint8_t)(sample*7)]=(uint8_t)(sample*11);
   ar[0x99b+(jp?0:1)+(uint8_t)(sample*7)]=(uint8_t)(sample*13);
   if(mode) word(ar,0x1e4,(jp?0xc8b7:0xc8c5)+39);
   memcpy(br,ar,8192);
   a=(TheronV1ColdCpu){.pc=mode?(jp?0x5b0d:0x5b0f):(jp?0xc8f0:0xc8fe),
     .sp=mode?0xe3:0xe5,.a=(uint8_t)(sample*37),.x=(uint8_t)(sample*7),
     .p=(uint8_t)(sample&0x43)}; z=a;
   unsigned cycles;
   ar[0x1e8]^=1; CHECK(!theron_v1_startup_ground_next_step(&x,&a,&cycles,jp)); ar[0x1e8]^=1;
   unsigned idx=mode?((jp?0x5b0d:0x5b0f)&8191):
     3*8192+((jp?0xc8f0:0xc8fe)&8191);
   ac[idx]^=1; CHECK(!theron_v1_startup_ground_next_step(&x,&a,&cycles,jp)); ac[idx]^=1;
   unsigned i;
   for(i=0;i<512;i++) {
    if(a.pc==(jp?0xc938:0xc946) || a.pc==0x5ba3 || a.pc==0x5ba5 ||
       a.pc==(jp?0xc8df:0xc8ed)) break;
    CHECK(theron_v1_startup_ground_next_step(&x,&a,&cycles,jp));
    unsigned expected=oracle(&y,&z);
    CHECK(cycles==expected && a.pc==z.pc && a.sp==z.sp && a.p==z.p &&
      a.a==z.a && a.x==z.x && a.y==z.y && !memcmp(ar,br,8192) && !memcmp(ac,bc,262144));
   }
   CHECK(i<512);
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
