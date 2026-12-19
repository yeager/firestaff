#include "theron_v1_startup_cde0.h"
#include "theron_v1_track02.h"
#include "theron_v1_dungeon_handoff.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
 uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x6b,0x6b,0};
 TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdMappedBus bus;
 CHECK(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 word(ram,0xf1,1,jp?0x4621:0x4627); ram[0x1f4]=0x6a;
 word(ram,0xf1,4,jp?0xcc14:0xcc27);
 word(ram,0xf1,6,jp?0x4577:0x457d); word(ram,0xf1,8,jp?0x4621:0x4627);
 ram[0x1fb]=0x69; word(ram,0xf1,11,jp?0x4204:0x4207); word(ram,0xf1,13,0x403f);
 uint16_t pc=jp?0xcde0:0xcdee;
 TheronV1ColdCpu cpu={pc,0x82,0x10,0x20,0,0xf1}; unsigned cycles=0;
 for(unsigned i=0;i<14;i++) {
  unsigned a=0x100u|(uint8_t)(0xf2u+i); ram[a]^=1;
  CHECK(!theron_v1_startup_cde0_step(&bus,&cpu,&cycles,jp) && cpu.pc==pc);
  ram[a]^=1;
 }
 for(unsigned i=0;i<55;i++) {
  unsigned a=(jp?0x6de0u:0x6deeu)+i; cd[a]^=1;
  CHECK(!theron_v1_startup_cde0_step(&bus,&cpu,&cycles,jp) && cpu.pc==pc);
  cd[a]^=1;
 }
 bus.mpr[6]=0x6a; CHECK(!theron_v1_startup_cde0_step(&bus,&cpu,&cycles,jp));
 bus.mpr[6]=0x6b;
 /* Zero slot branches directly to RTS. */
 CHECK(theron_v1_startup_cde0_step(&bus,&cpu,&cycles,jp) && cycles==5 && (cpu.p&2));
 CHECK(theron_v1_startup_cde0_step(&bus,&cpu,&cycles,jp) && cycles==4 && cpu.pc==pc+54u);
 CHECK(theron_v1_startup_cde0_step(&bus,&cpu,&cycles,jp) && cycles==7 &&
       cpu.pc==(jp?0x4622:0x4628) && cpu.sp==0xf3);
 /* Nonzero slot, then an explicitly constructed return from the wait.
  * The timed wait itself is tested by the boot bridge. */
 cpu=(TheronV1ColdCpu){pc,0x82,0x10,0x20,0,0xf1};
 ram[jp?0xe1c:0xe1d]=2;
 for(unsigned i=0;i<5;i++) CHECK(theron_v1_startup_cde0_step(&bus,&cpu,&cycles,jp));
 CHECK(cpu.pc==(jp?0x4526:0x452c) && cpu.sp==0xef && cycles==7);
 CHECK(ram[0x922]==1 && ram[0x925]==1);
 CHECK(ram[0x1f0]==(jp?0xed:0xfb) && ram[0x1f1]==0xcd);
 cpu.sp+=2; cpu.pc=(uint16_t)(pc+14u);
 for(unsigned i=0;i<5;i++) CHECK(theron_v1_startup_cde0_step(&bus,&cpu,&cycles,jp));
 CHECK(cpu.pc==(jp?0x5ba3:0x5ba5) && cpu.sp==0xef && cpu.x==1 && cpu.a==0x90);
 CHECK(theron_v1_startup_cde0_step(&bus,&cpu,&cycles,jp) && cycles==5);
 CHECK(theron_v1_startup_cde0_step(&bus,&cpu,&cycles,jp) && cycles==5);
 CHECK(ram[jp?0x970:0x971]==0x90);
 CHECK(theron_v1_startup_cde0_step(&bus,&cpu,&cycles,jp) && cpu.pc==pc+26u && cpu.sp==0xf1);
 CHECK(theron_v1_startup_cde0_step(&bus,&cpu,&cycles,jp) && cpu.pc==(jp?0x5d50:0x5d52) && cpu.sp==0xef);
 /* Construct the actual $6A caller frame after the far return. */
 bus.mpr[6]=0x6a;
 word(ram,0xf6,1,jp?0x4577:0x457d); word(ram,0xf6,3,jp?0x4621:0x4627);
 ram[0x1fb]=0x69; word(ram,0xf6,6,jp?0x4204:0x4207); word(ram,0xf6,8,0x403f);
 cpu=(TheronV1ColdCpu){jp?0xcc0e:0xcc21,0,0,0,0,0xf6};
 CHECK(theron_v1_startup_cde0_caller_step(&bus,&cpu,&cycles,jp) &&
       cycles==4 && cpu.pc==(jp?0xcc1d:0xcc30));
 cpu.pc=jp?0xcc15:0xcc28; ram[0xda]=3;
 CHECK(theron_v1_startup_cde0_caller_step(&bus,&cpu,&cycles,jp) && cpu.x==3 && cycles==4);
 CHECK(theron_v1_startup_cde0_caller_step(&bus,&cpu,&cycles,jp) && cpu.x==2 &&
       cpu.pc==(jp?0xcc18:0xcc2b) && cycles==2);
 /* The third far return resumes the foreground coordinate calculation.
  * Follow its actual JSR into the bank-$68 direction helper. */
 for(unsigned dir=0;dir<4;dir++) {
  cpu=(TheronV1ColdCpu){jp?0xcc1d:0xcc30,0,0,0,0,0xf6};
  ram[0x40]=0x10; ram[0x41]=0x20; ram[0x3f]=(uint8_t)dir;
  static const unsigned tail_cycles[]={4,4,4,2,2,2,4,4,7};
  for(unsigned i=0;i<sizeof tail_cycles/sizeof tail_cycles[0];i++)
   CHECK(theron_v1_startup_cde0_caller_step(&bus,&cpu,&cycles,jp) &&
         cycles==tail_cycles[i]);
  CHECK(cpu.pc==(jp?0x50af:0x50b4) && cpu.sp==0xf4 &&
        ram[0xb8]==((dir+2u)&3u));
  ram[0x1f5]^=1;
  CHECK(!theron_v1_startup_cde0_neighbor_step(&bus,&cpu,&cycles,jp));
  ram[0x1f5]^=1;
  unsigned at=((jp?0x50afu:0x50b4u)&8191u);
  cd[at]^=1;
  CHECK(!theron_v1_startup_cde0_neighbor_step(&bus,&cpu,&cycles,jp));
  cd[at]^=1;
  static const unsigned child_cycles[]={4,4,2,5,2,4,4,2,5,2,4,4,2,7};
  for(unsigned i=0;i<sizeof child_cycles/sizeof child_cycles[0];i++)
   CHECK(theron_v1_startup_cde0_neighbor_step(&bus,&cpu,&cycles,jp) &&
         cycles==child_cycles[i]);
  static const uint8_t dx[]={0,1,0,255},dy[]={255,0,1,0};
  CHECK(cpu.pc==(jp?0xcc2f:0xcc42) && cpu.sp==0xf6 &&
        cpu.x==(uint8_t)(0x10+dx[dir]) && cpu.y==(uint8_t)(0x20+dy[dir]));
  /* The following real JSR uses the shared scene-reference owner. */
  CHECK(theron_v1_startup_cde0_caller_step(&bus,&cpu,&cycles,jp) &&
        cycles==7 && cpu.pc==(jp?0x5034:0x5039) && cpu.sp==0xf4);
  CHECK(ram[0x1f5]==(jp?0x31:0x44) && ram[0x1f6]==0xcc);
 }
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
 puts("PASS: authentic JP/US $6B:CDE0/$CDEE startup child"); return 0;
}
