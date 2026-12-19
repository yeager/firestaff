#include "theron_v1_native_startup_5d97.h"
#include "theron_v1_track02.h"
#include "theron_v1_dungeon_handoff.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr,"line %d: %s\n",__LINE__,#x); goto done; } } while (0)
static void word(uint8_t *ram,uint8_t sp,unsigned off,uint16_t v)
{
 ram[0x100u|(uint8_t)(sp+off+1u)]=(uint8_t)v;
 ram[0x100u|(uint8_t)(sp+off+2u)]=(uint8_t)(v>>8);
}
static bool run(const char *path,const char *md5,bool jp)
{
 bool ok=false; FILE *f=fopen(path,"rb"); uint8_t *track=NULL,*ram=NULL,*cd=NULL;
 uint8_t backup[2048]={0};
 CHECK(f && !fseek(f,0,SEEK_END)); long size=ftell(f);
 CHECK(size>0 && !fseek(f,0,SEEK_SET)); track=malloc((size_t)size);
 ram=calloc(1,8192); cd=calloc(1,262144);
 CHECK(track && ram && cd && fread(track,1,(size_t)size,f)==(size_t)size);
 fclose(f); f=NULL;
 CHECK(theron_v1_track02_raw_bytes_match_md5(track,(size_t)size,md5));
 /* The source is projected from the authenticated Track02 user sectors.
  * The frame is a constructed ABI fixture, not a captured gameplay state. */
 size_t base=jp?0x81800u:0x82000u;
 for (unsigned i=0;i<5u*8192u;i++) {
  size_t off=base+i, physical=(off/2048u)*2352u+16u+off%2048u;
  CHECK(physical<(size_t)size); cd[i]=track[physical];
 }
 uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x6b,0x6c,0};
 TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdMappedBus bus;
 CHECK(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 const uint8_t sp=0xf1;
 word(ram,sp,0,jp?0x4577:0x457d);
 word(ram,sp,2,jp?0x4621:0x4627); ram[0x1f6]=0x6a;
 word(ram,sp,5,jp?0xcbef:0xcc04); word(ram,sp,7,jp?0x4577:0x457d);
 word(ram,sp,9,jp?0x4621:0x4627); ram[0x1fd]=0x69;
 word(ram,sp,12,jp?0x4204:0x4207); word(ram,sp,14,0x403f);
 word(ram,0xef,0,0xd569);
 TheronV1ColdCpu cpu={jp?0x5d97:0x5d99,0x35,0x04,0x02,0,0xef};
 unsigned cycles=0;
 CHECK(theron_v1_startup_5d97_step(&bus,&cpu,&cycles,jp)==THERON_D55F_CALL);
 CHECK(cpu.pc==(jp?0x45dd:0x45e3) && cpu.sp==0xed && cycles==7 &&
       ram[0x1ee]==(jp?0x99:0x9b) && ram[0x1ef]==0x5d);
 /* The far trampoline returns after its two-byte inline target.
  * This is a constructed return boundary, not a simulated far service. */
 cpu=(TheronV1ColdCpu){jp?0x5d9c:0x5d9e,0x35,0x04,0x02,0,0xef};
 ram[0x1f2]^=1;
 CHECK(theron_v1_startup_5d97_step(&bus,&cpu,&cycles,jp)==THERON_D55F_INVALID);
 ram[0x1f2]^=1;
 unsigned index=(jp?0x5d9cu:0x5d9eu)&8191u;
 cd[index]^=1;
 CHECK(theron_v1_startup_5d97_step(&bus,&cpu,&cycles,jp)==THERON_D55F_INVALID);
 cd[index]^=1;
 CHECK(theron_v1_startup_5d97_step(&bus,&cpu,&cycles,jp)==THERON_D55F_RETURN);
 CHECK(cpu.pc==0xd56a && cpu.sp==0xf1 && cycles==7);
 /* Return from the selected slot's inline gateway. */
 memset(ram,0,8192);
 bus.mpr[6]=0x6a; bus.mpr[3]=0x75;
 word(ram,0xef,0,jp?0xcdbc:0xcdcf);
 word(ram,0xef,3,jp?0x4577:0x457d);
 word(ram,0xef,5,jp?0xcca9:0xccbc);
 word(ram,0xef,7,jp?0x4577:0x457d);
 word(ram,0xef,9,jp?0x4621:0x4627); ram[0x1fb]=0x69;
 word(ram,0xef,12,jp?0x4204:0x4207); word(ram,0xef,14,0x403f);
 cpu=(TheronV1ColdCpu){jp?0x5d90:0x5d92,0,0,0,0,0xef};
 for(unsigned i=1;i<=15;i++) {
  if(i==3u) continue; /* saved Y */
  unsigned a=0x100u|(uint8_t)(cpu.sp+i); ram[a]^=1;
  CHECK(theron_v1_startup_5d97_step(&bus,&cpu,&cycles,jp)==THERON_D55F_INVALID);
  ram[a]^=1;
 }
 CHECK(theron_v1_startup_5d97_step(&bus,&cpu,&cycles,jp)==THERON_D55F_RETURN &&
       cpu.pc==(jp?0xcdbd:0xcdd0) && cpu.sp==0xf1 && cycles==7);
 ok=true;
done:
 if (f) fclose(f);
 free(track); free(ram); free(cd);
 return ok;
}
int main(void)
{
 const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
 const char *us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
 if(!jp || !us) return 77;
 if(!run(jp,THERON_TRACK02_MD5_JP_BIN,true) || !run(us,THERON_TRACK02_MD5_US_BIN,false)) return 1;
 puts("PASS: authentic JP/US $5D97/$5D99 startup child boundaries"); return 0;
}
