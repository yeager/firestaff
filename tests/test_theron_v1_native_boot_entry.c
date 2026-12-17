#include "theron_v1_native_boot_entry.h"
#include "theron_v1_native_boot_bridge.h"
#include "theron_v1_syscard_cd_exec.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool read_io(void *c,uint32_t a,uint8_t *v)
{ (void)c; if (a!=0x1ff803u && a!=0x1ff403u) return false; *v=0; return true; }
static bool write_io(void *c,uint32_t a,uint8_t v)
{ (void)c; (void)a; (void)v; return true; }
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
static void advance(TheronV1HostAudioClockBridge *clock,TheronV1AdpcmSchedule *audio,
    uint64_t ticks)
{
    while (ticks) {
        uint64_t used=0, chunk=ticks>10000u ? 10000u : ticks;
        TheronV1HostAudioClockResult r=theron_v1_host_audio_clock_advance(clock,chunk,300,&used);
        assert(used<=ticks); ticks-=used;
        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
        while (audio->pending) assert(theron_v1_adpcm_schedule_mix(audio,stereo,THERON_V1_ADPCM_MIX_MAX));
        if (r==THERON_V1_CLOCK_BRIDGE_FRAME)
            assert(theron_v1_host_line_clock_next_frame(clock->line));
        else assert(r==THERON_V1_CLOCK_BRIDGE_ADVANCED && used==chunk);
    }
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

    TheronV1CdMedia *m2=theron_v1_cd_media_open(t2,n2,argv[2]);
    TheronV1CdMedia *m19=theron_v1_cd_media_open_track19(t19,n19,argv[4]);
    TheronV1CdDrive drive={0};
    assert(m2 && m19 && theron_v1_cd_drive_bind_disc(&drive,m2,m19,&toc));
    TheronV1NativePowerOn *power=calloc(1,sizeof *power); assert(power);
    assert(theron_v1_native_power_on_bind(power,&storage,&drive,&display,&vce,
        &control,&audio,scan,NULL));
    for (unsigned i=0;i<8;i++)
        assert(theron_v1_scene_cold_bus_set_mpr(&power->bus,i,mpr[i]));
    TheronV1SceneColdMappedBus *bus=&power->bus;
    TheronV1ColdCpu *cpu=&power->cpu;
    TheronV1HostAudioClockBridge *clock=&power->audio;
    uint64_t used=0;
    assert(theron_v1_host_audio_clock_advance(clock,900,1,&used)==THERON_V1_CLOCK_BRIDGE_ADVANCED);
    assert(used==900 && drive.now==900);
    TheronV1NativeBootTransport transport={0};
    assert(theron_v1_native_boot_transport_begin(&transport,&drive,bus,&p->scene_cold_bootstrap));
    for (unsigned n=0;;n++) {
        assert(n<13000);
        TheronV1NativeBootTransportResult r=theron_v1_native_boot_transport_step(&transport);
        assert(r!=THERON_BOOT_TRANSPORT_FAILED);
        if (r==THERON_BOOT_TRANSPORT_DONE) break;
        if (r==THERON_BOOT_TRANSPORT_WAIT) {
            uint64_t due=drive.ack_pending ? drive.ack_due : drive.sector_due;
            assert(due>drive.now); advance(clock,&audio,due-drive.now);
        }
    }
    assert(!memcmp(cd+24u*8192u,p->scene_cold_bootstrap.bytes,sizeof p->scene_cold_bootstrap.bytes));
    /* Execute the real post-read CMP, branch, LDX and TXS with a live Y.
     * The captured target entry has Y=$FF. No flags are copied from a trace. */
    *cpu=(TheronV1ColdCpu){.pc=0xebf8,.a=0,.x=0x55,.y=0xff,.p=0,.sp=0xfd};
    assert(theron_v1_scene_cold_bus_write(bus,0x21fe,0xa6));
    assert(theron_v1_scene_cold_bus_write(bus,0x21ff,0x40));
    assert(theron_v1_scene_cold_bus_write(bus,0x2282,0));
    assert(theron_v1_scene_cold_bus_write(bus,0x2283,0x40));
    unsigned cycles;
    for (unsigned n=0;cpu->pc!=0xec02;n++) {
        assert(n<5 && theron_v1_syscard_cd_exec_step(bus,cpu,&cycles)==THERON_CD_EXEC_STEP);
        advance(clock,&audio,cycles*3u);
    }
    assert(cpu->a==0 && cpu->x==0xff && cpu->y==0xff && cpu->sp==0xff && cpu->p==0x81);
    assert(theron_v1_native_boot_entry_step(&transport,cpu,&cycles)==THERON_BOOT_ENTRY_JUMP &&
        cpu->pc==0x4000 && cycles==7);
    advance(clock,&audio,cycles*3u);
    main[0]=0x55;
    assert(theron_v1_native_boot_entry_step(&transport,cpu,&cycles)==THERON_BOOT_ENTRY_STEP &&
        cpu->pc==0x4002 && cycles==4 && !main[0] && cpu->p==0x81);
    advance(clock,&audio,cycles*3u);
    assert(theron_v1_native_boot_entry_step(&transport,cpu,&cycles)==THERON_BOOT_ENTRY_READY && !cycles);
    /* This fixture enters after the source CSH; the live reset owner
     * normally supplies the speed. */
    power->reset.speed=THERON_CPU_CLOCK_HIGH;
    power->pad.held=0x91; power->pad.select=1;
    assert(!theron_v1_native_boot_bridge_open_live(power,p,&transport,THERON_CPU_CLOCK_LOW));
    assert(!theron_v1_native_boot_bridge_open_live(power,p,&transport,(TheronV1CpuClockSpeed)99));
    TheronV1NativeBootTransport invalid=transport;
    invalid.active=true;
    assert(!theron_v1_native_boot_bridge_open_live(power,p,&invalid,THERON_CPU_CLOCK_HIGH));
    uint64_t before=drive.now;
    TheronV1NativeBootBridge *bridge=theron_v1_native_boot_bridge_open_live(
        power,p,&transport,THERON_CPU_CLOCK_HIGH);
    assert(bridge);
    TheronV1NativeColdStage2 *out=theron_v1_native_boot_bridge_stage(bridge);
    assert(!power->line.bound && clock->faulted && out->runtime.line.master.elapsed_master==before);
    assert(out->runtime.line.cd==&drive && out->runtime.host.cpu.pc==0x4002);
    assert(theron_v1_native_boot_bridge_pad(bridge)==&out->runtime.pad);
    assert(out->runtime.pad_attached && out->runtime.pad.held==0x91 && out->runtime.pad.select==1);
    assert(out->runtime.audio.audio==&audio);
    assert(theron_v1_scene_cold_bus_write(&out->runtime.host.bus,0x180b,2));
    uint8_t dma;
    assert(theron_v1_scene_cold_bus_read(&out->runtime.host.bus,0x180b,&dma) && dma==2);
    TheronV1BootBridgeResult step=theron_v1_native_boot_bridge_step(bridge,32);
    assert(step==THERON_BOOT_BRIDGE_STEP || step==THERON_BOOT_BRIDGE_FRAME);
    assert(drive.now>before && out->runtime.line.master.elapsed_master==drive.now);
    theron_v1_native_boot_bridge_close(bridge);
    theron_v1_cd_media_close(m19); theron_v1_cd_media_close(m2);
    free(power); free(t2); free(t19); free(p); free(main); free(cd); free(vdc);
    return 0;
}
