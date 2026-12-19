#include "theron_v1_startup_far_return.h"
#include "theron_v1_scene_cold_host.h"
#include "theron_v1_track02.h"
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
static uint8_t rd(void *ctx,uint16_t a)
{ uint8_t v=0; assert(theron_v1_scene_cold_bus_read(ctx,a,&v)); return v; }
static void wr(void *ctx,uint16_t a,uint8_t v)
{ assert(theron_v1_scene_cold_bus_write(ctx,a,v)); }
static void word(uint8_t *ram,uint8_t sp,unsigned off,uint16_t v)
{
 ram[0x100u|(uint8_t)(sp+off)]=(uint8_t)v;
 ram[0x100u|(uint8_t)(sp+off+1)]=(uint8_t)(v>>8);
}
static void run(const char *path,const char *md5,bool jp)
{
 FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
 long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
 uint8_t *track=malloc((size_t)len); assert(track && fread(track,1,len,f)==(size_t)len); fclose(f);
 TheronV1StartupFarSource source; assert(theron_v1_startup_far_source_read(track,len,md5,&source));
 uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0}; assert(ram && cd);
 size_t base=jp?0x81800u:0x82000u;
 for(unsigned i=0;i<5u*8192u;i++) {
  size_t u=base+i,raw=(u/2048u)*2352u+16u+u%2048u;
  assert(raw<(size_t)len); cd[i]=track[raw];
 }
 TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,.cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
 TheronV1SceneColdMappedBus bus;
 uint8_t mpr[]={0xff,0xf8,0x68,0x6b,0x69,0x6a,0x6b,0};
 assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 TheronV1HostCpuIrqBus io={.context=&bus,.read=rd,.peek=rd,.write=wr};
 ram[0]=0x68; word(ram,0xed,1,jp?0xccd6:0xcce4);
 word(ram,0xed,3,jp?0x4577:0x457d); word(ram,0xed,5,jp?0x4621:0x4627);
 ram[0x1f4]=0x6a; word(ram,0xed,8,jp?0xcc1c:0xcc2f);
 word(ram,0xed,10,jp?0x4577:0x457d); word(ram,0xed,12,jp?0x4621:0x4627);
 ram[0x1fb]=0x69; word(ram,0xed,15,jp?0x4204:0x4207); word(ram,0xed,17,0x403f);
 TheronV1SystemIrq1Cpu cpu={0}; cpu.core.pc=jp?0x5dd3:0x5dd5; cpu.core.sp=0xed;
 TheronV1StartupFarEntry state={0};
 for(unsigned i=0;i<18;i++) {
  unsigned a=0x100u|(uint8_t)(0xeeu+i); ram[a]^=1;
  assert(theron_v1_startup_far_entry_step(&source,&state,&cpu,bus.mpr,&io)==THERON_START_FAR_INVALID);
  assert(!state.active && cpu.core.sp==0xed); ram[a]^=1;
 }
 TheronV1StartupFarResult r=THERON_START_FAR_STEP;
 for(unsigned i=0;i<120 && r==THERON_START_FAR_STEP;i++) {
  assert(theron_v1_startup_far_entry_cycles_p(cpu.core.pc,jp,cpu.core.p)>0);
  r=theron_v1_startup_far_entry_step(&source,&state,&cpu,bus.mpr,&io);
 }
 assert(r==THERON_START_FAR_CALLEE && cpu.core.pc==(jp?0x49b4:0x49ba) &&
        cpu.core.sp==0xe8 && bus.mpr[6]==0x6b);
 assert(rd(&bus,0x21e9)==(jp?0x21:0x27) && rd(&bus,0x21ea)==0x46 &&
        rd(&bus,0x21eb)==0x6b && rd(&bus,0x21ec)==(jp?0xd7:0xd9) &&
        rd(&bus,0x21ed)==0x5d);
 /* The callee maps MPR6 from $6B to $69 before returning.
  * Simulate its RTS while preserving the real adjusted far frame. */
 bus.mpr[6]=0x69;
 cpu.core.sp=0xea; cpu.core.pc=jp?0x4622:0x4628;
 TheronV1StartupFarReturn q=THERON_START_FRET_STEP;
 for(unsigned i=0;i<5 && q==THERON_START_FRET_STEP;i++)
  q=theron_v1_startup_far_return_step(&source,0x6b,&cpu,bus.mpr,&io);
 assert(q==THERON_START_FRET_CALLER && cpu.core.pc==(jp?0x5dd8:0x5dda) &&
        cpu.core.sp==0xed && bus.mpr[6]==0x6b);
 assert(theron_v1_startup_sprite_resume_step(jp,&cpu,&io) &&
        cpu.core.pc==(jp?0xccd7:0xcce5) && cpu.core.sp==0xef);
 free(track);free(ram);free(cd);
}
int main(void)
{
 const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
 if(!jp || !us) return 77;
 run(jp,THERON_TRACK02_MD5_JP_BIN,true); run(us,THERON_TRACK02_MD5_US_BIN,false);
 puts("PASS: authentic JP/US selector-zero far wrapper"); return 0;
}
