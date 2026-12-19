#include "theron_v1_native_loaded_entry.h"
#include "theron_v1_dungeon_handoff.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"line %d: %s pc=%04x sp=%02x\n",__LINE__,#x,cpu.pc,cpu.sp); goto done; } } while (0)
static void word(uint8_t *ram,uint8_t sp,unsigned off,uint16_t v)
{
 ram[0x100u|(uint8_t)(sp+off+1u)]=(uint8_t)v;
 ram[0x100u|(uint8_t)(sp+off+2u)]=(uint8_t)(v>>8);
}
static bool run(const char *path,const char *md5,bool jp,unsigned selected)
{
 bool ok=false; FILE *f=fopen(path,"rb"); uint8_t *track=NULL,*ram=NULL,*cd=NULL;
 uint8_t backup[2048]={0}; TheronV1ColdCpu cpu={0};
 CHECK(f && !fseek(f,0,SEEK_END)); long size=ftell(f);
 CHECK(size>0 && !fseek(f,0,SEEK_SET)); track=malloc((size_t)size);
 ram=calloc(1,8192); cd=calloc(1,262144);
 CHECK(track && ram && cd && fread(track,1,(size_t)size,f)==(size_t)size);
 fclose(f); f=NULL;
 CHECK(theron_v1_track02_raw_bytes_match_md5(track,(size_t)size,md5));
 size_t base=jp?0x81800u:0x82000u;
 for(unsigned i=0;i<8u*8192u;i++) {
   size_t off=base+i, physical=off/2048u*2352u+16u+off%2048u;
   CHECK(physical<(size_t)size); cd[i]=track[physical];
 }
 uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x6b,0x6e,0};
 TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdMappedBus bus;
 CHECK(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 /* The $D304 far wrapper leaves its saved X and nested return frames. */
 uint8_t sp=0xdc;
 word(ram,sp,0,jp?0x4621:0x4627); ram[0x1df]=0x6c;
 word(ram,sp,3,0xd308); ram[0x1e2]=0x12;
 word(ram,sp,6,jp?0x4577:0x457d); word(ram,sp,8,jp?0x4621:0x4627);
 ram[0x1e7]=0x6a; word(ram,sp,11,jp?0xd699:0xd6ac); ram[0x1ea]=0x12;
 word(ram,sp,14,jp?0x4621:0x4627); ram[0x1ed]=0x6d;
 word(ram,sp,17,0xcf31); word(ram,sp,19,jp?0x4577:0x457d);
 word(ram,sp,21,jp?0x4621:0x4627); ram[0x1f4]=0x6a;
 word(ram,sp,24,jp?0xcc0d:0xcc20); word(ram,sp,26,jp?0x4577:0x457d);
 word(ram,sp,28,jp?0x4621:0x4627); ram[0x1fb]=0x69;
 word(ram,sp,31,jp?0x4204:0x4207); word(ram,sp,33,0x403f);
 /* A constructed far-entry frame, with source bytes from original media. */
 word(ram,0xd4,0,jp?0x4621:0x4627); ram[0x1d7]=0x6e;
 word(ram,0xd4,3,0xd762); ram[0x1da]=0x78;
 word(ram,0xd4,6,jp?0x4577:0x457d);
 mpr[6]=0x6a; bus.mpr[6]=0x6a;
 word(ram,0xd1,0,jp?0xd2e6:0xd2f9); ram[0x1d4]=0x78;
 uint16_t product=jp?0x59b9:0x59bb, ret=jp?0xd2e7:0xd2fa;
 cpu=(TheronV1ColdCpu){product,0,0,0,0,0xd1}; unsigned cycles=0;
 cd[(product&8191u)]^=1;
 CHECK(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_INVALID);
 cd[(product&8191u)]^=1; ram[0x1d7]^=1;
 CHECK(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_INVALID);
 ram[0x1d7]^=1;
 ram[0x14]=selected?2:0; ram[0x16]=selected?3:0;
 unsigned steps=0;
 while(cpu.pc!=ret && steps++<2000u)
   CHECK(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
 CHECK(cpu.pc==ret && cpu.sp==0xd3 && cycles==7);
 CHECK(ram[0x1a]==(selected?6:0) && ram[0x1b]==0);
 ok=true;
done:
 if(f) fclose(f); free(track); free(ram); free(cd); return ok;
}
int main(void)
{
 const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
 const char *us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
 if(!jp || !us) return 77;
 for(unsigned branch=0;branch<2;branch++)
  if(!run(jp,THERON_TRACK02_MD5_JP_BIN,true,branch) ||
     !run(us,THERON_TRACK02_MD5_US_BIN,false,branch)) return 1;
 puts("PASS: authentic JP/US $59B9/$59BB direction product"); return 0;
}
