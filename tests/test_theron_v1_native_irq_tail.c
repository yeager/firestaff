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
    uint16_t pc=source.jp?0x44b0:0x44b6,ret=source.jp?0x4348:0x434b;
    r->host.cpu=(TheronV1ColdCpu){pc,0,0x12,0x34,4,0xf0};
    ram[0x1f1]=(uint8_t)ret; ram[0x1f2]=(uint8_t)(ret>>8);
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
    TheronV1HostPadResult result={0};
    assert(theron_v1_native_pad_irq_run(r,&source,&pad,THERON_CPU_CLOCK_LOW,0,sample,&probe,&result)==THERON_NATIVE_PAD_BLOCKED);
    assert(!probe.samples && r->host.cpu.pc==pc && !r->line.master.elapsed_master);
    assert(theron_v1_native_pad_irq_run(r,&source,&pad,THERON_CPU_CLOCK_HIGH,0,sample,&probe,&result)==THERON_NATIVE_PAD_RETURN);
    assert(result.latched==0x11 && result.first==0x3e && result.second==0x3e);
    assert(r->host.cpu.pc==(uint16_t)(ret+1) && r->host.cpu.sp==0xf2 && ram[0x8b8]==0x11);
    assert(r->line.master.elapsed_master==92u*3u && probe.samples>0 && pad.select==0);
    r->host.cpu=(TheronV1ColdCpu){pc,0,0,0,4,0xf0}; pad.held=0x0f;
    assert(theron_v1_native_pad_irq_run(r,&source,&pad,THERON_CPU_CLOCK_LOW,1,sample,&probe,&result)==THERON_NATIVE_PAD_RESET);
    assert(r->host.cpu.pc==0xe000 && result.latched==0x0f);
    for (unsigned gate=0;gate<2;++gate) {
        uint16_t tail_pc=tail.jp?0x4349:0x434c;
        r->host.cpu=(TheronV1ColdCpu){tail_pc,0x33,0x44,0x55,4,0xf0};
        ram[0x8b7]=0xff; ram[0x922]=gate?0x80:0; ram[0x927]=0xff;
        TheronV1SceneClock clock={.timer_28b7=0xff}; clock.irq.stage=2;
        TheronV1SceneSpriteIrq sprites={.gate_2922=ram[0x922],.partial_2927=0xff};
        uint64_t ticks=r->line.master.elapsed_master,used=0;
        uint64_t move=(1300u+1365u-r->line.master.phase)%1365u;
        assert(theron_v1_host_audio_clock_advance(&r->audio,move,1,&used)==THERON_V1_CLOCK_BRIDGE_ADVANCED);
        ticks=r->line.master.elapsed_master;
        assert(theron_v1_native_irq_tail_run(r,&tail,&clock,&sprites,THERON_CPU_CLOCK_LOW,0,sample,&probe)==THERON_NATIVE_TAIL_BLOCKED);
        assert(clock.irq.stage==2 && ram[0x8b7]==0xff && r->host.cpu.pc==tail_pc);
        TheronV1NativeTailResult route=theron_v1_native_irq_tail_run(r,&tail,&clock,&sprites,
            THERON_CPU_CLOCK_LOW,2,sample,&probe);
        assert(route==(gate?THERON_NATIVE_TAIL_GATE_RETURN:THERON_NATIVE_TAIL_JOYPAD_CONTINUE));
        assert(r->line.master.elapsed_master==ticks+(gate?35u:23u)*12u);
        assert(clock.irq.stage==0 && clock.timer_28b7==0 && ram[0x8b7]==0);
        assert(r->host.cpu.pc==(gate?tail_pc+6u:(tail.jp?0x470au:0x4710u)));
        assert(r->host.cpu.sp==(gate?0xf0:0xee));
        if (gate) assert(ram[0x927]==0 && sprites.partial_2927==0);
    }
    r->host.cpu=(TheronV1ColdCpu){pc,0,0,0,4,0xf0}; probe.fail=true;
    assert(theron_v1_native_pad_irq_run(r,&source,&pad,THERON_CPU_CLOCK_HIGH,2,sample,&probe,&result)==THERON_NATIVE_PAD_FAILED);
    assert(r->host.cpu.pc==pc && r->line.faulted && r->audio.faulted);
    assert(theron_v1_native_pad_irq_run(r,&source,&pad,THERON_CPU_CLOCK_HIGH,2,sample,&probe,&result)==THERON_NATIVE_PAD_FAILED);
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
    puts("PASS: native physical pad IRQ and tail fragments"); return 0;
}
