#include "theron_v1_system_irq1_dispatch.h"
#include "theron_v1_scene_a097.h"
#include "theron_v1_native_bm_coordinator.h"
#include "theron_v1_scene_a000.h"
#include "theron_v1_syscard_bm_write.h"
#include "theron_v1_host_physical_pad.h"
#include "theron_v1_native_game_abi_power.h"
#include "theron_v1_native_game_timed.h"
#include "theron_v1_native_game_entry_io.h"
#include "theron_v1_syscard_cd_exec.h"
#include "theron_v1_boot.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool read_io(void *c,uint32_t a,uint8_t *v)
{ (void)c; if (a<0x1fe000u || a>0x1fffffu) return false; *v=0; return true; }
static bool write_io(void *c,uint32_t a,uint8_t v)
{ (void)c; (void)v; return a>=0x1fe800u && a<0x1ff000u; }
static bool projection_write_io(void *c,uint32_t a,uint8_t v)
{ (void)c; (void)v; return a==0x1ff807u; }
static bool sample_irq(void *context,uint8_t p,TheronV1CpuIrqSample *s)
{
    TheronV1SceneColdMappedBus *bus=context;
    uint8_t mask,status;
    if (!theron_v1_scene_cold_bus_read(bus,0x1402,&mask) ||
        !theron_v1_scene_cold_bus_read(bus,0x1403,&status)) return false;
    *s=(TheronV1CpuIrqSample){p,(uint8_t)(~mask&7u),(uint8_t)(status&7u)};
    return true;
}
static bool count_irq(void *context,uint8_t p,TheronV1CpuIrqSample *s)
{
    unsigned *count=context;
    ++*count;
    *s=(TheronV1CpuIrqSample){p,0,0};
    return true;
}
static bool speed(void *c,bool h) { (void)c; (void)h; return true; }
static bool speed_probe(void *c,bool high)
{
    unsigned *count=c;
    if (*count>=2 || high!=(*count==1)) return false;
    ++*count; return true;
}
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
/* Project authenticated source bytes into the requested live CD RAM bank. */
static void project(TheronV1SceneColdMappedBus *bus,const uint8_t *track,size_t n,
    bool jp,bool iso,unsigned bank,uint16_t pc,size_t length,unsigned page)
{
    uint8_t saved=bus->mpr[page];
    bus->mpr[page]=(uint8_t)bank;
    size_t user=(jp?0x81800u:0x82000u)+(bank-0x68u)*8192u+(pc&8191u);
    for(size_t i=0;i<length;i++) {
        size_t u=user+i;
        size_t raw=iso ? u-(jp?224u:225u)*2048u : u/2048u*2352u+16u+u%2048u;
        assert(raw<n);
        assert(theron_v1_scene_cold_bus_write(bus,(uint16_t)(page*8192u+(pc&8191u)+i),track[raw]));
    }
    bus->mpr[page]=saved;
}
int main(int argc,char **argv)
{
    assert(argc==6);
    size_t n2,n19;
    uint8_t *t2=load(argv[1],&n2),*t19=load(argv[3],&n19);
    TheronV1CdToc toc={0}; FILE *f=fopen(argv[5],"r"); assert(f);
    assert(fscanf(f,"%u %u",&toc.count,&toc.leadout)==2 && toc.count<=99);
    for (unsigned i=0;i<toc.count;i++) {
        unsigned n,c,l; assert(fscanf(f,"%u %u %u",&n,&c,&l)==3);
        toc.tracks[i]=(TheronV1CdTocTrack){n,c,l};
    }
    fclose(f);
    Theron_V1_BootProfile *profile=calloc(1,sizeof *profile); assert(profile);
    assert(theron_v1_scene_cold_bootstrap_read(t2,n2,argv[2],&profile->scene_cold_bootstrap));
    profile->assets_verified=1; memcpy(profile->graphics_md5,argv[2],33);
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc); assert(ram && cd && vdc);
    memcpy(backup,"HUBM",4); backup[4]=0; backup[5]=0x88; backup[6]=0x10; backup[7]=0x80;
    TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,sizeof backup,
        NULL,0,read_io,write_io,NULL};
    TheronV1VdcDisplayClock display={0}; TheronV1VcePalettePorts vce={0};
    TheronV1AdpcmSchedule audio={0}; uint8_t control=0;
    theron_v1_vdc_device_init(vdc); theron_v1_vce_palette_init(&vce);
    assert(theron_v1_vdc_display_frame_begin(&display,vdc));
    assert(theron_v1_adpcm_schedule_init(&audio,44100));
    TheronV1CdMedia *m2=theron_v1_cd_media_open(t2,n2,argv[2]);
    TheronV1CdMedia *m19=theron_v1_cd_media_open_track19(t19,n19,argv[4]);
    TheronV1CdDrive drive={0};
    assert(m2 && m19 && theron_v1_cd_drive_bind_disc(&drive,m2,m19,&toc));
    TheronV1NativePowerOn *power=calloc(1,sizeof *power); assert(power);
    assert(theron_v1_native_power_on_bind(power,&storage,&drive,&display,&vce,
        &control,&audio,scan,NULL));
    assert(theron_v1_host_physical_pad_publish(&power->pad,8,true));
    TheronV1ColdMemoryValidity *valid=malloc(sizeof *valid); assert(valid);
    assert(!theron_v1_native_game_abi_power_init(power,valid,profile,1365,0));
    assert(!theron_v1_native_game_abi_power_init(power,valid,profile,0,8));
    /* Paired $4002 captures report 6/102 high-speed CPU ticks
     * into the line (US/JP), with all IRQs enabled and none pending. */
    bool jp=strcmp(argv[2],THERON_TRACK02_MD5_JP_BIN)==0;
    assert(theron_v1_native_game_abi_power_init(power,valid,profile,jp ? 306u : 18u,0));
    /* Paired upstream $4002 captures used a held RUN sample.
     * These inputs describe this capture timeline only. */
    TheronV1NativeGameEntryIo io={jp ? 0x57 : 0x58,jp ? 0x57 : 0x58,{8,0,0,0,0}};
    assert(!theron_v1_native_game_entry_io_init(&power->bus,NULL));
    assert(theron_v1_native_game_entry_io_init(&power->bus,&io));
    assert(power->cpu.pc==0x4002 && power->cpu.p==0x81);
    assert(power->line.display->scan.line==(strcmp(argv[2],THERON_TRACK02_MD5_JP_BIN)==0 ? 228u : 221u));
    assert(power->line.display->scan.display_height==240);
    assert(power->line.display->scan.vblank_counter==257);
    assert(vdc->ports.registers[5]==0x88 && vdc->ports.selected==2 && control==4);
    assert(vdc->unavailable_words==THERON_V1_VDC_VRAM_WORDS);
    TheronV1NativeColdStage2 *stage=calloc(1,sizeof *stage); assert(stage);
    assert(theron_v1_native_power_on_stage2_handoff(power,stage,profile,speed,NULL,THERON_CPU_CLOCK_HIGH));
    assert(power->handed_off && stage->runtime.host.cpu.pc==0x4002);
    assert(stage->runtime.host.bus.validity==valid);
    TheronV1ColdStage2Timed *timed=&stage->stage2;
    TheronV1SceneColdHost *host=&stage->runtime.host;
    TheronV1NativeGameTimed game;
    TheronV1NativeResetIrqEntry no_irq={0};
    TheronV1CpuIrqSample fabricated_sample={0,2,2};
    assert(!theron_v1_native_irq1_enter_live(&host->bus,&host->cpu,timed->audio,
        THERON_CPU_CLOCK_HIGH,fabricated_sample,&no_irq,8));
    assert(!no_irq.entered && host->cpu.pc==0x4002);
    assert(theron_v1_native_game_timed_bind(&game,timed,sample_irq,&host->bus,host->cpu.p));
    assert(!theron_v1_native_game_timed_service_resume(&game,0));
    /* Authenticate every IRQ owner before executing the real startup path. */
    TheronV1NativeGameRasterSource rs={0};
    TheronV1NativeGamePaletteSource ps={0};
    TheronV1NativeGameDisplaySource ds={0};
    TheronV1NativeGameSpriteSource ss={0};
    TheronV1NativeGameDisplayTailSource ts={0};
    TheronV1NativeGameIrqReturnSource is={0};
    TheronV1HostPadSource hs={0};
    TheronV1HostIrqTailSource hts={0};
    assert(theron_v1_native_game_raster_source(t2,n2,argv[2],&rs));
    assert(theron_v1_native_game_palette_source(t2,n2,argv[2],&ps));
    assert(theron_v1_native_game_display_source(t2,n2,argv[2],&ds));
    assert(theron_v1_native_game_sprite_source(t2,n2,argv[2],&ss));
    assert(theron_v1_native_game_display_tail_source(t2,n2,argv[2],&ts));
    assert(theron_v1_native_game_irq_return_source(t2,n2,argv[2],&is));
    assert(theron_v1_host_pad_source_read(t2,n2,argv[2],&hs));
    assert(theron_v1_host_irq_tail_source_read(t2,n2,argv[2],&hts));
    assert(theron_v1_native_game_timed_enable_raster(&game,&rs));
    assert(theron_v1_native_game_timed_enable_palette(&game,&ps));
    assert(theron_v1_native_game_timed_enable_display(&game,&ds,&ss));
    assert(theron_v1_native_game_timed_enable_display_tail(&game,&ts));
    assert(theron_v1_native_game_timed_enable_irq_return(&game,&is));
    /* A completed RTI publishes the restored P to the very next IRQ
     * sample. The preceding ISR instruction still had I set. */
    {
        uint8_t saved_p=host->cpu.p, saved_previous=game.previous_p;
        host->cpu.p=0x00; game.previous_p=0x04;
        game.irq_return=(TheronV1NativeGameIrqReturn){
            .host=host,.audio=timed->audio,.speed=THERON_CPU_CLOCK_HIGH,
            .active=true,.returned=true};
        uint16_t vector=0;
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector)
            ==THERON_NATIVE_GAME_TIMED_STEP);
        assert(!game.irq_return.active && game.previous_p==0x00);
        host->cpu.p=saved_p; game.previous_p=saved_previous;
    }
    assert(theron_v1_native_game_timed_enable_pad(&game,&hs,&hts));
    unsigned steps=0, services=0;
    bool saw_irq=false, returned=false;
    TheronV1ColdCpu interrupted={0};
    while (steps++<2000000 && !returned) {
        uint16_t vector=0;
        TheronV1ColdCpu before=host->cpu;
        bool active=game.irq.entered;
        TheronV1NativeGameTimedResult step=theron_v1_native_game_timed_step(
            &game,THERON_CPU_CLOCK_HIGH,8,&vector);
        if (!active && game.irq.entered) { saw_irq=true; interrupted=before; }
        if (active && !game.irq.entered) {
            assert(host->cpu.pc==interrupted.pc && host->cpu.sp==interrupted.sp &&
                host->cpu.p==interrupted.p && host->cpu.a==interrupted.a &&
                host->cpu.x==interrupted.x && host->cpu.y==interrupted.y);
            returned=true;
        }
        if (step==THERON_NATIVE_GAME_TIMED_FRAME) {
            assert(theron_v1_cold_stage2_timed_next_frame(timed));
        } else if (step==THERON_NATIVE_GAME_TIMED_SERVICE) {
            services++;
            TheronV1ColdStage2TimedResult (*poll)(TheronV1ColdStage2Timed *);
            bool deleting=host->cpu.pc==0xe054;
            if (host->cpu.pc==0xe04e) {
                assert(theron_v1_cold_stage2_timed_bm_read_begin(timed,speed,NULL)==THERON_STAGE2_TIMED_WAIT);
                poll=theron_v1_cold_stage2_timed_bm_read_poll;
            } else if (deleting) {
                assert(theron_v1_cold_stage2_timed_bm_delete_begin(timed,speed,NULL)==THERON_STAGE2_TIMED_WAIT);
                poll=theron_v1_cold_stage2_timed_bm_delete_poll;
            } else { fprintf(stderr,"unexpected service %04x\n",host->cpu.pc); abort(); }
            bool done=false;
            for (unsigned j=0;j<10000 && !done;j++) {
                uint64_t used=0;
                TheronV1ColdStage2TimedResult a=!deleting ?
                    theron_v1_cold_stage2_timed_bm_read_advance(timed,1000,8,&used) :
                    theron_v1_cold_stage2_timed_bm_delete_advance(timed,1000,8,&used);
                if (a==THERON_STAGE2_TIMED_FRAME) assert(theron_v1_cold_stage2_timed_next_frame(timed));
                else assert(a==THERON_STAGE2_TIMED_READY);
                a=poll(timed);
                if (a==THERON_STAGE2_TIMED_READY) {
                    assert(theron_v1_native_game_timed_service_resume(&game,host->cpu.p));
                    done=true;
                } else assert(a==THERON_STAGE2_TIMED_WAIT);
                int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
                while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
            }
            assert(done);
        } else if (step!=THERON_NATIVE_GAME_TIMED_STEP) {
            fprintf(stderr,"unexpected timed result=%d pc=%04x vector=%04x\n",step,host->cpu.pc,vector); abort();
        }
        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
        while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
    }
    assert(saw_irq && returned && services==2 && interrupted.pc==0x40f1);
    fprintf(stderr,"native timed IRQ restored %04x after %u steps\n",interrupted.pc,steps);
    assert(vdc->unavailable_words==0);
    for (unsigned i=0;i<THERON_V1_VDC_VRAM_WORDS;i++) {
        assert(vdc->vram[2*i]==0 && vdc->vram[2*i+1]==(i<2048u ? 1u : 0u));
    }
    for (unsigned i=0;i<512;i++) assert(vce.colors[i]==0);
    /* Continue the actual restored CPU, stack, mappings and devices. */
    assert(theron_v1_native_game_timed_enable_colors_wait(&game));
    bool saw_palette=false,saw_tiles=false,saw_colors=false;
    TheronV1ColdCpu colors_caller={0};
    for (unsigned i=0;i<200000 && host->cpu.pc!=0xe07b;i++) {
        saw_palette |= host->cpu.pc==0x447c;
        saw_tiles |= host->cpu.pc==0x4438;
        if (host->cpu.pc==0x40f7) { saw_colors=true; colors_caller=host->cpu; }
        uint16_t vector=0;
        TheronV1NativeGameTimedResult r=theron_v1_native_game_timed_step(
            &game,THERON_CPU_CLOCK_HIGH,8,&vector);
        if (r==THERON_NATIVE_GAME_TIMED_FRAME)
            assert(theron_v1_cold_stage2_timed_next_frame(timed));
        else if (r!=THERON_NATIVE_GAME_TIMED_STEP) {
            fprintf(stderr,"post RTI result=%d pc=%04x vector=%04x step=%u\n",r,host->cpu.pc,vector,i);
            abort();
        }
        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
        while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
    }
    assert(saw_palette && saw_tiles && saw_colors && host->cpu.pc==0xe07b);
    bool saw_wait=false,wait_irq=false;
    for (unsigned i=0;i<200000 && host->cpu.pc!=0x40fa;i++) {
        saw_wait |= host->cpu.pc==0xe3b5;
        uint16_t vector=0;
        TheronV1NativeGameTimedResult r=theron_v1_native_game_timed_step(
            &game,THERON_CPU_CLOCK_HIGH,8,&vector);
        wait_irq |= game.irq.entered;
        if (r==THERON_NATIVE_GAME_TIMED_FRAME)
            assert(theron_v1_cold_stage2_timed_next_frame(timed));
        else if (r==THERON_NATIVE_GAME_TIMED_SERVICE && host->cpu.pc==0xe07b) {}
        else if (r!=THERON_NATIVE_GAME_TIMED_STEP) {
            fprintf(stderr,"color wait result=%d pc=%04x vector=%04x step=%u\n",r,host->cpu.pc,vector,i);
            abort();
        }
        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
        while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
    }
    assert(saw_wait && wait_irq && host->cpu.pc==0x40fa && !timed->service_wait);
    assert(host->cpu.sp==colors_caller.sp && host->cpu.a==colors_caller.a &&
        host->cpu.x==colors_caller.x && host->cpu.y==colors_caller.y);
    fprintf(stderr,"post RTI completed live color wait %04x sp=%02x\n",host->cpu.pc,host->cpu.sp);
    /* The next startup BM_FILES wait runs on the same live clock.
     * Its SEI masks IRQs through CLI, whose effect is delayed past RTS. */
    uint16_t vector=0;
    TheronV1NativeGameTimedResult next=THERON_NATIVE_GAME_TIMED_STEP;
    for (unsigned i=0;i<100 && next==THERON_NATIVE_GAME_TIMED_STEP;i++) {
        next=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector);
        if (next==THERON_NATIVE_GAME_TIMED_FRAME) {
            assert(theron_v1_cold_stage2_timed_next_frame(timed));
            next=THERON_NATIVE_GAME_TIMED_STEP;
        }
    }
    assert(next==THERON_NATIVE_GAME_TIMED_SERVICE && host->cpu.pc==0xe057);
    unsigned speeds=0;
    TheronV1NativeBmCoordinator bm={0};
    assert(theron_v1_native_startup_bm_begin(&bm,timed,THERON_CPU_CLOCK_HIGH));
    uint8_t prefix_p=host->cpu.p;
    TheronV1NativeBmResult br=THERON_NATIVE_BM_STEP;
    bool saw_body=false,saw_files=false,saw_restore=false,saw_high=false;
    uint64_t body_clock=0;
    for (unsigned i=0;i<1000 && br!=THERON_NATIVE_BM_WAIT;i++) {
        saw_body |= host->cpu.pc==0xfc78;
        saw_files |= host->cpu.pc==0xfa75;
        saw_restore |= host->cpu.pc==0xfc7f;
        saw_high |= host->cpu.pc==0xfcab;
        if (host->cpu.pc==0xfc78) body_clock=timed->audio->line->master.elapsed_master;
        TheronV1CpuIrqSample sample;
        assert(sample_irq(&host->bus,prefix_p,&sample));
        uint16_t pc=host->cpu.pc;
        uint8_t p=host->cpu.p;
        br=theron_v1_native_bm_step(&bm,sample,speed_probe,&speeds,8);
        if (host->cpu.pc!=pc) prefix_p=p;
        if (br==THERON_NATIVE_BM_FRAME) assert(theron_v1_cold_stage2_timed_next_frame(timed));
        else assert(br==THERON_NATIVE_BM_STEP || br==THERON_NATIVE_BM_WAIT);
        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
        while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
    }
    assert(br==THERON_NATIVE_BM_WAIT && speeds==2 && host->cpu.pc==0xfcb8 && (host->cpu.p&4));
    assert(saw_body && saw_files && saw_restore && saw_high &&
        timed->audio->line->master.elapsed_master>body_clock && !host->bus.backup_enabled);
    uint64_t before_wait=timed->audio->line->master.elapsed_master;
    uint8_t previous=host->cpu.p;
    TheronV1ColdStage2TimedResult wait=THERON_STAGE2_TIMED_STEP;
    bool saw_cli=false;
    for (unsigned i=0;i<100000 && wait!=THERON_STAGE2_TIMED_READY;i++) {
        if (host->cpu.pc==0xfcd1) saw_cli=true;
        wait=theron_v1_cold_stage2_timed_startup_wait_step(timed,THERON_CPU_CLOCK_HIGH,8,&previous);
        if (wait==THERON_STAGE2_TIMED_FRAME) assert(theron_v1_cold_stage2_timed_next_frame(timed));
        else assert(wait==THERON_STAGE2_TIMED_STEP || wait==THERON_STAGE2_TIMED_READY);
        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
        while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
    }
    assert(wait==THERON_STAGE2_TIMED_READY && saw_cli && host->cpu.pc==0x42e3);
    assert(!(host->cpu.p&4) && !(previous&4) && !timed->service_wait &&
        timed->audio->line->master.elapsed_master>before_wait);
    assert(theron_v1_native_game_timed_service_resume(&game,previous));
    /* Continue the actual caller to BM_FREE. */
    next=THERON_NATIVE_GAME_TIMED_STEP;
    for (unsigned i=0;i<100 && next==THERON_NATIVE_GAME_TIMED_STEP;i++) {
        next=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector);
        if (next==THERON_NATIVE_GAME_TIMED_FRAME) {
            assert(theron_v1_cold_stage2_timed_next_frame(timed));
            next=THERON_NATIVE_GAME_TIMED_STEP;
        }
    }
    assert(next==THERON_NATIVE_GAME_TIMED_SERVICE && host->cpu.pc==0xe04b);
    speeds=0; bm=(TheronV1NativeBmCoordinator){0};
    assert(theron_v1_native_startup_bm_begin(&bm,timed,THERON_CPU_CLOCK_HIGH));
    prefix_p=host->cpu.p; br=THERON_NATIVE_BM_STEP;
    saw_body=false; saw_restore=false; saw_high=false; bool saw_free=false;
    for (unsigned i=0;i<1000 && br!=THERON_NATIVE_BM_WAIT;i++) {
        saw_body |= host->cpu.pc==0xfc78;
        saw_free |= host->cpu.pc==0xf8bb;
        saw_restore |= host->cpu.pc==0xfc7f;
        saw_high |= host->cpu.pc==0xfcab;
        TheronV1CpuIrqSample sample;
        assert(sample_irq(&host->bus,prefix_p,&sample));
        uint16_t pc=host->cpu.pc;
        uint8_t p=host->cpu.p;
        br=theron_v1_native_bm_step(&bm,sample,speed_probe,&speeds,8);
        if (host->cpu.pc!=pc) prefix_p=p;
        if (br==THERON_NATIVE_BM_FRAME) assert(theron_v1_cold_stage2_timed_next_frame(timed));
        else assert(br==THERON_NATIVE_BM_STEP || br==THERON_NATIVE_BM_WAIT);
        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
        while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
    }
    assert(br==THERON_NATIVE_BM_WAIT && speeds==2 && host->cpu.pc==0xfcb8);
    assert(saw_body && saw_free && saw_restore && saw_high && !host->bus.backup_enabled);
    wait=THERON_STAGE2_TIMED_STEP; previous=host->cpu.p;
    for (unsigned i=0;i<100000 && wait!=THERON_STAGE2_TIMED_READY;i++) {
        wait=theron_v1_cold_stage2_timed_startup_wait_step(timed,THERON_CPU_CLOCK_HIGH,8,&previous);
        if (wait==THERON_STAGE2_TIMED_FRAME) assert(theron_v1_cold_stage2_timed_next_frame(timed));
        else assert(wait==THERON_STAGE2_TIMED_STEP || wait==THERON_STAGE2_TIMED_READY);
        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
        while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
    }
    assert(wait==THERON_STAGE2_TIMED_READY && host->cpu.pc==0x4515 && host->cpu.a==0);
    assert(theron_v1_native_game_timed_service_resume(&game,previous));
    /* Execute the real startup BM_WRITE. Compare its live backup writes
     * against the independently implemented formatted-directory projection. */
    next=THERON_NATIVE_GAME_TIMED_STEP;
    for (unsigned i=0;i<100 && next==THERON_NATIVE_GAME_TIMED_STEP;i++) {
        next=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector);
        if (next==THERON_NATIVE_GAME_TIMED_FRAME) {
            assert(theron_v1_cold_stage2_timed_next_frame(timed));
            next=THERON_NATIVE_GAME_TIMED_STEP;
        }
    }
    assert(next==THERON_NATIVE_GAME_TIMED_SERVICE && host->cpu.pc==0xe051);
    assert(theron_v1_syscard_bm_write_supported(0xe051,&host->bus));
    uint8_t expected_backup[2048], expected_ram[8192];
    uint8_t *expected_cd=malloc(262144); assert(expected_cd);
    memcpy(expected_backup,backup,sizeof expected_backup);
    memcpy(expected_ram,ram,sizeof expected_ram);
    memcpy(expected_cd,cd,262144);
    TheronV1SceneColdMappedBus expected_bus=host->bus;
    expected_bus.storage.backup_ram=expected_backup;
    expected_bus.storage.main_ram=expected_ram;
    expected_bus.storage.cd_ram=expected_cd;
    expected_bus.validity=NULL;
    expected_bus.storage.read_other=read_io;
    expected_bus.storage.write_other=projection_write_io;
    expected_bus.storage.other_context=NULL;
    TheronV1BmWriteHandoff handoff;
    assert(theron_v1_syscard_bm_write_begin(0xe051,&expected_bus,&handoff)==THERON_V1_BM_WRITE_WAIT);
    free(expected_cd);
    speeds=0; bm=(TheronV1NativeBmCoordinator){0};
    assert(theron_v1_native_startup_bm_begin(&bm,timed,THERON_CPU_CLOCK_HIGH));
    prefix_p=host->cpu.p; br=THERON_NATIVE_BM_STEP;
    bool saw_write=false,saw_checksum=false,saw_copy=false;
    for (unsigned i=0;i<300000 && br!=THERON_NATIVE_BM_WAIT;i++) {
        saw_write |= host->cpu.pc==0xf958;
        saw_checksum |= host->cpu.pc==0xfa03;
        saw_copy |= host->cpu.pc==0xfd2c;
        TheronV1CpuIrqSample sample;
        assert(sample_irq(&host->bus,prefix_p,&sample));
        uint16_t pc=host->cpu.pc;
        uint8_t p=host->cpu.p;
        br=theron_v1_native_bm_step(&bm,sample,speed_probe,&speeds,8);
        if (host->cpu.pc!=pc) prefix_p=p;
        if (br==THERON_NATIVE_BM_FRAME) assert(theron_v1_cold_stage2_timed_next_frame(timed));
        else if (br!=THERON_NATIVE_BM_STEP && br!=THERON_NATIVE_BM_WAIT) {
            fprintf(stderr,"write result=%d pc=%04x step=%u\n",br,host->cpu.pc,i); abort();
        }
        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
        while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
    }
    assert(br==THERON_NATIVE_BM_WAIT && speeds==2 && saw_write && saw_checksum && saw_copy);
    assert(!host->bus.backup_enabled && !memcmp(backup,expected_backup,sizeof expected_backup));
    wait=THERON_STAGE2_TIMED_STEP; previous=host->cpu.p;
    for (unsigned i=0;i<100000 && wait!=THERON_STAGE2_TIMED_READY;i++) {
        wait=theron_v1_cold_stage2_timed_startup_wait_step(timed,THERON_CPU_CLOCK_HIGH,8,&previous);
        if (wait==THERON_STAGE2_TIMED_FRAME) assert(theron_v1_cold_stage2_timed_next_frame(timed));
        else assert(wait==THERON_STAGE2_TIMED_STEP || wait==THERON_STAGE2_TIMED_READY);
        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
        while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
    }
    assert(wait==THERON_STAGE2_TIMED_READY && host->cpu.a==0);
    assert(theron_v1_native_game_timed_service_resume(&game,previous));
    /* Restore the isolated controlled-test coordinator configuration. */
    assert(theron_v1_native_game_timed_bind(&game,timed,sample_irq,&host->bus,host->cpu.p));
    /* Exercise the live regional IRQ prologue with bytes projected from
     * the authenticated original track. CPU/stack/status are test inputs. */
    TheronV1SystemIrq1Source irq_source={0};
    assert(theron_v1_system_irq1_source_read(t2,n2,argv[2],&irq_source));
    uint16_t irq_pc=irq_source.jp ? 0x42bc : 0x42bf;
    size_t user=(irq_source.jp ? 0x81800u : 0x82000u)+(irq_pc&8191u);
    bool iso=!strcmp(argv[2],THERON_TRACK02_MD5_JP_ISO) ||
        !strcmp(argv[2],THERON_TRACK02_MD5_US_ISO);
    size_t raw=iso ? user-(irq_source.jp ? 224u : 225u)*2048u :
        (user/2048u)*2352u+16u+user%2048u;
    assert(raw+14<=n2);
    host->bus.mpr[0]=0xff; host->bus.mpr[1]=0xf8; host->bus.mpr[2]=0x68;
    for (unsigned i=0;i<14;i++)
        assert(theron_v1_scene_cold_bus_write(&host->bus,irq_pc+i,t2[raw+i]));
    for (unsigned branch=0;branch<2;branch++) {
        memset(&game.irq,0,sizeof game.irq);
        game.irq.entered=true; game.irq.dispatched=true;
        game.game_irq_base=0; game.game_irq_end=0; game.game_irq_remaining=0;
        host->cpu=(TheronV1ColdCpu){.pc=irq_pc,.a=0x81,.x=0x32,.y=0x64,.p=4,.sp=0xfc};
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21fd,0x21));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21fe,0x34));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x21ff,0x12));
        timed->audio->line->display->status=branch ? 0 : 4;
        TheronV1NativeGameTimedResult result=THERON_NATIVE_GAME_TIMED_STEP;
        for (unsigned i=0;i<100 && game.irq.entered;i++) {
            uint16_t vector=0;
            result=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector);
            if (result==THERON_NATIVE_GAME_TIMED_FRAME)
                assert(theron_v1_cold_stage2_timed_next_frame(timed));
            else if (result==THERON_NATIVE_GAME_TIMED_IRQ_HANDLER) break;
            else assert(result==THERON_NATIVE_GAME_TIMED_STEP);
            int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
            while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
        }
        if (branch) {
            assert(result==THERON_NATIVE_GAME_TIMED_IRQ_HANDLER);
            assert(host->cpu.pc==irq_pc+14 && host->cpu.sp==0xf9);
        } else {
            assert(!game.irq.entered && host->cpu.pc==0x1234 && host->cpu.p==0x21);
            assert(host->cpu.a==0x81 && host->cpu.x==0x32 && host->cpu.y==0x64 && host->cpu.sp==0xff);
        }
    }
    /* Project only authenticated original code into the live mapped bus.
     * CPU, gate and held-pad state are controlled test inputs. */
    TheronV1HostPadSource pad_source={0};
    TheronV1HostIrqTailSource tail_source={0};
    TheronV1NativeGameRasterSource raster_source={0};
    assert(theron_v1_host_pad_source_read(t2,n2,argv[2],&pad_source));
    assert(theron_v1_host_irq_tail_source_read(t2,n2,argv[2],&tail_source));
    assert(theron_v1_native_game_raster_source(t2,n2,argv[2],&raster_source));
    memset(&game.irq,0,sizeof game.irq);
    assert(theron_v1_native_game_timed_enable_raster(&game,&raster_source));
    assert(theron_v1_native_game_timed_enable_pad(&game,&pad_source,&tail_source));
    uint16_t entry=jp?0x4346:0x4349, sub=jp?0x44b0:0x44b6, gate=jp?0x4701:0x4707;
    uint16_t starts[]={entry,sub,gate}; unsigned lengths[]={9,55,11};
    for (unsigned k=0;k<3;k++) {
        size_t u=(jp ? 0x81800u : 0x82000u)+(starts[k]&8191u);
        size_t r=iso ? u-(jp ? 224u : 225u)*2048u : (u/2048u)*2352u+16u+u%2048u;
        assert(r+lengths[k]<=n2);
        for (unsigned j=0;j<lengths[k];j++)
            assert(theron_v1_scene_cold_bus_write(&host->bus,starts[k]+j,t2[r+j]));
    }
    for (unsigned gate_set=0;gate_set<3;gate_set++) {
        game.raster=(TheronV1NativeGameRaster){.host=host,.audio=timed->audio,
            .source=raster_source,.speed=THERON_CPU_CLOCK_HIGH,.active=true,.boundary=true};
        host->cpu=(TheronV1ColdCpu){.pc=entry,.p=4,.sp=0xf0};
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x28b7,0xff));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2922,gate_set?1:0));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2927,0xff));
        assert(theron_v1_host_physical_pad_publish(&stage->runtime.pad,gate_set==2 ? 0x0f : 0,true));
        TheronV1NativeGameTimedResult result=THERON_NATIVE_GAME_TIMED_STEP;
        for (unsigned i=0;i<200;i++) {
            uint16_t vector=0;
            result=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector);
            if (result==THERON_NATIVE_GAME_TIMED_FRAME)
                assert(theron_v1_cold_stage2_timed_next_frame(timed));
            else if (result==THERON_NATIVE_GAME_TIMED_IRQ_HANDLER) break;
            else assert(result==THERON_NATIVE_GAME_TIMED_STEP);
            int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
            while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
        }
        assert(result==THERON_NATIVE_GAME_TIMED_IRQ_HANDLER);
        assert(host->cpu.pc==(gate_set==2 ? 0xe000u : gate_set ? entry+9u : gate+9u));
        assert(host->cpu.sp==(gate_set==1 ? 0xf0u : 0xeeu));
        uint8_t v;
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x28b7,&v) && v==(gate_set==2 ? 0xff : 0));
        assert(theron_v1_scene_cold_bus_read(&host->bus,0x2927,&v) && v==(gate_set==1 ? 0 : 0xff));
        game.pad_active=false; game.pad_boundary=false; game.pad_remaining=0;
    }
    /* Continue the live zero gate with authenticated joypad and mapper
     * code. Controlled RAM covers both call paths and the no-call path. */
    TheronV1NativeJoypadSource joy={0};
    assert(theron_v1_native_joypad_source_read(t2,n2,argv[2],&joy));
    assert(theron_v1_native_game_timed_enable_joypad(&game,&joy));
    uint16_t joy_pc=jp?0x470a:0x4710, map_pc=jp?0x4505:0x450b;
    uint16_t joy_starts[]={joy_pc,map_pc}; unsigned joy_lengths[]={30,10};
    for (unsigned k=0;k<2;k++) {
        size_t u=(jp ? 0x81800u : 0x82000u)+(joy_starts[k]&8191u);
        size_t r=iso ? u-(jp ? 224u : 225u)*2048u : (u/2048u)*2352u+16u+u%2048u;
        assert(r+joy_lengths[k]<=n2);
        for (unsigned j=0;j<joy_lengths[k];j++)
            assert(theron_v1_scene_cold_bus_write(&host->bus,joy_starts[k]+j,t2[r+j]));
    }
    for (unsigned route=0;route<3;route++) {
        game.pad_active=true; game.pad_boundary=true; game.pad_speed=THERON_CPU_CLOCK_HIGH;
        game.joy_active=false; game.joy_boundary=false;
        memset(&game.map,0,sizeof game.map);
        host->cpu=(TheronV1ColdCpu){.pc=joy_pc,.p=4,.sp=0xf0};
        host->bus.mpr[6]=0x70;
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2000,0x7d));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x290d,route==0 ? 1 : 0));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x28b8,route==1 ? 0 : 0x11));
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x2922,0));
        uint64_t ticks=timed->audio->line->master.elapsed_master;
        TheronV1NativeGameTimedResult result=THERON_NATIVE_GAME_TIMED_STEP;
        for (unsigned i=0;i<100;i++) {
            uint16_t vector=0;
            result=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector);
            if (result==THERON_NATIVE_GAME_TIMED_FRAME)
                assert(theron_v1_cold_stage2_timed_next_frame(timed));
            else if (result==THERON_NATIVE_GAME_TIMED_IRQ_HANDLER) break;
            else assert(result==THERON_NATIVE_GAME_TIMED_STEP);
            int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
            while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
        }
        assert(result==THERON_NATIVE_GAME_TIMED_IRQ_HANDLER);
        assert(host->cpu.pc==(route==2 ? joy_pc+30u : jp ? 0xd26bu : 0xd279u));
        assert(host->cpu.sp==(route==2 ? 0xf0u : 0xeeu));
        assert(host->bus.mpr[6]==(route==2 ? 0x70u : 0x80u));
        assert(timed->audio->line->master.elapsed_master==ticks+(route==0 ? 59u : route==1 ? 66u : 30u)*3u);
    }
    /* Controlled live-bus fixture for the authenticated $A097 fragment.
     * CPU inputs are explicit test inputs; this is not a boot snapshot. */
    TheronV1NativeScenePreludeSource prelude={0};
    TheronV1SceneA097Source projection={0};
    assert(theron_v1_native_scene_prelude_read(t2,n2,argv[2],&prelude));
    assert(theron_v1_scene_a097_read(t2,n2,argv[2],&projection));
    host->bus.mpr[1]=0xf8; host->bus.mpr[2]=0x68; host->bus.mpr[5]=0x70;
    for (unsigned i=0;i<sizeof prelude.prelude;i++)
        assert(theron_v1_scene_cold_bus_write(&host->bus,0xa097u+i,prelude.prelude[i]));
    for (unsigned i=0;i<sizeof prelude.mapper;i++)
        assert(theron_v1_scene_cold_bus_write(&host->bus,prelude.mapper_pc+i,prelude.mapper[i]));
    for (unsigned i=0;i<2;i++)
        assert(theron_v1_scene_cold_bus_write(&host->bus,0x411du+i,projection.fill_pair[i]));
    assert(theron_v1_scene_cold_bus_write(&host->bus,0x2000,0x68));
    assert(theron_v1_scene_cold_bus_write(&host->bus,0x2040,2));
    assert(theron_v1_scene_cold_bus_write(&host->bus,0x2041,3));
    assert(theron_v1_scene_cold_bus_write(&host->bus,0x203f,1));
    host->cpu=(TheronV1ColdCpu){.pc=0xa097,.a=0x5a,.x=0x34,.y=0x12,.p=4,.sp=0xf0};
    unsigned samples=0;
    assert(theron_v1_native_game_timed_bind(&game,timed,count_irq,&samples,host->cpu.p));
    TheronV1NativeScenePreludeSource invalid={0};
    assert(!theron_v1_native_game_timed_enable_scene_prelude(&game,&invalid));
    assert(theron_v1_native_game_timed_enable_scene_prelude(&game,&prelude));
    uint64_t start=timed->audio->line->master.elapsed_master;
    TheronV1NativeGameTimedResult scene=THERON_NATIVE_GAME_TIMED_STEP;
    for (unsigned i=0;i<200 && scene!=THERON_NATIVE_GAME_TIMED_SCENE_CALL;i++) {
        uint16_t scene_vector=0;
        scene=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&scene_vector);
        if (scene==THERON_NATIVE_GAME_TIMED_FRAME)
            assert(theron_v1_cold_stage2_timed_next_frame(timed));
        else assert(scene==THERON_NATIVE_GAME_TIMED_STEP || scene==THERON_NATIVE_GAME_TIMED_SCENE_CALL);
        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
        while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
    }
    assert(scene==THERON_NATIVE_GAME_TIMED_SCENE_CALL && host->cpu.pc==0xa000);
    assert(host->cpu.sp==0xee && host->cpu.x==0x34 && host->cpu.y==0x12);
    assert(ram[0x1ef]==0xc8 && ram[0x1f0]==0xa0);
    assert(samples>=20 && timed->audio->line->master.elapsed_master>start);
    uint64_t end=timed->audio->line->master.elapsed_master;
    uint16_t scene_vector=0;
    assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&scene_vector)==
        THERON_NATIVE_GAME_TIMED_SCENE_CALL);
    assert(timed->audio->line->master.elapsed_master==end);
    /* Continue the same source fragment through the camera and tile lookup.
     * The fixture supplies a controlled mapped tile-pointer table. */
    TheronV1NativeSceneA000Source call={0};
    TheronV1NativeSceneCameraSource camera={0};
    TheronV1NativeSceneTileGateSource tile_gate={0};
    TheronV1NativeSceneTileLookupSource lookup={0};
    TheronV1NativeSceneA000ReturnSource scene_return={0};
    TheronV1NativeSceneFlagMapSource scene_flag_map={0};
    TheronV1SceneA000Source inline_source={0};
    assert(theron_v1_native_scene_a000_read(t2,n2,argv[2],&call));
    assert(theron_v1_native_scene_a000_return_read(t2,n2,argv[2],&scene_return));
    assert(theron_v1_native_scene_flag_map_read(t2,n2,argv[2],&scene_flag_map));
    assert(theron_v1_native_scene_camera_read(t2,n2,argv[2],&camera));
    assert(theron_v1_native_scene_tile_gate_read(t2,n2,argv[2],&tile_gate));
    assert(theron_v1_native_scene_tile_lookup_read(t2,n2,argv[2],&lookup));
    assert(theron_v1_scene_a000_read(t2,n2,argv[2],&inline_source));
