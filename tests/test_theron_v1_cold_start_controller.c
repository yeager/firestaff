#include "theron_v1_cold_start_controller.h"
#include "theron_v1_scene_cold_bank87.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    TheronV1ColdStartController *controller;
    unsigned reads,writes,speeds;
    bool high[8], reject_speed;
} Probe;

static bool read_io(void *context,uint32_t address,uint8_t *value)
{
    Probe *p=context;
    if (address==0x1ff803u) { *value=0; return true; }
    if (address!=0x1fe000u) return false;
    static const uint8_t status[]={0x20,0,0,0x20};
    if (p->reads>=sizeof status) return false;
    *value=status[p->reads++]; return true;
}
static bool write_io(void *context,uint32_t address,uint8_t value)
{
    Probe *p=context;
    (void)address; (void)value; ++p->writes;
    return true;
}
static bool speed(void *context,bool high)
{
    Probe *p=context;
    assert(theron_v1_cold_start_step(p->controller,8)==THERON_COLD_START_BLOCKED);
    assert(p->speeds<8);
    p->high[p->speeds++]=high;
    return !p->reject_speed;
}
static bool event(void *context,TheronV1HostScanEvent event,unsigned line,int flags)
{
    (void)context; (void)event; (void)line; (void)flags;
    return true;
}

