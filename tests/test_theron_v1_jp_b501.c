#include "theron_v1_native_scene_jp_b025.h"
#include "theron_v1_native_scene_jp_b775.h"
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
 long n=ftell(f); assert(n>0); rewind(f);
 uint8_t *track=malloc((size_t)n); assert(track);
 assert(fread(track,1,(size_t)n,f)==(size_t)n); fclose(f);
 uint8_t ram[8192]={0},cd[262144]={0},bram[2048]={0}; size_t off=0;
 assert(theron_v1_track02_copy_raw_user_data_range(track,(size_t)n,THERON_TRACK02_MD5_JP_BIN,
  (0x81800u/2048u)*2352u+16u,sizeof cd,cd,sizeof cd,&off)==THERON_TRACK02_SIGNAL_OK);
 free(track);
 TheronV1SceneColdBusStorage st={.main_ram=ram,.main_size=sizeof ram,
  .cd_ram=cd,.cd_size=sizeof cd,.backup_ram=bram,.backup_size=sizeof bram};
 const uint8_t mpr[]={0xff,0xf8,0x68,0x74,0x7b,0x70,0x69,0};
 TheronV1SceneColdMappedBus b; assert(theron_v1_scene_cold_bus_bind(&b,&st,mpr,false));
 assert(theron_v1_scene_cold_bus_write(&b,0xb026,1));
 assert(theron_v1_scene_cold_bus_write(&b,0xb027,0xb5));
 ram[0]=0x67; ram[1]=0x29; ram[2]=0xa2; ram[3]=0xeb; ram[4]=0xaf;
 ram[0x14]=1; ram[0x15]=2;
 const uint8_t frame[]={0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1fa,frame,sizeof frame);
 TheronV1ColdCpu c={.pc=0xb025,.sp=0xf9,.p=0x81,.a=0xff,.x=2,.y=1},before=c;
 unsigned cycles=0;
 assert(jb501_owns(&b,&c) && theron_v1_native_scene_jp_b025_owns(&b,&c));
 ram[1]^=1; assert(!jb501_owns(&b,&c)); ram[1]^=1;
 ram[0x1fc]^=1; assert(!jb501_owns(&b,&c)); ram[0x1fc]^=1;
 b.mpr[4]^=1; assert(!jb501_owns(&b,&c)); b.mpr[4]^=1;
 assert(!memcmp(&c,&before,sizeof c));
 assert(theron_v1_native_scene_jp_b025_step(&b,&c,&cycles) && c.pc==0xb501 && c.sp==0xf7 && cycles==7);
 unsigned total=0; int r=0;
 for(unsigned i=0;i<16 && r==0;i++) {r=jb501_step(&b,&c,&cycles); assert(r>=0); total+=cycles;}
 assert(r==1 && c.pc==0xc1df && c.sp==0xf5);
 assert(total==5+5+5+5+4+2+2+7);
 assert(ram[0x1f6]==0x15 && ram[0x1f7]==0xb5);
 /* Resume at the far return boundary after the inline descriptor. */
 c.pc=0xb51d; c.sp=0xf7; ram[0x4e]=0;
 assert(jb501_resume(&b,&c));
 r=0; total=0;
 for(unsigned i=0;i<32 && r==0;i++) {r=jb501_step(&b,&c,&cycles); assert(r>=0); total+=cycles;}
 assert(r==2 && c.pc==0xb028 && c.sp==0xf9 && total==4+2+7+2+2+4+2+7+7);
 for(unsigned i=0;i<32 && c.pc!=0xa230;i++)
  assert(theron_v1_native_scene_jp_b028_step(&b,&c,&cycles));
 assert(c.pc==0xa230 && c.sp==0xfb && ram[1]==0 && ram[2]==0);
 /* The live $47=$20 branch calls $AC24 and then the $AF88 row copy. */
 ram[1]=0x29; ram[2]=0xa2; ram[3]=0xeb; ram[4]=0xaf;
 ram[0x47]=0x20; ram[0x4d]=0;
 c=(TheronV1ColdCpu){.pc=0xb025,.sp=0xf9,.p=0x81,.a=0xff};
 assert(theron_v1_native_scene_jp_b025_step(&b,&c,&cycles));
 r=0;
 for(unsigned i=0;i<32 && r==0;i++) {r=jb501_step(&b,&c,&cycles); assert(r>=0);}
 assert(r==3 && c.pc==0xaf88 && c.sp==0xf5 && jb775_frame(&b));
 assert(jb775_copy_frame(&b));
 ram[0x1f6]^=1; assert(!jb775_copy_frame(&b)); ram[0x1f6]^=1;
 b.mpr[4]^=1; assert(!jb775_copy_frame(&b)); b.mpr[4]^=1;
 assert(ram[0x1f6]==0x2c && ram[0x1f7]==0xb5);
 /* The timed owner completes the authenticated TII before $AF8F. */
 ram[0x32]=ram[0x42]; ram[0x33]=ram[0x43]; c.pc=0xaf8f;
 assert(jb775_step(&b,&c,&cycles) && c.pc==0xaf91);
 assert(jb775_step(&b,&c,&cycles) && c.pc==0xaf93);
 assert(jb775_step(&b,&c,&cycles) && c.pc==0x45dd && c.sp==0xf3);
 puts("PASS: authentic JP B501 zero and row trampoline handoffs");
 return 0;
}
