#include "theron_v1_native_power_machine.h"
#include "theron_v1_native_boot_bridge.h"
#include "theron_v1_host_physical_pad.h"
#include "theron_v1_host_pad_adapter.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t irq_mask,irq_status;
static bool read_io(void *c,uint32_t a,uint8_t *v)
{ (void)c; if (a<0x1fe000u || a>0x1fffffu) return false;
  *v=a==0x1ff402u ? irq_mask : a==0x1ff403u ? irq_status : 0; return true; }
static uint32_t last_write_address;
static uint8_t last_write_value;
static bool write_io(void *c,uint32_t a,uint8_t v)
{ (void)c; last_write_address=a; last_write_value=v; return true; }
static bool scan(void *c,TheronV1HostScanEvent e,unsigned l,int f)
{ (void)c; (void)e; (void)l; (void)f; return true; }
/* Advance only the hardware clock in bounded batches. Drain audio debt
 * and acknowledge display frames at their explicit boundaries. */
static void advance_hardware(TheronV1NativePowerOn *o,uint64_t target)
{
    while (o->line.master.elapsed_master<target) {
        uint64_t ticks=target-o->line.master.elapsed_master;
        if (ticks>10000u) ticks=10000u;
        uint64_t used=0;
        TheronV1HostAudioClockResult r=theron_v1_host_audio_clock_advance(
            &o->audio,ticks,200,&used);
        assert(r==THERON_V1_CLOCK_BRIDGE_ADVANCED || r==THERON_V1_CLOCK_BRIDGE_FRAME);
        assert(used);
        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2]={0};
        while (o->audio.audio->pending)
            assert(theron_v1_adpcm_schedule_mix(o->audio.audio,stereo,THERON_V1_ADPCM_MIX_MAX));
        if (r==THERON_V1_CLOCK_BRIDGE_FRAME)
            assert(theron_v1_host_audio_clock_next_frame(&o->audio));
    }
}
static bool speed_change(void *context,bool high)
{ (void)context; (void)high; return true; }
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
    if (!getenv("THERON_TEST_POWER_COLD")) {
        memcpy(backup,"HUBM",4); backup[4]=0; backup[5]=0x88; backup[6]=0x10; backup[7]=0x80;
    }
    TheronV1SceneColdBusStorage storage={main,8192,cd,262144,backup,sizeof backup,
        NULL,0,read_io,write_io,NULL};
    uint8_t control=0;
    TheronV1VdcDisplayClock display={0};
    TheronV1VcePalettePorts vce={0};
    TheronV1AdpcmSchedule audio={0};
    theron_v1_vdc_device_init(vdc); theron_v1_vce_palette_init(&vce);
    main[0xf3]=0;
    if (!getenv("THERON_TEST_POWER_COLD")) {
    vdc->ports.registers[5]=0x80; vdc->ports.registers[0x0b]=1;
    vdc->ports.registers[0x0d]=1; vdc->ports.registers[0x0c]=0x2302;
    vdc->ports.registers[0x0e]=0xe2; vdc->vram[0]=4;
    for (unsigned i=0x2000;i<0x2200;i++) vdc->vram[i]=0x55;
    }
    assert(theron_v1_vdc_display_frame_begin(&display,vdc));
    assert(theron_v1_adpcm_schedule_init(&audio,44100));


    TheronV1CdMedia *m2=theron_v1_cd_media_open(t2,n2,argv[2]);
    TheronV1CdMedia *m19=theron_v1_cd_media_open_track19(t19,n19,argv[4]);
    TheronV1CdDrive drive={0};
    assert(m2 && m19 && theron_v1_cd_drive_bind_disc(&drive,m2,m19,&toc));
    TheronV1NativePowerOn *owner=calloc(1,sizeof *owner); assert(owner);
    assert(!theron_v1_native_power_on_bind(owner,&storage,NULL,&display,&vce,&control,&audio,scan,NULL));
    memset(cd,0xa5,262144); /* Detect power-on clear of caller backing. */
    assert(theron_v1_native_power_on_bind(owner,&storage,&drive,&display,&vce,&control,&audio,scan,NULL));
    /* Backing storage alone does not establish a source byte. */
    uint8_t unknown, saved_mpr=owner->bus.mpr[1];
    assert(owner->bus.validity==&owner->validity);
    assert(owner->bus.cd_power_initialized);
    for (unsigned i=0;i<262144u;i++) assert(cd[i]==0);
    uint8_t power_bank=owner->bus.mpr[4],power_value=0xff;
    assert(theron_v1_scene_cold_bus_set_mpr(&owner->bus,4,0x69));
    assert(theron_v1_scene_cold_bus_read(&owner->bus,0x8b85,&power_value) && !power_value);
    assert(theron_v1_scene_cold_bus_set_mpr(&owner->bus,4,power_bank));
    assert(theron_v1_scene_cold_bus_set_mpr(&owner->bus,1,0xf8));
    assert(!theron_v1_scene_cold_bus_read(&owner->bus,0x2926,&unknown));
    assert(!theron_v1_scene_cold_bus_read(&owner->bus,0x2e20,&unknown));
    assert(theron_v1_scene_cold_bus_set_mpr(&owner->bus,1,saved_mpr));
    TheronV1HucTimer timer;
    theron_v1_huc_timer_init(&timer);
    assert(theron_v1_native_power_on_attach_timer(owner,&timer));
    assert(!theron_v1_native_power_on_attach_timer(owner,&timer));
    assert(owner->cpu.pc==0xe0f3 && owner->line.cd==&drive);
    /* Host samples reach the same physical port used by the power CPU.
     * Restore mapping and pad state before advancing the source machine. */
    TheronV1ScenePhysicalPad *pad=theron_v1_native_power_on_pad(owner);
    assert(pad && !theron_v1_native_power_on_pad(NULL));
    uint8_t original_mpr=owner->bus.mpr[0],value;
    assert(theron_v1_scene_cold_bus_set_mpr(&owner->bus,0,0xff));
    assert(theron_v1_host_physical_pad_publish(pad,THERON_PAD_I|THERON_PAD_LEFT,true));
    assert(theron_v1_scene_cold_bus_write(&owner->bus,0x1000,0));
    assert(theron_v1_scene_cold_bus_read(&owner->bus,0x1000,&value) && (value&15)==14);
    /* SEL+CLR resets the multitap index while selecting the high nibble. */
    assert(theron_v1_scene_cold_bus_write(&owner->bus,0x1000,3));
    assert(theron_v1_scene_cold_bus_read(&owner->bus,0x1000,&value) && (value&15)==7);
    assert(theron_v1_host_physical_pad_publish(pad,0,false));
    assert(theron_v1_scene_cold_bus_read(&owner->bus,0x1000,&value) && (value&15)==15);
    pad->select=0; pad->read_index=0;
    assert(theron_v1_scene_cold_bus_set_mpr(&owner->bus,0,original_mpr));
    if (getenv("THERON_TEST_POWER_HANDOFF")) {
        /* An original bootstrap byte verifies live CD writes survive handoff. */
        uint8_t saved_bank=owner->bus.mpr[4],written=p->scene_cold_bootstrap.bytes[0];
        assert(theron_v1_scene_cold_bus_set_mpr(&owner->bus,4,0x69));
        assert(theron_v1_scene_cold_bus_write(&owner->bus,0x8b85,written));
        assert(theron_v1_scene_cold_bus_set_mpr(&owner->bus,4,saved_bank));
        /* Supply the authenticated loaded boundary to test peripheral ownership
         * across the handoff independently of the boot sequence. */
        const uint8_t mapping[]={0xff,0xf8,0x80,0x81,0x82,0x83,0x84,0};
        for (unsigned i=0;i<8;i++)
            assert(theron_v1_scene_cold_bus_set_mpr(&owner->bus,i,mapping[i]));
        memcpy(cd+24u*8192u,p->scene_cold_bootstrap.bytes,sizeof p->scene_cold_bootstrap.bytes);
        owner->cpu.pc=0x4002;
        uint64_t used=0;
        assert(theron_v1_host_audio_clock_advance(&owner->audio,900,1,&used)
            ==THERON_V1_CLOCK_BRIDGE_ADVANCED && used==900);
        TheronV1NativeColdStage2 *out=calloc(1,sizeof *out); assert(out);
        assert(theron_v1_native_power_on_stage2_handoff(owner,out,p,speed_change,NULL,
            THERON_CPU_CLOCK_HIGH));
        assert(owner->handed_off && !theron_v1_native_power_on_pad(owner));
        TheronV1CpuIrqSample sample;
        assert(!theron_v1_native_power_on_irq_sample(owner,0,&sample));
        assert(out->runtime.line.timer==&timer &&
            out->runtime.line.adpcm_dma==&owner->adpcm_bus);
        TheronV1SceneColdMappedBus *bus=&out->runtime.host.bus;
        uint8_t v=0, bank=bus->mpr[4];
        assert(bus->cd_power_initialized);
        assert(theron_v1_scene_cold_bus_set_mpr(bus,4,0x69));
        assert(theron_v1_scene_cold_bus_read(bus,0x8b85,&v) && v==written);
        assert(theron_v1_scene_cold_bus_set_mpr(bus,4,bank));
        assert(theron_v1_scene_cold_bus_write(bus,0x1402,5));
        assert(theron_v1_scene_cold_bus_read(bus,0x1402,&v) && v==5);
        assert(theron_v1_scene_cold_bus_write(bus,0x180b,2));
        assert(theron_v1_scene_cold_bus_read(bus,0x180b,&v) && v==2);
        assert(theron_v1_scene_cold_bus_write(bus,0x180a,0x5a));
        assert(owner->adpcm_bus.write_due>900);
        assert(theron_v1_host_audio_clock_advance(&out->runtime.audio,300,1,&used)
            ==THERON_V1_CLOCK_BRIDGE_ADVANCED && used==300);
        assert(theron_v1_adpcm_read(&owner->adpcm_device,0,&v,1) && v==0x5a);
        assert(theron_v1_scene_cold_bus_write(bus,0x180b,0));
        free(out); free(owner); theron_v1_cd_media_close(m19); theron_v1_cd_media_close(m2);
        free(t2); free(t19); free(p); free(main); free(cd); free(vdc); return 0;
    }
    if (getenv("THERON_TEST_POWER_SCANOUT")) {
        Theron_V1_Viewport viewport={0};
        viewport.initialized=1;
        viewport.fb.data=malloc(1); assert(viewport.fb.data);
        viewport.fb.w=viewport.fb.h=viewport.fb.stride=1;
        uint8_t *old_fb=viewport.fb.data;
        uint16_t bg_y=0;
        uint32_t pixels[32];
        TheronV1HostScanout input={.viewport=&viewport,.vce=&vce,.vce_control=&control,
            .background_y=&bg_y,.staging_rgba=pixels,.stride=16,.capacity=32,
            .width=16,.height=2};
        TheronV1NativePowerMachine machine={0};
        assert(theron_v1_native_power_machine_bind(&machine,owner));
        assert(theron_v1_native_power_on_scanout_begin(owner,&input));
        assert(!theron_v1_native_power_on_scanout_begin(owner,&input));
        assert(!theron_v1_native_power_on_scanout_finish(owner));
        assert(theron_v1_native_power_on_scanout_abort(owner));
        assert(owner->line.callback==scan && !owner->line.context);
        assert(theron_v1_native_power_on_scanout_begin(owner,&input));
        uint64_t used=0;
        assert(theron_v1_host_audio_clock_advance(&owner->audio,263u*1365u,300,&used)
            ==THERON_V1_CLOCK_BRIDGE_FRAME);
        assert(used && viewport.fb.data==old_fb);
        assert(!theron_v1_native_power_machine_next_frame(&machine));
        assert(theron_v1_native_power_on_scanout_finish(owner));
        assert(viewport.native_vdc_frame_ready && viewport.fb.w==16 && viewport.fb.h==2);
        assert(owner->line.callback==scan && !owner->line.context);
        assert(theron_v1_native_power_machine_next_frame(&machine));
        free(viewport.fb.data); free(owner); theron_v1_cd_media_close(m19); theron_v1_cd_media_close(m2);
        free(t2); free(t19); free(p); free(main); free(cd); free(vdc); return 0;
    }
    if (getenv("THERON_TEST_POWER_COLD")) {
        TheronV1NativePowerMachine machine={0};
        assert(theron_v1_native_power_machine_bind(&machine,owner));
        if (getenv("THERON_TEST_POWER_AUTO_RUN")) {
            assert(theron_v1_native_power_machine_enable_direct_start(&machine));
            assert(!theron_v1_native_power_machine_enable_direct_start(&machine));
        }
        unsigned frames=0;
        bool palette_return=false, irq_restore=false, sent_run=false, reset_clear_seen=false;
        for (unsigned j=0;;j++) {
            if (owner->cpu.pc==0xcb22u) {
                uint8_t counter,tile;
                assert(theron_v1_scene_cold_bus_read(&owner->bus,0x2926,&counter) && !counter);
                assert(theron_v1_scene_cold_bus_read(&owner->bus,0x2e20,&tile) && !tile);
                reset_clear_seen=true;
            }
            palette_return |= owner->cpu.pc==0xe578 || owner->cpu.pc==0xe5d6;
            irq_restore |= owner->cpu.pc==0xe8e2;
            if (j==4999999) {
                uint8_t f3=0,f5=0;
                theron_v1_scene_cold_bus_read(&owner->bus,0x20f3,&f3);
                theron_v1_scene_cold_bus_read(&owner->bus,0x20f5,&f5);
                fprintf(stderr,"cold limit pc=%04x p=%02x f3=%02x f5=%02x mask=%02x status=%02x irq=%d reg5=%04x frames=%u\n",
                    owner->cpu.pc,owner->cpu.p,f3,f5,owner->irq_disable_mask,display.status,
                    display.irq_asserted,vdc->ports.registers[5],frames);
            }
            assert(j<5000000);
            if (getenv("THERON_TEST_POWER_AUTO_RUN")) {
                sent_run=machine.direct_start_phase==2;
            } else if (!sent_run && !machine.splash_phase && owner->cpu.pc==0xc8c4) {
                /* Publish Run through the physical pad. IRQ scanning owns
                 * the resulting $222D edge. */
                assert(theron_v1_host_physical_pad_publish(pad,
                    getenv("THERON_TEST_POWER_SELECT") ? THERON_PAD_SELECT : THERON_PAD_RUN,true));
                sent_run=true;
            }
            static bool injected,shadow_seen;
            static TheronV1ColdCpu saved;
            if (getenv("THERON_TEST_POWER_UI_IRQ") && !injected && machine.splash_phase==4 &&
                machine.splash_opaque.a_unknown && !machine.splash_remaining &&
                machine.sample_due) {
                saved=owner->cpu;
                display.irq_asserted=true;
                injected=true;
            }
            if (machine.splash_irq_shadow) shadow_seen=true;
            if (injected && shadow_seen && !machine.splash_irq_shadow &&
                !machine.irq.entered) {
                assert(owner->cpu.pc==saved.pc && owner->cpu.a==saved.a &&
                    owner->cpu.p==saved.p && owner->cpu.sp==saved.sp);
                assert(machine.splash_opaque.a_unknown);
                free(owner); theron_v1_cd_media_close(m19); theron_v1_cd_media_close(m2);
                free(t2); free(t19); free(p); free(main); free(cd); free(vdc); return 0;
            }
            TheronV1PowerMachineResult mr=theron_v1_native_power_machine_step(&machine,200);
            if (mr==THERON_POWER_MACHINE_BOUNDARY) {
                assert(frames>0 && palette_return && irq_restore && reset_clear_seen);
                {
                    assert(!getenv("THERON_TEST_POWER_UI_IRQ"));
                    uint8_t flag=0;
                    if (getenv("THERON_TEST_POWER_AUTO_RUN"))
                        assert(machine.direct_start_phase==2 && !(pad->held&THERON_PAD_RUN));
                    assert(sent_run && !machine.splash_phase && !machine.vector &&
                        owner->cpu.pc==(getenv("THERON_TEST_POWER_SELECT") ? 0xe10f : 0x4002));
                    assert(theron_v1_scene_cold_bus_read(&owner->bus,0x20f3,&flag) && (flag&0x80u));
                    if (!getenv("THERON_TEST_POWER_SELECT")) {
                        uint8_t byte;
                        assert(owner->cpu.sp==0xff);
                        for (unsigned page=2;page<=6;page++)
                            assert(owner->bus.mpr[page]==0x80u+page-2u);
                        assert(theron_v1_scene_cold_bus_read(&owner->bus,0x2000,&byte) && !byte);
                        unsigned sectors=(strcmp(argv[2],THERON_TRACK02_MD5_JP_BIN)==0 ||
                            strcmp(argv[2],THERON_TRACK02_MD5_JP_ISO)==0) ? 3u : 4u;
                        for (unsigned sector=0;sector<sectors;sector++) {
                            uint8_t data[2048];
                            assert(theron_v1_cd_media_read_sector(m2,0x3a3u+sector,data));
                            for (unsigned j=0;j<2048;j++) {
                                assert(theron_v1_scene_cold_bus_read(&owner->bus,
                                    (uint16_t)(0x4000u+sector*2048u+j),&byte) && byte==data[j]);
                            }
                        }
                        for (unsigned j=0;j<4096;j++) {
                            assert(theron_v1_scene_cold_bus_read(&owner->bus,(uint16_t)(0x2800u+j),&byte));
                            assert(byte==t2[(n2==6596608u ? 0u : (strcmp(argv[2],THERON_TRACK02_MD5_JP_BIN)==0 ? 224u : 225u))* (n2==6596608u ? 2048u : 2352u) +
                                (j/2048u)*(n2==6596608u ? 2048u : 2352u) +
                                (n2==6596608u ? 0u : 16u) + j%2048u]);
                        }
                        uint8_t track,lo,mid,hi;
                        assert(theron_v1_scene_cold_bus_read(&owner->bus,0x2269,&track) && track==2);
                        assert(theron_v1_scene_cold_bus_read(&owner->bus,0x2274,&hi));
                        assert(theron_v1_scene_cold_bus_read(&owner->bus,0x2275,&mid));
                        assert(theron_v1_scene_cold_bus_read(&owner->bus,0x2276,&lo));
                        assert((((uint32_t)hi<<16)|((uint32_t)mid<<8)|lo)==toc.tracks[1].start_lba);
                    }
                    assert(!machine.splash_opaque.a_unknown && !machine.splash_opaque.nz_unknown);
                    assert(vdc->unavailable_words>=0x1000u);
                    if (!getenv("THERON_TEST_POWER_SELECT")) {
                        uint8_t counter_before,tile_before,counter_after,tile_after;
                        assert(theron_v1_scene_cold_bus_read(&owner->bus,0x2926,&counter_before));
                        assert(theron_v1_scene_cold_bus_read(&owner->bus,0x2e20,&tile_before));
                        p->scene_cold_bootstrap.bytes[1234]^=1u;
                        assert(!theron_v1_native_boot_bridge_open_power(&machine,p));
                        assert(!owner->handed_off);
                        p->scene_cold_bootstrap.bytes[1234]^=1u;
                        TheronV1NativeBootBridge *bridge=
                            theron_v1_native_boot_bridge_open_power(&machine,p);
                        assert(bridge);
                        TheronV1NativeColdStage2 *out=theron_v1_native_boot_bridge_stage(bridge);
                        assert(owner->handed_off && out->runtime.host.cpu.pc==0x4002);
                        assert(out->runtime.host.bus.validity==&owner->validity);
                        assert(theron_v1_scene_cold_bus_read(&out->runtime.host.bus,0x2926,&counter_after) &&
                            counter_after==counter_before);
                        assert(theron_v1_scene_cold_bus_read(&out->runtime.host.bus,0x2e20,&tile_after) &&
                            tile_after==tile_before);
                        assert(out->runtime.line.master.elapsed_master==drive.now);
                        assert(theron_v1_native_boot_bridge_enable_game_sources(bridge,t2,n2,argv[2]));
                        bool frame=false;
                        for (unsigned j=0;j<2000000u && !frame;j++) {
                            TheronV1BootBridgeResult br=theron_v1_native_boot_bridge_step(bridge,200);
                            if (br!=THERON_BOOT_BRIDGE_STEP && br!=THERON_BOOT_BRIDGE_FRAME)
                                fprintf(stderr,"live bridge result=%d pc=%04x vector=%04x step=%u\n",
                                    br,out->runtime.host.cpu.pc,
                                    theron_v1_native_boot_bridge_vector(bridge),j);
                            assert(br==THERON_BOOT_BRIDGE_STEP || br==THERON_BOOT_BRIDGE_FRAME);
                            frame=br==THERON_BOOT_BRIDGE_FRAME;
                            int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
                            while (audio.pending)
                                assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
                        }
                        assert(frame && theron_v1_native_boot_bridge_next_frame(bridge));
                        theron_v1_native_boot_bridge_close(bridge);
                        free(owner); theron_v1_cd_media_close(m19);
                        theron_v1_cd_media_close(m2);
                        free(t2); free(t19); free(p); free(main); free(cd); free(vdc);
                        return 0;
                    }
                }
                break;
            }
            if (mr==THERON_POWER_MACHINE_BLOCKED) {
                /* Long source polling loops can fill the audio queue
                 * before a display frame. Drain and retry the same step. */
                int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2]={0};
                assert(audio.pending);
                while (audio.pending)
                    assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
                continue;
            }
            if (mr==THERON_POWER_MACHINE_FRAME) {
                frames++;
                int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2]={0};
                while (audio.pending) {
                    size_t consumed=theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX);
                    assert(consumed);
                }
                assert(theron_v1_native_power_machine_next_frame(&machine));
            } else {
                if (mr!=THERON_POWER_MACHINE_STEP)
                    fprintf(stderr,"cold failure result=%d pc=%04x phase=%u vector=%04x frames=%u step=%u\n",
                        mr,owner->cpu.pc,machine.phase,machine.vector,frames,j);
                assert(mr==THERON_POWER_MACHINE_STEP);
            }
        }
        /* Optional offline verification against the authentic VCE capture.
         * The capture is never required by the runtime. */
        const char *capture_path=getenv("THERON_TEST_RESET_VCE_CAPTURE");
        if (capture_path) {
            size_t capture_size=0;
            uint8_t *capture=load(capture_path,&capture_size);
            assert(capture_size==1024);
            for (unsigned i=0;i<64;i++) {
                uint16_t color=(uint16_t)(capture[2*i]|((uint16_t)capture[2*i+1]<<8));
                assert(color<512 && vce.colors[i]==color && vce.colors[256+i]==color);
            }
            free(capture);
        }
        /* Exercise both source palette entries with live RAM operands.
         * The natural cold path above supplies the initial machine state. */
        for (unsigned alt=0;alt<2;alt++) for (unsigned second=0;second<2;second++) {
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x2220,0x00));
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x2221,0x23));
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x2222,second ? 0 : 1));
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x2223,0x00));
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x2224,0x24));
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x2225,second ? 2 : 0));
            for (unsigned j=0;j<64;j++) {
                assert(theron_v1_scene_cold_bus_write(&owner->bus,(uint16_t)(0x2300u+j),j&1u ? 1 : 0x55));
                assert(theron_v1_scene_cold_bus_write(&owner->bus,(uint16_t)(0x2400u+j),j&1u ? 1 : 0x55));
            }
            uint8_t original_sp=owner->cpu.sp;
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x2100u|owner->cpu.sp,0xe8));
            --owner->cpu.sp;
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x2100u|owner->cpu.sp,0xa4));
            --owner->cpu.sp;
            owner->cpu.pc=alt ? 0xe579 : 0xe515;
            TheronV1NativeResetIrqEntry entry={.entered=true};
            int result=0;
            for (unsigned j=0;!result && owner->cpu.pc!=0xe8a5;j++) {
                assert(j<240);
                if (owner->line.between_frames)
                    assert(theron_v1_native_reset_timed_next_frame(&owner->reset));
                result=theron_v1_native_reset_irq1_step(owner,&entry,200);
                assert(result>=0);
            }
            assert(owner->cpu.pc==0xe8a5 && owner->cpu.sp==original_sp);
            uint8_t v;
            assert(theron_v1_scene_cold_bus_read(&owner->bus,0x2286,&v) && v==(alt ? 0x73 : 0xe3));
            assert(theron_v1_scene_cold_bus_read(&owner->bus,0x2287,&v) && v==0);
            assert(theron_v1_scene_cold_bus_read(&owner->bus,0x2288,&v) && v==(second ? 0x24 : 0x23));
            assert(theron_v1_scene_cold_bus_read(&owner->bus,0x228b,&v) && v==(second ? 0x40 : 0x20));
            if (!alt) assert(vce.colors[second ? 0x100 : 0]==0x155);
        }
        assert(owner->line.master.elapsed_master==drive.now);
        free(owner); theron_v1_cd_media_close(m19); theron_v1_cd_media_close(m2);
        free(t2); free(t19); free(p); free(main); free(cd); free(vdc); return 0;
    }
    unsigned irq=0;
    for (unsigned i=0;i<60000;i++) {
        if (getenv("THERON_TEST_POWER_CD_CLEAR") && owner->cpu.pc==0xcb26) {
            drive.port2=0x40; drive.irq_flags=0x40;
            TheronV1NativePowerMachine machine={0};
            assert(theron_v1_native_power_machine_bind(&machine,owner));
            bool entered=false,cleared=false;
            for (unsigned j=0;;j++) {
                assert(j<1000);
                if (owner->cpu.pc==0xe742 && !cleared) {
                    drive.irq_flags=0;
                    cleared=true;
                }
                TheronV1PowerMachineResult mr=theron_v1_native_power_machine_step(&machine,200);
                if (machine.vector==0xfff6) entered=true;
                if (entered && owner->cpu.pc==0xcb64 && !machine.restore_remaining) break;
                if (mr==THERON_POWER_MACHINE_FRAME)
                    assert(theron_v1_native_power_machine_next_frame(&machine));
                else assert(mr==THERON_POWER_MACHINE_STEP);
            }
            assert(entered && cleared && !theron_v1_cd_drive_irq_pending(&drive));
            assert(owner->line.master.elapsed_master==drive.now);
            free(owner); theron_v1_cd_media_close(m19); theron_v1_cd_media_close(m2);
            free(t2); free(t19); free(p); free(main); free(cd); free(vdc); return 0;
        }
        if (getenv("THERON_TEST_POWER_CD") && owner->cpu.pc==0xcb26) {
            drive.port2=0x40; drive.irq_flags=0x40;
            TheronV1NativePowerMachine machine={0};
            assert(theron_v1_native_power_machine_bind(&machine,owner));
            bool entered=false;
            for (unsigned j=0;;j++) {
                assert(j<1000);
                TheronV1PowerMachineResult mr=theron_v1_native_power_machine_step(&machine,200);
                if (machine.vector==0xfff6) {
                    entered=true;
                    assert(owner->reset.reset.irq_pc==0xcb64);
                }
                if (entered && owner->cpu.pc==0xe7c0) break;
                if (mr==THERON_POWER_MACHINE_FRAME)
                    assert(theron_v1_native_power_machine_next_frame(&machine));
                else assert(mr==THERON_POWER_MACHINE_STEP);
            }
            uint8_t value;
            assert(entered && owner->cpu.pc==0xe7c0 && !(owner->cpu.p&4u));
            assert(theron_v1_scene_cold_bus_read(&owner->bus,0x20f2,&value) && !(value&0x40));
            const uint16_t starts[]={0xe7b6,0xe7c8,0xe830,0xe845};
            const uint16_t ends[]={0xe7c0,0xe7d2,0xe83a,0xe853};
            const uint8_t masks[]={0x40,0x20,0x10,0x0c};
            const uint8_t flags[]={0x40,0x20,0x10,0x08};
            for (unsigned k=0;k<4;k++) {
                owner->cpu.pc=starts[k]; drive.port2=0x7f;
                assert(theron_v1_scene_cold_bus_write(&owner->bus,0x20f2,0x7f));
                uint64_t remaining=0;
                for (unsigned j=0;owner->cpu.pc!=ends[k];j++) {
                    assert(j<20);
                    TheronV1PowerTimerResult sr=theron_v1_native_reset_irq2_step(owner,&remaining,200);
                    if (sr==THERON_POWER_TIMER_FRAME)
                        assert(theron_v1_native_reset_timed_next_frame(&owner->reset));
                    else assert(sr==THERON_POWER_TIMER_STEP);
                }
                assert(!remaining && drive.port2==(uint8_t)(0x7f&~masks[k]));
                assert(theron_v1_scene_cold_bus_read(&owner->bus,0x20f2,&value) &&
                    value==(uint8_t)(0x7f&~flags[k]));
                if (k==0) {
                    assert(theron_v1_native_reset_irq2_step(owner,&remaining,200)==THERON_POWER_TIMER_STEP);
                    assert(owner->cpu.pc==0xe7c2);
                } else {
                    assert(theron_v1_native_reset_irq2_step(owner,&remaining,200)==THERON_POWER_TIMER_BOUNDARY);
                }
            }
            /* CLI's previous P delays acceptance for one instruction. */
            owner->cpu.pc=0xe7c0;
            drive.irq_flags=0;
            uint64_t remaining=0;
            timer.irq_pending=true;
            assert(theron_v1_native_reset_irq2_cd_step(owner,&remaining,200,4)==THERON_POWER_TIMER_STEP);
            assert(owner->cpu.pc==0xe7c2 && owner->cpu.a==2 && !remaining);
            assert(theron_v1_native_reset_irq2_cd_step(owner,&remaining,200,owner->cpu.p)==THERON_POWER_TIMER_BOUNDARY);
            assert(owner->cpu.pc==0xe7c2 && !remaining);
            theron_v1_huc_timer_ack(&timer);
            assert(theron_v1_native_reset_irq2_cd_step(owner,&remaining,200,owner->cpu.p)==THERON_POWER_TIMER_STEP);
            assert(owner->cpu.pc==0xe7c5 && owner->adpcm_dma==2);
            assert(theron_v1_scene_cold_bus_read(&owner->bus,0x180b,&value) && value==2);
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x180d,0x80));
            assert(theron_v1_scene_cold_bus_read(&owner->bus,0x180d,&value) && value==0);
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x180d,0x45));
            assert(theron_v1_scene_cold_bus_read(&owner->bus,0x180d,&value) && value==0x45);
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x180d,0x20));
            assert(theron_v1_scene_cold_bus_read(&owner->bus,0x180d,&value) && (value&0x20));
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x180d,0x80));
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x180d,0x02));
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x1808,0x34));
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x1809,0x12));
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x180d,0));
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x180d,3));
            assert(theron_v1_native_power_on_adpcm_device(owner)==&owner->adpcm_device);
            /* Read real sector bytes through the CD handshake and DMA them
             * into the native ADPCM RAM. */
            assert(theron_v1_cd_drive_bind_disc(&drive,m2,m19,&toc));
            drive.now=owner->line.master.elapsed_master;
            uint32_t lba=toc.tracks[1].start_lba;
            uint8_t cmd[]={8,(uint8_t)(lba>>16),(uint8_t)(lba>>8),(uint8_t)lba,1,0};
            assert(theron_v1_cd_drive_write(&drive,0x1ff801,0x81));
            assert(theron_v1_cd_drive_write(&drive,0x1ff800,0));
            for (unsigned j=0;j<sizeof cmd;j++) {
                assert(theron_v1_cd_drive_write(&drive,0x1ff801,cmd[j]));
                assert(theron_v1_cd_drive_write(&drive,0x1ff802,0xe0));
                assert(theron_v1_cd_drive_write(&drive,0x1ff802,0x60));
            }
            assert(drive.sector_pending);
            advance_hardware(owner,drive.sector_due);
            assert(owner->adpcm_bus.write_pending && drive.ack);
            uint64_t due=owner->adpcm_bus.write_due;
            assert(due>drive.now && due==drive.ack_due);
            advance_hardware(owner,due-1u);
            uint8_t bytes[2],sector[2048];
            assert(!theron_v1_adpcm_read(&owner->adpcm_device,0x1234,bytes,1));
            advance_hardware(owner,due);
            assert(owner->adpcm_bus.write_pending && drive.ack);
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x180b,0));
            advance_hardware(owner,owner->adpcm_bus.write_due);
            assert(theron_v1_adpcm_read(&owner->adpcm_device,0x1234,bytes,2));
            assert(theron_v1_cd_media_read_sector(m2,0,sector));
            assert(bytes[0]==sector[0] && bytes[1]==sector[1]);
            assert(!owner->adpcm_bus.write_pending && !drive.ack && drive.req);
            assert(owner->adpcm_bus.half);
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x1802,4));
            TheronV1CpuIrqSample sample;
            assert(theron_v1_native_power_on_irq_sample(owner,owner->cpu.p,&sample) && (sample.pending&1));
            /* CPU reads return the previous latch and complete after the
             * same RAM latency. */
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x180d,0x0c));
            assert(theron_v1_scene_cold_bus_read(&owner->bus,0x180a,&value) && value==0);
            assert(theron_v1_scene_cold_bus_read(&owner->bus,0x180c,&value) && (value&0x80));
            advance_hardware(owner,owner->adpcm_bus.read_due);
            assert(theron_v1_scene_cold_bus_read(&owner->bus,0x180a,&value) && value==sector[0]);
            advance_hardware(owner,owner->adpcm_bus.read_due);
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x180a,sector[1]));
            uint64_t write_due=owner->adpcm_bus.write_due;
            advance_hardware(owner,write_due);
            assert(theron_v1_adpcm_read(&owner->adpcm_device,0x1236,bytes,1) && bytes[0]==sector[1]);
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x180b,2));
            advance_hardware(owner,drive.now+120000u);
            assert(drive.phase==THERON_CD_STATUS && !(owner->adpcm_dma&3u));
            /* Register playback uses the same authenticated bytes and
             * predictor, with a master-clock divider and no host-drain
             * dependency. */
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x180d,0x80));
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x1808,2));
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x1809,0));
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x180d,0x10));
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x180d,0));
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x1808,0x34));
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x1809,0x12));
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x180d,0x0c));
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x180e,0x0e));
            Theron_V1_AdpcmDevice expected=owner->adpcm_device;
            int16_t predictor;
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x180d,0x6c));
            uint64_t first=owner->adpcm_bus.sample_due;
            advance_hardware(owner,first-1u);
            assert(owner->adpcm_device.predictor==expected.predictor);
            advance_hardware(owner,first);
            assert(theron_v1_adpcm_decode_nibble(&expected,sector[0]>>4,&predictor));
            assert(owner->adpcm_device.predictor==predictor && owner->adpcm_device.busy);
            advance_hardware(owner,owner->adpcm_bus.sample_due);
            assert(theron_v1_adpcm_decode_nibble(&expected,sector[0]&15u,&predictor));
            assert(owner->adpcm_device.predictor==predictor);
            advance_hardware(owner,owner->adpcm_bus.sample_due);
            assert(theron_v1_adpcm_decode_nibble(&expected,sector[1]>>4,&predictor));
            assert(owner->adpcm_device.predictor==predictor && !owner->adpcm_device.busy &&
                owner->adpcm_bus.end);
            /* Without no-repeat, the address continues past the length. */
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x180d,0));
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x180d,0x0c));
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x180e,0x0f));
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x180d,0x2c));
            for (unsigned j=0;j<3;j++) advance_hardware(owner,owner->adpcm_bus.sample_due);
            assert(owner->adpcm_device.busy && owner->adpcm_bus.end &&
                owner->adpcm_bus.read_address==0x1236);
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x180d,0x0c));
            assert(!owner->adpcm_device.busy);
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x180d,0));
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x180d,0x1c));
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x180d,0x3c));
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x180f,0x0e));
            uint64_t remaining_ticks=25000;
            while (remaining_ticks) {
                uint64_t used=0;
                TheronV1HostAudioClockResult cr=theron_v1_host_audio_clock_advance(
                    &owner->audio,remaining_ticks,200,&used);
                assert(used && used<=remaining_ticks);
                remaining_ticks-=used;
                if (cr==THERON_V1_CLOCK_BRIDGE_FRAME)
                    assert(theron_v1_host_audio_clock_next_frame(&owner->audio));
                else assert(cr==THERON_V1_CLOCK_BRIDGE_ADVANCED);
            }
            int16_t predicted=owner->adpcm_device.predictor;
            int16_t pcm[THERON_V1_ADPCM_MIX_MAX*2]={0};
            size_t frames=theron_v1_adpcm_schedule_mix(&audio,pcm,THERON_V1_ADPCM_MIX_MAX);
            bool audible=false;
            for (size_t j=0;j<frames;j++) {
                assert(pcm[2*j]==pcm[2*j+1]);
                if (pcm[2*j]) audible=true;
            }
            assert(audible && frames && owner->adpcm_device.predictor==predicted);
            uint16_t gain=theron_v1_adpcm_fade_gain(&owner->adpcm_bus,
                owner->adpcm_bus.mix_tick,false);
            assert(gain<30000 && pcm[2*(frames-1)]==
                (int16_t)((int64_t)owner->adpcm_bus.mix_sample*16*gain/30000));
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x180f,0));
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x180d,0x1c));
            /* $180F changes the shared fade target and rate on PCD
             * fader edges. The register keeps its volume on a target
             * switch and restores unity when disabled. */
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x180f,0x0a));
            uint64_t now=owner->line.master.elapsed_master;
            const uint64_t den=UINT64_C(37500)*9217u;
            uint64_t edge=((now*16093u/den+1u)*den+16092u)/16093u;
            assert(theron_v1_adpcm_fade_gain(&owner->adpcm_bus,now,false)==30000);
            advance_hardware(owner,edge);
            assert(theron_v1_adpcm_fade_gain(&owner->adpcm_bus,edge,false)==29995);
            assert(theron_v1_adpcm_fade_gain(&owner->adpcm_bus,edge,true)==30000);
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x180f,0x0c));
            uint64_t edge2=((edge*16093u/den+1u)*den+16092u)/16093u;
            advance_hardware(owner,edge2);
            assert(theron_v1_adpcm_fade_gain(&owner->adpcm_bus,edge2,true)==29983);
            assert(theron_v1_adpcm_fade_gain(&owner->adpcm_bus,edge2,false)==30000);
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x180f,0));
            assert(theron_v1_adpcm_fade_gain(&owner->adpcm_bus,edge2,true)==30000);
            assert(owner->line.master.elapsed_master==drive.now);
            free(owner); theron_v1_cd_media_close(m19); theron_v1_cd_media_close(m2);
            free(t2); free(t19); free(p); free(main); free(cd); free(vdc); return 0;
        }
        if (getenv("THERON_TEST_POWER_TIMER") && owner->cpu.pc==0xcb26) {
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x20e6,1));
            timer.irq_pending=true;
            TheronV1NativePowerMachine machine={0};
            assert(theron_v1_native_power_machine_bind(&machine,owner));
            bool entered=false;
            for (unsigned j=0;;j++) {
                assert(j<1000);
                TheronV1PowerMachineResult mr=theron_v1_native_power_machine_step(&machine,200);
                if (machine.vector==0xfffa) {
                    entered=true;
                    assert(owner->reset.reset.irq_pc==0xcb64);
                }
                if (entered && owner->cpu.pc==0xcb64 && !machine.restore_remaining) break;
                if (mr==THERON_POWER_MACHINE_FRAME)
                    assert(theron_v1_native_power_machine_next_frame(&machine));
                else assert(mr==THERON_POWER_MACHINE_STEP);
            }
            uint8_t value;
            assert(entered && !theron_v1_huc_timer_pending(&timer));
            assert(theron_v1_scene_cold_bus_read(&owner->bus,0x20e6,&value) && value==1);
            assert(owner->line.master.elapsed_master==drive.now);
            free(owner); theron_v1_cd_media_close(m19); theron_v1_cd_media_close(m2);
            free(t2); free(t19); free(p); free(main); free(cd); free(vdc); return 0;
        }
        if (getenv("THERON_TEST_POWER_MACHINE") && owner->cpu.pc==0xcb26) {
                display.status=0x20; display.irq_asserted=true;
                TheronV1NativePowerMachine machine={0};
                assert(theron_v1_native_power_machine_bind(&machine,owner));
                bool saw_irq=false;
                for (unsigned j=0;;j++) {
                    assert(j<120000);
                    TheronV1PowerMachineResult mr=theron_v1_native_power_machine_step(&machine,200);
                    if (machine.phase==1 && !saw_irq) {
                        assert(owner->reset.reset.irq_pc==0xcb64);
                        saw_irq=true;
                    }
                    if (owner->cpu.pc==0xccbd && machine.splash_phase==1) break;
                    if (mr==THERON_POWER_MACHINE_FRAME)
                        assert(theron_v1_native_power_machine_next_frame(&machine));
                    else assert(mr==THERON_POWER_MACHINE_STEP);
                }
                assert(saw_irq);
                assert(owner->cpu.pc==0xccbd && machine.vector==0 &&
                    machine.phase==0 && !owner->reset.reset.irq_window);
                assert(owner->line.master.elapsed_master==drive.now);
                free(owner); theron_v1_cd_media_close(m19); theron_v1_cd_media_close(m2);
                free(t2); free(t19); free(p); free(main); free(cd); free(vdc); return 0;
            }
        if (owner->cpu.pc==0xe3c1) {
            uint8_t value;
            assert(theron_v1_scene_cold_bus_read(&owner->bus,0x2241,&value));
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x2241,(uint8_t)(value+1u)));
        }
        TheronV1NativeResetTimedResult r=theron_v1_native_reset_timed_step(&owner->reset,200);
        if (r==THERON_RESET_TIMED_FRAME) {
            assert(theron_v1_native_reset_timed_next_frame(&owner->reset));
            r=theron_v1_native_reset_timed_drain(&owner->reset,200);
        }
        if (r==THERON_RESET_TIMED_IRQ) {
            if (owner->cpu.pc==0xe3b9) {
                TheronV1CpuIrqSample sample;
                assert(theron_v1_native_power_on_irq_sample(owner,owner->cpu.p,&sample));
                assert(!theron_v1_cpu_irq_vector(sample));
                assert(theron_v1_native_reset_irq_resume(&owner->reset.reset,sample));
                continue;
            }
            uint16_t vector;
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x0c00,0x35));
            assert(timer.load==0x35);
            display.irq_asserted=true;
            timer.irq_pending=true;
            uint8_t status;
            assert(theron_v1_scene_cold_bus_read(&owner->bus,0x1403,&status) && (status&7u)==6u);
            assert(theron_v1_huc_timer_pending(&timer));
            assert(theron_v1_native_power_on_irq_resume(owner,owner->cpu.p,&vector)==THERON_POWER_IRQ_HANDLER);
            assert(vector==0xfffa && owner->reset.reset.irq_window);
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x1403,0));
            assert(!theron_v1_huc_timer_pending(&timer));
            assert(theron_v1_native_power_on_irq_resume(owner,owner->cpu.p,&vector)==THERON_POWER_IRQ_HANDLER);
            assert(vector==0xfff8 && owner->reset.reset.irq_window && owner->cpu.pc==0xcb27);
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x1402,2));
            uint8_t mask;
            assert(theron_v1_scene_cold_bus_read(&owner->bus,0x1406,&mask) && mask==2);
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x1407,0));
            assert(theron_v1_native_power_on_irq_resume(owner,owner->cpu.p,&vector)==THERON_POWER_IRQ_RESUMED);
            assert(vector==0 && !owner->reset.reset.irq_window);
            display.irq_asserted=false;
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x1402,0));
            ++irq; continue;
        }
        if (r==THERON_RESET_TIMED_BOUNDARY) {
            assert(owner->cpu.pc==0xccbd && irq==1);
            for (unsigned i=0x2000;i<0x2200;i++) assert(vdc->vram[i]==0);
            assert(drive.now==owner->line.master.elapsed_master && drive.now>0);
            /* $1808 reads CD data but writes belong to the ADPCM device. */
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x1808,0x53));
            assert(owner->adpcm_bus.latch==0x53u);
            owner->reset.reset.irq_window=true;
            owner->reset.reset.irq_pc=0xcb27;
            owner->cpu.pc=0xe8df; owner->cpu.sp=0xf0;
            const uint8_t stack[]={0x11,0x22,0x33,0x20,0x27,0xcb};
            for (unsigned j=0;j<sizeof stack;j++)
                assert(theron_v1_scene_cold_bus_write(&owner->bus,(uint16_t)(0x21f1u+j),stack[j]));
            uint64_t remaining=0;
            for (unsigned j=0;;j++) {
                assert(j<20);
                TheronV1PowerRestoreResult rr=theron_v1_native_power_on_irq_restore(owner,&remaining,200);
                if (rr==THERON_POWER_RESTORE_READY) break;
                if (rr==THERON_POWER_RESTORE_FRAME)
                    assert(theron_v1_native_reset_timed_next_frame(&owner->reset));
                else assert(rr==THERON_POWER_RESTORE_STEP);
            }
            assert(owner->cpu.pc==0xcb27 && owner->cpu.sp==0xf6 &&
                owner->cpu.y==0x11 && owner->cpu.x==0x22 && owner->cpu.a==0x33 &&
                owner->cpu.p==0x20 && owner->reset.reset.irq_window);
            owner->cpu.pc=0xe6b3; owner->cpu.sp=0xf3;
            owner->cpu.a=0x33; owner->cpu.x=0x22; owner->cpu.y=0x11;
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x20f5,0));
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x20e6,1));
            for (unsigned j=0;j<3;j++)
                assert(theron_v1_scene_cold_bus_write(&owner->bus,(uint16_t)(0x21f4u+j),stack[3+j]));
            timer.irq_pending=true;
            remaining=0;
            for (unsigned j=0;owner->cpu.pc!=0xe6cb;j++) {
                assert(j<30);
                TheronV1PowerTimerResult tr=theron_v1_native_power_on_timer_irq_step(owner,&remaining,200);
                if (tr==THERON_POWER_TIMER_FRAME)
                    assert(theron_v1_native_reset_timed_next_frame(&owner->reset));
                else assert(tr==THERON_POWER_TIMER_STEP);
            }
            assert(!remaining && !theron_v1_huc_timer_pending(&timer));
            for (unsigned j=0;;j++) {
                assert(j<20);
                TheronV1PowerRestoreResult rr=theron_v1_native_power_on_irq_restore(owner,&remaining,200);
                if (rr==THERON_POWER_RESTORE_READY) break;
                if (rr==THERON_POWER_RESTORE_FRAME)
                    assert(theron_v1_native_reset_timed_next_frame(&owner->reset));
                else assert(rr==THERON_POWER_RESTORE_STEP);
            }
            assert(owner->cpu.pc==0xcb27 && owner->cpu.sp==0xf6 &&
                owner->cpu.a==0x33 && owner->cpu.x==0x22 && owner->cpu.y==0x11);
            free(owner); theron_v1_cd_media_close(m19); theron_v1_cd_media_close(m2);
            free(t2); free(t19); free(p); free(main); free(cd); free(vdc); return 0;
        }
        assert(r==THERON_RESET_TIMED_STEP);
    }
    assert(0);
}
