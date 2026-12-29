#include "theron_v1_native_scene_jp_b431.h"
#include "theron_v1_track02.h"
#include "theron_v1_native_scene_subentry.h"
#include "theron_v1_native_scene_subwrap.h"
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
 TheronV1NativeSceneSubentrySource sub;
 TheronV1NativeSceneFarCallSource far;
 TheronV1NativeSceneSubbodySource body;
 TheronV1NativeSceneSubwrapSource wrap;
 assert(theron_v1_native_scene_subbody_read(track,(size_t)n,THERON_TRACK02_MD5_JP_BIN,&body));
 assert(theron_v1_native_scene_subwrap_read(track,(size_t)n,THERON_TRACK02_MD5_JP_BIN,&wrap));
 assert(theron_v1_native_scene_subentry_read(track,(size_t)n,THERON_TRACK02_MD5_JP_BIN,&sub));
 assert(theron_v1_native_scene_far_call_read(track,(size_t)n,THERON_TRACK02_MD5_JP_BIN,&far));
 free(track);
 TheronV1SceneColdBusStorage st={.main_ram=ram,.main_size=sizeof ram,
  .cd_ram=cd,.cd_size=sizeof cd,.backup_ram=bram,.backup_size=sizeof bram};
 const uint8_t mpr[]={0xff,0xf8,0x68,0x74,0x81,0x70,0x69,0};
 TheronV1SceneColdMappedBus b; assert(theron_v1_scene_cold_bus_bind(&b,&st,mpr,false));
 assert(theron_v1_scene_cold_bus_write(&b,0xb026,0x31));
 assert(theron_v1_scene_cold_bus_write(&b,0xb027,0xb4));
 ram[1]=0x20; ram[2]=0xa2; ram[3]=0xeb; ram[4]=0xaf;
 const uint8_t frame[]={0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1f8,frame,sizeof frame);
 TheronV1ColdCpu c={.pc=0xb431,.sp=0xf7,.p=0x13},before=c;
 unsigned cycles=0;
 assert(jb431_root(&b));
 ram[0x1fc]^=1; assert(jb431_step(&b,&c,&cycles)<0 && !memcmp(&c,&before,sizeof c)); ram[0x1fc]^=1;
 ram[0x47]=0;
 for(unsigned i=0;i<3;i++) assert(jb431_step(&b,&c,&cycles)==0);
 assert(c.pc==0xb437 && jb431_step(&b,&c,&cycles)==1 && c.pc==0xc1df && c.sp==0xf5);
 assert(ram[0x1f7]==0xb4 && ram[0x1f6]==0x39);
 /* Resume after the source far descriptor has consumed its inline bytes. */
 c.pc=0xb43e; c.sp=0xf7; ram[0x4f]=0;
 assert(jb431_step(&b,&c,&cycles)==0 && c.pc==0xb440);
 assert(jb431_step(&b,&c,&cycles)==0 && c.pc==0xb442);
 assert(jb431_step(&b,&c,&cycles)==2 && c.pc==0xadb1 && c.sp==0xf5);
 for(unsigned i=0;i<8;i++) {int r=jb431_draw_step(&b,&c,&cycles); assert(r>=0); if(r==1) break;}
 assert(c.pc==0xb445 && c.sp==0xf7);
 assert(jb431_step(&b,&c,&cycles)==0 && c.pc==0xb44d);
 assert(jb431_step(&b,&c,&cycles)==4 && c.pc==0xb028 && c.sp==0xf9);
 /* The live target mapping changes before $B028 resumes. */
 b.mpr[3]=0x7a; b.mpr[4]=0x7b;
 ram[1]=0x20; ram[2]=0xa2; ram[3]=0x3e; ram[4]=0xb4;
 before=c;
 ram[1]^=1; assert(!theron_v1_native_scene_jp_b028_step(&b,&c,&cycles));
 assert(!memcmp(&c,&before,sizeof c)); ram[1]^=1;
 ram[0x1fa]^=1; assert(!theron_v1_native_scene_jp_b028_step(&b,&c,&cycles)); ram[0x1fa]^=1;
 for(unsigned i=0;i<32 && c.pc!=0xa227;i++)
  assert(theron_v1_native_scene_jp_b028_step(&b,&c,&cycles));
 assert(c.pc==0xa227 && c.sp==0xfb && ram[1]==0 && ram[2]==0);
 assert(jb431_subentry_resume(&b,&c));
 before=c; b.mpr[4]^=1; assert(!jb431_subentry_resume(&b,&c)); b.mpr[4]^=1;
 ram[3]^=1; assert(!jb431_subentry_resume(&b,&c)); ram[3]^=1;
 ram[0x1fc]^=1; assert(!jb431_subentry_resume(&b,&c)); ram[0x1fc]^=1;
 assert(!memcmp(&c,&before,sizeof c));
 assert(theron_v1_native_scene_subentry_is_caller(&sub,c.pc));
 assert(theron_v1_native_scene_subentry_step(&sub,&far,&b,&c,&cycles)==THERON_NATIVE_SUBENTRY_STEP);
 assert(c.pc==0xafe8 && c.sp==0xf9 && ram[0x1fa]==0x29 && ram[0x1fb]==0xa2);
 TheronV1NativeSceneSubentryResult er=THERON_NATIVE_SUBENTRY_STEP;
 for(unsigned i=0;i<100 && er==THERON_NATIVE_SUBENTRY_STEP;i++)
  er=theron_v1_native_scene_subentry_step(&sub,&far,&b,&c,&cycles);
 assert(er==THERON_NATIVE_SUBENTRY_CALL && c.pc==0xa04a);
 TheronV1NativeSceneSubbodyResult br=THERON_NATIVE_SUBBODY_STEP;
 for(unsigned i=0;i<100 && br==THERON_NATIVE_SUBBODY_STEP;i++)
  br=theron_v1_native_scene_subbody_step(&body,&b,&c,&cycles);
 assert(br==THERON_NATIVE_SUBBODY_RETURN);
 TheronV1NativeSceneSubwrapResult wr=THERON_NATIVE_SUBWRAP_STEP;
 for(unsigned i=0;i<100 && wr==THERON_NATIVE_SUBWRAP_STEP;i++)
  wr=theron_v1_native_scene_subwrap_step(&wrap,&b,&c,&cycles);
 assert(wr==THERON_NATIVE_SUBWRAP_RESUME);
 TheronV1NativeSceneFarCallResult fr=THERON_NATIVE_FAR_STEP;
 for(unsigned i=0;i<100 && fr==THERON_NATIVE_FAR_STEP;i++)
  fr=theron_v1_native_scene_far_call_step(&far,&b,&c,&cycles);
 assert(fr==THERON_NATIVE_FAR_RETURN && c.pc==0xa230 && c.sp==0xfb);
 puts("PASS: authentic JP B431 B028 A227 through A230 subentry handoff");
 return 0;
}
