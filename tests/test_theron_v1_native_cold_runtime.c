#include "theron_v1_native_cold_runtime.h"
#include "theron_v1_boot.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool read_io(void *context,uint32_t a,uint8_t *v)
{
    (void)context;
    if (a!=0x1ff803u) return false;
    *v=0; return true;
}
static bool write_io(void *context,uint32_t a,uint8_t v)
{ (void)context; (void)a; (void)v; return true; }
static bool speed(void *context,bool high)
{ unsigned *n=context; (void)high; ++*n; return true; }
static bool scan(void *context,TheronV1HostScanEvent event,unsigned line,int flags)
{ (void)context; (void)event; (void)line; (void)flags; return true; }

static void check(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long length=ftell(f); assert(length>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)length); assert(track);
    assert(fread(track,1,(size_t)length,f)==(size_t)length); fclose(f);
    Theron_V1_BootProfile *profile=calloc(1,sizeof *profile); assert(profile);
    assert(theron_v1_scene_cold_bootstrap_read(track,(size_t)length,md5,
        &profile->scene_cold_bootstrap));
    free(track);
    profile->assets_verified=1;
    memcpy(profile->graphics_md5,md5,33);
    assert(!strcmp(theron_v1_native_cold_runtime_profile_status(profile),
        "bootstrap-verified machine-unbound"));
    uint8_t *main=calloc(1,8192),*cd=calloc(1,262144);
    Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc);
    assert(main && cd && vdc);
    uint8_t backup[2048]={0};
    memcpy(backup,"HUBM",4); backup[4]=0; backup[5]=0x88; backup[6]=0x10; backup[7]=0x80;
    TheronV1SceneColdBusStorage storage={main,8192,cd,262144,backup,sizeof backup,
        NULL,0,read_io,write_io,NULL};
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x82,0x83,0x84,0},control=0;
    TheronV1ColdCpu cpu={0x40fa,0,0x55,0x77,4,0xff};
    TheronV1VdcDisplayClock display={0};
    TheronV1VcePalettePorts vce={0};
    TheronV1AdpcmSchedule audio={0};
    TheronV1NativeColdRuntime *runtime=calloc(1,sizeof *runtime); assert(runtime);
    unsigned speeds=0;
    theron_v1_vdc_device_init(vdc);
    theron_v1_vce_palette_init(&vce);
    main[0xf3]=0x80; /* live CR shadow matches the display device */
    vdc->ports.registers[5]=0x80;
    vdc->ports.registers[0x0b]=1;
    vdc->ports.registers[0x0d]=1;
    vdc->ports.registers[0x0c]=0x2302;
    vdc->ports.registers[0x0e]=0xe2;
    vdc->vram[0]=4;
    assert(theron_v1_vdc_display_frame_begin(&display,vdc));
    assert(theron_v1_adpcm_schedule_init(&audio,44100));
    profile->assets_verified=0;
    assert(!theron_v1_native_cold_runtime_bind(runtime,profile,&storage,mpr,&cpu,&display,
        &vce,&control,&audio,0,0,scan,NULL,THERON_CPU_CLOCK_HIGH,speed,&speeds));
    assert(!strcmp(theron_v1_native_cold_runtime_profile_status(profile),"bootstrap-unavailable"));
    profile->assets_verified=1;
    assert(!theron_v1_native_cold_runtime_bind(runtime,profile,&storage,mpr,&cpu,&display,
        &vce,&control,&audio,0,0,scan,NULL,THERON_CPU_CLOCK_HIGH,speed,&speeds));
    memcpy(cd+24u*8192u,profile->scene_cold_bootstrap.bytes,
        sizeof profile->scene_cold_bootstrap.bytes);
    cd[24u*8192u+0x1000u]=0x5a;
    assert(theron_v1_native_cold_runtime_bind(runtime,profile,&storage,mpr,&cpu,&display,
        &vce,&control,&audio,0,0,scan,NULL,THERON_CPU_CLOCK_HIGH,speed,&speeds));
    assert(runtime->bound && runtime->video.cold==&runtime->host.bus &&
        runtime->audio.line==&runtime->line && runtime->startup.execution==&runtime->execution);
    assert(cd[24u*8192u+0x1000u]==0x5a);
    assert(!memcmp(cd+24u*8192u,profile->scene_cold_bootstrap.bytes,0x1000u));
    Theron_V1_Viewport viewport={0};
    viewport.initialized=1;
    viewport.fb.data=malloc(1); assert(viewport.fb.data);
    viewport.fb.w=viewport.fb.h=viewport.fb.stride=1;
    uint8_t *old_fb=viewport.fb.data;
    uint16_t bg_y=0;
    uint32_t pixels[32];
    TheronV1HostScanout scanout={.viewport=&viewport,.vce=&vce,.vce_control=&control,
        .background_y=&bg_y,.staging_rgba=pixels,.stride=16,.capacity=32,.width=16,.height=2};
    assert(theron_v1_native_cold_runtime_scanout_begin(runtime,&scanout));
    assert(runtime->line.callback==theron_v1_incremental_scanout_event);
    assert(!theron_v1_native_cold_runtime_scanout_finish(runtime));
    bool serviced=false;
    for (unsigned i=0;i<200;++i) {
        TheronV1ColdStartResult r=theron_v1_cold_start_step(&runtime->startup,8);
        if (r==THERON_COLD_START_STEP) continue;
        if (r==THERON_COLD_START_FRAME) {
            assert(theron_v1_cold_start_next_frame(&runtime->startup));
            assert(theron_v1_cold_start_drain(&runtime->startup,8)==THERON_COLD_START_READY);
            continue;
        }
        assert(r==THERON_COLD_START_SERVICE && runtime->host.external_target==0xe057);
        assert(theron_v1_cold_start_service_begin(&runtime->startup)==THERON_COLD_START_WAIT);
        assert(speeds==2);
        uint64_t consumed=0;
        assert(theron_v1_cold_start_service_advance(&runtime->startup,263u*1365u,263,
            &consumed)==THERON_COLD_START_FRAME);
        assert(consumed && viewport.fb.data==old_fb);
        assert(!theron_v1_native_cold_runtime_next_frame(runtime));
        assert(theron_v1_native_cold_runtime_scanout_finish(runtime));
        assert(viewport.native_vdc_frame_ready && viewport.fb.w==16 && viewport.fb.h==2);
        assert(runtime->line.callback==scan && runtime->line.context==NULL);
        assert(theron_v1_native_cold_runtime_next_frame(runtime));
        display.status=0x20;
        assert(theron_v1_cold_start_service_poll(&runtime->startup)==THERON_COLD_START_WAIT);
        display.status=0;
        assert(theron_v1_cold_start_service_poll(&runtime->startup)==THERON_COLD_START_WAIT);
        display.status=0x20;
        assert(theron_v1_cold_start_service_poll(&runtime->startup)==THERON_COLD_START_RETURNED);
        serviced=true; break;
    }
    assert(serviced);
    free(viewport.fb.data); free(runtime); free(profile); free(main); free(cd); free(vdc);
}
int main(void)
{
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_JP_ISO"),getenv("FIRESTAFF_THERON_TRACK02_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_US_ISO")};
    const char *ids[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_JP_ISO,
        THERON_TRACK02_MD5_US_BIN,THERON_TRACK02_MD5_US_ISO};
    unsigned tested=0;
    for (unsigned i=0;i<4;++i) if (paths[i]) { check(paths[i],ids[i]); ++tested; }
    if (!tested) return 77;
    puts("PASS: native cold runtime profile and service handoff");
    return 0;
}
