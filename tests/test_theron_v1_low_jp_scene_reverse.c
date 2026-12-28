#include "../src/theron/theron_v1_native_boot_bridge.c"
#include "../src/theron/theron_v1_scene_media_internal.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
 const char *path=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
 if(!path) return 77;
 FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
 long size=ftell(f); assert(size>0 && !fseek(f,0,SEEK_SET));
 uint8_t *raw=malloc((size_t)size),*cd=calloc(1,262144),*ram=calloc(1,8192);
 uint8_t backup[2048]={0};
 assert(raw && cd && ram && fread(raw,1,(size_t)size,f)==(size_t)size);
 fclose(f);
 for(unsigned i=0;i<9;i++)
  assert(scene_media_copy_user(raw,(size_t)size,THERON_TRACK02_MD5_JP_BIN,
   0x81800u+i*8192u,cd+i*8192u,8192u));
 free(raw);
 uint8_t mpr[]={0xff,0xf8,0x68,0x6d,0x6e,0x70,0x69,0};
 TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdMappedBus bus;
 assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 const uint8_t stack[]={0x6a,0x47,0xc6,0xad,0xc6,0xac,0xdb,0x77,0x45,
  0x5c,0xce,0x77,0x45,0xa9,0xcc,0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
 memcpy(ram+0x1e8,stack,sizeof stack);
 TheronV1ColdCpu cpu={0x4622,0,0xff,0,0x80,0xe7};
 unsigned cycles=0;
 assert(gr_low_jp_scene_reverse_frame(&bus,&cpu));
 ram[0x1e9]^=1;
 assert(!gr_low_jp_scene_reverse_frame(&bus,&cpu));
 ram[0x1e9]^=1;
 unsigned steps=0;
 while(cpu.pc!=0xdbad && steps++<16)
  assert(gr_low_jp_scene_reverse_step(&bus,&cpu,&cycles) && cycles);
 assert(steps==10 && cpu.sp==0xee && bus.mpr[6]==0x6a && ram[0xefa]==1);
 free(cd); free(ram); return 0;
}
