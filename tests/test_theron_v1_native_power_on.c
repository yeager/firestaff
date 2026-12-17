#include "theron_v1_native_power_machine.h"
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
    for (unsigned i=0x2000;i<0x2200;i++) vdc->vram[i]=0x5555;
    assert(theron_v1_vdc_display_frame_begin(&display,vdc));
    assert(theron_v1_adpcm_schedule_init(&audio,44100));


    TheronV1CdMedia *m2=theron_v1_cd_media_open(t2,n2,argv[2]);
    TheronV1CdMedia *m19=theron_v1_cd_media_open_track19(t19,n19,argv[4]);
    TheronV1CdDrive drive={0};
    assert(m2 && m19 && theron_v1_cd_drive_bind_disc(&drive,m2,m19,&toc));
    TheronV1NativePowerOn *owner=calloc(1,sizeof *owner); assert(owner);
    assert(!theron_v1_native_power_on_bind(owner,&storage,NULL,&display,&vce,&control,&audio,scan,NULL));
    assert(theron_v1_native_power_on_bind(owner,&storage,&drive,&display,&vce,&control,&audio,scan,NULL));
    TheronV1HucTimer timer;
    theron_v1_huc_timer_init(&timer);
    assert(theron_v1_native_power_on_attach_timer(owner,&timer));
    assert(!theron_v1_native_power_on_attach_timer(owner,&timer));
    assert(owner->cpu.pc==0xe0f3 && owner->line.cd==&drive);
    unsigned irq=0;
    for (unsigned i=0;i<6000;i++) {
        TheronV1NativeResetTimedResult r=theron_v1_native_reset_timed_step(&owner->reset,200);
        if (r==THERON_RESET_TIMED_FRAME) {
            assert(theron_v1_native_reset_timed_next_frame(&owner->reset));
            r=theron_v1_native_reset_timed_drain(&owner->reset,200);
        }
        if (r==THERON_RESET_TIMED_IRQ) {
            if (getenv("THERON_TEST_POWER_MACHINE")) {
                display.status=0x20; display.irq_asserted=true;
                TheronV1NativePowerMachine machine={0};
                assert(theron_v1_native_power_machine_bind(&machine,owner));
                for (unsigned j=0;;j++) {
                    assert(j<12000);
                    TheronV1PowerMachineResult mr=theron_v1_native_power_machine_step(&machine,200);
                    if (mr==THERON_POWER_MACHINE_BOUNDARY) break;
                    if (mr==THERON_POWER_MACHINE_FRAME)
                        assert(theron_v1_native_power_machine_next_frame(&machine));
                    else assert(mr==THERON_POWER_MACHINE_STEP);
                }
                assert(owner->cpu.pc==0xcbc3 && !owner->reset.reset.irq_window);
                assert(owner->line.master.elapsed_master==drive.now);
                free(owner); theron_v1_cd_media_close(m19); theron_v1_cd_media_close(m2);
                free(t2); free(t19); free(p); free(main); free(cd); free(vdc); return 0;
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
            assert(owner->cpu.pc==0xcbc3 && irq==1);
            for (unsigned i=0x2000;i<0x2200;i++) assert(vdc->vram[i]==0);
            assert(drive.now==owner->line.master.elapsed_master && drive.now>0);
            /* $1808 reads CD data but writes belong to the ADPCM device. */
            assert(theron_v1_scene_cold_bus_write(&owner->bus,0x1808,0x53));
            assert(last_write_address==0x1ff808u && last_write_value==0x53);
            owner->reset.reset.irq_window=true;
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
            free(owner); theron_v1_cd_media_close(m19); theron_v1_cd_media_close(m2);
            free(t2); free(t19); free(p); free(main); free(cd); free(vdc); return 0;
        }
        assert(r==THERON_RESET_TIMED_STEP);
    }
    assert(0);
}
