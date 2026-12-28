#include "theron_v1_native_scene_tile_helper.h"
#include "theron_v1_native_scene_main_init.h"
#include "theron_v1_native_game_command.h"
#include "../src/theron/theron_v1_scene_init_play_attribute.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(void)
{
 const char *path=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
 if(!path) return 77;
 FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
 size_t n=(size_t)ftell(f); rewind(f);
 uint8_t *raw=malloc(n), *cd=calloc(1,THERON_COLD_BUS_CD_BYTES);
 uint8_t *ram=calloc(1,THERON_COLD_BUS_MAIN_BYTES);
 uint8_t *backup=calloc(1,THERON_COLD_BUS_BACKUP_BYTES);
 assert(raw && cd && ram && backup && fread(raw,1,n,f)==n); fclose(f);
 TheronV1NativeSceneTileHelperSource source={0};
 assert(theron_v1_native_scene_tile_helper_read(raw,n,THERON_TRACK02_MD5_JP_BIN,&source));
 for(size_t i=0;i<32u*8192u;i++) {
   size_t user=0x81800u+i, off=(user/2048u)*2352u+16u+user%2048u;
   if(off<n) cd[i]=raw[off];
 }
 TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=THERON_COLD_BUS_MAIN_BYTES,
   .cd_ram=cd,.cd_size=THERON_COLD_BUS_CD_BYTES,.backup_ram=backup,.backup_size=THERON_COLD_BUS_BACKUP_BYTES};
 TheronV1SceneColdMappedBus bus={0};
 const uint8_t mpr[]={0xff,0xf8,0x68,0x6d,0x6e,0x70,0x6e,0};
 assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 const uint8_t frame[]={0x44,0xc1,0x77,0x45,0x21,0x46,0x69,0x89,0x5d,0x09,0x42,0x3f,0x40};
 memcpy(ram+0x1f3,frame,sizeof frame);
 const uint8_t transfer[]={0xc3,0xbb,0x20,0x17,0x23,0x18,0x00};
 memcpy(cd+0x456cu-0x4000u,transfer,sizeof transfer);
 TheronV1ColdCpu cpu={.pc=0x456c,.sp=0xf2,.p=1,.a=0x18,.x=0xff,.y=0x19};
 unsigned cycles=0;
 ram[0x1f3]^=1;
 assert(theron_v1_native_scene_tile_helper_step(&source,&bus,&cpu,&cycles)==THERON_NATIVE_TILE_HELPER_INVALID);
 ram[0x1f3]^=1;
 assert(theron_v1_native_scene_tile_helper_step(&source,&bus,&cpu,&cycles)==THERON_NATIVE_TILE_HELPER_STEP);
 assert(cpu.pc==0x4573 && cycles==17+6*24);
 /* This is the subphase-6 inline copy whose 161 cycles require the
  * extended presentation budget. Its restore instructions remain live. */
 assert(cycles>53u && cycles<=209u);
 for(unsigned i=0;i<3;i++)
   assert(theron_v1_native_scene_tile_helper_step(&source,&bus,&cpu,&cycles)==
     THERON_NATIVE_TILE_HELPER_STEP);
 assert(cpu.pc==0xc145 && cpu.sp==0xf4);
 TheronV1NativeMainInitSource init_source={0};
 assert(theron_v1_native_main_init_read(raw,n,THERON_TRACK02_MD5_JP_BIN,&init_source));
 TheronV1NativeMainInit init={.active=true,.target=0xc141,.external_resume_pc=0xc145};
 assert(theron_v1_native_main_init_step(&init_source,&init,&bus,&cpu,&cycles)==
   THERON_MAIN_INIT_STEP);
 assert(cpu.pc==0xc14c && cpu.sp==0xf4 && cycles==29);
 /* The selected initializer branches through the reference and builder.
  * Their live JSR frames return to $C25B. */
 cpu.pc=0xc258; cpu.sp=0xf2;
 assert(theron_v1_native_game_command_step(&bus,&cpu,true,&cycles) && cpu.pc==0x502f);
 assert(theron_v1_native_game_command_step(&bus,&cpu,true,&cycles) && cpu.pc==0x5034);
 cpu.pc=0xc25b; cpu.sp=0xf4;
 assert(theron_v1_native_main_init_step(&init_source,&init,&bus,&cpu,&cycles)==
   THERON_MAIN_INIT_STEP);
 assert(cpu.pc==0xc25d && cpu.sp==0xf4 && cycles==4);
 static const uint8_t attr_frame[]={
   0x4d,0xc1,0x77,0x45,0x21,0x46,0x69,0x89,0x5d,0x09,0x42,0x3f,0x40
 };
 memcpy(ram+0x1f3,attr_frame,sizeof attr_frame);
 cpu=(TheronV1ColdCpu){.pc=0xc29e,.sp=0xf2,.p=3};
 ram[0x1f3]^=1;
 assert(!scene_init_play_attribute_step(&bus,&cpu,&cycles));
 ram[0x1f3]^=1;
 assert(theron_v1_scene_cold_bus_write(&bus,0x203a,0));
 assert(theron_v1_scene_cold_bus_write(&bus,0x203b,0x20));
 assert(theron_v1_scene_cold_bus_write(&bus,0x2003,0x80));
 assert(theron_v1_scene_cold_bus_write(&bus,0x20ba,0));
 for(unsigned i=0;cpu.pc!=0xc2dc && i<12;i++)
   assert(scene_init_play_attribute_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xc2dc && cpu.sp==0xf2);
 assert(theron_v1_scene_cold_bus_write(&bus,0x20ad,0));
 assert(theron_v1_scene_cold_bus_write(&bus,0x20b6,0));
 for(unsigned i=0;cpu.pc!=0xc328 && i<64;i++)
   assert(scene_init_play_attribute_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xc328 && cpu.sp==0xf2);
 assert(theron_v1_native_game_command_step(&bus,&cpu,true,&cycles) && cpu.pc==0xc32a);
 free(raw); free(cd); free(ram); free(backup);
 puts("JP play copy PASS"); return 0;
}
