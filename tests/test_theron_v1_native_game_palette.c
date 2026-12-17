#include "theron_v1_native_game_palette.h"
#include "theron_v1_vce_palette_ports.h"
#include "theron_v1_native_game_timed.h"
#include "theron_v1_scene_cold_bank87.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool scan(void *ctx,TheronV1HostScanEvent event,unsigned line,int flags)
{ (void)ctx; (void)event; (void)line; (void)flags; return true; }
static bool sample_unused(void *ctx,uint8_t p,TheronV1CpuIrqSample *sample)
{ (void)ctx; (void)p; (void)sample; return false; }
static bool palette_write(void *ctx,uint32_t address,uint8_t value)
{
    if (address<0x1fe402u || address>0x1fe405u) return false;
    return theron_v1_vce_palette_write(ctx,(uint8_t)(address&7u),value);
}
static void check(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long length=ftell(f); assert(length>0); rewind(f);
    uint8_t *track=malloc((size_t)length); assert(track);
    assert(fread(track,1,(size_t)length,f)==(size_t)length); fclose(f);
    TheronV1NativeGamePaletteSource source={0};
    TheronV1NativeGameRasterSource raster_source={0};
    TheronV1SceneColdBanks68To6B *banks=malloc(sizeof *banks); assert(banks);
    assert(theron_v1_native_game_palette_source(track,(size_t)length,md5,&source));
    assert(!theron_v1_native_game_palette_source(track,(size_t)length,"invalid",&source));
    assert(theron_v1_scene_cold_banks68_6b_read(track,(size_t)length,md5,banks));
    assert(theron_v1_native_game_raster_source(track,(size_t)length,md5,&raster_source));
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
    uint16_t pc=source.jp?0x4359u:0x435cu;
    TheronV1NativeGamePalette palette={0};
    host.bus.storage.write_other=palette_write;
    host.bus.storage.other_context=&vce;
    for (unsigned count=0;count<=2;count+=2) {
        host.cpu=(TheronV1ColdCpu){pc,0x55,0x23,0x45,4,0xf0};
        ram[0x1f1]=source.jp?0xe8:0xeb; ram[0x1f2]=0x42;
        ram[0xd3]=(uint8_t)count; ram[0xcf]=0xbc; ram[0xd0]=0x28;
        ram[0xd1]=0x5c; ram[0xd2]=1;
        ram[0x8bc]=0x21; ram[0x8bd]=1; ram[0x8be]=0x45; ram[0x8bf]=0;
        uint64_t before=line.master.elapsed_master;
        assert(theron_v1_native_game_palette_begin(&palette,&source,&host,&bridge,THERON_CPU_CLOCK_HIGH));
        for (unsigned i=0;;i++) {
            assert(i<40);
            TheronV1NativeGamePaletteResult r=theron_v1_native_game_palette_step(&palette,8);
            if (r==THERON_GAME_PALETTE_RETURN) break;
            if (r==THERON_GAME_PALETTE_FRAME) assert(theron_v1_host_audio_clock_next_frame(&bridge));
            else assert(r==THERON_GAME_PALETTE_STEP);
        }
        assert(host.cpu.pc==(source.jp?0x42e9u:0x42ecu) && host.cpu.sp==0xf2);
        assert(ram[0xd3]==0);
        assert(line.master.elapsed_master-before==(count?103u:15u)*3u);
        if (count) assert(vce.colors[0x15c]==0x121 && vce.colors[0x15d]==0x45 && vce.address==0x15e);
    }
    /* The timed coordinator executes the actual raster BSR and palette RTS
     * on one live stack and clock. */
    host.cpu=(TheronV1ColdCpu){source.jp?0x42cau:0x42cdu,0x55,0x23,0x45,4,0xf0};
    unsigned counter=source.jp?0x2bau:0x2bdu;
    cd[counter]=1; cd[counter+1]=2; ram[8]=0;
    ram[0xd3]=2; ram[0xcf]=0xbc; ram[0xd0]=0x28; ram[0xd1]=0x5c; ram[0xd2]=1;
    TheronV1ColdStage2Timed timed={.host=&host,.audio=&bridge,.bound=true};
    TheronV1NativeGameTimed game;
    assert(theron_v1_native_game_timed_bind(&game,&timed,sample_unused,NULL,4));
    assert(theron_v1_native_game_timed_enable_raster(&game,&raster_source));
    assert(theron_v1_native_game_timed_enable_palette(&game,&source));
    assert(theron_v1_native_game_raster_begin(&game.raster,&raster_source,&host,&bridge,THERON_CPU_CLOCK_HIGH));
    uint64_t before=line.master.elapsed_master;
    for (unsigned i=0;;i++) {
        assert(i<80);
        uint16_t vector=0;
        TheronV1NativeGameTimedResult r=theron_v1_native_game_timed_step(
            &game,THERON_CPU_CLOCK_HIGH,8,&vector);
        if (r==THERON_NATIVE_GAME_TIMED_IRQ_HANDLER) break;
        if (r==THERON_NATIVE_GAME_TIMED_FRAME) assert(theron_v1_host_audio_clock_next_frame(&bridge));
        else assert(r==THERON_NATIVE_GAME_TIMED_STEP);
    }
    assert(host.cpu.pc==(source.jp?0x42e9u:0x42ecu) && host.cpu.sp==0xee);
    assert(line.master.elapsed_master-before==(58u+103u)*3u);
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
    puts("PASS: source-backed timed game palette IRQ service"); return 0;
}
