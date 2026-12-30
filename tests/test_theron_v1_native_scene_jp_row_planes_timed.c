#include "theron_v1_native_scene_jp_row_planes_timed.h"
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
 assert(ram[0x9e]==0xc4 && ram[0x15]==0x6d && bus.mpr[3]==0x77 && bus.mpr[4]==0x78);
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
 puts("PASS: qualified JP second row plane transfers");
 return 0;
}
