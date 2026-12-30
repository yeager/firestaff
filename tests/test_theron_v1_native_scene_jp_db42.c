#include "../src/theron/theron_v1_native_scene_jp_db42.h"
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
 const uint8_t mpr[]={0xff,0xf8,0x68,0x74,0x7a,0x70,0x6f,0};
 TheronV1SceneColdMappedBus bus;
 assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 static const uint8_t frame[]={0x21,0x46,0x69,0x97,0xaf,0x77,0xb7,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1f1,frame,sizeof frame); ram[0]=0x68;
 TheronV1ColdCpu cpu={.pc=0xdb42,.sp=0xf0,.p=0x12,.y=0xff},before=cpu;
 unsigned cycles=0;
 /* The live trampoline is patched to the caller selected by the
  * cursor. A matching stack without that source caller is invalid. */
 assert(!jbdb_frame(&bus));
 assert(theron_v1_scene_cold_bus_write(&bus,0xb026,0x75));
 assert(theron_v1_scene_cold_bus_write(&bus,0xb027,0xb7));
 assert(jbdb_frame(&bus)); ram[0x1f6]^=1;
 assert(!jbdb_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu)); ram[0x1f6]^=1;
 bool mapped=false;
 for(unsigned i=0;i<1000 && cpu.pc!=0x4622;i++) {
  if(cpu.pc==0x44ec) mapped=true;
  assert(jbdb_step(&bus,&cpu,&cycles));
 }
 assert(mapped && cpu.pc==0x4622 && cpu.sp==0xf2 && bus.mpr[3]==0x74);
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x79));
 ram[0x1f6]=0xd0;
 assert(!jbdb_frame(&bus)); /* $B7D0 requires $B7CE. */
 assert(theron_v1_scene_cold_bus_write(&bus,0xb026,0xce));
 cpu=(TheronV1ColdCpu){.pc=0xdb42,.sp=0xf0,.p=0x12,.y=0xff};
 assert(jbdb_frame(&bus)); mapped=false;
 for(unsigned i=0;i<1000 && cpu.pc!=0x4622;i++) {
  if(cpu.pc==0x44ec) mapped=true;
  assert(jbdb_step(&bus,&cpu,&cycles));
 }
 assert(mapped && cpu.pc==0x4622 && cpu.sp==0xf2 && bus.mpr[3]==0x74);
 /* $B501's row trampoline retains its own $B52C return. */
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x7b));
 assert(theron_v1_scene_cold_bus_write(&bus,0xb026,1));
 assert(theron_v1_scene_cold_bus_write(&bus,0xb027,0xb5));
 memcpy(ram+0x1f1,frame,sizeof frame); ram[0x1f6]=0x2c; ram[0x1f7]=0xb5;
 cpu=(TheronV1ColdCpu){.pc=0xdb42,.sp=0xf0,.p=0x12,.y=0xff};
 assert(jbdb_frame(&bus)); ram[0x1f6]^=1; assert(!jbdb_frame(&bus)); ram[0x1f6]^=1;
 mapped=false;
 for(unsigned i=0;i<1000 && cpu.pc!=0x4622;i++) {
  if(cpu.pc==0x44ec) mapped=true;
  assert(jbdb_step(&bus,&cpu,&cycles));
 }
 assert(mapped && cpu.pc==0x4622 && cpu.sp==0xf2 && bus.mpr[3]==0x74);
 puts("PASS: qualified JP row projection"); return 0;
}
