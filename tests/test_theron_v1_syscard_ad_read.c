#include "theron_v1_syscard_ad_read.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Exercise the VDC destination path with a deterministic hardware port.
 * The live frontend tests supply actual game RAM and device timing. */
typedef struct {
    uint8_t control, latch_lo, latch_hi;
    unsigned reads, status_reads, writes;
    uint32_t ports[16];
    uint8_t values[16];
} Io;
static bool read_io(void *ctx,uint32_t a,uint8_t *v)
{
    Io *io=ctx;
    switch(a) {
    case 0x1ff80c: *v=io->status_reads++==1 ? 8u : 0u; return true;
    case 0x1ff803: *v=0; return true;
    case 0x1ff80d: *v=io->control; return true;
    case 0x1ff80a: *v=(uint8_t)(0x40u+io->reads++); return true;
    default: return false;
    }
}
static bool write_io(void *ctx,uint32_t a,uint8_t v)
{
    Io *io=ctx;
    if (a==0x1ff80d) { io->control=v; return true; }
    if (a==0x1ff808) { io->latch_lo=v; return true; }
    if (a==0x1ff809) { io->latch_hi=v; return true; }
    if (a==0x1fe000 || a==0x1fe002 || a==0x1fe003) {
        assert(io->writes<16);
        io->ports[io->writes]=a; io->values[io->writes++]=v; return true;
    }
    return false;
}
int main(void)
{
    static uint8_t ram[8192], backup[2048];
    uint8_t *cd=calloc(1,THERON_COLD_BUS_CD_BYTES); assert(cd);
    Io io={.control=0xc0};
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,THERON_COLD_BUS_CD_BYTES,
        backup,sizeof backup,NULL,0,read_io,write_io,&io};
    const uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    /* Source caller and the live descriptor's JSR frames, plus saved pointer. */
    ram[0x1861]=0x20; ram[0x1862]=0x36; ram[0x1863]=0xe0;
    const uint8_t frames[]={0x63,0x38,0x1b,0x36,0x41,0x31,0x80,0x00,
        0x17,0x31,0x64,0x4f,0xd0,0x49,0xbc,0x42,0x9c,0x42,0x60,0x4d,0x1d,0x40};
    memcpy(ram+0x1e1,frames,sizeof frames);
    const uint8_t args[]={4,0,0,0x10,0x12,0x34,0,0xff};
    memcpy(ram+0xf8,args,sizeof args);
    TheronV1ColdCpu cpu={.pc=0xe036,.sp=0xe0,.p=0};
    unsigned cycles=0;
    for (unsigned i=0;i<sizeof frames;i++) {
        if (i==18 || i==19) continue; /* saved stream pointer */
        ram[0x1e1+i]^=1;
        assert(theron_v1_syscard_ad_read_step(&bus,&cpu,&cycles)==THERON_AD_READ_INVALID);
        assert(cpu.pc==0xe036 && cpu.sp==0xe0);
        ram[0x1e1+i]^=1;
    }
    ram[0xff]=0; /* Other modes remain an explicit boundary. */
    assert(theron_v1_syscard_ad_read_step(&bus,&cpu,&cycles)==THERON_AD_READ_INVALID);
    ram[0xff]=0xff;
    unsigned steps=0, polls=0, total=0;
    TheronV1AdReadResult result=THERON_AD_READ_STEP;
    while (result==THERON_AD_READ_STEP && steps++<2000) {
        if (cpu.pc==0xf407) ++polls;
        uint16_t pc=cpu.pc;
        if (pc==0xf450) {
            ram[0xfb]=1;
            assert(theron_v1_syscard_ad_read_step(&bus,&cpu,&cycles)==THERON_AD_READ_INVALID);
            assert(cpu.pc==pc);
            ram[0xfb]=0;
        }
        result=theron_v1_syscard_ad_read_step(&bus,&cpu,&cycles);
        if (pc==0xf701 || pc==0xf725) assert((cpu.p&0xc2u)==0xc0u);
        if (pc==0xf441 || pc==0xf44b || pc==0xf33e || pc==0xf343) assert(cycles==6);
        if (pc==0xf450) assert(cycles==8);
        assert(result!=THERON_AD_READ_INVALID && cycles && cycles<=8);
        total+=cycles;
    }
    assert(result==THERON_AD_READ_RETURN && cpu.pc==0x3864 && cpu.sp==0xe2);
    assert(polls==2 && total>0 && io.latch_lo==0x12 && io.latch_hi==0x34);
    assert(io.control==0xc0 && ram[0x272]==0 && ram[0xf8]==0 && ram[0xf9]==0);
    assert(io.writes==8);
    const uint32_t ports[]={0x1fe000,0x1fe002,0x1fe003,0x1fe000,
        0x1fe002,0x1fe003,0x1fe002,0x1fe003};
    const uint8_t values[]={0,0,0x10,2,0x42,0x43,0x44,0x45};
    assert(!memcmp(io.ports,ports,sizeof ports) && !memcmp(io.values,values,sizeof values));
    free(cd);
    puts("AD_READ VDC source path passed"); return 0;
}
