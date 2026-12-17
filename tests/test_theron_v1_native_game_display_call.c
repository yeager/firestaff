#include "theron_v1_native_game_display_call.h"
#include "theron_v1_vce_palette_ports.h"

#include "theron_v1_scene_cold_bank87.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool scan(void *ctx,TheronV1HostScanEvent event,unsigned line,int flags)
{ (void)ctx; (void)event; (void)line; (void)flags; return true; }
static void check(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long length=ftell(f); assert(length>0); rewind(f);
    uint8_t *track=malloc((size_t)length); assert(track);
    assert(fread(track,1,(size_t)length,f)==(size_t)length); fclose(f);
    TheronV1NativeGameDisplaySource source={0};
    TheronV1SceneColdBanks68To6B *banks=malloc(sizeof *banks); assert(banks);
    assert(theron_v1_native_game_display_source(track,(size_t)length,md5,&source));
    assert(!theron_v1_native_game_display_source(track,(size_t)length,"invalid",&source));
    assert(theron_v1_scene_cold_banks68_6b_read(track,(size_t)length,md5,banks));
    free(track);
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc);
    assert(ram && cd && vdc);
    memcpy(cd,banks->bytes,sizeof banks->bytes); free(banks);
    TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,sizeof backup,NULL,0,NULL,NULL,NULL};
    uint8_t mpr[]={0xff,0xf8,0x68,0x81,0x82,0x83,0x84,0};
    TheronV1SceneColdHost host={0};
    assert(theron_v1_scene_cold_bus_bind(&host.bus,&storage,mpr,false)); host.bound=true;
    TheronV1VdcDisplayClock display={0}; TheronV1VcePalettePorts vce={0};
    TheronV1HostLineClock line={0}; TheronV1HostAudioClockBridge bridge={0};
    TheronV1AdpcmSchedule audio={0}; uint8_t control=0;
    theron_v1_vdc_device_init(vdc); theron_v1_vce_palette_init(&vce);
    assert(theron_v1_vdc_display_frame_begin(&display,vdc));
    assert(theron_v1_adpcm_schedule_init(&audio,44100));
    assert(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,scan,NULL));
    assert(theron_v1_host_audio_clock_bind(&bridge,&line,&audio));
    uint16_t pc=source.jp?0x42e9u:0x42ecu;
    TheronV1NativeGameDisplayCall call={0};
    host.cpu=(TheronV1ColdCpu){pc,0x55,0x23,0x45,4,0xf0};
    ram[0]=0x68;
    uint64_t before=line.master.elapsed_master;
    assert(theron_v1_native_game_display_begin(&call,&source,&host,&bridge,THERON_CPU_CLOCK_HIGH));
    for (unsigned i=0;;i++) {
        assert(i<30);
        TheronV1NativeGameDisplayResult r=theron_v1_native_game_display_step(&call,8);
        if (r==THERON_GAME_DISPLAY_BOUNDARY) break;
        if (r==THERON_GAME_DISPLAY_FRAME) assert(theron_v1_host_audio_clock_next_frame(&bridge));
        else assert(r==THERON_GAME_DISPLAY_STEP);
    }
    assert(host.cpu.pc==0xd6ed && host.cpu.sp==0xee && host.bus.mpr[6]==0x6d);
    assert(host.cpu.a==5 && host.cpu.x==0x23 && host.cpu.y==0x45);
    uint16_t ret=(uint16_t)(pc+7u);
    assert(ram[0x1f0]==(uint8_t)(ret>>8) && ram[0x1ef]==(uint8_t)ret);
    assert(line.master.elapsed_master-before==48u*3u);
    free(vdc); free(cd); free(ram);
}
int main(void)
{
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),getenv("FIRESTAFF_THERON_TRACK02_JP_ISO"),
        getenv("FIRESTAFF_THERON_TRACK02_RAW"),getenv("FIRESTAFF_THERON_TRACK02_US_ISO")};
    const char *ids[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_JP_ISO,
        THERON_TRACK02_MD5_US_BIN,THERON_TRACK02_MD5_US_ISO};
    unsigned n=0;
    for (unsigned i=0;i<4;i++) if (paths[i]) { check(paths[i],ids[i]); ++n; }
    if (!n) return 77;
    puts("PASS: source-backed timed game display call"); return 0;
}
