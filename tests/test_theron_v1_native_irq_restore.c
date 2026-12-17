#include "theron_v1_native_pad_irq.h"
#include "theron_v1_scene_cold_bank87.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { unsigned samples,events; bool fail; } Probe;
static bool scan(void *ctx,TheronV1HostScanEvent event,unsigned line,int flags)
{ (void)event; (void)line; (void)flags; ++((Probe *)ctx)->events; return true; }
static bool sample(void *ctx,uint8_t p,TheronV1CpuIrqSample *out)
{
    Probe *q=ctx; ++q->samples;
    *out=(TheronV1CpuIrqSample){.previous_p=p}; return !q->fail;
}
static void check(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb"); assert(f); assert(!fseek(f,0,SEEK_END));
    long n=ftell(f); assert(n>0); rewind(f);
    uint8_t *track=malloc((size_t)n); assert(track);
    assert(fread(track,1,(size_t)n,f)==(size_t)n); fclose(f);
    TheronV1NativeIrqRestoreSource restore;
    assert(theron_v1_native_irq_restore_source_read(track,(size_t)n,md5,&restore));
    assert(!theron_v1_native_irq_restore_source_read(track,(size_t)n,"invalid",&restore));
    assert(theron_v1_native_irq_restore_source_read(track,(size_t)n,md5,&restore));
    TheronV1HostPadSource source;
    TheronV1HostIrqTailSource tail;
    assert(theron_v1_host_irq_tail_source_read(track,(size_t)n,md5,&tail));
    TheronV1SceneColdBanks68To6B *banks=malloc(sizeof *banks); assert(banks);
    assert(theron_v1_host_pad_source_read(track,(size_t)n,md5,&source));
    assert(theron_v1_scene_cold_banks68_6b_read(track,(size_t)n,md5,banks)); free(track);
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc);
    TheronV1NativeColdRuntime *r=calloc(1,sizeof *r); assert(r && ram && cd && vdc);
    memcpy(cd,banks->bytes,sizeof banks->bytes); free(banks);
    TheronV1ScenePhysicalPad pad;
    theron_v1_scene_physical_pad_bind(&pad,0x11,NULL,NULL,NULL);
    TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,sizeof backup,NULL,0,
        theron_v1_scene_physical_pad_read,theron_v1_scene_physical_pad_write,&pad};
    uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x6b,0x80,0};
    assert(theron_v1_scene_cold_bus_bind(&r->host.bus,&storage,mpr,false));
    r->host.bound=true;
    theron_v1_vdc_device_init(vdc);
    TheronV1VdcDisplayClock display={0}; assert(theron_v1_vdc_display_frame_begin(&display,vdc));
    TheronV1VcePalettePorts vce={0}; theron_v1_vce_palette_init(&vce);
    uint8_t control=0; Probe probe={0}; TheronV1AdpcmSchedule audio={0};
    assert(theron_v1_adpcm_schedule_init(&audio,44100));
    assert(theron_v1_scene_physical_video_io_bind(&r->video,&r->host.bus,&display,&vce,&control,
        theron_v1_scene_physical_pad_read,theron_v1_scene_physical_pad_write,&pad));
    r->host.bus.storage.read_other=theron_v1_scene_physical_video_io_read;
    r->host.bus.storage.write_other=theron_v1_scene_physical_video_io_write;
    r->host.bus.storage.other_context=&r->video;
    assert(theron_v1_host_line_clock_bind(&r->line,&display,&control,1000,0,scan,&probe));
    assert(theron_v1_host_audio_clock_bind(&r->audio,&r->line,&audio)); r->bound=true;


    uint16_t pc_restore=restore.jp?0x434f:0x4352;
    r->host.cpu=(TheronV1ColdCpu){pc_restore,0x33,0x44,0x55,4,0xf0};
    uint8_t stack[]={0x82,0x71,0x80,0x00,0x42,0x01,0x34,0x12};
    memcpy(ram+0x1f1,stack,sizeof stack);
    TheronV1CpuIrqSample irq={0};
    assert(theron_v1_native_irq_restore_run(r,&restore,THERON_CPU_CLOCK_LOW,0,sample,&probe,&irq)==THERON_NATIVE_RESTORE_BLOCKED);
    assert(!probe.samples && r->host.cpu.pc==pc_restore && !r->line.master.elapsed_master);
    assert(theron_v1_native_irq_restore_run(r,&restore,THERON_CPU_CLOCK_HIGH,0,sample,&probe,&irq)==THERON_NATIVE_RESTORE_RETURN);
    assert(r->host.cpu.pc==0x1234 && r->host.cpu.sp==0xf8);
    assert(r->host.cpu.x==0x80 && r->host.cpu.y==0 && r->host.cpu.a==0x42 && r->host.cpu.p==1);
    assert(r->host.bus.mpr[6]==0x82 && r->host.bus.mpr[3]==0x71);
    assert(r->line.master.elapsed_master==37u*3u && probe.samples==8 && irq.previous_p==1);
    r->host.cpu=(TheronV1ColdCpu){pc_restore,0,0,0,4,0xf0};
    uint64_t ticks=r->line.master.elapsed_master;
    r->host.bus.mpr[2]=0x70;
    assert(theron_v1_native_irq_restore_run(r,&restore,THERON_CPU_CLOCK_HIGH,0,sample,&probe,&irq)==THERON_NATIVE_RESTORE_INVALID);
    assert(r->line.master.elapsed_master==ticks && r->host.cpu.pc==pc_restore);
    r->host.bus.mpr[2]=0x68;
    probe.fail=true;
    assert(theron_v1_native_irq_restore_run(r,&restore,THERON_CPU_CLOCK_HIGH,0,sample,&probe,&irq)==THERON_NATIVE_RESTORE_FAILED);
    assert(r->line.faulted && r->audio.faulted);
    free(r); free(vdc); free(cd); free(ram);
}
int main(void)
{
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),getenv("FIRESTAFF_THERON_TRACK02_JP_ISO"),
        getenv("FIRESTAFF_THERON_TRACK02_RAW"),getenv("FIRESTAFF_THERON_TRACK02_US_ISO")};
    const char *ids[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_JP_ISO,
        THERON_TRACK02_MD5_US_BIN,THERON_TRACK02_MD5_US_ISO};
    unsigned n=0; for (unsigned i=0;i<4;i++) if (paths[i]) { check(paths[i],ids[i]); ++n; }
    if (!n) return 77;
    puts("PASS: native IRQ stack and bank restoration"); return 0;
}
