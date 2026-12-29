#include "theron_v1_startup_slot.h"
#include "theron_v1_native_game_command.h"
#include "theron_v1_startup_5b60.h"
#include "theron_v1_startup_5be4.h"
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
/* The JP pose scan enters the same slot through a different far frame.
 * Preserve the enclosing pose return while the nested gateway restores it. */
static bool run_scan(const char *path)
{
 bool ok=false; FILE *f=fopen(path,"rb"); uint8_t *raw=NULL,*ram=NULL,*cd=NULL;
 uint8_t backup[2048]={0};
 CHECK(f && !fseek(f,0,SEEK_END)); long len=ftell(f);
 CHECK(len>0 && !fseek(f,0,SEEK_SET)); raw=malloc((size_t)len);
 ram=calloc(1,8192); cd=calloc(1,262144);
 CHECK(raw && ram && cd && fread(raw,1,(size_t)len,f)==(size_t)len);
 fclose(f); f=NULL;
 CHECK(theron_v1_track02_raw_bytes_match_md5(raw,(size_t)len,THERON_TRACK02_MD5_JP_BIN));
 for(unsigned i=0;i<8u*8192u;i++) {
  size_t off=0x81800u+i,physical=(off/2048u)*2352u+16u+off%2048u;
  CHECK(physical<(size_t)len); cd[i]=raw[physical];
 }
 uint8_t mpr[]={0xff,0xf8,0x68,0x6d,0x6e,0x70,0x6a,0};
 TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdMappedBus bus;
 CHECK(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 static const uint8_t frame[]={0x77,0x45,0x1d,0xd9,0x21,0x46,0x6e,0xd9,0xc2,
  0x4d,0xc1,0x77,0x45,0x21,0x46,0x69,0x89,0x5d,0x09,0x42,0x3f,0x40};
 for(unsigned i=0;i<sizeof frame;i++) ram[0x1ea+i]=frame[i];
 CHECK(theron_v1_scene_cold_bus_write(&bus,0x2000,0x68));
 TheronV1NativePoseFar far={.phase=2,.caller=0xc2d5,.entry_sp=0xf0,.saved_mpr6=0x6e};
 TheronV1NativePoseFar nested={0};
 TheronV1ColdCpu cpu={.pc=0xdc4f,.sp=0xe9,.x=1};
 unsigned cycles=0;
 CHECK(theron_v1_native_pose_draw_step(&bus,&cpu,true,&far,&cycles));
 CHECK(cpu.pc==0x5b62 && cpu.sp==0xe7);
 CHECK(theron_v1_startup_5b60_step(&bus,&cpu,&cycles,true) && cpu.pc==0x5b63);
 for(unsigned i=0;cpu.pc!=0xdc2c && i<1000;i++) {
  bool stepped=(cpu.pc>=0x5b60 && cpu.pc<=0x5b96) ?
    theron_v1_startup_5b60_step(&bus,&cpu,&cycles,true) :
    theron_v1_startup_5be4_pose_owns(&bus,&cpu,true) ?
    theron_v1_startup_5be4_step(&bus,&cpu,&cycles,true) :
    theron_v1_startup_5be4_pose_child_owns(&bus,&cpu,true) ?
    theron_v1_startup_5be4_pose_child_step(&bus,&cpu,&cycles,true) :
    theron_v1_native_pose_draw_step(&bus,&cpu,true,&far,&cycles);
  CHECK(stepped && cycles);
 }
 CHECK(cpu.pc==0xdc2c && cpu.sp==0xe9);
 CHECK(theron_v1_scene_cold_bus_write(&bus,0x20bb,1));
 cpu=(TheronV1ColdCpu){.pc=0xdc5d,.sp=0xe9};
 for(unsigned i=0;cpu.pc!=0xdc68 && i<1000;i++) {
  bool stepped=(cpu.pc>=0x5b60 && cpu.pc<=0x5b96) ?
    theron_v1_startup_5b60_step(&bus,&cpu,&cycles,true) :
    theron_v1_startup_5be4_pose_owns(&bus,&cpu,true) ?
    theron_v1_startup_5be4_step(&bus,&cpu,&cycles,true) :
    theron_v1_startup_5be4_pose_child_owns(&bus,&cpu,true) ?
    theron_v1_startup_5be4_pose_child_step(&bus,&cpu,&cycles,true) :
    theron_v1_native_pose_draw_step(&bus,&cpu,true,&far,&cycles);
  CHECK(stepped && cycles);
 }
 CHECK(cpu.pc==0xdc68 && cpu.sp==0xe9);
 cpu=(TheronV1ColdCpu){.pc=0xdc46,.sp=0xe9};
 CHECK(theron_v1_native_pose_draw_step(&bus,&cpu,true,&far,&cycles));
 CHECK(cpu.pc==0x45dd && cpu.sp==0xe7);
 ram[0x1ec]^=1;
 CHECK(!theron_v1_native_pose_nested_far_begin(&bus,&cpu,true,&far,&nested));
 ram[0x1ec]^=1;
 CHECK(theron_v1_native_pose_nested_far_begin(&bus,&cpu,true,&far,&nested));
 for(unsigned i=0;nested.phase && i<2000;i++) {
  bool slot=nested.phase==2 && ((cpu.pc>=0xcc77 && cpu.pc<=0xcca0) ||
    (cpu.pc>=0x453a && cpu.pc<=0x459e));
  bool stepped=slot ? (cpu.pc>=0x4578 && cpu.pc<=0x459e ?
    theron_v1_native_game_command_reference_restore_step(&bus,&cpu,true,&cycles) :
    theron_v1_startup_slot_step(&bus,&cpu,&cycles,true)) :
    theron_v1_native_pose_far_step(&bus,&cpu,true,&nested,&cycles);
  CHECK(stepped && cycles);
 }
 CHECK(!nested.phase && cpu.pc==0xdc4b && bus.mpr[6]==0x6a && cpu.sp==0xe9);
 /* $D156 also occurs with the pose initializer below the far frame. */
 CHECK(theron_v1_scene_cold_bus_set_mpr(&bus,6,0x6e));
 CHECK(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x74));
 static const uint8_t postwait[]={0x21,0x46,0x6e,0x1e,0xc5,0x00,0x4d,0xc1,
  0x77,0x45,0x21,0x46,0x69,0x89,0x5d,0x09,0x42,0x3f,0x40};
 for(unsigned i=0;i<sizeof postwait;i++) ram[0x1ed+i]=postwait[i];
 /* The $C51F TII uses the consumed far frame as register scratch. */
 ram[0x1ef]=0x00; ram[0x1f0]=0x4d; ram[0x1f1]=0xc1;
 cpu=(TheronV1ColdCpu){.pc=0xc526,.sp=0xf1,.p=0x13};
 ram[0x1f2]^=1;
 CHECK(!theron_v1_native_game_command_postwait_return_step(&bus,&cpu,&cycles));
 ram[0x1f2]^=1;
 CHECK(theron_v1_native_game_command_postwait_return_step(&bus,&cpu,&cycles));
 CHECK(cpu.pc==0xc529 && cpu.sp==0xf1);
 for(unsigned i=0;i<sizeof postwait;i++) ram[0x1ed+i]=postwait[i];

 far=(TheronV1NativePoseFar){.phase=2,.caller=0xc51a,.entry_sp=0xef,.saved_mpr6=0x6e};
 cpu=(TheronV1ColdCpu){.pc=0xd156,.sp=0xec,.p=0x12,.x=0xff};
 ram[0x1f3]^=1;
 CHECK(!theron_v1_native_pose_target_step(&bus,&cpu,true,&far,&cycles));
 ram[0x1f3]^=1;
 for(unsigned i=0;cpu.pc!=0x4578 && i<1000;i++) {
  if(cpu.pc==0xd15e) {
   uint8_t a,b;
   CHECK(theron_v1_scene_cold_bus_read(&bus,0x208a,&a) &&
    theron_v1_scene_cold_bus_read(&bus,0x208b,&b) &&
    theron_v1_scene_cold_bus_write(&bus,0x20b6,a) &&
    theron_v1_scene_cold_bus_write(&bus,0x20b7,b));
   cpu.pc+=7; continue;
  }
  bool stepped=(cpu.pc>=0x453a && cpu.pc<=0x4577) ?
   theron_v1_native_game_command_helper_step(&bus,&cpu,true,&cycles) :
   theron_v1_native_pose_target_step(&bus,&cpu,true,&far,&cycles);
  CHECK(stepped && cycles);
 }
 CHECK(cpu.pc==0x4578 && cpu.sp==0xec);
 ok=true;
done:
 if(f) fclose(f);
 free(raw); free(ram); free(cd); return ok;
}
/* Captured US $DC3E pose scan retains the initializer frame below
 * the draw and far gateway. Exercise the source-owned nested slot. */
