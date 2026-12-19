#include "theron_v1_startup_5be4.h"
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
 for(unsigned i=0;i<5u*8192u;i++) {
  size_t off=base+i,physical=(off/2048u)*2352u+16u+off%2048u;
  CHECK(physical<(size_t)len); cd[i]=raw[physical];
 }
 uint8_t mpr[]={0xff,0xf8,0x68,0x6b,0x69,0x6a,0x6b,0};
 TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdMappedBus bus;
 CHECK(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 word(ram,0xea,1,jp?0x5b7e:0x5b80); word(ram,0xea,4,jp?0xccb5:0xccc3);
 word(ram,0xea,6,jp?0x4577:0x457d); word(ram,0xea,8,jp?0x4621:0x4627);
 ram[0x1f4]=0x6a; word(ram,0xea,11,jp?0xcc1c:0xcc2f);
 word(ram,0xea,13,jp?0x4577:0x457d); word(ram,0xea,15,jp?0x4621:0x4627);
 ram[0x1fb]=0x69; word(ram,0xea,18,jp?0x4204:0x4207); word(ram,0xea,20,0x403f);
 uint16_t pc=jp?0x5be4:0x5be6, sub=jp?0x5bc6:0x5bc8;
 TheronV1ColdCpu cpu={pc,0,0,0,0,0xea}; unsigned cycles=0;
 for(unsigned i=0;i<21;i++) {
  if(i==2) continue;
  unsigned a=0x100u|(uint8_t)(0xebu+i); ram[a]^=1;
  CHECK(!theron_v1_startup_5be4_step(&bus,&cpu,&cycles,jp) && cpu.pc==pc); ram[a]^=1;
 }
 for(unsigned i=0;i<61;i++) {
  unsigned a=(jp?0x1bc6u:0x1bc8u)+i; cd[a]^=1;
  CHECK(!theron_v1_startup_5be4_step(&bus,&cpu,&cycles,jp) && cpu.pc==pc); cd[a]^=1;
 }
 /* Empty source pointer returns $FF through both real stack frames. */
 ram[0x36]=ram[0x37]=0xff;
 unsigned count=0;
 while(cpu.pc!=(jp?0x5b7f:0x5b81) && count++<30)
  CHECK(theron_v1_startup_5be4_step(&bus,&cpu,&cycles,jp));
 CHECK(count<30 && cpu.a==0xff && cpu.sp==0xec);
 /* Valid pointer reaches the first external source callee. */
 cpu=(TheronV1ColdCpu){pc,0,0,0,0,0xea}; ram[0x36]=1; count=0;
 while(cpu.pc!=(jp?0x53ef:0x53f1) && count++<30)
  CHECK(theron_v1_startup_5be4_step(&bus,&cpu,&cycles,jp));
 CHECK(count<30 && cpu.sp==0xe6 && cycles==7);
 cpu.pc=sub+15; cpu.sp=0xe8; cpu.a=1; /* Returned from $53EF/$53F1. */
 CHECK(theron_v1_startup_5be4_step(&bus,&cpu,&cycles,jp));
 CHECK(theron_v1_startup_5be4_step(&bus,&cpu,&cycles,jp));
 CHECK(theron_v1_startup_5be4_step(&bus,&cpu,&cycles,jp) && cpu.pc==(jp?0x5434:0x5436));
 cpu.pc=sub+22; cpu.sp=0xe8; ram[0x14]=0; ram[0x15]=0x22; ram[0x200]=0; ram[0x3f]=3;
 count=0;
 while(cpu.pc!=(jp?0x5c70:0x5c72) && count++<30)
  CHECK(theron_v1_startup_5be4_step(&bus,&cpu,&cycles,jp));
 CHECK(count<30 && cpu.sp==0xea && ram[0x8a]==3);
 ok=true;
done:
 if(f) fclose(f); free(raw); free(ram); free(cd); return ok;
}
int main(void)
{
 const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*us=getenv("FIRESTAFF_THERON_TRACK02_US_RAW");
 if(!jp || !us) return 77;
 if(!run(jp,THERON_TRACK02_MD5_JP_BIN,true)||!run(us,THERON_TRACK02_MD5_US_BIN,false)) return 1;
 puts("PASS: authentic JP/US $5BE4/$5BE6 startup lookup"); return 0;
}
