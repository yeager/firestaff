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
static bool run(const char *path,const char *md5,bool jp,bool selected)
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
 for(unsigned i=0;i<6u*8192u;i++) {
   size_t off=base+i, physical=off/2048u*2352u+16u+off%2048u;
   CHECK(physical<(size_t)size); cd[i]=track[physical];
 }
 uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x6b,0x6a,0};
 TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdMappedBus bus;
 CHECK(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 /* Constructed nested far frame, with instructions taken from original Track02. */
 uint8_t sp=0xea;
 word(ram,sp,0,jp?0x4621:0x4627); ram[0x1ed]=0x6d;
 word(ram,sp,3,0xcf5b); word(ram,sp,5,jp?0x4577:0x457d);
 word(ram,sp,7,jp?0x4621:0x4627); ram[0x1f4]=0x6a;
 word(ram,sp,10,jp?0xcc0d:0xcc20); word(ram,sp,12,jp?0x4577:0x457d);
 word(ram,sp,14,jp?0x4621:0x4627); ram[0x1fb]=0x69;
 word(ram,sp,17,jp?0x4204:0x4207); word(ram,sp,19,0x403f);
 cpu=(TheronV1ColdCpu){jp?0xd663:0xd676,1,0,2,0,sp}; unsigned cycles=0;
 cd[2u*8192u+(jp?0x1663u:0x1676u)]^=1;
 CHECK(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_INVALID);
 cd[2u*8192u+(jp?0x1663u:0x1676u)]^=1; ram[0x1ed]^=1;
 CHECK(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_INVALID);
 ram[0x1ed]^=1;
 CHECK(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
 CHECK(cpu.pc==(jp?0x5d9d:0x5d9f) && cpu.sp==0xe8 && cycles==7);
 CHECK(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
 CHECK(cpu.pc==(jp?0x45dd:0x45e3) && cpu.sp==0xe6 && cycles==7);
 /* The far service is owned separately. Exercise its real return boundary. */
 cpu.pc=jp?0x5da2:0x5da4; cpu.sp=0xe8;
 CHECK(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
 CHECK(cpu.pc==(jp?0xd666:0xd679) && cpu.sp==0xea && cycles==7);
 ram[jp?0x9bf:0x9c0]=0x40; ram[jp?0x9c3:0x9c4]=0x50;
 ram[0xdb]=selected?1:0;
 unsigned steps=0;
 while(cpu.pc!=0x4622 && cpu.pc!=0x4628 && cpu.pc!=(jp?0x45dd:0x45e3) && steps++<60u) {
   if(cpu.pc==(jp?0x5b97u:0x5b99u)) {
     unsigned index=cpu.pc&8191u;
     cd[index]^=1;
     CHECK(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_INVALID);
     cd[index]^=1; ram[0x1e8]^=1;
     CHECK(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_INVALID);
     ram[0x1e8]^=1;
   }
   CHECK(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
 }
 CHECK(ram[jp?0x9bf:0x9c0]==0x41);
 CHECK(ram[jp?0x9c3:0x9c4]==0x52);
 if(selected) CHECK(cpu.pc==(jp?0x45dd:0x45e3) && cpu.sp==0xe7);
 else CHECK(cpu.pc==(jp?0x4622:0x4628) && cpu.sp==0xec && cpu.x==0);
 ok=true;
done:
 if(f) fclose(f); free(track); free(ram); free(cd); return ok;
}
int main(void)
{
 const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
 const char *us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
 if(!jp || !us) return 77;
 for(int branch=0;branch<2;branch++)
   if(!run(jp,THERON_TRACK02_MD5_JP_BIN,true,branch!=0) ||
      !run(us,THERON_TRACK02_MD5_US_BIN,false,branch!=0)) return 1;
 puts("PASS: authentic JP/US bank $6A:$D663 second far startup"); return 0;
}
