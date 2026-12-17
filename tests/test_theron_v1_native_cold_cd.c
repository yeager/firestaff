#include "theron_v1_native_cold_runtime.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct {
    TheronV1NativeColdRuntime *runtime;
    TheronV1CdDrive *cd;
    uint64_t deadline;
    unsigned seen;
} Probe;
static bool fallback_read(void *ctx,uint32_t addr,uint8_t *v)
{
    (void)ctx;
    if (addr==0x1ff803u) { *v=0x0c; return true; }
    if (addr==0x1ff80au) { *v=0x5a; return true; }
    return false;
}
static bool fallback_write(void *ctx,uint32_t addr,uint8_t v)
{ (void)ctx; (void)addr; (void)v; return false; }
static bool scan(void *ctx,TheronV1HostScanEvent event,unsigned line,int flags)
{
    Probe *p=ctx; (void)line; (void)flags;
    assert(p->cd->now==p->runtime->line.master.elapsed_master);
    if (event==THERON_HOST_SCAN_BEFORE_LINE && p->cd->now==p->deadline) {
        assert(theron_v1_cd_drive_irq_pending(p->cd)); ++p->seen;
    }
    return true;
}
static void write_bus(TheronV1NativeColdRuntime *r,uint16_t a,uint8_t v)
{ assert(theron_v1_scene_cold_bus_write(&r->host.bus,a,v)); }
static uint8_t read_bus(TheronV1NativeColdRuntime *r,uint16_t a)
{ uint8_t v; assert(theron_v1_scene_cold_bus_read(&r->host.bus,a,&v)); return v; }

/* TRACK02 MD5 RESOLVED_TOC */
int main(int argc,char **argv)
{
    assert(argc==4);
    FILE *f=fopen(argv[1],"rb"); assert(f && !fseek(f,0,SEEK_END));
    long n=ftell(f); assert(n>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)n); assert(raw);
    assert(fread(raw,1,(size_t)n,f)==(size_t)n); fclose(f);
    TheronV1CdMedia *m=theron_v1_cd_media_open(raw,(size_t)n,argv[2]); assert(m);
    TheronV1CdToc toc={0}; f=fopen(argv[3],"r"); assert(f);
    assert(fscanf(f,"%u %u",&toc.count,&toc.leadout)==2 && toc.count<=99);
    for (unsigned i=0;i<toc.count;i++) {
        unsigned t,c,l; assert(fscanf(f,"%u %u %u",&t,&c,&l)==3);
        toc.tracks[i]=(TheronV1CdTocTrack){(uint8_t)t,(uint8_t)c,l};
    }
    fclose(f);
    TheronV1CdDrive cd; assert(theron_v1_cd_drive_bind(&cd,m,&toc));
    TheronV1NativeColdRuntime *r=calloc(1,sizeof *r);
    Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc);
    uint8_t *ram=calloc(1,8192),*cdram=calloc(1,262144),*bram=calloc(1,2048);
    assert(r && vdc && ram && cdram && bram);
    theron_v1_vdc_device_init(vdc);
    vdc->ports.registers[0x0c]=0x0202;
    vdc->ports.registers[0x0d]=239; vdc->ports.registers[0x0e]=16;
    TheronV1VdcDisplayClock display={0};
    assert(theron_v1_vdc_display_frame_begin(&display,vdc));
    TheronV1VcePalettePorts vce={0}; uint8_t control=0;
    TheronV1SceneColdBusStorage storage={ram,8192,cdram,262144,bram,2048,
        NULL,0,fallback_read,fallback_write,NULL};
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x82,0x83,0x84,0};
    assert(theron_v1_scene_cold_bus_bind(&r->host.bus,&storage,mpr,true));
    assert(theron_v1_scene_physical_video_io_bind(&r->video,&r->host.bus,
        &display,&vce,&control,fallback_read,fallback_write,NULL));
    r->host.bus.storage.read_other=theron_v1_scene_physical_video_io_read;
    r->host.bus.storage.write_other=theron_v1_scene_physical_video_io_write;
    r->host.bus.storage.other_context=&r->video;
    const uint64_t first=UINT64_C(3)*2048*236250000/(UINT64_C(11)*126000);
    unsigned phase=(unsigned)((1365-first%1365)%1365);
    Probe p={r,&cd,first,0};
    assert(theron_v1_host_line_clock_bind(&r->line,&display,&control,
        (uint16_t)phase,0,scan,&p));
    r->bound=true;
    cd.now=1; assert(!theron_v1_native_cold_runtime_attach_cd(r,&cd)); cd.now=0;
    assert(theron_v1_native_cold_runtime_attach_cd(r,&cd));
    assert(!theron_v1_native_cold_runtime_attach_cd(r,&cd));
    assert(read_bus(r,0x180a)==0x5a);
    write_bus(r,0x1802,0x60);
    write_bus(r,0x1801,0x81); write_bus(r,0x1800,0);
    uint32_t lba=toc.tracks[1].start_lba+995;
    uint8_t cmd[]={8,(uint8_t)(lba>>16),(uint8_t)(lba>>8),(uint8_t)lba,1,0};
    for (unsigned i=0;i<6;i++) {
        assert(read_bus(r,0x1800)==0xd0);
        write_bus(r,0x1801,cmd[i]); write_bus(r,0x1802,0xe0); write_bus(r,0x1802,0x60);
    }
    TheronV1CpuIrqSample irq={.mask_delay=1};
    assert(!theron_v1_cpu_irq_vector(theron_v1_native_cold_runtime_cd_irq_sample(r,irq)));
    uint64_t used=0;
    uint64_t remaining=first;
    while (remaining) {
        TheronV1HostLineClockResult step=theron_v1_host_line_clock_advance(
            &r->line,remaining,1000,&used);
        assert(used && used<=remaining); remaining-=used;
        if (step==THERON_HOST_LINE_CLOCK_FRAME) {
            assert(theron_v1_host_line_clock_next_frame(&r->line));
        } else assert(step==THERON_HOST_LINE_CLOCK_ADVANCED);
    }
    assert(p.seen==1);
    irq=theron_v1_native_cold_runtime_cd_irq_sample(r,irq);
    assert(theron_v1_cpu_irq_vector(irq)==0xfff6);
    assert(read_bus(r,0x1803)==0x4c && !r->host.bus.backup_enabled);
    assert(read_bus(r,0x1803)==0x4e);
    TheronV1CpuIrqSample priority={.mask_delay=3,.pending=2};
    assert(theron_v1_cpu_irq_vector(theron_v1_native_cold_runtime_cd_irq_sample(r,priority))==0xfff8);
    priority.previous_p=4;
    assert(!theron_v1_cpu_irq_vector(theron_v1_native_cold_runtime_cd_irq_sample(r,priority)));
    assert(read_bus(r,0x1800)==0xc8);
    (void)read_bus(r,0x1808);
    assert(theron_v1_host_line_clock_advance(&r->line,45,1,&used)==
        THERON_HOST_LINE_CLOCK_ADVANCED && used==45 && cd.now==r->line.master.elapsed_master);
    assert(theron_v1_host_line_clock_advance(&r->line,UINT64_MAX,1,&used)==
        THERON_HOST_LINE_CLOCK_INVALID && used==0);
    free(ram); free(cdram); free(bram); free(vdc); free(r);
    theron_v1_cd_media_close(m); free(raw);
    puts("Theron cold CD host routing passed");
    return 0;
}
