#include "theron_v1_native_game_display_tail.h"
#include "theron_v1_vce_palette_ports.h"
#include "theron_v1_scene_irq_display_source.h"
#include "theron_v1_scene_cold_bank87.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool scan(void *ctx,TheronV1HostScanEvent event,unsigned line,int flags)
{ (void)ctx; (void)event; (void)line; (void)flags; return true; }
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
    TheronV1NativeGameDisplayTailSource source={0};
    TheronV1NativeGameRasterSource raster_source={0};
    TheronV1SceneColdBanks68To6B *banks=malloc(sizeof *banks); assert(banks);
    assert(theron_v1_native_game_display_tail_source(track,(size_t)length,md5,&source));
    assert(!theron_v1_native_game_display_tail_source(track,(size_t)length,"invalid",&source));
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
    /* Compare register programming during active display, when VRAM DMA
     * remains pending. Live blanking DMA is covered by the display-clock test. */
    display.dma_burst=false;
    assert(theron_v1_adpcm_schedule_init(&audio,44100));
    assert(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,scan,NULL));
    assert(theron_v1_host_audio_clock_bind(&bridge,&line,&audio));
    uint16_t pc=source.jp?0x42f1u:0x42f4u;
    TheronV1NativeGameDisplayTail tail={0};
    host.bus.storage.write_other=vdc_write;
    host.bus.storage.other_context=vdc;
    Theron_V1_VdcDevice *reference=calloc(1,sizeof *reference); assert(reference);
    for (unsigned mode=0;mode<3;mode++) {
        theron_v1_vdc_device_init(vdc); theron_v1_vdc_device_init(reference);
        host.cpu=(TheronV1ColdCpu){pc,0x55,0x23,0x45,4,0xf0};
        ram[5]=mode?1:0; ram[6]=mode==2?1:0;
        uint8_t expected=ram[5];
        assert(theron_v1_scene_irq_vdc_work(reference,&expected,ram[6]));
        uint64_t before=line.master.elapsed_master;
        assert(theron_v1_native_game_display_tail_begin(&tail,&source,&host,&bridge,THERON_CPU_CLOCK_HIGH));
        for (unsigned i=0;;i++) {
            assert(i<100);
            TheronV1NativeGameDisplayTailResult r=theron_v1_native_game_display_tail_step(&tail,8);
            if (r==THERON_GAME_DISPLAY_TAIL_BOUNDARY) break;
            if (r==THERON_GAME_DISPLAY_TAIL_FRAME) assert(theron_v1_host_audio_clock_next_frame(&bridge));
            else assert(r==THERON_GAME_DISPLAY_TAIL_STEP);
        }
        assert(host.cpu.pc==(source.jp?0x4346u:0x4349u) && ram[5]==expected);
        assert(vdc->ports.selected==reference->ports.selected);
        assert(!memcmp(vdc->ports.registers,reference->ports.registers,sizeof vdc->ports.registers));
        assert(!memcmp(vdc->vram,reference->vram,sizeof vdc->vram));
        if (!mode) assert(line.master.elapsed_master-before==12u*3u);
    }
    free(reference);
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
    puts("PASS: source-backed timed game display tail"); return 0;
}
