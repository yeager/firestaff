#include "theron_v1_startup_5b60.h"
#include "theron_v1_native_scene_tile_helper.h"
#include "theron_v1_track02.h"
#include "theron_v1_dungeon_handoff.h"
#include <stdio.h>
#include <stdlib.h>
#define CHECK(x) do { if(!(x)) { fprintf(stderr,"line %d: %s\n",__LINE__,#x); goto done; } } while(0)
static void word(uint8_t *ram,uint8_t sp,unsigned off,uint16_t v)
{
 ram[0x100u|(uint8_t)(sp+off)]=(uint8_t)v;
 ram[0x100u|(uint8_t)(sp+off+1u)]=(uint8_t)(v>>8);
}
static bool run(const char *path,const char *md5,bool jp)
{
 bool ok=false; FILE *f=fopen(path,"rb"); uint8_t *raw=NULL,*ram=NULL,*cd=NULL;
 uint8_t backup[2048]={0};
 CHECK(f && !fseek(f,0,SEEK_END)); long len=ftell(f);
 CHECK(len>0 && !fseek(f,0,SEEK_SET)); raw=malloc((size_t)len);
 ram=calloc(1,8192); cd=calloc(1,262144);
 CHECK(raw && ram && cd && fread(raw,1,(size_t)len,f)==(size_t)len);
 fclose(f); f=NULL;
 CHECK(theron_v1_track02_raw_bytes_match_md5(raw,(size_t)len,md5));
 size_t base=jp?0x81800u:0x82000u;
 for(unsigned i=0;i<18u*8192u;i++) {
  size_t off=base+i,physical=(off/2048u)*2352u+16u+off%2048u;
  CHECK(physical<(size_t)len); cd[i]=raw[physical];
 }
 uint8_t mpr[]={0xff,0xf8,0x68,0x6b,0x69,0x6a,0x6b,0};
 TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdMappedBus bus;
 CHECK(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 word(ram,0xed,1,jp?0xccb5:0xccc3); word(ram,0xed,3,jp?0x4577:0x457d);
 word(ram,0xed,5,jp?0x4621:0x4627); ram[0x1f4]=0x6a;
 word(ram,0xed,8,jp?0xcc1c:0xcc2f); word(ram,0xed,10,jp?0x4577:0x457d);
 word(ram,0xed,12,jp?0x4621:0x4627); ram[0x1fb]=0x69;
 word(ram,0xed,15,jp?0x4204:0x4207); word(ram,0xed,17,0x403f);
 uint16_t pc=jp?0x5b60:0x5b62; TheronV1ColdCpu cpu={pc,0x44,2,0x77,1,0xed};
 unsigned cycles=0;
 for(unsigned i=0;i<18;i++) {
  unsigned a=0x100u|(uint8_t)(0xeeu+i); ram[a]^=1;
  CHECK(!theron_v1_startup_5b60_step(&bus,&cpu,&cycles,jp) && cpu.pc==pc); ram[a]^=1;
 }
 for(unsigned i=0;i<55;i++) {
  unsigned a=(jp?0x1b60u:0x1b62u)+i; cd[a]^=1;
  CHECK(!theron_v1_startup_5b60_step(&bus,&cpu,&cycles,jp) && cpu.pc==pc); cd[a]^=1;
 }
 /* Construct the empty slot values consumed by the authentic index helper. */
 ram[(jp?0xc0b:0xc0c)+6]=0xff; ram[(jp?0xc83:0xc84)+6]=0xff;
 unsigned count=0;
 while(cpu.pc!=0xccb6u+(jp?0u:14u) && count++<40)
  CHECK(theron_v1_startup_5b60_step(&bus,&cpu,&cycles,jp) && cycles<=7);
 CHECK(count<40 && cpu.sp==0xef && cpu.a==0xff && cpu.x==2 && ram[0x36]==0xff && ram[0x37]==0xff);
 /* Nonempty slot exposes the real $5BE4/$5BE6 call. */
 cpu=(TheronV1ColdCpu){pc,0x44,2,0x77,1,0xed};
 ram[(jp?0xc0b:0xc0c)+6]=0x12; ram[(jp?0xc83:0xc84)+6]=0x34; count=0;
 while(cpu.pc!=(jp?0x5be4u:0x5be6u) && count++<40)
  CHECK(theron_v1_startup_5b60_step(&bus,&cpu,&cycles,jp));
 CHECK(count<40 && cpu.sp==0xea && cycles==7 && ram[0x36]==0x12 && ram[0x37]==0x34);
 cpu.pc=pc+31; cpu.sp=0xec; cpu.a=0x56; /* Returned from $5BE4. */
 CHECK(theron_v1_startup_5b60_step(&bus,&cpu,&cycles,jp) && cpu.sp==0xeb && cycles==3);
 CHECK(theron_v1_startup_5b60_step(&bus,&cpu,&cycles,jp) && cpu.pc==(jp?0x53ef:0x53f1));
 TheronV1NativeSceneTileHelperSource tile={0};
 CHECK(theron_v1_native_scene_tile_helper_read(raw,(size_t)len,md5,&tile));
 unsigned tile_steps=0;
 while(cpu.pc!=pc+35u && tile_steps++<1000u) {
  TheronV1NativeSceneTileHelperResult r=theron_v1_native_scene_tile_helper_step(&tile,&bus,&cpu,&cycles);
  if(r==THERON_NATIVE_TILE_HELPER_INVALID)
   fprintf(stderr,"tile invalid pc=%04x sp=%02x step=%u\n",cpu.pc,cpu.sp,tile_steps);
  CHECK(r!=THERON_NATIVE_TILE_HELPER_INVALID && cycles);
 }
 CHECK(tile_steps<1000u && cpu.sp==0xeb);

 CHECK(theron_v1_startup_5b60_step(&bus,&cpu,&cycles,jp) && cpu.pc==(jp?0x5434:0x5436));
 cpu.pc=pc+38; cpu.sp=0xeb;
 CHECK(theron_v1_startup_5b60_step(&bus,&cpu,&cycles,jp) && cpu.a==0x56);
 CHECK(theron_v1_startup_5b60_step(&bus,&cpu,&cycles,jp));
 CHECK(theron_v1_startup_5b60_step(&bus,&cpu,&cycles,jp) && cpu.x==2);
 CHECK(theron_v1_startup_5b60_step(&bus,&cpu,&cycles,jp) && cpu.pc==(jp?0xccb6:0xccc4) && cpu.sp==0xef);
 if(!jp) {
  /* The US low-bank invocation has a different enclosing far frame. */
  CHECK(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x6d));
  CHECK(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x70));
  CHECK(theron_v1_scene_cold_bus_set_mpr(&bus,6,0x6a));
  word(ram,0xea,1,0xc67f); word(ram,0xea,3,0xdbbf);
  const uint8_t outer[]={0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,
   0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
  for(unsigned i=0;i<sizeof outer;i++) ram[0x1efu+i]=outer[i];
  cpu=(TheronV1ColdCpu){0x5b62,0x44,2,0x77,1,0xea};
  for(unsigned i=0;i<sizeof outer;i++) {
   ram[0x1efu+i]^=1;
   CHECK(!theron_v1_startup_5b60_step(&bus,&cpu,&cycles,false) && cpu.pc==0x5b62);
   ram[0x1efu+i]^=1;
  }
  CHECK(theron_v1_startup_5b60_step(&bus,&cpu,&cycles,false) &&
        cpu.pc==0x5b64 && cpu.a==1 && cycles==2);
  CHECK(theron_v1_startup_5b60_step(&bus,&cpu,&cycles,false) &&
        cpu.pc==0x5b65 && cpu.sp==0xe9 && cycles==3);
 }
 ok=true;
done:
 if(f) fclose(f);
 free(raw); free(ram); free(cd); return ok;
}
int main(void)
{
 const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*us=getenv("FIRESTAFF_THERON_TRACK02_US_RAW");
 if(!jp || !us) return 77;
 if(!run(jp,THERON_TRACK02_MD5_JP_BIN,true)||!run(us,THERON_TRACK02_MD5_US_BIN,false)) return 1;
 puts("PASS: authentic JP/US $5B60/$5B62 startup caller"); return 0;
}
