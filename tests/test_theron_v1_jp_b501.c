#include "theron_v1_native_scene_jp_b025.h"
#include "theron_v1_native_scene_jp_b775.h"
#include "theron_v1_native_scene_jp_db42.h"
#include "theron_v1_native_scene_jp_bscan.h"
#include "theron_v1_native_scene_jp_blookup.h"
#include "theron_v1_native_scene_jp_b501.h"
#include "theron_v1_native_scene_clip_descriptor.h"
#include "theron_v1_native_scene_clip_bounds.h"
#include "theron_v1_native_scene_draw_prefix.h"
#include "theron_v1_native_scene_clip_finish.h"
#include "theron_v1_native_scene_bitmap_setup.h"
#include "theron_v1_track02.h"
#include "theron_v1_native_scene_far_call.h"
#include "theron_v1_native_scene_clip_entry.h"
#include "theron_v1_native_scene_clip_mapper.h"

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
 TheronV1NativeSceneFarCallSource far;
 TheronV1NativeSceneClipEntrySource entry;
 TheronV1NativeSceneClipMapperSource mapper;
 assert(theron_v1_native_scene_far_call_read(track,(size_t)n,THERON_TRACK02_MD5_JP_BIN,&far));
 assert(theron_v1_native_scene_clip_entry_read(track,(size_t)n,THERON_TRACK02_MD5_JP_BIN,&entry));
 assert(theron_v1_native_scene_clip_mapper_read(track,(size_t)n,THERON_TRACK02_MD5_JP_BIN,&mapper));
 TheronV1NativeSceneClipDescriptorSource clip_descriptor;
 assert(theron_v1_native_scene_clip_descriptor_read(track,(size_t)n,THERON_TRACK02_MD5_JP_BIN,&clip_descriptor));
 TheronV1NativeSceneClipBoundsSource clip_bounds;
 assert(theron_v1_native_scene_clip_bounds_read(track,(size_t)n,THERON_TRACK02_MD5_JP_BIN,&clip_bounds));
 TheronV1NativeSceneDrawPrefixSource draw_prefix;
 assert(theron_v1_native_scene_draw_prefix_read(track,(size_t)n,THERON_TRACK02_MD5_JP_BIN,&draw_prefix));
 TheronV1NativeSceneClipFinishSource clip_finish;
 assert(theron_v1_native_scene_clip_finish_read(track,(size_t)n,THERON_TRACK02_MD5_JP_BIN,&clip_finish));
 TheronV1NativeSceneBitmapSetupSource bitmap_setup;
 assert(theron_v1_native_scene_bitmap_setup_read(track,(size_t)n,THERON_TRACK02_MD5_JP_BIN,&bitmap_setup));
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
 /* The live $B52C callback returns to $B536, which calls $B02D.
  * The scan saves the original $A229 cursor before scanning $B539. */
 ram[1]=0x29; ram[2]=0xa2;
 const uint8_t scanframe[]={0x38,0xb5,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1f6,scanframe,sizeof scanframe);
 c=(TheronV1ColdCpu){.pc=0xb02d,.sp=0xf5,.p=0x03,.a=0,.x=4,.y=0xff};
 assert(jbscan501_entry(&b));
 ram[0x1f6]^=1; assert(!jbscan501_entry(&b)); ram[0x1f6]^=1;
 b.mpr[4]^=1; assert(!jbscan501_entry(&b)); b.mpr[4]^=1;
 assert(jbscan_step(&b,&c,&cycles) && c.pc==0x5981 && c.sp==0xf3 && cycles==7);
 /* $5981 saves the old cursor, installs the inline cursor and returns. */
 ram[0x1f2]=0x29; ram[0x1f3]=0xa2;
 ram[1]=0x38; ram[2]=0xb5; c.pc=0xb030; c.sp=0xf5;
 ram[0x1f6]=0x29; ram[0x1f7]=0xa2;
 ram[1]=0x38; ram[2]=0xb5; ram[0x47]=0x20;
 for(unsigned i=0;i<256 && c.pc!=0x59a3;i++)
  assert(jbscan_step(&b,&c,&cycles));
 assert(c.pc==0x59a3);
 for(unsigned i=0;i<32 && c.pc!=0xb54c;i++)
  assert(jbscan_tail_step(&b,&c,&cycles));
 assert(c.pc==0xb54c && c.sp==0xf7 && ram[1]==0x29 && ram[2]==0xa2);
 assert(jblookup501_frame(&b));
 assert(jb501_step(&b,&c,&cycles)==0 && c.pc==0xb54f);
 assert(jb501_step(&b,&c,&cycles)==0 && c.pc==0xb551);
 assert(jb501_step(&b,&c,&cycles)==5 && c.pc==0xa61d && c.sp==0xf5);
 assert(jblookup_step(&b,&c,&cycles) && c.pc==0x5981 && c.sp==0xf3);
 /* Resume after the shared $5981 routine, with the original cursor saved. */
 ram[0x1f6]=0x29; ram[0x1f7]=0xa2;
 ram[1]=0x53; ram[2]=0xb5; ram[3]=0x20; ram[4]=0xa6;
 ram[0x4b]=0xfe; ram[0x4c]=0xff; c.pc=0xa620; c.sp=0xf5;
 for(unsigned i=0;i<32 && c.pc!=0x59a3;i++)
  assert(jblookup_step(&b,&c,&cycles));
 assert(c.pc==0x59a3);
 for(unsigned i=0;i<32 && c.pc!=0xb557;i++)
  assert(jblookup_tail_step(&b,&c,&cycles));
 assert(c.pc==0xb557 && c.sp==0xf7 && ram[1]==0x29 && ram[2]==0xa2);
 /* $B557 calls the predicate with the observed $47=$20. */
 assert(jb501_step(&b,&c,&cycles)==6 && c.pc==0xb075 && c.sp==0xf5);
 assert(jbpred501_frame(&b));
 ram[0x1f6]^=1; assert(!jbpred_step(&b,&c,&cycles)); ram[0x1f6]^=1;
 b.mpr[4]^=1; assert(!jbpred501_frame(&b)); b.mpr[4]^=1;
 for(unsigned i=0;i<8 && c.pc!=0xb55a;i++)
  assert(jbpred_step(&b,&c,&cycles));
 assert(c.pc==0xb55a && c.sp==0xf7 && !(c.p&2u));
 assert(jb501_step(&b,&c,&cycles)==0 && c.pc==0xb563);
 assert(jb501_step(&b,&c,&cycles)==2 && c.pc==0xb028 && c.sp==0xf9);
 /* The next $A230 record selects $B5CE through the patched $B025. */
 assert(theron_v1_scene_cold_bus_write(&b,0xb026,0xce));
 assert(theron_v1_scene_cold_bus_write(&b,0xb027,0xb5));
 ram[1]=0x32; ram[2]=0xa2; ram[3]=0xeb; ram[4]=0xaf;
 ram[0x1fa]=0; ram[0x1fb]=0;
 c=(TheronV1ColdCpu){.pc=0xb025,.sp=0xf9,.p=0x81,.a=0xff,.x=2,.y=1};
 assert(jb5ce_owns(&b,&c));
 ram[1]^=1; assert(!jb5ce_owns(&b,&c)); ram[1]^=1;
 b.mpr[4]^=1; assert(!jb5ce_owns(&b,&c)); b.mpr[4]^=1;
 assert(theron_v1_native_scene_jp_b025_step(&b,&c,&cycles));
 assert(c.pc==0xb5ce && c.sp==0xf7 && cycles==7);
 ram[0x712]=0x31; ram[0x718]=0x42; ram[0x47]=0x20; ram[0x4d]=0;
 for(unsigned i=0;i<32 && c.pc!=0xb5f7;i++)
  assert(jb5ce_step(&b,&c,&cycles));
 assert(c.pc==0xb5f7 && c.sp==0xf7 && ram[0x71d]==0x31 && ram[0x71e]==0x42);
 /* $B5F7 enters the same row trampoline with its own return frame. */
 assert(jb5ce_step(&b,&c,&cycles) && c.pc==0xaf88 && c.sp==0xf5);
 assert(jb775_copy_frame(&b));
 ram[0x1f6]^=1; assert(!jb775_copy_frame(&b)); ram[0x1f6]^=1;
 ram[0x32]=ram[0x42]; ram[0x33]=ram[0x43]; c.pc=0xaf8f;
 assert(jb775_step(&b,&c,&cycles) && c.pc==0xaf91);
 assert(jb775_step(&b,&c,&cycles) && c.pc==0xaf93);
 assert(jb775_step(&b,&c,&cycles) && c.pc==0x45dd && c.sp==0xf3);
 /* The callback's mapper frame retains the $B5F9 return. */
 const uint8_t dbframe[]={0x21,0x46,0x69,0x97,0xaf,0xf9,0xb5,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1f1,dbframe,sizeof dbframe);
 assert(theron_v1_scene_cold_bus_set_mpr(&b,6,0x6f));
 assert(jbdb_frame(&b));
 ram[0x1f6]^=1; assert(!jbdb_frame(&b)); ram[0x1f6]^=1;
 assert(theron_v1_scene_cold_bus_set_mpr(&b,6,0x69));
 c.pc=0xafe5; c.sp=0xf5;
 assert(jb775_step(&b,&c,&cycles) && c.pc==0xafe7);
 assert(jb775_step(&b,&c,&cycles) && c.pc==0xb5fa && c.sp==0xf7);
 assert(jb5ce_step(&b,&c,&cycles) && c.pc==0xb603);
 /* $B603 scans the next inline descriptor list and restores $A232. */
 assert(jb5ce_step(&b,&c,&cycles) && c.pc==0xb02d && c.sp==0xf5);
 assert(jbscan5ce_entry(&b));
 ram[0x1f6]^=1; assert(!jbscan5ce_entry(&b)); ram[0x1f6]^=1;
 assert(jbscan_step(&b,&c,&cycles) && c.pc==0x5981);
 ram[0x1f6]=0x32; ram[0x1f7]=0xa2;
 ram[1]=0x05; ram[2]=0xb6; c.pc=0xb030; c.sp=0xf5;
 assert(jbscan5ce_frame(&b));
 for(unsigned i=0;i<256 && c.pc!=0x59a3;i++)
  assert(jbscan_step(&b,&c,&cycles));
 assert(c.pc==0x59a3);
 for(unsigned i=0;i<32 && c.pc!=0xb619;i++)
  assert(jbscan_tail_step(&b,&c,&cycles));
 assert(c.pc==0xb619 && c.sp==0xf7 && ram[1]==0x32 && ram[2]==0xa2);
 assert(jb5ce_step(&b,&c,&cycles) && c.pc==0xb61c);
 assert(jb5ce_step(&b,&c,&cycles) && c.pc==0xb61e);
 /* $B61E uses the shared lookup, retaining the $B5CE outer frame. */
 assert(jb5ce_step(&b,&c,&cycles) && c.pc==0xa61d && c.sp==0xf5);
 assert(jblookup5ce_frame(&b));
 assert(jblookup_step(&b,&c,&cycles) && c.pc==0x5981 && c.sp==0xf3);
 ram[0x1f6]=0x32; ram[0x1f7]=0xa2;
 ram[1]=0x20; ram[2]=0xb6; ram[3]=0x20; ram[4]=0xa6;
 ram[0x4b]=0xfe; ram[0x4c]=0xff; c.pc=0xa620; c.sp=0xf5;
 for(unsigned i=0;i<32 && c.pc!=0x59a3;i++)
  assert(jblookup_step(&b,&c,&cycles));
 assert(c.pc==0x59a3);
 for(unsigned i=0;i<32 && c.pc!=0xb624;i++)
  assert(jblookup_tail_step(&b,&c,&cycles));
 assert(c.pc==0xb624 && c.sp==0xf7 && ram[1]==0x32 && ram[2]==0xa2);
 assert(jb5ce_step(&b,&c,&cycles) && c.pc==0xb075 && c.sp==0xf5);
 ram[0x1f6]^=1; assert(!jbpred_step(&b,&c,&cycles)); ram[0x1f6]^=1;
 for(unsigned i=0;i<8 && c.pc!=0xb627;i++)
  assert(jbpred_step(&b,&c,&cycles));
 assert(c.pc==0xb627 && c.sp==0xf7 && !(c.p&2u));
 assert(jb5ce_step(&b,&c,&cycles) && c.pc==0xb630);
 assert(jb5ce_step(&b,&c,&cycles) && c.pc==0xb028 && c.sp==0xf9);
 /* The $B5CE return uses the same $B028 tail and reaches $A239. */
 assert(c.pc==0xb028 && c.sp==0xf9);
 ram[1]^=1; assert(!theron_v1_native_scene_jp_b028_step(&b,&c,&cycles)); ram[1]^=1;
 for(unsigned i=0;i<32 && c.pc!=0xa239;i++)
  assert(theron_v1_native_scene_jp_b028_step(&b,&c,&cycles));
 assert(c.pc==0xa239 && c.sp==0xfb && ram[1]==0 && ram[2]==0);
 assert(jb29_code(&b,0xa239,(const uint8_t[]){0x20,0xe8,0xaf,0x94,0xa0,1,0,0x9b,0xb6},9));
 /* $A239 selects $B69B in the $74/$7B bank pair. */
 assert(theron_v1_scene_cold_bus_write(&b,0xb026,0x9b));
 assert(theron_v1_scene_cold_bus_write(&b,0xb027,0xb6));
 ram[1]=0x3b; ram[2]=0xa2; ram[3]=0xeb; ram[4]=0xaf; ram[0x47]=0x20;
 c=(TheronV1ColdCpu){.pc=0xb025,.sp=0xf9,.p=0x91,.x=0x20};
 assert(theron_v1_native_scene_jp_b025_owns(&b,&c));
 ram[1]^=1; assert(!theron_v1_native_scene_jp_b025_owns(&b,&c)); ram[1]^=1;
 assert(theron_v1_native_scene_jp_b025_step(&b,&c,&cycles) && c.pc==0xb69b);
 for(unsigned i=0;i<16 && c.pc!=0xb6c2;i++) assert(jb69_step(&b,&c,&cycles));
 assert(c.pc==0xb6c2 && c.sp==0xf7 && c.x==7);
 assert(jb69_step(&b,&c,&cycles) && c.pc==0xaf88 && c.sp==0xf5);
 assert(jb775_copy_frame(&b));
 ram[0x1f6]^=1; assert(!jb775_copy_frame(&b)); ram[0x1f6]^=1;
 ram[0x32]=ram[0x42]; ram[0x33]=ram[0x43]; c.pc=0xaf8f;
 assert(jb775_step(&b,&c,&cycles) && c.pc==0xaf91);
 assert(jb775_step(&b,&c,&cycles) && c.pc==0xaf93);
 assert(jb775_step(&b,&c,&cycles) && c.pc==0x45dd && c.sp==0xf3);
 const uint8_t altframe[]={0x21,0x46,0x69,0x97,0xaf,0xc4,0xb6,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1f1,altframe,sizeof altframe);
 assert(theron_v1_scene_cold_bus_set_mpr(&b,6,0x6f));
 assert(jbdb_frame(&b));
 ram[0x1f6]^=1; assert(!jbdb_frame(&b)); ram[0x1f6]^=1;
 assert(theron_v1_scene_cold_bus_set_mpr(&b,6,0x69));
 c.pc=0xafe5; c.sp=0xf5;
 assert(jb775_step(&b,&c,&cycles) && c.pc==0xafe7);
 assert(jb775_step(&b,&c,&cycles) && c.pc==0xb6c5 && c.sp==0xf7);
 assert(jb69_step(&b,&c,&cycles) && c.pc==0xb6d5);
 /* $B6D5 scans the $B69B inline descriptors, saving $A23B. */
 assert(jb69_step(&b,&c,&cycles) && c.pc==0xb02d && c.sp==0xf5);
 assert(jbscan69alt_entry(&b));
 ram[0x1f6]^=1; assert(!jbscan69alt_entry(&b)); ram[0x1f6]^=1;
 assert(jbscan_step(&b,&c,&cycles) && c.pc==0x5981);
 ram[0x1f6]=0x3b; ram[0x1f7]=0xa2;
 ram[1]=0xd7; ram[2]=0xb6; c.pc=0xb030; c.sp=0xf5;
 assert(jbscan69alt_frame(&b));
 for(unsigned i=0;i<256 && c.pc!=0x59a3;i++)
  assert(jbscan_step(&b,&c,&cycles));
 assert(c.pc==0x59a3);
 for(unsigned i=0;i<32 && c.pc!=0xb6e5;i++)
  assert(jbscan_tail_step(&b,&c,&cycles));
 assert(c.pc==0xb6e5 && c.sp==0xf7 && ram[1]==0x3b && ram[2]==0xa2);
 assert(jb69_step(&b,&c,&cycles) && c.pc==0xb6e8);
 assert(jb69_step(&b,&c,&cycles) && c.pc==0xb6ea);
 /* $B6EA reuses the lookup with the $B69B outer frame. */
 assert(jb69_step(&b,&c,&cycles) && c.pc==0xa61d && c.sp==0xf5);
 assert(jblookup69alt_frame(&b));
 assert(jblookup_step(&b,&c,&cycles) && c.pc==0x5981);
 ram[0x1f6]=0x3b; ram[0x1f7]=0xa2;
 ram[1]=0xec; ram[2]=0xb6; ram[3]=0x20; ram[4]=0xa6;
 ram[0x4b]=0xfe; ram[0x4c]=0xff; c.pc=0xa620; c.sp=0xf5;
 for(unsigned i=0;i<32 && c.pc!=0x59a3;i++)
  assert(jblookup_step(&b,&c,&cycles));
 assert(c.pc==0x59a3);
 for(unsigned i=0;i<32 && c.pc!=0xb6f0;i++)
  assert(jblookup_tail_step(&b,&c,&cycles));
 assert(c.pc==0xb6f0 && c.sp==0xf7 && ram[1]==0x3b && ram[2]==0xa2);
 assert(jb69_step(&b,&c,&cycles) && c.pc==0xb075);
 ram[0x1f6]^=1; assert(!jbpred_step(&b,&c,&cycles)); ram[0x1f6]^=1;
 for(unsigned i=0;i<8 && c.pc!=0xb6f3;i++)
  assert(jbpred_step(&b,&c,&cycles));
 assert(c.pc==0xb6f3 && !(c.p&2u));
 assert(jb69_step(&b,&c,&cycles) && c.pc==0xb6fc);
 assert(jb69_step(&b,&c,&cycles) && c.pc==0xb028 && c.sp==0xf9);
 /* The $B69B lookup returns through $B028 to the next $A242 record. */
 assert(c.pc==0xb028 && c.sp==0xf9);
 ram[1]^=1; assert(!theron_v1_native_scene_jp_b028_step(&b,&c,&cycles)); ram[1]^=1;
 for(unsigned i=0;i<32 && c.pc!=0xa242;i++)
  assert(theron_v1_native_scene_jp_b028_step(&b,&c,&cycles));
 assert(c.pc==0xa242 && c.sp==0xfb && ram[1]==0 && ram[2]==0);
 assert(jb29_code(&b,0xa242,(const uint8_t[]){0x20,0xe8,0xaf,0x94,0xa0,0,0xff,0x75,0xb7},9));
 /* $A242 selects $B775 in the $74/$7B bank pair. */
 assert(theron_v1_scene_cold_bus_write(&b,0xb026,0x75));
 assert(theron_v1_scene_cold_bus_write(&b,0xb027,0xb7));
 ram[1]=0x44; ram[2]=0xa2;
 c=(TheronV1ColdCpu){.pc=0xb025,.sp=0xf9,.p=0x13};
 assert(theron_v1_native_scene_jp_b025_owns(&b,&c));
 ram[1]^=1; assert(!theron_v1_native_scene_jp_b025_owns(&b,&c)); ram[1]^=1;
 ram[0x1fc]^=1; assert(!theron_v1_native_scene_jp_b025_owns(&b,&c)); ram[0x1fc]^=1;
  b.mpr[4]=0x00; assert(!theron_v1_native_scene_jp_b025_owns(&b,&c)); b.mpr[4]=0x7b;
 assert(theron_v1_native_scene_jp_b025_step(&b,&c,&cycles) && c.pc==0xb775 && c.sp==0xf7 && cycles==7);
 assert(jb775_step(&b,&c,&cycles) && c.pc==0xaf88 && c.sp==0xf5 && jb775_copy_frame(&b));
 /* $B775's $AF88 callback enters the bank-$6F projection. */
 const uint8_t db775[]={0x21,0x46,0x69,0x97,0xaf,0x77,0xb7,
   0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1f1,db775,sizeof db775);
 assert(theron_v1_scene_cold_bus_set_mpr(&b,6,0x6f));
 c=(TheronV1ColdCpu){.pc=0xdb42,.sp=0xf0,.p=0x12,.y=0xff};
 assert(jbdb_frame(&b));
 ram[0x1f6]^=1; assert(!jbdb_frame(&b)); ram[0x1f6]^=1;
 assert(theron_v1_scene_cold_bus_set_mpr(&b,4,0));
 assert(!jbdb_frame(&b));
 assert(theron_v1_scene_cold_bus_set_mpr(&b,4,0x7b));
 assert(jbdb_step(&b,&c,&cycles) && c.pc==0xdb43 && c.x==0 && cycles==2);
 assert(jbdb_step(&b,&c,&cycles) && c.pc==0xdb45 && c.a==0x0c);
 assert(jbdb_step(&b,&c,&cycles) && c.pc==0x44e7 && c.sp==0xee);
 /* $B775 scans the $B783 inline list with the $A244 cursor. */
 assert(theron_v1_scene_cold_bus_set_mpr(&b,6,0x69));
 c=(TheronV1ColdCpu){.pc=0xb781,.sp=0xf7,.p=0x03};
 assert(jb775_step(&b,&c,&cycles) && c.pc==0xb02d && c.sp==0xf5);
 assert(jbscan775_entry(&b));
 ram[0x1f6]^=1; assert(!jbscan775_entry(&b)); ram[0x1f6]^=1;
 assert(jbscan_step(&b,&c,&cycles) && c.pc==0x5981 && c.sp==0xf3);
 /* Resume after the shared $5981 pointer-save routine. */
 ram[0x1f6]=0x44; ram[0x1f7]=0xa2; ram[1]=0x83; ram[2]=0xb7;
 c.pc=0xb030; c.sp=0xf5;
 assert(jbscan775_frame(&b) && jbscan_frame(&b));
 ram[0x1f6]^=1; assert(!jbscan_frame(&b)); ram[0x1f6]^=1;
 assert(jbscan_step(&b,&c,&cycles) && c.pc==0xb033);
 /* $B783's second selected record calls $B7B4 with the $6525/$15
  * far descriptor. Scan the authentic list rather than inventing code. */
 ram[1]=0x83; ram[2]=0xb7;
 const uint8_t second_frame[]={0x44,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1f6,second_frame,sizeof second_frame);
 ram[0x47]=0xf2; ram[0x48]=0;
 c=(TheronV1ColdCpu){.pc=0xb030,.sp=0xf5,.p=0x03};
 for(unsigned i=0;i<256 && c.pc!=0xb7b4;i++) assert(jbscan_step(&b,&c,&cycles));
 assert(c.pc==0xb7b4 && c.sp==0xf2 && c.y==7 && jbscan775_second_return_frame(&b));
 ram[0x1f5]^=1; assert(!jbscan775_second_return_frame(&b)); ram[0x1f5]^=1;
 assert(theron_v1_scene_cold_bus_write(&b,0xb06b,0xa9));
 assert(!jbscan775_second_return_frame(&b));
 assert(theron_v1_scene_cold_bus_write(&b,0xb06b,0xb4));
 b.mpr[4]^=1; assert(!jbscan775_second_return_frame(&b)); b.mpr[4]^=1;
 TheronV1ColdCpu saved=c;
 assert(jbscan_step(&b,&c,&cycles) && c.pc==0xc1df && c.sp==0xf0 && cycles==7);
 assert(ram[0x1f1]==0xb6 && ram[0x1f2]==0xb7);
 /* Resume at the far return boundary with the descriptor's mapped pair. */
 assert(theron_v1_scene_cold_bus_set_mpr(&b,3,0x7d));
 assert(theron_v1_scene_cold_bus_set_mpr(&b,4,0x7e));
 c=saved; c.pc=0xb7bb;
 assert(jbscan_step(&b,&c,&cycles) && c.pc==0xb06d && c.sp==0xf4 && cycles==7);
 assert(jbscan_frame(&b));
 assert(jbscan_step(&b,&c,&cycles) && c.pc==0xb06e && c.y==7 && c.sp==0xf5);
 /* Execute the real far dispatcher and mapper for the selected $6525/$15
  * descriptor. The source bytes come from the verified JP Track 02. */
 assert(theron_v1_scene_cold_bus_set_mpr(&b,3,0x74));
 assert(theron_v1_scene_cold_bus_set_mpr(&b,4,0x7b));
 ram[0]=0x68; ram[0x98]=0;
 c=saved;
 assert(jbscan_step(&b,&c,&cycles) && c.pc==0xc1df && c.sp==0xf0);
 for(unsigned i=0;i<128 && c.pc!=0xc39e;i++) {
  TheronV1NativeSceneFarCallResult r=theron_v1_native_scene_far_call_step(&far,&b,&c,&cycles);
  assert(r==THERON_NATIVE_FAR_STEP || r==THERON_NATIVE_FAR_DESCRIPTOR);
 }
 assert(jbscan775_second_far_entry(&b,&c));
 size_t target=(0x7du-0x68u)*8192u+0x525u;
 cd[target]^=1; assert(!jbscan775_second_far_entry(&b,&c)); cd[target]^=1;
 ram[0x1f1]^=1; assert(!jbscan775_second_far_entry(&b,&c)); ram[0x1f1]^=1;
 for(unsigned i=0;i<128 && c.pc!=0xc240;i++) {
  TheronV1NativeClipEntryResult r=theron_v1_native_scene_clip_entry_step(&entry,&b,&c,&cycles);
  assert(r==THERON_NATIVE_CLIP_ENTRY_STEP || r==THERON_NATIVE_CLIP_ENTRY_MAPPER);
 }
 assert(c.pc==0xc240);
 for(unsigned i=0;i<128 && c.pc!=0xc247;i++) {
  TheronV1NativeClipMapperResult r=theron_v1_native_scene_clip_mapper_step(&mapper,&b,&c,&cycles);
  assert(r==THERON_NATIVE_CLIP_MAPPER_STEP || r==THERON_NATIVE_CLIP_MAPPER_DONE);
 }
 assert(jbscan775_second_far_mapped(&b,&c));
 cd[target+1]^=1; assert(!jbscan775_second_far_mapped(&b,&c)); cd[target+1]^=1;
 b.mpr[4]^=1; assert(!jbscan775_second_far_mapped(&b,&c)); b.mpr[4]^=1;
 ram[0x1ed]^=1; assert(!jbscan775_second_far_mapped(&b,&c)); ram[0x1ed]^=1;
 /* Follow the mapped $6525 descriptor to its first bitmap row.
  * Camera and viewport inputs select the visible branch. Code is from the
  * verified track, and the test stops before any VDC or system ROM access. */
 for(unsigned i=0;i<256 && c.pc!=0xc3a8;i++)
  assert(theron_v1_native_scene_clip_descriptor_step(&clip_descriptor,&b,&c,&cycles)>=0);
 assert(c.pc==0xc3a8);
 r=0;
 for(unsigned i=0;i<256 && r==0;i++)
  r=theron_v1_native_scene_clip_bounds_step(&clip_bounds,&b,&c,&cycles);
 assert(r==THERON_NATIVE_CLIP_BOUNDS_CONTINUE && c.pc==0xc3f8);
 ram[0x71e]=0x7f; ram[0x71f]=0x7f;
 ram[0x48]=4; ram[0x722]=0x23; ram[0x723]=0; ram[0x724]=0x2b;
 r=0;
 for(unsigned i=0;i<256 && r==0;i++)
  r=theron_v1_native_scene_draw_prefix_step(&draw_prefix,&b,&c,&cycles);
 assert(r==THERON_NATIVE_DRAW_PREFIX_CLIP_CALL);
 r=0;
 for(unsigned i=0;i<1000 && r==0;i++)
  r=theron_v1_native_scene_clip_finish_step(&clip_finish,&b,&c,&cycles);
 assert(r==THERON_NATIVE_CLIP_FINISH_DRAW && c.pc==0xc1e5);
 for(unsigned i=0;i<32 && c.pc!=0xc515;i++) {
  int fr=theron_v1_native_scene_far_call_step(&far,&b,&c,&cycles);
  assert(fr==THERON_NATIVE_FAR_STEP || fr==THERON_NATIVE_FAR_DRAW);
 }
 assert(c.pc==0xc515 && c.sp==0xed && b.mpr[3]==0x7d && b.mpr[4]==0x7e);
 r=0;
 for(unsigned i=0;i<1000 && r==0;i++)
  r=theron_v1_native_scene_bitmap_setup_step(&bitmap_setup,&b,&c,&cycles);
 assert(r==THERON_NATIVE_BITMAP_SETUP_TILE && c.pc==0xc522);
 puts("PASS: authentic JP B501/B5CE row handoffs");
 return 0;
}
