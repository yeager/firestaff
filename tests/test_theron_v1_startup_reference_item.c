#include "theron_v1_native_scene_tile_helper.h"
#include "../src/theron/theron_v1_scene_media_internal.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void run(const char *path,const char *md5,bool jp)
{
 FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
 long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
 uint8_t *raw=malloc((size_t)len),*ram=calloc(1,8192),*cd=calloc(1,262144);
 assert(raw && ram && cd && fread(raw,1,(size_t)len,f)==(size_t)len); fclose(f);
 TheronV1NativeSceneTileHelperSource src;
 assert(theron_v1_native_scene_tile_helper_read(raw,(size_t)len,md5,&src));
 for(unsigned bank=0;bank<32;bank++)
  assert(scene_media_copy_user(raw,(size_t)len,md5,(jp?0x81800u:0x82000u)+8192u*bank,cd+8192u*bank,8192));
 uint8_t backup[2048]={0},mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x6b,0x6a,0};
 TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdMappedBus bus;
 assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 for(unsigned type=0;type<16;type++) {
  memset(ram,0,8192); memcpy(bus.mpr,mpr,8); ram[0]=0x68; ram[0x1b]=0x60; ram[0x37]=(uint8_t)(type<<2);
  /* Explicit source-defined input and real JSR return frame. */
  ram[0x1f5]=jp?0x54:0x67; ram[0x1f6]=0xcc;
  TheronV1ColdCpu cpu={.pc=jp?0x53ef:0x53f1,.sp=0xf4};
  unsigned n=0,steps=0; bool typed=false;
  while(cpu.pc!=(jp?0xcc55:0xcc68) && steps++<20000) {
   uint16_t pc=cpu.pc; if(pc==src.type_pc) typed=true;
   TheronV1NativeSceneTileHelperResult r=theron_v1_native_scene_tile_helper_step(&src,&bus,&cpu,&n);
   if(r==THERON_NATIVE_TILE_HELPER_INVALID) fprintf(stderr,"type %u invalid pc=%04x sp=%02x step=%u ptr=%02x%02x mpr3=%02x p=%02x\\n",type,pc,cpu.sp,steps,ram[0x3b],ram[0x3a],bus.mpr[3],cpu.p);
   assert(r!=THERON_NATIVE_TILE_HELPER_INVALID && n);
  }
  assert(typed && cpu.pc==(jp?0xcc55:0xcc68) && cpu.sp==0xf6);
  assert(cpu.x==type);
 }
 /* Corrupt source is rejected before the affected instruction executes. */
 uint16_t extract=jp?0x5259:0x525e;
 cd[extract&8191u]^=1; bus.mpr[2]=0x68;
 TheronV1ColdCpu cpu={.pc=extract,.sp=0xf4}; unsigned n=0;
 assert(theron_v1_native_scene_tile_helper_step(&src,&bus,&cpu,&n)==THERON_NATIVE_TILE_HELPER_INVALID);
 free(raw); free(ram); free(cd);
}
int main(void)
{
 const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
 if(!jp || !us) return 77;
 run(jp,THERON_TRACK02_MD5_JP_BIN,true); run(us,THERON_TRACK02_MD5_US_BIN,false);
 puts("PASS: original JP/US reference item decode"); return 0;
}
