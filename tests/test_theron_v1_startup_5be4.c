#include "theron_v1_startup_5be4.h"
#include "theron_v1_startup_reference_scene_entry.h"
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
 /* Selected-scene call uses a distinct saved frame and MPR6. The
  * external $53EF/$5434 returns below are explicitly constructed. */
 bus.mpr[3]=0x74; bus.mpr[6]=0x6a;
 ram[0x36]=ram[0x37]=0xff;
 word(ram,0xf0,1,jp?0xd820:0xd833);
 word(ram,0xf0,3,jp?0x4577:0x457d);
 word(ram,0xf0,5,jp?0xcc94:0xcca7);
 word(ram,0xf0,7,jp?0x4577:0x457d);
 word(ram,0xf0,9,jp?0x4621:0x4627);
 ram[0x1fb]=0x69; word(ram,0xf0,12,jp?0x4204:0x4207);
 word(ram,0xf0,14,0x403f);
 ram[0x36]=ram[0x37]=0xff;
 cpu=(TheronV1ColdCpu){pc,0,0,0,0,0xf0};
 for(unsigned i=0xf1;i<=0xff;i++) {
  ram[0x100u+i]^=1;
  CHECK(!theron_v1_startup_5be4_step(&bus,&cpu,&cycles,jp) && cpu.pc==pc);
  ram[0x100u+i]^=1;
 }
 count=0;
 while(cpu.pc!=(jp?0xd821:0xd834) && count++<30) {
  if(!theron_v1_startup_5be4_step(&bus,&cpu,&cycles,jp)) {
   fprintf(stderr,"jp=%d pc=%04x sp=%02x count=%u\n",jp,cpu.pc,cpu.sp,count); CHECK(false);
  }
 }
 CHECK(count<30 && cpu.a==0xff && cpu.sp==0xf2 && cycles==7);
 cpu=(TheronV1ColdCpu){pc,0,0,0,0,0xf0};
 ram[0x36]=1; count=0;
 while(cpu.pc!=(jp?0x53ef:0x53f1) && count++<30)
  CHECK(theron_v1_startup_5be4_step(&bus,&cpu,&cycles,jp));
 CHECK(count<30 && cpu.sp==0xec && cycles==7);
 cpu.pc=sub+15; cpu.sp=0xee; cpu.a=1;
 CHECK(theron_v1_startup_5be4_step(&bus,&cpu,&cycles,jp));
 CHECK(theron_v1_startup_5be4_step(&bus,&cpu,&cycles,jp));
 CHECK(theron_v1_startup_5be4_step(&bus,&cpu,&cycles,jp) && cpu.pc==(jp?0x5434:0x5436));
 cpu.pc=sub+22; cpu.sp=0xee; ram[0x14]=0; ram[0x15]=0x22;
 ram[0x200]=0; ram[0x3f]=3; count=0;
 while(cpu.pc!=(jp?0x5c70:0x5c72) && count++<30)
  CHECK(theron_v1_startup_5be4_step(&bus,&cpu,&cycles,jp));
 CHECK(count<30 && cpu.sp==0xf0 && ram[0x8a]==3);
 /* The selected JMP tail retains the scene frame through LDA/RTS. */
 TheronV1ColdCpu tail_cpu=cpu;
 for(unsigned i=1;i<=15;i++) {
  unsigned a=0x100u|(uint8_t)(cpu.sp+i); ram[a]^=1;
  CHECK(!theron_v1_startup_5be4_step(&bus,&cpu,&cycles,jp) && cpu.pc==tail_cpu.pc);
  ram[a]^=1;
 }
 unsigned tail=(jp?0x1c70u:0x1c72u);
 for(unsigned i=0;i<3;i++) {
  cd[tail+i]^=1;
  CHECK(!theron_v1_startup_5be4_step(&bus,&cpu,&cycles,jp));
  cd[tail+i]^=1;
 }
 CHECK(theron_v1_startup_5be4_step(&bus,&cpu,&cycles,jp) &&
  cpu.pc==(jp?0x5c72:0x5c74) && cpu.a==3 && cycles==4 && cpu.sp==0xf0);
 CHECK(theron_v1_startup_5be4_step(&bus,&cpu,&cycles,jp) &&
  cpu.pc==(jp?0xd821:0xd834) && cpu.sp==0xf2 && cycles==7);
 /* Continue the actual selected RTS into the scene until its next far JSR. */
 ram[0xb7]=0x42; ram[0xdb]=0x42; ram[0xbb]=0x23; ram[0xba]=0x34;
 unsigned resume_steps=0;
 while(cpu.pc!=(jp?0x45dd:0x45e3) && resume_steps++<20) {
  CHECK(theron_v1_startup_reference_scene_entry_step(&bus,&cpu,&cycles,jp));
  CHECK(cycles);
 }
 CHECK(resume_steps<20 && cpu.sp==0xf0 && cycles==7);
 CHECK(ram[0xb9]==3 && ram[0xb8]==1 && ram[0x8a]==3 && ram[0x8b]==1);
 CHECK(ram[0x1f1]==(uint8_t)(jp?0xd83b:0xd84e) &&
       ram[0x1f2]==(uint8_t)((jp?0xd83bu:0xd84eu)>>8));
 word(ram,0xf0,1,jp?0xd820:0xd833);


 /* Execute both nested calls using the source tile executor. */
 TheronV1NativeSceneTileHelperSource tile;
 CHECK(theron_v1_native_scene_tile_helper_read(raw,(size_t)len,md5,&tile));
 cpu=(TheronV1ColdCpu){pc,0,0,0,0,0xf0};
 ram[0x36]=1; ram[0x37]=0x1c; ram[0x14]=0x40; ram[0x15]=0x22;
 ram[0x240]=0x37; count=0;
 while(cpu.pc!=(jp?0x53ef:0x53f1) && count++<30)
  CHECK(theron_v1_startup_5be4_step(&bus,&cpu,&cycles,jp));
 CHECK(count<30 && cpu.sp==0xec && theron_v1_startup_5be4_child_frame(&bus,&cpu,jp));
 for(unsigned i=1;i<=19;i++) {
  unsigned a=0x100u|(uint8_t)(cpu.sp+i); ram[a]^=1;
  CHECK(!theron_v1_startup_5be4_child_frame(&bus,&cpu,jp)); ram[a]^=1;
 }
 count=0;
 while(cpu.pc!=(jp?0x5bd5:0x5bd7) && count++<80) {
  TheronV1NativeSceneTileHelperResult r=theron_v1_native_scene_tile_helper_step(&tile,&bus,&cpu,&cycles);
  CHECK(r!=THERON_NATIVE_TILE_HELPER_INVALID && cycles);
 }
 CHECK(count<80 && cpu.sp==0xee);
 count=0;
 while(cpu.pc!=(jp?0x5434:0x5436) && count++<10) {
  if(!theron_v1_startup_5be4_step(&bus,&cpu,&cycles,jp)) {
   fprintf(stderr,"jp=%d pc=%04x sp=%02x mpr3=%02x a=%02x\n",jp,cpu.pc,cpu.sp,bus.mpr[3],cpu.a); CHECK(false);
  }
 }
 CHECK(count<10 && cpu.sp==0xec && theron_v1_startup_5be4_child_frame(&bus,&cpu,jp));
 /* The project helper maps System Card bank $0D before its
  * first table read. This media-only fixture stops at that read. */
 count=0;
 while(cpu.pc!=(jp?0x543a:0x543c) && count++<40) {
  TheronV1NativeSceneTileHelperResult r=theron_v1_native_scene_tile_helper_step(&tile,&bus,&cpu,&cycles);
  CHECK(r!=THERON_NATIVE_TILE_HELPER_INVALID && cycles);
 }
 CHECK(count<40 && cpu.sp==0xec && bus.mpr[3]==0x0d);
 bus.mpr[3]=0x67;
 CHECK(!theron_v1_startup_5be4_step(&bus,&cpu,&cycles,jp));

 /* A selected $0B lookup reaches the compare chain with the scene and
  * gateway frames intact. Check each executed instruction against the
  * authenticated track, including its branch timing and final RTS. */
 bus.mpr[3]=0x74; bus.mpr[6]=0x6a;
 word(ram,0xf0,1,jp?0xd820:0xd833);
 word(ram,0xf0,3,jp?0x4577:0x457d);
 word(ram,0xf0,5,jp?0xcc94:0xcca7);
 word(ram,0xf0,7,jp?0x4577:0x457d);
 word(ram,0xf0,9,jp?0x4621:0x4627);
 ram[0x1fb]=0x69; word(ram,0xf0,12,jp?0x4204:0x4207);
 word(ram,0xf0,14,0x403f);
 uint16_t branch=jp?0x5c1f:0x5c21;
 cpu=(TheronV1ColdCpu){branch,0x0b,0x31,0x42,1,0xf0};
 ram[0x8a]=0x0b;
 const unsigned offsets[]={0,2,14,16,20,22,26,28,40,42,46,48,
                            52,54,58,60,64,66,70,72,81,83};
 const unsigned timing[]={2,4,2,4,2,4,2,4,2,4,2,4,
                          2,4,2,4,2,4,2,4,4,7};
 for(unsigned k=0;k<sizeof offsets/sizeof offsets[0];k++) {
  CHECK(cpu.pc==(uint16_t)(branch+offsets[k]));
  unsigned addr=(unsigned)(cpu.pc-0x4000u);
  cd[addr]^=1;
  CHECK(!theron_v1_startup_5be4_step(&bus,&cpu,&cycles,jp));
  cd[addr]^=1;
  for(unsigned j=1;j<=15;j++) {
   unsigned a=0x100u|(uint8_t)(cpu.sp+j); ram[a]^=1;
   CHECK(!theron_v1_startup_5be4_step(&bus,&cpu,&cycles,jp)); ram[a]^=1;
  }
  CHECK(theron_v1_startup_5be4_step(&bus,&cpu,&cycles,jp) && cycles==timing[k]);
 }
 CHECK(cpu.pc==(jp?0xd821:0xd834) && cpu.sp==0xf2 && cpu.a==0x0b &&
       cpu.x==0x31 && cpu.y==0x42 && ram[0x8a]==0x0b);
 /* A different type may call a separately owned helper. The real JSR
  * frame is pushed before handing off. */
 cpu=(TheronV1ColdCpu){branch,0x0e,0,0,0,0xf0};
 CHECK(theron_v1_startup_5be4_step(&bus,&cpu,&cycles,jp) && cycles==2 && (cpu.p&2u));
 CHECK(theron_v1_startup_5be4_step(&bus,&cpu,&cycles,jp) && cycles==2);
 CHECK(theron_v1_startup_5be4_step(&bus,&cpu,&cycles,jp) &&
  cpu.pc==(jp?0x5287:0x528c) && cpu.sp==0xee && cycles==7);
 CHECK(ram[0x1ef]==(uint8_t)(branch+6u) && ram[0x1f0]==(uint8_t)((branch+6u)>>8));
 ok=true;
done:
 if(f) fclose(f);
 free(raw);
 free(ram);
 free(cd);
 return ok;
}
int main(void)
{
 const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*us=getenv("FIRESTAFF_THERON_TRACK02_US_RAW");
 if(!jp || !us) return 77;
 if(!run(jp,THERON_TRACK02_MD5_JP_BIN,true)||!run(us,THERON_TRACK02_MD5_US_BIN,false)) return 1;
 puts("PASS: authentic JP/US $5BE4/$5BE6 startup lookup"); return 0;
}
