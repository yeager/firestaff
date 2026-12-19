#include "theron_v1_startup_object.h"
#include "theron_v1_native_game_command.h"
#include "theron_v1_scene_media_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define C(x) do { if (!(x)) { fprintf(stderr,"line %d: %s\n",__LINE__,#x); goto done; } } while (0)
static void w(uint8_t *ram,uint8_t sp,unsigned off,uint16_t v)
{
 ram[0x100u|(uint8_t)(sp+off)]=(uint8_t)v;
 ram[0x100u|(uint8_t)(sp+off+1u)]=(uint8_t)(v>>8);
}
static void setup(uint8_t *ram,bool jp,bool geometry)
{
 uint8_t sp=geometry?0xe3:0xe4;
 unsigned n=1;
 w(ram,sp,n,jp?0x4621:0x4627); ram[0x100u|(uint8_t)(sp+n+2u)]=0x6a;
 w(ram,sp,n+3u,geometry?(jp?0x5da1:0x5da3):(jp?0xd699:0xd6ac)); n+=5;
 if (geometry) { w(ram,sp,n,jp?0xd678:0xd68b); n+=2; } else ++n;
 w(ram,sp,n,jp?0x4621:0x4627); ram[0x100u|(uint8_t)(sp+n+2u)]=0x6d;
 w(ram,sp,n+3u,0xcf31); w(ram,sp,n+5u,jp?0x4577:0x457d);
 w(ram,sp,n+7u,jp?0x4621:0x4627); ram[0x100u|(uint8_t)(sp+n+9u)]=0x6a;
 w(ram,sp,n+10u,jp?0xcc0d:0xcc20); w(ram,sp,n+12u,jp?0x4577:0x457d);
 w(ram,sp,n+14u,jp?0x4621:0x4627); ram[0x100u|(uint8_t)(sp+n+16u)]=0x69;
 w(ram,sp,n+17u,jp?0x4204:0x4207); w(ram,sp,n+19u,0x403f);
}
static bool run(const char *path,const char *md5,bool jp)
{
 bool ok=false; FILE *f=fopen(path,"rb"); uint8_t *raw=NULL,*ram=NULL,*cd=NULL;
 uint8_t backup[2048]={0}; TheronV1SceneColdMappedBus bus;
 TheronV1ColdCpu cpu={0}; unsigned n=0; TheronV1StartupObjectResult r;
 C(f && !fseek(f,0,SEEK_END)); long len=ftell(f);
 C(len>0 && !fseek(f,0,SEEK_SET)); raw=malloc((size_t)len);
 ram=calloc(1,8192); cd=calloc(1,262144);
 C(raw && ram && cd && fread(raw,1,(size_t)len,f)==(size_t)len);
 fclose(f); f=NULL;
 C(theron_v1_track02_raw_bytes_match_md5(raw,(size_t)len,md5));
 size_t base=jp?0x81800u:0x82000u;
 for (unsigned i=0;i<5u*8192u;i++) {
  size_t o=base+i, physical=o/2048u*2352u+16u+o%2048u;
  C(physical<(size_t)len); cd[i]=raw[physical];
 }
 cd[0x36]=jp?0x4a:0x50;
 uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x6b,0x6c,0};
 TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
 C(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 setup(ram,jp,true); cpu=(TheronV1ColdCpu){.pc=0xd3fd,.sp=0xe3,.x=0x12};
 ram[0x36]=ram[0x37]=0xff;
 ram[0x1e4]^=1; C(theron_v1_startup_object_step(&bus,&cpu,&n,jp)==THERON_START_OBJECT_INVALID);
 ram[0x1e4]^=1;
 unsigned steps=0;
 do { r=theron_v1_startup_object_step(&bus,&cpu,&n,jp); C(r!=THERON_START_OBJECT_INVALID && ++steps<20); }
 while(r==THERON_START_OBJECT_STEP);
 C(r==THERON_START_OBJECT_RETURN && cpu.pc==(jp?0x4622:0x4628) && cpu.sp==0xe5);
 memset(ram,0,8192); setup(ram,jp,true); ram[0x37]=0x14;
 cpu=(TheronV1ColdCpu){.pc=0xd3fd,.sp=0xe3,.x=0x12};
 cd[0x8000u+(0xd3fdu&8191u)]^=1;
 C(theron_v1_startup_object_step(&bus,&cpu,&n,jp)==THERON_START_OBJECT_INVALID);
 cd[0x8000u+(0xd3fdu&8191u)]^=1;
 steps=0;
 do { r=theron_v1_startup_object_step(&bus,&cpu,&n,jp); C(r!=THERON_START_OBJECT_INVALID && ++steps<40); }
 while(r==THERON_START_OBJECT_STEP);
 C(r==THERON_START_OBJECT_CALL && cpu.pc==(jp?0x5488:0x548a));
 /* Model the external child's RTS and its source-owned $14 pointer. */
 cpu.sp=(uint8_t)(cpu.sp+2u); cpu.pc=0xd41d; ram[0x14]=0x40; ram[0x15]=0x20; ram[0x40]=0x37;
 steps=0;
 do { uint16_t pc=cpu.pc; r=theron_v1_startup_object_step(&bus,&cpu,&n,jp); if(r==THERON_START_OBJECT_INVALID) fprintf(stderr,"bad pc=%04x sp=%02x\n",pc,cpu.sp); C(r!=THERON_START_OBJECT_INVALID && ++steps<10); }
 while(r==THERON_START_OBJECT_STEP);
 C(r==THERON_START_OBJECT_RETURN && cpu.pc==(jp?0x4622:0x4628) && cpu.a==0x37 && cpu.x==0x12);
 memset(ram,0,8192); setup(ram,jp,false);
 cpu=(TheronV1ColdCpu){.pc=0xd2ed,.sp=0xe4};
 C(theron_v1_startup_object_step(&bus,&cpu,&n,jp)==THERON_START_OBJECT_CALL &&
   cpu.pc==(jp?0x453a:0x4540) && cpu.sp==0xe2 && n==7);
 /* Execute the real inline helper; the selector byte precedes TII. */
 steps=0;
 while(cpu.pc==(jp?0x453a:0x4540) || theron_v1_native_game_command_helper_owns(&bus,cpu.pc,jp)) {
  C(theron_v1_native_game_command_helper_step(&bus,&cpu,jp,&n) && ++steps<80);
 }
 C(cpu.pc==0xd2f1 && cpu.sp==0xe2);
 ram[0x36]=0x42; ram[0x37]=0x81;
 C(theron_v1_startup_object_step(&bus,&cpu,&n,jp)==THERON_START_OBJECT_STEP &&
   cpu.pc==0xd2f8 && cpu.sp==0xe2 && n==29 && ram[0xb6]==0x42 && ram[0xb7]==0x81);
 cpu.x=2; cpu.y=4;
 ram[0x9bf+(jp?0u:1u)+2u]=0x21;
 ram[0x9c3+(jp?0u:1u)+2u]=0x01;
 steps=0;
 do { r=theron_v1_startup_object_step(&bus,&cpu,&n,jp);
  C(r!=THERON_START_OBJECT_INVALID && ++steps<10);
 } while(r==THERON_START_OBJECT_STEP);
 C(r==THERON_START_OBJECT_BOUNDARY && cpu.pc==0xd304 && cpu.sp==0xe1 &&
   cpu.x==4 && cpu.y==2 && ram[0xba]==0x21 && ram[0xbb]==1);
 /* The far gateway owns $D304. Resume at the actual post-call boundary. */
 cpu.pc=0xd309; ram[0xb8]=0x22; ram[0xb9]=2; ram[0x7a1]=0x5a;
 steps=0;
 do { r=theron_v1_startup_object_step(&bus,&cpu,&n,jp);
  C(r!=THERON_START_OBJECT_INVALID && ++steps<30);
 } while(r==THERON_START_OBJECT_STEP);
 C(r==THERON_START_OBJECT_BOUNDARY && cpu.pc==0xd330 && cpu.sp==0xe1 &&
   ram[0x16]==0x22 && ram[0x17]==2 && ram[7]==0x5a);
 cpu.pc=0xd313; ram[0xb8]=0; ram[0xb9]=0;
 steps=0;
 do { r=theron_v1_startup_object_step(&bus,&cpu,&n,jp);
  C(r!=THERON_START_OBJECT_INVALID && ++steps<12);
 } while(r==THERON_START_OBJECT_STEP);
 C(r==THERON_START_OBJECT_BOUNDARY && cpu.pc==0xd358 && ram[9]==0xc1);
 /* Both far calls start at the same stack depth. Only the raw
  * $CF57 return and its inner JSR differ from the $CF31 path. */
 memset(ram,0,8192); setup(ram,jp,true);
 w(ram,0xe3,6,jp?0xd665:0xd678);
 w(ram,0xe3,11,0xcf5b);
 cpu=(TheronV1ColdCpu){.pc=0xd3fd,.sp=0xe3,.x=0x12};
 ram[0x36]=ram[0x37]=0xff;
 ram[0x1ee]^=1;
 C(theron_v1_startup_object_step(&bus,&cpu,&n,jp)==THERON_START_OBJECT_INVALID);
 ram[0x1ee]^=1; steps=0;
 do { r=theron_v1_startup_object_step(&bus,&cpu,&n,jp);
  C(r!=THERON_START_OBJECT_INVALID && ++steps<20);
 } while(r==THERON_START_OBJECT_STEP);
 C(r==THERON_START_OBJECT_RETURN && cpu.pc==(jp?0x4622:0x4628) && cpu.sp==0xe5);
 memset(ram,0,8192); setup(ram,jp,false);
 w(ram,0xe4,10,0xcf5b);
 cpu=(TheronV1ColdCpu){.pc=0xd2ed,.sp=0xe4,.x=0x12};
 ram[0x1ee]^=1;
 C(theron_v1_startup_object_step(&bus,&cpu,&n,jp)==THERON_START_OBJECT_INVALID);
 ram[0x1ee]^=1;
 C(theron_v1_startup_object_step(&bus,&cpu,&n,jp)==THERON_START_OBJECT_CALL &&
   cpu.pc==(jp?0x453a:0x4540) && cpu.sp==0xe2 && n==7);
 steps=0;
 while(cpu.pc==(jp?0x453a:0x4540) || theron_v1_native_game_command_helper_owns(&bus,cpu.pc,jp))
  C(theron_v1_native_game_command_helper_step(&bus,&cpu,jp,&n) && ++steps<80);
 C(cpu.pc==0xd2f1 && cpu.sp==0xe2);
 C(theron_v1_startup_object_step(&bus,&cpu,&n,jp)==THERON_START_OBJECT_STEP &&
   cpu.pc==0xd2f8 && cpu.sp==0xe2 && n==29);
 C(theron_v1_startup_object_step(&bus,&cpu,&n,jp)==THERON_START_OBJECT_STEP &&
   cpu.pc==0xd2f9 && cpu.sp==0xe1 && n==3);
 ok=true;
done: if(f) fclose(f); free(raw); free(ram); free(cd); return ok;
}
int main(void)
{
 const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
 if(!jp || !us) return 77;
 if(!run(jp,THERON_TRACK02_MD5_JP_BIN,true) || !run(us,THERON_TRACK02_MD5_US_BIN,false)) return 1;
 puts("PASS: original JP/US object geometry and direction prefixes"); return 0;
}
