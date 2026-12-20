#include "theron_v1_startup_real_draw_suffix.h"
#include "theron_v1_startup_46f9_caller.h"
#include "theron_v1_dungeon_handoff.h"
#include "theron_v1_track02.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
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
 unsigned char *original=malloc(262144); CK(original); memcpy(original,cd,262144);
 for(unsigned nested=0;nested<2;nested++) for(unsigned x=5;x<=10;x++) {
  memset(ram,0,8192); memcpy(cd,original,262144); memcpy(ram+0x1e8,frame,sizeof frame);
  ram[0]=0x68; ram[0x36]=jp?0x4a:0x50; ram[0x1e6]=1;
  if(nested) {word(ram,0x1e4,s+59);word(ram,0x1e6,s+38);}
  else word(ram,0x1e6,s+12);
  c=(TheronV1ColdCpu){.pc=draw+24,.sp=nested?0xe3:0xe5,.x=x,.p=0};
  uint8_t first=cd[(draw+70+x)&8191], second=cd[(draw+81+x)&8191];
  unsigned n=0,steps=0;
  ram[0x1e8]^=1; CK(!gr_real_draw_suffix(&b,&c,&n,jp)); ram[0x1e8]^=1;
  cd[(draw+24)&8191]^=1; CK(!gr_real_draw_suffix(&b,&c,&n,jp)); cd[(draw+24)&8191]^=1;
  while(c.pc!=(jp?0x48a8:0x48ae)) {
   CK(++steps<30); CK(gr_real_draw_suffix(&b,&c,&n,jp)); CK(n>0);
  }
  CK(c.sp==(nested?0xe1:0xe3));
  CK(ram[0x100+((c.sp+1)&255)]==(uint8_t)(draw+63));
  CK(ram[0x100+((c.sp+2)&255)]==(uint8_t)((draw+63)>>8));
  CK(cd[(draw+64)&8191]==8 && cd[(draw+68)&8191]==7);
  CK(cd[(draw+65)&8191]==first && cd[(draw+67)&8191]==second);
  while(c.pc!=(jp?0xb920:0xb9a3)) {
   CK(++steps<50);
   CK(theron_v1_startup_46f9_caller_step(&b,&c,&n,jp)); CK(n>0);
  }
  CK(c.sp==(nested?0xe1:0xe3) && b.mpr[5]==0x70);
  CK(theron_v1_startup_row_bitmap_owns(&b,&c,jp));
  TheronV1NativeLoadedTia t={0};
  ram[0x100+((c.sp+1)&255)]^=1;
  CK(!theron_v1_startup_row_bitmap_begin(&t,&b,&c,jp,3));
  ram[0x100+((c.sp+1)&255)]^=1;
  CK(theron_v1_startup_row_bitmap_begin(&t,&b,&c,jp,3));
  CK(t.src==0x20a7 && t.dst==(jp?0x2f2c:0x2f09) && t.len==21);
  /* The timed TIA advances PC by seven once the transfer completes. */
  c.pc+=7;
  while(c.pc!=(jp?0xb92a:0xb9ad)) {
   CK(++steps<100);
   CK(theron_v1_startup_46f9_caller_step(&b,&c,&n,jp)); CK(n>0);
  }
  CK(ram[1]==(uint8_t)(draw+63) && ram[2]==(uint8_t)((draw+63)>>8));

 }
 free(original);
 free(ram); free(cd); return 0;
}
int main(void)
{
 const char *j=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*u=getenv("FIRESTAFF_THERON_TRACK02_RAW");
 if(!j||!u) return 77;
 return run(j,true)||run(u,false);
}
