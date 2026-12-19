#include "theron_v1_native_scene_tile_helper.h"
#include "theron_v1_native_game_command.h"
#include "theron_v1_startup_object.h"
#include "theron_v1_track02.h"
#include "theron_v1_dungeon_handoff.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define C(x) do { if(!(x)) { fprintf(stderr,"line %d: %s\n",__LINE__,#x); goto done; } } while(0)
static void w(uint8_t *ram,uint8_t sp,unsigned off,uint16_t v)
{
 ram[0x100u|(uint8_t)(sp+off)]=(uint8_t)v;
 ram[0x100u|(uint8_t)(sp+off+1u)]=(uint8_t)(v>>8);
}
static bool run(const char *path,const char *md5,bool jp)
{
 bool ok=false; FILE *f=fopen(path,"rb"); uint8_t *raw=NULL,*ram=NULL,*cd=NULL;
 uint8_t backup[2048]={0}; TheronV1SceneColdMappedBus bus;
 TheronV1ColdCpu cpu={0}; unsigned n=0,steps=0; TheronV1StartupObjectResult r;
 C(f && !fseek(f,0,SEEK_END)); long len=ftell(f);
 C(len>0 && !fseek(f,0,SEEK_SET)); raw=malloc((size_t)len);
 ram=calloc(1,8192); cd=calloc(1,262144);
 C(raw && ram && cd && fread(raw,1,(size_t)len,f)==(size_t)len);
 fclose(f); f=NULL;
 C(theron_v1_track02_raw_bytes_match_md5(raw,(size_t)len,md5));
 size_t base=jp?0x81800u:0x82000u;
 for(unsigned i=0;i<32u*8192u;i++) {
  size_t o=base+i, physical=o/2048u*2352u+16u+o%2048u;
  C(physical<(size_t)len); cd[i]=raw[physical];
 }
 uint8_t mpr[]={0xff,0xf8,0x68,0x74,0x69,0x6a,0x6c,0};
 TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
 C(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 /* $6C:$D3FD entered through $5D9D/$5D9F, from selected $D663/$D676. */
 w(ram,0xe9,1,jp?0x4621:0x4627); ram[0x1ec]=0x6a;
 w(ram,0xe9,4,jp?0x5da1:0x5da3); w(ram,0xe9,6,jp?0xd665:0xd678);
 w(ram,0xe9,8,jp?0xd81d:0xd830); w(ram,0xe9,10,jp?0x4577:0x457d);
 w(ram,0xe9,12,jp?0xcc94:0xcca7); w(ram,0xe9,14,jp?0x4577:0x457d);
 w(ram,0xe9,16,jp?0x4621:0x4627); ram[0x1fb]=0x69;
 w(ram,0xe9,19,jp?0x4204:0x4207); w(ram,0xe9,21,0x403f);
 cpu=(TheronV1ColdCpu){.pc=0xd3fd,.sp=0xe9,.x=0x12};
 ram[0x36]=ram[0x37]=0xff;
 for(unsigned i=0xea;i<=0xff;i++) {
  ram[0x100u+i]^=1;
  C(theron_v1_startup_object_step(&bus,&cpu,&n,jp)==THERON_START_OBJECT_INVALID &&
    cpu.pc==0xd3fd && cpu.sp==0xe9);
  ram[0x100u+i]^=1;
 }
 do { uint16_t pc=cpu.pc; r=theron_v1_startup_object_step(&bus,&cpu,&n,jp);
  if(r==THERON_START_OBJECT_INVALID) fprintf(stderr,"jp=%d pc=%04x sp=%02x step=%u\n",jp,pc,cpu.sp,steps);
  C(r!=THERON_START_OBJECT_INVALID && ++steps<20);
 } while(r==THERON_START_OBJECT_STEP);
 C(r==THERON_START_OBJECT_RETURN && cpu.pc==(jp?0x4622:0x4628) && cpu.sp==0xeb);
 /* Nonempty pointer reaches the nested index and type-specific call. */
 cpu=(TheronV1ColdCpu){.pc=0xd3fd,.sp=0xe9,.x=0x12};
 ram[0x36]=0; ram[0x37]=0x14; steps=0;
 do { uint16_t pc=cpu.pc;
  if (pc==(jp?0x510cu:0x5111u)) {
   C(cpu.sp==0xe6);
   for(unsigned i=0xe7;i<=0xff;i++) {
    if(i==0xe9) continue; /* PHX saved live X, not a return address. */
    ram[0x100u+i]^=1;
    C(theron_v1_startup_object_step(&bus,&cpu,&n,jp)==THERON_START_OBJECT_INVALID &&
      cpu.pc==pc && cpu.sp==0xe6);
    ram[0x100u+i]^=1;
   }
   unsigned at=(jp?0x110cu:0x1111u);
   cd[at]^=1;
   C(theron_v1_startup_object_step(&bus,&cpu,&n,jp)==THERON_START_OBJECT_INVALID);
   cd[at]^=1;
  }
  r=theron_v1_startup_object_step(&bus,&cpu,&n,jp);
  if(r==THERON_START_OBJECT_INVALID) fprintf(stderr,"jp=%d pc=%04x sp=%02x step=%u\n",jp,pc,cpu.sp,steps);
  C(r!=THERON_START_OBJECT_INVALID && ++steps<40);
 } while(r==THERON_START_OBJECT_STEP);
 C(r==THERON_START_OBJECT_CALL && cpu.pc==(jp?0x5488:0x548a) && cpu.sp==0xe6);
 cpu.sp+=2; cpu.pc=0xd41d; ram[0x14]=0x40; ram[0x15]=0x20; ram[0x40]=0x37;
 steps=0;
 do { uint16_t pc=cpu.pc; r=theron_v1_startup_object_step(&bus,&cpu,&n,jp);
  if(r==THERON_START_OBJECT_INVALID) fprintf(stderr,"jp=%d pc=%04x sp=%02x step=%u\n",jp,pc,cpu.sp,steps);
  C(r!=THERON_START_OBJECT_INVALID && ++steps<12);
 } while(r==THERON_START_OBJECT_STEP);
 C(r==THERON_START_OBJECT_RETURN && cpu.pc==(jp?0x4622:0x4628) &&
   cpu.sp==0xeb && cpu.a==0x37 && cpu.x==0x12);
 /* Selected $D695/$D6A8 second far call. $F0 is the live PHX byte.
  * The stack below it is the selected $D663/$D676 frame, not $CF31. */
 memset(ram,0,8192);
 w(ram,0xea,1,jp?0x4621:0x4627); ram[0x1ed]=0x6a;
 w(ram,0xea,4,jp?0xd699:0xd6ac); ram[0x1f0]=0x12;
 w(ram,0xea,7,jp?0xd81d:0xd830); w(ram,0xea,9,jp?0x4577:0x457d);
 w(ram,0xea,11,jp?0xcc94:0xcca7); w(ram,0xea,13,jp?0x4577:0x457d);
 w(ram,0xea,15,jp?0x4621:0x4627); ram[0x1fb]=0x69;
 w(ram,0xea,18,jp?0x4204:0x4207); w(ram,0xea,20,0x403f);
 cpu=(TheronV1ColdCpu){.pc=0xd2ed,.sp=0xea,.x=2,.y=4};
 for(unsigned i=0xeb;i<=0xff;i++) {
  if(i==0xf0) continue; /* PHX value is data */
  ram[0x100u+i]^=1;
  C(theron_v1_startup_object_step(&bus,&cpu,&n,jp)==THERON_START_OBJECT_INVALID &&
    cpu.pc==0xd2ed && cpu.sp==0xea);
  ram[0x100u+i]^=1;
 }
 C(theron_v1_startup_object_step(&bus,&cpu,&n,jp)==THERON_START_OBJECT_CALL &&
   cpu.pc==(jp?0x453a:0x4540) && cpu.sp==0xe8);
 steps=0;
 while(cpu.pc==(jp?0x453a:0x4540) || theron_v1_native_game_command_helper_owns(&bus,cpu.pc,jp))
  C(theron_v1_native_game_command_helper_step(&bus,&cpu,jp,&n) && ++steps<80);
 C(cpu.pc==0xd2f1 && cpu.sp==0xe8);
 ram[0x36]=0x42; ram[0x37]=0x81;
 C(theron_v1_startup_object_step(&bus,&cpu,&n,jp)==THERON_START_OBJECT_STEP &&
   cpu.pc==0xd2f8 && cpu.sp==0xe8 && ram[0xb6]==0x42 && ram[0xb7]==0x81);
 cpu.x=2; cpu.y=4; ram[0x9bf+(jp?0u:1u)+2u]=0x21;
 ram[0x9c3+(jp?0u:1u)+2u]=1;
 steps=0;
 do { r=theron_v1_startup_object_step(&bus,&cpu,&n,jp);
  C(r!=THERON_START_OBJECT_INVALID && ++steps<10);
 } while(r==THERON_START_OBJECT_STEP);
 C(r==THERON_START_OBJECT_BOUNDARY && cpu.pc==0xd304 && cpu.sp==0xe7 &&
   cpu.x==4 && cpu.y==2 && ram[0xba]==0x21 && ram[0xbb]==1);
 /* Resume after the separately owned $D304 far call. */
 cpu.pc=0xd309; ram[0xb8]=0x22; ram[0xb9]=2; ram[0x7a1]=0x5a;
 steps=0;
 do { r=theron_v1_startup_object_step(&bus,&cpu,&n,jp);
  C(r!=THERON_START_OBJECT_INVALID && ++steps<30);
 } while(r==THERON_START_OBJECT_STEP);
 C(r==THERON_START_OBJECT_BOUNDARY && cpu.pc==0xd330 && cpu.sp==0xe7 &&
   ram[0x16]==0x22 && ram[0x17]==2 && ram[7]==0x5a);
 /* Type-six $D428 → $54AB/$54AD, selected far parent. */
 memset(ram,0,8192);
 w(ram,0xe6,1,0xd42a); ram[0x1e9]=0x12;
 w(ram,0xe6,4,jp?0x4621:0x4627); ram[0x1ec]=0x6a;
 w(ram,0xe6,7,jp?0x5da1:0x5da3); w(ram,0xe6,9,jp?0xd665:0xd678);
 w(ram,0xe6,11,jp?0xd81d:0xd830); w(ram,0xe6,13,jp?0x4577:0x457d);
 w(ram,0xe6,15,jp?0xcc94:0xcca7); w(ram,0xe6,17,jp?0x4577:0x457d);
 w(ram,0xe6,19,jp?0x4621:0x4627); ram[0x1fb]=0x69;
 w(ram,0xe6,22,jp?0x4204:0x4207); w(ram,0xe6,24,0x403f);
 cpu=(TheronV1ColdCpu){.pc=jp?0x54ab:0x54ad,.sp=0xe6};
 for(unsigned i=0xe7;i<=0xff;i++) {
  if(i==0xe9) continue;
  ram[0x100u+i]^=1;
  C(theron_v1_startup_object_step(&bus,&cpu,&n,jp)==THERON_START_OBJECT_INVALID &&
    cpu.sp==0xe6 && cpu.pc==(jp?0x54ab:0x54ad));
  ram[0x100u+i]^=1;
 }
 unsigned code_at=(jp?0x54abu:0x54adu)&8191u;
 cd[code_at]^=1;
 C(theron_v1_startup_object_step(&bus,&cpu,&n,jp)==THERON_START_OBJECT_INVALID);
 cd[code_at]^=1;
 C(theron_v1_startup_object_step(&bus,&cpu,&n,jp)==THERON_START_OBJECT_STEP &&
   cpu.pc==(jp?0x5262:0x5267) && cpu.sp==0xe4 && n==7);
 C(theron_v1_startup_object_step(&bus,&cpu,&n,jp)==THERON_START_OBJECT_STEP &&
   cpu.a==2 && n==2);
 C(theron_v1_startup_object_step(&bus,&cpu,&n,jp)==THERON_START_OBJECT_CALL &&
   cpu.pc==(jp?0x51c5:0x51ca) && cpu.sp==0xe2 && n==7);
 /* Supply a constructed $51C5/$51CA RTS result at its caller boundary. */
 cpu.sp=0xe4; cpu.pc=jp?0x5267:0x526c; cpu.a=0x65;
 steps=0;
 do { uint16_t pc=cpu.pc; r=theron_v1_startup_object_step(&bus,&cpu,&n,jp);
  if(r==THERON_START_OBJECT_INVALID) fprintf(stderr,"direction pc=%04x sp=%02x\n",pc,cpu.sp);
  C(r!=THERON_START_OBJECT_INVALID && ++steps<30);
 } while(r==THERON_START_OBJECT_STEP);
 C(r==THERON_START_OBJECT_CALL && cpu.pc==(jp?0x44f1:0x44f7) && cpu.sp==0xe4 &&
   ram[0x14]==(jp?0xe0:0x63) && ram[0x15]==0x9a);
 /* Execute the real selected $51C5 reader and its builder using the
  * shared tile helper. Only the caller frame is constructed. */
 TheronV1NativeSceneTileHelperSource tile={0};
 C(theron_v1_native_scene_tile_helper_read(raw,(size_t)len,md5,&tile));
 memset(ram,0,8192); ram[0]=0x68; ram[0x36]=1;
 w(ram,0xe2,1,jp?0x5266:0x526b);
 w(ram,0xe2,3,jp?0x54ad:0x54af);
 w(ram,0xe2,5,0xd42a); ram[0x1e9]=0x12;
 w(ram,0xe2,8,jp?0x4621:0x4627); ram[0x1ec]=0x6a;
 w(ram,0xe2,11,jp?0x5da1:0x5da3); w(ram,0xe2,13,jp?0xd665:0xd678);
 w(ram,0xe2,15,jp?0xd81d:0xd830); w(ram,0xe2,17,jp?0x4577:0x457d);
 w(ram,0xe2,19,jp?0xcc94:0xcca7); w(ram,0xe2,21,jp?0x4577:0x457d);
 w(ram,0xe2,23,jp?0x4621:0x4627); ram[0x1fb]=0x69;
 w(ram,0xe2,26,jp?0x4204:0x4207); w(ram,0xe2,28,0x403f);
 cpu=(TheronV1ColdCpu){.pc=jp?0x51c5:0x51ca,.sp=0xe2,.a=2,.x=0x12};
 unsigned maps=0; steps=0;
 while(cpu.pc!=(jp?0x5267:0x526c)) {
  uint16_t pc=cpu.pc;
  TheronV1NativeSceneTileHelperResult tr=theron_v1_native_scene_tile_helper_step(&tile,&bus,&cpu,&n);
  if(tr==THERON_NATIVE_TILE_HELPER_INVALID)
   fprintf(stderr,"tile jp=%d pc=%04x sp=%02x step=%u\n",jp,pc,cpu.sp,steps);
  C(tr!=THERON_NATIVE_TILE_HELPER_INVALID && n && ++steps<100000);
  if(pc==(jp?0x44f6:0x44fc)) { C(bus.mpr[4]==cpu.a); ++maps; }
 }
 C(cpu.sp==0xe4 && maps==0); /* map4 is called later by $54AB */
 /* $54AB/$54AD subsequently calls the MPR4 mapper. */
 /* Match the live selected type-six mapper state, including the
  * dynamic MPR3 and the saved X byte below the two JSR returns. */
 bus.mpr[3]=0x75; ram[0x1e9]=0;
 w(ram,0xe4,1,jp?0x54cc:0x54ce);
 cpu=(TheronV1ColdCpu){.pc=jp?0x44f1:0x44f7,.sp=0xe4,.a=0x0b,
                       .x=0,.y=2,.p=0};
 ram[0x1e7]^=1;
 C(theron_v1_native_scene_tile_helper_step(&tile,&bus,&cpu,&n)==THERON_NATIVE_TILE_HELPER_INVALID);
 ram[0x1e7]^=1;
 unsigned addr=(jp?0x44f1u:0x44f7u)&8191u;
 cd[addr]^=1;
 C(theron_v1_native_scene_tile_helper_step(&tile,&bus,&cpu,&n)==THERON_NATIVE_TILE_HELPER_INVALID);
 cd[addr]^=1;
 steps=0;
 while(cpu.pc!=(jp?0x54cdu:0x54cfu)) {
  TheronV1NativeSceneTileHelperResult tr=theron_v1_native_scene_tile_helper_step(&tile,&bus,&cpu,&n);
  C(tr!=THERON_NATIVE_TILE_HELPER_INVALID && n && ++steps<12);
 }
 C(cpu.sp==0xe6 && cpu.a==0x0b && cpu.p==0 && bus.mpr[4]==0x73);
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
 return run(jp,THERON_TRACK02_MD5_JP_BIN,true) &&
        run(us,THERON_TRACK02_MD5_US_BIN,false)?0:1;
}
