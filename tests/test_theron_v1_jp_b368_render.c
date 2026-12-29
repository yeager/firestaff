#include "theron_v1_native_scene_jp_b368.h"
#include "theron_v1_native_scene_jp_b025.h"
#include "theron_v1_native_scene_jp_render_clip.h"
#include "theron_v1_native_scene_jp_render_fields.h"
#include "theron_v1_native_scene_jp_render_copy.h"
#include "theron_v1_native_scene_jp_render_service.h"
#include "theron_v1_native_scene_jp_render_resume.h"
#include "theron_v1_native_scene_jp_b29f.h"
#include "theron_v1_native_scene_subentry.h"
#include "theron_v1_native_scene_subbody.h"
#include "theron_v1_native_scene_subwrap.h"
#include "theron_v1_startup_sprite_target.h"
#include "theron_v1_native_scene_tile_helper.h"
#include "theron_v1_track02.h"
#include "theron_v1_dungeon_handoff.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(void)
{
 const char *path=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
 if(!path) return 77;
 FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
 long n=ftell(f); assert(n>0); rewind(f); uint8_t *track=malloc((size_t)n); assert(track);
 assert(fread(track,1,(size_t)n,f)==(size_t)n); fclose(f);
 assert(theron_v1_track02_raw_bytes_match_md5(track,(size_t)n,THERON_TRACK02_MD5_JP_BIN));
 uint8_t ram[8192]={0},cd[262144]={0},bram[2048]={0}; size_t off=0;
 assert(theron_v1_track02_copy_raw_user_data_range(track,(size_t)n,THERON_TRACK02_MD5_JP_BIN,
  (0x81800u/2048u)*2352u+16u,sizeof cd,cd,sizeof cd,&off)==THERON_TRACK02_SIGNAL_OK);
 TheronV1NativeSceneFarCallSource far;
 assert(theron_v1_native_scene_far_call_read(track,(size_t)n,THERON_TRACK02_MD5_JP_BIN,&far));
 TheronV1NativeSceneTileHelperSource tile;
 assert(theron_v1_native_scene_tile_helper_read(track,(size_t)n,THERON_TRACK02_MD5_JP_BIN,&tile));
 TheronV1NativeSceneSubentrySource sub;
 assert(theron_v1_native_scene_subentry_read(track,(size_t)n,THERON_TRACK02_MD5_JP_BIN,&sub));
 TheronV1NativeSceneSubbodySource body; TheronV1NativeSceneSubwrapSource wrap;
 assert(theron_v1_native_scene_subbody_read(track,(size_t)n,THERON_TRACK02_MD5_JP_BIN,&body));
 assert(theron_v1_native_scene_subwrap_read(track,(size_t)n,THERON_TRACK02_MD5_JP_BIN,&wrap));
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
 const uint8_t zp[]={0x17,0xa2,0x84,0xb3}; memcpy(ram+1,zp,4);
 ram[0x1f8]=0x27; ram[0x1f9]=0xb0;
 assert(theron_v1_scene_cold_bus_set_mpr(&b,3,0x7a));
 assert(theron_v1_scene_cold_bus_set_mpr(&b,4,0x7b));
 TheronV1ColdCpu cpu={.pc=0xb384,.sp=0xf7,.p=0xc0,.a=0xa2,.x=0,.y=0xac},before=cpu;
 unsigned cycles=0;
 assert(jb368_post_root(&b) && !jb368_root(&b));
 assert(jb368_resume(&b,&cpu));
 ram[3]^=1; assert(!jb368_resume(&b,&cpu)); assert(jb368_step(&b,&cpu,&cycles)<0 && !memcmp(&before,&cpu,sizeof cpu)); ram[3]^=1;
 ram[0x1f8]^=1; assert(jb368_step(&b,&cpu,&cycles)<0 && !memcmp(&before,&cpu,sizeof cpu)); ram[0x1f8]^=1;
 assert(theron_v1_scene_cold_bus_set_mpr(&b,4,0x7c));
 assert(jb368_step(&b,&cpu,&cycles)<0 && !memcmp(&before,&cpu,sizeof cpu));
 assert(theron_v1_scene_cold_bus_set_mpr(&b,4,0x7b));
 ram[0]=0x68; ram[0x50]=0; ram[0x4f]=1;
 int r=0;
 for(unsigned i=0;i<8 && r==0;i++) r=jb368_step(&b,&cpu,&cycles);
 assert(r==2 && cpu.pc==0xadb1);
 r=0; for(unsigned i=0;i<8 && r==0;i++) r=jb368_draw_step(&b,&cpu,&cycles);
 assert(r==1 && cpu.pc==0xb38b);
 r=0; for(unsigned i=0;i<8 && r==0;i++) r=jb368_step(&b,&cpu,&cycles);
 assert(r==2 && cpu.pc==0xadb1);
 r=0; for(unsigned i=0;i<8 && r==0;i++) r=jb368_draw_step(&b,&cpu,&cycles);
 assert(r==2 && cpu.pc==0xae38 && cpu.sp==0xf4);
 TheronV1JpRenderResult rr=THERON_JP_RENDER_STEP;
 for(unsigned i=0;i<160 && rr==THERON_JP_RENDER_STEP;i++)
  rr=theron_v1_native_scene_jp_render_step(&b,&cpu,&cycles);
 assert(rr==THERON_JP_RENDER_CALL && cpu.pc==0xcdf4 && cpu.sp==0xf1);
 assert(b.mpr[3]==0x74 && b.mpr[4]==0x7b && b.mpr[6]==0x69);
 assert(jb29_render_clip_frame(&b));
 assert(jb29_render_clip_enter(&b,&cpu,&cycles) && cpu.pc==0x5981);
 for(unsigned i=0;i<80 && cpu.pc!=0xcdf7;i++) {
  unsigned pc=cpu.pc,sp=cpu.sp;
  if(!jb29_render_clip_outline(&far,&b,&cpu,&cycles)) {
   fprintf(stderr,"outline fail pc=%04x sp=%02x mpr=%02x %02x %02x %02x zp=%02x %02x %02x %02x\n",
    pc,sp,b.mpr[3],b.mpr[4],b.mpr[5],b.mpr[6],ram[1],ram[2],ram[3],ram[4]); return 1;
  }
 }
 assert(cpu.pc==0xcdf7 && cpu.sp==0xf1);
 assert(jb29_render_clip_call(&b,&cpu,&cycles) && cpu.pc==0xce14);
 assert(jb29_render_clip_call(&b,&cpu,&cycles) && cpu.pc==0xc200);
 before=cpu; ram[0x1f6]^=1;
 assert(!theron_v1_startup_sprite_target_step(&b,&cpu,&cycles,true) && !memcmp(&before,&cpu,sizeof cpu));
 ram[0x1f6]^=1;
 for(unsigned i=0;i<200 && cpu.pc!=0xc247;i++) {
  unsigned pc=cpu.pc,sp=cpu.sp;
  if(!theron_v1_startup_sprite_target_step(&b,&cpu,&cycles,true)) {
   fprintf(stderr,"sprite fail pc=%04x sp=%02x mpr=%02x %02x %02x %02x zp=%02x %02x %02x %02x\n",
    pc,sp,b.mpr[3],b.mpr[4],b.mpr[5],b.mpr[6],ram[1],ram[2],ram[3],ram[4]); return 1;
  }
 }
 assert(cpu.pc==0xc247);
 for(unsigned i=0;i<100 && cpu.pc!=0xce17;i++) {
  unsigned pc=cpu.pc,sp=cpu.sp;
  if(!jb29_render_fields_step(&b,&cpu,&cycles)) {
   fprintf(stderr,"fields fail pc=%04x sp=%02x mpr=%02x %02x %02x %02x zp=%02x %02x %02x %02x stack=",
    pc,sp,b.mpr[3],b.mpr[4],b.mpr[5],b.mpr[6],ram[1],ram[2],ram[3],ram[4]);
   for(unsigned j=0xed;j<=0xff;j++) fprintf(stderr,"%02x ",ram[0x100+j]); fprintf(stderr,"\n"); return 1;
  }
 }
 assert(cpu.pc==0xce17);
 for(unsigned i=0;i<10000 && cpu.pc!=0xce89;i++) {
  unsigned pc=cpu.pc,sp=cpu.sp;
  if(cpu.pc==0x5a74) {
   TheronV1NativeSceneTileHelperResult r=theron_v1_native_scene_tile_helper_step(&tile,&b,&cpu,&cycles);
   if(r!=THERON_NATIVE_TILE_HELPER_STEP && r!=THERON_NATIVE_TILE_HELPER_DIVIDE_RETURN) {
    fprintf(stderr,"divide fail %04x sp=%02x result=%d\n",pc,sp,r); return 1;
   }
   continue;
  }
  /* Division has a sequence of instructions, not just its entry. */
  if(cpu.pc>=0x5a74 && cpu.pc<=0x5abcu) {
   TheronV1NativeSceneTileHelperResult r=theron_v1_native_scene_tile_helper_step(&tile,&b,&cpu,&cycles);
   if(r!=THERON_NATIVE_TILE_HELPER_STEP && r!=THERON_NATIVE_TILE_HELPER_DIVIDE_RETURN) {
    fprintf(stderr,"divide fail %04x sp=%02x result=%d\n",pc,sp,r); return 1;
   }
   continue;
  }
  if(!jb29_render_finish_step(&b,&cpu,&cycles)) {
   fprintf(stderr,"finish fail pc=%04x sp=%02x mpr=%02x %02x %02x %02x zp=%02x %02x %02x %02x\n",
    pc,sp,b.mpr[3],b.mpr[4],b.mpr[5],b.mpr[6],ram[1],ram[2],ram[3],ram[4]); return 1;
  }
 }
 assert(cpu.pc==0xce89);
 unsigned phase=97;
 for(unsigned i=0;i<10000 && phase!=101;i++) {
  unsigned pc=cpu.pc,sp=cpu.sp;
  bool ok=false;
  if(phase==97) {
   ok=jb29_render_bounds_step(&b,&cpu,&cycles);
   if(cpu.pc==0xcdf9) phase=101; else if(cpu.pc==0xc321) phase=98;
  } else if(phase==98) {
   ok=jb29_render_check_step(&b,&cpu,&cycles);
   if(cpu.pc==0xcece) phase=99; else if(cpu.pc==0xcdf9) phase=101;
  } else if(phase==99) {
   ok=jb29_render_project_step(&b,&cpu,&cycles);
   if(cpu.pc==0x5b0d) phase=100; else if(cpu.pc==0xc364) phase=101;
  } else if(phase==100) {
   ok=jb29_multiply_step(&b,&cpu,&cycles);
   if(cpu.pc==0xcf2c) phase=99;
  }
  if(!ok) {
   fprintf(stderr,"post CE89 fail phase=%u pc=%04x sp=%02x mpr=%02x %02x %02x %02x\n",
    phase,pc,sp,b.mpr[3],b.mpr[4],b.mpr[5],b.mpr[6]); return 1;
  }
 }
 assert(phase==101);
 /* Exercise the active timed copy owner at the measured $CDF9
  * boundary. Preserve the running fixture after the isolated check. */
 {
  TheronV1ColdCpu saved_cpu=cpu, probe=cpu;
  uint8_t saved_ram[8192], old_mpr[8];
  memcpy(saved_ram,ram,sizeof ram); memcpy(old_mpr,b.mpr,sizeof old_mpr);
  assert(theron_v1_scene_cold_bus_set_mpr(&b,3,0x80));
  assert(theron_v1_scene_cold_bus_set_mpr(&b,4,0x81));
  const uint8_t frame[]={0x88,0xce,0xf8,0xcd,0x17,0xa2,0x09,0x0d,
      0x91,0xb3,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
  memcpy(ram+0x1ee,frame,sizeof frame);
  probe.pc=0xcdf9; probe.sp=0xf1; probe.p=0x43;
  assert(jb29_render_output_step(&b,&probe,&cycles));
  assert(probe.pc==0xce0b && cycles==4 && probe.sp==0xf1);
  assert(jb29_render_service_step(&b,&probe,&cycles));
  assert(probe.pc==0x5917 && probe.sp==0xef && cycles==7);
  probe.pc=0xcdf9; probe.sp=0xf1;
  ram[0x1f4]^=1;
  assert(!jb29_render_output_step(&b,&probe,&cycles));
  memcpy(ram,saved_ram,sizeof ram); cpu=saved_cpu;
  for(unsigned i=0;i<8;i++) assert(theron_v1_scene_cold_bus_set_mpr(&b,i,old_mpr[i]));
 }

 for(unsigned i=0;i<1000 && cpu.pc!=0xcdfb && cpu.pc!=0xcfc0 && cpu.pc!=0xce0b;i++) {
  unsigned pc=cpu.pc,sp=cpu.sp;
  if(!jb29_render_output_step(&b,&cpu,&cycles)) {
   fprintf(stderr,"output fail pc=%04x sp=%02x mpr=%02x %02x %02x %02x\n",
    pc,sp,b.mpr[3],b.mpr[4],b.mpr[5],b.mpr[6]); return 1;
  }
 }
 if(cpu.pc==0xce0b) {
  for(unsigned i=0;i<1000 && cpu.pc!=0xaec6 && cpu.pc!=0x59b6;i++) {
   unsigned pc=cpu.pc,sp=cpu.sp;
   if(!jb29_render_service_step(&b,&cpu,&cycles)) {
    fprintf(stderr,"service fail pc=%04x sp=%02x mpr=%02x %02x %02x %02x\n",
     pc,sp,b.mpr[3],b.mpr[4],b.mpr[5],b.mpr[6]); return 1;
   }
  }
  if(cpu.pc==0x59b6) assert(jb29_render_service_step(&b,&cpu,&cycles));
 }
 if(cpu.pc==0xaec6) {
  for(unsigned i=0;i<20 && cpu.pc!=0xb392;i++) {
   unsigned pc=cpu.pc,sp=cpu.sp;
   if(!jb29_render_resume_step(&b,&cpu,&cycles)) {
    fprintf(stderr,"resume fail pc=%04x sp=%02x mpr=%02x %02x %02x %02x\n",
     pc,sp,b.mpr[3],b.mpr[4],b.mpr[5],b.mpr[6]); return 1;
   }
  }
  assert(cpu.pc==0xb392 && cpu.sp==0xf7);
 }
 assert(jb368_return_root(&b));
 before=cpu; ram[0x1f6]^=1;
 assert(jb368_step(&b,&cpu,&cycles)<0 && !memcmp(&before,&cpu,sizeof cpu)); ram[0x1f6]^=1;
 int result=0;
 for(unsigned i=0;i<8 && result==0;i++) result=jb368_step(&b,&cpu,&cycles);
 assert((result==4 && cpu.pc==0xb028 && cpu.sp==0xf9) ||
        (result==3 && cpu.pc==0xa61d && cpu.sp==0xf5));
 if(result==4) {
  for(unsigned i=0;i<30 && cpu.pc!=0x59b6;i++) {
   unsigned pc=cpu.pc,sp=cpu.sp;
   if(!theron_v1_native_scene_jp_b028_step(&b,&cpu,&cycles)) {
    fprintf(stderr,"B028 fail pc=%04x sp=%02x mpr=%02x %02x\n",pc,sp,b.mpr[3],b.mpr[4]); return 1;
   }
  }
  assert(cpu.pc==0x59b6);
  assert(theron_v1_native_scene_jp_b028_step(&b,&cpu,&cycles));
 }
 assert(jb368_next_entry(&b,&cpu)); before=cpu; ram[3]^=1;
 assert(!jb368_next_entry(&b,&cpu) && !memcmp(&before,&cpu,sizeof cpu)); ram[3]^=1;
 TheronV1NativeSceneSubentryResult sr=THERON_NATIVE_SUBENTRY_STEP;
 for(unsigned i=0;i<80 && sr==THERON_NATIVE_SUBENTRY_STEP;i++)
  sr=theron_v1_native_scene_subentry_step(&sub,&far,&b,&cpu,&cycles);
 assert(sr==THERON_NATIVE_SUBENTRY_CALL && cpu.pc==0xa090);
 TheronV1NativeSceneSubbodyResult br=THERON_NATIVE_SUBBODY_STEP;
 for(unsigned i=0;i<80 && br==THERON_NATIVE_SUBBODY_STEP;i++)
  br=theron_v1_native_scene_subbody_step(&body,&b,&cpu,&cycles);
 assert(br==THERON_NATIVE_SUBBODY_RETURN && cpu.pc==wrap.pc+12);
 TheronV1NativeSceneSubwrapResult wr=THERON_NATIVE_SUBWRAP_STEP;
 for(unsigned i=0;i<80 && wr==THERON_NATIVE_SUBWRAP_STEP;i++)
  wr=theron_v1_native_scene_subwrap_step(&wrap,&b,&cpu,&cycles);
 assert(wr==THERON_NATIVE_SUBWRAP_RESUME && cpu.pc==0x59a3);
 /* Isolate the subsequent $B431 dispatch boundary. The $A21E gate
  * and $B431 body come from the authenticated JP track. */
 assert(theron_v1_scene_cold_bus_set_mpr(&b,3,0x74));
 assert(theron_v1_scene_cold_bus_set_mpr(&b,4,0x81));
 assert(theron_v1_scene_cold_bus_set_mpr(&b,5,0x70));
 assert(theron_v1_scene_cold_bus_set_mpr(&b,6,0x69));
 assert(theron_v1_scene_cold_bus_write(&b,0xb026,0x31));
 assert(theron_v1_scene_cold_bus_write(&b,0xb027,0xb4));
 ram[1]=0x20; ram[2]=0xa2;
 const uint8_t selected_frame[]={0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1fa,selected_frame,sizeof selected_frame);
 cpu.pc=0xb025; cpu.sp=0xf9; cpu.p=0;
 assert(theron_v1_native_scene_jp_b025_owns(&b,&cpu));
 before=cpu;
 assert(theron_v1_scene_cold_bus_write(&b,0xb026,0x9f));
 assert(!theron_v1_native_scene_jp_b025_owns(&b,&cpu));
 assert(!memcmp(&before,&cpu,sizeof cpu));
 assert(theron_v1_scene_cold_bus_write(&b,0xb026,0x31));
 ram[0x1fc]^=1;
 assert(!theron_v1_native_scene_jp_b025_owns(&b,&cpu)); ram[0x1fc]^=1;
 assert(theron_v1_native_scene_jp_b025_step(&b,&cpu,&cycles));
 assert(cpu.pc==0xb431 && cpu.sp==0xf7 && cycles==7);
 assert(ram[0x1f8]==0x27 && ram[0x1f9]==0xb0);
 puts("PASS: authentic JP B368 and B431 dispatch");
 return 0;
}
