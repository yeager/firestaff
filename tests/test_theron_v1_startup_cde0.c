#include "theron_v1_startup_cde0.h"
#include "theron_v1_startup_cf91.h"
#include "theron_v1_startup_far_entry.h"
#include "theron_v1_startup_far_return.h"
#include "../src/theron/theron_v1_scene_media_internal.h"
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
static uint8_t far_memory[65536];
static uint8_t far_read(void *ctx,uint16_t a) { return ((uint8_t *)ctx)[a]; }
static void far_write(void *ctx,uint16_t a,uint8_t v) { ((uint8_t *)ctx)[a]=v; }
static bool selected_far(const uint8_t *raw,size_t size,const char *md5,bool jp)
{
 TheronV1StartupFarSource src={0};
 if (!theron_v1_startup_far_source_read(raw,size,md5,&src)) return false;
 size_t base=jp?0x81800u:0x82000u;
 uint16_t caller=jp?0xd858u:0xd86bu, wrapper=jp?0x45ddu:0x45e3u;
 memset(far_memory,0,sizeof far_memory); far_memory[0x2000]=0x68;
 if (!scene_media_copy_user(raw,size,md5,base+0x36u,far_memory+0x4036,1) ||
     !scene_media_copy_user(raw,size,md5,base+2u*8192u+(caller&8191u),
       far_memory+caller,5) ||
     !scene_media_copy_user(raw,size,md5,base+(wrapper&8191u),
       far_memory+wrapper,sizeof src.wrapper)) return false;
 const uint8_t frame[]={jp?0x77:0x7d,0x45,jp?0x94:0xa7,0xcc,
    jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,
    jp?0x04:0x07,0x42,0x3f,0x40};
 memcpy(far_memory+0x21f3,frame,sizeof frame);
 TheronV1HostCpuIrqBus bus={.context=far_memory,.read=far_read,.peek=far_read,.write=far_write};
 TheronV1SystemIrq1Cpu cpu={.core={.pc=caller,.sp=0xf2,.p=0},.a=0x82,.x=0x12,.y=0x34};
 uint8_t mpr[]={0xff,0xf8,0x68,0x75,0x69,0x6a,0x6a,0};
 TheronV1StartupFarEntry entry={0};
 for(unsigned i=0;i<sizeof frame;i++) {
  far_memory[0x21f3+i]^=1;
  if (theron_v1_startup_far_entry_step(&src,&entry,&cpu,mpr,&bus)!=THERON_START_FAR_INVALID)
   return false;
  far_memory[0x21f3+i]^=1;
 }
 unsigned steps=0; TheronV1StartupFarResult r;
 do {
  r=theron_v1_startup_far_entry_step(&src,&entry,&cpu,mpr,&bus);
  if(r==THERON_START_FAR_INVALID || ++steps>50) return false;
 } while(r==THERON_START_FAR_STEP);
 if(cpu.core.pc!=(jp?0xcde0u:0xcdeeu) || cpu.core.sp!=0xedu || mpr[6]!=0x6b)
  return false;
 cpu.core.sp+=2; cpu.core.pc=jp?0x4622u:0x4628u;
 TheronV1StartupFarReturn rr;
 do {
  rr=theron_v1_startup_far_return_step(&src,0x6a,&cpu,mpr,&bus);
  if(rr==THERON_START_FRET_INVALID || ++steps>70) return false;
 } while(rr==THERON_START_FRET_STEP);
 return cpu.core.pc==(jp?0xd85du:0xd870u) && cpu.core.sp==0xf2 && mpr[6]==0x6a;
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
 CHECK(selected_far(raw,(size_t)len,md5,jp));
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
 /* The selected scene's equal-type branch calls the same target
  * through a deeper far frame. Reject every damaged byte in that frame. */
 {
  uint8_t selected[]={jp?0x21:0x27,0x46,0x6a,jp?0x5c:0x6f,
      0xd8,jp?0x77:0x7d,0x45,jp?0x94:0xa7,0xcc,
      jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,
      jp?0x04:0x07,0x42,0x3f,0x40};
  bus.mpr[3]=0x75;
  for(unsigned i=0;i<sizeof selected;i++)
   ram[0x100u|(uint8_t)(0xeeu+i)]=selected[i];
  cpu=(TheronV1ColdCpu){pc,0x82,0x10,0x20,0,0xed};
  for(unsigned i=0;i<sizeof selected;i++) {
   unsigned a=0x100u|(uint8_t)(0xeeu+i); ram[a]^=1;
   CHECK(!theron_v1_startup_cde0_step(&bus,&cpu,&cycles,jp) && cpu.pc==pc);
   ram[a]^=1;
  }
  CHECK(theron_v1_startup_cde0_step(&bus,&cpu,&cycles,jp) && cycles==5);
  CHECK(theron_v1_startup_cde0_step(&bus,&cpu,&cycles,jp) && cycles==4 && cpu.pc==pc+54u);
  CHECK(theron_v1_startup_cde0_step(&bus,&cpu,&cycles,jp) && cycles==7 &&
        cpu.pc==(jp?0x4622:0x4628) && cpu.sp==0xefu);
  cpu=(TheronV1ColdCpu){pc,0x82,0x10,0x20,0,0xed};
  ram[jp?0xe1c:0xe1d]=2;
  for(unsigned i=0;i<5;i++) CHECK(theron_v1_startup_cde0_step(&bus,&cpu,&cycles,jp));
  CHECK(cpu.pc==(jp?0x4526:0x452c) && cpu.sp==0xebu);
  cpu.sp+=2; cpu.pc=(uint16_t)(pc+14u);
  for(unsigned i=0;i<5;i++) CHECK(theron_v1_startup_cde0_step(&bus,&cpu,&cycles,jp));
  CHECK(cpu.pc==(jp?0x5ba3:0x5ba5) && cpu.sp==0xebu);
  for(unsigned i=0;i<3;i++) CHECK(theron_v1_startup_cde0_step(&bus,&cpu,&cycles,jp));
  CHECK(cpu.pc==(pc+26u) && cpu.sp==0xedu);
  bus.mpr[3]=0x69;
  ram[jp?0xe1c:0xe1d]=0;
  ram[0x922]=0; ram[0x925]=0;
  word(ram,0xf1,1,jp?0x4621:0x4627); ram[0x1f4]=0x6a;
  word(ram,0xf1,4,jp?0xcc14:0xcc27);
  word(ram,0xf1,6,jp?0x4577:0x457d); word(ram,0xf1,8,jp?0x4621:0x4627);
  ram[0x1fb]=0x69; word(ram,0xf1,11,jp?0x4204:0x4207); word(ram,0xf1,13,0x403f);
  cpu=(TheronV1ColdCpu){pc,0x82,0x10,0x20,0,0xf1};
 }
 /* The selected scene's range call retains its full far parent.
  * Check the accepted interval and both rejection branches. */
 {
  const uint8_t frame[]={jp?0x77:0x7d,0x45,jp?0x94:0xa7,0xcc,
      jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,
      jp?0x04:0x07,0x42,0x3f,0x40};
  bus.mpr[6]=0x6a; bus.mpr[3]=0x75;
  memcpy(ram+0x1f3,frame,sizeof frame);
  for(unsigned i=0;i<sizeof frame;i++) {
   cpu=(TheronV1ColdCpu){jp?0xd85d:0xd870,0,0,0,0,0xf2};
   ram[0x1f3+i]^=1;
   CHECK(!theron_v1_startup_selected_range_step(&bus,&cpu,jp,&cycles));
   ram[0x1f3+i]^=1;
  }
  const unsigned code_offsets[]={2u*8192u+((jp?0xd85du:0xd870u)&8191u),
      (jp?0x58e4u:0x58e6u)&8191u,(jp?0x58c6u:0x58c8u)&8191u};
  for(unsigned i=0;i<sizeof code_offsets/sizeof code_offsets[0];i++) {
   cpu=(TheronV1ColdCpu){jp?0xd85d:0xd870,0,0,0,0,0xf2};
   cd[code_offsets[i]]^=1;
   CHECK(!theron_v1_startup_selected_range_step(&bus,&cpu,jp,&cycles));
   cd[code_offsets[i]]^=1;
  }
  for(unsigned input=13;input<=16;input++) {
   ram[0xb9]=(uint8_t)input;
   cpu=(TheronV1ColdCpu){jp?0xd85d:0xd870,0,0,0,0,0xf2};
   CHECK(theron_v1_startup_selected_range_step(&bus,&cpu,jp,&cycles) &&
         cycles==4 && cpu.a==input);
   CHECK(theron_v1_startup_selected_range_step(&bus,&cpu,jp,&cycles) &&
         cycles==7 && cpu.pc==(jp?0x58e4:0x58e6) && cpu.sp==0xf0);
   CHECK(ram[0x1f1]==(jp?0x61:0x74) && ram[0x1f2]==0xd8);
   ram[0x1f1]^=1;
   CHECK(!theron_v1_startup_selected_range_step(&bus,&cpu,jp,&cycles));
   ram[0x1f1]^=1;
   unsigned steps=0;
   while(cpu.sp==0xf0 && steps++<20)
    CHECK(theron_v1_startup_selected_range_step(&bus,&cpu,jp,&cycles) && cycles);
   CHECK(cpu.sp==0xf2 && cpu.pc==(jp?0xd862:0xd875) &&
         cpu.a==(input==14u || input==15u ? 1u:0u));
   CHECK(theron_v1_startup_selected_range_step(&bus,&cpu,jp,&cycles) &&
         cpu.pc==(input==14u || input==15u ? (jp?0xd864:0xd877):(jp?0xd86d:0xd880)) &&
         cycles==(input==14u || input==15u ? 2u:4u));
  }
  bus.mpr[6]=0x6b; bus.mpr[3]=0x69;
  word(ram,0xf1,1,jp?0x4621:0x4627); ram[0x1f4]=0x6a;
  word(ram,0xf1,4,jp?0xcc14:0xcc27);
  word(ram,0xf1,6,jp?0x4577:0x457d); word(ram,0xf1,8,jp?0x4621:0x4627);
  ram[0x1fb]=0x69; word(ram,0xf1,11,jp?0x4204:0x4207); word(ram,0xf1,13,0x403f);
  cpu=(TheronV1ColdCpu){pc,0x82,0x10,0x20,0,0xf1};
 }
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
