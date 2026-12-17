#include "theron_v1_native_reset_irq.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool read_io(void *c,uint32_t a,uint8_t *v)
{ (void)c; if (a<0x1fe000u || a>0x1fffffu) return false; *v=0; return true; }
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
    uint8_t control=0;
    TheronV1VdcDisplayClock display={0};
    TheronV1VcePalettePorts vce={0};
    TheronV1AdpcmSchedule audio={0};
    theron_v1_vdc_device_init(vdc); theron_v1_vce_palette_init(&vce);
    main[0xf3]=0;
    vdc->ports.registers[5]=0x80; vdc->ports.registers[0x0b]=1;
    vdc->ports.registers[0x0d]=1; vdc->ports.registers[0x0c]=0x2302;
    vdc->ports.registers[0x0e]=0xe2; vdc->vram[0]=4;
    assert(theron_v1_vdc_display_frame_begin(&display,vdc));
    assert(theron_v1_adpcm_schedule_init(&audio,44100));


    TheronV1CdMedia *m2=theron_v1_cd_media_open(t2,n2,argv[2]);
    TheronV1CdMedia *m19=theron_v1_cd_media_open_track19(t19,n19,argv[4]);
    TheronV1CdDrive drive={0};
    assert(m2 && m19 && theron_v1_cd_drive_bind_disc(&drive,m2,m19,&toc));
    TheronV1NativePowerOn *owner=calloc(1,sizeof *owner); assert(owner);
    assert(!theron_v1_native_power_on_bind(owner,&storage,NULL,&display,&vce,&control,&audio,scan,NULL));
    assert(theron_v1_native_power_on_bind(owner,&storage,&drive,&display,&vce,&control,&audio,scan,NULL));
    assert(owner->cpu.pc==0xe0f3 && owner->line.cd==&drive);

    /* A sampled vector alone cannot authorize an IRQ on a different bus
     * mapping or without a live VDC assertion. The guard must leave the
     * borrowed CPU and entry untouched. */
    {
        TheronV1SceneColdMappedBus bus=owner->bus;
        TheronV1ColdCpu cpu=owner->cpu, original=cpu;
        TheronV1VdcDisplayClock video=display;
        TheronV1HostLineClock line=owner->line;
        TheronV1HostAudioClockBridge bridge=owner->audio;
        TheronV1NativeResetIrqEntry entry={0};
        TheronV1CpuIrqSample sample={.previous_p=0,.mask_delay=2,.pending=2};
        bus.mpr[0]=0xff; bus.mpr[1]=0xf8; bus.mpr[7]=0;
        line.display=&video; bridge.line=&line;
        video.irq_asserted=false;
        assert(!theron_v1_native_irq1_enter_live(&bus,&cpu,&bridge,
            THERON_CPU_CLOCK_HIGH,sample,&entry,200));
        video.irq_asserted=true;
        const unsigned pages[]={0,1,7};
        for (unsigned j=0;j<3;j++) {
            uint8_t saved=bus.mpr[pages[j]]; bus.mpr[pages[j]]^=1u;
            assert(!theron_v1_native_irq1_enter_live(&bus,&cpu,&bridge,
                THERON_CPU_CLOCK_HIGH,sample,&entry,200));
            bus.mpr[pages[j]]=saved;
        }
        assert(!entry.entered && !memcmp(&cpu,&original,sizeof cpu));
    }

    unsigned irq=0;
    for (unsigned i=0;i<6000;i++) {
        TheronV1NativeResetTimedResult r=theron_v1_native_reset_timed_step(&owner->reset,200);
        if (r==THERON_RESET_TIMED_FRAME) {
            assert(theron_v1_native_reset_timed_next_frame(&owner->reset));
            r=theron_v1_native_reset_timed_drain(&owner->reset,200);
        }
        if (r==THERON_RESET_TIMED_IRQ) {
            TheronV1CpuIrqSample sample={.previous_p=owner->cpu.p,.mask_delay=2,.pending=2};
            TheronV1NativeResetIrqEntry entry={0};
            bool alternate=getenv("THERON_TEST_IRQ_MPR")!=NULL;
            if (alternate) main[0xe7]=1;
            TheronV1ColdCpu initial_cpu=owner->cpu;
            uint8_t initial_sp=owner->cpu.sp;
            assert(theron_v1_native_reset_irq_enter(owner,sample,&entry,200));
            assert(owner->cpu.pc==0xe870 && entry.entered);
            owner->line.display->status=0x20;
            for (unsigned j=0;j<700;j++) {
                int step=theron_v1_native_reset_irq1_step(owner,&entry,200);
                assert(step>=0);
                if (step==1) {
                    if (alternate) {
                        assert(owner->cpu.pc==0xc2ef);
                        assert(owner->cpu.sp==(uint8_t)(initial_sp-13));
                        assert(owner->bus.mpr[4]==0 && owner->bus.mpr[5]==0 && owner->bus.mpr[6]==2);
                        assert(main[0x100u|(uint8_t)(owner->cpu.sp+3)]==1);
                        assert(main[0x100u|(uint8_t)(owner->cpu.sp+4)]==0x83);
                        assert(main[0x100u|(uint8_t)(owner->cpu.sp+5)]==0x82);
                    } else {
                        assert(owner->cpu.pc==0xe8e2);
                        assert(owner->cpu.sp==(uint8_t)(initial_sp-3));
                        uint64_t remaining=0;
                        for (unsigned k=0;;k++) {
                            assert(k<20);
                            TheronV1PowerRestoreResult rr=
                                theron_v1_native_power_on_irq_restore(owner,&remaining,200);
                            if (rr==THERON_POWER_RESTORE_READY) break;
                            if (rr==THERON_POWER_RESTORE_FRAME)
                                assert(theron_v1_native_reset_timed_next_frame(&owner->reset));
                            else assert(rr==THERON_POWER_RESTORE_STEP);
                        }
                        assert(owner->cpu.pc==initial_cpu.pc && owner->cpu.sp==initial_cpu.sp);
                        assert(owner->cpu.a==initial_cpu.a && owner->cpu.x==initial_cpu.x &&
                            owner->cpu.y==initial_cpu.y && owner->cpu.p==initial_cpu.p);
                        uint16_t vector;
                        assert(theron_v1_native_power_on_irq_resume(owner,owner->cpu.p,&vector)==
                            THERON_POWER_IRQ_RESUMED && vector==0);
                        /* Exercise the source branch and the two VDC transfers
                         * with the live bus and clock. The branch inputs and PC
                         * are controlled test setup. */
                        main[0xf6]=0;
                        owner->cpu.pc=0xe8b9;
                        uint64_t before=owner->line.master.elapsed_master;
                        assert(theron_v1_native_reset_irq1_step(owner,&entry,200)==0);
                        assert(owner->cpu.pc==0xe8da);
                        owner->cpu.pc=0xe8c3;
                        main[0xf5]=0;
                        uint8_t sp=owner->cpu.sp;
                        for (unsigned k=0;k<8 && owner->cpu.pc!=0xe8df;k++)
                            assert(theron_v1_native_reset_irq1_step(owner,&entry,200)==0);
                        assert(owner->cpu.pc==0xe8df && owner->cpu.sp==sp);
                        assert(owner->line.master.elapsed_master>before);
                        /* Indirect vectors are read from live RAM, and
                         * execution stops at the resolved handler address. */
                        for (unsigned k=0;k<3;k++) {
                            uint16_t pc=(uint16_t)(0xe867+3*k);
                            uint16_t addr=(uint16_t)(k==0 ? 0x220a : k==1 ? 0x2208 : 0x2202);
                            uint8_t lo,hi;
                            assert(theron_v1_scene_cold_bus_read(&owner->bus,addr,&lo));
                            assert(theron_v1_scene_cold_bus_read(&owner->bus,addr+1,&hi));
                            owner->cpu.pc=pc; entry.dispatched=false;
                            assert(theron_v1_native_reset_irq1_step(owner,&entry,200)==0);
                            assert(owner->cpu.pc==(uint16_t)(lo|((uint16_t)hi<<8)));
                            assert(theron_v1_native_reset_irq1_step(owner,&entry,200)==1);
                        }
                    }
                    assert(owner->line.master.elapsed_master==drive.now);
                    free(owner); theron_v1_cd_media_close(m19); theron_v1_cd_media_close(m2);
                    free(t2); free(t19); free(p); free(main); free(cd); free(vdc); return 0;
                }
            }
            assert(0);
        }
        if (r==THERON_RESET_TIMED_BOUNDARY) {
            assert(owner->cpu.pc==0xe2c9 && irq==1);
            assert(drive.now==owner->line.master.elapsed_master && drive.now>0);
            free(owner); theron_v1_cd_media_close(m19); theron_v1_cd_media_close(m2);
            free(t2); free(t19); free(p); free(main); free(cd); free(vdc); return 0;
        }
        assert(r==THERON_RESET_TIMED_STEP);
    }
    assert(0);
}
