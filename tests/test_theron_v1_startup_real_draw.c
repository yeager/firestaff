#include "theron_v1_startup_real_draw.h"
#include "theron_v1_dungeon_handoff.h"
#include "theron_v1_track02.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
bool theron_v1_startup_real_mask_step(TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *,bool);
#define CK(x) do { if(!(x)) {fprintf(stderr,"line %d pc=%04x sp=%02x: %s\n",__LINE__,c.pc,c.sp,#x); return 1;} } while(0)
static void word(unsigned char *r,unsigned a,unsigned v)
{r[a&8191]=v; r[(a+1)&8191]=v>>8;}
static int run(const char *path,bool jp)
{
 TheronV1ColdCpu c={0};
 FILE *f=fopen(path,"rb"); CK(f);
 CK(!fseek(f,0,SEEK_END)); long size=ftell(f);
 CK(size>0 && !fseek(f,0,SEEK_SET));
 uint8_t *raw=malloc((size_t)size); CK(raw && fread(raw,1,(size_t)size,f)==(size_t)size);
 CK(theron_v1_track02_raw_bytes_match_md5(raw,(size_t)size,
      jp?THERON_TRACK02_MD5_JP_BIN:THERON_TRACK02_MD5_US_BIN));
 free(raw); CK(!fseek(f,0,SEEK_SET));
 unsigned char *ram=calloc(1,8192),*cd=calloc(1,262144),br[2048]={0};
 CK(ram && cd);
 size_t base=jp?0x81800:0x82000;
 for(unsigned i=0;i<262144;i+=2048) {
  size_t o=base+i; CK(!fseek(f,(long)(o/2048*2352+16),SEEK_SET));
  CK(fread(cd+i,1,2048,f)==2048);
 }
 fclose(f);
 uint8_t mpr[]={0xff,0xf8,0x68,0x6b,0x69,0x70,0x6b,0};
 TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,br,2048,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdMappedBus b={0}; CK(theron_v1_scene_cold_bus_bind(&b,&storage,mpr,false));
 const unsigned char frame[]={jp?0x77:0x7d,0x45,jp?0x10:0x1e,0xc8,
  jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x6a,jp?0x0b:0x1e,0xce,
  jp?0x77:0x7d,0x45,jp?0xa9:0xbc,0xcc,jp?0x77:0x7d,0x45,
  jp?0x21:0x27,0x46,0x69,jp?4:7,0x42,0x3f,0x40};
 unsigned s=jp?0xc772:0xc780, draw=jp?0x4958:0x495e;
 for(unsigned nested=0;nested<2;nested++) for(unsigned a=0;a<10;a++) {
  memset(ram,0,8192); memcpy(ram+0x1e8,frame,sizeof frame);
  ram[0]=0x68; ram[0x36]=jp?0x4a:0x50; ram[0x1e6]=1;
  if(nested) {word(ram,0x1e4,s+59);word(ram,0x1e6,s+38);}
  else word(ram,0x1e6,s+12);
  word(ram,0x8a,0x2800); ram[0x800]=0;
  c=(TheronV1ColdCpu){.pc=draw,.sp=nested?0xe3:0xe5,.a=a,.x=0x44,.p=0};
  unsigned n=0,steps=0;
  while(c.pc!=draw+24) {
   CK(++steps<100);
   if(c.pc==draw) {
    ram[0x1e8]^=1; CK(!gr_real_draw_prefix(&b,&c,&n,jp)); ram[0x1e8]^=1;
   }
   if(c.pc== (jp?0x46f9:0x46ff)) {
    CK(c.sp==(nested?0xe0:0xe2));
    ram[(c.sp+1)&255]^=0; /* stack corruption checked below */
    ram[0x100+((c.sp+1)&255)]^=1;
    CK(!theron_v1_startup_real_mask_step(&b,&c,&n,jp));
    ram[0x100+((c.sp+1)&255)]^=1;
   }
   bool mask=(c.pc>= (jp?0x46d4:0x46da) && c.pc<= (jp?0x4700:0x4706)) ||
    (c.pc>= (jp?0x44e7:0x44ed) && c.pc<= (jp?0x44f0:0x44f6));
   if(mask) CK(theron_v1_startup_real_mask_step(&b,&c,&n,jp));
   else CK(gr_real_draw_prefix(&b,&c,&n,jp));
   CK(n>0);
  }
  CK(c.sp==(nested?0xe3:0xe5));
  if(a<5) CK(steps==3); else CK(c.x==a);
 }
 free(ram); free(cd); return 0;
}
int main(void)
{
 const char *j=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*u=getenv("FIRESTAFF_THERON_TRACK02_RAW");
 if(!j||!u) return 77;
 return run(j,true)||run(u,false);
}
