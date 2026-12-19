#include "theron_v1_startup_slot.h"
#include "theron_v1_track02.h"
#include "theron_v1_dungeon_handoff.h"
#include <stdio.h>
#include <stdlib.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr,"line %d: %s\n",__LINE__,#x); goto done; } } while(0)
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
 for(unsigned i=0;i<5u*8192u;i++) {
  size_t off=base+i,physical=(off/2048u)*2352u+16u+off%2048u;
  CHECK(physical<(size_t)len); cd[i]=raw[physical];
 }
 uint8_t mpr[]={0xff,0xf8,0x68,0x74,0x6a,0x70,0x6b,0};
 TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdMappedBus bus;
 CHECK(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 word(ram,0xf1,1,jp?0x4621:0x4627); ram[0x1f4]=0x6a;
 word(ram,0xf1,4,jp?0xcc1c:0xcc2f);
 word(ram,0xf1,6,jp?0x4577:0x457d); word(ram,0xf1,8,jp?0x4621:0x4627);
 ram[0x1fb]=0x69; word(ram,0xf1,11,jp?0x4204:0x4207); word(ram,0xf1,13,0x403f);
 uint16_t pc=jp?0xcc77:0xcc85;
 TheronV1ColdCpu cpu={pc,0x82,2,0x20,0,0xf1}; unsigned cycles=0;
 CHECK(theron_v1_startup_slot_frame(&bus,jp));
 for(unsigned i=0;i<14;i++) {
  unsigned a=0x100u|(uint8_t)(0xf2u+i); ram[a]^=1;
  CHECK(!theron_v1_startup_slot_step(&bus,&cpu,&cycles,jp) && cpu.pc==pc);
  ram[a]^=1;
 }
 for(unsigned i=0;i<39;i++) {
  unsigned a=3u*8192u+(pc&8191u)+i; cd[a]^=1;
  CHECK(!theron_v1_startup_slot_step(&bus,&cpu,&cycles,jp) && cpu.pc==pc);
  cd[a]^=1;
 }
 bus.mpr[6]=0x6a; CHECK(!theron_v1_startup_slot_step(&bus,&cpu,&cycles,jp));
 bus.mpr[6]=0x6b;
 ram[jp?0xe20:0xe21]=0;
 unsigned steps=0;
 do {
  CHECK(theron_v1_startup_slot_step(&bus,&cpu,&cycles,jp) && cycles && ++steps<100);
 } while(cpu.pc!=(jp?0x4578:0x457e));
 CHECK(cpu.sp==0xf1 && ram[0x926]==1 && ram[0xe7a+(jp?0:1)+0x32]==0xff);
 cpu=(TheronV1ColdCpu){pc,0x82,2,0x20,0,0xf1};
 ram[jp?0xe20:0xe21]=1; steps=0;
 do {
  CHECK(theron_v1_startup_slot_step(&bus,&cpu,&cycles,jp) && cycles && ++steps<100);
 } while(cpu.pc!=(jp?0x46f9:0x46ff));
 CHECK(cpu.sp==0xed && ram[0x8a]==(jp?0x93:0xa1) && ram[0x8b]==0x78);
 ok=true;
done:
 if(f) fclose(f);
 free(raw); free(ram); free(cd); return ok;
}
int main(void)
{
 const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
 const char *us=getenv("FIRESTAFF_THERON_TRACK02_US_RAW");
 if(!jp || !us) return 77;
 if(!run(jp,THERON_TRACK02_MD5_JP_BIN,true) || !run(us,THERON_TRACK02_MD5_US_BIN,false)) return 1;
 puts("PASS: authentic JP/US $6B:CC77/$CC85 startup slot"); return 0;
}