static void check(const TheronV1SceneColdBootstrap *bootstrap,const char *bram)
{
    uint8_t *main=calloc(1,8192),*cd=calloc(1,262144);
    Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc);
    assert(main && cd && vdc);
    uint8_t backup[2048]={0};
    /* Empty HUBM is the source service's hardware test fixture. */
    memcpy(backup,"HUBM",4);
    backup[4]=0; backup[5]=0x88; backup[6]=0x10; backup[7]=0x80;
    TheronV1ColdStartController controller={0};
    Probe p={.controller=&controller};
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x82,0x83,0x84,0},control=0;
    TheronV1SceneColdBusStorage storage={main,8192,cd,262144,backup,sizeof backup,
        NULL,0,read_io,write_io,&p};
    TheronV1SceneColdMappedBus bus;
    TheronV1SceneColdHost host;
    TheronV1ColdCpu regs={0x40fa,0,0x55,0x77,4,0xff};
    TheronV1VdcDisplayClock display={0};
    TheronV1HostLineClock line={0};
    TheronV1AdpcmSchedule schedule={0};
    TheronV1HostAudioClockBridge audio={0};
    TheronV1ColdLineBridge cold={0};
    TheronV1ColdAudioExecution execution={0};
    memcpy(cd+24u*8192u,bootstrap->bytes,sizeof bootstrap->bytes);
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    assert(theron_v1_scene_cold_host_bind(&host,&bus,&regs));
    theron_v1_vdc_device_init(vdc);
    assert(theron_v1_vdc_display_frame_begin(&display,vdc));
    assert(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,event,&p));
    assert(theron_v1_adpcm_schedule_init(&schedule,44100));
    assert(theron_v1_host_audio_clock_bind(&audio,&line,&schedule));
    assert(theron_v1_cold_line_bridge_bind(&cold,&host,&line));
    assert(theron_v1_cold_audio_execution_bind(&execution,&cold,&audio));
    assert(theron_v1_cold_start_bind(&controller,&execution,THERON_CPU_CLOCK_HIGH,speed,&p));
    uint64_t used=99;
    assert(theron_v1_cold_start_service_poll(&controller)==THERON_COLD_START_INVALID);
    assert(theron_v1_cold_start_service_advance(&controller,1,1,&used)==
        THERON_COLD_START_INVALID && used==0);
    unsigned services=0;
    for (unsigned i=0;i<500;++i) {
        TheronV1ColdStartResult r=theron_v1_cold_start_step(&controller,8);
        if (r==THERON_COLD_START_STEP) continue;
        if (r==THERON_COLD_START_FRAME) {
            assert(theron_v1_cold_start_next_frame(&controller));
            assert(theron_v1_cold_start_drain(&controller,8)==THERON_COLD_START_READY);
            continue;
        }
        assert(r==THERON_COLD_START_SERVICE);
        if (services==2) {
            assert(host.external_target==0xe051u);
            assert(theron_v1_cold_start_service_begin(&controller)==THERON_COLD_START_UNSUPPORTED);
            assert(host.waiting);
            if (bram) {
                FILE *f=fopen(bram,"rb"); assert(f);
                assert(fread(backup,1,sizeof backup,f)==sizeof backup && fgetc(f)==EOF);
                fclose(f);
                unsigned size=backup[16]|((unsigned)backup[17]<<8);
                assert(size>24 && size<=2032);
                /* Controlled replacement of an existing saved record suffix. */
                memcpy(main+0x400,backup+20,12); memcpy(main+0x500,backup+32,8);
                unsigned offset=size-24;
                uint8_t zp[]={0,0x24,0,0x25,8,0,(uint8_t)offset,(uint8_t)(offset>>8)};
                memcpy(main+0xf8,zp,8); p.reads=0;
                assert(theron_v1_cold_start_service_begin(&controller)==THERON_COLD_START_WAIT);
                assert(theron_v1_cold_start_step(&controller,8)==THERON_COLD_START_BLOCKED);
                assert(theron_v1_cold_start_service_advance(&controller,13,1,&used)==
                    THERON_COLD_START_READY && used==13);
                assert(theron_v1_cold_start_service_poll(&controller)==THERON_COLD_START_WAIT);
                assert(theron_v1_cold_start_service_poll(&controller)==THERON_COLD_START_WAIT);
                assert(theron_v1_cold_start_service_poll(&controller)==THERON_COLD_START_WAIT);
                assert(theron_v1_cold_start_service_poll(&controller)==THERON_COLD_START_RETURNED);
                assert(!host.waiting && host.cpu.a==0 && !controller.service_active);
                assert(!memcmp(backup+32+offset,main+0x500,8));
            }
            break;
        }
        assert(host.external_target==(services ? 0xe04bu : 0xe057u));
        unsigned old=p.speeds;
        backup[0]^=1u;
        assert(theron_v1_cold_start_service_begin(&controller)==THERON_COLD_START_UNSUPPORTED);
        assert(p.speeds==old && host.waiting);
        backup[0]^=1u;
        p.reads=0;
        assert(theron_v1_cold_start_service_begin(&controller)==THERON_COLD_START_WAIT);
        assert(p.speeds==old+2 && !p.high[old] && p.high[old+1] &&
            controller.speed==THERON_CPU_CLOCK_HIGH);
        assert(theron_v1_cold_start_step(&controller,8)==THERON_COLD_START_BLOCKED);
        /* Caller-owned elapsed time, not a BIOS duration estimate. */
        TheronV1AdpcmSchedule expected=schedule;
        assert(theron_v1_adpcm_schedule_advance(&expected,13)==THERON_V1_ADPCM_ADVANCE_OK);
        assert(theron_v1_cold_start_service_advance(&controller,13,1,&used)==
            THERON_COLD_START_READY && used==13);
        assert(schedule.phase==expected.phase && schedule.pending==expected.pending);
        if (!services) {
            /* Force a caller-owned interval across the next frame boundary.
             * The service remains waiting while the caller retains time. */
            uint64_t span=263u*1365u;
            expected=schedule;
            assert(theron_v1_cold_start_service_advance(&controller,span,263,&used)==
                THERON_COLD_START_FRAME && used && used<=span);
            uint64_t remainder=span-used;
            assert(theron_v1_adpcm_schedule_advance(&expected,used)==THERON_V1_ADPCM_ADVANCE_OK);
            assert(schedule.phase==expected.phase && schedule.pending==expected.pending);
            assert(theron_v1_cold_start_service_poll(&controller)==THERON_COLD_START_FRAME);
            assert(theron_v1_cold_start_next_frame(&controller));
            assert(theron_v1_cold_start_service_advance(&controller,remainder,2,&used)==
                THERON_COLD_START_READY && used==remainder);
            assert(theron_v1_adpcm_schedule_advance(&expected,used)==THERON_V1_ADPCM_ADVANCE_OK);
            assert(schedule.phase==expected.phase && schedule.pending==expected.pending);
        }
        assert(theron_v1_cold_start_service_poll(&controller)==THERON_COLD_START_WAIT);
        assert(theron_v1_cold_start_service_poll(&controller)==THERON_COLD_START_WAIT);
        assert(controller.service.phase==THERON_COLD_SERVICE_LOW);
        assert(theron_v1_cold_start_service_poll(&controller)==THERON_COLD_START_WAIT);
        assert(theron_v1_cold_start_service_poll(&controller)==THERON_COLD_START_RETURNED);
        assert(!host.waiting && !controller.service_active && !memcmp(host.bus.mpr,mpr,8));
        ++services;
    }
    assert(services==2 && (bram ? !host.waiting :
        (host.waiting && host.external_target==0xe051u)));
    free(main); free(cd); free(vdc);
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
        free(track); check(&bootstrap,getenv(i<2 ? "FIRESTAFF_THERON_BRAM_JP" :
            "FIRESTAFF_THERON_BRAM_US")); ++tested;
    }
    if (!tested) return 77;
    puts("PASS: cold startup controller service handoffs");
    return 0;
}
