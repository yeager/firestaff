#include "theron_v1_host_vce_bus.h"
#include "theron_v1_host_line_clock.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct { unsigned reads,peeks,writes,cycles,samples; uint16_t address; } Mem;
static uint8_t read_mem(void *c,uint16_t a)
{ Mem *m=c; ++m->reads; m->address=a; return 0x31; }
static uint8_t peek_mem(void *c,uint16_t a)
{ Mem *m=c; ++m->peeks; m->address=a; return 0x32; }
static void write_mem(void *c,uint16_t a,uint8_t v)
{ Mem *m=c; (void)v; ++m->writes; m->address=a; }
static void advance_mem(void *c,unsigned n) { ((Mem *)c)->cycles+=n; }
static TheronV1CpuIrqSample sample_mem(void *c,uint8_t p)
{ ++((Mem *)c)->samples; return (TheronV1CpuIrqSample){.previous_p=p}; }
static void exercise(TheronV1HostCpuIrqBus *bus,const uint8_t *payload,
    TheronV1VcePalettePorts *pal,uint8_t *control,uint8_t mpr[8])
{
    void *c=bus->context;
    /* Every logical page can select the physical I/O bank. */
    for (unsigned page=0;page<8;++page) {
        uint16_t base=(uint16_t)(page*0x2000u+0x400u);
        mpr[page]=0xff;
        bus->write(c,base,0x84);
        assert(*control==0x84);
        bus->write(c,base+2,0xff); bus->write(c,base+3,1);
        bus->write(c,base+4,0xa5); bus->write(c,base+5,1);
        assert(pal->address==0 && pal->colors[511]==0x1a5);
        bus->write(c,base+2,0xff); bus->write(c,base+3,1);
        assert(bus->peek(c,base+4)==0xa5 && bus->peek(c,base+5)==0xff);
        assert(pal->address==511);
        assert(bus->read(c,base+4)==0xa5 && pal->address==511);
        assert(bus->read(c,base+5)==0xff && pal->address==0);
        mpr[page]=0;
        assert(bus->read(c,base+4)==0x31 && bus->peek(c,base+5)==0x32);
        bus->write(c,base,0); assert(*control==0x84);
    }
    if (payload) {
        mpr[3]=0xff;
        uint16_t base=0x6400;
        bus->write(c,base+2,0xe0); bus->write(c,base+3,0);
        for (unsigned i=0;i<64;++i) bus->write(c,base+4+(i&1u),payload[i]);
        assert(pal->address==0x100);
        for (unsigned i=0;i<32;++i)
            assert(pal->colors[0xe0+i]==
                (uint16_t)(payload[2*i]|((payload[2*i+1]&1u)<<8)));
        mpr[3]=0;
    }
}
static int region(const char *path,const char *md5,size_t size)
{
    if (!path) return 77;
    FILE *f=fopen(path,"rb"); if(!f) return 1;
    uint8_t *raw=malloc(size); assert(raw);
    assert(fread(raw,1,size,f)==size && fgetc(f)==EOF); fclose(f);
    Theron_Track02Stage2VcePalette receipt;
    assert(theron_v1_track02_read_stage2_vce_palette(raw,size,md5,&receipt)==THERON_TRACK02_SIGNAL_OK);
    free(raw);
    Mem mem={0}; uint8_t mpr[8]={0}, control=0;
    TheronV1VcePalettePorts pal; theron_v1_vce_palette_init(&pal);
    TheronV1HostCpuIrqBus under={&mem,advance_mem,read_mem,peek_mem,write_mem,sample_mem}, bus;
    TheronV1HostVceBus state;
    assert(theron_v1_host_vce_bus_bind(&state,mpr,&pal,&control,&under,&bus));
    exercise(&bus,receipt.payload,&pal,&control,mpr);
    return 0;
}
static bool line_event(void *c,TheronV1HostScanEvent event,unsigned line,int flags)
{ (void)c; (void)event; (void)line; (void)flags; return true; }
static void live_control_test(void)
{
    Mem mem={0}; uint8_t mpr[8]={0xff}, control=0;
    TheronV1VcePalettePorts pal; theron_v1_vce_palette_init(&pal);
    TheronV1HostCpuIrqBus under={&mem,advance_mem,read_mem,peek_mem,write_mem,sample_mem}, bus;
    TheronV1HostVceBus state;
    assert(theron_v1_host_vce_bus_bind(&state,mpr,&pal,&control,&under,&bus));
    Theron_V1_VdcDevice *d=calloc(1,sizeof *d); assert(d);
    theron_v1_vdc_device_init(d);
    TheronV1VdcDisplayClock display={0};
    TheronV1HostLineClock line={0};
    assert(theron_v1_vdc_display_frame_begin(&display,d));
    assert(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,line_event,NULL));
    bus.write(bus.context,0x400,4);
    uint64_t used=0;
    assert(theron_v1_host_line_clock_advance(&line,263u*1365u,263,&used)==
        THERON_HOST_LINE_CLOCK_FRAME && used==263u*1365u);
    assert(theron_v1_host_line_clock_next_frame(&line));
    bus.write(bus.context,0x400,0);
    assert(theron_v1_host_line_clock_advance(&line,262u*1365u,262,&used)==
        THERON_HOST_LINE_CLOCK_FRAME && used==262u*1365u);
    free(d);
}
int main(void)
{
    live_control_test();
    Mem mem={0}; uint8_t mpr[8]={0}, control=0;
    TheronV1VcePalettePorts pal; theron_v1_vce_palette_init(&pal);
    TheronV1HostCpuIrqBus under={&mem,advance_mem,read_mem,peek_mem,write_mem,sample_mem}, bus;
    TheronV1HostVceBus state;
    assert(!theron_v1_host_vce_bus_bind(&state,mpr,&pal,&control,&under,&under));
    assert(theron_v1_host_vce_bus_bind(&state,mpr,&pal,&control,&under,&bus));
    exercise(&bus,NULL,&pal,&control,mpr);
    mpr[0]=0xff;
    /* PCE Fast VCE_Read/Write decode A&7 throughout the $0400-$07FF
       physical I/O range. The write-only ports read as $FF. */
    for (unsigned mirror=0x400;mirror<0x800;mirror+=8) {
        uint16_t a=(uint16_t)mirror;
        unsigned reads=mem.reads,peeks=mem.peeks,writes=mem.writes;
        assert(bus.read(bus.context,a)==0xff && bus.peek(bus.context,a+2)==0xff);
        assert(bus.read(bus.context,a+6)==0xff && bus.peek(bus.context,a+7)==0xff);
        bus.write(bus.context,a,0x84);
        bus.write(bus.context,a+6,0x99); bus.write(bus.context,a+7,0x99);
        assert(control==0x84 && mem.reads==reads && mem.peeks==peeks && mem.writes==writes);
        bus.write(bus.context,a+2,0xff); bus.write(bus.context,a+3,1);
        bus.write(bus.context,a+4,0xa5); bus.write(bus.context,a+5,1);
        assert(pal.colors[511]==0x1a5 && pal.address==0);
        bus.write(bus.context,a+2,0xff); bus.write(bus.context,a+3,1);
        assert(bus.peek(bus.context,a+4)==0xa5 && pal.address==511);
        assert(bus.read(bus.context,a+5)==0xff && pal.address==0);
    }
    bus.write(bus.context,0x3ff,0); assert(mem.address==0x3ff);
    bus.write(bus.context,0x800,0); assert(mem.address==0x800);
    assert(bus.read(bus.context,0x800)==0x31 && bus.peek(bus.context,0x800)==0x32);
    bus.advance(bus.context,7); assert(mem.cycles==7);
    assert(bus.last_cycle(bus.context,0x42).previous_p==0x42 && mem.samples==1);
    int jp=region(getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),THERON_TRACK02_MD5_JP_BIN,8102640u);
    int us=region(getenv("FIRESTAFF_THERON_TRACK02_RAW"),THERON_TRACK02_MD5_US_BIN,8104992u);
    if(jp==1 || us==1) return 1;
    puts("Mapped VCE bus passed"); return 0;
}
