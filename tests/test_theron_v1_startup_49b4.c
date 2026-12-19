#include "theron_v1_startup_49b4.h"
#include "theron_v1_track02.h"
#include "theron_v1_dungeon_handoff.h"
#include <stdio.h>
#include <stdlib.h>
#define CHECK(x) do { if(!(x)) { fprintf(stderr,"line %d: %s\n",__LINE__,#x); goto done; } } while(0)
static void word(uint8_t *ram,uint8_t sp,unsigned off,uint16_t v)
{
 ram[0x100u|(uint8_t)(sp+off)]=(uint8_t)v;
 ram[0x100u|(uint8_t)(sp+off+1)]=(uint8_t)(v>>8);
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
 for(unsigned i=0;i<14u*8192u;i++) {
  size_t off=base+i,physical=(off/2048u)*2352u+16u+off%2048u;
  CHECK(physical<(size_t)len); cd[i]=raw[physical];
 }
 uint8_t mpr[]={0xff,0xf8,0x68,0x6b,0x69,0x6a,0x6b,0};
 TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdMappedBus bus;
 CHECK(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 ram[0]=0x68; unsigned operand=jp?0x620u:0x626u;
 cd[operand]=jp?0xb4:0xba; cd[operand+1]=0x49;
 word(ram,0xe8,1,jp?0x4621:0x4627); ram[0x1eb]=0x6b;
 word(ram,0xe8,4,jp?0x5dd7:0x5dd9); word(ram,0xe8,6,jp?0xccd6:0xcce4);
 word(ram,0xe8,8,jp?0x4577:0x457d); word(ram,0xe8,10,jp?0x4621:0x4627);
 ram[0x1f4]=0x6a; word(ram,0xe8,13,jp?0xcc1c:0xcc2f);
 word(ram,0xe8,15,jp?0x4577:0x457d); word(ram,0xe8,17,jp?0x4621:0x4627);
 ram[0x1fb]=0x69; word(ram,0xe8,20,jp?0x4204:0x4207); word(ram,0xe8,22,0x403f);
 uint16_t pc=jp?0x49b4:0x49ba; TheronV1ColdCpu cpu={pc,0x10,0x28,0x41,0,0xe8};
 unsigned cycles=0;
 for(unsigned i=0;i<23;i++) {
  unsigned a=0x100u|(uint8_t)(0xe9u+i); ram[a]^=1;
  CHECK(!theron_v1_startup_49b4_step(&bus,&cpu,&cycles,jp) && cpu.pc==pc); ram[a]^=1;
 }
 for(unsigned i=0;i<48;i++) {
  unsigned a=(jp?0x9b4u:0x9bau)+i; cd[a]^=1;
  CHECK(!theron_v1_startup_49b4_step(&bus,&cpu,&cycles,jp) && cpu.pc==pc); cd[a]^=1;
 }
 /* Both sentinel paths return through the live far frame. */
 for(unsigned i=0;i<2;i++) {
  cpu=(TheronV1ColdCpu){pc,i?0xff:0x5c,0x28,0,0,0xe8};
  CHECK(theron_v1_startup_49b4_step(&bus,&cpu,&cycles,jp));
  if(i) {
   CHECK(theron_v1_startup_49b4_step(&bus,&cpu,&cycles,jp) && cycles==2);
   CHECK(theron_v1_startup_49b4_step(&bus,&cpu,&cycles,jp));
  }
  CHECK(theron_v1_startup_49b4_step(&bus,&cpu,&cycles,jp) && cycles==4 && cpu.pc==pc+0x55);
  CHECK(theron_v1_startup_49b4_step(&bus,&cpu,&cycles,jp) && cycles==7 &&
        cpu.pc==(jp?0x4622:0x4628) && cpu.sp==0xea);
 }
 cpu=(TheronV1ColdCpu){pc,0x10,0x28,0x41,0,0xe8};
 unsigned count=0; bool mapped=false;
 while(cpu.pc!=(jp?0x4505:0x450b) && count++<100) {
  uint16_t before=cpu.pc;
  CHECK(theron_v1_startup_49b4_step(&bus,&cpu,&cycles,jp) && cycles>0);
  if(before==(jp?0x44ec:0x44f2)) { CHECK(bus.mpr[3]==0x75); mapped=true; }
 }
 CHECK(count<100 && mapped && cpu.sp==0xe4 && cpu.x==0x28 && cpu.y==0x10);
 CHECK(cd[jp?0x9e4:0x9ea]==cd[0x1a000u+((jp?0x770fu:0x7666u)&8191u)+0x10u]);
 CHECK(cd[jp?0x9e5:0x9eb]==cd[0x1a000u+((jp?0x777fu:0x76d6u)&8191u)+0x10u]);
 CHECK(cd[jp?0x9e6:0x9ec]==cd[0x1a000u+((jp?0x77efu:0x7746u)&8191u)+0x10u]);
 cpu.pc=pc+0x2d; cpu.sp=0xe6; /* Return from separately owned $4505/$450B. */
 CHECK(!theron_v1_startup_49b4_step(&bus,&cpu,&cycles,jp));
 CHECK(theron_v1_scene_cold_bus_set_mpr(&bus,6,0x69));
 CHECK(theron_v1_startup_49b4_step(&bus,&cpu,&cycles,jp) && cycles==7 && cpu.pc==0xc1df);
 ok=true;
done:
 if(f) fclose(f); free(raw); free(ram); free(cd); return ok;
}
int main(void)
{
 const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
 if(!jp || !us) return 77;
 if(!run(jp,THERON_TRACK02_MD5_JP_BIN,true)||!run(us,THERON_TRACK02_MD5_US_BIN,false)) return 1;
 puts("PASS: authentic JP/US $49B4/$49BA startup target"); return 0;
}