static bool run_scan_us(const char *path)
{
 bool ok=false; FILE *f=fopen(path,"rb"); uint8_t *raw=NULL,*ram=NULL,*cd=NULL;
 uint8_t backup[2048]={0};
 CHECK(f && !fseek(f,0,SEEK_END)); long len=ftell(f);
 CHECK(len>0 && !fseek(f,0,SEEK_SET)); raw=malloc((size_t)len);
 ram=calloc(1,8192); cd=calloc(1,262144);
 CHECK(raw && ram && cd && fread(raw,1,(size_t)len,f)==(size_t)len);
 fclose(f); f=NULL;
 CHECK(theron_v1_track02_raw_bytes_match_md5(raw,(size_t)len,THERON_TRACK02_MD5_US_BIN));
 for(unsigned i=0;i<16u*8192u;i++) {
  size_t off=0x82000u+i,physical=(off/2048u)*2352u+16u+off%2048u;
  CHECK(physical<(size_t)len); cd[i]=raw[physical];
 }
 uint8_t mpr[]={0xff,0xf8,0x68,0x74,0x72,0x70,0x6a,0};
 TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdMappedBus bus;
 CHECK(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 static const uint8_t frame[]={0x7d,0x45,0x30,0xd9,0x27,0x46,0x6e,0xd9,0xc2,
  0x4d,0xc1,0x7d,0x45,0x27,0x46,0x69,0x8b,0x5d,0x0c,0x42,0x3f,0x40};
 for(unsigned i=0;i<sizeof frame;i++) ram[0x1ea+i]=frame[i];
 CHECK(theron_v1_scene_cold_bus_write(&bus,0x2000,0x68));
 TheronV1NativePoseFar far={.phase=2,.caller=0xc2d5,.entry_sp=0xf0,.saved_mpr6=0x6e};
 TheronV1NativePoseFar nested={0};
 TheronV1ColdCpu cpu={.pc=0xdc3e,.sp=0xe9,.p=3,.y=0x4e};
 unsigned cycles=0;
 ram[0x1ec]^=1;
 CHECK(!theron_v1_native_pose_draw_step(&bus,&cpu,false,&far,&cycles) && cpu.pc==0xdc3e);
 ram[0x1ec]^=1;
 unsigned code=2u*8192u+(0xdc3eu&8191u); cd[code]^=1;
 CHECK(!theron_v1_native_pose_draw_step(&bus,&cpu,false,&far,&cycles) && cpu.pc==0xdc3e);
 cd[code]^=1;
 CHECK(theron_v1_native_pose_draw_step(&bus,&cpu,false,&far,&cycles));
 CHECK(cpu.pc==0xdc3f && cpu.x==0 && cpu.p==3 && cycles==2);
 CHECK(theron_v1_scene_cold_bus_write(&bus,0x20da,2));
 CHECK(theron_v1_scene_cold_bus_write(&bus,0x20bb,2));
 for(unsigned j=0;cpu.pc!=0xdc4b && j<20;j++)
  CHECK(theron_v1_native_pose_draw_step(&bus,&cpu,false,&far,&cycles) && cycles);
 CHECK(cpu.pc==0xdc4b);
 CHECK(theron_v1_native_pose_draw_step(&bus,&cpu,false,&far,&cycles) && cpu.pc==0x5b62 && cpu.sp==0xe7);
 for(unsigned j=0;cpu.pc!=0xdc4e && j<200;j++) {
  bool step=(cpu.pc>=0x5b62 && cpu.pc<=0x5b98) ?
   theron_v1_startup_5b60_step(&bus,&cpu,&cycles,false) :
   theron_v1_startup_5be4_pose_owns(&bus,&cpu,false) ?
   theron_v1_startup_5be4_step(&bus,&cpu,&cycles,false) :
   theron_v1_startup_5be4_pose_child_owns(&bus,&cpu,false) &&
   theron_v1_startup_5be4_pose_child_step(&bus,&cpu,&cycles,false);
  CHECK(step && cycles);
 }
 CHECK(cpu.pc==0xdc4e && cpu.sp==0xe9);
 /* Captured third US scan call from $DC7D. */
 for(unsigned i=0;i<sizeof frame;i++) ram[0x1ea+i]=frame[i];
 ram[0x1e8]=0x7f; ram[0x1e9]=0xdc;
 cpu=(TheronV1ColdCpu){.pc=0x5b64,.sp=0xe7,.x=0x0e,.y=0x4e,.p=3};
 ram[0x1e8]^=1;
 CHECK(!theron_v1_startup_5b60_step(&bus,&cpu,&cycles,false));
 ram[0x1e8]^=1;
 for(unsigned j=0;cpu.pc!=0xdc80 && j<200;j++) {
  bool step=(cpu.pc>=0x5b62 && cpu.pc<=0x5b98) ?
   theron_v1_startup_5b60_step(&bus,&cpu,&cycles,false) :
   theron_v1_startup_5be4_pose_owns(&bus,&cpu,false) ?
   theron_v1_startup_5be4_step(&bus,&cpu,&cycles,false) :
   theron_v1_startup_5be4_pose_child_owns(&bus,&cpu,false) &&
   theron_v1_startup_5be4_pose_child_step(&bus,&cpu,&cycles,false);
  CHECK(step && cycles);
 }
 CHECK(cpu.pc==0xdc80 && cpu.sp==0xe9);
 cpu=(TheronV1ColdCpu){.pc=0xdc59,.sp=0xe9};
 CHECK(theron_v1_native_pose_draw_step(&bus,&cpu,false,&far,&cycles));
 CHECK(cpu.pc==0x45e3 && cpu.sp==0xe7);
 ram[0x1ec]^=1;
 CHECK(!theron_v1_native_pose_nested_far_begin(&bus,&cpu,false,&far,&nested));
 ram[0x1ec]^=1;
 CHECK(theron_v1_native_pose_nested_far_begin(&bus,&cpu,false,&far,&nested));
 for(unsigned j=0;nested.phase && j<2000;j++) {
  bool slot=nested.phase==2 && ((cpu.pc>=0xcc85 && cpu.pc<=0xccae) ||
     (cpu.pc>=0x4540 && cpu.pc<=0x45a4));
  bool step=slot ? (cpu.pc>=0x457e && cpu.pc<=0x45a4 ?
   theron_v1_native_game_command_reference_restore_step(&bus,&cpu,false,&cycles) :
   theron_v1_startup_slot_step(&bus,&cpu,&cycles,false)) :
   theron_v1_native_pose_far_step(&bus,&cpu,false,&nested,&cycles);
  CHECK(step && cycles);
 }
 CHECK(!nested.phase && cpu.pc==0xdc5e && bus.mpr[6]==0x6a && cpu.sp==0xe9);
 /* Captured third US scan path through $DBF6/$5BE6. */
 static const uint8_t draw_frame[]={0xf9,0xdb,0x01,0x54,0xdc,0x7d,0x45,0x30,
  0xd9,0x27,0x46,0x6e,0xd9,0xc2,0x4d,0xc1,0x7d,0x45,0x27,0x46,0x69,
  0x8b,0x5d,0x0c,0x42,0x3f,0x40};
 for(unsigned i=0;i<sizeof draw_frame;i++) ram[0x1e5+i]=draw_frame[i];
 cpu=(TheronV1ColdCpu){.pc=0x5be6,.sp=0xe4,.x=1,.y=4};
 CHECK(theron_v1_startup_5be4_pose_owns(&bus,&cpu,false));
 ram[0x1e8]^=1;
 CHECK(!theron_v1_startup_5be4_pose_owns(&bus,&cpu,false));
 ram[0x1e8]^=1;
 for(unsigned j=0;cpu.pc!=0xdbfa && j<200;j++) {
  bool step=theron_v1_startup_5be4_pose_owns(&bus,&cpu,false) ?
   theron_v1_startup_5be4_step(&bus,&cpu,&cycles,false) :
   theron_v1_startup_5be4_pose_child_owns(&bus,&cpu,false) &&
   theron_v1_startup_5be4_pose_child_step(&bus,&cpu,&cycles,false);
  CHECK(step && cycles);
 }
 CHECK(cpu.pc==0xdbfa && cpu.sp==0xe6);
 /* The later $DC68 call shares $DBF6 with a different saved return. */
 for(unsigned i=0;i<sizeof draw_frame;i++) ram[0x1e5+i]=draw_frame[i];
 ram[0x1e8]=0x6a;
 cpu=(TheronV1ColdCpu){.pc=0x5be6,.sp=0xe4,.x=0,.y=0};
 CHECK(theron_v1_startup_5be4_pose_owns(&bus,&cpu,false));
 ram[0x1e8]^=1;
 CHECK(!theron_v1_startup_5be4_pose_owns(&bus,&cpu,false));
 ram[0x1e8]^=1;
 for(unsigned j=0;cpu.pc!=0xdbfa && j<200;j++) {
  bool step=theron_v1_startup_5be4_pose_owns(&bus,&cpu,false) ?
   theron_v1_startup_5be4_step(&bus,&cpu,&cycles,false) :
   theron_v1_startup_5be4_pose_child_owns(&bus,&cpu,false) &&
   theron_v1_startup_5be4_pose_child_step(&bus,&cpu,&cycles,false);
  CHECK(step && cycles);
 }
 CHECK(cpu.pc==0xdbfa && cpu.sp==0xe6);
 /* The $DC86 scan call shares the $DBF6 wrapper. */
 for(unsigned i=0;i<sizeof draw_frame;i++) ram[0x1e5+i]=draw_frame[i];
 ram[0x1e8]=0x88;
 cpu=(TheronV1ColdCpu){.pc=0x5be6,.sp=0xe4,.x=8,.y=0x0e};
 CHECK(theron_v1_startup_5be4_pose_owns(&bus,&cpu,false));
 ram[0x1e8]^=1;
 CHECK(!theron_v1_startup_5be4_pose_owns(&bus,&cpu,false));
 ram[0x1e8]^=1;
 for(unsigned j=0;cpu.pc!=0xdbfa && j<200;j++) {
  bool step=theron_v1_startup_5be4_pose_owns(&bus,&cpu,false) ?
   theron_v1_startup_5be4_step(&bus,&cpu,&cycles,false) :
   theron_v1_startup_5be4_pose_child_owns(&bus,&cpu,false) &&
   theron_v1_startup_5be4_pose_child_step(&bus,&cpu,&cycles,false);
  CHECK(step && cycles);
 }
 CHECK(cpu.pc==0xdbfa && cpu.sp==0xe6);
 /* The US scene returns from the pose scan to the shared $C4DC test. */
 CHECK(theron_v1_scene_cold_bus_set_mpr(&bus,6,0x6e));
 CHECK(theron_v1_scene_cold_bus_write(&bus,0x20da,2));
 cpu=(TheronV1ColdCpu){.pc=0xc4dc,.sp=0xf2,.p=0x10,.a=2,.x=0xb4};
 unsigned testcode=6u*8192u+(0xc4dcu&8191u);
 cd[testcode]^=1;
 CHECK(!theron_v1_native_game_command_step(&bus,&cpu,false,&cycles));
 cd[testcode]^=1;
 CHECK(theron_v1_native_game_command_step(&bus,&cpu,false,&cycles) && cpu.pc==0xc4de && cpu.a==2);
 CHECK(theron_v1_native_game_command_step(&bus,&cpu,false,&cycles) && cpu.pc==0xc4e0);
 CHECK(theron_v1_native_game_command_step(&bus,&cpu,false,&cycles) && cpu.pc==0xc4e2);
 /* $C51A is the US inline call to $D156. */
 cpu=(TheronV1ColdCpu){.pc=0xc51a,.sp=0xf2,.p=0x10};
 TheronV1NativePoseFar postwait={0};
 CHECK(theron_v1_native_game_command_step(&bus,&cpu,false,&cycles) &&
       cpu.pc==0x45e3 && cpu.sp==0xf0);
 CHECK(theron_v1_native_pose_far_begin(&bus,&cpu,false,&postwait));
 CHECK(postwait.caller==0xc51a && postwait.saved_mpr6==0x6e);
 /* Captured US outer frame at the $D156 handoff. */
 static const uint8_t post_frame[]={0x27,0x46,0x6e,0x1e,0xc5,0x00,0x4d,0xc1,
  0x7d,0x45,0x27,0x46,0x69,0x8b,0x5d,0x0c,0x42,0x3f,0x40};
 for(unsigned i=0;i<sizeof post_frame;i++) ram[0x1ed+i]=post_frame[i];
 postwait.phase=2;
 cpu=(TheronV1ColdCpu){.pc=0xd156,.sp=0xec,.p=0x13};
 ram[0x1f0]^=1;
 CHECK(!theron_v1_native_pose_target_step(&bus,&cpu,false,&postwait,&cycles));
 ram[0x1f0]^=1;
 CHECK(theron_v1_native_pose_target_step(&bus,&cpu,false,&postwait,&cycles) &&
       cpu.pc==0x4540 && cpu.sp==0xea);
 for(unsigned j=0;cpu.pc!=0xd15a && j<100;j++)
  CHECK(theron_v1_native_game_command_helper_step(&bus,&cpu,false,&cycles) && cycles);
 CHECK(cpu.pc==0xd15a && cpu.sp==0xea);
 CHECK(theron_v1_native_pose_target_step(&bus,&cpu,false,&postwait,&cycles) &&
       cpu.pc==0xd15c);
 CHECK(theron_v1_native_pose_target_step(&bus,&cpu,false,&postwait,&cycles) &&
       cpu.pc==0xd15e);
 for(unsigned i=0;i<2;i++) {
  uint8_t v;
  CHECK(theron_v1_scene_cold_bus_read(&bus,0x208a+i,&v));
  CHECK(theron_v1_scene_cold_bus_write(&bus,0x20b6+i,v));
 }
 cpu.pc=0xd165;
 CHECK(theron_v1_scene_cold_bus_write(&bus,0x2d8f,0));
 CHECK(theron_v1_native_pose_target_step(&bus,&cpu,false,&postwait,&cycles) && cpu.pc==0xd168);
 CHECK(theron_v1_native_pose_target_step(&bus,&cpu,false,&postwait,&cycles) && cpu.pc==0xd1b7);
 CHECK(theron_v1_native_pose_target_step(&bus,&cpu,false,&postwait,&cycles) &&
       cpu.pc==0x457e && cpu.sp==0xec);
 for(unsigned j=0;cpu.pc!=0x4628 && j<30;j++)
  CHECK(theron_v1_native_game_command_reference_restore_step(&bus,&cpu,false,&cycles) && cycles);
 CHECK(cpu.pc==0x4628 && cpu.sp==0xee);
 /* Captured outer frame following the first US post-wait return. */
 static const uint8_t resume_frame[]={0x00,0x4d,0xc1,0x7d,0x45,0x27,0x46,
  0x69,0x8b,0x5d,0x0c,0x42,0x3f,0x40};
 for(unsigned i=0;i<sizeof resume_frame;i++) ram[0x1f2+i]=resume_frame[i];
 cpu=(TheronV1ColdCpu){.pc=0xc51f,.sp=0xf1,.p=0x13};
 /* The timed owner performs the three-byte TII before resuming here. */
 for(unsigned i=0;i<3;i++) {
  uint8_t v;
  CHECK(theron_v1_scene_cold_bus_read(&bus,0x292b+i,&v));
  CHECK(theron_v1_scene_cold_bus_write(&bus,0x292e + i,v));
 }
 cpu.pc=0xc526;
 ram[0x1f5]^=1;
 CHECK(!theron_v1_native_game_command_postwait_return_step(&bus,&cpu,&cycles));
 ram[0x1f5]^=1;
 for(unsigned j=0;cpu.pc!=0xc554 && j<50;j++)
  CHECK(theron_v1_native_game_command_postwait_return_step(&bus,&cpu,&cycles) && cycles);
 CHECK(cpu.pc==0xc554 && cpu.sp==0xf1);
 CHECK(theron_v1_native_game_command_postwait_return_step(&bus,&cpu,&cycles) && cpu.pc==0x45e3);
 TheronV1NativePoseFar second={0};
 CHECK(theron_v1_native_pose_far_begin(&bus,&cpu,false,&second) && second.caller==0xc554);
 /* Return from the second far call with the original US outer frame. */
 ram[0x1ed]=0x27; ram[0x1ee]=0x46; ram[0x1ef]=0x6e;
 ram[0x1f0]=0x58; ram[0x1f1]=0xc5;
 for(unsigned i=0;i<sizeof resume_frame;i++) ram[0x1f2+i]=resume_frame[i];
 cpu=(TheronV1ColdCpu){.pc=0xc559,.sp=0xf1,.p=0x11,.a=0x18};
 ram[0x1f5]^=1;
 CHECK(!theron_v1_native_game_command_postwait_return_step(&bus,&cpu,&cycles));
 ram[0x1f5]^=1;
 CHECK(theron_v1_native_game_command_postwait_return_step(&bus,&cpu,&cycles) &&
       cpu.pc==0xc55a && cpu.sp==0xf2 && cpu.a==0x00);
 CHECK(theron_v1_native_game_command_postwait_return_step(&bus,&cpu,&cycles) &&
       cpu.pc==0xc55c);
 /* The selected slot's high bit branches to the common copy call. */
 CHECK(theron_v1_scene_cold_bus_write(&bus,0x20b6,0x80));
 cpu=(TheronV1ColdCpu){.pc=0xc565,.sp=0xf2,.p=0x11};
 CHECK(theron_v1_native_game_command_step(&bus,&cpu,false,&cycles) &&
       cpu.pc==0xc593);
 CHECK(theron_v1_native_game_command_step(&bus,&cpu,false,&cycles) &&
       cpu.pc==0xc14e && cpu.sp==0xf0);
 CHECK(ram[0x1f1]==0x95 && ram[0x1f2]==0xc5);
 CHECK(theron_v1_native_game_command_step(&bus,&cpu,false,&cycles) &&
       cpu.pc==0xc14f && cpu.sp==0xef && cycles==3);
 /* TII is timed separately. Resume at PLP after its two-byte copy. */
 cpu.pc=0xc156;
 CHECK(theron_v1_native_game_command_step(&bus,&cpu,false,&cycles) &&
       cpu.pc==0xc157 && cpu.sp==0xf0);
 CHECK(theron_v1_native_game_command_step(&bus,&cpu,false,&cycles) &&
       cpu.pc==0xc596 && cpu.sp==0xf2);
 /* Shared palette call on the US post-wait branch. */
 cpu=(TheronV1ColdCpu){.pc=0xc5ab,.sp=0xf2,.p=0x13};
 CHECK(theron_v1_native_game_command_step(&bus,&cpu,false,&cycles) &&
       cpu.pc==0xc72f && cpu.sp==0xf0 && cycles==7);
 CHECK(ram[0x1f1]==0xad && ram[0x1f2]==0xc5);
 /* The live scene copies its bank-zero code into MPR3 bank $74. */
 memcpy(cd+12u*8192u,cd,8192u);
 CHECK(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x74));
 ram[0x1f5]^=1;
 CHECK(!theron_v1_native_game_command_step(&bus,&cpu,false,&cycles));
 ram[0x1f5]^=1;
 CHECK(theron_v1_scene_cold_bus_write(&bus,0x20b0,0));
 for(unsigned i=0;cpu.pc!=0xc5ae && i<1000;i++) {
  CHECK(theron_v1_native_game_command_step(&bus,&cpu,false,&cycles) && cycles);
  if(cpu.pc==0x4f7eu) {
   uint8_t v;
   CHECK(theron_v1_scene_cold_bus_read(&bus,0x202d,&v) && v==cd[12u*8192u+0x8f1u]);
  }
 }
 CHECK(cpu.pc==0xc5ae && cpu.sp==0xf2);
 cpu.pc=0xc5b2;
 CHECK(theron_v1_native_game_command_step(&bus,&cpu,false,&cycles) &&
       cpu.pc==0x5d5e && cpu.sp==0xf0);
 CHECK(theron_v1_native_game_command_step(&bus,&cpu,false,&cycles) &&
       cpu.pc==0x45e3 && cpu.sp==0xee);
 TheronV1NativePoseFar slot={0};
 ram[0x1f3]^=1;
 CHECK(!theron_v1_native_pose_far_begin(&bus,&cpu,false,&slot));
 ram[0x1f3]^=1;
 CHECK(theron_v1_native_pose_far_begin(&bus,&cpu,false,&slot) &&
       slot.caller==0x5d5e && slot.saved_mpr6==0x6e);
 for(unsigned i=0;slot.phase!=2 && i<100;i++)
  CHECK(theron_v1_native_pose_far_step(&bus,&cpu,false,&slot,&cycles) && cycles);
 CHECK(slot.phase==2 && cpu.pc==0xcacc && bus.mpr[6]==0x6f);
 /* The US slot calls $5039 directly, with the far frame still live. */
 cd[7u*8192u+0xaccu]^=1;
 CHECK(!theron_v1_native_pose_target_step(&bus,&cpu,false,&slot,&cycles));
 cd[7u*8192u+0xaccu]^=1;
 CHECK(theron_v1_native_pose_target_step(&bus,&cpu,false,&slot,&cycles) &&
       cpu.pc==0x5039 && cpu.sp==0xe9 && ram[0x1ea]==0xce && ram[0x1eb]==0xca);
 cpu.pc=0xcacf; cpu.sp=0xeb;
 CHECK(theron_v1_scene_cold_bus_write(&bus,0x2036,0));
 CHECK(theron_v1_scene_cold_bus_write(&bus,0x2037,0x10));
 for(unsigned i=0;cpu.pc!=0x5111 && i<20;i++)
  CHECK(theron_v1_native_pose_target_step(&bus,&cpu,false,&slot,&cycles) && cycles);
 CHECK(cpu.pc==0x5111);
 for(unsigned i=0;cpu.pc!=0x4628 && i<20;i++)
  CHECK(theron_v1_native_pose_target_step(&bus,&cpu,false,&slot,&cycles) && cycles);
 CHECK(cpu.pc==0x4628 && cpu.a==1 && cpu.sp==0xed);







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
 if(!run_scan_us(us) || !run_scan(jp) || !run(jp,THERON_TRACK02_MD5_JP_BIN,true) || !run(us,THERON_TRACK02_MD5_US_BIN,false)) return 1;
 puts("PASS: authentic JP/US $6B:CC77/$CC85 startup slot"); return 0;
}
