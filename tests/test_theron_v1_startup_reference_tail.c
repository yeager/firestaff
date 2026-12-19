#include "theron_v1_startup_cde0.h"
#include "theron_v1_native_scene_tile_helper.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define C(x) do { if(!(x)) { fprintf(stderr,"line %d: %s pc=%04x sp=%02x\n", \
 __LINE__,#x,cpu.pc,cpu.sp); return false; } } while(0)
static void w(uint8_t *ram,uint8_t sp,unsigned off,uint16_t v)
{ ram[0x100u|(uint8_t)(sp+off)]=(uint8_t)v;
 ram[0x100u|(uint8_t)(sp+off+1u)]=(uint8_t)(v>>8); }
static bool run(const char *path,bool jp)
{
 TheronV1ColdCpu cpu={0}; unsigned n=0;
 uint8_t ram[8192]={0},cd[262144]={0},backup[2048]={0};
 FILE *f=fopen(path,"rb"); C(f);
 for(unsigned bank=0;bank<3;bank+=2) for(unsigned i=0;i<8192;i++) {
  size_t o=(jp?0x81800u:0x82000u)+bank*8192u+i;
  C(!fseek(f,(long)(o/2048u*2352u+16u+o%2048u),SEEK_SET));
  int v=fgetc(f); C(v!=EOF); cd[bank*8192u+i]=(uint8_t)v;
 }
 fclose(f);
 uint8_t mpr[]={0xff,0xf8,0x68,0x75,0x72,0x87,0x6a,0};
 TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,sizeof cd,backup,sizeof backup,
  NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdMappedBus bus;
 C(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 w(ram,0xf6,1,jp?0x4577:0x457d); w(ram,0xf6,3,jp?0x4621:0x4627);
 ram[0x1fb]=0x69; w(ram,0xf6,6,jp?0x4204:0x4207); w(ram,0xf6,8,0x403f);
 uint16_t base=jp?0xcc32:0xcc45, type=jp?0x510c:0x5111, facing=jp?0x5104:0x5109;
 cpu=(TheronV1ColdCpu){.pc=base,.sp=0xf6,.p=0};
 for(unsigned i=0;i<35;i++) {
  unsigned a=2u*8192u+(base&8191u)+i; cd[a]^=1;
  C(!theron_v1_startup_reference_tail_step(&bus,&cpu,&n,jp)); cd[a]^=1;
 }
 for(unsigned i=0;i<8;i++) {
  unsigned a=(facing&8191u)+i; cd[a]^=1;
  C(!theron_v1_startup_reference_tail_step(&bus,&cpu,&n,jp)); cd[a]^=1;
 }
 for(unsigned i=0;i<7;i++) {
  unsigned a=(type&8191u)+i; cd[a]^=1;
  C(!theron_v1_startup_reference_tail_step(&bus,&cpu,&n,jp)); cd[a]^=1;
 }
 for(unsigned i=1;i<=9;i++) {
  unsigned a=0x100u|(uint8_t)(0xf6u+i); ram[a]^=1;
  C(!theron_v1_startup_reference_tail_step(&bus,&cpu,&n,jp)); ram[a]^=1;
 }
 for(unsigned mode=0;mode<4;mode++) {
  cpu=(TheronV1ColdCpu){.pc=base,.sp=0xf6,.p=0};
  ram[0x36]=mode==0?0xfe:0; ram[0x37]=mode==0?0xff:mode==1?0x0c:0x10;
  ram[0xb8]=mode==3?1:0;
  unsigned steps=0;
  while(cpu.pc!=base+0x68u && cpu.pc!=base+0x63u &&
        cpu.pc!=(jp?0x53efu:0x53f1u) && steps++<40) {
   if(cpu.pc==facing) {
    ram[0x1f5]^=1; C(!theron_v1_startup_reference_tail_step(&bus,&cpu,&n,jp)); ram[0x1f5]^=1;
   }
   if(cpu.pc==type) {
    ram[0x1f5]^=1; C(!theron_v1_startup_reference_tail_step(&bus,&cpu,&n,jp)); ram[0x1f5]^=1;
   }
   C(theron_v1_startup_reference_tail_step(&bus,&cpu,&n,jp) && n);
  }
  C(steps<40 && ram[0xb9]==0x0d);
  if(mode==0) C(cpu.pc==base+0x68u && cpu.sp==0xf6);
  if(mode==1) C(cpu.pc==base+0x63u && cpu.sp==0xf6);
  if(mode==2) C(cpu.pc==(jp?0x53ef:0x53f1) && cpu.sp==0xf4 && ram[0xb7]==4);
  if(mode==3) C(cpu.pc==base+0x63u && cpu.sp==0xf6 && ram[0xb7]==4);
 }
 /* The taken branch exits through either the zero-state service or
  * the $CD3F/$CD52 far gateway. Both calls push the real return. */
 for(unsigned nonzero=0;nonzero<2;nonzero++) {
  uint16_t exit_pc=jp?0xcc9a:0xccad;
  ram[jp?0xefb:0xefc]=(uint8_t)nonzero;
  cpu=(TheronV1ColdCpu){.pc=exit_pc,.sp=0xf6};
  unsigned at=2u*8192u+(exit_pc&8191u);
  cd[at]^=1; C(!theron_v1_startup_reference_tail_step(&bus,&cpu,&n,jp)); cd[at]^=1;
  C(theron_v1_startup_reference_tail_step(&bus,&cpu,&n,jp) && n==5);
  C(theron_v1_startup_reference_tail_step(&bus,&cpu,&n,jp) && n==(nonzero?4u:2u));
  C(theron_v1_startup_reference_tail_step(&bus,&cpu,&n,jp) && n==(nonzero?2u:4u));
  C(theron_v1_startup_reference_tail_step(&bus,&cpu,&n,jp) && n==7);
  C(cpu.pc==(nonzero?(jp?0xcd3fu:0xcd52u):0xc002u) && cpu.sp==0xf4);
  uint16_t raw=(uint16_t)(exit_pc+(nonzero?15u:9u));
  C(ram[0x1f5]==(uint8_t)raw && ram[0x1f6]==(uint8_t)(raw>>8));
  cpu.pc=(uint16_t)(raw+1u); cpu.sp=0xf6;
  C(theron_v1_startup_reference_tail_step(&bus,&cpu,&n,jp) && n==7 &&
    cpu.pc==0x4578u+(jp?0u:6u) && cpu.sp==0xf8);
 }
 /* Selected reference: real pointer entry, its inline BSR and the
  * sentinel path. The builder owns the non-sentinel nested instructions. */
 TheronV1NativeSceneTileHelperSource tile={0};
 tile.tag=UINT32_C(0x54485031);
 tile.trampoline_pc=jp?0x453a:0x4540;
 tile.pointer_pc=jp?0x5179:0x517e;
 tile.builder_pc=jp?0x5142:0x5147;
 memcpy(tile.pointer,cd+(tile.pointer_pc&8191u),sizeof tile.pointer);
 memcpy(tile.builder,cd+(tile.builder_pc&8191u),sizeof tile.builder);
 bus.mpr[3]=0x74;
 uint16_t at=jp?0xcc95:0xcca8;
 for(unsigned i=0;i<5;i++) {
  unsigned a=2u*8192u+(at&8191u)+i; cd[a]^=1;
  cpu=(TheronV1ColdCpu){.pc=at,.sp=0xf6};
  C(!theron_v1_startup_reference_pointer_step(&bus,&cpu,&n,jp)); cd[a]^=1;
 }
 for(unsigned i=1;i<=9;i++) {
  unsigned a=0x100u|(uint8_t)(0xf6u+i); ram[a]^=1;
  cpu=(TheronV1ColdCpu){.pc=at,.sp=0xf6};
  C(!theron_v1_startup_reference_pointer_step(&bus,&cpu,&n,jp)); ram[a]^=1;
 }
 for(unsigned sentinel=0;sentinel<2;sentinel++) {
  cpu=(TheronV1ColdCpu){.pc=at,.sp=0xf6};
  ram[0x36]=sentinel?0xfe:0; ram[0x37]=sentinel?0xff:0;
  C(theron_v1_startup_reference_pointer_step(&bus,&cpu,&n,jp) && n==7 &&
    cpu.pc==tile.pointer_pc && cpu.sp==0xf4);
  unsigned steps=0;
  while(cpu.pc!=tile.pointer_pc+12u && cpu.pc!=at+3u && steps++<8) {
   C(theron_v1_native_scene_tile_helper_step(&tile,&bus,&cpu,&n)!=
     THERON_NATIVE_TILE_HELPER_INVALID && n);
  }
  C(steps<8);
  if(!sentinel) {
   C(cpu.pc==tile.pointer_pc+12u);
   C(theron_v1_native_scene_tile_helper_step(&tile,&bus,&cpu,&n)==
     THERON_NATIVE_TILE_HELPER_POINTER_MAP && n==8 && cpu.pc==tile.builder_pc);
  } else {
   C(cpu.pc==at+3u && cpu.sp==0xf6);
   C(theron_v1_startup_reference_pointer_step(&bus,&cpu,&n,jp) &&
     n==4 && cpu.pc==base+4u);
  }
 }
 /* Equal-type continuation uses the source projection and mapper,
  * then selects a table entry or branches to the next reference path. */
 for(unsigned i=0;i<45;i++) {
  unsigned a=2u*8192u+((base+35u)&8191u)+i; cd[a]^=1;
  cpu=(TheronV1ColdCpu){.pc=base+35u,.sp=0xf6};
  C(!theron_v1_startup_reference_project_step(&bus,&cpu,&n,jp)); cd[a]^=1;
 }
 tile.map3_pc=jp?0x44e7:0x44ed;
 memcpy(tile.map3,cd+(tile.map3_pc&8191u),sizeof tile.map3);
 uint16_t project=jp?0x5434:0x5436;
 memcpy(tile.actor_project,cd+(project&8191u),sizeof tile.actor_project);
 for(unsigned mode=0;mode<4;mode++) {
  bus.mpr[3]=0x75; ram[0]=0x70; ram[0xb7]=(uint8_t[]){4,5,10,11}[mode];
  cpu=(TheronV1ColdCpu){.pc=base+35u,.sp=0xf6};
  unsigned steps=0; bool projected=false,mapped=false,direct=false;
  while(cpu.pc!=base+99u && cpu.pc!=(jp?0xcc7fu:0xcc92u) && steps++<100u) {
   if(theron_v1_startup_reference_project_frame(&bus,&cpu,jp)) {
    if(cpu.pc==project) {
     projected=true;
     ram[0x1f5]^=1; C(!theron_v1_startup_reference_project_frame(&bus,&cpu,jp)); ram[0x1f5]^=1;
    }
    if(cpu.pc==tile.map3_pc) {
     mapped=true; if(cpu.sp==0xf4u) direct=true;
     unsigned a=0x100u|(uint8_t)(cpu.sp+1u); ram[a]^=1;
     C(!theron_v1_startup_reference_project_frame(&bus,&cpu,jp)); ram[a]^=1;
    }
    C(theron_v1_native_scene_tile_helper_step(&tile,&bus,&cpu,&n)==
      THERON_NATIVE_TILE_HELPER_STEP && n);
   } else C(theron_v1_startup_reference_project_step(&bus,&cpu,&n,jp) && n);
  }
  C(steps<100 && projected && mapped);
  if(mode==0 || mode==3) C(cpu.pc==base+99u && !direct);
  else {
   C(cpu.pc==(jp?0xcc7fu:0xcc92u) && direct);
   C(theron_v1_startup_reference_project_step(&bus,&cpu,&n,jp) && n==7);
   C(cpu.sp==0xf6 && cpu.pc==(uint16_t)(ram[0x8a]|((unsigned)ram[0x8b]<<8)));
  }
 }
 return true;
}
int main(void)
{
 const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
 if(!jp || !us) return 77;
 return run(jp,true)&&run(us,false)?0:1;
}
