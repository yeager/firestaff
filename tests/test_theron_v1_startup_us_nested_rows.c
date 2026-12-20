#include "theron_v1_startup_us_nested_address.h"
#include "theron_v1_startup_us_nested_rows.h"
#include "theron_v1_startup_us_tile_setup.h"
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
/* Independent instruction-fetch oracle for the original row loop. */
static unsigned oracle(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{
 uint8_t op=fetch(b,c),z,lo,hi,v,old; unsigned addr;
 switch(op) {
 case 0x85: z=fetch(b,c); wr(b,0x2000u|z,c->a); return 4;
 case 0x49: c->a^=fetch(b,c); nz(c,c->a); return 2;
 case 0xa5: z=fetch(b,c); c->a=rd(b,0x2000u|z); nz(c,c->a); return 4;
 case 0x0a: old=c->a; c->a<<=1; c->p=(c->p&~1u)|(old>>7); nz(c,c->a); return 2;
 case 0xaa: c->x=c->a; nz(c,c->x); return 2;
 case 0xa9: c->a=fetch(b,c); nz(c,c->a); return 2;
 case 0x38: c->p|=1u; return 2;
 case 0xe5: z=fetch(b,c); v=rd(b,0x2000u|z); old=c->a;
  addr=(unsigned)old+(uint8_t)~v+(c->p&1u); c->a=addr;
  c->p=(c->p&~0x41u)|(addr>255?1u:0u)|((((old^v)&(old^c->a)&128)!=0)?64u:0u);
  nz(c,c->a); return 4;
 case 0xc5: z=fetch(b,c); v=rd(b,0x2000u|z);
  c->p=(c->p&~1u)|(c->a>=v); nz(c,(uint8_t)(c->a-v)); return 4;
 case 0x90: {
  int8_t delta=(int8_t)fetch(b,c);
  if(!(c->p&1u)) {c->pc+=delta;return 4;}
  return 2;
 }
 case 0x3a: --c->a; nz(c,c->a); return 2;
 case 0xad: lo=fetch(b,c); hi=fetch(b,c); c->a=rd(b,lo|((unsigned)hi<<8));
  nz(c,c->a); return 5;
 case 0x78: c->p|=4u; return 2;
 case 0xc2: c->y=0; return 2;
 case 0xbd: lo=fetch(b,c); hi=fetch(b,c);
  c->a=rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c->x)); nz(c,c->a); return 5;
 case 0x44: {
  int8_t delta=(int8_t)fetch(b,c); unsigned raw=(uint16_t)(c->pc-1u);
  wr(b,0x2100u|c->sp,(uint8_t)(raw>>8)); --c->sp;
  wr(b,0x2100u|c->sp,(uint8_t)raw); --c->sp;
  c->pc=(uint16_t)(c->pc+delta); return 8;
 }
 case 0x62: c->a=0; return 2;
 case 0x99: lo=fetch(b,c); hi=fetch(b,c);
  wr(b,(uint16_t)((lo|((unsigned)hi<<8))+c->y),c->a); return 5;
 case 0xb1: z=fetch(b,c); lo=rd(b,0x2000|z); hi=rd(b,0x2000|(uint8_t)(z+1));
  c->a=rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c->y)); nz(c,c->a); return 7;
 case 0xa6: z=fetch(b,c); c->x=rd(b,0x2000|z); nz(c,c->x); return 4;
 case 0xf0: case 0xd0: z=fetch(b,c);
  if(((c->p&2)!=0)==(op==0xf0)) {c->pc=(uint16_t)(c->pc+(int8_t)z); return 4;}
  return 2;
 case 0x02: v=c->x; c->x=c->y; c->y=v; return 3;
 case 0x4a: old=c->a; c->a>>=1; c->p=(c->p&~1u)|(old&1); nz(c,c->a); return 2;
 case 0x7e: lo=fetch(b,c); hi=fetch(b,c); addr=(lo|((unsigned)hi<<8))+c->x;
  old=rd(b,addr); v=(old>>1)|((c->p&1)<<7); c->p=(c->p&~1u)|(old&1);
  nz(c,v); wr(b,addr,v); return 7;
 case 0x88: --c->y; nz(c,c->y); return 2;
 case 0xc8: ++c->y; nz(c,c->y); return 2;
 case 0xc0: z=fetch(b,c); c->p=(c->p&~1u)|(c->y>=z); nz(c,c->y-z); return 2;
 default: abort();
 }
}
int main(void)
{
 TheronV1ColdCpu a={0},z={0}; const char *path=getenv("FIRESTAFF_THERON_TRACK02_RAW");
 if(!path) return 77;
 FILE *f=fopen(path,"rb"); CK(f && !fseek(f,0,SEEK_END)); long n=ftell(f);
 CK(n>0 && !fseek(f,0,SEEK_SET)); uint8_t *raw=malloc(n),*cd=calloc(1,262144);
 CK(raw && cd && fread(raw,1,n,f)==(size_t)n); fclose(f);
 CK(theron_v1_track02_raw_bytes_match_md5(raw,n,THERON_TRACK02_MD5_US_BIN));
 for(unsigned i=0;i<262144;i++) {size_t u=0x82000u+i,q=u/2048*2352+16+u%2048;
  CK(q<(size_t)n); cd[i]=raw[q];}
 free(raw);
 uint8_t ar[8192]={0},br[8192]={0},ab[2048]={0},bb[2048]={0};
 uint8_t mpr[]={0xff,0xf8,0x68,0x6b,0x74,0x71,0x6b,0};
 TheronV1SceneColdBusStorage as={ar,8192,cd,262144,ab,2048,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdBusStorage bs={br,8192,cd,262144,bb,2048,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdMappedBus x={0},y={0};
 CK(theron_v1_scene_cold_bus_bind(&x,&as,mpr,false));
 CK(theron_v1_scene_cold_bus_bind(&y,&bs,mpr,false));
 const uint8_t frame[]={0x7d,0x45,0x1e,0xc8,0x7d,0x45,0x27,0x46,0x6a,0x1e,0xce,
  0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,7,0x42,0x3f,0x40};
 for(unsigned mode=0;mode<2;mode++) for(unsigned sample=0;sample<256;sample++) {
  unsigned sp=mode?0xdd:0xdf;
  memset(ar,0,sizeof ar); memcpy(ar+0x1e8,frame,sizeof frame); ar[0x36]=0x50;
  if(mode) { ar[0x1e6]=6; ar[0x1ea]=0x27; }
  word(ar,0x100+sp+1,0x5e7a); ar[0x100+sp]=0x53;
  ar[0x1e4-(mode?2:0)]=0x69; ar[0x1e5-(mode?2:0)]=0x70;
  word(ar,0x100+sp-2,0xa331); word(ar,1,(mode?0xc855:0xc77b)); word(ar,3,0x5e63);
  ar[0]=0x68; ar[0x9b]=sample*13; ar[0x9c]=0x80+((sample>>5)&0x1f);
  ar[0x9d]=sample&7; memcpy(br,ar,sizeof ar);
  a=(TheronV1ColdCpu){.pc=0xa156,.sp=sp-3,.a=0x0c,.x=sample*3,.y=sample*5,.p=sample&0xc7}; z=a;
  unsigned cycles;
  ar[0x100+sp-2]^=1; CK(!gr_us_nested_rows_step(&x,&a,&cycles,sp));
  ar[0x100+sp-2]^=1;
  x.mpr[4]^=1; CK(!gr_us_nested_rows_step(&x,&a,&cycles,sp)); x.mpr[4]^=1;
  unsigned ix=9*8192+(0xa156&8191); cd[ix]^=1;
  CK(!gr_us_nested_rows_step(&x,&a,&cycles,sp)); cd[ix]^=1;
  for(unsigned steps=0;a.pc!=0xa172;steps++) {
   CK(steps<400 && gr_us_nested_rows_step(&x,&a,&cycles,sp));
   unsigned expected=oracle(&y,&z);
   CK(cycles==expected && a.pc==z.pc && a.sp==z.sp && a.p==z.p &&
      a.a==z.a && a.x==z.x && a.y==z.y && !memcmp(ar,br,sizeof ar));
  }
  CK(a.sp==(uint8_t)(sp-3) && a.y==6);
  for(unsigned k=0;k<4;k++) {
   CK(gr_us_nested_tile_entry_step(&x,&a,&cycles,sp));
   unsigned expected=oracle(&y,&z);
   CK(cycles==expected && a.pc==z.pc && a.sp==z.sp && a.p==z.p &&
      a.a==z.a && a.x==z.x && a.y==z.y && !memcmp(ar,br,sizeof ar));
  }
  CK(a.pc==0xa1d3 && a.sp==(uint8_t)(sp-5));
  ar[0x875]=br[0x875]=(uint8_t)(sample&1u);
  for(unsigned k=0;a.pc!=0xa1f7;k++) {
   unsigned prior=a.pc;
   CK(k<30 && gr_us_nested_tile_setup_step(&x,&a,&cycles,sp));
   unsigned expected=oracle(&y,&z);
   if(cycles!=expected || a.pc!=z.pc || a.sp!=z.sp || a.p!=z.p ||
      a.a!=z.a || a.x!=z.x || a.y!=z.y || memcmp(ar,br,sizeof ar)) {
    fprintf(stderr,"prior=%04x cycles=%u/%u pc=%04x/%04x A=%02x/%02x X=%02x/%02x Y=%02x/%02x P=%02x/%02x\n",
       prior,cycles,expected,a.pc,z.pc,a.a,z.a,a.x,z.x,a.y,z.y,a.p,z.p);
    return 1;
   }
  }
  CK(a.p&4u);

 }
 free(cd); return 0;
}
