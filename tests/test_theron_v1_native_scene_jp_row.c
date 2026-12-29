#include "../src/theron/theron_v1_native_scene_jp_blookup.h"
#include "../src/theron/theron_v1_native_scene_jp_render_fields.h"
#include "theron_v1_startup_sprite_target.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(int argc,char **argv)
{
 assert(argc==2); FILE *f=fopen(argv[1],"rb"); assert(f);
 unsigned char media[0x51800],ram[8192]={0},cd[262144]={0},bram[2048]={0};
 assert(fread(media,1,sizeof media,f)==sizeof media); fclose(f);
 memcpy(cd,media+0x11800,sizeof cd);
 TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=sizeof ram,
  .cd_ram=cd,.cd_size=sizeof cd,.backup_ram=bram,.backup_size=sizeof bram};
 const uint8_t mpr[]={0xff,0xf8,0x68,0x78,0x79,0x70,0x69,0};
 TheronV1SceneColdMappedBus bus;
 assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 const uint8_t frame[]={0xa7,0xc3,0x99,0xc1,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1f2,frame,sizeof frame);
 ram[1]=0xfc; ram[2]=0xb7; ram[3]=0x97; ram[4]=0xc1;
 TheronV1ColdCpu cpu={.pc=0xc200,.sp=0xf1,.a=0x7a,.x=0xc8,.y=0x7a},before=cpu;
 unsigned cycles=0;
 ram[0x1f6]^=1;
 assert(!theron_v1_startup_sprite_target_step(&bus,&cpu,&cycles,true) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f6]^=1;
 for(unsigned i=0;i<1000 && cpu.pc!=0xc247;i++)
  assert(theron_v1_startup_sprite_target_step(&bus,&cpu,&cycles,true));
 assert(cpu.pc==0xc247 && cpu.sp==0xf1);
 before=cpu; ram[0x1f6]^=1;
 assert(!jb29_render_fields_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f6]^=1;
 ram[0x98]=0;
 assert(jb29_render_fields_step(&bus,&cpu,&cycles) && cpu.pc==0xc254);
 /* The second-row return must consume its own $C3A7 frame. */
 cpu.pc=0xc2be;
 assert(jb29_render_fields_step(&bus,&cpu,&cycles) && cpu.pc==0xc3a8 && cpu.sp==0xf3);
 puts("PASS: qualified JP second-row descriptor and return"); return 0;
}
