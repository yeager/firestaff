#include "theron_v1_native_scene_jp_b368.h"
#include "theron_v1_native_scene_jp_render.h"
#include "theron_v1_track02.h"
#include "theron_v1_dungeon_handoff.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(void)
{
 const char *path=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
 if (!path) return 77;
 FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
 long n=ftell(f); assert(n>0); rewind(f); uint8_t *track=malloc((size_t)n); assert(track);
 assert(fread(track,1,(size_t)n,f)==(size_t)n); fclose(f);
 assert(theron_v1_track02_raw_bytes_match_md5(track,(size_t)n,THERON_TRACK02_MD5_JP_BIN));
 uint8_t ram[8192]={0},cd[262144]={0},bram[2048]={0}; size_t off=0;
 assert(theron_v1_track02_copy_raw_user_data_range(track,(size_t)n,THERON_TRACK02_MD5_JP_BIN,
  (0x81800u/2048u)*2352u+16u,sizeof cd,cd,sizeof cd,&off)==THERON_TRACK02_SIGNAL_OK);
 free(track);
 TheronV1SceneColdBusStorage st={.main_ram=ram,.main_size=sizeof ram,.cd_ram=cd,.cd_size=sizeof cd,
  .backup_ram=bram,.backup_size=sizeof bram};
 const uint8_t mpr[]={0xff,0xf8,0x68,0x74,0x81,0x70,0x69,0};
 TheronV1SceneColdMappedBus b; assert(theron_v1_scene_cold_bus_bind(&b,&st,mpr,false));
 assert(theron_v1_scene_cold_bus_write(&b,0xb026,0x68));
 assert(theron_v1_scene_cold_bus_write(&b,0xb027,0xb3));
 ram[1]=0x17; ram[2]=0xa2; ram[3]=0xeb; ram[4]=0xaf; ram[0x1f9]=0;
 const uint8_t frame[]={0,0,0x29,0x42,0x76,0x40}; memcpy(ram+0x1fa,frame,sizeof frame);
 ram[0x713]=0x55; ram[0x719]=0xaa;
 TheronV1ColdCpu cpu={.pc=0xb025,.sp=0xf9,.p=3},before=cpu; unsigned cycles=0;
 assert(jb368_entry(&b,&cpu)); ram[0x1fc]^=1;
 assert(!jb368_entry(&b,&cpu) && jb368_step(&b,&cpu,&cycles)<0 && !memcmp(&before,&cpu,sizeof cpu));
 ram[0x1fc]^=1;
 int r=0;
 for(unsigned i=0;i<20 && r==0;i++) {r=jb368_step(&b,&cpu,&cycles); assert(r>=0 && cycles);}
 assert(r==1 && cpu.pc==0xc1df && cpu.sp==0xf5);
 assert(ram[0x71d]==0x55 && ram[0x71e]==0xaa);
 assert(ram[0x1f6]==0x7c && ram[0x1f7]==0xb3);
 /* Simulate the clip's return, retaining its original caller frame. */
 cpu.pc=0xb384; cpu.sp=0xf7; ram[0x50]=0; ram[0x4f]=0;
 for(unsigned call=0;call<2;call++) {
  r=0;
  for(unsigned i=0;i<8 && r==0;i++) r=jb368_step(&b,&cpu,&cycles);
  assert(r==2 && cpu.pc==0xadb1 && cpu.sp==0xf5);
  r=0;
  for(unsigned i=0;i<8 && r==0;i++) r=jb368_draw_step(&b,&cpu,&cycles);
  assert(r==1 && cpu.pc==(call?0xb392:0xb38b) && cpu.sp==0xf7);
 }
 r=0; for(unsigned i=0;i<4 && r==0;i++) r=jb368_step(&b,&cpu,&cycles);
 assert(r==4 && cpu.pc==0xb028 && cpu.sp==0xf9);
 cpu.pc=0xb384; cpu.sp=0xf7; ram[0x50]=1;
 r=0; for(unsigned i=0;i<8 && r==0;i++) r=jb368_step(&b,&cpu,&cycles);
 assert(r==2 && cpu.pc==0xadb1);
 r=0; for(unsigned i=0;i<8 && r==0;i++) r=jb368_draw_step(&b,&cpu,&cycles);
 assert(r==2 && cpu.pc==0xae38 && cpu.sp==0xf4);
 before=cpu; ram[0x1f6]^=1;
 assert(theron_v1_native_scene_jp_render_step(&b,&cpu,&cycles)==THERON_JP_RENDER_INVALID);
 assert(!memcmp(&cpu,&before,sizeof cpu)); ram[0x1f6]^=1;
 assert(theron_v1_native_scene_jp_render_step(&b,&cpu,&cycles)==THERON_JP_RENDER_STEP);
 assert(cpu.pc==0xae39);
 puts("PASS: qualified JP B368 ADB1 zero returns and renderer handoff");
 return 0;
}
