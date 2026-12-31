#include "theron_v1_native_scene_jp_row_return.h"
#include "theron_v1_native_scene_tile_cursor.h"
#include "theron_v1_native_scene_jp_row_return.h"
#include "theron_v1_native_scene_jp_row_mask_timed.h"
#include "theron_v1_native_loaded_entry.h"
#include "theron_v1_vdc_device.h"
#include "theron_v1_vdc_display_clock.h"
#include "theron_v1_native_loaded_entry.h"
#include "theron_v1_vdc_device.h"
#include "theron_v1_vdc_display_clock.h"
#include <assert.h>
#include "theron_v1_track02.h"
#include "theron_v1_dungeon_handoff.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static bool scan(void *ctx,TheronV1HostScanEvent event,unsigned line,int flags)
{ (void)ctx; (void)event; (void)line; (void)flags; return true; }
static bool unexpected_io(void *context,uint32_t physical,uint8_t *value)
{
 (void)physical; (void)value; ++*(unsigned *)context; return true;
}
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
 TheronV1NativeSceneTileCursorSource cursor;
 assert(theron_v1_native_scene_tile_cursor_read(track,(size_t)length,md5,&cursor));
 free(track);
 TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=sizeof ram,
  .cd_ram=cd,.cd_size=sizeof cd,.backup_ram=bram,.backup_size=sizeof bram};
 const uint8_t mpr[]={0xff,0xf8,0x68,0x77,0x78,0x70,0x69,0};
 TheronV1SceneColdMappedBus bus;
 assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 /* The live $3640 row reaches the same plane service as $3480.
  * Require the entire saved frame and the established bank pair. */
 const uint8_t live3640[]={0,0x9b,0xcb,0x40,0x36,0xd2,0xc1,0x70,0x4d,
  0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 memcpy(ram+0x1ee,live3640,sizeof live3640);
 assert(jr151_frame(&bus));
 ram[0x1f2]^=1; assert(!jr151_frame(&bus)); ram[0x1f2]^=1;
 /* $39C0 reaches the same plane service after the first timed TII. */
 const uint8_t live39c0[]={0,0x9b,0xcb,0xc0,0x39,0xd2,0xc1,0x70,0x4d,
  0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1ee,live39c0,sizeof live39c0);
 assert(jr151_frame(&bus));
 TheronV1ColdCpu plane39c0={.pc=0xcd75,.sp=0xed,.p=0,.a=0x6d,.x=0x35,.y=0xb7};
 TheronV1ColdCpu before39c0=plane39c0;
 unsigned cycles39c0=0;
 ram[0x1f2]^=1;
 assert(!jr151_step(&bus,&plane39c0,&cycles39c0) &&
        !memcmp(&plane39c0,&before39c0,sizeof plane39c0));
 ram[0x1f2]^=1;
 assert(jr151_step(&bus,&plane39c0,&cycles39c0) && plane39c0.pc==0xcd77 && plane39c0.a==1);
 /* $3800 reaches the plane service after the first timed TII.
  * The original $CB9B row and callback frame remain on the stack. */
 const uint8_t live3800[]={0,0x9b,0xcb,0,0x38,0xd2,0xc1,0x70,0x4d,
  0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1ee,live3800,sizeof live3800);
 assert(jr151_frame(&bus));
 TheronV1ColdCpu plane3800={.pc=0xcd75,.sp=0xed,.p=0,.a=0x6c,.x=0xe1,.y=0x63};
 TheronV1ColdCpu before3800=plane3800;
 unsigned cycles3800=0;
 ram[0x1f2]^=1;
 assert(!jr151_step(&bus,&plane3800,&cycles3800) &&
        !memcmp(&plane3800,&before3800,sizeof plane3800));
 ram[0x1f2]^=1;
 assert(jr151_step(&bus,&plane3800,&cycles3800) && plane3800.pc==0xcd77 && plane3800.a==1);
 assert(jr151_step(&bus,&plane3800,&cycles3800) && plane3800.pc==0xcd79 && ram[0x9b]==1);
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x70));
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
 assert(jr150_tii_source(&bus,&cpu));
 before=cpu; before.x^=1u; assert(!jr150_tii_source(&bus,&before));
 assert(theron_v1_scene_cold_bus_write(&bus,0xcd6e,0xf3));
 assert(!jr150_tii_source(&bus,&cpu));
 assert(theron_v1_scene_cold_bus_write(&bus,0xcd6e,0x73));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x78));
 assert(!jr150_tii_source(&bus,&cpu));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
 uint8_t lo,hi;
 assert(theron_v1_scene_cold_bus_read(&bus,0xcd6f,&lo) && lo==0x35);
 assert(theron_v1_scene_cold_bus_read(&bus,0xcd70,&hi) && hi==0x6d);
 uint8_t expected[8];
 for(unsigned j=0;j<8;j++)
  assert(theron_v1_scene_cold_bus_read(&bus,0x6d35+j,&expected[j]));
 TheronV1ColdCpu initial=cpu;
 for(unsigned ratio=3;ratio<=12;ratio+=9) {
  cpu=initial;
  for(unsigned j=0;j<8;j++) assert(theron_v1_scene_cold_bus_write(&bus,0x2082+j,0));
  TheronV1NativeLoadedTia tia={.src=0x6d35,.dst=0x2082,.mode=3,.len=8,
      .ratio=ratio,.left=17u*ratio,.cpu=cpu,.active=true};
  memcpy(tia.mpr,bus.mpr,sizeof tia.mpr);
  Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc); assert(vdc);
  TheronV1VdcDisplayClock display={0}; TheronV1HostLineClock line={0};
  TheronV1AdpcmSchedule audio={0}; TheronV1HostAudioClockBridge clock={0}; uint8_t vce=0;
  theron_v1_vdc_device_init(vdc);
  assert(theron_v1_vdc_display_frame_begin(&display,vdc));
  assert(theron_v1_adpcm_schedule_init(&audio,44100));
  assert(theron_v1_host_line_clock_bind(&line,&display,&vce,0,0,scan,NULL));
  assert(theron_v1_host_audio_clock_bind(&clock,&line,&audio));
  TheronV1NativeTiaResult r=THERON_NATIVE_TIA_STEP; unsigned steps=0;
  while(r==THERON_NATIVE_TIA_STEP) {
   assert(++steps<100);
   r=theron_v1_native_loaded_tia_step(&tia,&bus,&cpu,&clock,100000u);
  }
  assert(r==THERON_NATIVE_TIA_DONE && !tia.active && cpu.pc==0xcd75);
  assert(line.master.elapsed_master==(uint64_t)(17+6*8)*ratio);
  assert(cpu.sp==initial.sp && cpu.a==initial.a && cpu.x==initial.x &&
         cpu.y==initial.y && cpu.p==initial.p);
  for(unsigned j=0;j<8;j++) {
   uint8_t v; assert(theron_v1_scene_cold_bus_read(&bus,0x2082+j,&v) && v==expected[j]);
  }
  free(vdc);
 }
 cpu.pc=0xcd75; before=cpu;
 /* The skip path reaches $CD75 with the caller's $69 still mapped.
  * The first $44FB mapper selects $72 before the plane transfer. */
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x68));
 assert(!jr151_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 assert(jr151_step(&bus,&cpu,&cycles) && cpu.pc==0xcd77 && cycles==2);
 cpu=before;
 unsigned transfers=0;
 for(unsigned i=0;i<1000 && cpu.pc!=0xcdc5;i++) {
  if(cpu.pc==0xcd85 || cpu.pc==0xcd98 || cpu.pc==0xcdab || cpu.pc==0xcdbe) {
   unsigned dest=cpu.pc==0xcd85?0x2062:cpu.pc==0xcd98?0x206a:cpu.pc==0xcdab?0x2072:0x207a;
   uint8_t lo,hi;
   assert(theron_v1_scene_cold_bus_read(&bus,cpu.pc+1,&lo));
   assert(theron_v1_scene_cold_bus_read(&bus,cpu.pc+2,&hi));
   uint16_t src=(uint16_t)(lo|((unsigned)hi<<8));
   assert(src==(uint16_t)((cpu.a<<8)|cpu.x));
   uint16_t checked_src,checked_dst;
   assert(jr151_tii_source(&bus,&cpu,&checked_src,&checked_dst));
   assert(checked_src==src && checked_dst==dest);
   TheronV1ColdCpu corrupt=cpu; corrupt.x^=1;
   assert(!jr151_tii_source(&bus,&corrupt,&checked_src,&checked_dst));
   assert(theron_v1_scene_cold_bus_write(&bus,cpu.pc,0x72));
   assert(!jr151_tii_source(&bus,&cpu,&checked_src,&checked_dst));
   assert(theron_v1_scene_cold_bus_write(&bus,cpu.pc,0x73));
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
 /* Captured first-plane operand $A4A4, in the lower half of MPR5. */
 cpu=(TheronV1ColdCpu){.pc=0xcd85,.sp=0xed,.a=0xa4,.x=0xa4,.y=0xf8,.p=0x80};
 assert(theron_v1_scene_cold_bus_write(&bus,0xcd86,0xa4));
 assert(theron_v1_scene_cold_bus_write(&bus,0xcd87,0xa4));
 uint16_t first_src,first_dst;
 assert(jr151_tii_source(&bus,&cpu,&first_src,&first_dst) &&
        first_src==0xa4a4 && first_dst==0x2062);
 before=cpu; before.a=0x9f; before.x=0xff;
 assert(theron_v1_scene_cold_bus_write(&bus,0xcd86,0xff));
 assert(theron_v1_scene_cold_bus_write(&bus,0xcd87,0x9f));
 assert(!jr151_tii_source(&bus,&before,&first_src,&first_dst));
 /* Captured fourth-plane operand $6D56, mapped through MPR3. */
 cpu=(TheronV1ColdCpu){.pc=0xcdbe,.sp=0xed,.a=0x6d,.x=0x56,.y=0xd8};
 assert(theron_v1_scene_cold_bus_write(&bus,0xcdbf,0x56));
 assert(theron_v1_scene_cold_bus_write(&bus,0xcdc0,0x6d));
 uint16_t src,dst;
 assert(jr151_tii_source(&bus,&cpu,&src,&dst) && src==0x6d56 && dst==0x207a);
 before=cpu; before.pc=0xcd85;
 assert(!jr151_tii_source(&bus,&before,&src,&dst));
 before=cpu; before.x^=1; assert(!jr151_tii_source(&bus,&before,&src,&dst));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x78));
 assert(!jr151_tii_source(&bus,&cpu,&src,&dst));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
 uint8_t fourth[8];
 for(unsigned j=0;j<8;j++) {
  assert(theron_v1_scene_cold_bus_read(&bus,src+j,&fourth[j]));
  assert(theron_v1_scene_cold_bus_write(&bus,dst+j,0));
 }
 TheronV1NativeLoadedTia tia={.src=src,.dst=dst,.mode=3,.len=8,
   .ratio=3,.left=51,.cpu=cpu,.active=true};
 memcpy(tia.mpr,bus.mpr,sizeof tia.mpr);
 Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc); assert(vdc);
 TheronV1VdcDisplayClock display={0}; TheronV1HostLineClock line={0};
 TheronV1AdpcmSchedule audio={0}; TheronV1HostAudioClockBridge clock={0}; uint8_t vce=0;
 theron_v1_vdc_device_init(vdc);
 assert(theron_v1_vdc_display_frame_begin(&display,vdc));
 assert(theron_v1_adpcm_schedule_init(&audio,44100));
 assert(theron_v1_host_line_clock_bind(&line,&display,&vce,0,0,scan,NULL));
 assert(theron_v1_host_audio_clock_bind(&clock,&line,&audio));
 TheronV1NativeTiaResult r=THERON_NATIVE_TIA_STEP; unsigned steps=0;
 while(r==THERON_NATIVE_TIA_STEP) {
  assert(++steps<100);
  r=theron_v1_native_loaded_tia_step(&tia,&bus,&cpu,&clock,100000u);
 }
 assert(r==THERON_NATIVE_TIA_DONE && cpu.pc==0xcdc5 && line.master.elapsed_master==65u*3u);
 for(unsigned j=0;j<8;j++) {
  uint8_t v; assert(theron_v1_scene_cold_bus_read(&bus,dst+j,&v) && v==fourth[j]);
 }
 free(vdc);
 /* Observed $CD75 stop has different saved coordinates. */
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x72));
 const uint8_t live_frame[]={0,0x9b,0xcb,0x80,0x2d,0xd2,0xc1,0x70,0x4d,0xa2,
  0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1ee,live_frame,sizeof live_frame);
 cpu=(TheronV1ColdCpu){.pc=0xcd75,.sp=0xed,.p=0x80,.a=0xfb,.x=0xff,.y=0x33};
 before=cpu; ram[0x1f3]^=1;
 assert(!jr151_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f3]^=1;
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x73));
 assert(!jr151_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x72));
 assert(jr151_step(&bus,&cpu,&cycles) && cpu.pc==0xcd77 && cpu.a==1 && cycles==2);
 assert(jr151_step(&bus,&cpu,&cycles) && cpu.pc==0xcd79 && ram[0x9b]==1 && cycles==4);
 /* Source-defined all-skipped plane path reaches the mask owner
  * without a TII completion event. Controlled branch input. */
 ram[0xc2]=0;
 cpu=(TheronV1ColdCpu){.pc=0xcdb2,.sp=0xed,.p=0};
 assert(jr151_step(&bus,&cpu,&cycles) && cpu.pc==0xcdc5 && cycles==8);
 assert(jr152_step(&bus,&cpu,&cycles) && cpu.pc==0xcdc6 && cpu.sp==0xee && cycles==4);
 /* Observed $CB9C return with saved $80/$2D coordinates. */
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 const uint8_t saved[]={0x9b,0xcb,0x80,0x2d,0xd2,0xc1,0x70,0x4d,0xa2,0x27,
  0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1ef,saved,sizeof saved); ram[0x7a4]=2;
 cpu=(TheronV1ColdCpu){.pc=0xcb9c,.sp=0xf0,.p=0x80,.a=0x90,.x=8,.y=0x82};
 before=cpu; ram[0x1f1]^=1;
 assert(!jr237_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f1]^=1;
 assert(jr237_step(&bus,&cpu,&cycles) && cpu.pc==0xcb9f && cpu.a==2 && cycles==5);
 /* Observed coordinate frame can recur through the $CB99 call.
  * The mapper inputs below are controlled test data. */
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 const uint8_t recurring[]={0x9b,0xcb,0x80,0x2d,0xd2,0xc1,0x70,0x4d,0xa2,0x27,
  0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1ef,recurring,sizeof recurring);
 ram[0]=0x68; ram[0x9f]=0x0f;
 cpu=(TheronV1ColdCpu){.pc=0xcc9b,.sp=0xee,.p=0};
 before=cpu; ram[0x1f1]^=1;
 assert(!jr149_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f1]^=1;
 for(unsigned i=0;i<32 && cpu.pc!=0xcca4;i++)
  assert(jr149_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xcca4 && cpu.sp==0xee && bus.mpr[3]==0x77 && bus.mpr[4]==0x78);
 /* Observed $44EE mapper return after the first page change.
  * The following mapper input is the saved accumulator. */
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 const uint8_t mapper_frame[]={0x10,0x10,0x9f,0xcc,0x9b,0xcb,0x80,0x2d,
  0xd2,0xc1,0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1eb,mapper_frame,sizeof mapper_frame);
 cpu=(TheronV1ColdCpu){.pc=0x44ee,.sp=0xea,.p=0,.a=0x78,.x=8,.y=0x82};
 before=cpu; ram[0x1ed]^=1;
 assert(!jr149_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1ed]^=1;
 assert(jr149_step(&bus,&cpu,&cycles) && cpu.pc==0x44ef && cpu.sp==0xeb);
 assert(jr149_step(&bus,&cpu,&cycles) && cpu.pc==0x44f0 && cpu.sp==0xec);
 assert(jr149_step(&bus,&cpu,&cycles) && cpu.pc==0xcca0 && cpu.sp==0xee);
 for(unsigned i=0;i<24 && cpu.pc!=0xcca4;i++) assert(jr149_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xcca4 && cpu.sp==0xee && bus.mpr[3]==0x78 && bus.mpr[4]==0x79);
 /* Observed $CD0E mapper return with MPR4 still $79. */
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x79));
 const uint8_t cd0e_frame[]={0x0f,0x10,0x0e,0xcd,0x9b,0xcb,0x80,0x2d,
  0xd2,0xc1,0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1eb,cd0e_frame,sizeof cd0e_frame);
 cpu=(TheronV1ColdCpu){.pc=0x44ee,.sp=0xea,.p=0,.a=0x77,.x=8,.y=0x9a};
 before=cpu; ram[0x1ed]^=1;
 assert(!jr150_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1ed]^=1;
 assert(jr150_step(&bus,&cpu,&cycles) && cpu.pc==0x44ef);
 assert(jr150_step(&bus,&cpu,&cycles) && cpu.pc==0x44f0);
 assert(jr150_step(&bus,&cpu,&cycles) && cpu.pc==0xcd0f && cpu.sp==0xee);
 for(unsigned i=0;i<24 && cpu.pc!=0xcd13;i++) assert(jr150_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xcd13 && cpu.sp==0xee && bus.mpr[3]==0x77 && bus.mpr[4]==0x78);
 /* Observed $CD6E source operand and mapped bank. */
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 assert(theron_v1_scene_cold_bus_write(&bus,0xcd6f,0x9e));
 assert(theron_v1_scene_cold_bus_write(&bus,0xcd70,0x6d));
 ram[0x1ee]=0; ram[0x1ef]=0x9b; ram[0x1f0]=0xcb;
 ram[0x1f1]=0x80; ram[0x1f2]=0x2d;
 cpu=(TheronV1ColdCpu){.pc=0xcd6e,.sp=0xed,.p=0,.a=0x6d,.x=0x9e,.y=0x48};
 ram[0xbe]=0x5e; ram[0xbf]=0x6d;
 assert(jr150_tii_source(&bus,&cpu));
 before=cpu; before.x^=1; assert(!jr150_tii_source(&bus,&before));
 assert(theron_v1_scene_cold_bus_write(&bus,0xcd6f,0x9f));
 assert(!jr150_tii_source(&bus,&cpu));
 assert(theron_v1_scene_cold_bus_write(&bus,0xcd6f,0x9e));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x70));
 assert(!jr150_tii_source(&bus,&cpu));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 /* Captured repeated $CD6E call: the mapper patches a new low byte.
  * The opcode and register-derived source must agree. */
 cpu.x=0xb3; cpu.y=0x5d;
 assert(theron_v1_scene_cold_bus_write(&bus,0xcd6f,0xb3));
 assert(jr150_tii_source(&bus,&cpu));
 before=cpu; before.a=0x6e; assert(!jr150_tii_source(&bus,&before));
 ram[0x1f1]^=1; assert(!jr150_tii_source(&bus,&cpu)); ram[0x1f1]^=1;
 /* Captured $2F40 row resolves $6C86 + ($0F - 8) = $6C8D. */
 ram[0x1f1]=0x40; ram[0x1f2]=0x2f; ram[0xbe]=0x86; ram[0xbf]=0x6c;
 cpu=(TheronV1ColdCpu){.pc=0xcd6e,.sp=0xed,.p=0,.a=0x6c,.x=0x8d,.y=0x0f};
 assert(theron_v1_scene_cold_bus_write(&bus,0xcd6f,0x8d));
 assert(theron_v1_scene_cold_bus_write(&bus,0xcd70,0x6c));
 assert(jr150_tii_source(&bus,&cpu));
 ram[0xbe]^=1; assert(!jr150_tii_source(&bus,&cpu)); ram[0xbe]^=1;
 /* Execute the observed $CD6E transfer through the timed bus. */
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 cpu=(TheronV1ColdCpu){.pc=0xcd6e,.sp=0xed,.p=0,.a=0x6c,.x=0x8d,.y=0x0f};
 uint8_t expected_live[8];
 for(unsigned j=0;j<8;j++) {
  assert(theron_v1_scene_cold_bus_read(&bus,0x6c8d + j,&expected_live[j]));
  assert(theron_v1_scene_cold_bus_write(&bus,0x2082+j,0));
 }
 TheronV1NativeLoadedTia live={.src=0x6c8d,.dst=0x2082,.mode=3,.len=8,
  .ratio=3,.left=51,.cpu=cpu,.active=true};
 memcpy(live.mpr,bus.mpr,sizeof live.mpr);
 assert(jr150_tii_resume(&bus,&live.cpu,live.src,live.dst,live.len,live.mode));
 assert(!jr150_tii_resume(&bus,&live.cpu,0x6db3,live.dst,live.len,live.mode));
 assert(!jr150_tii_resume(&bus,&live.cpu,live.src,0x2083,live.len,live.mode));
 assert(!jr150_tii_resume(&bus,&live.cpu,live.src,live.dst,7,live.mode));
 assert(!jr150_tii_resume(&bus,&live.cpu,live.src,live.dst,live.len,1));
 ram[0x1f1]^=1;
 assert(!jr150_tii_resume(&bus,&live.cpu,live.src,live.dst,live.len,live.mode));
 ram[0x1f1]^=1;
 vdc=calloc(1,sizeof *vdc); assert(vdc);
 memset(&display,0,sizeof display); memset(&line,0,sizeof line);
 memset(&audio,0,sizeof audio); memset(&clock,0,sizeof clock);
 theron_v1_vdc_device_init(vdc);
 assert(theron_v1_vdc_display_frame_begin(&display,vdc));
 assert(theron_v1_adpcm_schedule_init(&audio,44100));
 assert(theron_v1_host_line_clock_bind(&line,&display,&vce,0,0,scan,NULL));
 assert(theron_v1_host_audio_clock_bind(&clock,&line,&audio));
 TheronV1NativeLoadedTia bad=live; bad.src^=1;
 assert(theron_v1_native_loaded_tia_step(&bad,&bus,&cpu,&clock,100000u)==THERON_NATIVE_TIA_ERROR);
 r=THERON_NATIVE_TIA_STEP; steps=0;
 while(r==THERON_NATIVE_TIA_STEP) {
  assert(++steps<100);
  assert(jr150_tii_resume(&bus,&live.cpu,live.src,live.dst,live.len,live.mode));
  r=theron_v1_native_loaded_tia_step(&live,&bus,&cpu,&clock,100000u);
 }
 assert(r==THERON_NATIVE_TIA_DONE && cpu.pc==0xcd75 && line.master.elapsed_master==65u*3u);
 for(unsigned j=0;j<8;j++) {
  uint8_t v; assert(theron_v1_scene_cold_bus_read(&bus,0x2082+j,&v) && v==expected_live[j]);
 }
 free(vdc);
 /* Captured $CD75 skip path, before the mapper selects the next bank.
  * The saved alternate caller has $2D80 rather than $2BC0. */
 const uint8_t cd75_frame[]={0,0x9b,0xcb,0x80,0x2d,0xd2,0xc1,0x70,0x4d,
  0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1ee,cd75_frame,sizeof cd75_frame);
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 cpu=(TheronV1ColdCpu){.pc=0xcd75,.sp=0xed,.p=0,.a=0x6d,.x=0x9e,.y=0x48};
 before=cpu; ram[0x1f1]^=1;
 assert(!jr151_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f1]^=1;
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x68));
 assert(!jr151_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 assert(jr151_step(&bus,&cpu,&cycles) && cpu.pc==0xcd77 && cpu.a==1 && cycles==2);
 assert(jr151_step(&bus,&cpu,&cycles) && cpu.pc==0xcd79 && ram[0x9b]==1 && cycles==4);
 /* $CC63/$CC68 use an indirect pointer. Only mapped memory is
  * owned here; an I/O pointer must not invoke the hardware callback. */
 unsigned io_calls=0;
 bus.storage.read_other=unexpected_io; bus.storage.other_context=&io_calls;
 ram[0xbe]=0; ram[0xbf]=0;
 cpu=(TheronV1ColdCpu){.pc=0xcc63,.sp=0xeb,.p=0,.y=0};
 before=cpu;
 assert(!jr151_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu) && io_calls==0);
 cpu.pc=0xcc68; before=cpu;
 assert(!jr151_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu) && io_calls==0);
 ram[0xbe]=0x82; ram[0xbf]=0x20; ram[0x82]=0x5a;
 assert(jr151_step(&bus,&cpu,&cycles) && cpu.pc==0xcc6a && cpu.a==0x5a && cycles==7);
 /* $CD6E returns to $CD75 with the captured $2F40 row frame. */
 const uint8_t cd75_live_frame[]={0,0x9b,0xcb,0x40,0x2f,0xd2,0xc1,0x70,0x4d,
  0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1ee,cd75_live_frame,sizeof cd75_live_frame);
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 ram[0xc2]=0x1d;
 cpu=(TheronV1ColdCpu){.pc=0xcd75,.sp=0xed,.p=0,.a=0x6c,.x=0x8d,.y=0x0f};
 before=cpu; ram[0x1f1]^=1;
 assert(!jr151_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f1]^=1;
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x70));
 assert(!jr151_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 assert(jr151_step(&bus,&cpu,&cycles) && cpu.pc==0xcd77 && cycles==2);
 assert(jr151_step(&bus,&cpu,&cycles) && cpu.pc==0xcd79 && cycles==4);
 assert(jr151_step(&bus,&cpu,&cycles) && cpu.pc==0xcd7c && cycles==6);
 assert(jr151_step(&bus,&cpu,&cycles) && cpu.pc==0xcc5f && cpu.sp==0xeb && cycles==7);
 /* Captured $4502: $44FB has selected $72 with the $2F40 frame. */
 const uint8_t mapper_4502_frame[]={0x0a,0x10,0x73,0xcc,0x7e,0xcd,0,0x9b,0xcb,
  0x40,0x2f,0xd2,0xc1,0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1e8,mapper_4502_frame,sizeof mapper_4502_frame);
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x72));
 cpu=(TheronV1ColdCpu){.pc=0x4502,.sp=0xe7,.p=0,.a=0x72,.x=4,.y=0x11};
 before=cpu; ram[0x1f1]^=1;
 assert(!jr151_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f1]^=1;
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x73));
 assert(!jr151_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x72));
 assert(jr151_step(&bus,&cpu,&cycles) && cpu.pc==0x4503 && cpu.a==0x0a && cycles==4);
 assert(jr151_step(&bus,&cpu,&cycles) && cpu.pc==0x4504 && cycles==4);
 assert(jr151_step(&bus,&cpu,&cycles) && cpu.pc==0xcc74 && cpu.sp==0xeb && cycles==7);
 /* Captured $CBF9 mapper call from the alternate $2F40 row frame. */
 const uint8_t cbf9_frame[]={0xd6,0xcb,0x40,0x2f,0xd2,0xc1,0x70,0x4d,
  0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1ef,cbf9_frame,sizeof cbf9_frame);
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 cpu=(TheronV1ColdCpu){.pc=0xcbf9,.sp=0xee,.p=1,.a=4,.x=1,.y=0};
 before=cpu; ram[0x1f1]^=1;
 assert(!jblookup_plane_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f1]^=1;
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x68));
 assert(!jblookup_plane_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 assert(jblookup_plane_step(&bus,&cpu,&cycles) && cpu.pc==0xcbfa && cpu.x==4 && cycles==2);
 assert(jblookup_plane_step(&bus,&cpu,&cycles) && cpu.pc==0xcbfc && cycles==2);
 /* Captured $CBF9 mapper call with the $3100 row pointer. */
 const uint8_t cbf9_3100[]={0xd6,0xcb,0x00,0x31,0xd2,0xc1,0x70,0x4d,
  0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1ef,cbf9_3100,sizeof cbf9_3100);
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 cpu=(TheronV1ColdCpu){.pc=0xcbf9,.sp=0xee,.p=1,.a=4,.x=1,.y=8};
 before=cpu; ram[0x1f2]^=1;
 assert(!jblookup_plane_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f2]^=1;
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x68));
 assert(!jblookup_plane_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 assert(jblookup_plane_step(&bus,&cpu,&cycles) && cpu.pc==0xcbfa && cpu.x==4 && cycles==2);
 assert(jblookup_plane_step(&bus,&cpu,&cycles) && cpu.pc==0xcbfc && cycles==2);
 /* Captured $3100 callback frame. Control the indirect pointer to
  * exercise the source-defined non-$C0 descriptor read from JP data. */
 const uint8_t callback_3100[]={0x9b,0xcb,0x00,0x31,0xd2,0xc1,0x70,0x4d,
  0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1ef,callback_3100,sizeof callback_3100);
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 ram[0xa0]=0x86; ram[0xa1]=0x6c;
 uint8_t descriptor; assert(theron_v1_scene_cold_bus_read(&bus,0x6c86,&descriptor));
 cpu=(TheronV1ColdCpu){.pc=0xccac,.sp=0xee,.p=0,.y=0};
 before=cpu; ram[0x1f2]^=1;
 assert(!jr149_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f2]^=1;
 assert(jr149_step(&bus,&cpu,&cycles) && cpu.pc==0xccae && cpu.a==descriptor && cycles==7);
 /* An unowned hardware mapping must not call a read callback. */
 unsigned ccac_io_calls=0; bus.storage.read_other=unexpected_io;
 bus.storage.other_context=&ccac_io_calls;
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0xff));
 cpu=before;
 assert(!jr149_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu) && ccac_io_calls==0);
 /* Source-defined $CC90 zero descriptor callback, with the $3100
  * row frame. The pointed-to bytes are read from the JP track. */
 const uint8_t zero_frame[]={0x9b,0xcb,0x00,0x31,0xd2,0xc1,0x70,0x4d,
  0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1ef,zero_frame,sizeof zero_frame);
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 ram[0]=0x68; ram[0xbe]=0x86; ram[0xbf]=0x6c;
 ram[0xc0]=0x5a; ram[0xc1]=0x0f; ram[0xc2]=0x1d;
 cpu=(TheronV1ColdCpu){.pc=0xcc90,.sp=0xee,.p=2,.y=1};
 before=cpu; ram[0x1f2]^=1;
 assert(!jr149_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f2]^=1;
 for(unsigned i=0;i<4;i++) assert(jr149_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xcbf9 && cpu.sp==0xec && ram[0x20]==2);
 before=cpu; ram[0x1ed]^=1;
 assert(!jblookup_plane_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1ed]^=1;
 unsigned callback_steps=0;
 while(cpu.pc!=0xcc98u) {
  assert(++callback_steps<5000);
  assert(jblookup_plane_step(&bus,&cpu,&cycles));
 }
 assert(cpu.sp==0xee && jr149_step(&bus,&cpu,&cycles) && cpu.pc==0xc721);
 /* Exercise the intermediate $78/$78 mapping between the two
  * mapper calls and the final $78/$79 return. */
 memcpy(ram+0x1ef,zero_frame,sizeof zero_frame);
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x78));
 ram[0xc1]=0x10;
 cpu=(TheronV1ColdCpu){.pc=0xcc90,.sp=0xee,.p=2,.y=1};
 for(unsigned i=0;i<4;i++) assert(jr149_step(&bus,&cpu,&cycles));
 callback_steps=0;
 while(cpu.pc!=0xcc98u) {
  assert(++callback_steps<5000);
  assert(jblookup_plane_step(&bus,&cpu,&cycles));
 }
 assert(bus.mpr[3]==0x78 && bus.mpr[4]==0x79);
 assert(jr149_step(&bus,&cpu,&cycles) && cpu.pc==0xc721);
 assert(theron_v1_native_scene_tile_cursor_step(&cursor,&bus,&cpu,&cycles)==THERON_NATIVE_TILE_CURSOR_STEP);
 assert(cpu.pc==0xc723 && cpu.a==2);
 /* The cursor's RTS restores the saved $CB9B caller, whose
  * continuation owns $CB9C rather than the normal $C525 return. */
 unsigned cursor_steps=0;
 while(cpu.pc!=0xcb9cu) {
  assert(++cursor_steps<1000);
  assert(theron_v1_native_scene_tile_cursor_step(&cursor,&bus,&cpu,&cycles)==THERON_NATIVE_TILE_CURSOR_STEP);
 }
 assert(cpu.sp==0xf0 && jr237_frame(&bus,&cpu));
 before=cpu; ram[0x1f2]^=1;
 assert(!jr237_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f2]^=1;
 assert(theron_v1_scene_cold_bus_write(&bus,0x27a4,0));
 ram[0xc4]=2;
 assert(jr237_step(&bus,&cpu,&cycles) && cpu.pc==0xcb9f && cycles==5);
 for(unsigned i=0;i<8 && cpu.pc!=0xcc9b;i++) assert(jr237_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xcc9b && cpu.sp==0xee && ram[0xc4]==1);
 assert(jr149_step(&bus,&cpu,&cycles) && cpu.pc==0xcc9d);

 /* Observed strict JP $CB9C return with the $32C0 row pointer. */
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 const uint8_t row32c0[]={0x9b,0xcb,0xc0,0x32,0xd2,0xc1,0x70,0x4d,
  0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1ef,row32c0,sizeof row32c0);
 cpu=(TheronV1ColdCpu){.pc=0xcb9c,.sp=0xf0,.p=0x80,.a=0xd0,.x=8,.y=0};
 before=cpu; ram[0x1f2]^=1;
 assert(!jr237_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f2]^=1;
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x76));
 assert(!jr237_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
 uint8_t prior=ram[0x7a4];
 assert(jr237_step(&bus,&cpu,&cycles) && cpu.pc==0xcb9f && cpu.a==prior && cycles==5);
 /* Strict $CBF9 callback on the $32C0 row. */
 const uint8_t cbf9_32c0_frame[]={0xd6,0xcb,0xc0,0x32,0xd2,0xc1,0x70,0x4d,
  0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1ef,cbf9_32c0_frame,sizeof cbf9_32c0_frame);
 cpu=(TheronV1ColdCpu){.pc=0xcbf9,.sp=0xee,.p=1,.a=4,.x=1,.y=0};
 before=cpu; ram[0x1f2]^=1;
 assert(!jblookup_plane_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f2]^=1;
 assert(jblookup_plane_step(&bus,&cpu,&cycles) && cpu.pc==0xcbfa && cpu.x==4 && cycles==2);
 /* The observed $3480 row retains the same saved accumulator after TII. */
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 const uint8_t row3480[]={0,0x9b,0xcb,0x80,0x34,0xd2,0xc1,0x70,0x4d,
  0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1ee,row3480,sizeof row3480);
 cpu=(TheronV1ColdCpu){.pc=0xcd75,.sp=0xed,.p=0};
 before=cpu; ram[0x1f2]^=1;
 assert(!jr151_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f2]^=1;
 assert(jr151_step(&bus,&cpu,&cycles) && cpu.pc==0xcd77 && cpu.a==1);
 /* The $3480 row follows the same return and lookup with a distinct pointer. */
 const uint8_t row3480_return[]={0x9b,0xcb,0x80,0x34,0xd2,0xc1,0x70,0x4d,
  0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1ef,row3480_return,sizeof row3480_return);
 cpu=(TheronV1ColdCpu){.pc=0xcb9c,.sp=0xf0,.p=0x80};
 before=cpu; ram[0x1f2]^=1;
 assert(!jr237_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f2]^=1;
 assert(jr237_step(&bus,&cpu,&cycles) && cpu.pc==0xcb9f && cycles==5);
 const uint8_t lookup3480[]={0xd6,0xcb,0x80,0x34,0xd2,0xc1,0x70,0x4d,
  0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1ef,lookup3480,sizeof lookup3480);
 cpu=(TheronV1ColdCpu){.pc=0xcbf9,.sp=0xee,.p=1,.a=4,.x=1};
 before=cpu; ram[0x1f2]^=1;
 assert(!jblookup_plane_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f2]^=1;
 assert(jblookup_plane_step(&bus,&cpu,&cycles) && cpu.pc==0xcbfa && cpu.x==4);
 /* The next observed $3B80 row enters the plane loop after $CD66. */
 const uint8_t row3b80[]={0,0x9b,0xcb,0x80,0x3b,0xd2,0xc1,0x70,0x4d,
  0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1ee,row3b80,sizeof row3b80);
 cpu=(TheronV1ColdCpu){.pc=0xcd75,.sp=0xed,.p=0};
 before=cpu; ram[0x1f2]^=1;
 assert(!jr151_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f2]^=1;
 assert(jr151_step(&bus,&cpu,&cycles) && cpu.pc==0xcd77 && cpu.a==1);
 /* The observed $3B80 row returns to $CB9C and then $CC9B. */
 const uint8_t return3b80[]={0x9b,0xcb,0x80,0x3b,0xd2,0xc1,0x70,0x4d,
  0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1ef,return3b80,sizeof return3b80);
 cpu=(TheronV1ColdCpu){.pc=0xcb9c,.sp=0xf0,.p=0x80,.a=0x90,.x=8,.y=0x82};
 before=cpu; ram[0x1f2]^=1;
 assert(!jr237_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f2]^=1;
 assert(jr237_step(&bus,&cpu,&cycles) && cpu.pc==0xcb9f && cycles==5);
 cpu=(TheronV1ColdCpu){.pc=0xcc9b,.sp=0xee,.p=0};
 assert(jr149_step(&bus,&cpu,&cycles) && cpu.pc==0xcc9d && cycles==4);
 puts("PASS: qualified JP second row plane transfers");
 return 0;
}