#define BLOCK(addr,bytes) do { \
    for (unsigned j=0;j<sizeof(bytes);j++) \
        assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)((addr)+j),(bytes)[j])); \
} while (0)
    BLOCK(0xa000,call.entry); BLOCK(call.helper_pc,call.inline_helper);
    BLOCK(0xa010,scene_return.entry); BLOCK(scene_return.helper_pc,scene_return.helper);
    BLOCK(0xa0cb,prelude.tail);
    BLOCK(0xa1be,scene_flag_map.setup);
    BLOCK(scene_flag_map.pc,scene_flag_map.code);
    BLOCK(scene_flag_map.map_pc,scene_flag_map.map);
    BLOCK(camera.transform_pc,camera.transform);
    BLOCK(camera.transform_pc+26u,camera.directions);
    BLOCK(camera.transform_pc+34u,camera.adjacent);
    BLOCK(tile_gate.gate_pc,tile_gate.gate); BLOCK(tile_gate.gate_pc-0x13fu,tile_gate.bounds);
    BLOCK(lookup.lookup_pc,lookup.lookup); BLOCK(lookup.normalize_pc,lookup.normalize);
    BLOCK(lookup.mapper_pc,lookup.mapper);
#undef BLOCK
    assert(theron_v1_scene_cold_bus_write(&host->bus,0xa0c9,inline_source.calls[0][3]));
    assert(theron_v1_scene_cold_bus_write(&host->bus,0xa0ca,inline_source.calls[0][4]));
    assert(theron_v1_scene_cold_bus_write(&host->bus,0x202d,127));
    assert(theron_v1_scene_cold_bus_write(&host->bus,0x202e,127));
    assert(theron_v1_scene_cold_bus_write(&host->bus,0x202a,0));
    assert(theron_v1_scene_cold_bus_write(&host->bus,0x202b,0x22));
    assert(theron_v1_scene_cold_bus_write(&host->bus,0x202c,8));
    for (unsigned i=0;i<128;i++) {
        assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x2200u+2u*i),0));
        assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x2201u+2u*i),0x60));
    }
    /* The main-loop owner must use the live timer, stack and region-specific
     * JSR operands. External service bodies are owned by the caller. */
    TheronV1NativeSceneMainSource main_gate={0};
    assert(theron_v1_native_scene_main_read(t2,n2,argv[2],&main_gate));
    project(&host->bus,t2,n2,jp,iso,0x68,jp?0x4210u:0x4213u,13,2);
    project(&host->bus,t2,n2,jp,iso,0x68,jp?0x5d7bu:0x5d7du,16,2);
    for (unsigned i=0;i<sizeof main_gate.main;i++)
        assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x4050u+i),main_gate.main[i]));
    for (unsigned i=0;i<sizeof main_gate.wait;i++)
        assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(main_gate.wait_pc+i),main_gate.wait[i]));
    for (unsigned i=0;i<sizeof main_gate.display;i++)
        assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(main_gate.display_pc+i),main_gate.display[i]));
    assert(theron_v1_scene_cold_bus_write(&host->bus,0x2044,0));
    assert(theron_v1_scene_cold_bus_write(&host->bus,0x20db,0));
    assert(theron_v1_scene_cold_bus_write(&host->bus,0x2dfa,0));
    assert(theron_v1_scene_cold_bus_write(&host->bus,0x2dfb,0));
    assert(theron_v1_scene_cold_bus_write(&host->bus,0x28b7,0));
    host->cpu=(TheronV1ColdCpu){.pc=0x4050,.p=4,.sp=0xf0};
    unsigned main_samples=0,main_calls=0,compares=0;
    assert(theron_v1_native_game_timed_bind(&game,timed,count_irq,&main_samples,host->cpu.p));
    assert(theron_v1_native_game_timed_enable_scene_prelude(&game,&prelude));
    TheronV1NativeSceneMainSource invalid_main={0};
    assert(!theron_v1_native_game_timed_enable_scene_main(&game,&invalid_main));
    assert(theron_v1_native_game_timed_enable_scene_main(&game,&main_gate));
    /* Exercise the real outline-end TII through the timed game owner.
     * The selected source is main RAM and the operation may cross frames. */
    for (unsigned low=0;low<2;low++) {
        TheronV1CpuClockSpeed speed_mode=low ? THERON_CPU_CLOCK_LOW : THERON_CPU_CLOCK_HIGH;
        TheronV1NativeGameTimed saved_game=game;
        TheronV1ColdCpu saved_cpu=host->cpu;
        uint8_t saved_ram[8192],saved_mpr5=host->bus.mpr[5];
        memcpy(saved_ram,ram,sizeof saved_ram);
        uint16_t pc=jp ? 0xbab4u : 0xbb37u, src=jp ? 0x2f2cu : 0x2f09u;
        host->bus.mpr[5]=0x70;
        project(&host->bus,t2,n2,jp,iso,0x70,pc,11,5);
        for (unsigned j=0;j<21;j++) {
            assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(src+j),(uint8_t)(0x40u+j)));
            assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x20a7u+j),0));
        }
        host->cpu=(TheronV1ColdCpu){.pc=pc,.p=4,.sp=0xe0,.a=0x31,.x=0x42,.y=0x53};
        game.scene_main_active=true;
        unsigned samples=main_samples;
        uint64_t start=timed->audio->line->master.elapsed_master;
        uint16_t vector=0;
        assert(theron_v1_native_game_timed_step(&game,speed_mode,8,&vector)==
            THERON_NATIVE_GAME_TIMED_STEP);
        assert(game.scene_tii.active && main_samples==samples+1 && host->cpu.pc==pc);
        for (unsigned i=0;game.scene_tii.active && i<10000;i++) {
            TheronV1NativeGameTimedResult r=theron_v1_native_game_timed_step(
                &game,speed_mode,8,&vector);
            assert(r==THERON_NATIVE_GAME_TIMED_STEP || r==THERON_NATIVE_GAME_TIMED_FRAME);
            if (r==THERON_NATIVE_GAME_TIMED_FRAME)
                assert(theron_v1_cold_stage2_timed_next_frame(timed));
            int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
            while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
        }
        assert(!game.scene_tii.active && main_samples==samples+1);
        assert(timed->audio->line->master.elapsed_master-start==143u*(low ? 12u : 3u));
        assert(host->cpu.pc==pc+7u && host->cpu.sp==0xe0 && host->cpu.p==4 &&
            host->cpu.a==0x31 && host->cpu.x==0x42 && host->cpu.y==0x53);
        for (unsigned j=0;j<21;j++) {
            uint8_t v=0;
            assert(theron_v1_scene_cold_bus_read(&host->bus,(uint16_t)(0x20a7u+j),&v));
            assert(v==(uint8_t)(0x40u+j));
        }
        host->cpu.pc=pc;
        assert(theron_v1_scene_cold_bus_write(&host->bus,pc,0));
        assert(theron_v1_native_game_timed_step(&game,speed_mode,8,&vector)==
            THERON_NATIVE_GAME_TIMED_FAILED);
        assert(theron_v1_scene_cold_bus_write(&host->bus,pc,main_gate.outline_end[0]));
        memcpy(ram,saved_ram,sizeof saved_ram);
        host->bus.mpr[5]=saved_mpr5;
        host->cpu=saved_cpu;
        game=saved_game;
    }
    uint8_t saved_main_ram[8192];
    memcpy(saved_main_ram,ram,sizeof saved_main_ram);
    TheronV1NativeMainInitSource init={0},bad_init={0};
    assert(theron_v1_native_main_init_read(t2,n2,argv[2],&init));
    assert(!theron_v1_native_game_timed_enable_scene_init(&game,&bad_init));
    /* First exercise external-service fallback without the initializer. */
    project(&host->bus,t2,n2,jp,iso,0x68,0x411f,sizeof init.main,2);
    project(&host->bus,t2,n2,jp,iso,0x68,init.wrapper_pc,sizeof init.wrapper,2);
    project(&host->bus,t2,n2,jp,iso,0x68,init.palette_pc,sizeof init.palette,2);
    project(&host->bus,t2,n2,jp,iso,0x68,init.mapper_pc,sizeof init.mapper,2);
    project(&host->bus,t2,n2,jp,iso,0x6f,0xd570,sizeof init.first,6);
    project(&host->bus,t2,n2,jp,iso,0x6d,0xc000,8192,6);
    project(&host->bus,t2,n2,jp,iso,0x74,0x6000,8192,3);
    host->bus.mpr[6]=0x6b;
    host->bus.mpr[2]=0x80;
    assert(!theron_v1_native_game_timed_scene_main_handoff(&game,host->cpu.p));
    host->bus.mpr[2]=0x68;
    assert(theron_v1_native_game_timed_scene_main_handoff(&game,host->cpu.p));
    bool main_reached=false;
    for (unsigned i=0;i<1000;i++) {
        uint16_t vector=0;
        TheronV1NativeGameTimedResult mr=theron_v1_native_game_timed_step(
            &game,THERON_CPU_CLOCK_HIGH,8,&vector);
        if (host->cpu.pc==main_gate.wait_pc+5u && ++compares==3u)
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x28b7,1));
        if (mr==THERON_NATIVE_GAME_TIMED_MAIN_CALL) {
            ++main_calls;
            if (main_calls==1) assert(host->cpu.pc==0x411f);
            if (main_calls==2) assert(host->cpu.pc==(main_gate.display_pc==0x4222 ? 0x45dd : 0x45e3));
            if (main_calls==3) assert(host->cpu.pc==(main_gate.display_pc==0x4222 ? 0x47d3 : 0x47d9));
            assert(!theron_v1_native_game_timed_scene_main_resume(&game,host->cpu.p));
            uint64_t paused=timed->audio->line->master.elapsed_master;
            assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector)==
                THERON_NATIVE_GAME_TIMED_MAIN_CALL);
            assert(timed->audio->line->master.elapsed_master==paused);
            /* Test-only RTS effect for these external service boundaries. */
            uint8_t lo,hi;
            ++host->cpu.sp;
            assert(theron_v1_scene_cold_bus_read(&host->bus,0x2100u|host->cpu.sp,&lo));
            ++host->cpu.sp;
            assert(theron_v1_scene_cold_bus_read(&host->bus,0x2100u|host->cpu.sp,&hi));
            host->cpu.pc=(uint16_t)(((unsigned)hi<<8|lo)+1u);
            if (main_calls==2) host->cpu.pc+=2; /* Inline far-call descriptor. */
            assert(theron_v1_native_game_timed_scene_main_resume(&game,host->cpu.p));
        } else if (mr==THERON_NATIVE_GAME_TIMED_FRAME)
            assert(theron_v1_cold_stage2_timed_next_frame(timed));
        else assert(mr==THERON_NATIVE_GAME_TIMED_STEP);
        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
        while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
        if (host->cpu.pc==0xa097u) { main_reached=true; break; }
    }
    assert(main_reached && main_calls==3 && !game.scene_main_active && host->bus.mpr[5]==0x70);
    /* Run the same live gate with the initializer enabled. The first draw
     * service boundary carries the actual nested JSR frame. */
    host->cpu=(TheronV1ColdCpu){.pc=0x4050,.p=4,.sp=0xf0,.x=3};
    assert(theron_v1_scene_cold_bus_write(&host->bus,0x28b7,0));
    assert(theron_v1_scene_cold_bus_write(&host->bus,0x2044,0));
    assert(theron_v1_native_game_timed_bind(&game,timed,count_irq,&main_samples,host->cpu.p));
    assert(theron_v1_native_game_timed_enable_scene_prelude(&game,&prelude));
    assert(theron_v1_native_game_timed_enable_scene_main(&game,&main_gate));
    assert(theron_v1_native_game_timed_enable_scene_init(&game,&init));
    project(&host->bus,t2,n2,jp,iso,0x6f,init.draw_pc,sizeof init.draw,6);
    project(&host->bus,t2,n2,jp,iso,0x68,init.route_pc,sizeof init.route,2);
    project(&host->bus,t2,n2,jp,iso,0x68,init.route_inner_pc,sizeof init.route_inner,2);
    TheronV1NativeSceneReferenceSource reference={0};
    TheronV1NativeSceneTileHelperSource helper={0};
    assert(theron_v1_native_scene_reference_read(t2,n2,argv[2],&reference));
    assert(theron_v1_native_scene_tile_helper_read(t2,n2,argv[2],&helper));
    /* The isolated initializer uses the same source owners as the scene chain. */
    game.scene_reference=reference; game.scene_tile_helper=helper; game.scene_lookup=lookup;
    game.scene_reference_enabled=true;
    project(&host->bus,t2,n2,jp,iso,0x68,reference.entry_pc,sizeof reference.entry+sizeof reference.body,2);
    project(&host->bus,t2,n2,jp,iso,0x68,reference.square_pc,sizeof reference.square,2);
    project(&host->bus,t2,n2,jp,iso,0x68,reference.bounds_pc,sizeof reference.bounds,2);
    project(&host->bus,t2,n2,jp,iso,0x68,reference.bank_query_pc,sizeof reference.bank_query,2);
    project(&host->bus,t2,n2,jp,iso,0x68,helper.trampoline_pc,sizeof helper.trampoline,2);
    project(&host->bus,t2,n2,jp,iso,0x6f,init.sprite_pc,sizeof init.sprite,6);
    project(&host->bus,t2,n2,jp,iso,0x68,helper.pointer_pc,sizeof helper.pointer,2);
    project(&host->bus,t2,n2,jp,iso,0x68,helper.builder_pc,sizeof helper.builder,2);
    project(&host->bus,t2,n2,jp,iso,0x68,helper.map3_pc,sizeof helper.map3,2);
    project(&host->bus,t2,n2,jp,iso,0x68,helper.type_pc,sizeof helper.type,2);
    project(&host->bus,t2,n2,jp,iso,0x68,helper.product_pc,sizeof helper.product,2);
    compares=0; bool draw_call=false,trampoline=false,helper_call=false;
    for(unsigned i=0;i<20000;i++) {
        uint16_t vector=0;
        TheronV1NativeGameTimedResult r=theron_v1_native_game_timed_step(
            &game,THERON_CPU_CLOCK_HIGH,8,&vector);
        if(host->cpu.pc==main_gate.wait_pc+5u && ++compares==3u)
            assert(theron_v1_scene_cold_bus_write(&host->bus,0x28b7,1));
        if(game.scene_init_subphase==2u) trampoline=true;
        if(game.scene_init_subphase==5u && host->cpu.pc==helper.type_pc) helper_call=true;
        if(trampoline && helper_call && game.scene_init_subphase==0u && host->cpu.pc==0xd5a1u) {
            uint8_t patched;
            assert(theron_v1_scene_cold_bus_read(&host->bus,(uint16_t)(helper.trampoline_pc+0x37u),&patched));
            assert(patched==3u && host->cpu.sp==game.scene_init_nested_sp);
            draw_call=true; break;
        }
        if(r==THERON_NATIVE_GAME_TIMED_FRAME)
            assert(theron_v1_cold_stage2_timed_next_frame(timed));
        else assert(r==THERON_NATIVE_GAME_TIMED_STEP);
        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
        while(audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
    }
    assert(draw_call);
    /* Enter the separately authenticated $CD73 caller with an explicit
     * stack and scratch fixture. The trampoline executes its live writes. */
    host->cpu=(TheronV1ColdCpu){.pc=init.sprite_pc,.p=4,.sp=0xf0,.x=3,.y=2};
    host->bus.mpr[6]=0x6f;
    game.scene_init_subphase=0;
    game.scene_init.active=true;
    assert(theron_v1_scene_cold_bus_write(&host->bus,0x20d6,0));
    /* Explicit scratch fixture for this isolated trampoline test. */
    for(unsigned k=0;k<4;k++)
        assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x20b8u+k),(uint8_t)(0x11u+k)));
    bool sprite_trampoline=false,sprite_entered=false;
    for(unsigned i=0;i<1000;i++) {
        uint16_t vector=0;
        TheronV1NativeGameTimedResult r=theron_v1_native_game_timed_step(
            &game,THERON_CPU_CLOCK_HIGH,8,&vector);
        if(game.scene_init_subphase==6u) sprite_trampoline=true;
        if(sprite_trampoline && game.scene_init_subphase==0u && host->cpu.pc==init.sprite_pc+4u) {
            assert(host->cpu.sp==0xee);
            for(unsigned k=0;k<4;k++) {
                uint8_t v;
                assert(theron_v1_scene_cold_bus_read(&host->bus,(uint16_t)(0x2300u+k),&v));
                assert(v==0x11u+k);
            }
            sprite_entered=true; break;
        }
        if(r==THERON_NATIVE_GAME_TIMED_FRAME)
            assert(theron_v1_cold_stage2_timed_next_frame(timed));
        else assert(r==THERON_NATIVE_GAME_TIMED_STEP);
        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
        while(audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
    }
    assert(sprite_entered);
    /* Restore the independent scene fixture after executing the initializer. */
    memcpy(ram,saved_main_ram,sizeof saved_main_ram);
    host->bus.mpr[3]=0x70;
    host->cpu=(TheronV1ColdCpu){.pc=0xa097,.a=0x5a,.x=0x34,.y=0x12,.p=4,.sp=0xf0};
    samples=0;
    assert(theron_v1_native_game_timed_bind(&game,timed,count_irq,&samples,host->cpu.p));
    assert(theron_v1_native_game_timed_enable_scene_prelude(&game,&prelude));
    TheronV1NativeSceneTileLookupSource invalid_lookup={0};
    assert(!theron_v1_native_game_timed_enable_scene_chain(&game,&call,&camera,&tile_gate,&invalid_lookup));
    assert(theron_v1_native_game_timed_enable_scene_chain(&game,&call,&camera,&tile_gate,&lookup));
    assert(theron_v1_native_game_timed_enable_scene_tail(&game,&scene_return));
    assert(theron_v1_native_game_timed_enable_scene_setup(&game,&scene_flag_map));
    start=timed->audio->line->master.elapsed_master;
    scene=THERON_NATIVE_GAME_TIMED_STEP;
    unsigned phases=0;
    bool block_stack_checked=false;
    for (unsigned i=0;i<100000 && scene!=THERON_NATIVE_GAME_TIMED_SCENE_CALL;i++) {
        if (game.scene_phase) phases|=1u<<game.scene_phase;
        TheronV1ColdCpu before=host->cpu;
        bool block=game.scene_phase==8 && before.pc==0xa1b7u;
        scene=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&scene_vector);
        if (block) {
            uint8_t y,a,x;
            assert(host->cpu.sp==before.sp && host->cpu.a==before.a &&
                host->cpu.x==before.x && host->cpu.y==before.y);
            assert(theron_v1_scene_cold_bus_read(&host->bus,0x2100u|before.sp,&y));
            assert(theron_v1_scene_cold_bus_read(&host->bus,0x2100u|(uint8_t)(before.sp-1u),&a));
            assert(theron_v1_scene_cold_bus_read(&host->bus,0x2100u|(uint8_t)(before.sp-2u),&x));
            assert(y==before.y && a==before.a && x==before.x);
            block_stack_checked=true;
        }
        if (scene==THERON_NATIVE_GAME_TIMED_FRAME)
            assert(theron_v1_cold_stage2_timed_next_frame(timed));
        else if (scene!=THERON_NATIVE_GAME_TIMED_STEP && scene!=THERON_NATIVE_GAME_TIMED_SCENE_CALL) {
            fprintf(stderr,"scene result=%d pc=%04x phase=%u step=%u sp=%02x p=%02x\n",
                scene,host->cpu.pc,game.scene_phase,i,host->cpu.sp,host->cpu.p); abort();
        }
        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
        while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
    }
    assert(scene==THERON_NATIVE_GAME_TIMED_SCENE_CALL && host->cpu.pc==0xa1d1);
    assert((phases & ((1u<<1)|(1u<<2)|(1u<<4)|(1u<<7)|(1u<<8)))==
        ((1u<<1)|(1u<<2)|(1u<<4)|(1u<<7)|(1u<<8)));
    assert(host->cpu.sp==0xf0 && host->bus.mpr[3]==0x70 && block_stack_checked);
    assert(timed->audio->line->master.elapsed_master>start && samples>100);
    /* The startup scene-reference path borrows phase 37 for the same
     * trampoline block used by the tile chain. Exercise the live patched
     * TDD length (11 bytes) and its full 83-cycle clock charge. */
    {
        host->bus.mpr[2]=0x68;
        project(&host->bus,t2,n2,jp,iso,0x68,helper.trampoline_pc,
            sizeof helper.trampoline,2);
        uint16_t at=(uint16_t)(helper.trampoline_pc+0x32u);
        assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(at+5u),11));
        assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(at+6u),0));
        /* TDD reads $20BB down to $20B1. The isolated fixture must
         * establish those bytes before the validity-tracked bus reads them. */
        for (unsigned i=0;i<11;i++)
            assert(theron_v1_scene_cold_bus_write(&host->bus,(uint16_t)(0x20bbu-i),(uint8_t)(i+1u)));
        host->cpu=(TheronV1ColdCpu){.pc=at,.p=4,.sp=0xf0,.a=0x5a,.x=0x34,.y=0x12};
        assert(theron_v1_native_game_timed_bind(&game,timed,count_irq,&samples,host->cpu.p));
        game.scene_tile_helper=helper;
        game.scene_chain_enabled=true;
        game.scene_phase=37;
        uint64_t before=timed->audio->line->master.elapsed_master;
        uint16_t vector=0;
        TheronV1NativeGameTimedResult r=theron_v1_native_game_timed_step(
            &game,THERON_CPU_CLOCK_HIGH,10000,&vector);
        while (r==THERON_NATIVE_GAME_TIMED_FRAME) {
            assert(theron_v1_cold_stage2_timed_next_frame(timed));
            if (!game.scene_prelude_remaining) break;
            r=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector);
        }
        assert(r==THERON_NATIVE_GAME_TIMED_STEP ||
            (r==THERON_NATIVE_GAME_TIMED_FRAME && !game.scene_prelude_remaining));
        assert(host->cpu.pc==at+7u && host->cpu.sp==0xf0 && host->cpu.a==0x5a &&
            host->cpu.x==0x34 && host->cpu.y==0x12);
        assert(timed->audio->line->master.elapsed_master-before==83u*3u);
        for (unsigned i=0;i<11;i++) {
            uint8_t value;
            assert(theron_v1_scene_cold_bus_read(&host->bus,(uint16_t)(0x2300u-i),&value));
            assert(value==i+1u);
        }
    }
    /* Exercise the alternate game RTI and the System Card RTI with
     * an explicitly controlled interrupt frame. Both must expose the
     * restored interrupt mask before the next instruction. */
    for (unsigned system=0;system<2;system++) {
        memset(&game,0,sizeof game);
        game.bound=true; game.timed=timed; game.sample=count_irq;
        game.context=&samples; game.previous_p=0x04;
        game.irq.entered=true;
        game.irq.dispatched=!system;
        game.game_irq_base=system ? 0u : (jp ? 0x42bcu : 0x42bfu);
        host->cpu.pc=system ? 0xe8e2u : (uint16_t)(game.game_irq_base+13u);
        host->cpu.p=0x04; host->cpu.sp=0xf0;
        ram[0x1f1]=0x00; ram[0x1f2]=0x78; ram[0x1f3]=0x56;
        uint16_t vector=0;
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector)
            ==THERON_NATIVE_GAME_TIMED_STEP);
        assert(host->cpu.pc==0x5678 && host->cpu.p==0 && game.previous_p==0);
    }
    free(valid);
    theron_v1_cd_media_close(m19); theron_v1_cd_media_close(m2);
    free(stage); free(power); free(vdc); free(ram); free(cd); free(profile); free(t2); free(t19);
    return 0;
}
