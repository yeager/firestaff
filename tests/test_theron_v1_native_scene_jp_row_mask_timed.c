#include "theron_v1_native_scene_jp_row_mask_timed.h"
#include "theron_v1_native_scene_tile_address.h"
#include <assert.h>
#include "theron_v1_track02.h"
#include "theron_v1_dungeon_handoff.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(void)
{
 const char *path=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
 if (!path) return 77;
 FILE *f=fopen(path,"rb"); assert(f);
 unsigned char ram[8192]={0},cd[262144]={0},bram[2048]={0};
 assert(!fseek(f,0,SEEK_END)); long length=ftell(f); assert(length>0);
 rewind(f); uint8_t *track=malloc((size_t)length); assert(track);
 assert(fread(track,1,(size_t)length,f)==(size_t)length); fclose(f);
 const char *md5=THERON_TRACK02_MD5_JP_BIN;
 assert(theron_v1_track02_raw_bytes_match_md5(track,(size_t)length,md5));
 size_t offset=0;
 assert(theron_v1_track02_copy_raw_user_data_range(track,(size_t)length,md5,
     (0x81800u/2048u)*2352u+16u,sizeof cd,cd,sizeof cd,&offset)==THERON_TRACK02_SIGNAL_OK);
 TheronV1NativeSceneTileAddressSource address;
 assert(theron_v1_native_scene_tile_address_read(track,(size_t)length,md5,&address));
 free(track);
 TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=sizeof ram,
  .cd_ram=cd,.cd_size=sizeof cd,.backup_ram=bram,.backup_size=sizeof bram};
 const uint8_t mpr[]={0xff,0xf8,0x68,0x77,0x78,0x70,0x69,0};
 TheronV1SceneColdMappedBus bus;
 assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 static const uint8_t frame[]={0x9b,0xcb,0xc0,0x2b,0xd2,0xc1,0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1ef,frame,sizeof frame);
 ram[0]=0x68; ram[0x20]=1; ram[0x9d]=0x17; ram[0x9f]=0x10;
 ram[0xa0]=0xc8; ram[0xa1]=0x7a;
 ram[0xbe]=0x86; ram[0xbf]=0x6c; ram[0xc0]=0xae; ram[0xc1]=0x0f; ram[0xc2]=0x1d;
 TheronV1ColdCpu cpu={.pc=0xcc9b,.sp=0xee,.a=0xc0,.x=0,.y=0xae,.p=0x80},before=cpu;
 unsigned cycles=0;
 ram[0x1f3]^=1; assert(!jr149_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu)); ram[0x1f3]^=1;
 for(unsigned i=0;i<200 && cpu.pc!=0xcd0a;i++) {
  if(!jr149_step(&bus,&cpu,&cycles)) {fprintf(stderr,"failed pc=%04x sp=%02x p=%02x a=%02x x=%02x y=%02x mpr=%02x/%02x\n",cpu.pc,cpu.sp,cpu.p,cpu.a,cpu.x,cpu.y,bus.mpr[3],bus.mpr[4]); return 1;}
 }
 assert(cpu.pc==0xcd0a && cpu.sp==0xee && bus.mpr[3]==0x78 && bus.mpr[4]==0x79);
 assert(ram[0x9b]==0 && ram[0x9e]==0xc0 && ram[0x20]==cpu.y);
 before=cpu; ram[0x1f3]^=1;
 assert(!jr150_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu)); ram[0x1f3]^=1;
 uint8_t opcode;
 assert(theron_v1_scene_cold_bus_read(&bus,0xcd0a,&opcode));
 assert(theron_v1_scene_cold_bus_write(&bus,0xcd0a,(uint8_t)(opcode^1u)));
 assert(!jr150_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 assert(theron_v1_scene_cold_bus_write(&bus,0xcd0a,opcode));
 for(unsigned i=0;i<200 && cpu.pc!=0xcd6e;i++) {
  if(!jr150_step(&bus,&cpu,&cycles)) {fprintf(stderr,"failed pc=%04x sp=%02x p=%02x a=%02x x=%02x y=%02x mpr=%02x/%02x\n",cpu.pc,cpu.sp,cpu.p,cpu.a,cpu.x,cpu.y,bus.mpr[3],bus.mpr[4]); return 1;}
 }
 assert(cpu.pc==0xcd6e && cpu.sp==0xed && cpu.x==0x35 && cpu.a==0x6d);
 assert(ram[0x9e]==0x44 && ram[0x15]==0x6d && bus.mpr[3]==0x77 && bus.mpr[4]==0x78);
 uint8_t lo,hi;
 assert(theron_v1_scene_cold_bus_read(&bus,0xcd6f,&lo) && lo==0x35);
 assert(theron_v1_scene_cold_bus_read(&bus,0xcd70,&hi) && hi==0x6d);
 for(unsigned j=0;j<8;j++) {
  uint8_t v; assert(theron_v1_scene_cold_bus_read(&bus,0x6d35+j,&v));
  assert(theron_v1_scene_cold_bus_write(&bus,0x2082+j,v));
 }
 cpu.pc=0xcd75; before=cpu;
 unsigned transfers=0;
 for(unsigned i=0;i<1000 && cpu.pc!=0xcdc5;i++) {
  if(cpu.pc==0xcd85 || cpu.pc==0xcd98 || cpu.pc==0xcdab || cpu.pc==0xcdbe) {
   unsigned dest=cpu.pc==0xcd85?0x2062:cpu.pc==0xcd98?0x206a:cpu.pc==0xcdab?0x2072:0x207a;
   uint8_t lo,hi;
   assert(theron_v1_scene_cold_bus_read(&bus,cpu.pc+1,&lo));
   assert(theron_v1_scene_cold_bus_read(&bus,cpu.pc+2,&hi));
   uint16_t src=(uint16_t)(lo|((unsigned)hi<<8));
   assert(src==(uint16_t)((cpu.a<<8)|cpu.x));
   printf("TII %04x src=%04x dst=%04x mpr5=%02x\n",cpu.pc,src,dest,bus.mpr[5]);
   for(unsigned j=0;j<8;j++) {
    uint8_t v; assert(theron_v1_scene_cold_bus_read(&bus,src+j,&v));
    assert(theron_v1_scene_cold_bus_write(&bus,dest+j,v));
   }
   cpu.pc+=7; ++transfers; continue;
  }
  if(!jr151_step(&bus,&cpu,&cycles)) {fprintf(stderr,"failed pc=%04x sp=%02x p=%02x a=%02x x=%02x y=%02x mpr=%02x/%02x/%02x\n",cpu.pc,cpu.sp,cpu.p,cpu.a,cpu.x,cpu.y,bus.mpr[3],bus.mpr[4],bus.mpr[5]); return 1;}
 }
 assert(cpu.pc==0xcdc5 && cpu.sp==0xed && transfers==3 && ram[0x9b]==1);
 before=cpu;
  assert(theron_v1_scene_cold_bus_read(&bus,0xcdd6,&opcode));
 assert(theron_v1_scene_cold_bus_write(&bus,0xcdd6,(uint8_t)(opcode^1u)));
 assert(!jr152_step(&bus,&cpu,&cycles) && !memcmp(&before,&cpu,sizeof cpu));
 assert(theron_v1_scene_cold_bus_write(&bus,0xcdd6,opcode));
 uint8_t expected[4][8],mask[8];
 for(unsigned j=0;j<8;j++) {
  mask[j]=(uint8_t)~ram[0x82+j];
  for(unsigned k=0;k<4;k++) expected[k][j]=ram[0x62+8*k+j]&mask[j];
 }
 uint8_t saved_y=cpu.y; unsigned iterations=0;
 for(unsigned i=0;i<1000 && cpu.pc!=0xc6c3;i++) {
  if(cpu.pc==0xcdd6) ++iterations;
  if(!jr152_step(&bus,&cpu,&cycles)) {fprintf(stderr,"mask failed pc=%04x sp=%02x p=%02x x=%02x\n",cpu.pc,cpu.sp,cpu.p,cpu.x); return 1;}
 }
 assert(cpu.pc==0xc6c3 && cpu.sp==0xee && cpu.x==0xff && iterations==8 && ram[0xc0]==saved_y);
 for(unsigned j=0;j<8;j++) {
  assert(ram[0x82+j]==(uint8_t)~mask[j]);
  for(unsigned k=0;k<4;k++) assert(ram[0x62+8*k+j]==expected[k][j]);
 }
 /* The masked row enters the shared tile-address routine. */
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x72));
 assert(jr152_tile_entry(&bus,&cpu));
 ram[0x1f1]^=1; assert(!jr152_tile_entry(&bus,&cpu)); ram[0x1f1]^=1;
 assert(theron_v1_native_scene_tile_address_step(&address,&bus,&cpu,&cycles)==THERON_NATIVE_TILE_ADDRESS_STEP);
 assert(cpu.pc==0xc6c5 && cpu.a==1 && cycles==2);
 puts("PASS: qualified JP second row mask loop");
 return 0;
}
