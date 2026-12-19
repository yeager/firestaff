#include "theron_v1_native_startup_d55f.h"
#include "theron_v1_native_startup_5d97.h"
#include "theron_v1_native_startup_digits.h"
#include "theron_v1_native_startup_index.h"
#include "theron_v1_native_game_command.h"
#include "theron_v1_track02.h"
#include "theron_v1_dungeon_handoff.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr,"line %d: %s\n",__LINE__,#x); goto done; } } while (0)
static void word(uint8_t *ram,uint8_t sp,unsigned off,uint16_t v)
{
 ram[0x100u|(uint8_t)(sp+off+1u)]=(uint8_t)v;
 ram[0x100u|(uint8_t)(sp+off+2u)]=(uint8_t)(v>>8);
}
static bool run(const char *path,const char *md5,bool jp)
{
 bool ok=false; FILE *f=fopen(path,"rb"); uint8_t *track=NULL,*ram=NULL,*cd=NULL;
 uint8_t backup[2048]={0};
 CHECK(f && !fseek(f,0,SEEK_END)); long size=ftell(f);
 CHECK(size>0 && !fseek(f,0,SEEK_SET)); track=malloc((size_t)size);
 ram=calloc(1,8192); cd=calloc(1,262144);
 CHECK(track && ram && cd && fread(track,1,(size_t)size,f)==(size_t)size);
 fclose(f); f=NULL;
 CHECK(theron_v1_track02_raw_bytes_match_md5(track,(size_t)size,md5));
 /* The source is projected from the authenticated Track02 user sectors.
  * The frame is a constructed ABI fixture, not a captured gameplay state. */
 size_t base=jp?0x81800u:0x82000u;
 for (unsigned i=0;i<5u*8192u;i++) {
  size_t off=base+i, physical=(off/2048u)*2352u+16u+off%2048u;
  CHECK(physical<(size_t)size); cd[i]=track[physical];
 }
 uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x6b,0x6c,0};
 TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdMappedBus bus;
 CHECK(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 const uint8_t sp=0xf3;
 word(ram,sp,0,jp?0x4621:0x4627); ram[0x1f6]=0x6a;
 word(ram,sp,3,jp?0xcbef:0xcc04); word(ram,sp,5,jp?0x4577:0x457d);
 word(ram,sp,7,jp?0x4621:0x4627); ram[0x1fd]=0x69;
 word(ram,sp,10,jp?0x4204:0x4207); word(ram,sp,12,0x403f);
 TheronV1ColdCpu cpu={0xd55f,0x35,0x04,0x02,0,sp};
 unsigned cycles=0;
 CHECK(theron_v1_startup_d55f_step(&bus,&cpu,&cycles,jp)==THERON_D55F_CALL);
 CHECK(cpu.pc==(jp?0x453a:0x4540) && cpu.sp==0xf1 && cycles==7 &&
       ram[0x1f2]==0x61 && ram[0x1f3]==0xd5);
 /* Execute the real inline trampoline. Its reverse-copy frame remains
  * underneath the continuation, even though the selector has returned. */
 unsigned helper_steps=0;
 while (cpu.pc!=0xd563) {
  CHECK(theron_v1_native_game_command_helper_step(&bus,&cpu,jp,&cycles));
  CHECK(++helper_steps<100);
 }
 CHECK(cpu.sp==0xf1 && ram[0x1f2]==(jp?0x77:0x7d) && ram[0x1f3]==0x45);
 CHECK(theron_v1_startup_d55f_step(&bus,&cpu,&cycles,jp)==THERON_D55F_STEP);
 CHECK(cpu.pc==0xd565 && cpu.sp==0xf1 && ram[0xbb]==4 && cycles==4);
 CHECK(theron_v1_startup_d55f_step(&bus,&cpu,&cycles,jp)==THERON_D55F_STEP);
 CHECK(cpu.pc==0xd567 && cpu.a==4 && cycles==4);
 CHECK(theron_v1_startup_d55f_step(&bus,&cpu,&cycles,jp)==THERON_D55F_CALL);
 CHECK(cpu.pc==(jp?0x5d97:0x5d99) && cpu.sp==0xef &&
       ram[0x1f0]==0x69 && ram[0x1f1]==0xd5);
 /* The saved X/Y occupy one byte above the reverse trampoline. */
 cpu=(TheronV1ColdCpu){0xd5e2,0x35,0x04,0x02,0,0xf1};
 CHECK(theron_v1_startup_d55f_step(&bus,&cpu,&cycles,jp)==THERON_D55F_STEP);
 CHECK(cpu.pc==0xd5e3 && cpu.sp==0xf0 && ram[0x1f1]==4 && cycles==3);
 CHECK(theron_v1_startup_d55f_step(&bus,&cpu,&cycles,jp)==THERON_D55F_STEP);
 CHECK(theron_v1_startup_d55f_step(&bus,&cpu,&cycles,jp)==THERON_D55F_STEP);
 CHECK(theron_v1_startup_d55f_step(&bus,&cpu,&cycles,jp)==THERON_D55F_CALL);
 CHECK(cpu.pc==(jp?0x5b8d:0x5b8f) && cpu.sp==0xee && ram[0x1ef]==0xe9 && ram[0x1f0]==0xd5);
 cpu.pc=0xd5ea; cpu.sp=0xf0;
 CHECK(theron_v1_startup_d55f_step(&bus,&cpu,&cycles,jp)==THERON_D55F_STEP);
 CHECK(cpu.pc==0xd5eb && cpu.sp==0xf1 && cpu.x==4 && cycles==4);
 cpu=(TheronV1ColdCpu){0xd5fb,0x35,0x04,0x02,0,0xf1};
 CHECK(theron_v1_startup_d55f_step(&bus,&cpu,&cycles,jp)==THERON_D55F_STEP);
 CHECK(cpu.pc==0xd5fc && cpu.sp==0xf0 && ram[0x1f1]==2);
 CHECK(theron_v1_startup_d55f_step(&bus,&cpu,&cycles,jp)==THERON_D55F_STEP);
 CHECK(theron_v1_startup_d55f_step(&bus,&cpu,&cycles,jp)==THERON_D55F_CALL);
 CHECK(cpu.pc==0xd4ba && cpu.sp==0xee && ram[0x1ef]==0 && ram[0x1f0]==0xd6);
 cpu.pc=0xd601; cpu.sp=0xf0;
 CHECK(theron_v1_startup_d55f_step(&bus,&cpu,&cycles,jp)==THERON_D55F_STEP);
 CHECK(cpu.pc==0xd602 && cpu.sp==0xf1 && cpu.y==2 && cycles==4);
 uint8_t saved_ram[8192]; memcpy(saved_ram,ram,sizeof saved_ram);
 TheronV1ColdCpu saved_cpu=cpu;
 /* Exercise each source PHX/PHY, separately owned JSR, and matching
  * PLX/PLY in the second-scene frame. The instructions after each pop
  * must use the restored stack depth. */
 word(ram,0xf1,0,jp?0x4621:0x4627); ram[0x1f4]=0x6a;
 word(ram,0xf1,3,jp?0xcbf1:0xcc04); word(ram,0xf1,5,jp?0x4577:0x457d);
 word(ram,0xf1,7,jp?0x4621:0x4627); ram[0x1fb]=0x69;
 word(ram,0xf1,10,jp?0x4204:0x4207); word(ram,0xf1,12,0x403f);
 word(ram,0xef,0,jp?0x4577:0x457d);
 const uint16_t pushes[]={0xd5e2,0xd5fb,0xd617};
 const uint16_t calls[]={0xd5e7,0xd5fe,0xd61c};
 const uint16_t pops[]={0xd5ea,0xd601,0xd61f};
 const uint16_t nexts[]={0xd5f4,0xd60a,0xd627};
 for (unsigned j=0;j<3;j++) {
  cpu=(TheronV1ColdCpu){pushes[j],0x35,0x04,0x02,0,0xef};
  unsigned count=0;
  while (cpu.pc!=calls[j]) {
   CHECK(theron_v1_startup_d55f_step(&bus,&cpu,&cycles,jp)==THERON_D55F_STEP);
   CHECK(cycles && cpu.sp==0xee && ++count<5);
  }
  CHECK(theron_v1_startup_d55f_step(&bus,&cpu,&cycles,jp)==THERON_D55F_CALL);
  CHECK(cpu.sp==0xec && cycles==7);
  cpu.sp+=2; cpu.pc=pops[j]; /* The separately owned callee has returned. */
  CHECK(theron_v1_startup_d55f_step(&bus,&cpu,&cycles,jp)==THERON_D55F_STEP);
  CHECK(cpu.sp==0xef && cycles==4);
  while (cpu.pc!=nexts[j]) {
   CHECK(theron_v1_startup_d55f_step(&bus,&cpu,&cycles,jp)==THERON_D55F_STEP);
   CHECK(cpu.sp==0xef && cycles && ++count<20);
  }
 }
 memcpy(ram,saved_ram,sizeof saved_ram); cpu=saved_cpu;
 /* A mismatched outer return and a modified code byte must fail closed. */
 cpu=(TheronV1ColdCpu){0xd6a9,0x35,0x04,0x02,0,0xf1};
 ram[0x1fe]^=1;
 CHECK(theron_v1_startup_d55f_step(&bus,&cpu,&cycles,jp)==THERON_D55F_INVALID);
 ram[0x1fe]^=1; ram[0x1f2]^=1;
 CHECK(theron_v1_startup_d55f_step(&bus,&cpu,&cycles,jp)==THERON_D55F_INVALID);
 ram[0x1f2]^=1; unsigned index=4u*8192u+(0xd55fu&8191u);
 cd[index]^=1;
 CHECK(theron_v1_startup_d55f_step(&bus,&cpu,&cycles,jp)==THERON_D55F_INVALID);
 cd[index]^=1;
 CHECK(theron_v1_startup_d55f_step(&bus,&cpu,&cycles,jp)==THERON_D55F_RETURN);
 CHECK(cpu.pc==(jp?0x4578:0x457e) && cpu.sp==0xf3 && cycles==7);
 /* Both directions of the source loop branch, with explicit CPU flags. */
 cpu=(TheronV1ColdCpu){0xd574,0,0,0,0,0xf1};
 CHECK(theron_v1_startup_d55f_step(&bus,&cpu,&cycles,jp)==THERON_D55F_STEP);
 CHECK(cpu.pc==0xd56b && cycles==4);
 cpu=(TheronV1ColdCpu){0xd574,0,0,0,2,0xf1};
 CHECK(theron_v1_startup_d55f_step(&bus,&cpu,&cycles,jp)==THERON_D55F_STEP);
 CHECK(cpu.pc==0xd576 && cycles==2);
 /* Live second scene call has an additional return word. */
 word(ram,0xf1,0,jp?0x4621:0x4627); ram[0x1f4]=0x6a;
 word(ram,0xf1,3,jp?0xcbf1:0xcc04); word(ram,0xf1,5,jp?0x4577:0x457d);
 word(ram,0xf1,7,jp?0x4621:0x4627); ram[0x1fb]=0x69;
 word(ram,0xf1,10,jp?0x4204:0x4207); word(ram,0xf1,12,0x403f);
 cpu=(TheronV1ColdCpu){0xd55f,0x35,0x04,0x02,0,0xf1};
 ram[0x1f5]^=1;
 CHECK(theron_v1_startup_d55f_step(&bus,&cpu,&cycles,jp)==THERON_D55F_INVALID);
 ram[0x1f5]^=1;
 CHECK(theron_v1_startup_d55f_step(&bus,&cpu,&cycles,jp)==THERON_D55F_CALL);
 CHECK(cpu.sp==0xef && cycles==7);
 helper_steps=0;
 while(cpu.pc!=0xd563) {
  CHECK(theron_v1_native_game_command_helper_step(&bus,&cpu,jp,&cycles));
  CHECK(++helper_steps<100);
 }
 CHECK(cpu.sp==0xef && ram[0x1f0]==(jp?0x77:0x7d));
 CHECK(theron_v1_startup_d55f_step(&bus,&cpu,&cycles,jp)==THERON_D55F_STEP);
 CHECK(theron_v1_startup_d55f_step(&bus,&cpu,&cycles,jp)==THERON_D55F_STEP);
 CHECK(theron_v1_startup_d55f_step(&bus,&cpu,&cycles,jp)==THERON_D55F_CALL);
 CHECK(cpu.pc==(jp?0x5d97:0x5d99) && cpu.sp==0xed);
 CHECK(theron_v1_startup_5d97_step(&bus,&cpu,&cycles,jp)==THERON_D55F_CALL);
 CHECK(cpu.sp==0xeb && cpu.pc==(jp?0x45dd:0x45e3));
 /* At digit/index entry the JSR word is above the reverse frame. */
 word(ram,0xed,0,0xd59c);
 cpu=(TheronV1ColdCpu){0xd4ba,0,0,0,0,0xed};
 CHECK(theron_v1_native_startup_digits_step(&bus,&cpu,&cycles,jp));
 word(ram,0xed,0,0xd65f);
 cpu=(TheronV1ColdCpu){jp?0x5b8d:0x5b8f,0,0,0,0,0xed};
 CHECK(theron_v1_native_startup_index_step(&bus,&cpu,&cycles,jp));
 ram[0x1fe]^=1;
 CHECK(!theron_v1_native_startup_index_step(&bus,&cpu,&cycles,jp));
 ram[0x1fe]^=1;
 ok=true;
done:
 if (f) fclose(f);
 free(track); free(ram); free(cd);
 return ok;
}
int main(void)
{
 const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
 const char *us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
 if(!jp || !us) return 77;
 if(!run(jp,THERON_TRACK02_MD5_JP_BIN,true) || !run(us,THERON_TRACK02_MD5_US_BIN,false)) return 1;
 puts("PASS: authentic JP/US $D55F startup callee boundaries"); return 0;
}
