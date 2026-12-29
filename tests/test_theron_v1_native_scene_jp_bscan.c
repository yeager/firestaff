#include "../src/theron/theron_v1_native_scene_jp_bscan.h"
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
 const uint8_t mpr[]={0xff,0xf8,0x68,0x74,0x7a,0x70,0x69,0};
 TheronV1SceneColdMappedBus bus;
 assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 static const uint8_t frame[]={0x44,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1f6,frame,sizeof frame);
 ram[1]=0x83; ram[2]=0xb7; ram[3]=0x30; ram[4]=0xb0;
 TheronV1ColdCpu cpu={.pc=0xb030,.sp=0xf5,.p=3},before=cpu;
 unsigned cycles=0;
 assert(jbscan_frame(&bus)); ram[0x1f6]^=1;
 assert(!jbscan_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu)); ram[0x1f6]^=1;
 for(unsigned i=0;i<1000 && cpu.pc!=0xb7a9;i++) assert(jbscan_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xb7a9 && cpu.sp==0xf2 && cpu.y==4);
 assert(jb29_code(&bus,0xb06b,(const uint8_t[]){0xa9,0xb7},2));
 assert(jb29_code(&bus,0x21f3,(const uint8_t[]){0x6c,0xb0,0x04,0x44,0xa2},5));
 assert(jbscan_step(&bus,&cpu,&cycles) && cpu.pc==0xc1df && cpu.sp==0xf0);
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x79));
 ram[0x1f0]=0xc1; ram[0x1f1]=0x83; ram[0x1f2]=0xb7;
 ram[3]=0xb3; ram[4]=0xb7;
 cpu.pc=0xb7b3; cpu.sp=0xf2;
 assert(jbscan_return_frame(&bus));
 assert(jbscan_step(&bus,&cpu,&cycles) && cpu.pc==0xb06d && cpu.sp==0xf4);
 for(unsigned i=0;i<1000 && cpu.pc!=0x59a3;i++) assert(jbscan_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0x59a3 && cpu.sp==0xf5 && cpu.a==0x0e);
 for(unsigned i=0;i<20 && cpu.pc!=0xb791;i++) assert(jbscan_tail_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xb791 && cpu.sp==0xf7 && ram[1]==0x44 && ram[2]==0xa2);
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x7a));
 static const uint8_t second[]={0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1f6,second,sizeof second);
 ram[1]=0xdc; ram[2]=0xb7; ram[3]=0x30; ram[4]=0xb0;
 cpu=(TheronV1ColdCpu){.pc=0xb030,.sp=0xf5,.p=3};
 assert(jbscan_frame(&bus)); ram[0x1f6]^=1;
 assert(!jbscan_step(&bus,&cpu,&cycles)); ram[0x1f6]^=1;
 for(unsigned i=0;i<1000 && cpu.pc!=0xb802;i++) assert(jbscan_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xb802 && cpu.sp==0xf2 && cpu.y==4);
 assert(jbscan_step(&bus,&cpu,&cycles) && cpu.pc==0xc1df && cpu.sp==0xf0);
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x79));
 ram[0x1f0]=0xc1; ram[0x1f1]=0xdc; ram[0x1f2]=0xb7;
 ram[3]=0x0c; ram[4]=0xb8; cpu.pc=0xb80c; cpu.sp=0xf2;
 assert(jbscan2_return_frame(&bus));
 assert(jbscan_step(&bus,&cpu,&cycles) && cpu.pc==0xb06d && cpu.sp==0xf4);
 for(unsigned i=0;i<1000 && cpu.pc!=0x59a3;i++) assert(jbscan_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0x59a3 && cpu.a==0x0e);
 for(unsigned i=0;i<20 && cpu.pc!=0xb7eau;i++) assert(jbscan_tail_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xb7ea && cpu.sp==0xf7 && ram[1]==0x4d && ram[2]==0xa2);
 puts("PASS: qualified JP inline list scan and far return"); return 0;
}
