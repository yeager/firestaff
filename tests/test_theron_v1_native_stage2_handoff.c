#include "theron_v1_native_stage2_handoff.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool read_io(void *c,uint32_t a,uint8_t *v)
{ (void)c; if (a!=0x1ff803u) return false; *v=0; return true; }
static bool write_io(void *c,uint32_t a,uint8_t v)
{ (void)c; (void)a; (void)v; return true; }
static uint8_t sample_held(void *context,uint8_t held)
{ (void)held; return *(const uint8_t *)context; }
static bool speed(void *c,bool h) { (void)c; (void)h; return true; }
static bool scan(void *c,TheronV1HostScanEvent e,unsigned l,int f)
{ (void)c; (void)e; (void)l; (void)f; return true; }
static uint8_t *load(const char *path,size_t *size)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long n=ftell(f); assert(n>0 && !fseek(f,0,SEEK_SET));
    uint8_t *p=malloc((size_t)n); assert(p);
    assert(fread(p,1,(size_t)n,f)==(size_t)n); fclose(f);
    *size=(size_t)n; return p;
}
int main(int argc,char **argv)
{
    /* Raw authentic Track 02, its pinned MD5, Track 19, its pinned MD5,
     * and actual resolved TOC text (count leadout, then number control LBA). */
    assert(argc==6);
    size_t n2,n19;
    uint8_t *t2=load(argv[1],&n2),*t19=load(argv[3],&n19);
    TheronV1CdToc toc={0};
    FILE *f=fopen(argv[5],"r"); assert(f);
    assert(fscanf(f,"%u %u",&toc.count,&toc.leadout)==2 && toc.count<=99);
    for (unsigned i=0;i<toc.count;i++) {
        unsigned n,c,l;
        assert(fscanf(f,"%u %u %u",&n,&c,&l)==3);
        toc.tracks[i]=(TheronV1CdTocTrack){n,c,l};
    }
    fclose(f);
    Theron_V1_BootProfile *p=calloc(1,sizeof *p); assert(p);
    assert(theron_v1_scene_cold_bootstrap_read(t2,n2,argv[2],&p->scene_cold_bootstrap));
    p->assets_verified=1; memcpy(p->graphics_md5,argv[2],33);
    uint8_t *main=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc);
    assert(main && cd && vdc);
    memcpy(backup,"HUBM",4); backup[4]=0; backup[5]=0x88; backup[6]=0x10; backup[7]=0x80;
    TheronV1SceneColdBusStorage storage={main,8192,cd,262144,backup,sizeof backup,
        NULL,0,read_io,write_io,NULL};
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x82,0x83,0x84,0},control=0;
    TheronV1ColdCpu cpu={0x4002,0,0x55,0x77,4,0xff};
    TheronV1VdcDisplayClock display={0};
    TheronV1VcePalettePorts vce={0};
    TheronV1AdpcmSchedule audio={0};
    theron_v1_vdc_device_init(vdc); theron_v1_vce_palette_init(&vce);
    main[0xf3]=0x80;
    vdc->ports.registers[5]=0x80; vdc->ports.registers[0x0b]=1;
    vdc->ports.registers[0x0d]=1; vdc->ports.registers[0x0c]=0x2302;
    vdc->ports.registers[0x0e]=0xe2; vdc->vram[0]=4;
    assert(theron_v1_vdc_display_frame_begin(&display,vdc));
    assert(theron_v1_adpcm_schedule_init(&audio,44100));
    memcpy(cd+24u*8192u,p->scene_cold_bootstrap.bytes,sizeof p->scene_cold_bootstrap.bytes);

    TheronV1CdMedia *m2=theron_v1_cd_media_open(t2,n2,argv[2]);
    TheronV1CdMedia *m19=theron_v1_cd_media_open_track19(t19,n19,argv[4]);
    TheronV1CdDrive drive={0};
    assert(m2 && m19 && theron_v1_cd_drive_bind_disc(&drive,m2,m19,&toc));
    TheronV1HostLineClock line={0};
    assert(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,scan,NULL));
    assert(theron_v1_host_line_clock_attach_cd(&line,&drive));
    TheronV1HucTimer timer;
    theron_v1_huc_timer_init(&timer);
    assert(theron_v1_host_line_clock_attach_timer(&line,&timer));
    Theron_V1_AdpcmDevice *device=calloc(1,sizeof *device); assert(device);
    theron_v1_adpcm_init(device);
    uint8_t dma_enabled=0;
    TheronV1AdpcmDma dma;
    assert(theron_v1_adpcm_dma_bind(&dma,device,&dma_enabled,44100));
    assert(theron_v1_host_line_clock_attach_adpcm_dma(&line,&dma));
    TheronV1HostAudioClockBridge clock={0};
    assert(theron_v1_host_audio_clock_bind(&clock,&line,&audio));
    uint64_t used=0;
    assert(theron_v1_host_audio_clock_advance(&clock,900,1,&used)==THERON_V1_CLOCK_BRIDGE_ADVANCED);
    assert(used==900 && drive.now==900);
    TheronV1SceneColdMappedBus bus={0};
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    uint8_t committed[THERON_COLD_BUS_BACKUP_BYTES];
    assert(theron_v1_scene_cold_bus_track_backup(&bus,committed,sizeof committed));
    assert(theron_v1_scene_cold_bus_set_backup(&bus,true));
    assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0xf7));
    assert(theron_v1_scene_cold_bus_write(&bus,0x8008,backup[0]));
    assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,mpr[4]));
    assert(bus.backup_dirty && committed[8]==0 && backup[8]==backup[0]);
    /* A pending ADPCM write crosses the clock handoff. */
    assert(theron_v1_adpcm_dma_write(&dma,0x0a,line.master.elapsed_master,0x5a));
    TheronV1NativeColdStage2 *out=calloc(1,sizeof *out); assert(out);
    cpu.pc=0x4001;
    TheronV1ScenePhysicalPad pad={.held=0x91,.select=1};
    assert(theron_v1_scene_physical_pad_enable_master_mouse(&pad,&line.master.elapsed_master));
    assert(theron_v1_scene_physical_pad_mouse_update(&pad,20,-35,0x0a));
    assert(theron_v1_scene_physical_pad_write(&pad,0x1ff000u,3));
    uint8_t sample_bits=1;
    pad.held=0x91; pad.read_index=2; pad.mouse_pending=2; pad.mouse_key_pending=4;
    pad.sample_held=sample_held; pad.sample_context=&sample_bits;
    assert(theron_v1_scene_physical_pad_mouse_relative(&pad,0.5f,-0.5f,0x0a));
    assert(!theron_v1_native_stage2_handoff(out,p,&bus,&cpu,&storage,&pad,&clock,&vce,&control,speed,NULL,THERON_CPU_CLOCK_HIGH));
    assert(line.bound && !clock.faulted);
    cpu.pc=0x4002;
    assert(theron_v1_native_stage2_handoff(out,p,&bus,&cpu,&storage,&pad,&clock,&vce,&control,speed,NULL,THERON_CPU_CLOCK_HIGH));
    assert(!line.bound && clock.faulted && out->runtime.line.master.elapsed_master==900);
    assert(out->runtime.line.cd==&drive && out->runtime.host.bus.backup_enabled);
    assert(out->runtime.host.bus.backup_committed==committed &&
        out->runtime.host.bus.backup_dirty);
    assert(theron_v1_scene_cold_bus_set_backup(&out->runtime.host.bus,false));
    assert(!out->runtime.host.bus.backup_dirty && committed[8]==backup[0]);
    assert(out->runtime.line.timer==&timer && out->runtime.line.adpcm_dma==&dma);
    assert(out->runtime.pad_attached && out->runtime.pad.held==0x91 &&
        out->runtime.pad.select==3 && out->runtime.pad.read_index==2 &&
        out->runtime.pad.mouse_pending==2 && out->runtime.pad.mouse_key_pending==4 &&
        out->runtime.pad.mouse_fraction_x==0.5 && out->runtime.pad.mouse_fraction_y==-0.5 &&
        out->runtime.pad.sample_held==sample_held && out->runtime.pad.sample_context==&sample_bits);
    uint8_t mouse_value=0;
    assert(theron_v1_scene_physical_pad_read(&out->runtime.pad,0x1ff000u,&mouse_value) &&
        mouse_value==0x3f && out->runtime.pad.read_index==2);
    out->runtime.pad.read_index=0;
    assert(theron_v1_scene_physical_pad_read(&out->runtime.pad,0x1ff000u,&mouse_value));
    assert(mouse_value==0x30 &&
        out->runtime.pad.mouse_clock_context==&out->runtime.line.master.elapsed_master);
    assert(out->runtime.pad.mouse.pending_x==20 && out->runtime.pad.mouse.pending_y==-35);
    assert(theron_v1_scene_physical_pad_write(&out->runtime.pad,0x1ff000u,0));
    assert(theron_v1_scene_physical_pad_read(&out->runtime.pad,0x1ff000u,&mouse_value) &&
        mouse_value==0x30 && !out->runtime.pad.mouse_pending && !out->runtime.pad.mouse_key_pending);
    assert(out->runtime.host.cpu.pc==0x4002 && out->runtime.audio.audio==&audio);
    assert(theron_v1_host_audio_clock_advance(&out->runtime.audio,300,1,&used)==THERON_V1_CLOCK_BRIDGE_ADVANCED);
    assert(drive.now==1200);
    assert(theron_v1_scene_physical_pad_write(&out->runtime.pad,0x1ff000u,0));
    assert(out->runtime.pad.mouse.last_write==400u);
    uint8_t sample=0;
    assert(!dma.write_pending && theron_v1_adpcm_read(device,0,&sample,1) && sample==0x5a);
    theron_v1_cd_media_close(m19); theron_v1_cd_media_close(m2);
    free(device); free(out); free(t2); free(t19); free(p); free(main); free(cd); free(vdc);
    return 0;
}
