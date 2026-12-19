#include "theron_v1_startup_46f9_caller.h"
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
 word(ram,0xef,1,jp?0x4577:0x457d); word(ram,0xef,3,jp?0x4621:0x4627);
 ram[0x1f4]=0x6a; word(ram,0xef,6,jp?0xcc1c:0xcc2f);
 word(ram,0xef,8,jp?0x4577:0x457d); word(ram,0xef,10,jp?0x4621:0x4627);
 ram[0x1fb]=0x69; word(ram,0xef,13,jp?0x4204:0x4207); word(ram,0xef,15,0x403f);
 uint16_t pc=jp?0xcc9e:0xccac; unsigned cycles=0;
 TheronV1ColdCpu cpu={pc,0,0,0,0,0xef};
 for(unsigned i=0;i<16;i++) {
  unsigned a=0x100u|(uint8_t)(0xf0u+i); ram[a]^=1;
  CHECK(!theron_v1_startup_46f9_caller_step(&bus,&cpu,&cycles,jp) && cpu.pc==pc);
  ram[a]^=1;
 }
 /* Zero branch calls $4C3C/$4C42 with a real JSR frame. */
 CHECK(theron_v1_startup_46f9_caller_step(&bus,&cpu,&cycles,jp) && cycles==5);
 CHECK(theron_v1_startup_46f9_caller_step(&bus,&cpu,&cycles,jp) && cycles==5);
 CHECK(theron_v1_startup_46f9_caller_step(&bus,&cpu,&cycles,jp) && cpu.pc==pc+8);
 CHECK(theron_v1_startup_46f9_caller_step(&bus,&cpu,&cycles,jp) && cpu.a==0);
 CHECK(theron_v1_startup_46f9_caller_step(&bus,&cpu,&cycles,jp) &&
  cpu.pc==(jp?0x4c3c:0x4c42) && cpu.sp==0xed && cycles==7);
 CHECK(ram[0x1ee]==(jp?0xa9:0xb7) && ram[0x1ef]==0xcc);
 cpu.pc=pc+12; cpu.sp=0xef; /* Simulated external owner has returned. */
 CHECK(theron_v1_startup_46f9_caller_step(&bus,&cpu,&cycles,jp) && cycles==4);
 CHECK(theron_v1_startup_46f9_caller_step(&bus,&cpu,&cycles,jp) && cpu.pc==0x4578+(jp?0:6) && cpu.sp==0xf1);
 /* Nonzero branch, then the $5B60/$5B62 return and $5DD3/$5DD5 call. */
 cpu=(TheronV1ColdCpu){pc,0,0,0,0,0xef}; ram[jp?0x977:0x978]=1;
 for(unsigned i=0;i<7;i++) CHECK(theron_v1_startup_46f9_caller_step(&bus,&cpu,&cycles,jp));
 CHECK(cpu.pc==(jp?0x5b60:0x5b62) && cpu.sp==0xed && ram[0xb8]==1);
 cpu.pc=pc+24; cpu.sp=0xef; cpu.a=0x44; ram[0x36]=0; ram[0x14]=0; ram[0x15]=0x22; ram[0x202]=1;
 for(unsigned i=0;i<20 && cpu.pc!=(jp?0x5dd3:0x5dd5);i++) CHECK(theron_v1_startup_46f9_caller_step(&bus,&cpu,&cycles,jp));
 CHECK(cpu.pc==(jp?0x5dd3:0x5dd5) && cpu.sp==0xed && ram[0xb9]==0x44);
 ok=true;
done:
 if(f) fclose(f); free(raw); free(ram); free(cd); return ok;
}
int main(void)
{
 const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*us=getenv("FIRESTAFF_THERON_TRACK02_US_RAW");
 if(!jp || !us) return 77;
 if(!run(jp,THERON_TRACK02_MD5_JP_BIN,true)||!run(us,THERON_TRACK02_MD5_US_BIN,false)) return 1;
 puts("PASS: authentic JP/US $46F9 caller branches"); return 0;
}
