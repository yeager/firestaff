#include "theron_v1_native_game_raster.h"
#include "theron_v1_native_game_timed.h"
#include "theron_v1_scene_cold_bank87.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool scan(void *ctx,TheronV1HostScanEvent event,unsigned line,int flags)
{ (void)ctx; (void)event; (void)line; (void)flags; return true; }
/* Supply a controlled raster status to the real mapped bus. */
static bool raster_status(void *ctx,uint32_t address,uint8_t *value)
{
    if (address!=0x1fe000u) return false;
    ++*(unsigned *)ctx; *value=0x20; return true;
}
static bool sample_unused(void *ctx,uint8_t p,TheronV1CpuIrqSample *sample)
{ (void)ctx; (void)p; (void)sample; return false; }
static void check(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long length=ftell(f); assert(length>0); rewind(f);
    uint8_t *track=malloc((size_t)length); assert(track);
    assert(fread(track,1,(size_t)length,f)==(size_t)length); fclose(f);
    TheronV1NativeGameRasterSource source={0};
    TheronV1SceneColdBanks68To6B *banks=malloc(sizeof *banks); assert(banks);
    assert(theron_v1_native_game_raster_source(track,(size_t)length,md5,&source));
    assert(!theron_v1_native_game_raster_source(track,(size_t)length,"invalid",&source));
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
    uint16_t pc=source.jp?0x42cau:0x42cdu;
    unsigned counter=source.jp?0x2bau:0x2bdu;
    TheronV1NativeGameRaster raster={0};
    /* Exercise both source branches with explicit live input state. */
    for (unsigned branch=0;branch<2;branch++) {
        host.cpu=(TheronV1ColdCpu){pc,0x55,0x23,0x45,4,0xf0};
        size_t ci=counter;
        cd[ci]=branch?0:1; cd[ci+1]=branch?0:2;
        ram[8]=branch?1:0;
        uint64_t before=line.master.elapsed_master;
        assert(theron_v1_native_game_raster_begin(&raster,&source,&host,&bridge,THERON_CPU_CLOCK_HIGH));
        unsigned steps=0;
        for (;;) {
            assert(++steps<30);
            TheronV1NativeGameRasterResult r=theron_v1_native_game_raster_step(&raster,8);
            if (r==THERON_GAME_RASTER_BOUNDARY) break;
            if (r==THERON_GAME_RASTER_FRAME) assert(theron_v1_host_audio_clock_next_frame(&bridge));
            else assert(r==THERON_GAME_RASTER_STEP);
        }
        assert(host.cpu.pc==(branch?(source.jp?0x4346:0x4349):(source.jp?0x4359:0x435c)));
        assert(cd[ci]==0 && cd[ci+1]==(branch?0:1));
        assert(ram[0x1f0]==0x81 && ram[0x1ef]==0x84);
        assert(host.cpu.sp==(branch?0xee:0xec));
        if (!branch) {
            uint16_t ret=(uint16_t)(pc+30u);
            assert(ram[0x1ee]==(uint8_t)(ret>>8) && ram[0x1ed]==(uint8_t)ret);
        }
        assert(line.master.elapsed_master-before==(branch?42u:58u)*3u);
    }
    /* The timed coordinator owns the game prologue and raster prefix.
     * Start at the already-dispatched game handler with a controlled status
     * read, retaining the actual regional code and mapped RAM. */
    unsigned status_reads=0;
    host.bus.storage.read_other=raster_status;
    host.bus.storage.other_context=&status_reads;
    TheronV1ColdStage2Timed timed={.host=&host,.audio=&bridge,.bound=true};
    TheronV1NativeGameTimed game;
    assert(theron_v1_native_game_timed_bind(&game,&timed,sample_unused,NULL,4));
    assert(theron_v1_native_game_timed_enable_raster(&game,&source));
    host.cpu=(TheronV1ColdCpu){source.jp?0x42bcu:0x42bfu,0x55,0x23,0x45,4,0xf0};
    game.irq.entered=true; game.irq.dispatched=true;
    cd[counter]=1; cd[counter+1]=2; ram[8]=0;
    for (unsigned i=0;;i++) {
        assert(i<40);
        uint16_t vector=0;
        TheronV1NativeGameTimedResult r=theron_v1_native_game_timed_step(
            &game,THERON_CPU_CLOCK_HIGH,8,&vector);
        if (r==THERON_NATIVE_GAME_TIMED_IRQ_HANDLER) break;
        if (r==THERON_NATIVE_GAME_TIMED_FRAME)
            assert(theron_v1_host_audio_clock_next_frame(&bridge));
        else assert(r==THERON_NATIVE_GAME_TIMED_STEP);
    }
    assert(status_reads==1 && host.cpu.pc==(source.jp?0x4359:0x435c));
    assert(host.cpu.sp==0xe9 && cd[counter]==0 && cd[counter+1]==1);
    assert(ram[0x1f0]==0x55 && ram[0x1ef]==0x45 && ram[0x1ee]==0x23);
    assert(ram[0x1ed]==0x81 && ram[0x1ec]==0x84);
    host.cpu=(TheronV1ColdCpu){pc,0,0,0,4,0xff};
    size_t code=pc&8191u;
    cd[code]^=1; assert(!theron_v1_native_game_raster_begin(&raster,&source,&host,&bridge,THERON_CPU_CLOCK_HIGH));
    cd[code]^=1;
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
    puts("PASS: source-backed timed game raster IRQ prefix"); return 0;
}
