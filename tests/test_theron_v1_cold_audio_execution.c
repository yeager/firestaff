#include "theron_v1_cold_audio_execution.h"
#include "theron_v1_scene_cold_bank87.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    TheronV1ColdAudioExecution *bridge;
    bool fail, reenter;
    unsigned events;
} Probe;

static bool event(void *context,TheronV1HostScanEvent event,unsigned line,int flags)
{
    Probe *p=context;
    (void)event; (void)line; (void)flags;
    ++p->events;
    if (p->reenter) {
        assert(theron_v1_cold_audio_execution_step(p->bridge,THERON_CPU_CLOCK_HIGH,1)==
            THERON_COLD_AUDIO_BLOCKED);
        assert(theron_v1_cold_audio_execution_drain(p->bridge,1)==THERON_COLD_AUDIO_BLOCKED);
        p->reenter=false;
    }
    return !p->fail;
}

static void check(const TheronV1SceneColdBootstrap *bootstrap,bool jp)
{
    uint8_t *cd=calloc(1,THERON_COLD_BUS_CD_BYTES);
    uint8_t *main=calloc(1,THERON_COLD_BUS_MAIN_BYTES);
    uint8_t *rom=calloc(1,THERON_COLD_BUS_ROM_BYTES);
    Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc);
    assert(cd && main && rom && vdc);
    uint8_t backup[THERON_COLD_BUS_BACKUP_BYTES]={0};
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x82,0x83,0x84,0};
    TheronV1SceneColdBusStorage storage={main,THERON_COLD_BUS_MAIN_BYTES,cd,
        THERON_COLD_BUS_CD_BYTES,backup,sizeof backup,rom,THERON_COLD_BUS_ROM_BYTES,NULL,NULL,NULL};
    TheronV1SceneColdMappedBus bus;
    TheronV1SceneColdHost cpu;
    TheronV1ColdCpu regs={0x40fa,0,0,0,4,0xff};
    TheronV1VdcDisplayClock display={0};
    TheronV1HostLineClock clock={0};
    TheronV1ColdLineBridge cold={0};
    TheronV1AdpcmSchedule schedule={0};
    TheronV1HostAudioClockBridge audio={0};
    TheronV1ColdAudioExecution bridge={0};
    Probe p={.bridge=&bridge,.reenter=true};
    uint8_t control=0,value;
    memcpy(cd+24u*8192u,bootstrap->bytes,sizeof bootstrap->bytes);
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    assert(theron_v1_scene_cold_host_bind(&cpu,&bus,&regs));
    theron_v1_vdc_device_init(vdc);
    assert(theron_v1_vdc_display_frame_begin(&display,vdc));
    display.scan.line=261; /* Place the timing harness immediately before wrap. */
    assert(theron_v1_host_line_clock_bind(&clock,&display,&control,1364,0,event,&p));
    assert(theron_v1_cold_line_bridge_bind(&cold,&cpu,&clock));
    assert(theron_v1_adpcm_schedule_init(&schedule,44100));
    assert(theron_v1_host_audio_clock_bind(&audio,&clock,&schedule));
    assert(theron_v1_cold_audio_execution_bind(&bridge,&cold,&audio));
    uint16_t target=jp ? 0x4ec0u : 0x517bu;
    assert(theron_v1_scene_cold_bus_write(&cpu.bus,target,0xa5));
    schedule.phase=THERON_V1_MASTER_HZ_NUM-1;
    schedule.pending=THERON_V1_ADPCM_PENDING_MAX;
    assert(theron_v1_cold_audio_execution_step(&bridge,THERON_CPU_CLOCK_HIGH,1)==
        THERON_COLD_AUDIO_BACKPRESSURE);
    assert(cpu.cpu.pc==0x40fa && !cold.pending_master && !p.events);
    assert(schedule.pending==THERON_V1_ADPCM_PENDING_MAX &&
        schedule.phase==THERON_V1_MASTER_HZ_NUM-1);
    assert(theron_v1_adpcm_schedule_init(&schedule,44100));
    assert(theron_v1_cold_audio_execution_step(&bridge,THERON_CPU_CLOCK_HIGH,0)==
        THERON_COLD_AUDIO_BLOCKED);
    assert(cpu.cpu.pc==0x40fa && !cold.pending_master && !p.events);
    assert(theron_v1_scene_cold_bus_read(&cpu.bus,target,&value) && value==0xa5);
    assert(theron_v1_cold_audio_execution_step(&bridge,(TheronV1CpuClockSpeed)9,1)==
        THERON_COLD_AUDIO_INVALID && cpu.cpu.pc==0x40fa);
    assert(theron_v1_cold_audio_execution_step(&bridge,THERON_CPU_CLOCK_HIGH,1)==
        THERON_COLD_AUDIO_FRAME);
    assert(cpu.cpu.pc==0x40fd && cold.pending_master==14 &&
        cold.last_cpu_result==THERON_COLD_HOST_STEP && clock.master.elapsed_master==1);
    assert(theron_v1_scene_cold_bus_read(&cpu.bus,target,&value) && value==0);
    assert(theron_v1_cold_audio_execution_step(&bridge,THERON_CPU_CLOCK_HIGH,1)==
        THERON_COLD_AUDIO_BLOCKED);
    assert(theron_v1_cold_audio_execution_drain(&bridge,1)==THERON_COLD_AUDIO_FRAME);
    assert(schedule.phase==44100u*11u && !schedule.pending);
    assert(theron_v1_cold_audio_execution_next_frame(&bridge));
    assert(theron_v1_cold_audio_execution_drain(&bridge,0)==THERON_COLD_AUDIO_READY);
    assert(!cold.pending_master && clock.master.elapsed_master==15 && clock.master.phase==14);
    assert(schedule.phase==15u*44100u*11u && !schedule.pending);
    assert(theron_v1_cold_audio_execution_step(&bridge,THERON_CPU_CLOCK_LOW,0)==THERON_COLD_AUDIO_STEP);
    assert(cpu.cpu.pc==0x4100 && clock.master.elapsed_master==75);
    assert(schedule.phase==75u*44100u*11u && !schedule.pending);
    /* A callback failure occurs after CPU commit and the first tick. */
    memset(&display,0,sizeof display);
    assert(theron_v1_vdc_display_frame_begin(&display,vdc));
    assert(theron_v1_host_line_clock_bind(&clock,&display,&control,1364,0,event,&p));
    assert(theron_v1_scene_cold_host_bind(&cpu,&bus,&regs));
    assert(theron_v1_cold_line_bridge_bind(&cold,&cpu,&clock));
    assert(theron_v1_adpcm_schedule_init(&schedule,44100));
    assert(theron_v1_host_audio_clock_bind(&audio,&clock,&schedule));
    assert(theron_v1_cold_audio_execution_bind(&bridge,&cold,&audio));
    p.fail=true;
    assert(theron_v1_cold_audio_execution_step(&bridge,THERON_CPU_CLOCK_HIGH,1)==
        THERON_COLD_AUDIO_FAILED);
    assert(cpu.cpu.pc==0x40fd && bridge.faulted && clock.faulted &&
        cold.pending_master==14 && clock.master.elapsed_master==1);
    assert(schedule.phase==44100u*11u && !schedule.pending);
    assert(theron_v1_cold_audio_execution_drain(&bridge,1)==THERON_COLD_AUDIO_FAILED);
    assert(theron_v1_cold_audio_execution_step(&bridge,THERON_CPU_CLOCK_HIGH,1)==
        THERON_COLD_AUDIO_FAILED);
    free(cd); free(main); free(rom); free(vdc);
}

int main(void)
{
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_JP_ISO"),getenv("FIRESTAFF_THERON_TRACK02_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_US_ISO")};
    const char *ids[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_JP_ISO,
        THERON_TRACK02_MD5_US_BIN,THERON_TRACK02_MD5_US_ISO};
    unsigned tested=0;
    for (unsigned i=0;i<4;++i) if (paths[i]) {
        FILE *f=fopen(paths[i],"rb"); assert(f && !fseek(f,0,SEEK_END));
        long length=ftell(f); assert(length>0 && !fseek(f,0,SEEK_SET));
        uint8_t *track=malloc((size_t)length); assert(track);
        assert(fread(track,1,(size_t)length,f)==(size_t)length); fclose(f);
        TheronV1SceneColdBootstrap bootstrap;
        assert(theron_v1_scene_cold_bootstrap_read(track,(size_t)length,ids[i],&bootstrap));
        free(track); check(&bootstrap,i<2); ++tested;
    }
    if (!tested) return 77;
    puts("PASS: cold CPU and audio clock execution");
    return 0;
}
