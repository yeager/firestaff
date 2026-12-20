#include "theron_v1_startup_jp_bios_tai.h"
#include "theron_v1_track02.h"
#include "theron_v1_dungeon_handoff.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CK(q) do {if(!(q)) {fprintf(stderr,"line %d: %s\n",__LINE__,#q);return 1;}}while(0)
static void word(uint8_t *r,unsigned p,unsigned v)
{r[p&8191]=v; r[(p+1)&8191]=v>>8;}
static bool scan(void *ctx,TheronV1HostScanEvent event,unsigned line,int flags)
{(void)ctx;(void)event;(void)line;(void)flags;return true;}
int main(void)
{
 const char *path=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
 if(!path) return 77;
 FILE *f=fopen(path,"rb");CK(f && !fseek(f,0,SEEK_END));long n=ftell(f);
 CK(n>0 && !fseek(f,0,SEEK_SET));uint8_t *raw=malloc(n),*cd=calloc(1,262144);
 CK(raw && cd && fread(raw,1,n,f)==(size_t)n);fclose(f);
 CK(theron_v1_track02_raw_bytes_match_md5(raw,n,THERON_TRACK02_MD5_JP_BIN));
 for(unsigned i=0;i<262144;i++){size_t u=0x81800u+i,q=u/2048*2352+16+u%2048;
  CK(q<(size_t)n);cd[i]=raw[q];}
 free(raw);
 uint8_t ram[8192]={0},backup[2048]={0};
 uint8_t mpr[]={0xff,0xf8,0x68,0x6b,0x74,0x71,0x6b,0};
 TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdMappedBus bus={0};
 CK(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 const uint8_t frame[]={0x77,0x45,0x10,0xc8,0x77,0x45,0x21,0x46,0x6a,0x0b,0xce,
  0x77,0x45,0xa9,0xcc,0x77,0x45,0x21,0x46,0x69,4,0x42,0x3f,0x40};
 const uint8_t outer[]={0x77,0x45,0x19,0xc8,0x77,0x45,0x21,0x46,0x6a,0x0b,0xce,
  0x77,0x45,0xa9,0xcc,0x77,0x45,0x21,0x46,0x69,4,0x42,0x3f,0x40};
 for(unsigned mode=0;mode<2;mode++) for(unsigned speed=0;speed<2;speed++) {
  unsigned sp=mode?0xdd:0xdf,ratio=speed?12:3;
  memset(ram,0,sizeof ram);memcpy(ram+0x1e8,mode?outer:frame,sizeof frame);
  if(mode) ram[0x1e6]=6;
  word(ram,0x100u+sp+1,0x5e54);ram[0x1e4-(mode?2:0)]=0x69;
  ram[0x1e5-(mode?2:0)]=0x70;word(ram,0x100u+sp-2,0xa4aa);
  ram[0x100u+sp]=0x53;word(ram,1,(mode?0xc847:0xc76d));word(ram,3,0x5e3d);
  TheronV1ColdCpu cpu={.pc=0xa190,.sp=sp-3,.a=0x2f,.x=0x82,.y=8,.p=0x47};
  TheronV1ColdCpu initial=cpu;
  TheronV1NativeLoadedTia tia={0};
  CK(!gr_jp_bios_tai_begin(&tia,&bus,&cpu,sp,4));
  ram[0x100u+sp-2]^=1;CK(!gr_jp_bios_tai_begin(&tia,&bus,&cpu,sp,ratio));
  ram[0x100u+sp-2]^=1;
  cd[9*8192+(0xa190&8191)]^=1;CK(!gr_jp_bios_tai_begin(&tia,&bus,&cpu,sp,ratio));
  cd[9*8192+(0xa190&8191)]^=1;
  CK(gr_jp_bios_tai_begin(&tia,&bus,&cpu,sp,ratio));
  Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc);CK(vdc);
  TheronV1VdcDisplayClock display={0};TheronV1HostLineClock line={0};
  TheronV1AdpcmSchedule audio={0};TheronV1HostAudioClockBridge clock={0};uint8_t vce=0;
  theron_v1_vdc_device_init(vdc);CK(theron_v1_vdc_display_frame_begin(&display,vdc));
  CK(theron_v1_adpcm_schedule_init(&audio,44100));
  CK(theron_v1_host_line_clock_bind(&line,&display,&vce,0,0,scan,NULL));
  CK(theron_v1_host_audio_clock_bind(&clock,&line,&audio));
  TheronV1NativeTiaResult r=THERON_NATIVE_TIA_STEP;unsigned steps=0;
  while(r==THERON_NATIVE_TIA_STEP){CK(++steps<200);r=theron_v1_native_loaded_tia_step(
   &tia,&bus,&cpu,&clock,100000u);}
  CK(r==THERON_NATIVE_TIA_DONE && !tia.active && cpu.pc==0xa197);
  CK(line.master.elapsed_master==(uint64_t)(17+6*32)*ratio);
  CK(cpu.sp==initial.sp && cpu.a==initial.a && cpu.x==initial.x &&
     cpu.y==initial.y && cpu.p==initial.p);
  for(unsigned i=0;i<32;i++) CK(ram[0xf54+i]==cd[0x11d+(i&1)]);
  CK(ram[0x100u+initial.sp]==initial.y &&
     ram[0x100u+(uint8_t)(initial.sp-1)]==initial.a &&
     ram[0x100u+(uint8_t)(initial.sp-2)]==initial.x);
  unsigned cycles;CK(gr_jp_bios_call_step(&bus,&cpu,&cycles,sp));
  CK(cycles==7 && cpu.pc==0xe060 && cpu.sp==(uint8_t)(initial.sp-2));
  CK(ram[0x100u+initial.sp]==0xa1 && ram[0x100u+(uint8_t)(initial.sp-1)]==0x99);
  free(vdc);
 }
 free(cd);return 0;
}
