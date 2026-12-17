#include "theron_v1_native_game_sprite.h"
#include "theron_v1_scene_sprite_irq_source.h"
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
static bool vdc_write(void *ctx,uint32_t address,uint8_t value)
{
    if (address<0x1fe000u || address>0x1fe003u) return false;
    (void)theron_v1_vdc_device_write(ctx,(uint8_t)(address&3u),value,NULL); return true;
}
static void check(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long length=ftell(f); assert(length>0); rewind(f);
    uint8_t *track=malloc((size_t)length); assert(track);
    assert(fread(track,1,(size_t)length,f)==(size_t)length); fclose(f);
    TheronV1NativeGameSpriteSource source={0};
    TheronV1NativeGameRasterSource raster_source={0};
    TheronV1NativeGamePaletteSource palette_source={0};
    TheronV1NativeGameDisplaySource display_source={0};
    TheronV1NativeGameDisplayTailSource tail_source={0};
    TheronV1NativeGameIrqReturnSource return_source={0};
    TheronV1SceneColdBanks68To6B *first=malloc(sizeof *first); assert(first);
    TheronV1SceneColdBanks6CTo6F *banks=malloc(sizeof *banks); assert(banks);
    assert(theron_v1_native_game_sprite_source(track,(size_t)length,md5,&source));
    assert(!theron_v1_native_game_sprite_source(track,(size_t)length,"invalid",&source));
    assert(theron_v1_scene_cold_banks6c_6f_read(track,(size_t)length,md5,banks));
    assert(theron_v1_native_game_raster_source(track,(size_t)length,md5,&raster_source));
    assert(theron_v1_native_game_palette_source(track,(size_t)length,md5,&palette_source));
    assert(theron_v1_native_game_display_source(track,(size_t)length,md5,&display_source));
    assert(theron_v1_scene_cold_banks68_6b_read(track,(size_t)length,md5,first));
    assert(theron_v1_native_game_display_tail_source(track,(size_t)length,md5,&tail_source));
    assert(theron_v1_native_game_irq_return_source(track,(size_t)length,md5,&return_source));
    free(track);
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc);
    assert(ram && cd && vdc);
    memcpy(cd+4u*8192u,banks->bytes,sizeof banks->bytes); free(banks);
    memcpy(cd,first->bytes,sizeof first->bytes); free(first);
    TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,sizeof backup,NULL,0,NULL,NULL,NULL};
    uint8_t mpr[]={0xff,0xf8,0x68,0x81,0x82,0x83,0x6d,0};
    TheronV1SceneColdHost host={0};
    assert(theron_v1_scene_cold_bus_bind(&host.bus,&storage,mpr,false)); host.bound=true;
    TheronV1VdcDisplayClock display={0};
    TheronV1HostLineClock line={0}; TheronV1HostAudioClockBridge bridge={0};
    TheronV1AdpcmSchedule audio={0}; uint8_t control=0;
    theron_v1_vdc_device_init(vdc);
    assert(theron_v1_vdc_display_frame_begin(&display,vdc));
    assert(theron_v1_adpcm_schedule_init(&audio,44100));
    assert(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,scan,NULL));
    assert(theron_v1_host_audio_clock_bind(&bridge,&line,&audio));
    host.bus.storage.write_other=vdc_write;
    host.bus.storage.other_context=vdc;
    TheronV1NativeGameSprite sprite={0};
    for (unsigned mode=0;mode<3;mode++) {
        memset(ram,0,8192);
        theron_v1_vdc_device_init(vdc);
        host.cpu=(TheronV1ColdCpu){0xd6ed,0x55,0x23,0x45,4,0xf0};
        ram[0x1f1]=source.jp?0xf0:0xf3; ram[0x1f2]=0x42;
        ram[0x926]=mode==1?1:0; ram[0x927]=mode==2?1:0;
        unsigned xbase=source.jp?0xe3a:0xe3b;
        unsigned ybase=source.jp?0xe7a:0xe7b;
        unsigned fbase=source.jp?0xeba:0xebb;
        ram[xbase]=0x34; ram[ybase]=0x12; ram[fbase]=2;
        ram[0x924]=1;
        uint64_t before=line.master.elapsed_master;
        assert(theron_v1_native_game_sprite_begin(&sprite,&source,&host,&bridge,THERON_CPU_CLOCK_HIGH));
        for (unsigned i=0;;i++) {
            assert(i<10000);
            TheronV1NativeGameSpriteResult r=theron_v1_native_game_sprite_step(&sprite,8);
            if (r==THERON_GAME_SPRITE_RETURN) break;
            if (r==THERON_GAME_SPRITE_FRAME) assert(theron_v1_host_audio_clock_next_frame(&bridge));
            else assert(r==THERON_GAME_SPRITE_STEP);
        }
        assert(host.cpu.pc==(source.jp?0x42f1u:0x42f4u) && host.cpu.sp==0xf2);
        assert(!ram[0x926] && !ram[0x927]);
        if (!mode) assert(line.master.elapsed_master-before==23u*3u);
        else {
            assert(ram[xbase]==0x36 && ram[ybase]==1 && ram[fbase]==2);
            assert(vdc->vram[2u*0x7f00u]==0x41);
            assert(vdc->vram[2u*0x7f01u]==0x56);
            assert(vdc->vram[2u*0x7f02u]==0x78 && vdc->vram[2u*0x7f02u+1u]==3);
            assert(vdc->vram[2u*0x7f03u]==0x82);
        }
    }
    /* Execute the complete raster/palette/display/sprite chain through
     * the live game IRQ coordinator on the same clock and stack. */
    memset(ram,0,8192);
    theron_v1_vdc_device_init(vdc);
    host.cpu=(TheronV1ColdCpu){source.jp?0x42cau:0x42cdu,0x55,0x23,0x45,4,0xf0};
    ram[0]=0x68;
    cd[source.jp?0x2ba:0x2bd]=0;
    cd[source.jp?0x2bb:0x2be]=0;
    TheronV1ColdStage2Timed timed={.host=&host,.audio=&bridge,.bound=true};
    TheronV1NativeGameTimed game;
    assert(theron_v1_native_game_timed_bind(&game,&timed,sample_unused,NULL,4));
    assert(theron_v1_native_game_timed_enable_raster(&game,&raster_source));
    assert(theron_v1_native_game_timed_enable_palette(&game,&palette_source));
    assert(theron_v1_native_game_timed_enable_display(&game,&display_source,&source));
    assert(theron_v1_native_game_timed_enable_display_tail(&game,&tail_source));
    assert(theron_v1_native_game_raster_begin(&game.raster,&raster_source,&host,&bridge,THERON_CPU_CLOCK_HIGH));
    uint64_t before=line.master.elapsed_master;
    for (unsigned i=0;;i++) {
        assert(i<200);
        uint16_t vector=0;
        TheronV1NativeGameTimedResult r=theron_v1_native_game_timed_step(
            &game,THERON_CPU_CLOCK_HIGH,8,&vector);
        if (r==THERON_NATIVE_GAME_TIMED_IRQ_HANDLER) break;
        if (r==THERON_NATIVE_GAME_TIMED_FRAME) assert(theron_v1_host_audio_clock_next_frame(&bridge));
        else assert(r==THERON_NATIVE_GAME_TIMED_STEP);
    }
    assert(host.cpu.pc==(source.jp?0x4346u:0x4349u) && host.cpu.sp==0xee);
    assert(host.bus.mpr[6]==0x6d && game.display_done && vdc->ports.selected==2);
    assert(line.master.elapsed_master-before==(48u+15u+48u+23u+12u)*3u);
    /* The pad/gate return owns the saved MPRs and hardware IRQ frame.
     * Its live boundary transfers to the timed RTI owner. */
    memset(ram,0,8192);
    host.cpu=(TheronV1ColdCpu){source.jp?0x434fu:0x4352u,0x55,0x23,0x45,4,0xf0};
    const uint8_t stack[]={0x84,0x81,0x12,0x34,0x56,0x81,0xf1,0x40};
    memcpy(ram+0x1f1,stack,sizeof stack);
    assert(theron_v1_native_game_timed_enable_irq_return(&game,&return_source));
    game.irq.entered=true; game.irq.dispatched=true;
    game.pad_active=true; game.pad_boundary=true; game.pad_speed=THERON_CPU_CLOCK_HIGH;
    before=line.master.elapsed_master;
    for (unsigned i=0;game.irq.entered;i++) {
        assert(i<30);
        uint16_t vector=0;
        TheronV1NativeGameTimedResult r=theron_v1_native_game_timed_step(
            &game,THERON_CPU_CLOCK_HIGH,8,&vector);
        if (r==THERON_NATIVE_GAME_TIMED_FRAME) assert(theron_v1_host_audio_clock_next_frame(&bridge));
        else assert(r==THERON_NATIVE_GAME_TIMED_STEP);
    }
    assert(host.cpu.pc==0x40f1 && host.cpu.p==0x81 && host.cpu.sp==0xf8);
    assert(host.cpu.a==0x56 && host.cpu.x==0x12 && host.cpu.y==0x34);
    assert(host.bus.mpr[6]==0x84 && host.bus.mpr[3]==0x81);
    assert(line.master.elapsed_master-before==37u*3u);
    host.cpu=(TheronV1ColdCpu){0xd6ed,0,0,0,0x0c,0xf0};
    assert(!theron_v1_native_game_sprite_begin(&sprite,&source,&host,&bridge,THERON_CPU_CLOCK_HIGH));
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
    puts("PASS: source-backed timed game sprite IRQ service"); return 0;
}
