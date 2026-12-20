#include "theron_v1_syscard_bm_empty_body.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t mainram[8192],cd[262144],bram[2048];
static bool rd_io(void *p,uint32_t a,uint8_t *v) { (void)p;(void)a;*v=0;return true; }
static bool wr_io(void *p,uint32_t a,uint8_t v) { (void)p;(void)a;(void)v;return true; }
static bool speed(void *p,bool high) { (void)p;(void)high;return true; }
static bool scan(void *p,TheronV1HostScanEvent e,unsigned line,int event)
{ (void)p;(void)e;(void)line;(void)event;return true; }
int main(void)
{
 const char *path=getenv("FIRESTAFF_THERON_BRAM_US");
 const char *track=getenv("FIRESTAFF_THERON_STARTUP_TRACK_US");
 if (!path || !track) return 77;
 FILE *f=fopen(path,"rb"); assert(f && fread(bram,1,2048,f)==2048 && fgetc(f)==EOF); fclose(f);
 uint32_t hash=2166136261u;for(unsigned i=0;i<2048;i++) hash=(hash^bram[i])*16777619u;
 assert(hash==0xbc90dd08u);
 assert(!memcmp(bram,"HUBM",4) && !memcmp(bram+22,"DMS-SG.001",10));
 unsigned end=bram[6]|((unsigned)bram[7]<<8);
 TheronV1SceneColdBusStorage st={.main_ram=mainram,.main_size=sizeof mainram,
 .cd_ram=cd,.cd_size=sizeof cd,.backup_ram=bram,.backup_size=sizeof bram,
 .read_other=rd_io,.write_other=wr_io};
 uint8_t mpr[]={0xff,0xf8,0x80,0x81,0xf7,0x83,0x84,0};
 TheronV1SceneColdHost h={.cpu={.pc=0xe057,.sp=0xfd},.bound=true,.waiting=true,
 .external_target=0xe057,.external_resume=0x42e3,.external_sp=0xff};
 /* Read the authenticated stage-two page from the original Track 02. */
 f=fopen(track,"rb"); assert(f && !fseek(f,0x1d1800,SEEK_SET));
 assert(fread(cd+24u*8192u,1,8192,f)==8192); fclose(f);
 uint32_t page_hash=2166136261u;
 for(unsigned i=0;i<8192;i++) page_hash=(page_hash^cd[24u*8192u+i])*16777619u;
 assert(page_hash==0xb0358083u);
 assert(theron_v1_scene_cold_bus_bind(&h.bus,&st,mpr,false));
 mainram[0x1fe]=0xe2;mainram[0x1ff]=0x42;mainram[0xf8]=0xff;
 TheronV1BmPrefix prefix={0};
 assert(theron_v1_syscard_bm_startup_prefix_begin(&prefix,&h,THERON_CPU_CLOCK_HIGH));
 mainram[0xf8]=1;prefix=(TheronV1BmPrefix){0};
 assert(!theron_v1_syscard_bm_startup_prefix_begin(&prefix,&h,THERON_CPU_CLOCK_HIGH));
 mainram[0xf8]=0xff;bram[18]^=1;
 assert(!theron_v1_syscard_bm_startup_prefix_begin(&prefix,&h,THERON_CPU_CLOCK_HIGH));
 bram[18]^=1;
 /* The actual startup list caller passes the index in $5179. */
 h.external_resume=0x4343;mainram[0x1fe]=0x42;mainram[0x1ff]=0x43;
 mainram[0xf8]=1;
 assert(theron_v1_scene_cold_bus_write(&h.bus,0x5179,1));
 prefix=(TheronV1BmPrefix){0};
 assert(theron_v1_syscard_bm_startup_prefix_begin(&prefix,&h,THERON_CPU_CLOCK_HIGH));
 assert(theron_v1_scene_cold_bus_write(&h.bus,0x4340,0));
 prefix=(TheronV1BmPrefix){0};
 assert(!theron_v1_syscard_bm_startup_prefix_begin(&prefix,&h,THERON_CPU_CLOCK_HIGH));
 assert(theron_v1_scene_cold_bus_write(&h.bus,0x4340,0x20));
 assert(theron_v1_scene_cold_bus_set_backup(&h.bus,true));
 mainram[0xf8]=0;mainram[0xf0]=0x10;mainram[0xf1]=0x80;mainram[0x2b3]=0xff;
 h.cpu=(TheronV1ColdCpu){.pc=0xfa86,.sp=0xfd,.y=1,.p=4};
 TheronV1BmEmptyBody body={.host=&h,.pc=0xfa86,.speed=THERON_CPU_CLOCK_HIGH,.bound=true};
 Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc);assert(vdc);theron_v1_vdc_device_init(vdc);
 TheronV1VdcDisplayClock video={0};TheronV1HostLineClock line={0};
 TheronV1AdpcmSchedule audio={0};TheronV1HostAudioClockBridge bridge={0};uint8_t control=0;
 assert(theron_v1_vdc_display_frame_begin(&video,vdc));
 assert(theron_v1_host_line_clock_bind(&line,&video,&control,0,0,scan,NULL));
 assert(theron_v1_adpcm_schedule_init(&audio,44100));
 assert(theron_v1_host_audio_clock_bind(&bridge,&line,&audio));
 unsigned steps=0;
 while(h.cpu.pc!=0xfadd && steps++<2000) {
  TheronV1BmBodyResult r=theron_v1_syscard_bm_empty_body_step(&body,&bridge,speed,NULL,200);
  assert(r==THERON_BM_BODY_STEP || r==THERON_BM_BODY_FRAME);
  if(r==THERON_BM_BODY_FRAME) assert(theron_v1_host_audio_clock_next_frame(&bridge));
 }
 assert(h.cpu.pc==0xfadd && h.cpu.sp==0xfd && mainram[0xf8]==1 &&
        mainram[0x2b3]==0xfe && (mainram[0xf0]|((unsigned)mainram[0xf1]<<8))==end);
 /* A one-based selection copies the original record name and its payload
  * size to the caller's mapped buffer. Preserve the real JSR/PHA frames. */
 memset(mainram,0,sizeof mainram);
 mainram[0xf0]=0x10;mainram[0xf1]=0x80;mainram[0x2b3]=1;
 mainram[0xfa]=0;mainram[0xfb]=0x40;
 memcpy(mainram+0x2b5,mpr,8);
 h.cpu=(TheronV1ColdCpu){.pc=0xfa86,.sp=0xfd,.y=1,.p=4};
 body=(TheronV1BmEmptyBody){.host=&h,.pc=0xfa86,.speed=THERON_CPU_CLOCK_HIGH,.bound=true};
 steps=0;
 while(h.cpu.pc!=0xfc7f && steps++<2000) {
  TheronV1BmBodyResult r=theron_v1_syscard_bm_empty_body_step(&body,&bridge,speed,NULL,200);
  assert(r==THERON_BM_BODY_STEP || r==THERON_BM_BODY_FRAME);
  if(r==THERON_BM_BODY_FRAME) assert(theron_v1_host_audio_clock_next_frame(&bridge));
 }
 unsigned size=bram[16]|((unsigned)bram[17]<<8);
 const uint8_t *dst=cd+24u*8192u;
 assert(h.cpu.pc==0xfc7f && h.cpu.sp==0xfd && h.cpu.a==0);
 assert(!memcmp(dst+1,bram+21,11));
 assert((dst[12]|((unsigned)dst[13]<<8))==size-16u);
 assert(h.bus.mpr[5]==0x80 && h.bus.mpr[6]==0x81);
 free(vdc); puts("Populated startup directory: source-timed scan and selection passed");return 0;
}
