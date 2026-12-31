#include "theron_v1_native_scene_jp_row_return.h"
#include <assert.h>
#include "theron_v1_track02.h"
#include "theron_v1_native_scene_far_call.h"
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
 TheronV1NativeSceneFarCallSource far_source;
 assert(theron_v1_native_scene_far_call_read(track,(size_t)length,md5,&far_source));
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
 /* The live $3480 row has the same callback but a different saved
  * pointer. Exercise both mapper returns and reject a damaged outer frame. */
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 ram[0x1ef]=0x9b; ram[0x1f0]=0xcb; ram[0x1f1]=0x80; ram[0x1f2]=0x34;
 ram[0x9d]=0; ram[0x9f]=0x10;
 cpu=(TheronV1ColdCpu){.pc=0xcc9b,.sp=0xee,.p=0};
 before=cpu; ram[0x1f3]^=1;
 assert(!jr149_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f3]^=1;
 for(unsigned i=0;i<64 && cpu.pc!=0xcd0a;i++)
  if(!jr149_step(&bus,&cpu,&cycles)) {fprintf(stderr,"3480 failed pc=%04x sp=%02x mpr=%02x/%02x/%02x\n",cpu.pc,cpu.sp,bus.mpr[3],bus.mpr[4],bus.mpr[5]); return 1;}
 assert(cpu.pc==0xcd0a && cpu.sp==0xee && bus.mpr[3]==0x78 && bus.mpr[4]==0x79);
 ram[0x1f1]=0xc0; ram[0x1f2]=0x2b; ram[0x9d]=0x17;
 /* The alternate $78/$79 row reads a non-$C0 descriptor. */
 ram[0x20]=6; ram[0x9d]=0x82; ram[0xa0]=0x20; ram[0xa1]=0x20;
 ram[0x26]=0x17;
 cpu=(TheronV1ColdCpu){.pc=0xccac,.sp=0xee,.p=0,.a=0x17,.y=6};
 assert(jr149_step(&bus,&cpu,&cycles) && cpu.pc==0xccae && cpu.a==0x17 && cycles==7);
 for(unsigned i=0;i<32 && cpu.pc!=0xccf6;i++)
  assert(jr149_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xccf6 && cpu.sp==0xed && ram[0x9e]==0x17);
 assert(jr149_step(&bus,&cpu,&cycles) && cpu.pc==0xc570 && cpu.sp==0xeb);
 /* $CCE1's clear-bit path resolves and copies the tile via $CC38. */
 ram[0x9e]=0; ram[0xa0]=0x20; ram[0xa1]=0x20;
 ram[0x26]=0x12; ram[0x27]=0x34; ram[0]=0x68;
 cpu=(TheronV1ColdCpu){.pc=0xcce1,.sp=0xed,.p=2,.y=6};
 assert(jr149_step(&bus,&cpu,&cycles) && cpu.pc==0xcce4 && cycles==6);
 ram[0x1f3]^=1; assert(!jr236_step(&bus,&cpu,&cycles)); ram[0x1f3]^=1;
 for(unsigned i=0;i<64 && cpu.pc!=0xcced;i++) assert(jr236_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xcced && cpu.sp==0xed && cpu.x==0x34 && cpu.a==0xb2);
 assert(bus.mpr[5]==0x72 && ram[0x14]==0x12);
 assert(jb29_code(&bus,0xcced,(const uint8_t[]){0x73,0x34,0xb2,0x82,0x20,8,0},7));
 /* The timed TII owner resumes at $CCF4. */
 cpu.pc=0xccf4;
 assert(jr236_step(&bus,&cpu,&cycles) && cpu.pc==0xccf6);
 /* $C57F's clear-bit path increments A twice before adding $9C. */
 ram[0x9e]=0x17; ram[0x9c]=0x05;
 ram[0x1ec]=0xf8; ram[0x1ed]=0xcc;
 cpu=(TheronV1ColdCpu){.pc=0xc57f,.sp=0xeb,.p=0,.a=7,.x=0x48};
 assert(jr149_step(&bus,&cpu,&cycles) && cpu.pc==0xc582 && cycles==6);
 assert(jr149_step(&bus,&cpu,&cycles) && cpu.pc==0xc583 && cpu.a==8);
 assert(jr149_step(&bus,&cpu,&cycles) && cpu.pc==0xc584 && cpu.a==9);
 assert(jr149_step(&bus,&cpu,&cycles) && cpu.pc==0xc586 && cpu.a==14);
 for(unsigned i=0;i<8 && cpu.pc!=0xccf9;i++) assert(jr149_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xccf9 && cpu.sp==0xed && cpu.y==14);
 /* The live $3640 row returns to $CB9C with the same mapped banks. */
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 cpu=(TheronV1ColdCpu){.pc=0xcb9c,.sp=0xf0,.p=0,.a=0x50,.x=8,.y=0};
 ram[0x1ef]=0x9b; ram[0x1f0]=0xcb; ram[0x1f1]=0x40; ram[0x1f2]=0x36;
 ram[0x7a4]=0x1b;
 assert(jr237_step(&bus,&cpu,&cycles) && cpu.pc==0xcb9f && cpu.a==0x1b);
 cpu.pc=0xcb9c; ram[0x1f2]^=1;
 assert(!jr237_step(&bus,&cpu,&cycles)); ram[0x1f2]^=1;
 /* The live $3640 row calls $CC9B again after the $CB9C return. */
 ram[0x1ef]=0x9b; ram[0x1f0]=0xcb; ram[0x1f1]=0x40; ram[0x1f2]=0x36;
 cpu=(TheronV1ColdCpu){.pc=0xcc9b,.sp=0xee,.p=0};
 assert(jr149_step(&bus,&cpu,&cycles) && cpu.pc==0xcc9d);
 cpu.pc=0xcc9b; ram[0x1f2]^=1;
 assert(!jr149_step(&bus,&cpu,&cycles)); ram[0x1f2]^=1;
 /* The live $3640 row's first mapper has changed MPR3 at $44EE. */
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x78));
 ram[0x1ed]=0x9f; ram[0x1ee]=0xcc;
 cpu=(TheronV1ColdCpu){.pc=0x44ee,.sp=0xea,.p=0};
 assert(jr149_step(&bus,&cpu,&cycles) && cpu.pc==0x44ef);
 cpu.pc=0x44ee; cpu.sp=0xea; ram[0x1f2]^=1;
 assert(!jr149_step(&bus,&cpu,&cycles)); ram[0x1f2]^=1;
 /* The second mapper retains $CCA3 above the same live $3640 row. */
 ram[0x1ed]=0xa3; ram[0x1ee]=0xcc;
 cpu=(TheronV1ColdCpu){.pc=0x44f1,.sp=0xec,.p=0,.a=0x11};
 assert(jr149_step(&bus,&cpu,&cycles) && cpu.pc==0x44f2);
 cpu.pc=0x44f1; cpu.sp=0xec; ram[0x1f2]^=1;
 assert(!jr149_step(&bus,&cpu,&cycles)); ram[0x1f2]^=1;
 /* $CB9C is the return from the second $CC9B callback. */
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 cpu=(TheronV1ColdCpu){.pc=0xcb9c,.sp=0xf0,.p=0x80,.a=0xd0,.x=8,.y=0};
 ram[0x1f1]=0xc0; ram[0x1f2]=0x2b; ram[0x27a4-0x2000]=0;
 assert(jr237_frame(&bus,&cpu));
 ram[0x1f3]^=1; assert(!jr237_step(&bus,&cpu,&cycles)); ram[0x1f3]^=1;
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x70));
 assert(!jr237_step(&bus,&cpu,&cycles));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 for(unsigned i=0;i<5;i++) assert(jr237_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xcbae && ram[0x7a4]==1);
 ram[0xc4]=2;
 assert(jr237_step(&bus,&cpu,&cycles) && cpu.pc==0xcbb0 && ram[0xc4]==1);
 assert(jr237_step(&bus,&cpu,&cycles) && cpu.pc==0xcb99);
 assert(jr237_step(&bus,&cpu,&cycles) && cpu.pc==0xcc9b && cpu.sp==0xee);
 assert(jr149_step(&bus,&cpu,&cycles) && cpu.pc==0xcc9d);
 cpu=(TheronV1ColdCpu){.pc=0xcb9c,.sp=0xf0,.p=0x80};
 ram[0x7a4]=3;
 for(unsigned i=0;i<5;i++) assert(jr237_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xcba7 && ram[0x7a4]==0);
 assert(!jr237_step(&bus,&cpu,&cycles)); /* TII belongs to the clocked owner. */
 cpu=(TheronV1ColdCpu){.pc=0xcbb2,.sp=0xf0,.p=0};
 assert(jr237_step(&bus,&cpu,&cycles) && cpu.pc==0x45dd && cpu.sp==0xee);
 assert(ram[0x1ef]==0xb4 && ram[0x1f0]==0xcb && cycles==7);
 cpu=(TheronV1ColdCpu){.pc=0xcbb7,.sp=0xf0,.p=0};
 ram[0x7a3]=3;
 for(unsigned i=0;i<5;i++) assert(jr237_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xcbc2 && ram[0x7a3]==0);
 cpu=(TheronV1ColdCpu){.pc=0xcbb7,.sp=0xf0,.p=0};
 ram[0x7a3]=0;
 for(unsigned i=0;i<5;i++) assert(jr237_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xcbcb && ram[0x7a3]==1);

 /* $CBD4's plane returns with the two coordinate bytes still live. */
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 ram[0x1f1]=0xc0; ram[0x1f2]=0x2b; ram[0x94]=5; ram[0x95]=1;
 cpu=(TheronV1ColdCpu){.pc=0xcbd4,.sp=0xf0,.p=0,.a=4};
 assert(jr237_step(&bus,&cpu,&cycles) && cpu.pc==0xcbf9 && cpu.sp==0xee);
 /* Model the separately clocked plane return. */
 cpu.pc=0xcbd7; cpu.sp=0xf0; ram[0]=0x68; ram[0x9f]=0x0f;
 for(unsigned i=0;i<12 && cpu.pc!=0xcbe6;i++) assert(jr237_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xcbe6 && cpu.sp==0xf2 && ram[0x21]==0xc5 && ram[0x22]==0x2c);
 for(unsigned i=0;i<40 && cpu.pc!=0xcbed;i++) assert(jr237_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xcbed && cpu.sp==0xf2 && bus.mpr[3]==0x77 && bus.mpr[4]==0x78);
 /* $CBED calls $C597 with the mapped coordinate, then advances the row. */
 const uint8_t root[]={0xd2,0xc1,0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1f3,root,sizeof root);
 ram[0x97]=0; ram[0x8e]=1; ram[8]=1;
 cpu=(TheronV1ColdCpu){.pc=0xcbed,.sp=0xf2,.p=0};
 assert(jr237_step(&bus,&cpu,&cycles) && cpu.pc==0xcbef && cycles==4);
 assert(jr237_step(&bus,&cpu,&cycles) && cpu.pc==0xc597 && cpu.sp==0xf0 && cycles==7);
 assert(ram[0x1f1]==0xf1 && ram[0x1f2]==0xcb);
 ram[0x1f1]^=1; assert(!jr237_step(&bus,&cpu,&cycles)); ram[0x1f1]^=1;
 for(unsigned i=0;i<16 && cpu.pc!=0xc1d3;i++) assert(jr237_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xc1d3 && cpu.sp==0xf4 && ram[0x8e]==0 && ram[8]==0);
 /* Nonzero count enters $C567, returns to $C59F, and loops to $CB85. */
 memcpy(ram+0x1f3,root,sizeof root);
 ram[0x97]=1; ram[0x8e]=2; ram[0x20]=0; ram[0xa0]=0; ram[0xa1]=0x20; ram[0]=0x20;
 cpu=(TheronV1ColdCpu){.pc=0xcbed,.sp=0xf2,.p=0};
 for(unsigned i=0;i<64 && cpu.pc!=0xcb85;i++) assert(jr237_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xcb85 && cpu.sp==0xf2 && ram[0x8e]==1 && ram[0x20]==2);
 assert(jr237_step(&bus,&cpu,&cycles) && cpu.pc==0xcb87);
 assert(jr237_step(&bus,&cpu,&cycles) && cpu.pc==0xcb89);
 assert(jr237_step(&bus,&cpu,&cycles) && cpu.pc==0xcb8c);
 assert(!jr237_step(&bus,&cpu,&cycles)); /* TII is timed separately. */
 cpu.pc=0xcb93;
 for(unsigned i=0;i<6 && cpu.pc!=0xcc9b;i++) assert(jr237_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xcc9b && cpu.sp==0xee && ram[0x1ef]==0x9b && ram[0x1f0]==0xcb);
 /* $C1D3 restores the saved bank, clears the scene and dispatches. */
 memcpy(ram+0x1f6,(const uint8_t[]){0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40},10);
 ram[0x1f5]=0x70;
 cpu=(TheronV1ColdCpu){.pc=0xc1d3,.sp=0xf4,.p=0};
 assert(jr238_cleanup_frame(&bus));
 ram[0x1f5]^=1; assert(!jr238_cleanup_step(&bus,&cpu,&cycles)); ram[0x1f5]^=1;
 assert(jr238_cleanup_step(&bus,&cpu,&cycles) && cpu.pc==0xc1d4 && cpu.a==0x70 && cpu.sp==0xf5);
 assert(jr238_cleanup_step(&bus,&cpu,&cycles) && cpu.pc==0xc1d6 && bus.mpr[5]==0x70);
 assert(jr238_cleanup_step(&bus,&cpu,&cycles) && cpu.pc==0x5917 && cpu.sp==0xf3);
 /* Execute the separately owned reset, verifying its source and return frame. */
 const uint8_t reset[]={0x9c,0x27,0x27,0x9c,0x20,0x27,0x9c,0x21,0x27,0xa9,0xff,0x8d,0x1b,0x27,0x60};
 assert(jb29_code(&bus,0x5917,reset,sizeof reset));
 ram[0x727]=9; ram[0x720]=9; ram[0x721]=9; ram[0x71b]=0;
 for(unsigned i=0;i<6 && cpu.pc!=0xc1d9;i++)
  assert(theron_v1_native_scene_far_call_step(&far_source,&bus,&cpu,&cycles)==THERON_NATIVE_FAR_STEP);
 assert(cpu.pc==0xc1d9 && cpu.sp==0xf5 && !ram[0x727] && !ram[0x720] &&
  !ram[0x721] && ram[0x71b]==0xff);
 ram[0x72b]=3;
 assert(jr238_cleanup_step(&bus,&cpu,&cycles) && cpu.pc==0xc1dc && cpu.a==3);
 assert(jr238_cleanup_step(&bus,&cpu,&cycles) && cpu.pc==0x59a3);
 ram[1]=0x4a; ram[2]=0xc1;
 ram[0x1f6]^=1; assert(!jblookup_tail_step(&bus,&cpu,&cycles)); ram[0x1f6]^=1;
 for(unsigned i=0;i<16 && cpu.pc!=0xc14d;i++) assert(jblookup_tail_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xc14d && cpu.sp==0xf7 && ram[1]==0x4d && ram[2]==0xa2);
 /* Both source-backed bank pairs can reach $CBED after coordinate mapping.
  * Mixed pairs must not enter the post-row owner. */
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 memcpy(ram+0x1f3,root,sizeof root);
 ram[0x97]=0; ram[0x8e]=1; ram[8]=1;
 cpu=(TheronV1ColdCpu){.pc=0xcbed,.sp=0xf2,.p=0};
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x79));
 assert(jr237_frame(&bus,&cpu));
 assert(jr237_step(&bus,&cpu,&cycles) && cpu.pc==0xcbef);
 assert(jr237_step(&bus,&cpu,&cycles) && cpu.pc==0xc597);
 for(unsigned i=0;i<16 && cpu.pc!=0xc1d3;i++) assert(jr237_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xc1d3 && cpu.sp==0xf4);
 ram[0x1f5]=0x70;
 assert(jr238_cleanup_frame(&bus));
 assert(jr238_cleanup_step(&bus,&cpu,&cycles) && cpu.pc==0xc1d4);
 assert(jr238_cleanup_step(&bus,&cpu,&cycles) && cpu.pc==0xc1d6 && bus.mpr[5]==0x70);
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 memcpy(ram+0x1f3,root,sizeof root);
 ram[0x97]=0x11; ram[0x8e]=2; ram[0x20]=0; ram[0xa0]=0; ram[0xa1]=0x20; ram[0]=0x20;
 cpu=(TheronV1ColdCpu){.pc=0xcbed,.sp=0xf2,.p=0,.a=0x11,.x=0,.y=0x2a};
 for(unsigned i=0;i<1024 && cpu.pc!=0xcb85;i++) assert(jr237_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xcb85 && cpu.sp==0xf2 && ram[0x8e]==1 && ram[0x20]!=0);
 for(unsigned i=0;i<3;i++) assert(jr237_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xcb8c && jr237_frame(&bus,&cpu));
 memcpy(ram+0x1f3,root,sizeof root);
 cpu=(TheronV1ColdCpu){.pc=0xcbed,.sp=0xf2,.p=0};
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
 assert(!jr237_step(&bus,&cpu,&cycles)); /* $77/$79 */
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x78));
 assert(!jr237_step(&bus,&cpu,&cycles)); /* $78/$78 is only an intermediate mapper pair. */
 /* The next row has different saved coordinates under the $78/$79 pair. */
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x79));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 memcpy(ram+0x1f3,root,sizeof root);
 ram[0x1ef]=0x9b; ram[0x1f0]=0xcb; ram[0x1f1]=0x80; ram[0x1f2]=0x2d;
 ram[0]=0x68; ram[0x9f]=0x10;
 cpu=(TheronV1ColdCpu){.pc=0xcc9b,.sp=0xee,.p=0x80,.a=0x80,.x=0,.y=0x2a};
 ram[0x1f3]^=1; assert(!jr149_step(&bus,&cpu,&cycles)); ram[0x1f3]^=1;
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x78));
 assert(!jr149_step(&bus,&cpu,&cycles)); /* mixed pair with dynamic coordinates */
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x79));
 assert(jr149_step(&bus,&cpu,&cycles) && cpu.pc==0xcc9d && cpu.a==0x10);
 assert(jr149_step(&bus,&cpu,&cycles) && cpu.pc==0x44e7 && cpu.sp==0xec);
 for(unsigned i=0;i<32 && cpu.pc!=0xcca4;i++) assert(jr149_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xcca4 && cpu.sp==0xee && bus.mpr[3]==0x78 && bus.mpr[4]==0x79);
 /* $CCA6 tests the full byte, and both $CCA8/$CCAE are BEQ.
  * The branch destination is left to its source owner. */
 for(unsigned i=0;i<3;i++) {
  uint8_t value=(uint8_t[]){0,1,0x10}[i];
  ram[0x1f1]=0x80; ram[0x1f2]=0x2d; ram[0x1ef]=0x9b; ram[0x1f0]=0xcb;
  ram[0x9f]=0x10; ram[0x9d]=value;
  cpu=(TheronV1ColdCpu){.pc=0xcc9b,.sp=0xee,.p=0x80,.a=0x80,.x=0,.y=0x2a};
  for(unsigned j=0;j<40 && cpu.pc!=0xcca8;j++) assert(jr149_step(&bus,&cpu,&cycles));
  assert(cpu.pc==0xcca8 && cpu.a==value);
  assert(jr149_step(&bus,&cpu,&cycles));
  assert(cpu.pc==(value?0xccaau:0xcd0au) && cycles==(value?2u:4u));
 }
 cpu=(TheronV1ColdCpu){.pc=0xccac,.sp=0xee,.p=0,.y=0};
 ram[0xa0]=2; ram[0xa1]=0x20; ram[2]=0;
 assert(jr149_step(&bus,&cpu,&cycles) && cpu.pc==0xccae && cpu.a==0);
 assert(jr149_step(&bus,&cpu,&cycles) && cpu.pc==0xcc90 && cycles==4);
 /* Captured $C589 carry-set return from the second mapped row. */
 const uint8_t c589_frame[]={0xf8,0xcc,0,0x9b,0xcb,0x40,0x2f,
  0xd2,0xc1,0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1ec,c589_frame,sizeof c589_frame);
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x79));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 cpu=(TheronV1ColdCpu){.pc=0xc589,.sp=0xeb,.p=1,.a=0xcd,.x=0,.y=0xcd};
 before=cpu;
 ram[0x1f1]^=1;
 assert(!jr149_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f1]^=1;
 assert(jr149_step(&bus,&cpu,&cycles) && cpu.pc==0xc58b && cycles==2);
 for(unsigned i=0;i<20 && cpu.pc!=0xccf9;i++) assert(jr149_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xccf9 && cpu.sp==0xed);
 assert(jr149_step(&bus,&cpu,&cycles) && cpu.pc==0xccfa && cpu.a==0);
 assert(jr149_step(&bus,&cpu,&cycles) && cpu.pc==0xcd08);
 assert(jr149_step(&bus,&cpu,&cycles) && cpu.pc==0xcd0a);
 /* Captured $CB9C return with the $2F40 row pointer. */
 memcpy(ram+0x1f3,root,sizeof root);
 ram[0x1ef]=0x9b; ram[0x1f0]=0xcb; ram[0x1f1]=0x40; ram[0x1f2]=0x2f;
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 for(unsigned i=0;i<2;i++) {
  ram[0x7a4]=(uint8_t)(2+i);
  cpu=(TheronV1ColdCpu){.pc=0xcb9c,.sp=0xf0,.p=0,.a=0x50,.x=8,.y=0};
  before=cpu; ram[0x1f1]^=1;
  assert(!jr237_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
  ram[0x1f1]^=1;
  for(unsigned j=0;j<4;j++) assert(jr237_step(&bus,&cpu,&cycles));
  assert(cpu.pc==0xcba5 && ram[0x7a4]==(uint8_t)((3+i)&3u));
  assert(jr237_step(&bus,&cpu,&cycles) && cpu.pc==(i?0xcba7:0xcbae));
  if(!i) {
   for(unsigned count=1;count<=2;count++) {
    cpu.pc=0xcbae; ram[0xc4]=(uint8_t)count;
    assert(jr237_step(&bus,&cpu,&cycles) && cpu.pc==0xcbb0 && cycles==6 &&
           ram[0xc4]==count-1u);
    assert(jr237_step(&bus,&cpu,&cycles) && cpu.pc==(count==1?0xcbb2:0xcb99) &&
           cycles==(count==1?2u:4u));
   }
  }
 }
 /* Captured $44EE after the first mapping selected $78. */
 const uint8_t frame_44ee[]={0x10,0x10,0x9f,0xcc,0x9b,0xcb,0x40,0x2f,
  0xd2,0xc1,0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1eb,frame_44ee,sizeof frame_44ee);
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 ram[0]=0x68;
 cpu=(TheronV1ColdCpu){.pc=0x44ee,.sp=0xea,.p=0,.a=0x78,.x=8,.y=0};
 before=cpu; ram[0x1f1]^=1;
 assert(!jr149_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f1]^=1;
 assert(jr149_step(&bus,&cpu,&cycles) && cpu.pc==0x44ef && cpu.a==0x10);
 for(unsigned i=0;i<32 && cpu.pc!=0xcca4;i++) assert(jr149_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xcca4 && cpu.sp==0xee && bus.mpr[3]==0x78 && bus.mpr[4]==0x79);
 /* Strict JP $CC9B callback after $CB99 with the $32C0 row. */
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 const uint8_t row32c0[]={0x9b,0xcb,0xc0,0x32,0xd2,0xc1,0x70,0x4d,
  0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1ef,row32c0,sizeof row32c0);
 cpu=(TheronV1ColdCpu){.pc=0xcc9b,.sp=0xee,.p=0,.a=1,.x=8,.y=0};
 before=cpu; ram[0x1f2]^=1;
 assert(!jr149_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f2]^=1;
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x76));
 assert(!jr149_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
 uint8_t descriptor=ram[0x9f];
 assert(jr149_step(&bus,&cpu,&cycles) && cpu.pc==0xcc9d && cpu.a==descriptor && cycles==4);
 /* Strict $44EE mapper call with the paired $CC9F/$CB9B/$32C0 frame. */
 const uint8_t map32c0[]={0x9f,0xcc,0x9b,0xcb,0xc0,0x32,0xd2,0xc1,0x70,0x4d,
  0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1ed,map32c0,sizeof map32c0);
 ram[0]=0x77; ram[0x1eb]=0x01; ram[0x1ec]=0x10;
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 cpu=(TheronV1ColdCpu){.pc=0x44ee,.sp=0xea,.p=0,.a=0x78,.x=8,.y=0};
 before=cpu; ram[0x1f2]^=1;
 assert(!jr149_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f2]^=1;
 assert(jr149_step(&bus,&cpu,&cycles) && cpu.pc==0x44ef);
 for(unsigned i=0;i<32 && cpu.pc!=0xcca0;i++) assert(jr149_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xcca0 && cpu.sp==0xee && bus.mpr[3]==0x78 && bus.mpr[4]==0x78);
 assert(jr149_step(&bus,&cpu,&cycles) && cpu.pc==0xcca1);
 assert(jr149_step(&bus,&cpu,&cycles) && cpu.pc==0x44f1 && cpu.sp==0xec);
 before=cpu; ram[0x1ed]^=1;
 assert(!jr149_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1ed]^=1;
 for(unsigned i=0;i<16 && cpu.pc!=0xcca4;i++) assert(jr149_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xcca4 && cpu.sp==0xee && bus.mpr[3]==0x78 && bus.mpr[4]==0x79);
 /* Strict $C589 mapped return on the $32C0 row. */
 const uint8_t mapped32c0[]={0xf8,0xcc,0,0x9b,0xcb,0xc0,0x32,0xd2,0xc1,
  0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1ec,mapped32c0,sizeof mapped32c0);
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x79));
 cpu=(TheronV1ColdCpu){.pc=0xc589,.sp=0xeb,.p=1,.a=0xc9,.x=8,.y=0xc9};
 before=cpu; ram[0x1f2]^=1;
 assert(!jr149_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f2]^=1;
 assert(jr149_step(&bus,&cpu,&cycles) && cpu.pc==0xc58b && cycles==2);
 /* The live $3640 row returns through $CCF8 to $C589. */
 ram[0x1f1]=0x40; ram[0x1f2]=0x36;
 cpu=(TheronV1ColdCpu){.pc=0xc589,.sp=0xeb,.p=1,.a=0xdb,.x=8,.y=0xdb};
 before=cpu; ram[0x1f3]^=1;
 assert(!jr149_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f3]^=1;
 assert(jr149_step(&bus,&cpu,&cycles) && cpu.pc==0xc58b && cycles==2);
 /* The live $39C0 row enters through the nested $C799 call. */
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x78));
 const uint8_t nested39c0[]={0x9b,0xc7,0x9b,0xcb,0xc0,0x39,0xd2,0xc1,
  0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1ed,nested39c0,sizeof nested39c0);
 cpu=(TheronV1ColdCpu){.pc=0xcc9b,.sp=0xee,.p=0,.a=1,.x=8,.y=0};
 before=cpu; ram[0x1f1]^=1;
 assert(!jr149_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f1]^=1; ram[0x1ed]^=1;
 assert(!jr149_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1ed]^=1;
 assert(jr149_step(&bus,&cpu,&cycles) && cpu.pc==0xcc9d && cycles==4);
 /* The nested $39C0 scanner retains its outer return during both
  * mapper calls, which replace the inner return on the stack. */
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x78));
 const uint8_t nested_map[]={0x9f,0xcc,0x9b,0xcb,0xc0,0x39,0xd2,0xc1,
  0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1ed,nested_map,sizeof nested_map); ram[0]=0x68;
 cpu=(TheronV1ColdCpu){.pc=0x44e7,.sp=0xec,.p=0,.a=0x10,.x=8,.y=0};
 before=cpu; ram[0x1ef]^=1;
 assert(!jr149_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1ef]^=1;
 assert(jr149_step(&bus,&cpu,&cycles) && cpu.pc==0x44e8 && cycles==3);
 for(unsigned i=0;i<16 && cpu.pc!=0xcca0;i++) assert(jr149_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xcca0 && cpu.sp==0xee && bus.mpr[3]==0x78);
 assert(jr149_step(&bus,&cpu,&cycles) && cpu.pc==0xcca1);
 assert(jr149_step(&bus,&cpu,&cycles) && cpu.pc==0x44f1);
 for(unsigned i=0;i<16 && cpu.pc!=0xcca4;i++) assert(jr149_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xcca4 && cpu.sp==0xee && bus.mpr[4]==0x79);
 /* The live $39C0 row returns through $CCF8 into $C589. */
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x79));
 const uint8_t nested_return[]={0xf8,0xcc,0,0x9b,0xcb,0xc0,0x39,0xd2,0xc1,
  0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1ec,nested_return,sizeof nested_return);
 cpu=(TheronV1ColdCpu){.pc=0xc589,.sp=0xeb,.p=1,.a=0xdb,.x=8,.y=0xdb};
 before=cpu; ram[0x1f1]^=1;
 assert(!jr149_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f1]^=1;
 assert(jr149_step(&bus,&cpu,&cycles) && cpu.pc==0xc58b && cycles==2);
 for(unsigned i=0;i<8 && cpu.pc!=0xc596;i++) assert(jr149_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xc596);
 assert(jr149_step(&bus,&cpu,&cycles) && cpu.pc==0xccf9 && cpu.sp==0xed);
 /* The $39C0 nested row takes the $CC95 callback and returns to $CC98. */
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x78));
 const uint8_t cb39[]={0x97,0xcc,0x9b,0xcb,0xc0,0x39,0xd2,0xc1,0x70,0x4d,
  0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1ed,cb39,sizeof cb39); ram[0]=0x68; ram[0xc1]=0x0f; ram[0xbe]=0; ram[0xbf]=0x21;
 cpu=(TheronV1ColdCpu){.pc=0xcbf9,.sp=0xec,.p=1,.a=4,.x=1,.y=0};
 before=cpu; ram[0x1ef]^=1;
 assert(!jblookup_plane_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1ef]^=1;
 assert(jblookup_callback_row_frame(&bus));
 assert(jblookup_plane_step(&bus,&cpu,&cycles) && cpu.pc==0xcbfa);
 for(unsigned i=0;i<2048 && cpu.pc!=0xcc98;i++) assert(jblookup_plane_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xcc98 && cpu.sp==0xee);
 assert(jr149_step(&bus,&cpu,&cycles) && cpu.pc==0xc721);
 puts("PASS: qualified JP row entry and skip continuation");
 return 0;
}
