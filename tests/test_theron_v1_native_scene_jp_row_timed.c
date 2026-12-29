#include "theron_v1_native_scene_jp_row_timed.h"
#include <assert.h>
#include "theron_v1_track02.h"
#include "theron_v1_dungeon_handoff.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(void)
{
 const char *path=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
 if(!path) return 77;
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
 TheronV1ColdCpu cpu={.pc=0xcc9b,.sp=0xee,.a=0xc0,.x=0,.y=0xae,.p=0x80},before=cpu;
 unsigned cycles=0;
 ram[0x1f3]^=1; assert(!jr149_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu)); ram[0x1f3]^=1;
 for(unsigned i=0;i<200 && cpu.pc!=0xcd0a;i++) {
  if(!jr149_step(&bus,&cpu,&cycles)) {fprintf(stderr,"failed pc=%04x sp=%02x p=%02x a=%02x x=%02x y=%02x mpr=%02x/%02x\n",cpu.pc,cpu.sp,cpu.p,cpu.a,cpu.x,cpu.y,bus.mpr[3],bus.mpr[4]); return 1;}
 }
 assert(cpu.pc==0xcd0a && cpu.sp==0xee && bus.mpr[3]==0x78 && bus.mpr[4]==0x79);
 assert(ram[0x9b]==0 && ram[0x9e]==0xc0 && ram[0x20]==cpu.y);
 puts("PASS: qualified JP row entry and skip continuation");
 return 0;
}
